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

%pythoncode %{
# _gum_pickle_load/_gum_pickle_save/_gum_set_name_property are defined once in
# core pyagrum (gum_functions_BASE.i) and re-exported by pyagrum/__init__.py
# -- %import does not carry %pythoncode content across modules, only
# re-declaring them here would duplicate them, so pull the same functions in
# instead.
import warnings

from pyagrum import InvalidArgument, _gum_pickle_load, _gum_pickle_save, _gum_set_name_property

def availableMRFExts() -> str:
  """ Give the list of all formats known by pyAgrum to save a Markov random field.

  Returns
  ------
  str
    a string which lists all suffixes for supported MRF file formats.
  """
  return "uai|jgum|bgum|pkl"


def loadMRF(
  filename: str, listeners: list[typing.Callable[[int], typing.Any]] | None = None, verbose: bool = False
) -> MarkovRandomField:
  """load a MRF from a file with optional listeners and arguments

  Parameters
  ----------
  filename: str
    the name of the input file
  listeners: list[Object]
    list of functions to execute
  verbose: bool
    whether to print or not warning messages

  Returns
  -------
  pyagrum.MarkovRandomField
    a MRF from a file using one of the `pyagrum.availableMRFExts` suffixes.

  Raises
  ------
  pyagrum.GumIOError
    If the file is not found (``FileNotFoundError`` for a ``.pkl`` file).
  pyagrum.FatalError
    If the content of the file is not valid.
  pyagrum.InvalidArgument
    If the extension is unknown, or if a listener is not callable.

  Notes
  -----
  Listeners could be added in order to monitor its loading.

  pkl suffix is used to load a pickled MRF. In this case, options are ignored.

  jgum/bgum suffixes use the native aGrUM JSON/binary format and also ignore listeners.
  """
  mn = MarkovRandomField()

  warns = ""
  extension = filename.split('.')[-1].upper()
  if extension == "UAI":
    warns = mn.loadUAI(filename, listeners)
  elif extension == "JGUM":
    mn.loadGUM(filename)
  elif extension == "BGUM":
    mn.loadGUM(filename, binary=True)
  elif extension == "PKL":
    mn = _gum_pickle_load(filename)
  else:
    raise InvalidArgument("extension " + filename.split('.')
    [-1] + " unknown. Please use among " + availableMRFExts())

  if verbose:
    if len(warns) > 0:
      warnings.warn(warns)

  _gum_set_name_property(mn, filename)
  return mn


def saveMRF(mn: MarkovRandomField, filename: str) -> None:
  """
  save a MRF into a file using the format corresponding to one of the `pyagrum.availableMRFExts` suffixes.

  Parameters
  ----------
  mn : pyagrum.MarkovRandomField
    the MRF to save
  filename : str
    the name of the output file

  Raises
  ------
  pyagrum.InvalidArgument
    If the extension is unknown.

  Notes
  -----
  pkl suffix is used to save a MRF using pickle.

  jgum/bgum suffixes use the native aGrUM JSON/binary format.

  Warnings
  --------
  In the ``.jgum``, ``.bgum`` and ``.pkl`` files, a variable whose name needs quotes (see `pyagrum.quoteFastName`)
  is written with a quoted name (``'X-ray'[3]``): pyAgrum 3.3.2 or older reads it with the quotes in the name.

  A variable which the fast syntax does not read back exactly (the labels ``{10|9}`` of a `pyagrum.LabelizedVariable`,
  a description...) is written as a JSON object in the ``.jgum``, ``.bgum`` and ``.pkl`` files: the file is then of
  version 2.0 of the GUM format, which pyAgrum 3.4 or older cannot read.
  """
  extension = filename.split('.')[-1].upper()

  if extension == "UAI":
    mn.saveUAI(filename)
  elif extension == "JGUM":
    mn.saveGUM(filename)
  elif extension == "BGUM":
    mn.saveGUM(filename, binary=True)
  elif extension == "PKL":
    _gum_pickle_save(mn, filename)
  else:
    raise InvalidArgument("extension " + filename.split('.')[-1] + " unknown. Please use among " + availableMRFExts())

def fastMRF(structure: str, domain: int | str = "[2]") -> MarkovRandomField:
  """
  Create a Markov random field with a modified dot-like syntax which specifies:
      - the structure 'a-b-c;b-d;c-e;' where each chain 'a-b-c' specifies a factor,
      - the type of the variables with different syntax (cf documentation),
      - names possibly between single quotes (``"'Visit Asia'--X"``).

  Parameters
  ----------
  structure : str
          the string containing the specification
  domain : int | str
          the default domain size (int) or domain specification (str) for variables (default is "[2]"

  Returns
  -------
  pyagrum.MarkovRandomField
          the resulting Markov random field
  """
  return MarkovRandomField.fastPrototype(structure, domain)


%}
