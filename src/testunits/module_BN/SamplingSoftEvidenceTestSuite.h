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


#include <vector>

#include <agrum/BN/BayesNet.h>
#include <agrum/BN/inference/GibbsSampling.h>
#include <agrum/BN/inference/importanceSampling.h>
#include <agrum/BN/inference/loopyBeliefPropagation.h>
#include <agrum/BN/inference/loopySamplingInference.h>
#include <agrum/BN/inference/MonteCarloSampling.h>
#include <agrum/BN/inference/weightedSampling.h>

#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

// The samplers (Gibbs, Monte Carlo, Weighted, Importance and their loopy versions) accept only
// hard evidence: a refused soft evidence must not be stored.

namespace gum_tests {

  struct SamplingSoftEvidenceTestSuite {
    public:
    template < template < typename > class ENGINE >
    static void checkSoftEvidenceIsRefused() {
      const auto bn = gum::BayesNet< double >::fastPrototype("A->B->C");

      ENGINE< double > added(&bn);
      CHECK_THROWS_AS(added.addEvidence("A", std::vector< double >{0.3, 0.7}), gum::FatalError);
      CHECK(!added.hasEvidence("A"));
      CHECK_EQ(added.nbrEvidence(), 0u);
      CHECK_EQ(added.nbrSoftEvidence(), 0u);

      ENGINE< double > changed(&bn);
      changed.addEvidence("A", 1);
      CHECK_THROWS_AS(changed.chgEvidence("A", std::vector< double >{0.3, 0.7}), gum::FatalError);
      CHECK(changed.hasHardEvidence("A"));
      CHECK_EQ(changed.hardEvidence()[bn.idFromName("A")], 1u);
      // the stored tensor is still the indicator of A=1
      CHECK_EQ(changed.evidence()[bn.idFromName("A")]->min(), 0.0);
      CHECK_EQ(changed.evidence()[bn.idFromName("A")]->max(), 1.0);
      CHECK_EQ(changed.nbrSoftEvidence(), 0u);
      GUM_CHECK_ASSERT_THROWS_NOTHING(changed.chgEvidence("A", 0));
      CHECK_EQ(changed.hardEvidence()[bn.idFromName("A")], 0u);
    }

    template < typename GUM_SCALAR >
    using LoopyGibbs = gum::LoopySamplingInference< GUM_SCALAR, gum::GibbsSampling >;
    template < typename GUM_SCALAR >
    using LoopyMonteCarlo = gum::LoopySamplingInference< GUM_SCALAR, gum::MonteCarloSampling >;
    template < typename GUM_SCALAR >
    using LoopyWeighted = gum::LoopySamplingInference< GUM_SCALAR, gum::WeightedSampling >;
    template < typename GUM_SCALAR >
    using LoopyImportance = gum::LoopySamplingInference< GUM_SCALAR, gum::ImportanceSampling >;
  };

  GUM_TEST(SoftEvidenceIsRefusedAndNotStored) {
    SamplingSoftEvidenceTestSuite::checkSoftEvidenceIsRefused< gum::GibbsSampling >();
    SamplingSoftEvidenceTestSuite::checkSoftEvidenceIsRefused< gum::MonteCarloSampling >();
    SamplingSoftEvidenceTestSuite::checkSoftEvidenceIsRefused< gum::WeightedSampling >();
    SamplingSoftEvidenceTestSuite::checkSoftEvidenceIsRefused< gum::ImportanceSampling >();
    SamplingSoftEvidenceTestSuite::checkSoftEvidenceIsRefused<
        SamplingSoftEvidenceTestSuite::LoopyGibbs >();
    SamplingSoftEvidenceTestSuite::checkSoftEvidenceIsRefused<
        SamplingSoftEvidenceTestSuite::LoopyMonteCarlo >();
    SamplingSoftEvidenceTestSuite::checkSoftEvidenceIsRefused<
        SamplingSoftEvidenceTestSuite::LoopyWeighted >();
    SamplingSoftEvidenceTestSuite::checkSoftEvidenceIsRefused<
        SamplingSoftEvidenceTestSuite::LoopyImportance >();
  }

  GUM_TEST(LoopyBeliefPropagationAcceptsSoftEvidence) {
    const auto                            bn = gum::BayesNet< double >::fastPrototype("A->B->C");
    gum::LoopyBeliefPropagation< double > ie(&bn);
    GUM_CHECK_ASSERT_THROWS_NOTHING(ie.addEvidence("A", std::vector< double >{0.3, 0.7}));
    CHECK(ie.hasSoftEvidence("A"));
  }

}   // namespace gum_tests
