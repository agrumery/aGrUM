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







%feature("docstring") gum::VariableElimination
"
Class used for Variable Elimination inference algorithm.

Warnings
--------
  Even if this inference has the same API than the other (exact) inferences, its mode of operation is different and is specifically dedicated to the calculation of a single posterior. Any other use (for instance for multiple targets) is possibly inefficient.

VariableElimination(bn) -> VariableElimination
    Parameters:
        - **bn** (`pyagrum.BayesNet`) -- a Bayesian network
"

%feature("docstring") gum::VariableElimination::jointMutualInformation
"
Compute the joint mutual information (interaction information) among a set of target variables.

See https://en.wikipedia.org/wiki/Interaction_information

Parameters
----------
targets : list[str] or set[int]
    the target variables (names or node ids)

Returns
-------
float
    the joint mutual information
"

%feature("docstring") gum::VariableElimination::setTriangulation
"
Replace the triangulation algorithm used to build the junction tree.

Parameters
----------
new_triangulation : pyagrum.Triangulation
    the new triangulation algorithm
"

// replaces the docstring given by ADD_GENERIC_INFERENCE_DOC (doc_GenericInference.i, included before)
%feature("docstring") gum::VariableElimination<double>::junctionTree
"
Give the junction tree used to compute the posterior of a node.

The junction tree is built for this single target and takes the current evidence into account: the nodes and the
tensors that are useless for this posterior are removed first. The result is a copy: it is not modified by the
next computations of the inference.

Parameters
----------
node : int | str
    the id or the name of the node

Returns
-------
pyagrum.CliqueGraph
    a copy of the junction tree used to compute the posterior of ``node``

Raises
------
pyagrum.NotFound
    If the node is not in the Bayesian network.
"
