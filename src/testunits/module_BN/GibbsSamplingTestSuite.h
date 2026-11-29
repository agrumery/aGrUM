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


#include <iostream>
#include <string>

#include <agrum/base/core/approximations/approximationSchemeListener.h>
#include <agrum/base/multidim/implementations/multiDimArray.h>
#include <agrum/base/variables/labelizedVariable.h>
#include <agrum/BN/BayesNet.h>
#include <agrum/BN/inference/GibbsSampling.h>
#include <agrum/BN/inference/lazyPropagation.h>
#include <agrum/BN/inference/loopySamplingInference.h>
#include <agrum/BN/io/BIF/BIFReader.h>

#include <gumtest/AgrumApproximationUtils.h>

#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

// must be last include


#define EPSILON_FOR_GIBBS_SIMPLE_TEST 2e-1
#define EPSILON_FOR_GIBBS             1e-1

#define EPSILON_FOR_GIBBS_HARD_TEST 2e-1
#define EPSILON_FOR_HARD_GIBBS      1e-1

namespace gum_tests {

  class aSimpleGibbsApproxListener: public gum::ApproximationSchemeListener {
    protected:
    int         __nbr;
    std::string __mess;

    public:
    aSimpleGibbsApproxListener(gum::ApproximationScheme& sch) :
        gum::ApproximationSchemeListener(sch), __nbr(0), __mess("") {}

    void whenProgress(const void* buffer, const gum::Size a, const double b, const double c) {
      __nbr++;
    }

    void whenStop(const void* buffer, std::string_view s) { __mess = s; }

    int getNbr() { return __nbr; }

    std::string getMess() { return __mess; }
  };

  struct GibbsSamplingTestSuite {
    public:
    // namespace gum_tests


    //
  };

  GUM_TEST(GibbsSimpleBN) {
    auto bn = gum::BayesNet< double >::fastPrototype("a->b->c->f;d->b->e->f;e->g");
    unsharpen(bn);

    gum::LazyPropagation< double > lazy(&bn);
    lazy.makeInference();

    try {
      GUM_APPROX_TEST_BEGIN_ITERATION
        gum::GibbsSampling< double > inf(&bn);
        inf.setEpsilon(EPSILON_FOR_GIBBS);
        inf.setVerbosity(false);
        inf.makeInference();
      GUM_APPROX_TEST_END_ITERATION(EPSILON_FOR_GIBBS_SIMPLE_TEST)
    } catch (gum::Exception& e) {
      GUM_SHOWERROR(e);
      CHECK(false);
    }
  }

  GUM_TEST(GibbsApproxBinaryTreeWithoutEvidence) {
    auto bn = gum::BayesNet< double >::fastPrototype("a->d->f;b->d->g;b->e->h;c->e;i->j->h");
    unsharpen(bn);

    gum::LazyPropagation< double > lazy(&bn);
    lazy.addEvidence("d", 0);
    lazy.addEvidence("g", 1);
    lazy.makeInference();

    try {
      GUM_APPROX_TEST_BEGIN_ITERATION
        gum::GibbsSampling< double > inf(&bn);
        inf.addEvidence("d", 0);
        inf.addEvidence("g", 1);
        inf.setEpsilon(EPSILON_FOR_GIBBS);
        inf.setVerbosity(false);
        inf.makeInference();
      GUM_APPROX_TEST_END_ITERATION(EPSILON_FOR_GIBBS_SIMPLE_TEST)
    } catch (gum::Exception& e) {
      GUM_SHOWERROR(e);
      CHECK(false);
    }
  }

  GUM_TEST(GibbsApproxBinaryTreeWithEvidenceOnRoot) {
    auto bn = gum::BayesNet< double >::fastPrototype("a->d->f;b->d->g;b->e->h;c->e;i->j->h");
    unsharpen(bn);
    std::string ev = "b";

    try {
      gum::LazyPropagation< double > lazy(&bn);
      lazy.addEvidence(bn.idFromName(ev), 0);
      lazy.makeInference();

      GUM_APPROX_TEST_BEGIN_ITERATION
        gum::GibbsSampling< double > inf(&bn);
        inf.addEvidence(bn.idFromName(ev), 0);
        inf.setEpsilon(EPSILON_FOR_GIBBS);
        inf.setVerbosity(false);
        inf.makeInference();
      GUM_APPROX_TEST_END_ITERATION(EPSILON_FOR_GIBBS_SIMPLE_TEST)
    } catch (gum::Exception& e) {
      GUM_SHOWERROR(e);
      CHECK(false);
    }
  }

  GUM_TEST(GibbsApproxBinaryTreeWithEvidenceOnLeaf) {
    auto bn = gum::BayesNet< double >::fastPrototype("a->d->f;b->d->g;b->e->h;c->e;i->j->h");
    unsharpen(bn);
    std::string ev = "h";

    try {
      gum::LazyPropagation< double > lazy(&bn);
      lazy.addEvidence(bn.idFromName(ev), 0);
      lazy.makeInference();

      GUM_APPROX_TEST_BEGIN_ITERATION
        gum::GibbsSampling< double > inf(&bn);
        inf.addEvidence(bn.idFromName(ev), 0);
        inf.setEpsilon(EPSILON_FOR_GIBBS);
        inf.setVerbosity(false);
        inf.makeInference();
      GUM_APPROX_TEST_END_ITERATION(EPSILON_FOR_GIBBS_SIMPLE_TEST)
    } catch (gum::Exception& e) {
      GUM_SHOWERROR(e);
      CHECK(false);
    }
  }

  GUM_TEST(GibbsApproxBinaryTreeWithEvidenceOnMid) {
    auto bn = gum::BayesNet< double >::fastPrototype("a->d->f;b->d->g;b->e->h;c->e;i->j->h");
    unsharpen(bn);
    std::string ev = "e";

    try {
      gum::LazyPropagation< double > lazy(&bn);
      lazy.addEvidence(bn.idFromName(ev), 0);
      lazy.makeInference();

      GUM_APPROX_TEST_BEGIN_ITERATION
        gum::GibbsSampling< double > inf(&bn);
        inf.addEvidence(bn.idFromName(ev), 0);
        inf.setEpsilon(EPSILON_FOR_GIBBS);
        inf.setVerbosity(false);
        inf.makeInference();
      GUM_APPROX_TEST_END_ITERATION(EPSILON_FOR_GIBBS_SIMPLE_TEST)
    } catch (gum::Exception& e) {
      GUM_SHOWERROR(e);
      CHECK(false);
    }
  }

  GUM_TEST(GibbsApproxBinaryTreeWithMultipleEvidence) {
    auto bn = gum::BayesNet< double >::fastPrototype("a->d->f;b->d->g;b->e->h;c->e;i->j->h");
    unsharpen(bn);

    try {
      gum::LazyPropagation< double > lazy(&bn);
      lazy.addEvidence(bn.idFromName("e"), 0);
      lazy.addEvidence(bn.idFromName("b"), 1);
      lazy.addEvidence(bn.idFromName("h"), 0);
      lazy.makeInference();

      GUM_APPROX_TEST_BEGIN_ITERATION
        gum::GibbsSampling< double > inf(&bn);
        inf.addEvidence(bn.idFromName("e"), 0);
        inf.addEvidence(bn.idFromName("b"), 1);
        inf.addEvidence(bn.idFromName("h"), 0);
        inf.setEpsilon(EPSILON_FOR_GIBBS);
        inf.setVerbosity(false);
        inf.makeInference();
      GUM_APPROX_TEST_END_ITERATION(EPSILON_FOR_GIBBS_SIMPLE_TEST)
    } catch (gum::Exception& e) {
      GUM_SHOWERROR(e);
      CHECK(false);
    }
  }

  GUM_TEST(GibbsApproxNaryTreeWithMultipleEvidence) {
    auto bn = gum::BayesNet< double >::fastPrototype(
        "a[4]->d[8]->f[3];b->d->g[5];b->e[4]->h;c->e;i[10]->j[3]->h");
    unsharpen(bn);

    try {
      gum::LazyPropagation< double > lazy(&bn);
      lazy.addEvidence(bn.idFromName("e"), 0);
      lazy.addEvidence(bn.idFromName("b"), 1);
      lazy.addEvidence(bn.idFromName("h"), 0);
      lazy.makeInference();

      GUM_APPROX_TEST_BEGIN_ITERATION
        gum::GibbsSampling< double > inf(&bn);
        inf.addEvidence(bn.idFromName("e"), 0);
        inf.addEvidence(bn.idFromName("b"), 1);
        inf.addEvidence(bn.idFromName("h"), 0);
        inf.setVerbosity(false);
        inf.setEpsilon(EPSILON_FOR_GIBBS);
        inf.makeInference();
      GUM_APPROX_TEST_END_ITERATION(EPSILON_FOR_GIBBS_SIMPLE_TEST)
    } catch (gum::Exception& e) {
      GUM_SHOWERROR(e);
      CHECK(false);
    }
  }

  GUM_TEST(GibbsApproxSimpleBN) {
    auto bn = gum::BayesNet< double >::fastPrototype("a->b->c;a->d->c", 3);
    unsharpen(bn);

    try {
      gum::LazyPropagation< double > lazy(&bn);
      lazy.makeInference();

      GUM_APPROX_TEST_BEGIN_ITERATION
        gum::GibbsSampling< double > inf(&bn);
        inf.setVerbosity(false);
        inf.setEpsilon(EPSILON_FOR_GIBBS);
        inf.makeInference();
      GUM_APPROX_TEST_END_ITERATION(EPSILON_FOR_GIBBS_SIMPLE_TEST)
    } catch (gum::Exception& e) {
      GUM_SHOWERROR(e);
      CHECK(false);
    }

    try {
      gum::LazyPropagation< double > lazy(&bn);
      lazy.addEvidence(bn.idFromName("a"), 0);
      lazy.makeInference();

      GUM_APPROX_TEST_BEGIN_ITERATION
        gum::GibbsSampling< double > inf(&bn);
        inf.addEvidence(bn.idFromName("a"), 0);
        inf.setVerbosity(false);
        inf.setEpsilon(EPSILON_FOR_GIBBS);
        inf.makeInference();
      GUM_APPROX_TEST_END_ITERATION(EPSILON_FOR_GIBBS_SIMPLE_TEST)
    } catch (gum::Exception& e) {
      GUM_SHOWERROR(e);
      CHECK(false);
    }

    try {
      gum::LazyPropagation< double > lazy(&bn);
      lazy.addEvidence(bn.idFromName("d"), 0);
      lazy.makeInference();

      GUM_APPROX_TEST_BEGIN_ITERATION
        gum::GibbsSampling< double > inf(&bn);
        inf.addEvidence(bn.idFromName("d"), 0);
        inf.setVerbosity(false);
        inf.setEpsilon(EPSILON_FOR_GIBBS);
        inf.makeInference();
      GUM_APPROX_TEST_END_ITERATION(EPSILON_FOR_GIBBS_SIMPLE_TEST)
    } catch (gum::Exception& e) {
      GUM_SHOWERROR(e);
      CHECK(false);
    }
  }

  GUM_TEST(GibbsApproxCplxBN) {
    auto bn = gum::BayesNet< double >::fastPrototype(
        "a->d->f;b->d->g;b->e->h;c->e->g;i->j->h;c->j;x->c;x->j;",
        3);
    unsharpen(bn);

    try {
      gum::LazyPropagation< double > lazy(&bn);
      lazy.makeInference();

      GUM_APPROX_TEST_BEGIN_ITERATION
        gum::GibbsSampling< double > inf(&bn);
        inf.setVerbosity(false);
        inf.setEpsilon(EPSILON_FOR_GIBBS);
        inf.makeInference();
      GUM_APPROX_TEST_END_ITERATION(EPSILON_FOR_GIBBS_SIMPLE_TEST)
    } catch (gum::Exception& e) {
      GUM_SHOWERROR(e);
      CHECK(false);
    }

    try {
      gum::LazyPropagation< double > lazy(&bn);
      lazy.addEvidence(bn.idFromName("a"), 0);
      lazy.makeInference();

      GUM_APPROX_TEST_BEGIN_ITERATION
        gum::GibbsSampling< double > inf(&bn);
        inf.addEvidence(bn.idFromName("a"), 0);
        inf.setVerbosity(false);
        inf.setEpsilon(EPSILON_FOR_GIBBS);
        inf.makeInference();
      GUM_APPROX_TEST_END_ITERATION(EPSILON_FOR_GIBBS_SIMPLE_TEST)
    } catch (gum::Exception& e) {
      GUM_SHOWERROR(e);
      CHECK(false);
    }

    try {
      gum::LazyPropagation< double > lazy(&bn);
      lazy.addEvidence(bn.idFromName("d"), 0);
      lazy.makeInference();

      GUM_APPROX_TEST_BEGIN_ITERATION
        gum::GibbsSampling< double > inf(&bn);
        inf.addEvidence(bn.idFromName("d"), 0);
        inf.setVerbosity(false);
        inf.setEpsilon(EPSILON_FOR_GIBBS);
        inf.makeInference();
      GUM_APPROX_TEST_END_ITERATION(EPSILON_FOR_GIBBS_SIMPLE_TEST)
    } catch (gum::Exception& e) {
      GUM_SHOWERROR(e);
      CHECK(false);
    }
  }

  GUM_TEST(GibbsApproxAsia) {
    gum::BayesNet< double >  bn;
    gum::BIFReader< double > reader(&bn, GET_RESSOURCES_PATH("bif/asia.bif"));
    gum::Size                nbrErr = static_cast< gum::Size >(0);
    GUM_CHECK_ASSERT_THROWS_NOTHING(nbrErr = reader.proceed());
    CHECK_EQ(nbrErr, static_cast< gum::Size >(0));

    try {
      gum::LazyPropagation< double > lazy(&bn);
      lazy.makeInference();

      GUM_APPROX_TEST_BEGIN_ITERATION
        gum::GibbsSampling< double > inf(&bn);
        inf.setVerbosity(false);
        inf.setEpsilon(EPSILON_FOR_HARD_GIBBS);
        inf.setMinEpsilonRate(0.001);
        inf.makeInference();
      GUM_APPROX_TEST_END_ITERATION(EPSILON_FOR_GIBBS_HARD_TEST)
    } catch (gum::Exception& e) {
      GUM_SHOWERROR(e);
      CHECK(false);
    }
  }

  GUM_TEST(GibbsApproxInfListener) {
    gum::BayesNet< double >  bn;
    gum::BIFReader< double > reader(&bn, GET_RESSOURCES_PATH("bif/alarm.bif"));
    gum::Size                nbrErr = static_cast< gum::Size >(0);
    GUM_CHECK_ASSERT_THROWS_NOTHING(nbrErr = reader.proceed());
    CHECK_EQ(nbrErr, static_cast< gum::Size >(0));

    gum::GibbsSampling< double > inf(&bn);
    aSimpleGibbsApproxListener   agsl(inf);
    inf.setVerbosity(true);


    // Testing the inference
    inf.setVerbosity(false);
    inf.setEpsilon(EPSILON_FOR_GIBBS);
    GUM_CHECK_ASSERT_THROWS_NOTHING(inf.makeInference());
    // one notification per period, except the last one (which stops the scheme)
    CHECK_EQ((agsl.getNbr() + 1) * inf.periodSize(), inf.nbrIterations());
    CHECK_NE(agsl.getMess(), std::string(""));
  }

  GUM_TEST(EvidenceAsTargetOnCplxBN) {
    auto bn = gum::BayesNet< double >::fastPrototype(
        "a->d->f;b->d->g;b->e->h;c->e->g;i->j->h;c->j;x->c;x->j;",
        3);
    unsharpen(bn);

    try {
      gum::GibbsSampling< double > inf(&bn);
      inf.addEvidence(bn.idFromName("d"), 0);
      inf.setVerbosity(false);
      inf.setEpsilon(EPSILON_FOR_GIBBS);
      inf.makeInference();

      GUM_CHECK_ASSERT_THROWS_NOTHING(inf.posterior("d"));
      GUM_CHECK_ASSERT_THROWS_NOTHING(inf.posterior(bn.idFromName("d")));

    } catch (gum::Exception& e) {
      GUM_SHOWERROR(e);
      CHECK(false);
    }
  }

  GUM_TEST(MultipleInferenceWithSameEngine) {
    auto bn = gum::BayesNet< double >::fastPrototype("a->b->c;a->d->c", 3);
    unsharpen(bn);

    try {
      gum::GibbsSampling< double > inf(&bn);
      inf.addEvidence(bn.idFromName("d"), 0);
      inf.setVerbosity(false);
      inf.setEpsilon(EPSILON_FOR_GIBBS);
      inf.makeInference();

      inf.eraseAllEvidence();
      inf.addEvidence(bn.idFromName("d"), 0);
      inf.setVerbosity(false);
      inf.setEpsilon(EPSILON_FOR_GIBBS);
      inf.makeInference();

    } catch (gum::Exception& e) {
      GUM_SHOWERROR(e);
      CHECK(false);
    }
  }

  GUM_TEST(BugGibbs) {
    // student network (Koller & Friedman) with fixed, non-degenerate CPTs: an almost deterministic
    // random CPT makes Gibbs mix arbitrarily slowly, and then no sample size bounds the error
    auto       bn = gum::BayesNet< double >::fastPrototype("d->g->l;s<-i->g");
    const auto val
        = [&bn](const gum::Instantiation& I, const char* name) { return I.val(bn.variable(name)); };
    const auto fill = [&bn](const char* node, auto&& proba_of_1) {
      auto&              cpt = bn.cpt(node);
      gum::Instantiation I(cpt);
      for (I.setFirst(); !I.end(); I.inc()) {
        const double p = proba_of_1(I);
        cpt.set(I, I.val(bn.variable(node)) == 1 ? p : 1 - p);
      }
    };
    fill("d", [](const gum::Instantiation&) { return 0.4; });
    fill("i", [](const gum::Instantiation&) { return 0.3; });
    fill("g", [&val](const gum::Instantiation& I) {
      constexpr double p[2][2] = {{0.3, 0.05}, {0.9, 0.5}};   // p[i][d]
      return p[val(I, "i")][val(I, "d")];
    });
    fill("l", [&val](const gum::Instantiation& I) { return val(I, "g") == 1 ? 0.6 : 0.1; });
    fill("s", [&val](const gum::Instantiation& I) { return val(I, "i") == 1 ? 0.8 : 0.05; });

    // stopped by 40000 samples only. Largest error over the nodes, measured on 1000 seeds for each
    // evidence: median 0.007 to 0.009, 99% quantile 0.019 to 0.024, max 0.031; the tail decreases
    // by a factor 10 every 0.007: RELEVANT_ERR is exceeded less than once in 10^5 runs
    const double                                           RELEVANT_ERR = 0.05;
    const std::vector< std::map< std::string, gum::Idx > > evidences{{}, {{"d", 1}}, {{"g", 1}}};
    for (const auto& evidence: evidences) {
      gum::LazyPropagation< double > lazy(&bn);
      for (const auto& [name, value]: evidence)
        lazy.addEvidence(name, value);
      lazy.makeInference();

      gum::GibbsSampling< double > inf(&bn);
      for (const auto& [name, value]: evidence)
        inf.addEvidence(name, value);
      inf.setVerbosity(false);
      inf.disableEpsilon();
      inf.disableMinEpsilonRate();
      inf.disableMaxTime();
      inf.setMaxIter(40000);
      inf.makeInference();
      CHECK(compareInference(__FILE__, __LINE__, bn, lazy, inf, RELEVANT_ERR));
    }
  }

  GUM_TEST(GibbsStartsFromACompatibleState) {
    // C = A AND B (deterministic) with evidence C = 1: the only compatible state is A = B = 1.
    // A chain started in a state incompatible with the evidence (e.g. A = B = 0, probability
    // 0.25 for a forward sample) has only zero-mass moves and would stay there forever.
    auto bn = gum::BayesNet< double >::fastPrototype("A->C<-B");
    bn.cpt("A").fillWith({0.5, 0.5});
    bn.cpt("B").fillWith({0.5, 0.5});
    gum::Instantiation I(bn.cpt("C"));
    for (I.setFirst(); !I.end(); I.inc())
      bn.cpt("C").set(I,
                      (I.val(bn.variable("C"))
                       == ((I.val(bn.variable("A")) == 1 && I.val(bn.variable("B")) == 1) ? 1 : 0))
                          ? 1.0
                          : 0.0);

    // with a buggy initialisation, 20 chains all avoid the absorbing state with prob. 0.75^20
    for (int i = 0; i < 20; ++i) {
      gum::GibbsSampling< double > inf(&bn);
      inf.addEvidence("C", 1);
      inf.setEpsilon(1e-2);
      inf.setVerbosity(false);
      inf.makeInference();
      for (const auto name: {"A", "B"}) {
        const auto&        post = inf.posterior(name);
        gum::Instantiation J(post);
        J.chgVal(bn.variable(name), 1);
        CHECK_EQ(post[J], doctest::Approx(1.0));
      }
    }
  }

  GUM_TEST(GibbsFindsACompatibleStateForUnlikelyEvidence) {
    // C = AND(X0..X9) with evidence C = 1: a forward sample is compatible with probability 2^-10,
    // the pruning (C = 1 forces every Xi = 1) finds the compatible start.
    std::string proto = "C";
    for (int i = 0; i < 10; ++i)
      proto += "<-X" + std::to_string(i) + ";C";
    auto bn = gum::BayesNet< double >::fastPrototype(proto);
    for (int i = 0; i < 10; ++i)
      bn.cpt("X" + std::to_string(i)).fillWith({0.5, 0.5});
    const auto&        c = bn.variable("C");
    gum::Instantiation I(bn.cpt("C"));
    for (I.setFirst(); !I.end(); I.inc()) {
      bool all = true;
      for (int i = 0; i < 10; ++i)
        all = all && (I.val(bn.variable("X" + std::to_string(i))) == 1);
      bn.cpt("C").set(I, (I.val(c) == (all ? 1u : 0u)) ? 1.0 : 0.0);
    }

    for (int k = 0; k < 5; ++k) {
      gum::GibbsSampling< double > inf(&bn);
      inf.addEvidence("C", 1);
      inf.setEpsilon(1e-2);
      inf.setVerbosity(false);
      GUM_CHECK_ASSERT_THROWS_NOTHING(inf.makeInference());
      for (int i = 0; i < 10; ++i) {
        const auto         name = "X" + std::to_string(i);
        const auto&        post = inf.posterior(name);
        gum::Instantiation J(post);
        J.chgVal(bn.variable(name), 1);
        CHECK_EQ(post[J], doctest::Approx(1.0));
      }
    }
  }

  GUM_TEST(GibbsWithIncompatibleEvidence) {
    // C = A AND B with evidence C = 1 and A = 0: no sample has a positive probability
    auto               bn = gum::BayesNet< double >::fastPrototype("A->C<-B");
    gum::Instantiation I(bn.cpt("C"));
    for (I.setFirst(); !I.end(); I.inc())
      bn.cpt("C").set(I,
                      (I.val(bn.variable("C"))
                       == ((I.val(bn.variable("A")) == 1 && I.val(bn.variable("B")) == 1) ? 1 : 0))
                          ? 1.0
                          : 0.0);
    gum::GibbsSampling< double > inf(&bn);
    inf.addEvidence("C", 1);
    inf.addEvidence("A", 0);
    inf.setVerbosity(false);
    CHECK_THROWS_AS(inf.makeInference(), const gum::IncompatibleEvidence&);
  }

  GUM_TEST(GibbsFindsACompatibleStateBySmoothing) {
    // Y_j = X_j XOR X_{j+1} with evidence Y_j = 1 for all j: no value can be pruned and a forward
    // sample is compatible with probability 2^-20, so the compatible start is found by the smoothed
    // Gibbs moves. The two solutions alternate the values of the X's. Single-site Gibbs moves
    // cannot go from one solution to the other: each chain stays in one of them.
    const int   n = 20;
    std::string proto;
    for (int j = 0; j < n; ++j)
      proto += "X" + std::to_string(j) + "->Y" + std::to_string(j) + "<-X" + std::to_string(j + 1)
             + ";";
    auto bn = gum::BayesNet< double >::fastPrototype(proto);
    for (int j = 0; j <= n; ++j)
      bn.cpt("X" + std::to_string(j)).fillWith({0.5, 0.5});
    for (int j = 0; j < n; ++j) {
      const auto&        y   = bn.variable("Y" + std::to_string(j));
      const auto&        x1  = bn.variable("X" + std::to_string(j));
      const auto&        x2  = bn.variable("X" + std::to_string(j + 1));
      const auto&        cpt = bn.cpt("Y" + std::to_string(j));
      gum::Instantiation I(cpt);
      for (I.setFirst(); !I.end(); I.inc())
        cpt.set(I, (I.val(y) == (I.val(x1) ^ I.val(x2))) ? 1.0 : 0.0);
    }

    gum::GibbsSampling< double > inf(&bn);
    for (int j = 0; j < n; ++j)
      inf.addEvidence("Y" + std::to_string(j), 1);
    inf.setEpsilon(1e-2);
    inf.setVerbosity(false);
    GUM_CHECK_ASSERT_THROWS_NOTHING(inf.makeInference());

    auto p1 = [&](int j) {
      const auto&        post = inf.posterior("X" + std::to_string(j));
      gum::Instantiation J(post);
      J.chgVal(post.variable(0), 1);
      return post[J];
    };
    for (int j = 0; j < n; ++j)
      CHECK_EQ(p1(j + 1), doctest::Approx(1.0 - p1(j)));
  }

  GUM_TEST(GibbsStartsOnDiabetesWithEvidence) {
    // a large model with many null and tiny probabilities: the search of a compatible first sample
    // must not prefer null probabilities to tiny positive ones
    gum::BayesNet< double >  bn;
    gum::BIFReader< double > reader(&bn, GET_RESSOURCES_PATH("bif/Diabetes.bif"));
    gum::Size                nbrErr = static_cast< gum::Size >(0);
    GUM_CHECK_ASSERT_THROWS_NOTHING(nbrErr = reader.proceed());
    CHECK_EQ(nbrErr, static_cast< gum::Size >(0));

    // about 2.6% of the forward samples are compatible with this evidence
    for (int k = 0; k < 8; ++k) {
      gum::GibbsSampling< double > inf(&bn);
      inf.addEvidence("bg_24", 0);
      inf.addEvidence("ins_indep_util_23", 1);
      inf.addEvidence("renal_cl_14", 1);
      inf.setMaxIter(10);
      inf.setVerbosity(false);
      GUM_CHECK_ASSERT_THROWS_NOTHING(inf.makeInference());
    }
  }

  GUM_TEST(GibbsWithoutBurnIn) {
    // burnIn(0) is a legal value: the chain starts from the first sample
    auto bn = gum::BayesNet< double >::fastPrototype("A->B");
    bn.cpt("A").fillWith({0.5, 0.5});
    bn.cpt("B").fillWith({0.9, 0.1, 0.1, 0.9});
    gum::LazyPropagation< double > lazy(&bn);
    lazy.makeInference();

    gum::GibbsSampling< double > inf(&bn);
    inf.setBurnIn(0);
    inf.setEpsilon(1e-2);
    inf.setVerbosity(false);
    GUM_CHECK_ASSERT_THROWS_NOTHING(inf.makeInference());
    GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS_DELTA(inf.posterior("B"), lazy.posterior("B"), 0.1);
  }

  GUM_TEST(GibbsWithExplicitTargetAndEvidence) {
    // the sampling BN used to drop the nodes barren for the targets, while every node is drawn
    // (NotFound)
    auto bn = gum::BayesNet< double >::fastPrototype("A->B->C");
    bn.cpt("A").fillWith({0.3, 0.7});
    bn.cpt("B").fillWith({0.9, 0.1, 0.2, 0.8});
    bn.cpt("C").fillWith({0.6, 0.4, 0.1, 0.9});

    gum::LazyPropagation< double > lazy(&bn);
    lazy.addEvidence("B", 1);
    lazy.makeInference();

    gum::GibbsSampling< double > inf(&bn);
    inf.setEpsilon(1e-3);
    inf.setVerbosity(false);
    inf.addTarget("A");
    inf.addEvidence("B", 1);
    GUM_CHECK_ASSERT_THROWS_NOTHING(inf.makeInference());
    GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS_DELTA(lazy.posterior("A"), inf.posterior("A"), 0.1);
  }

  // the inference follows the CPTs changed in place after invalidateTensors()
  GUM_TEST(GibbsInvalidateTensors) {
    CHECK_LE(errorAfterInvalidateTensors< gum::GibbsSampling< double > >(), 0.05);
  }

  // largest difference between the posteriors of a Gibbs sampler and of an exact inference
  template < typename GIBBS >
  double gibbsErrorWithEvidence(const gum::BayesNet< double >&           bn,
                                const std::map< std::string, gum::Idx >& evidence) {
    gum::LazyPropagation< double > lazy(&bn);
    GIBBS                          inf(&bn);
    inf.setVerbosity(false);
    inf.setEpsilon(1e-2);
    inf.setMaxTime(60);
    for (const auto& [name, value]: evidence) {
      lazy.addEvidence(name, value);
      inf.addEvidence(name, value);
    }
    lazy.makeInference();
    inf.makeInference();
    double err = 0.0;
    for (const auto node: bn.nodes()) {
      if (evidence.contains(bn.variable(node).name())) continue;
      const auto diff = (inf.posterior(node) - lazy.posterior(node)).abs().max();
      if (diff > err) err = diff;
    }
    return err;
  }

  template < typename GIBBS >
  void checkGibbsFollowsDeterministicNodes() {
    // B and C are copies of A (deterministic CPTs): a move of A must change them too, else they
    // keep the value of the first sample
    auto copies = gum::BayesNet< double >::fastPrototype("A->B->C->D");
    copies.cpt("A").fillWith({0.3, 0.7});
    copies.cpt("B").fillWith({1, 0, 0, 1});
    copies.cpt("C").fillWith({1, 0, 0, 1});
    copies.cpt("D").fillWith({0.8, 0.2, 0.4, 0.6});
    CHECK_LT(gibbsErrorWithEvidence< GIBBS >(copies, {}), 0.05);
    CHECK_LT(gibbsErrorWithEvidence< GIBBS >(copies, {{"D", 1}}), 0.05);
    // an observed deterministic node constrains its parents
    CHECK_LT(gibbsErrorWithEvidence< GIBBS >(copies, {{"C", 0}}), 0.05);

    // a deterministic OR of two variables (as either in asia)
    auto orGate = gum::BayesNet< double >::fastPrototype("A->C<-B;C->D");
    orGate.cpt("A").fillWith({0.6, 0.4});
    orGate.cpt("B").fillWith({0.7, 0.3});
    orGate.cpt("C").fillWith({1, 0, 0, 1, 0, 1, 0, 1});
    orGate.cpt("D").fillWith({0.9, 0.1, 0.2, 0.8});
    CHECK_LT(gibbsErrorWithEvidence< GIBBS >(orGate, {}), 0.05);
    CHECK_LT(gibbsErrorWithEvidence< GIBBS >(orGate, {{"D", 1}}), 0.05);

    gum::BayesNet< double >  asia;
    gum::BIFReader< double > reader(&asia, GET_RESSOURCES_PATH("bif/asia.bif"));
    reader.trace(false);
    reader.proceed();
    CHECK_LT(gibbsErrorWithEvidence< GIBBS >(asia, {}), 0.05);
    CHECK_LT(gibbsErrorWithEvidence< GIBBS >(asia, {{"dyspnoea", 0}, {"positive_XraY", 0}}), 0.05);

    // every non-observed node is deterministic: the chain is constant, and exact
    CHECK_LT(gibbsErrorWithEvidence< GIBBS >(copies, {{"A", 1}, {"D", 0}}), 1e-10);
  }

  GUM_TEST(GibbsFollowsDeterministicNodes) {
    checkGibbsFollowsDeterministicNodes< gum::GibbsSampling< double > >();
  }

  GUM_TEST(LoopyGibbsFollowsDeterministicNodes) {
    checkGibbsFollowsDeterministicNodes<
        gum::LoopySamplingInference< double, gum::GibbsSampling > >();
  }
}   // namespace gum_tests
