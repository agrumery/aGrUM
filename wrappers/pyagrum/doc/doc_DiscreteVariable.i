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







%feature("docstring") gum::DiscreteVariable
"
DiscreteVariable is the (abstract) base class for discrete random variables.
"

%feature("docstring") gum::DiscreteVariable::clone
"
Returns
-------
  pyagrum.DiscreteVariable
    a copy of the DiscreteVariable
"

%feature("docstring") gum::DiscreteVariable::domain
"
Returns
-------
str
    the domain of the variable
"

%feature("docstring") gum::DiscreteVariable::stype
"
Returns
-------
str
    a description of its type
"

%feature("docstring") gum::DiscreteVariable::domainSize
"
Returns
-------
int
    the number of modalities in the variable domain
"

%feature("docstring") gum::DiscreteVariable::empty
"
Returns
-------
bool
    True if the domain size < 2
"

%feature("docstring") gum::DiscreteVariable::index
"
Parameters
----------
label : str
    a label

Returns
-------
int
    the index of the label
"

%feature("docstring") gum::DiscreteVariable::label
"
Parameters
----------
i : int
    the index of the label we wish to return

Returns
-------
str
    the label at the given index

Raises
------
pyagrum.OutOfBounds
    If the variable does not contain the label
"

%feature("docstring") gum::DiscreteVariable::labels
"
Returns
-------
tuple
    a tuple containing the labels
"

%feature("docstring") gum::DiscreteVariable::numerical
"
Parameters
----------
index : int
    an index

Returns
-------
float
    the numerical representation of the value at the given index
"

%feature("docstring") gum::DiscreteVariable::toDiscretizedVar
"
Returns
-------
pyagrum.DiscretizedVariable
    the discretized variable

Raises
------
pyagrum.RuntimeError
    If the variable is not a DiscretizedVariable
"

%feature("docstring") gum::DiscreteVariable::toLabelizedVar
"
Returns
-------
pyagrum.LabelizedVariable
    the labelized variable

Raises
------
pyagrum.RuntimeError
    If the variable is not a LabelizedVariable
"

%feature("docstring") gum::DiscreteVariable::toRangeVar
"
Returns
-------
pyagrum.RangeVariable
    the range variable

Raises
------
pyagrum.RuntimeError
    If the variable is not a RangeVariable
"

%feature("docstring") gum::DiscreteVariable::toStringWithDescription
"
Returns
-------
str
    a description of the variable
"

%feature("docstring") gum::DiscreteVariable::varType
"
returns the type of variable

Returns
-------
int :
    the type of the variable.

    0: DiscretizedVariable, 1: LabelizedVariable, 2: IntegerVariable, 3: NumericalDiscreteVariable, 4: RangeVariable
"

%feature("docstring") gum::DiscreteVariable::isNumerical
"
Returns True if the variable has a meaningful numerical representation, i.e. it is not a LabelizedVariable.

Returns
-------
bool
    True for DiscretizedVariable, IntegerVariable, NumericalDiscreteVariable and RangeVariable; False for LabelizedVariable.
"

%feature("docstring") gum::DiscreteVariable::asLabelizedVar
"
Returns a copy of the variable as a `pyagrum.LabelizedVariable`.

No conversion is done: the variable must already be a `pyagrum.LabelizedVariable`. Changing the copy does not change the
original variable.

Returns
-------
pyagrum.LabelizedVariable
  a copy of the variable

Raises
------
pyagrum.OperationNotAllowed
  if the variable is not a `pyagrum.LabelizedVariable`
"

%feature("docstring") gum::DiscreteVariable::asRangeVar
"
Returns a copy of the variable as a `pyagrum.RangeVariable`.

No conversion is done: the variable must already be a `pyagrum.RangeVariable`. Changing the copy does not change the
original variable.

Returns
-------
pyagrum.RangeVariable
  a copy of the variable

Raises
------
pyagrum.OperationNotAllowed
  if the variable is not a `pyagrum.RangeVariable`
"

%feature("docstring") gum::DiscreteVariable::asIntegerVar
"
Returns a copy of the variable as a `pyagrum.IntegerVariable`.

No conversion is done: the variable must already be a `pyagrum.IntegerVariable`. Changing the copy does not change the
original variable.

Returns
-------
pyagrum.IntegerVariable
  a copy of the variable

Raises
------
pyagrum.OperationNotAllowed
  if the variable is not a `pyagrum.IntegerVariable`
"

%feature("docstring") gum::DiscreteVariable::asNumericalDiscreteVar
"
Returns a copy of the variable as a `pyagrum.NumericalDiscreteVariable`.

No conversion is done: the variable must already be a `pyagrum.NumericalDiscreteVariable`. Changing the copy does not change the
original variable.

Returns
-------
pyagrum.NumericalDiscreteVariable
  a copy of the variable

Raises
------
pyagrum.OperationNotAllowed
  if the variable is not a `pyagrum.NumericalDiscreteVariable`
"

%feature("docstring") gum::DiscreteVariable::asDiscretizedVar
"
Returns a copy of the variable as a `pyagrum.DiscretizedVariable`.

No conversion is done: the variable must already be a `pyagrum.DiscretizedVariable`. Changing the copy does not change the
original variable.

Returns
-------
pyagrum.DiscretizedVariable
  a copy of the variable

Raises
------
pyagrum.OperationNotAllowed
  if the variable is not a `pyagrum.DiscretizedVariable`
"

%feature("docstring") gum::DiscreteVariable::closestIndex
"
For numerical discrete variables (all except `pyagrum.LabelizedVariable`), this method returns the index of the closest value to a given float value in the variable's domain.

Parameters
----------
val : float
  the value for which we want to find the closest index
Returns
-------
int
  the index of the closest value to ``value`` in the variable's domain

Raises
------
pyagrum.NotImplementedYet
  if the variable is not numerical discrete (i.e., if it is a `pyagrum.LabelizedVariable`).
"

%feature("docstring") gum::DiscreteVariable::draw
"
Draw a random index from the variable's domain.

Returns
-------
int
    the index of the drawn value
"

%feature("docstring") gum::DiscreteVariable::closestLabel
"
For numerical discrete variables (all except `pyagrum.LabelizedVariable`), this method returns the label of the closest value to a given float value in the variable's domain.

Parameters
----------
val : float
  the value for which we want to find the closest index
Returns
-------
str
  the label of the closest value to ``val`` in the variable's domain

Raises
------
pyagrum.NotImplementedYet
  if the variable is not numerical discrete (i.e., if it is a `pyagrum.LabelizedVariable`).
"

%feature("docstring") gum::DiscreteVariable::toFast
"
Return the variable description in fast syntax (e.g. ``name{val1|val2|...}``, ``name[min,max]``...).

The name is written between single quotes if it would not be read back as is otherwise (see
`pyagrum.quoteFastName`, and its warning about the saved files): ``'X-ray'{yes|no}``.

Returns
-------
str
    fast-syntax string representation
"
