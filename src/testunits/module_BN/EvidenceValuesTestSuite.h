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


#include <cmath>
#include <limits>
#include <vector>

#include <agrum/BN/BayesNet.h>
#include <agrum/BN/inference/GibbsSampling.h>
#include <agrum/BN/inference/lazyPropagation.h>
#include <agrum/BN/inference/loopyBeliefPropagation.h>
#include <agrum/BN/inference/ShaferShenoyInference.h>
#include <agrum/BN/inference/variableElimination.h>

#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

// The values of an evidence must be finite and non-negative, and not all null: any other
// evidence is refused (InvalidArgument) and not stored, by addEvidence and by chgEvidence.

namespace gum_tests {

  struct EvidenceValuesTestSuite {
    public:
    static std::vector< std::vector< double > > invalidValues() {
      const double nan = std::numeric_limits< double >::quiet_NaN();
      const double inf = std::numeric_limits< double >::infinity();
      return {{nan, 1.0}, {inf, 0.0}, {0.5, inf}, {-0.5, 1.5}, {0.0, 0.0}};
    }

    template < template < typename > class ENGINE >
    static void checkInvalidEvidenceIsRefused() {
      const auto bn = gum::BayesNet< double >::fastPrototype("A->B->C");
      for (const auto& values: invalidValues()) {
        ENGINE< double > added(&bn);
        CHECK_THROWS_AS(added.addEvidence("A", values), const gum::InvalidArgument&);
        CHECK(!added.hasEvidence("A"));
        CHECK_EQ(added.nbrEvidence(), 0u);

        ENGINE< double > changed(&bn);
        changed.addEvidence("A", 1);
        CHECK_THROWS_AS(changed.chgEvidence("A", values), const gum::InvalidArgument&);
        CHECK(changed.hasHardEvidence("A"));
        CHECK_EQ(changed.hardEvidence()[bn.idFromName("A")], 1u);
      }
    }
  };

  GUM_TEST(InvalidEvidenceIsRefused) {
    EvidenceValuesTestSuite::checkInvalidEvidenceIsRefused< gum::LazyPropagation >();
    EvidenceValuesTestSuite::checkInvalidEvidenceIsRefused< gum::ShaferShenoyInference >();
    EvidenceValuesTestSuite::checkInvalidEvidenceIsRefused< gum::VariableElimination >();
    EvidenceValuesTestSuite::checkInvalidEvidenceIsRefused< gum::LoopyBeliefPropagation >();
    EvidenceValuesTestSuite::checkInvalidEvidenceIsRefused< gum::GibbsSampling >();
  }

  GUM_TEST(ValidEvidenceIsAccepted) {
    // a likelihood does not need to sum to 1
    const auto                     bn = gum::BayesNet< double >::fastPrototype("A->B->C");
    gum::LazyPropagation< double > ie(&bn);
    GUM_CHECK_ASSERT_THROWS_NOTHING(ie.addEvidence("A", std::vector< double >{0.0, 3.0}));
    CHECK(ie.hasHardEvidence("A"));
    GUM_CHECK_ASSERT_THROWS_NOTHING(ie.chgEvidence("A", std::vector< double >{2.0, 3.0}));
    CHECK(ie.hasSoftEvidence("A"));
  }

}   // namespace gum_tests
