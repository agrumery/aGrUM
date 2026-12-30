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







%ignore gum::Instantiation::actAsSlave;
%ignore gum::Instantiation::addWithMaster;
%ignore gum::Instantiation::eraseWithMaster;
%ignore gum::Instantiation::forgetMaster;
%ignore gum::Instantiation::isMaster;
%ignore gum::Instantiation::synchronizeWithMaster;
%ignore gum::Instantiation::valFromPtr;

%ignore gum::Instantiation::reorder(const Sequence< const DiscreteVariable* >&);
%ignore gum::Instantiation::reorder(const std::vector< std::string >&);

// In-place operators return *this and SAFE_REFERENCE_RESULT (gum_typemaps.i) returns the calling Python object: SWIG's
// default for them (disown self, own the result) would leave that object without owner (never deleted).
%nodelobject gum::Instantiation::operator+=;
%nodelobject gum::Instantiation::operator-=;
%feature("new", "0") gum::Instantiation::operator+=;
%feature("new", "0") gum::Instantiation::operator-=;

%extend gum::Instantiation {
  // variables, names or both; as in C++, what is not in the instantiation is ignored
  void reorder(PyObject* v) {
    gum::Sequence< const gum::DiscreteVariable* > order;

    PyAgrumHelper::PyOwnedRef iter(PyObject_GetIter(v));
    if (iter.get() == NULL) throw PythonErrorAlreadySet();
    while (PyObject* next = PyIter_Next(iter.get())) {
      PyAgrumHelper::PyOwnedRef item(next);
      void* ptr = nullptr;
      if (SWIG_IsOK(SWIG_ConvertPtr(item.get(), &ptr, $descriptor(gum::DiscreteVariable*), 0)) && ptr != nullptr) {
        order.insert(reinterpret_cast< const gum::DiscreteVariable* >(ptr));
        continue;
      }
      PyErr_Clear();
      const std::string name = PyAgrumHelper::stringFromPyObject(item.get());
      if (name == "") {
        PyErr_SetString(PyExc_TypeError, "arg must be a list of variables or names");
        throw PythonErrorAlreadySet();
      }
      for (const auto var: self->variablesSequence())
        if (var->name() == name) order.insert(var);
    }
    if (PyErr_Occurred()) throw PythonErrorAlreadySet();   // the iteration raised
    self->reorder(order);
  }

  void setMutable() {
    self->forgetMaster();
  }

%pythoncode {
  def isMutable(self) -> bool:
    """
    Check whether this Instantiation is a slave of another object: use ``isSlave`` instead.

    Warnings
    --------
    Deprecated after 3.4.0 (the name is misleading: it gives True for a slave, which is not independently mutable),
    use ``isSlave`` instead.

    Returns
    -------
    bool
      True if the Instantiation is a slave
    """
    import warnings

    warnings.warn("isMutable is deprecated after 3.4.0, use isSlave instead", DeprecationWarning, stacklevel=2)
    return self.isSlave()
}

  PyAgrumInstDict* todict(bool withLabels=false) const {
    return PyAgrumHelper::instantiationToDict(*self,withLabels);
  }


  void _cppfromdict(PyObject* dict) {
    if (!PyDict_Check(dict)) {
      GUM_ERROR(gum::InvalidArgument, "Argument is not a dictionary")
    }

    gum::HashTable< std::string, const gum::DiscreteVariable* > namesToVars;
    for (gum::Idx i = 0; i < self->nbrDim(); i++)
      namesToVars.insert(self->variable(i).name(), &(self->variable(i)));

    PyObject *key, *value;
    Py_ssize_t pos = 0;
    while (PyDict_Next(dict, &pos, &key, &value)) {
      std::string name = PyAgrumHelper::stringFromPyObject(key);
      gum::Idx    v;
      if (name == "") {
        GUM_ERROR(gum::InvalidArgument, "A key is not a string")
      }
      if (namesToVars.exists(name)) {
        if (!PyIndex_Check(value)) {   // neither an int nor an integer of numpy
          std::string label = PyAgrumHelper::stringFromPyObject(value);
          if (label == "") {
            GUM_ERROR(gum::InvalidArgument,
                      "A value is neither an int or a string");
          }
          v = namesToVars[name]->index(label);  // may throw gum::OutOfBounds
        } else {
          PyAgrumHelper::PyOwnedRef index(PyNumber_Index(value));
          if (index.get() == nullptr) throw PythonErrorAlreadySet();
          const long val = PyAgrumHelper::longFromPyObject(index.get());
          if (val < 0)
            GUM_ERROR(gum::InvalidArgument,
                      "The value " << val << " is not in the domain of " << name)
          v = gum::Idx(val);
        }
        if (v >= namesToVars[name]->domainSize()) {
          GUM_ERROR(gum::InvalidArgument,
                    "The value " << v << " is not in the domain of " << name);
        }
        self->chgVal(*namesToVars[name], v);
      }
    }
  }

%pythoncode {
  def fromdict(self, dict: object) -> None:
    r"""

    Change the values in an instantiation from a dictionary ``{variable_name:value}`` where value can be a position (an int or an integer of numpy) or a label (string).

    If a variable_name does not occur in the instantiation, nothing is done.

    Warnings
    --------
        OutOfBounds raised if a value cannot be found.

    """
    self._cppfromdict(dict)
    return self

  def __setitem__(self,key,item):
    self.chgVal(key,item)

  def __getitem__(self,key):
    return self.val(self.variable(key))

  def variablesSequence(self):
    """
    Returns
    -------
    list
        a list containing the sequence of variables
    """
    varlist = []
    for i in range(0, self.nbrDim()):
        varlist.append(self.variable(i))
    return varlist

  def addVarsFromModel(self,model,names):
    r"""
    From a graphical model, add all the variable whose names are in the iterable

    Parameters
    ----------
    model : pyagrum.GraphicalModel
    a (discrete) graphical model such as Bayesian network, Markov random field, Influence Diagram, etc.

    names : iterable of strings
    a list/set/etc of names of variables (as string)

    Returns
    -------
    pyagrum.Instantiation
    the current instantiation (self) in order to chain methods.
    """
    for name in names:
      self.add(model.variable(name))
    return self

  def loopIn(self):
      """
      Generator to iterate on an Instantiation.

      Yield an `pyagrum.Instantiation` (copy of self) that iterates over all the possible values for the Instantiation.
      """
      J=Instantiation(self)
      J.setFirst()
      while not J.end():
          yield(J)
          J.inc()
      J.setLast()
      return
  }
};

%pythonappend gum::Instantiation::add %{
  # the C++ Instantiation refers to the variable: keep it alive (a copy may still use it after an erase)
  self.__dict__.setdefault("_list_vars", []).append(v)
  return self
%}

// An Instantiation built on a Tensor (or copied from another Instantiation) refers to its variables: it keeps that
// object alive (gum.Instantiation(gum.fastBN("A->B").cpt("B")) would otherwise refer to destroyed variables).
%pythonappend gum::Instantiation::Instantiation %{
  if args:
    self._owner = args[0]
%}
