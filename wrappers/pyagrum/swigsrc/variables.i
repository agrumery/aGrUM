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







// the storage of a variable in the GUM format (CTBN): private functions
%rename(_variableToGumJson) gum::detail::variableToGumJsonText;
%rename(_variableFromGumJson) gum::detail::variableFromGumJsonText;

%rename ( index ) gum::DiscretizedVariable<double>::index(const double& tick) const;
%ignore **::ticksAsDoubles() const;

// the indices of numbers: DiscreteVariable.indexes (below)
%ignore gum::DiscretizedVariable<double>::indexes(std::span<const double> values) const;
%{
#include "extensions/PythonBuffer.h"
%}

// LabelizedVariable(name, desc, nbrLabel) is deprecated after 3.5.0 and not wrapped. In Python, the deprecated forms
// emit a DeprecationWarning (__new__): (name), (name, desc) and (name, desc, n) with n != 0 return
// RangeVariable(name, desc, n); (name, desc, 0) is still an empty LabelizedVariable (use (name, desc, [])).
// Only the labels can be given by keyword (name, desc, labels=[...]): any other keyword raises TypeError (__init__,
// which replaces the one of SWIG: the constructor is overloaded, %feature("shadow") would be ignored).
// SWIG makes one declaration per default argument: the three are ignored.
%ignore gum::LabelizedVariable::LabelizedVariable(std::string_view aName,
                                                  std::string_view aDesc,
                                                  const Size       nbrLabel);
%ignore gum::LabelizedVariable::LabelizedVariable(std::string_view aName, std::string_view aDesc);
%ignore gum::LabelizedVariable::LabelizedVariable(std::string_view aName);
%pythoncode %{
def _isNumberOfLabels(n):
  """The (deprecated) number of labels of LabelizedVariable(name, desc, nbrLabel): an int, not a bool."""
  import numbers

  return isinstance(n, numbers.Integral) and not isinstance(n, bool)
%}
%extend gum::LabelizedVariable {
  %pythoncode %{
    def __new__(cls, *args, **kwargs):
      import warnings

      if kwargs or not (len(args) in (1, 2, 3) and all(isinstance(a, str) for a in args[:2])):
        return super().__new__(cls)
      if len(args) < 3 or _isNumberOfLabels(args[2]):
        if len(args) == 3 and args[2] == 0:
          warnings.warn(
            "LabelizedVariable(name, desc, 0) is deprecated after 3.5.0, use LabelizedVariable(name, desc, []) for an "
            "empty variable",
            DeprecationWarning,
            stacklevel=2,
          )
          return super().__new__(cls)
        warnings.warn(
          "LabelizedVariable(name, desc, nbrLabel) is deprecated after 3.5.0, use RangeVariable(name, desc, n) or "
          "LabelizedVariable(name, desc, labels)",
          DeprecationWarning,
          stacklevel=2,
        )
        return RangeVariable(args[0], args[1] if len(args) > 1 else "", args[2] if len(args) > 2 else 2)
      return super().__new__(cls)

    def __init__(self, *args, **kwargs):
      if kwargs:
        if len(args) != 2 or set(kwargs) != {"labels"}:
          raise TypeError(
            "LabelizedVariable: only the labels can be given by keyword, LabelizedVariable(name, desc, labels=[...])"
          )
        args = (*args, kwargs["labels"])
      if len(args) == 3 and _isNumberOfLabels(args[2]) and args[2] == 0:   # deprecated (__new__)
        args = (args[0], args[1], [])
      _pyagrumcpp.LabelizedVariable_swiginit(self, _pyagrumcpp.new_LabelizedVariable(*args))
  %}
}

%newobject *::clone() const;

%extend gum::DiscreteVariable {
  // values is a buffer of float64, the result a bytearray of gum::Idx
  PyObject* _indexes(PyObject* values) const {
    const auto* var = dynamic_cast<const gum::DiscretizedVariable<double>*>(self);
    if (var == nullptr) GUM_ERROR(gum::OperationNotAllowed, *self << " is not a DiscretizedVariable");
    const PythonBuffer buffer(values);
    if (!buffer.isDouble) GUM_ERROR(gum::TypeError, "a buffer of float64 is expected");
    const auto res = var->indexes(buffer.numbers());
    return PyByteArray_FromStringAndSize(reinterpret_cast<const char*>(res.data()),
                                         static_cast<Py_ssize_t>(res.size() * sizeof(gum::Idx)));
  }

  %pythoncode %{
    def __iter__(self):
      """
      Iterate over the labels of the variable

      Yield
      -----
      tuple[int,str]
        The index of the label and its value
      """
      for i in range(self.domainSize()):
        yield i,self.label(i)

    def __hash__(self):
        return hash(self.name()+self.domain())

    def __getitem__(self,label):   # adding the y() function here
        return self.index(label)

    ###########
    # shortcuts for readonly API from derived classes
    ###########
    # Labelized
    def posLabel(self,s:str)->int:
      """
      Returns the index of the label ``s`` in the variable's domain (if the variable is a `pyagrum.LabelizedVariable`)

      Raises
      ------
        NotImplementedError
          If the variable is not a `pyagrum.LabelizedVariable`
        NotFoundError
          If the variable does not contain the label ``s``

      Returns
      -------
        int
          the index of the label ``s`` in the variable's domain
      """
      try:
        return self.asLabelizedVar().posLabel(s)
      except pyagrum.OperationNotAllowed:
         raise NotImplementedError(f"posLabel not implemented for {self}")
    def isLabel(self,s:str)->bool:
      """
      returns whether s is a label of the variable

      Raises
      ------
        NotImplementedError
          If the variable is not a `pyagrum.LabelizedVariable`

      Returns
      -------
        bool
          True if s is a label of the variable, False otherwise
      """
      try:
        return self.asLabelizedVar().isLabel(s)
      except pyagrum.OperationNotAllowed:
         raise NotImplementedError(f"isLabel not implemented for {self}")
    ###########
    # Range
    def belongs(self,x:int)->bool:
      """
      returns whether x belongs to the variable domain (if the variable is a `pyagrum.RangeVariable`)

      Parameters
      ----------
      x : int
          the value for which we want to know if it belongs to the variable domain

      Raises
      ------
        NotImplementedError
          If the variable is not a `pyagrum.RangeVariable`

      Returns
      -------
        bool
          True if x belongs to the variable domain, False otherwise
      """
      try:
        return self.asRangeVar().belongs(x)
      except pyagrum.OperationNotAllowed:
         raise NotImplementedError(f"belongs not implemented for {self}")
    def minVal(self)->int:
      """
      returns the minimum value of the variable domain (if the variable is a `pyagrum.RangeVariable`)

      Raises
      ------
        NotImplementedError
          If the variable is not a `pyagrum.RangeVariable`

      Returns
      -------
        int
          the minimum value of the variable domain
      """
      try:
        return self.asRangeVar().minVal()
      except pyagrum.OperationNotAllowed:
         raise NotImplementedError(f"minVal not implemented for {self}")
    def maxVal(self)->int:
      """
      returns the maximum value of the variable domain (if the variable is a `pyagrum.RangeVariable`)

      Raises
      ------
        NotImplementedError
          If the variable is not a `pyagrum.RangeVariable`

      Returns
      -------
        int
          the maximum value of the variable domain
      """
      try:
        return self.asRangeVar().maxVal()
      except pyagrum.OperationNotAllowed:
         raise NotImplementedError(f"maxVal- not implemented for {self}")
    ###########
    # NumericalDiscreteVariable and/or IntegerVariable
    def numericalDomain(self)->tuple[float,...]:
      """
      Returns the numerical domain of the variable (if the variable is a `pyagrum.NumericalDiscreteVariable`)

      Raises
      ------
        NotImplementedError
          If the variable is not a `pyagrum.NumericalDiscreteVariable`

      Returns
      -------
        tuple[float,...]
          the numerical domain of the variable
      """
      try:
        return self.asNumericalDiscreteVar().numericalDomain()
      except pyagrum.OperationNotAllowed:
         raise NotImplementedError(f"numericalDomain not implemented for {self}")

    def integerDomain(self)->tuple[int,...]:
      """
      Returns the integer domain of the variable (if the variable is a `pyagrum.IntegerVariable`)

      Raises
      ------
        NotImplementedError
          If the variable is not a `pyagrum.IntegerVariable`

      Returns
      -------
        tuple[int,...]
          the integer domain of the variable
      """
      try:
        return self.asIntegerVar().integerDomain()
      except pyagrum.OperationNotAllowed:
        raise NotImplementedError(f"isValue not implemented for {self}")

    def isValue(self,x:float)->bool:
      """
      Returns whether x is a value for the variable

      Parameters
      ----------
      x : float
          the value for which we want to know if it is a value for the variable

      Raises
      ------
        NotImplementedError
          If the variable is not a `pyagrum.NumericalDiscreteVariable` or a `pyagrum.IntegerVariable`

      Returns
      -------
        bool
          whether x is a value for the variable, i.e. whether x belongs to the variable domain
      """
      try:
        return self.asNumericalDiscreteVar().isValue(x)
      except pyagrum.OperationNotAllowed:
        try:
          return self.asIntegerVar().isValue(x)
        except pyagrum.OperationNotAllowed:
          raise NotImplementedError(f"isValue not implemented for {self}")

    ###########
    # DiscretizedVariable
    def isTick(self,x:float):
      """
      Returns whether x is a tick for the variable

      Parameters
      ----------
      x : float
          the value for which we want to know if it is a tick for the variable

      Raises
      ------
        NotImplementedError
          If the variable is not a `pyagrum.DiscretizedVariable`

      Returns
      -------
        bool
          whether x is a tick for the variable, i.e. whether x belongs to the variable's domain
      """
      try:
        return self.asDiscretizedVar().isTick(x)
      except pyagrum.OperationNotAllowed:
        raise NotImplementedError(f"isTick not implemented for {self}")
    def ticks(self)->tuple[float,...]:
      """
      Returns the ticks of the variable

      Raises
      ------
        NotImplementedError
          If the variable is not a `pyagrum.DiscretizedVariable`

      Returns
      -------
        tuple[float,...]
          the ticks of the variable, i.e. the values that belong to the variable's domain
      """
      try:
        return self.asDiscretizedVar().ticks()
      except pyagrum.OperationNotAllowed:
        raise NotImplementedError(f"ticks not implemented for {self}")
    def indexes(self, values) -> numpy.ndarray:
      """
      Returns the indices of numbers in the domain of the variable (if the variable is a `pyagrum.DiscretizedVariable`).
      They are the ones given by ``index`` for each number, but they are computed all at once.

      Parameters
      ----------
      values : array-like of float
          the numbers (one dimension)

      Raises
      ------
        NotImplementedError
          If the variable is not a `pyagrum.DiscretizedVariable`
        pyagrum.NotFound
          If a number is infinite or NaN
        pyagrum.OutOfBounds
          If the variable is not empirical and a number is out of its ticks

      Returns
      -------
        numpy.ndarray
          the index of the interval of each number (integers)
      """
      import numpy
      try:
        res = self._indexes(numpy.ascontiguousarray(values, dtype=numpy.float64))
      except pyagrum.OperationNotAllowed:
        raise NotImplementedError(f"indexes not implemented for {self}")
      return numpy.frombuffer(res, dtype=numpy.intp)
    def isEmpirical(self)->bool:
      """
      Returns whether the variable is empirical (if the variable is a `pyagrum.DiscretizedVariable`). I.e. whether its limits (max and min) are defined by data and accept any values below or above these limits, contrary to non-empirical discretized variables for which the limits are fixed and values outside of these limits are not accepted)

      Raises
      ------
        NotImplementedError
          If the variable is not a `pyagrum.DiscretizedVariable`

      Returns
      -------
        bool
          whether the variable is empirical
      """
      try:
        return self.asDiscretizedVar().isEmpirical()
      except pyagrum.OperationNotAllowed:
        raise NotImplementedError(f"isEmpirical not implemented for {self}")
    def tick(self,x:int):
      """
      Returns the x-th tick of the variable (if the variable is a `pyagrum.DiscretizedVariable`)

      Parameters
      ----------
      x : int
          the index of the tick we want to get

      Raises
      ------
        NotImplementedError
          If the variable is not a `pyagrum.DiscretizedVariable`
        pyagrum.OutOfBounds
          If x is not a valid index for the ticks of the variable

      Returns
      -------
        float
          the x-th tick of the variable
      """
      try:
        return self.asDiscretizedVar().tick(x)
      except pyagrum.OperationNotAllowed:
        raise NotImplementedError(f"tick not implemented for {self}")
    def draw(self,x):
      """
      Draw a random float value from the x-th interval of the variable (only for `pyagrum.DiscretizedVariable`).

      Parameters
      ----------
      x : int
          the index of the interval from which to draw

      Returns
      -------
      float
          a random value drawn uniformly from the x-th interval

      Raises
      ------
      NotImplementedError
          if the variable is not a `pyagrum.DiscretizedVariable`
      pyagrum.OutOfBounds
          if x is not a valid interval index
      """
      try:
        return self.asDiscretizedVar().draw(x)
      except pyagrum.OperationNotAllowed :
        raise NotImplementedError(f"draw not implemented for {self}")
  %}
}

%feature("shadow") gum::LabelizedVariable::addLabel(std::string_view aLabel) %{
def addLabel(self,*args):
    """
    Add a label with a new index (we assume that we will NEVER remove a label).

    Parameters
    ----------
    aLabel : str
        the label to be added to the labelized variable

    Returns
    -------
    pyagrum.LabelizedVariable
        the labelized variable

    Raises
    ------
      pyagrum.DuplicateElement
        If the variable already contains the label
      pyagrum.InvalidArgument
        If the label has an ASCII control character (a new line, a tabulation...); an empty label is accepted
    """
    $action(self,*args)
    return self
%}

%feature("shadow") gum::DiscretizedVariable<double>::addTick(const double& aTick) %{
def addTick(self,*args):
    """
    Parameters
    ----------
    aTick : float
        the Tick to be added

    Returns
    -------
    pyagrum.DiscretizedVariable
        the discretized variable

    Raises
    ------
      pyagrum.DuplicateElement
        If the tick is already defined
      pyagrum.DefaultInLabel
        If the tick is infinite or NaN
    """
    $action(self,*args)
    return self
%}

%feature("shadow") gum::IntegerVariable::addValue(int value) %{
def addValue(self,*args):
    """
    Add a value to the list of values for the variable.

    Parameters
    ----------
    value : int
        the new value

    Returns
    -------
    pyagrum.IntegerVariable
        the Integer variable

    Raises
    ------
      pyagrum.DuplicateElement
        If the variable already contains the value
    """
    $action(self,*args)
    return self
%}


%feature("shadow") gum::NumericalDiscreteVariable::addValue(double value) %{
def addValue(self,*args):
    """
    Add a value to the list of values for the variable.

    Parameters
    ----------
    value : float
        the new value

    Returns
    -------
    pyagrum.NumericalDiscreteVariable
        the numerical discrete variable

    Raises
    ------
      pyagrum.DuplicateElement
        If the variable already contains the value
    """
    $action(self,*args)
    return self
%}
