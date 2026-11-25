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







%feature("docstring") JunctionTreeGenerator
"
JunctionTreeGenerator is used to generate the junction tree, the binary join tree or the elimination order of a
graph, a Bayesian network or a Markov random field.

JunctionTreeGenerator() -> JunctionTreeGenerator
    default constructor
"

%feature("docstring") JunctionTreeGenerator::junctionTree
"
Computes a junction tree for its parameters. The elimination order is chosen by heuristics that take the domain
sizes into account and, if given, the partial order.

Parameters
----------
g : pyagrum.UndiGraph
    an undirected graph: all the nodes are given the same domain size (2)

dag : pyagrum.DAG
    a DAG, triangulated through its moral graph: all the nodes are given the same domain size (2)

bn : pyagrum.BayesNet
    a Bayesian network, triangulated through its moral graph, with the domain sizes of its variables

mrf : pyagrum.MarkovRandomField
    a Markov random field, triangulated through its graph, with the domain sizes of its variables

partial_order : list[set[int | str]], optional
    a partition of all the nodes into an ordered list of sets: the nodes of the first set are eliminated
    first, then those of the second set, and so on. The nodes are given by their ids, or by their names
    for a Bayesian network or a Markov random field.

Raises
------
pyagrum.NotFound
    If the partial order does not contain all the nodes, or if a name is not the name of a variable.
pyagrum.InvalidArgument
    If the partial order is not a sequence of sets of nodes.

Returns
-------
pyagrum.CliqueGraph
    the junction tree.
"

%feature("docstring") JunctionTreeGenerator::binaryJoinTree
"
Computes a binary join tree for its parameters: a join tree in which each clique has at most 3 neighbours. The
elimination order is chosen by heuristics that take the domain sizes into account and, if given, the partial order.

Parameters
----------
g : pyagrum.UndiGraph
    an undirected graph: all the nodes are given the same domain size (2)

dag : pyagrum.DAG
    a DAG, triangulated through its moral graph: all the nodes are given the same domain size (2)

bn : pyagrum.BayesNet
    a Bayesian network, triangulated through its moral graph, with the domain sizes of its variables

mrf : pyagrum.MarkovRandomField
    a Markov random field, triangulated through its graph, with the domain sizes of its variables

partial_order : list[set[int | str]], optional
    a partition of all the nodes into an ordered list of sets: the nodes of the first set are eliminated
    first, then those of the second set, and so on. The nodes are given by their ids, or by their names
    for a Bayesian network or a Markov random field.

Raises
------
pyagrum.NotFound
    If the partial order does not contain all the nodes, or if a name is not the name of a variable.
pyagrum.InvalidArgument
    If the partial order is not a sequence of sets of nodes.

Returns
-------
pyagrum.CliqueGraph
    the binary join tree.
"

%feature("docstring") JunctionTreeGenerator::eliminationOrder
"
Computes an elimination order for its parameters. The order is chosen by heuristics that take the domain sizes
into account and, if given, the partial order.

Parameters
----------
g : pyagrum.UndiGraph
    an undirected graph: all the nodes are given the same domain size (2)

dag : pyagrum.DAG
    a DAG, triangulated through its moral graph: all the nodes are given the same domain size (2)

bn : pyagrum.BayesNet
    a Bayesian network, triangulated through its moral graph, with the domain sizes of its variables

mrf : pyagrum.MarkovRandomField
    a Markov random field, triangulated through its graph, with the domain sizes of its variables

partial_order : list[set[int | str]], optional
    a partition of all the nodes into an ordered list of sets: the nodes of the first set are eliminated
    first, then those of the second set, and so on. The nodes are given by their ids, or by their names
    for a Bayesian network or a Markov random field.

Raises
------
pyagrum.NotFound
    If the partial order does not contain all the nodes, or if a name is not the name of a variable.
pyagrum.InvalidArgument
    If the partial order is not a sequence of sets of nodes.

Returns
-------
list[int]
    the node ids, in their order of elimination.
"
