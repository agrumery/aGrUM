/****************************************************************************
 *   This file is part of the aGrUM/pyAgrum library.                        *
 *                                                                          *
 *   Copyright (c) 2005-2026 by                                             *
 *       - Pierre-Henri WUILLEMIN(_at_LIP6)                                 *
 *       - Christophe GONZALES(_at_AMU)                                     *
 *                                                                          *
 *   The aGrUM/pyAgrum library is free software; you can redistribute it    *
 *   and/or modify it under the terms of either :                           *
 *                                                                          *
 *    - the GNU Lesser General Public License as published by               *
 *      the Free Software Foundation, either version 3 of the License,      *
 *      or (at your option) any later version,                              *
 *    - the MIT license (MIT),                                              *
 *    - or both in dual license, as here.                                   *
 *                                                                          *
 *   (see https://agrum.gitlab.io/articles/dual-licenses-lgplv3mit.html)    *
 *                                                                          *
 *   This aGrUM/pyAgrum library is distributed in the hope that it will be  *
 *   useful, but WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,          *
 *   INCLUDING BUT NOT LIMITED TO THE WARRANTIES MERCHANTABILITY or FITNESS *
 *   FOR A PARTICULAR PURPOSE  AND NONINFRINGEMENT. IN NO EVENT SHALL THE   *
 *   AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER *
 *   LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE,        *
 *   ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR  *
 *   OTHER DEALINGS IN THE SOFTWARE.                                        *
 *                                                                          *
 *   See LICENCES for more details.                                         *
 *                                                                          *
 *   SPDX-FileCopyrightText: Copyright 2005-2026                            *
 *       - Pierre-Henri WUILLEMIN(_at_LIP6)                                 *
 *       - Christophe GONZALES(_at_AMU)                                     *
 *   SPDX-License-Identifier: LGPL-3.0-or-later OR MIT                      *
 *                                                                          *
 *   Contact  : info_at_agrum_dot_org                                       *
 *   homepage : http://agrum.gitlab.io                                      *
 *   gitlab   : https://gitlab.com/agrumery/agrum                           *
 *                                                                          *
 ****************************************************************************/

/*
 * Python-specific part of the gum::Configuration binding (the generic part is in
 * wrappers/swig/configuration.i). The logic stays in gum::Configuration: the Python code below only
 * converts between C++ and Python objects (values, exceptions, notices as warnings, hooks).
 *
 * This file has to be included BEFORE aGrUM_wrap_BASE.i: the %rename below must be known when the
 * class is declared.
 */

%{
#include <type_traits>
#include <variant>
%}

// the methods completed by the Python code below are hidden behind a leading underscore
%rename("_%s") gum::Configuration::instance;
%rename("_%s") gum::Configuration::get;
%rename("_%s") gum::Configuration::set;
%rename("_%s") gum::Configuration::doc;
%rename("_%s") gum::Configuration::getValue;
%rename("_%s") gum::Configuration::load;
%rename("_%s") gum::Configuration::save;
%rename("_%s") gum::Configuration::reset;
%rename("_%s") gum::Configuration::push;
%rename("_%s") gum::Configuration::pop;
%rename("_%s") gum::Configuration::grep;
%rename("_%s") gum::Configuration::diff;
%rename("_%s") gum::Configuration::runHooks;
%rename("_%s") gum::Configuration::addPythonHook;
%rename("_%s") gum::Configuration::schemaRows;
%rename("_%s") gum::Configuration::takeNoticeRows;

%feature("docstring") gum::Configuration
"
The configuration of pyAgrum (`pyagrum.config` is the configuration singleton of the aGrUM C++ library,
C++ class ``Configuration``). The configuration is a read-only structure of sections and keys: a value is
adressable using a double key: ``[section,key]``. Section names are case-sensitive, key names are not.

The sections and keys are created by the defaults, in this order: ``defaults.ini`` of aGrUM, then
``defaults.ini`` of pyAgrum (both embedded in the library when pyAgrum is compiled). The file
``pyagrum.ini`` of the current directory, if any, is loaded when pyAgrum is imported: it changes the
value of some of these keys, but never creates a section or a key.

Each key is described in ``defaults.ini`` by a metadata line ``### type :: documentation`` where type is
``int``, ``float``, ``bool``, ``str``, an enumeration ``v1|v2|...`` or a deprecation:
``deprecated -> section.key``, or ``deprecated type`` for a key without replacement, no longer used.
Setting a value that does not respect the declared type raises a ``ValueError``. Accessing a deprecated
key emits a ``DeprecationWarning`` and transparently uses the replacement key, if any. While values are always stored as strings, ``config.typed[section, key]`` gives the
value converted according to the declared type. Boolean and enumerated values are canonicalized when set:
any accepted boolean spelling (``yes``/``on``/``1``/...) is stored as ``True`` or ``False``, an
enumerated value is stored with the casing declared in ``defaults.ini``.

See `this notebook <https://lip6.fr/Pierre-Henri.Wuillemin/aGrUM/docs/last/notebooks/configForPyAgrum.ipynb.html>`_.
"

%feature("docstring") gum::Configuration::describe
"
Describe the configuration: the properties which differ from the defaults if any, otherwise all the properties
(with a comment saying that they are the defaults). This is what ``repr(pyagrum.config)`` shows.

Returns
-------
str
  the properties which differ from the defaults in the format of ``pyagrum.ini``, otherwise all the properties
  displayed as by ``toString()``
"

%feature("docstring") gum::Configuration::toString
"
All the properties (except the deprecated ones). This is what ``print(pyagrum.config)`` shows.

Returns
-------
str
  the properties by section as in ``pyagrum.ini``, cut in 3 aligned columns read one after the other (a column
  never ends with a section header). This display is not the format of ``pyagrum.ini``: see ``diff()`` and
  ``save()``.
"

%feature("docstring") gum::Configuration::has
"
Tell whether a property exists.

Parameters
----------
section : str
  the section (case-sensitive)
key : str
  the key (case-insensitive)

Returns
-------
bool
  True if section.key exists
"

%feature("docstring") gum::Configuration::sections
"
Returns
-------
tuple[str, ...]
  the names of the sections, in the order of the defaults
"

%feature("docstring") gum::Configuration::userFileName
"
Returns
-------
str
  the name of the user file, read by ``load()`` and written by ``save()``
"

%extend gum::Configuration {
  // the value of section.key converted by the C++ configuration according to the declared type of
  // the key: a bool, an int, a float or a str
  PyObject* getValue(std::string_view section, std::string_view key) const {
    return std::visit(
        [](const auto& value) -> PyObject* {
          using T = std::decay_t< decltype(value) >;
          if constexpr (std::is_same_v< T, bool >) return PyBool_FromLong(value ? 1 : 0);
          else if constexpr (std::is_same_v< T, std::int64_t >) return PyLong_FromLongLong(value);
          else if constexpr (std::is_same_v< T, double >) return PyFloat_FromDouble(value);
          else return PyUnicode_FromString(value.c_str());
        },
        self->getValue(section, key));
  }

  // registers a Python callable (without argument) as a hook of the configuration. The hook is
  // called with the GIL; an exception raised by the callable is propagated to whoever changed the
  // configuration. The callable is kept until the end of the process (the configuration is a
  // singleton, no Python object may be released from a static destructor).
  void addPythonHook(PyObject* callable) {
    if (!PyCallable_Check(callable)) {
      PyErr_SetString(PyExc_TypeError, "Need a callable object!");
      throw PythonErrorAlreadySet();
    }
    Py_INCREF(callable);
    self->addHook([callable](const gum::Configuration&) {
      const PyGILState_STATE gil = PyGILState_Ensure();
      // Configuration::set() runs the hooks again to roll back a failed change: the Python error of
      // the first failure is still pending and must neither be seen by this call nor be replaced
      PyObject *pendingType, *pendingValue, *pendingTrace;
      PyErr_Fetch(&pendingType, &pendingValue, &pendingTrace);
      PyObject*  result = PyObject_CallNoArgs(callable);
      const bool failed = (result == nullptr);
      Py_XDECREF(result);
      if (pendingType != nullptr) {
        if (failed) PyErr_Clear();
        PyErr_Restore(pendingType, pendingValue, pendingTrace);
      }
      PyGILState_Release(gil);
      if (failed) throw PythonErrorAlreadySet();
    });
  }

  std::string __repr__() const { return self->describe(); }
  std::string __str__() const { return self->toString(); }
}

%pythoncode %{
import contextlib
import os
import sys
import warnings
from typing import NamedTuple


def _isInternalFrame(frame):
  """A frame of the import machinery: not counted in the stacklevel by ``warnings.warn``."""
  filename = frame.f_code.co_filename
  return "importlib" in filename and "_bootstrap" in filename


def _stacklevelOfTheUser():
  """The stacklevel designating, for a warning emitted by the caller, the first frame outside pyAgrum (the call of
  the user): the number of frames of pyAgrum depends on the path (``config[...]``, ``config.set``, ``config.typed``,
  ``import pyagrum`` reading ``pyagrum.ini``), and a warning attributed to pyAgrum is hidden by Python
  (``skip_file_prefixes`` needs Python 3.12). The frames of the import machinery are skipped without being counted,
  as ``warnings.warn`` does."""
  package = os.path.dirname(os.path.abspath(__file__)) + os.sep
  level, frame = 1, sys._getframe(1)
  while frame is not None:
    if not _isInternalFrame(frame):
      if not os.path.abspath(frame.f_code.co_filename).startswith(package):
        break
      level += 1
    frame = frame.f_back
  return level


class ConfigMetadata(NamedTuple):
  """
  Metadata attached to a configuration key by a '###' line in ``defaults.ini``.

  Attributes
  ----------
  kind : str
      "int", "float", "bool", "str", "enum", or "deprecated" for a key replaced by another one
  values : tuple[str, ...]
      the allowed values when kind is "enum"
  doc : str
      the one-line documentation
  target : tuple[str, str] or None
      the replacement (section, option) when kind is "deprecated"
  deprecated : bool
      True for a key deprecated without replacement: it keeps its kind and its value, but is no longer used
  """

  kind: str  # "int" | "float" | "bool" | "str" | "enum" | "deprecated"
  values: tuple[str, ...]  # allowed values when kind == "enum"
  doc: str  # one-line documentation
  target: tuple[str, str] | None  # replacement (section, option) when kind == "deprecated"
  deprecated: bool = False  # deprecated without replacement: the key keeps its kind and its value


class _ConfigAccessor:
  # the accessor pyagrum.config.typed: its class is named after it and its instances
  # carry the documentation of its property, so that help(pyagrum.config.typed) shows this documentation only
  def __init__(self, container):
    self._container = container
    self.__doc__ = getattr(type(container), type(self).__name__).__doc__

  def __repr__(self):
    return f"pyagrum.config.{type(self).__name__}"

  def __getitem__(self, x):
    return self._container.getTyped(x[0], x[1])

  def __setitem__(self, x, v):
    self._container[x] = v


# the class of the accessor, named after it (help() titles the documentation with the name of the class)
_CONFIG_ACCESSORS = {"typed": type("typed", (_ConfigAccessor,), {"__module__": "pyagrum"})}
%}

%extend gum::Configuration {
%pythoncode %{
@property
def typed(self):
  """
  The values of the configuration converted according to their declared type.

  ``pyagrum.config.typed[section, key]`` gives a ``bool``, an ``int``, a ``float`` or a ``str`` (for the ``str`` and
  enumerated keys), where ``pyagrum.config[section, key]`` always gives a ``str``. The declared type of a key is given
  by ``pyagrum.config.doc(section, key)``.

  ``pyagrum.config.typed[section, key] = value`` is the same as ``pyagrum.config[section, key] = value``.
  """
  return _CONFIG_ACCESSORS["typed"](self)

def _emitNotices(self):
  """Turn the notices queued by the C++ configuration (deprecations, problems found in a user file) into warnings."""
  rows = self._takeNoticeRows()
  # the notices are no longer queued: when a filter turns them into exceptions ("-W error"), the first one is raised
  # with the next ones as notes, none is lost
  first = None
  for i in range(0, len(rows), 2):
    kind, message = rows[i], rows[i + 1]
    try:
      if kind == "deprecation":
        warnings.warn(f"[pyAgrum] {message}", DeprecationWarning, stacklevel=_stacklevelOfTheUser())
      else:
        warnings.warn(message, stacklevel=_stacklevelOfTheUser())
    except Warning as w:
      if first is None:
        first = w
      else:
        first.add_note(f"also: {w}")
  if first is not None:
    raise first

def _run(self, name, *args):
  """Call a method of the C++ configuration, with the pyAgrum conventions for errors and warnings."""
  try:
    result = getattr(self, name)(*args)
  except Exception as e:
    # the error wins over the notices, even when a warning filter turns them into exceptions ("-W error")
    with contextlib.suppress(Warning):
      self._emitNotices()
    if isinstance(e, InvalidArgument):
      raise ValueError(str(e)) from None
    if isinstance(e, OperationNotAllowed):
      raise IndexError("[pyAgrum] No configuration to pop") from None
    raise
  self._emitNotices()
  return result

def add_hook(self, fn):
  """Register a function (without argument) called after each change of the configuration (see ``set``,
  ``reset``, ``pop`` and ``load``), after the hooks of the aGrUM library itself."""
  self._run("_addPythonHook", fn)

def run_hooks(self):
  """Run the hooks."""
  self._run("_runHooks")

def set(self, section, option, value, no_hook=False):
  """set a property in a section. Preferably use ``__getitem__`` and ``__setitem__``.

  Parameters
  ----------
  section : str
      The section name (has to exist in defaults).
  option : str
      The option/property name (has to exist in defaults).
  value : str
      The value (will be stored as string).
  no_hook : bool, optional
      Should this call trigger the hooks?

  Raises
  ------
  SyntaxError
      If the section name or the property name does not exist.
  ValueError
      If the value does not respect the type declared for this key in defaults.
  """
  self._run("_set", section, option, str(value), no_hook)

def get(self, section, option):
  """Give the value associated to section.option. Preferably use ``__getitem__`` and ``__setitem__``.

  Parameters
  ----------
  section : str
      The section.
  option : str
      The property.

  Returns
  -------
  str
      The value (as string).
  """
  return self._run("_get", section, option)

def doc(self, section, option):
  """Give the type and the one-line documentation declared for section.option in defaults.

  Parameters
  ----------
  section : str
      The section.
  option : str
      The property.

  Returns
  -------
  str
      The metadata as ``type :: documentation`` (``deprecated -> section.key :: documentation``
      for a deprecated key, ``deprecated type :: documentation`` for one without replacement).

  Raises
  ------
  SyntaxError
      If the section name or the property name does not exist.
  """
  return self._run("_doc", section, option)

def getTyped(self, section, option):
  """Give the value associated to section.option, converted according to the type declared
  in defaults: ``int`` and ``float`` are converted, ``bool`` gives a Python bool, enumerations
  and ``str`` stay strings. Preferably use the ``typed`` accessor: ``config.typed[section, option]``.

  Parameters
  ----------
  section : str
      The section.
  option : str
      The property.

  Returns
  -------
  int | float | bool | str
      The value, converted according to the declared type.
  """
  return self._run("_getValue", section, option)

def schema(self):
  """Iterate over the whole configuration schema (in the order of the defaults).

  Yields
  ------
  Tuple[str, str, ConfigMetadata, Optional[str]]
      section, option, the metadata of the key (type, allowed values, documentation,
      deprecation target) and its default value (None for a deprecated key).
  """
  rows = self._schemaRows()
  for i in range(0, len(rows), 9):
    section, option, kind, values, doc, tsection, toption, default, deprecated = rows[i : i + 9]
    meta = ConfigMetadata(
      kind,
      tuple(values.split("|")) if kind == "enum" else (),
      doc,
      (tsection, toption) if kind == "deprecated" else None,
      deprecated == "1",
    )
    yield section, option, meta, None if kind == "deprecated" else default

def save(self):
  """Save the diff with the defaults in ``pyagrum.ini`` in the current directory"""
  self._run("_save", self.userFileName())

def reset(self):
  """back to defaults"""
  self._run("_reset")

def load(self):
  """load ``pyagrum.ini`` in the current directory, and change the properties if needed.
  If ``pyagrum.ini`` contains deprecated keys or invalid values, a warning is emitted.
  ``pyagrum.ini`` is never modified by ``load()``: a deprecated key is applied to its
  replacement, and ``save()`` writes ``pyagrum.ini`` with the new key names.

  Raises
  ------
  FileNotFoundError
      If there is no readable ``pyagrum.ini`` in the current directory.
  SyntaxError
      If ``pyagrum.ini`` contains a malformed line (in this case, nothing is changed).
  """
  try:
    self._run("_load", self.userFileName())
  except GumIOError as e:
    raise FileNotFoundError(str(e)) from None

def grep(self, search):
  """grep in the configuration any section or property matching the argument. If a section matches
  the argument, the whole section is displayed.

  Parameters
  ----------
  search : str
      The string to find.
  """
  print(self._run("_grep", search))

def diff(self):
  """print the diff between actual configuration and the defaults. This is what is saved in the file ``pyagrum.ini`` by the method ``save()``"""
  print(self._run("_diff"))

def __getitem__(self, key):
  return self.get(key[0], key[1])

def __setitem__(self, key, value):
  return self.set(key[0], key[1], value)

def __delitem__(self, key):
  raise SyntaxError("No deletion of item in configuration")

def pop(self):
  """
  Pop the last config from the stack and set it as the current configuration
  """
  self._run("_pop")

def push(self):
  """
  Push the current configuration in the stack
  """
  self._run("_push")
%}
}
