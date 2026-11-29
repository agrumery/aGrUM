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


#include <limits>
#include <vector>

#include <agrum/BN/algorithms/BNMutilation.h>
#include <agrum/BN/BayesNet.h>
#include <agrum/BN/inference/lazyPropagation.h>

#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

namespace gum_tests {
  struct BNMutilationTestSuite {
    public:
    /// the values of a tensor, in the order of its instantiations
    static std::vector< double > values(const gum::Tensor< double >& t) {
      std::vector< double > res;
      gum::Instantiation    inst(t);
      for (inst.setFirst(); !inst.end(); inst.inc())
        res.push_back(t.get(inst));
      return res;
    }

    /// checks that two vectors of probabilities are equal (up to rounding errors)
    static void checkAlmostEqual(const std::vector< double >& a, const std::vector< double >& b) {
      REQUIRE_EQ(a.size(), b.size());
      for (std::size_t i = 0; i < a.size(); ++i)
        CHECK_EQ(a[i], doctest::Approx(b[i]));
    }
  };

  GUM_TEST(Structure) {
    const auto bn = gum::BayesNet< double >::fastPrototype("P2->N<-P1;A->E2<-N->E1");
    {   // hard intervention: N and its arcs are removed
      gum::BNMutilation< double > m(bn);
      m.addIntervention("N", {0, 1});
      const auto res = m.mutilatedBN();
      CHECK_EQ(res.size(), gum::Size(5));
      CHECK_EQ(res.sizeArcs(), gum::Size(1));
      CHECK(m.evidenceNodes().empty());
    }
    {   // soft observation: nothing is removed
      gum::BNMutilation< double > m(bn);
      m.addObservation("N", {1, 1});
      const auto res = m.mutilatedBN();
      CHECK_EQ(res.size(), gum::Size(6));
      CHECK_EQ(res.sizeArcs(), gum::Size(5));
      CHECK_EQ(m.evidenceNodes(), gum::NodeSet{bn.idFromName("N")});
    }
    {   // hard intervention on A, soft observation of N
      gum::BNMutilation< double > m(bn);
      m.addIntervention("A", {0, 1});
      m.addObservation("N", {0.3, 0.7});
      const auto res = m.mutilatedBN();
      CHECK_EQ(res.size(), gum::Size(5));
      CHECK_EQ(res.sizeArcs(), gum::Size(4));
      CHECK_EQ(m.evidence(bn.idFromName("N")), std::vector< double >{0.3, 0.7});
    }
  }

  GUM_TEST(Values) {
    const auto bn = gum::BayesNet< double >::fastPrototype("A->B{0|1|2}->C;A->C");
    const auto b  = bn.idFromName("B");

    gum::Instantiation at_b1;
    at_b1.add(bn.variable(b));
    at_b1.chgVal(bn.variable(b), 1);
    const auto cpt_c_at_b1 = bn.cpt("C").extract(at_b1);

    {   // hard intervention: B is removed, C taken at B = 1
      gum::BNMutilation< double > m(bn);
      m.addIntervention(b, {0, 1, 0});
      const auto res = m.mutilatedBN();
      CHECK_FALSE(res.exists("B"));
      CHECK(m.evidenceNodes().empty());
      CHECK_THROWS_AS(m.evidence(b), const gum::NotFound&);
      gum::Tensor< double > expected;
      for (const auto* var: res.cpt("C").variablesSequence())
        expected.add(*var);
      expected.fillWith(cpt_c_at_b1);
      BNMutilationTestSuite::checkAlmostEqual(BNMutilationTestSuite::values(res.cpt("C")),
                                              BNMutilationTestSuite::values(expected));
    }
    {   // hard observation: the arcs towards the children are removed, the evidence is kept
      gum::BNMutilation< double > m(bn);
      m.addObservation("B", {0, 1, 0});
      const auto res = m.mutilatedBN();
      CHECK_FALSE(res.existsArc("B", "C"));
      CHECK(res.existsArc("A", "B"));
      CHECK_EQ(m.evidence(b), std::vector< double >{0, 1, 0});
    }
    {   // soft observation
      gum::BNMutilation< double > m(bn);
      m.addObservation("B", {1, 0, 1});
      const auto res = m.mutilatedBN();
      CHECK(res.existsArc("B", "C"));
      CHECK_EQ(m.evidence(b), std::vector< double >{1, 0, 1});
    }
    {   // soft intervention: the CPT of B is the normalized value
      gum::BNMutilation< double > m(bn);
      m.addIntervention("B", {1, 1, 0});
      const auto res = m.mutilatedBN();
      CHECK_FALSE(res.existsArc("A", "B"));
      CHECK(res.existsArc("B", "C"));
      CHECK_EQ(res.cpt("B").nbrDim(), gum::Size(1));
      BNMutilationTestSuite::checkAlmostEqual(BNMutilationTestSuite::values(res.cpt("B")),
                                              {0.5, 0.5, 0.0});
      CHECK_EQ(m.evidence(b), std::vector< double >{1, 1, 0});
    }
    {   // an empty value: the equiprobability
      gum::BNMutilation< double > m(bn);
      m.addObservation("B", {});
      CHECK_EQ(m.evidence(b), std::vector< double >(3, 1.0 / 3));
    }
  }

  GUM_TEST(HardParentOfAnIntervenedChild) {
    // the child with an intervention no longer depends on its parents
    const auto                  bn = gum::BayesNet< double >::fastPrototype("A->B->C");
    gum::BNMutilation< double > m(bn);
    m.addObservation("A", {1, 0});
    m.addIntervention("B", {0.25, 0.75});
    const auto res = m.mutilatedBN();
    CHECK_EQ(res.sizeArcs(), gum::Size(1));   // B->C
    BNMutilationTestSuite::checkAlmostEqual(BNMutilationTestSuite::values(res.cpt("B")),
                                            {0.25, 0.75});
  }

  GUM_TEST(InvalidValues) {
    const auto                  bn = gum::BayesNet< double >::fastPrototype("A->B{0|1|2}->C;A->C");
    gum::BNMutilation< double > m(bn);
    using V = std::vector< double >;
    CHECK_THROWS_AS(m.addIntervention("B", V{0.5}), const gum::InvalidArgument&);
    CHECK_THROWS_AS(m.addIntervention("B", V{-0.5, 0.5, 1}), const gum::InvalidArgument&);
    CHECK_THROWS_AS(m.addIntervention("B", V{0.2, 0.2, 0.2}), const gum::InvalidArgument&);
    CHECK_THROWS_AS(m.addIntervention("B", V{0, 0, 0}), const gum::InvalidArgument&);
    CHECK_THROWS_AS(m.addIntervention("Z", V{}), const gum::NotFound&);
    CHECK_THROWS_AS(m.addIntervention(gum::NodeId(99), V{}), const gum::NotFound&);

    m.addIntervention("B", V{0, 1, 0});
    CHECK_THROWS_AS(m.addIntervention("B", V{}), const gum::DuplicateElement&);
    CHECK_THROWS_AS(m.addObservation("B", V{}), const gum::InvalidArgument&);
    m.addObservation("A", V{});
    CHECK_THROWS_AS(m.addObservation("A", V{}), const gum::DuplicateElement&);
    CHECK_THROWS_AS(m.addIntervention("A", V{}), const gum::InvalidArgument&);
  }

  GUM_TEST(NonFiniteValuesAreRefused) {
    const auto                  bn = gum::BayesNet< double >::fastPrototype("A->B->C");
    gum::BNMutilation< double > m(bn);
    using V          = std::vector< double >;
    const double nan = std::numeric_limits< double >::quiet_NaN();
    const double inf = std::numeric_limits< double >::infinity();
    for (const auto& value: {V{nan, 1}, V{inf, 0}, V{0.5, inf}}) {
      CHECK_THROWS_AS(m.addIntervention("B", value), const gum::InvalidArgument&);
      CHECK_THROWS_AS(m.addObservation("B", value), const gum::InvalidArgument&);
    }
  }

  GUM_TEST(ToleranceFollowsThePrecision) {
    // ten times 0.1f does not sum exactly to 1 in float: still a distribution
    const auto bn = gum::BayesNet< float >::fastPrototype("A->B{0|1|2|3|4|5|6|7|8|9}");
    gum::BNMutilation< float > m(bn);
    GUM_CHECK_ASSERT_THROWS_NOTHING(m.addIntervention("B", std::vector< float >(10, 0.1f)));
  }

  GUM_TEST(ObservationsKeepThePosteriors) {
    // observing hard values only cuts arcs whose information is in the CPTs of the children
    const auto bn = gum::BayesNet< double >::fastPrototype("P2->N<-P1;A->E2<-N->E1");
    gum::BNMutilation< double > m(bn);
    m.addObservation("A", {0, 1});
    m.addObservation("N", {1, 1});
    const auto res = m.mutilatedBN();

    gum::LazyPropagation< double > ie(&bn);
    gum::LazyPropagation< double > ie2(&res);
    for (const auto node: m.evidenceNodes()) {
      ie.addEvidence(node, m.evidence(node));
      ie2.addEvidence(node, m.evidence(node));
    }
    for (const auto node: res.nodes())
      BNMutilationTestSuite::checkAlmostEqual(BNMutilationTestSuite::values(ie.posterior(node)),
                                              BNMutilationTestSuite::values(ie2.posterior(node)));
  }
}   // namespace gum_tests
