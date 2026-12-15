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







%feature("docstring") gum::ShaferShenoyInference
"
Class used for Shafer-Shenoy inferences.

ShaferShenoyInference(bn) -> ShaferShenoyInference
    Parameters:
        - **bn** (`pyagrum.BayesNet`) -- a Bayesian network
"

// replaces the docstring given by ADD_GENERIC_INFERENCE_DOC (doc_GenericInference.i, included before)
%feature("docstring") gum::ShaferShenoyInference::evidenceProbability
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
  evidence: `pyagrum.ShaferShenoyInference.evidenceLog2Probability` is then finite, and -inf only for an impossible
  evidence.
"

%feature("docstring") gum::ShaferShenoyInference::evidenceLog2Probability
"
Returns the binary logarithm of the probability of the evidence.

Unlike ``log2(evidenceProbability())``, it is finite even when the probability of the evidence is below the smallest
positive float (about 5e-324, for instance after a long series of observations), where
`pyagrum.ShaferShenoyInference.evidenceProbability` returns 0.

Returns
-------
float
  log2 of the probability of the evidence; -inf only when the evidence is impossible (no exception, unlike the
  posteriors)
"

%feature("docstring") gum::ShaferShenoyInference::jointMutualInformation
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

%feature("docstring") gum::ShaferShenoyInference::setTriangulation
"
Replace the triangulation algorithm used to build the junction tree.

Parameters
----------
new_triangulation : pyagrum.Triangulation
    the new triangulation algorithm
"
