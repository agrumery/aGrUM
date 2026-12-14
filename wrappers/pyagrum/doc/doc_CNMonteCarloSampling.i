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







%feature("docstring") gum::credal::CNMonteCarloSampling
"
Class used for inferences in credal networks with Monte Carlo sampling algorithm.

CNMonteCarloSampling(cn) -> CNMonteCarloSampling
    Parameters:
        - **cn** (`pyagrum.CredalNet`) -- a credal network

By default, the sampling stops when a period finds no new bound (epsilon is 1000 times the machine epsilon) or after
``pyagrum.config['CNMontecarlo','maxTime']`` seconds (60 unless configured), the samples being drawn by periods of
``pyagrum.config['CNMontecarlo','periodSize']`` (1000) samples: the rate and the maximum number of iterations are
disabled. These criteria can be changed; an epsilon below 1000 times the machine epsilon raises `pyagrum.OutOfBounds`,
since the result would then depend on the number of threads.

A sampled Bayes net in which the evidence is impossible is skipped; ``makeInference()`` raises
`pyagrum.IncompatibleEvidence` if the evidence is impossible in every sampled Bayes net.
"

%feature("docstring") gum::credal::CNMonteCarloSampling::setEpsilon
"
Set the threshold of the epsilon stopping criterion (and enable it).

Parameters
----------
eps : float
    the epsilon we want to use, at least 1000 times the machine epsilon

Raises
------
pyagrum.OutOfBounds
    If eps is below 1000 times the machine epsilon (the result would then depend on the number of threads)
"
