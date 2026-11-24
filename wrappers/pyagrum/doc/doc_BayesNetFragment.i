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







%feature("docstring") gum::BayesNetFragment
"
BayesNetFragment represents a part of a Bayesian network (subset of nodes). By default, the arcs and the CPTs are the same as the BN but local CPTs can be build to express different local dependencies. All the non local CPTs are not copied. Therefore a BayesNetFragment is a light object.

BayesNetFragment(BayesNet bn) -> BayesNetFragment
    Parameters:
      - **bn** (`pyagrum.BayesNet`) -- the bn refered by the fragment
"

%feature("docstring") gum::BayesNetFragment::checkConsistency
"
If a variable is added to the fragment but not its parents, there is no CPT consistant for this variable. This function checks the consistency for a variable of for all.

Parameters
----------
n : int, str (optional)
    the id or the name of the variable. If no argument, the function checks all the variables.

Returns
-------
boolean
    True if the variable(s) is consistant.

Raises
------
  pyagrum.NotFound
  if the node is not found.
"

%feature("docstring") gum::BayesNetFragment::installAscendants
"
Add the variable and all its ascendants in the fragment. No inconsistant node are created.

Parameters
----------
n : int, str
    the id or the name of the variable.

Raises
------
  pyagrum.NotFound
  if the node is not found.
"

%feature("docstring") gum::BayesNetFragment::installCPT
"
Install a local CPT for a node. Doing so, it changes the parents of the node in the fragment.

Parameters
----------
n : int, str
    the id or the name of the variable.
pot : Tensor
  the Tensor to install

Raises
------
pyagrum.NotFound
  if the node is not found.
"

%feature("docstring") gum::BayesNetFragment::installMarginal
"
Install a local marginal for a node. Doing so, it removes the parents of the node in the fragment.

Parameters
----------
n : int, str
    the id or the name of the variable.
pot : Tensor
  the Tensor (marginal) to install

Raises
------
pyagrum.NotFound
  if the node is not found.
"

%feature("docstring") gum::BayesNetFragment::installNode
"
Add a node to the fragment. The arcs that can be added between installed nodes are created.
No specific CPT are created. Then either the parents of the node are already in the fragment
and the node is consistant, or the parents are not in the fragment and the node is not consistant.

Parameters
----------
n : int, str
    the id or the name of the variable.

Raises
------
pyagrum.NotFound
  if the node is not found.
"

%feature("docstring") gum::BayesNetFragment::isInstalledNode
"
Check if a node is in the fragment

Parameters
----------
n : int | str
    the id or the name of the variable.

Returns
-------
bool
    True if the node is installed in the fragment

Raises
------
pyagrum.NotFound
    if the name is not the name of a variable of the Bayesian network
"

%feature("docstring") gum::BayesNetFragment::uninstallCPT
"
Remove a local CPT. The fragment can become inconsistant.

Parameters
----------
n : int, str
    the id or the name of the variable.

Raises
------
pyagrum.NotFound
  if the node is not found.
"

%feature("docstring") gum::BayesNetFragment::uninstallNode
"
Remove a node from the fragment. The fragment can become inconsistant.

Parameters
----------
n : int, str
    the id or the name of the variable.

Raises
------
pyagrum.NotFound
  if the node is not found.
"

%feature("docstring") gum::BayesNetFragment::toBN
"
Create a BayesNet from a fragment.

Raises
------
pyagrum.OperationNotAllowed
  if the fragment is not consistent.
"

%feature("docstring") gum::BayesNetFragment::idFromName
"
Returns a variable's id given its name in the graph.

Parameters
----------
name : str
    The variable's name from which the id is returned.

Notes
-----
  A convenient shortcut for ``g.variableFromName(name)`` is ``g[name]``.

Returns
-------
int :
    The variable's node id.

Raises
------
pyagrum.NotFound
    If name does not match a variable in the graph
"

%feature("docstring") gum::BayesNetFragment<double>::whenArcAdded
"
Internal callback invoked when an arc is added to the referenced BayesNet.

Parameters
----------
src : object
    the event source
from : int
    the tail node id
to : int
    the head node id
"

%feature("docstring") gum::BayesNetFragment<double>::whenArcDeleted
"
Internal callback invoked when an arc is removed from the referenced BayesNet.

Parameters
----------
src : object
    the event source
from : int
    the tail node id
to : int
    the head node id
"

%feature("docstring") gum::BayesNetFragment<double>::whenNodeAdded
"
Internal callback invoked when a node is added to the referenced BayesNet.

Parameters
----------
src : object
    the event source
id : int
    the id of the new node
"

%feature("docstring") gum::BayesNetFragment<double>::whenNodeDeleted
"
Internal callback invoked when a node is removed from the referenced BayesNet.

Parameters
----------
src : object
    the event source
id : int
    the id of the deleted node
"
