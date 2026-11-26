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







%feature("docstring") gum::MarkovBlanket
"
Class building the Markov blanket of a node in a graph.

The Markov blanket of level 1 of a node contains the node, its parents, its children and the other parents of its
children. The Markov blanket of level k > 1 adds the Markov blankets of level 1 of the nodes added at level k-1 (the
construction stops early when no new node is found).

MarkovBlanket(m,n,level=1) -> MarkovBlanket
    Parameters:
        - **m** (*pyagrum.DAGmodel*) -- a DAGmodel
        - **n** (int) -- a node id
        - **level** (int) -- the level of the Markov blanket (at least 1)

MarkovBlanket(m,name,level=1) -> MarkovBlanket
    Parameters:
        - **m** (*pyagrum.DAGmodel*) -- a DAGmodel
        - **name** (*str*) -- a node name
        - **level** (int) -- the level of the Markov blanket (at least 1)

Raises
------
pyagrum.InvalidArgument
    If ``level`` is lower than 1, or if the id is not a node of the model.
pyagrum.NotFound
    If no node has this name.
"

%feature("docstring") gum::MarkovBlanket::dag
"
Returns
-------
pyagrum.DAG
  a copy of the DAG
"

%feature("docstring") gum::MarkovBlanket::toDot
"
Parameters
----------
options : pyagrum.DotOptions, optional
    what is given to the drawing beyond the look of `pyagrum.config` (size, label, colors of some nodes, width of some arcs...).

Returns
-------
str
    a friendly display of the graph in DOT format
"

%feature("docstring") gum::MarkovBlanket::parents
"
Parameters
----------
norid : int | str
    the id or the name of the child node

Returns
-------
Set
    the set of the parents ids.

Raises
------
pyagrum.NotFound
    if no node of the Markov blanket has this name
"

%feature("docstring") gum::MarkovBlanket::children
"
Parameters
----------
norid : int | str
  the id or the name of the parent

Returns
-------
Set
    the set of all the children

Raises
------
pyagrum.NotFound
    if no node of the Markov blanket has this name
"

%feature("docstring") gum::MarkovBlanket::sizeArcs
"
Returns
-------
int
    the number of arcs in the graph
"

%feature("docstring") gum::MarkovBlanket::arcs
"
Returns
-------
List
    the list of the arcs
"

%feature("docstring") gum::MarkovBlanket::nodes
"
Returns
-------
set
    the set of ids
"

%feature("docstring") gum::MarkovBlanket::size
"
Returns
-------
int
    the number of nodes in the graph
"

%feature("docstring") gum::MarkovBlanket::sizeNodes
"
Returns
-------
int
    the number of nodes in the graph
"

%feature("docstring") gum::MarkovBlanket::hasSameStructure
"
Parameters
----------
pyagrum.DAGmodel
    a direct acyclic model

Returns
-------
bool
    True if all the named node are the same and all the named arcs are the same
"

%feature("docstring") gum::MarkovBlanket::ancestors
"
give the set of nodeid of ancestors of a node

Parameters
----------
norid : int | str
  the name or the id of the node

Returns
-------
set
  the set of ids of the ancestors of node ``norid``.

Raises
------
pyagrum.NotFound
  if no node has this name (a graph may have no names)
"

%feature("docstring") gum::MarkovBlanket::descendants
"
give the set of nodeid of descendants of a node

Parameters
----------
norid : int | str
  the name or the id of the node

Returns
-------
set
  the set of ids of the descendants of node ``norid``.

Raises
------
pyagrum.NotFound
  if no node has this name (a graph may have no names)
"
