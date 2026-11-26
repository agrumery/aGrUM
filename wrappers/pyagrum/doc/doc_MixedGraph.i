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







%feature("docstring") gum::MixedGraph
"
MixedGraph represents a graph with both arcs and edges.

MixedGraph() -> MixedGraph
    default constructor

MixedGraph(src) -> MixedGraph
    Parameters:
        - **src** (`pyagrum.MixedGraph`) --the MixedGraph to copy
"

%feature("docstring") gum::MixedGraph::addNode
"
Returns
-------
int
  the new NodeId
"

%feature("docstring") gum::MixedGraph::mixedOrientedPath
"
Parameters
----------
node1 : int
    the id from which the path begins
node2 : int
    the id to which the path ends

Returns
-------
list[int] or None
     a path from node1 to node2, using edges and/or arcs (following the direction of the arcs), or None if no path exists.
"

%feature("docstring") gum::MixedGraph::mixedUnorientedPath
"
Parameters
----------
node1 : int
    the id from which the path begins
node2 : int
    the id to which the path ends

Returns
-------
list[int] or None
     a path from node1 to node2, using edges and/or arcs (not necessarily following the direction of the arcs), or None if no path exists.

"


%feature("docstring") gum::MixedGraph::addEdge
"
Insert a new edge into the graph.

Parameters
----------
n1 : int
  the id of one node of the new inserted edge
n2 : int
  the id of the other node of the new inserted edge

Raises
------
  pyagrum.InvalidNode
    If n1 or n2 does not belong to the graph nodes.
"

%feature("docstring") gum::MixedGraph::addNodeWithId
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

%feature("docstring") gum::MixedGraph::addNodes
"
Add n nodes.

Parameters
----------
n : int
  the number of nodes to add.

Returns
-------
Set of int
  the new ids
"

%feature("docstring") gum::MixedGraph::empty
"
Check if the graph is empty.

Returns
-------
bool
    True if the graph is empty
"

%feature("docstring") gum::MixedGraph::emptyEdges
"
Check if the graph doesn't contains edges.

Returns
-------
bool
    True if the graph doesn't contains edges
"

%feature("docstring") gum::MixedGraph::eraseEdge
"
Erase the edge between n1 and n2.

Parameters
----------
n1 : int
  the id of the tail node
n2 : int
  the id of the head node
"

%feature("docstring") gum::MixedGraph::eraseNeighbours
"
Erase all the edges adjacent to a given node.

Parameters
----------
n : int
  the id of the node
"


%feature("docstring") gum::MixedGraph::existsEdge
"
Check if an edge exists between n1 and n2.

Parameters
----------
n1 : int
  the id of one extremity of the edge
n2 : int
  the id of the other extremity if tge edge

Returns
-------
bool
    True if the arc exists
"

%feature("docstring") gum::MixedGraph::existsNode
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


%feature("docstring") gum::MixedGraph::size
"
Returns
-------
int
    the number of nodes in the graph
"

%feature("docstring") gum::MixedGraph::sizeEdges
"
Returns
-------
int
    the number of edges in the graph
"

%feature("docstring") gum::MixedGraph::toDot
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


%feature("docstring") gum::MixedGraph::emptyArcs
"
Check if the graph doesn't contains arcs.

Returns
-------
bool
    True if the graph doesn't contains arcs
"

%feature("docstring") gum::MixedGraph::eraseArc
"
Erase the arc between n1 and n2.

Parameters
----------
n1 : int
    the id of the tail node
n2 : int
    the id of the head node
"
%feature("docstring") gum::MixedGraph::eraseChildren
"
Erase the arcs heading through the node's children.

Parameters
----------
n : int
    the id of the parent node
"

%feature("docstring") gum::MixedGraph::eraseNode
"
Erase the node and all the related arcs and edges.

Parameters
----------
id : int
    the id of the node
"

%feature("docstring") gum::MixedGraph::eraseParents
"
Erase the arcs coming to the node.

Parameters
----------
n : int
    the id of the child node
"

%feature("docstring") gum::MixedGraph::existsArc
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

%feature("docstring") gum::MixedGraph::hasDirectedPath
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

%feature("docstring") gum::MixedGraph::sizeArcs
"
Returns
-------
int
    the number of arcs in the graph
"

%feature("docstring") gum::MixedGraph::connectedComponents
"
Returns the weakly connected components of the mixed graph (following both
arcs and undirected edges in both directions).

Each node is mapped to the index of its component: 0, 1, ..., (number of components - 1), numbered in the order
in which the components are found.

Returns
-------
dict[int, int]
    mapping node id → index of its component

See Also
--------
connectedComponentsList : returns a dict[int, set[int]] grouping nodes by component
connectedComponentsCount : returns the number of components
"

%feature("docstring") gum::MixedGraph::boundary
"
Boundary are neighbours (not oriented), children and parents

Parameters
----------
id : int
    the id of the node

Returns
-------
set
    the set of node ids.
"

%feature("docstring") gum::MixedGraph::chainComponents
"
Return the chain components of the graph.

Each node is mapped to the index of its component: 0, 1, ..., (number of components - 1), numbered in the order
in which the components are found.

Returns
-------
dict[int, int]
    mapping node id → index of its component
"

%feature("docstring") gum::MixedGraph::ancestors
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

%feature("docstring") gum::MixedGraph::descendants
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

%feature("docstring") gum::MixedGraph::addArc
"
Add an arc from n1 to n2.

Parameters
----------
n1 : int
    the id of the tail node
n2 : int
    the id of the head node

Raises
------
pyagrum.InvalidNode
    If n1 or n2 does not belong to the graph nodes.
"

%feature("docstring") gum::MixedGraph::arcs
"
Returns the set of arcs in the graph.

Returns
-------
set
    the set of the arcs
"

%feature("docstring") gum::MixedGraph::chainComponent
"
Return the chain component containing a given node.

The chain component of a node in a mixed graph is the set of nodes reachable via undirected edges from that node.

Parameters
----------
id : int
    the id of the node

Returns
-------
set[int]
    the set of node ids in the same chain component
"

%feature("docstring") gum::MixedGraph::children
"
Parameters
----------
id : int
    the id of the parent node

Returns
-------
Set
    the set of all the children ids
"

%feature("docstring") gum::MixedGraph::edges
"
Returns
-------
List
    the list of the edges
"

%feature("docstring") gum::MixedGraph::hasMixedOrientedPath
"
Check if there is an oriented path from node1 to node2 in the mixed graph (following arc directions).

Parameters
----------
node1 : int
    the id of the start node
node2 : int
    the id of the end node

Returns
-------
bool
    True if such a path exists
"

%feature("docstring") gum::MixedGraph::neighbours
"
Parameters
----------
id : int
    the id of the checked node

Returns
-------
Set
    the set of node ids linked to the given node by an edge
"

%feature("docstring") gum::MixedGraph::parents
"
Parameters
----------
id : int
    the id of the child node

Returns
-------
Set
    the set of parent node ids
"
