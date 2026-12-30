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

// Pre-template directives for gum::KTBNInference. Must be %include'd BEFORE
// aGrUM_wrap_KTBN.i's %template (KTBNInference).
//
// posteriors() returns `const std::vector<Tensor<GUM_SCALAR>>&`, whose
// nested template type passForPyType.py cannot render as a valid Python
// type hint (produces a syntactically broken generated .py). Ignored here
// using the fully-instantiated name, mirroring the proven working precedent
// in swigsrc/causal.i (`%ignore gum::CausalImpact<double>::getResult;`,
// also pre-template) rather than markovRandomField_after_templates.i's
// post-template %ignore+%extend convention, which -- empirically, for this
// method -- does not actually suppress the native wrapper.
%ignore gum::KTBNInference<double>::posteriors;

// the batch forms take a dict in Python (ktbnInference_after_templates.i)
%ignore gum::KTBNInference<double>::addIntervention(const std::vector< std::pair< NodeKey, KTBNModality > >&);
%ignore gum::KTBNInference<double>::addObservations(const std::vector< std::pair< NodeKey, KTBNModality > >&);

// dict and set in Python (ktbnInference_after_templates.i)
%ignore gum::KTBNInference<double>::observations;
%ignore gum::KTBNInference<double>::interventions;
%ignore gum::KTBNInference<double>::targets;

// logObservationProbability is deprecated after 3.3.2 (calling it from the generated C++ would emit a deprecation
// warning): rewritten in Python in ktbnInference_after_templates.i
%ignore gum::KTBNInference<double>::logObservationProbability;
