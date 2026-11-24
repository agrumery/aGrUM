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







%feature("docstring") gum::DAG
"
DAG represents a Directed Acyclic Graph.

DAG() -> DAG
    default constructor

DAG(src) -> DAG
    Parameters:
        - **src** (`pyagrum.DAG`) -- the DAG to copy

DAG(src) -> DAG
    Parameters:
        - **src** (`pyagrum.DiGraph`) -- a directed graph without directed cycle (for a mixed graph, only its arcs are copied)

    Raises:
        - **pyagrum.InvalidDirectedCycle** -- if src has a directed cycle
"

%feature("docstring") gum::DAG::addArc
"
Add an arc from tail to head.

Parameters
----------
tail : int
  the id of the tail node
head : int
  the id of the head node

Raises
------
  pyagrum.InvalidNode
    If head or tail does not belong to the graph nodes.
  pyagrum.InvalidDirectedCycle
    If a cycle is detected

"

%feature("docstring") gum::DAG::addNode
"
Returns
-------
int
  the new NodeId
"

%feature("docstring") gum::DAG::addNodes
"
Add a set of n nodes.

Parameters
----------
n : int
  the number of nodes to add.

Returns
-------
Set of int
  the new ids
"

%feature("docstring") gum::DAG::addNodeWithId
"
Add a node by choosing a new NodeId.

Parameters
----------
id : int
  The id of the new node

Raises
------
  pyagrum.DuplicateElement
  If the given id is already used
"

%feature("docstring") gum::DAG::arcs
"
Returns the set of arcs in the graph.

Returns
-------
Set
    the set of the arcs
"

%feature("docstring") gum::DAG::children
"
Parameters
----------
id : int
  the id of the parent

Returns
-------
Set
    the set of all the children
"

%feature("docstring") gum::DAG::clear
"
Remove all the nodes and arcs from the graph.
"

%feature("docstring") gum::DAG::empty
"
Check if the graph is empty.

Returns
-------
bool
    True if the graph is empty
"

%feature("docstring") gum::DAG::emptyArcs
"
Check if the graph doesn't contains arcs.

Returns
-------
bool
    True if the graph doesn't contains arcs
"

%feature("docstring") gum::DAG::eraseArc
"
Erase the arc between n1 and n2.

Parameters
----------
n1 : int
    the id of the tail node
n2 : int
    the id of the head node
"
%feature("docstring") gum::DAG::eraseChildren
"
Erase the arcs heading to the node's children.

Parameters
----------
n : int
    the id of the parent node
"

%feature("docstring") gum::DAG::eraseNode
"
Erase the node and all the related arcs.

Parameters
----------
id : int
    the id of the node
"

%feature("docstring") gum::DAG::eraseParents
"
Erase the arcs coming to the node.

Parameters
----------
n : int
    the id of the child node
"

%feature("docstring") gum::DAG::existsArc
"
Check if an arc exists between n1 and n2.

Parameters
----------
n1 : int
    the id of the tail node
n2 : int
    the id of the head node

Returns
-------
bool
    True if the arc exists
"

%feature("docstring") gum::DAG::existsNode
"
Check if a node with a certain id exists in the graph.

Parameters
----------
id : int
    the checked id

Returns
-------
bool
    True if the node exists
"

%feature("docstring") gum::DAG::nodes
"
Returns
-------
set
    the set of ids
"

%feature("docstring") gum::DAG::parents
"
Parameters
----------
id : int
    The id of the child node

Returns
-------
Set
    the set of the parents ids.
"

%feature("docstring") gum::DAG::size
"
Returns
-------
int
    the number of nodes in the graph
"

%feature("docstring") gum::DAG::sizeArcs
"
Returns
-------
int
    the number of arcs in the graph
"

%feature("docstring") gum::DAG::toDot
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

%feature("docstring") gum::DAG::topologicalOrder
"
Returns
-------
List
    the list of the nodes Ids in a topological order

Raises
------
pyagrum.InvalidDirectedCycle
  If this graph contains cycles
"

%feature("docstring") gum::DAG::hasDirectedPath
"
Check if a directed path exists between from and to.

Parameters
----------
from : int
    the id of the first node of the (possible) path
to : int
    the id of the last node of the (possible) path

Returns
-------
bool
    True if the directed path exists
"

%feature("docstring") gum::DAG::dSeparation
"
Check if the sets of nodes X and Y are d-separated (by the set of nodes Z if given) in the DAG.

Parameters
----------
X : int | sequence of int
  a sequence of node ids (int) or a single node id (int)
Y : int | sequence of int
  a sequence of node ids (int) or a single node id (int)
Z : int | sequence of int (optional)
  a sequence of node ids (int) or a single node id (int)
Returns
-------
bool
  True if X and Y are d-separated (by Z if given), False otherwise.

Raises
------
pyagrum.InvalidArgument
  if X and Y are not disjoint
pyagrum.InvalidNode
  if a node of X, Y or Z is not a node of the DAG

See Also
--------
pyagrum.graph.separation : the separation criterion of each kind of graph
"


%feature("docstring") gum::DAG::ancestors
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

%feature("docstring") gum::DAG::descendants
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

%feature("docstring") gum::DAG::moralGraph
"
Returns the moral graph of the DAG, formed by adding edges between all pairs of nodes that have a common child, and then making all edges in the graph undirected.

Returns
-------
pyagrum.UndiGraph
    The moral graph
"

%feature("docstring") gum::DAG::moralizedAncestralGraph
"
Compute the moralized ancestral graph of the nodes from the DAG.

Parameters
----------
nodes : iterable of int
  the node ids (a set, a list...; a single node id is given as ``{id}``)
Returns
-------
pyagrum.UndiGraph
  the moralized ancestral graph of the nodes from the DAG.
"
%feature("docstring") gum::DAG::minimalCondSet
"
Return a minimal conditioning set of a target given source nodes in the DAG.

Parameters
----------
target : int | str | list[int | str]
    the target node id(s) or name(s)
soids : list[int | str]
    the list of source node ids or names

Returns
-------
set[int]
    the minimal conditioning set (as node ids)
"
