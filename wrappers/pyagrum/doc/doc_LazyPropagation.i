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







%feature("docstring") gum::LazyPropagation<double>
"
Class used for Lazy Propagation

LazyPropagation(bn) -> LazyPropagation
    Parameters:
        - **bn** (`pyagrum.BayesNet`) -- a Bayesian network
"

// replaces the docstring given by ADD_GENERIC_INFERENCE_DOC (doc_GenericInference.i, included before)
%feature("docstring") gum::LazyPropagation<double>::evidenceProbability
"
Returns the probability of the evidence.

Each evidence is a likelihood, counted once: the probability of the evidence sums, over the configurations, their
probability times the likelihoods of their values. A hard evidence (a single non-null value) is no exception:
``[0, 0.5]`` gives half the probability of ``[0, 1]``.

Returns
-------
float
  the probability of the evidence: 0 when the evidence is impossible (no exception, unlike the posteriors), but
  also when it is below the smallest positive float (about 5e-324). A null value thus does not mean an impossible
  evidence: `pyagrum.LazyPropagation.evidenceLog2Probability` is then finite, and -inf only for an impossible
  evidence.
"

%feature("docstring") gum::LazyPropagation<double>::evidenceLog2Probability
"
Returns the binary logarithm of the probability of the evidence.

Unlike ``log2(evidenceProbability())``, it is finite even when the probability of the evidence is below the smallest
positive float (about 5e-324, for instance after a long series of observations), where
`pyagrum.LazyPropagation.evidenceProbability` returns 0.

Returns
-------
float
  log2 of the probability of the evidence; -inf only when the evidence is impossible (no exception, unlike the
  posteriors)
"

%feature("docstring") gum::LazyPropagation<double>::mpe
"
Find the Most Probable Explanation (MPE) given the evidence (if any) added into LazyPropagation

Returns
-------
pyagrum.Instantiation
  An instantiation of all the variables of the Bayes net representing the Most Probable Explanation.
"

%feature("docstring") gum::LazyPropagation<double>::mpeLog2Posterior
"
Find the Most Probable Explanation (MPE) given the evidence (if any) added into LazyPropagation as well as the log2 of its posterior probability

Returns
-------
tuple
    A tuple with the instantiation of all the variables of the Bayes net representing the Most Probable Explanation and the log2 of its posterior probability
"

%feature("docstring") gum::LazyPropagation<double>::jointMutualInformation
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

%feature("docstring") gum::LazyPropagation<double>::setTriangulation
"
Replace the triangulation algorithm used to build the junction tree.

Parameters
----------
new_triangulation : pyagrum.Triangulation
    the new triangulation algorithm
"
