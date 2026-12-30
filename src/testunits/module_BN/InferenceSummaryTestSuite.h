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
#pragma once


#include <string>

#include <agrum/BN/BayesNet.h>
#include <agrum/BN/inference/GibbsSampling.h>
#include <agrum/BN/inference/importanceSampling.h>
#include <agrum/BN/inference/lazyPropagation.h>
#include <agrum/BN/inference/loopyBeliefPropagation.h>
#include <agrum/BN/inference/loopySamplingInference.h>
#include <agrum/BN/inference/MonteCarloSampling.h>
#include <agrum/BN/inference/ShaferShenoyInference.h>
#include <agrum/BN/inference/variableElimination.h>
#include <agrum/BN/inference/weightedSampling.h>

#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

namespace gum_tests {

  struct InferenceSummaryTestSuite {
    public:
  };

  // the summary of an engine (toString) gives its name, the size of its model, its evidence, its
  // targets and its state
  GUM_TEST(EngineNames) {
    auto bn = gum::BayesNet< double >::fastPrototype("A->B->C");

    CHECK_EQ(gum::LazyPropagation< double >(&bn).engineName(), "LazyPropagation");
    CHECK_EQ(gum::ShaferShenoyInference< double >(&bn).engineName(), "ShaferShenoyInference");
    CHECK_EQ(gum::VariableElimination< double >(&bn).engineName(), "VariableElimination");
    CHECK_EQ(gum::LoopyBeliefPropagation< double >(&bn).engineName(), "LoopyBeliefPropagation");
    CHECK_EQ(gum::GibbsSampling< double >(&bn).engineName(), "GibbsSampling");
    CHECK_EQ(gum::ImportanceSampling< double >(&bn).engineName(), "ImportanceSampling");
    CHECK_EQ(gum::WeightedSampling< double >(&bn).engineName(), "WeightedSampling");
    CHECK_EQ(gum::MonteCarloSampling< double >(&bn).engineName(), "MonteCarloSampling");
    CHECK_EQ((gum::LoopySamplingInference< double, gum::GibbsSampling >(&bn).engineName()),
             "LoopyGibbsSampling");
    CHECK_EQ((gum::LoopySamplingInference< double, gum::ImportanceSampling >(&bn).engineName()),
             "LoopyImportanceSampling");
    CHECK_EQ((gum::LoopySamplingInference< double, gum::WeightedSampling >(&bn).engineName()),
             "LoopyWeightedSampling");
    CHECK_EQ((gum::LoopySamplingInference< double, gum::MonteCarloSampling >(&bn).engineName()),
             "LoopyMonteCarloSampling");
  }

  GUM_TEST(ExactEngineSummary) {
    auto bn = gum::BayesNet< double >::fastPrototype("A->B->C");

    gum::LazyPropagation< double > ie(&bn);
    CHECK_EQ(ie.toString(),
             "LazyPropagation{nodes: 3, evidence: 0, targets: 3, joint targets: 0, "
             "state: outdated structure}");

    ie.addTarget("A");
    ie.addJointTarget(bn.nodeset({"B", "C"}));
    ie.addEvidence("B", 1);
    ie.makeInference();
    CHECK_EQ(ie.toString(),
             "LazyPropagation{nodes: 3, evidence: 1, targets: 1, joint targets: 1, state: done}");

    gum::VariableElimination< double > ve(&bn);
    CHECK_EQ(ve.toString(),
             "VariableElimination{nodes: 3, evidence: 0, targets: 3, joint targets: 0, "
             "state: outdated structure}");
  }

  GUM_TEST(ApproximateEngineSummary) {
    auto bn = gum::BayesNet< double >::fastPrototype("A->B->C");

    // the approximate engines have no joint targets
    gum::GibbsSampling< double > ie(&bn);
    CHECK_EQ(ie.toString(),
             "GibbsSampling{nodes: 3, evidence: 0, targets: 3, state: outdated structure}");
    ie.addEvidence("A", 0);
    ie.setMaxIter(100);
    ie.makeInference();
    CHECK_EQ(ie.toString(), "GibbsSampling{nodes: 3, evidence: 1, targets: 3, state: done}");

    gum::LoopySamplingInference< double, gum::WeightedSampling > loopy(&bn);
    CHECK_EQ(loopy.toString(),
             "LoopyWeightedSampling{nodes: 3, evidence: 0, targets: 3, state: outdated structure}");
  }
}   // namespace gum_tests
