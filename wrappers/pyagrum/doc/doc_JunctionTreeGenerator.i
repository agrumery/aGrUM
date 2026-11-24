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
JunctionTreeGenerator is use to generate junction tree or binary junction tree from Bayesian networks.

JunctionTreeGenerator() -> JunctionTreeGenerator
    default constructor
"

%feature("docstring") JunctionTreeGenerator::junctionTree
"
Computes the junction tree for its parameters. If the first parameter is a graph, the heurisitcs assume that all the node have the same domain size (2). If given, the heuristic takes into account the partial order for its elimination order.

Parameters
----------
g : pyagrum.UndiGraph
    a undirected graph

dag : pyagrum.DAG
    a dag

bn : pyagrum.BayesNet
    a BayesianNetwork

partial_order: list of list of int
    a partial order among the nodeIDs

Returns
-------
pyagrum.CliqueGraph
    the current junction tree.
"

%feature("docstring") JunctionTreeGenerator::binaryJoinTree
"
Computes the binary joint tree for its parameters. If the first parameter is a graph, the heurisitcs assume that all the node have the same domain size (2). If given, the heuristic takes into account the partial order for its elimination order.

Parameters
----------
g : pyagrum.UndiGraph
    a undirected graph

dag : pyagrum.DAG
    a dag

bn : pyagrum.BayesNet
    a BayesianNetwork

partial_order: list of list of int
    a partial order among the nodeIDs

Returns
-------
pyagrum.CliqueGraph
    the current binary joint tree
"

%feature("docstring") JunctionTreeGenerator::eliminationOrder
"
Computes an elimination order for its parameters. If the first parameter is a graph, the heuristics assume that all the node have the same domain size (2). If given, the heuristic takes into account the partial order for its elimination order.

Parameters
----------
g : pyagrum.UndiGraph
    a undirected graph

dag : pyagrum.DAG
    a dag

bn : pyagrum.BayesNet
    a BayesianNetwork

partial_order: list of list of int
    a partial order among the nodeIDs

Returns
-------
list of int
    the node ids, in their order of elimination
"
