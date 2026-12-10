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
#include <agrum/BN/inference/importanceSampling.h>
#include <agrum/BN/inference/lazyPropagation.h>
#include <agrum/BN/inference/loopyBeliefPropagation.h>
#include <agrum/BN/inference/loopySamplingInference.h>
#include <agrum/BN/inference/MonteCarloSampling.h>
#include <agrum/BN/inference/weightedSampling.h>
#include <agrum/BN/io/BIF/BIFReader.h>

#include <gumtest/AgrumApproximationUtils.h>

#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

// must be last include


#define EPSILON_FOR_HARD_HYBRID 6e-2

// The precision tests run once, stopped by LOOPY_MAXITER samples only (after the LBP prior worth
// virtualLBPSize samples). Largest error over the nodes, measured for each block on 1000 seeds
// (random CPTs and samples, 2026-12-07). The tail, extrapolated from the quantiles 90% and 99%
// (one decade every q99 - q90), stays below the tolerance with a probability above 1 - 1e-6:
// LOOPY_TOLERANCE for the trees and the small BN (below 0.047), LOOPY_HARD_TOLERANCE for the
// complex BN, asia and alarm (below 0.068; on alarm, the LBP prior leaves a bias of about 0.05).
constexpr auto LOOPY_MAXITER        = gum::Size(20000);
constexpr auto LOOPY_TOLERANCE      = 0.05;
constexpr auto LOOPY_HARD_TOLERANCE = 0.07;

namespace gum_tests {

  // A debug build draws debugSampleDivisor times fewer samples (stopOnMaxIterOnly): the LBP prior
  // is reduced as much, so that its weight virtualLBPSize / (virtualLBPSize + samples), and the
  // bias it leaves, are the ones measured in release (the tolerances only grow with the sampling
  // error)
  template < typename INFERENCE >
  void stopLoopyOnMaxIterOnly(INFERENCE& inf, gum::Size maxIter) {
    stopOnMaxIterOnly(inf, maxIter);
    inf.setVirtualLBPSize(inf.virtualLBPSize() / static_cast< double >(debugSampleDivisor));
  }

  class aSimpleHybridListener: public gum::ApproximationSchemeListener {
    protected:
    int         __nbr;
    std::string __mess;

    public:
    aSimpleHybridListener(gum::ApproximationScheme& sch) :
        gum::ApproximationSchemeListener(sch), __nbr(0), __mess("") {}

    void whenProgress(const void* buffer, const gum::Size a, const double b, const double c) {
      __nbr++;
    }

    void whenStop(const void* buffer, std::string_view s) { __mess = s; }

    int getNbr() { return __nbr; }

    std::string getMess() { return __mess; }
  };

  struct LoopySamplingInferenceTestSuite {
    public:
    // namespace gum_tests
  };

  // the current posterior of an observed node is its evidence, as given by posterior()
  template < typename ENGINE >
  void checkCurrentPosterior() {
    auto       bn = gum::BayesNet< double >::fastPrototype("a->b->c");
    const auto a  = bn.idFromName("a");
    const auto b  = bn.idFromName("b");

    ENGINE inf(&bn);
    inf.setMaxIter(500);
    inf.addEvidence(a, 1);

    // nothing is sampled yet
    CHECK_EQ(inf.currentPosterior(a), inf.posterior(a));
    CHECK_THROWS_AS(inf.currentPosterior(b), const gum::NotFound&);

    inf.makeInference();
    CHECK_EQ(inf.currentPosterior(a), inf.posterior(a));
    CHECK_EQ(inf.currentPosterior("a"), inf.posterior("a"));
    CHECK_EQ(inf.currentPosterior("a").get(gum::Instantiation(inf.currentPosterior("a"))), 0.0);
    CHECK_EQ(inf.currentPosterior(b), inf.posterior(b));
    CHECK_THROWS_AS(inf.currentPosterior("z"), const gum::NotFound&);

    // another value observed
    inf.chgEvidence(a, 0);
    CHECK_EQ(inf.currentPosterior(a), inf.posterior(a));
    CHECK_EQ(inf.currentPosterior("a").get(gum::Instantiation(inf.currentPosterior("a"))), 1.0);
  }

  GUM_TEST(CurrentPosteriorOfAnObservedNode) {
    checkCurrentPosterior< gum::GibbsSampling< double > >();
    checkCurrentPosterior< gum::MonteCarloSampling< double > >();
    checkCurrentPosterior< gum::WeightedSampling< double > >();
    checkCurrentPosterior< gum::ImportanceSampling< double > >();
    checkCurrentPosterior< gum::LoopySamplingInference< double, gum::GibbsSampling > >();
    checkCurrentPosterior< gum::LoopySamplingInference< double, gum::MonteCarloSampling > >();
    checkCurrentPosterior< gum::LoopySamplingInference< double, gum::WeightedSampling > >();
    checkCurrentPosterior< gum::LoopySamplingInference< double, gum::ImportanceSampling > >();
  }

  GUM_TEST(HybridBinaryTreeWithoutEvidence) {
    auto bn = gum::BayesNet< double >::fastPrototype("a->d->f;b->d->g;b->e->h;c->e;i->j->h");

    try {
      gum::LazyPropagation< double > lazy(&bn);
      lazy.makeInference();

      gum::LoopyBeliefPropagation< double > lbp(&bn);
      lbp.makeInference();
      // the network is a polytree: loopy belief propagation is exact
      CHECK(compareInference(bn, lazy, lbp, 1e-4));

      gum::LoopySamplingInference< double, gum::WeightedSampling > inf(&bn);
      stopLoopyOnMaxIterOnly(inf, LOOPY_MAXITER);
      inf.makeInference();
      GUM_CHECK_APPROXIMATION(LOOPY_TOLERANCE);
    } catch (gum::Exception& e) {
      GUM_SHOWERROR(e);
      CHECK(false);
    }
  }

  GUM_TEST(HybridBinaryTreeWithEvidenceOnRoot) {
    auto        bn = gum::BayesNet< double >::fastPrototype("a->d->f;b->d->g;b->e->h;c->e;i->j->h");
    std::string ev = "b";

    try {
      gum::LazyPropagation< double > lazy(&bn);
      lazy.addEvidence(bn.idFromName(ev), 0);
      lazy.makeInference();

      gum::LoopySamplingInference< double, gum::ImportanceSampling > inf(&bn);
      inf.addEvidence(bn.idFromName(ev), 0);
      stopLoopyOnMaxIterOnly(inf, LOOPY_MAXITER);
      inf.makeInference();
      GUM_CHECK_APPROXIMATION(LOOPY_TOLERANCE);
    } catch (gum::Exception& e) {
      GUM_SHOWERROR(e);
      CHECK(false);
    }
  }

  GUM_TEST(HybridBinaryTreeWithEvidenceOnLeaf) {
    auto        bn = gum::BayesNet< double >::fastPrototype("a->d->f;b->d->g;b->e->h;c->e;i->j->h");
    std::string ev = "h";

    try {
      gum::LazyPropagation< double > lazy(&bn);
      lazy.addEvidence(bn.idFromName(ev), 0);
      lazy.makeInference();

      gum::LoopySamplingInference< double, gum::MonteCarloSampling > inf(&bn);
      inf.addEvidence(bn.idFromName(ev), 0);
      stopLoopyOnMaxIterOnly(inf, LOOPY_MAXITER);
      inf.makeInference();
      GUM_CHECK_APPROXIMATION(LOOPY_TOLERANCE);

    } catch (gum::Exception& e) {
      GUM_SHOWERROR(e);
      CHECK(false);
    }
  }

  GUM_TEST(HybridBinaryTreeWithEvidenceOnMid) {
    auto        bn = gum::BayesNet< double >::fastPrototype("a->d->f;b->d->g;b->e->h;c->e;i->j->h");
    std::string ev = "e";

    try {
      gum::LazyPropagation< double > lazy(&bn);
      lazy.addEvidence(bn.idFromName(ev), 0);
      lazy.makeInference();

      gum::LoopySamplingInference< double, gum::WeightedSampling > inf(&bn);
      inf.addEvidence(bn.idFromName(ev), 0);
      stopLoopyOnMaxIterOnly(inf, LOOPY_MAXITER);
      inf.makeInference();
      GUM_CHECK_APPROXIMATION(LOOPY_TOLERANCE);

    } catch (gum::Exception& e) {
      GUM_SHOWERROR(e);
      CHECK(false);
    }
  }

  GUM_TEST(HybridBinaryTreeWithMultipleEvidence) {
    auto bn = gum::BayesNet< double >::fastPrototype("a->d->f;b->d->g;b->e->h;c->e;i->j->h");

    try {
      gum::LazyPropagation< double > lazy(&bn);
      lazy.addEvidence(bn.idFromName("e"), 0);
      lazy.addEvidence(bn.idFromName("b"), 1);
      lazy.addEvidence(bn.idFromName("h"), 0);
      lazy.makeInference();

      gum::LoopySamplingInference< double, gum::ImportanceSampling > inf(&bn);
      inf.addEvidence(bn.idFromName("e"), 0);
      inf.addEvidence(bn.idFromName("b"), 1);
      inf.addEvidence(bn.idFromName("h"), 0);
      stopLoopyOnMaxIterOnly(inf, LOOPY_MAXITER);
      inf.makeInference();
      GUM_CHECK_APPROXIMATION(LOOPY_TOLERANCE);

    } catch (gum::Exception& e) {
      GUM_SHOWERROR(e);
      CHECK(false);
    }
  }

  GUM_TEST(HybridNaryTreeWithMultipleEvidence) {
    auto bn = gum::BayesNet< double >::fastPrototype(
        "a[4]->d[8]->f[3];b->d->g[5];b->e[4]->h;c->e;i[10]->j[3]->h");

    try {
      gum::LazyPropagation< double > lazy(&bn);
      lazy.addEvidence(bn.idFromName("e"), 0);
      lazy.addEvidence(bn.idFromName("b"), 1);
      lazy.addEvidence(bn.idFromName("h"), 0);
      lazy.makeInference();

      gum::LoopySamplingInference< double, gum::ImportanceSampling > inf(&bn);
      inf.addEvidence(bn.idFromName("e"), 0);
      inf.addEvidence(bn.idFromName("b"), 1);
      inf.addEvidence(bn.idFromName("h"), 0);
      stopLoopyOnMaxIterOnly(inf, LOOPY_MAXITER);
      inf.makeInference();
      GUM_CHECK_APPROXIMATION(LOOPY_TOLERANCE);

    } catch (gum::Exception& e) {
      GUM_SHOWERROR(e);
      CHECK(false);
    }
  }

  GUM_TEST(HybridSimpleBN) {
    auto bn = gum::BayesNet< double >::fastPrototype("a->b->c;a->d->c", 3);

    try {
      gum::LazyPropagation< double > lazy(&bn);
      lazy.makeInference();

      gum::LoopySamplingInference< double, gum::GibbsSampling > inf(&bn);
      stopLoopyOnMaxIterOnly(inf, LOOPY_MAXITER);
      inf.makeInference();
      GUM_CHECK_APPROXIMATION(LOOPY_TOLERANCE);

    } catch (gum::Exception& e) {
      GUM_SHOWERROR(e);
      CHECK(false);
    }

    try {
      gum::LazyPropagation< double > lazy(&bn);
      lazy.addEvidence(bn.idFromName("a"), 0);
      lazy.makeInference();

      gum::LoopySamplingInference< double, gum::ImportanceSampling > inf(&bn);
      inf.addEvidence(bn.idFromName("a"), 0);
      stopLoopyOnMaxIterOnly(inf, LOOPY_MAXITER);
      inf.makeInference();
      GUM_CHECK_APPROXIMATION(LOOPY_TOLERANCE);

    } catch (gum::Exception& e) {
      GUM_SHOWERROR(e);
      CHECK(false);
    }

    try {
      gum::LazyPropagation< double > lazy(&bn);
      lazy.addEvidence(bn.idFromName("d"), 0);
      lazy.makeInference();

      gum::LoopySamplingInference< double, gum::ImportanceSampling > inf(&bn);
      inf.addEvidence(bn.idFromName("d"), 0);
      stopLoopyOnMaxIterOnly(inf, LOOPY_MAXITER);
      inf.makeInference();
      GUM_CHECK_APPROXIMATION(LOOPY_TOLERANCE);

    } catch (gum::Exception& e) {
      GUM_SHOWERROR(e);
      CHECK(false);
    }
  }

  GUM_TEST(HybridCplxBN) {
    auto bn = gum::BayesNet< double >::fastPrototype(
        "a->d->f;b->d->g;b->e->h;c->e->g;i->j->h;c->j;x->c;x->j;",
        3);

    try {
      gum::LazyPropagation< double > lazy(&bn);
      lazy.makeInference();

      gum::LoopySamplingInference< double, gum::WeightedSampling > inf(&bn);
      stopLoopyOnMaxIterOnly(inf, LOOPY_MAXITER);
      inf.makeInference();
      GUM_CHECK_APPROXIMATION(LOOPY_HARD_TOLERANCE);

    } catch (gum::Exception& e) {
      GUM_SHOWERROR(e);
      CHECK(false);
    }

    try {
      gum::LazyPropagation< double > lazy(&bn);
      lazy.addEvidence(bn.idFromName("a"), 0);
      lazy.makeInference();

      gum::LoopySamplingInference< double, gum::ImportanceSampling > inf(&bn);
      inf.addEvidence(bn.idFromName("a"), 0);
      stopLoopyOnMaxIterOnly(inf, LOOPY_MAXITER);
      inf.makeInference();
      GUM_CHECK_APPROXIMATION(LOOPY_HARD_TOLERANCE);

    } catch (gum::Exception& e) {
      GUM_SHOWERROR(e);
      CHECK(false);
    }

    try {
      gum::LazyPropagation< double > lazy(&bn);
      lazy.addEvidence(bn.idFromName("d"), 0);
      lazy.makeInference();

      gum::LoopySamplingInference< double, gum::GibbsSampling > inf(&bn);
      inf.addEvidence(bn.idFromName("d"), 0);
      stopLoopyOnMaxIterOnly(inf, LOOPY_MAXITER);
      inf.makeInference();
      GUM_CHECK_APPROXIMATION(LOOPY_HARD_TOLERANCE);

    } catch (gum::Exception& e) {
      GUM_SHOWERROR(e);
      CHECK(false);
    }
  }

  GUM_TEST(HybridAsia) {
    gum::BayesNet< double >  bn;
    gum::BIFReader< double > reader(&bn, GET_RESSOURCES_PATH("bif/asia.bif"));
    gum::Size                nbrErr = static_cast< gum::Size >(0);
    GUM_CHECK_ASSERT_THROWS_NOTHING(nbrErr = reader.proceed());
    CHECK_EQ(nbrErr, static_cast< gum::Size >(0));

    try {
      gum::LazyPropagation< double > lazy(&bn);
      lazy.makeInference();

      gum::LoopySamplingInference< double, gum::GibbsSampling > inf(&bn);
      stopLoopyOnMaxIterOnly(inf, LOOPY_MAXITER);
      inf.makeInference();
      GUM_CHECK_APPROXIMATION(LOOPY_HARD_TOLERANCE);

    } catch (gum::Exception& e) {
      GUM_SHOWERROR(e);
      CHECK(false);
    }
  }

  GUM_TEST(HybridWeightedSamplingWithUnlikelyEvidence) {
    // With an unlikely evidence (P(e)~0.02), the weights of the samples are far below 1. If the LBP
    // prior was worth virtualLBPSize samples of weight 1, it would outweigh thousands of samples
    // and the estimation would stay close to the (wrong) LBP posterior.
    auto bn = gum::BayesNet< double >::fastPrototype("A->B;A->C;B->D;C->D");
    bn.cpt("A").fillWith({0.1, 0.9});
    bn.cpt("B").fillWith({0.5, 0.5, 0.01, 0.99});
    bn.cpt("C").fillWith({0.01, 0.99, 0.99, 0.01});
    bn.cpt("D").fillWith({0.1, 0.9, 0.99, 0.01, 0.99, 0.01, 0.95, 0.05});

    gum::LazyPropagation< double > lazy(&bn);
    lazy.addEvidence("D", 1);
    lazy.makeInference();

    // the premise of the test: LBP is far from the exact posterior (0.835 vs 0.577)
    gum::LoopyBeliefPropagation< double > lbp(&bn);
    lbp.addEvidence("D", 1);
    lbp.makeInference();
    gum::Instantiation a1(lazy.posterior("A"));
    a1.chgVal(0, 1);
    CHECK_GT(std::abs(lazy.posterior("A")[a1] - lbp.posterior("A")[a1]), 0.2);

    gum::LoopySamplingInference< double, gum::WeightedSampling > inf(&bn);
    inf.addEvidence("D", 1);
    stopLoopyOnMaxIterOnly(inf, LOOPY_MAXITER);
    inf.makeInference();
    // measured: median 0.054 (bias left by the LBP prior), tolerance for 1e-6 below 0.096; the
    // LBP posterior alone is 0.26 away
    GUM_CHECK_APPROXIMATION(0.1);
  }

  GUM_TEST(HybridAlarm) {
    gum::BayesNet< double >  bn;
    gum::BIFReader< double > reader(&bn, GET_RESSOURCES_PATH("bif/alarm.bif"));
    gum::Size                nbrErr = static_cast< gum::Size >(0);
    GUM_CHECK_ASSERT_THROWS_NOTHING(nbrErr = reader.proceed());
    CHECK_EQ(nbrErr, static_cast< gum::Size >(0));

    try {
      gum::LazyPropagation< double > lazy(&bn);
      lazy.makeInference();


      gum::LoopySamplingInference< double, gum::WeightedSampling > inf(&bn);
      stopLoopyOnMaxIterOnly(inf, LOOPY_MAXITER);
      inf.makeInference();
      GUM_CHECK_APPROXIMATION(LOOPY_HARD_TOLERANCE);

    } catch (gum::Exception& e) {
      GUM_SHOWERROR(e);
      CHECK(false);
    }
  }

  GUM_TEST(MultipleInferenceWithSameEngine) {
    auto bn = gum::BayesNet< double >::fastPrototype("a->b->c;a->d->c", 3);
    unsharpen(bn);

    try {
      gum::LoopySamplingInference< double, gum::WeightedSampling > inf(&bn);
      inf.addEvidence(bn.idFromName("d"), 0);
      inf.setVerbosity(false);
      inf.setEpsilon(EPSILON_FOR_HARD_HYBRID);
      inf.makeInference();

      inf.eraseAllEvidence();
      inf.addEvidence(bn.idFromName("d"), 0);
      inf.setVerbosity(false);
      inf.setEpsilon(EPSILON_FOR_HARD_HYBRID);
      inf.makeInference();

    } catch (gum::Exception& e) {
      GUM_SHOWERROR(e);
      CHECK(false);
    }
  }

  // the inference (and its initialization by LBP) follows the CPTs changed in place after
  // invalidateTensors()
  // measured on 1000 seeds: tolerance for 1e-6 below 0.012 for the four samplers
  GUM_TEST(LoopyInvalidateTensors) {
    GUM_CHECK_APPROX_ERROR(
        (errorAfterInvalidateTensors< gum::LoopySamplingInference< double, gum::GibbsSampling > >(
            LOOPY_MAXITER)),
        0.02);
    GUM_CHECK_APPROX_ERROR(
        (errorAfterInvalidateTensors<
            gum::LoopySamplingInference< double, gum::WeightedSampling > >(LOOPY_MAXITER)),
        0.02);
    GUM_CHECK_APPROX_ERROR(
        (errorAfterInvalidateTensors<
            gum::LoopySamplingInference< double, gum::ImportanceSampling > >(LOOPY_MAXITER)),
        0.02);
    GUM_CHECK_APPROX_ERROR(
        (errorAfterInvalidateTensors<
            gum::LoopySamplingInference< double, gum::MonteCarloSampling > >(LOOPY_MAXITER)),
        0.02);
  }

}   // namespace gum_tests
