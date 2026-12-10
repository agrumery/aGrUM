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







%feature("docstring") gum::LabelizedVariable
"
LabelizedVariable is a discrete random variable with a customizable sequence of labels.

LabelizedVariable(aName, aDesc, labels) -> LabelizedVariable
    Parameters:
        - **aName** (str) -- the name of the variable
        - **aDesc** (str) -- the description of the variable
        - **labels** (list of str) -- the labels to create (an empty list gives an empty variable); the only
          argument that can be given by keyword: ``LabelizedVariable(aName, aDesc, labels=[...])``

LabelizedVariable(aLDRV) -> LabelizedVariable
    Parameters:
        - **aLDRV** (`pyagrum.LabelizedVariable`) -- The `pyagrum.LabelizedVariable` that will be copied

Raises
------
TypeError
  if an argument other than ``labels`` is given by keyword
pyagrum.InvalidArgument
  if the name is empty or has an ASCII control character (a new line, a tabulation...)
pyagrum.InvalidArgument
  if a label has an ASCII control character (a new line, a tabulation...); an empty label is accepted

Warnings
--------
``LabelizedVariable(aName, aDesc='', nbrLabel=2)`` is deprecated after 3.5.0. With ``nbrLabel`` different from 0, it
returns ``RangeVariable(aName, aDesc, nbrLabel)`` (the values ``0``, ..., ``nbrLabel-1``, with the same labels): use
`pyagrum.RangeVariable`, or `pyagrum.LabelizedVariable` with a list of labels. With ``nbrLabel=0``, it returns an
empty variable: use ``LabelizedVariable(aName, aDesc, [])``.
"

%feature("docstring") gum::LabelizedVariable::changeLabel
"
Change the label at the specified index

Parameters
----------
pos : int
    the index of the label to be changed
aLabel : str
    the label to be added to the labelized variable

Raises
------
pyagrum.DuplicateElement
  If the variable already contains the new label
pyagrum.OutOfBounds
  If the index is greater than the size of the variable

Raises
------
pyagrum.InvalidArgument
  if a label has an ASCII control character (a new line, a tabulation...); an empty label is accepted
"

%feature("docstring") gum::LabelizedVariable::eraseLabels
"
Erase all the labels from the variable.
"

%feature("docstring") gum::LabelizedVariable::isLabel
"
Indicates whether the variable already has the label passed in argument

Parameters
----------
aLabel : str
    the label to be tested

Returns
-------
bool
    True if the label already exists
"

%feature("docstring") gum::LabelizedVariable::domain
"
Returns
-------
str
    the domain of the variable as a string
"

%feature("docstring") gum::LabelizedVariable::posLabel
"
Return the position (index) of a label in the variable's domain.

Parameters
----------
label : str
    the label to look up

Returns
-------
int
    the index of the label in the domain

Raises
------
pyagrum.NotFound
    if the label does not exist in the domain
"

%feature("docstring") gum::LabelizedVariable::toFast
"
Return the variable description in fast syntax (e.g. ``name{val1|val2|...}``).

The name is written between single quotes if it would not be read back as is otherwise (see
`pyagrum.quoteFastName`, and its warning about the saved files): ``'X-ray'{yes|no}``.

Returns
-------
str
    fast-syntax string representation
"

%feature("docstring") gum::LabelizedVariable::clone
"
Returns
-------
pyagrum.LabelizedVariable
    a copy of the LabelizedVariable
"
