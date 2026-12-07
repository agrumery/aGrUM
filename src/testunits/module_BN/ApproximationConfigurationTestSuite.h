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
#include <string>
#include <string_view>

#include <agrum/base/core/approximations/approximationSchemeListener.h>
#include <agrum/base/core/configuration/configuration.h>
#include <agrum/base/core/exceptions.h>
#include <agrum/BN/algorithms/divergence/exactBNdistance.h>
#include <agrum/BN/algorithms/divergence/GibbsBNdistance.h>
#include <agrum/BN/algorithms/divergence/MCBNDistance.h>
#include <agrum/BN/BayesNet.h>
#include <agrum/BN/inference/GibbsSampling.h>
#include <agrum/BN/inference/importanceSampling.h>
#include <agrum/BN/inference/loopyBeliefPropagation.h>
#include <agrum/BN/inference/loopySamplingInference.h>
#include <agrum/BN/inference/MonteCarloSampling.h>
#include <agrum/BN/inference/weightedSampling.h>

#include <testunits/gumtest/AgrumApproximationUtils.h>
#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

namespace gum_tests {

  // The default parameters of the approximation schemes of the BN module come from the
  // configuration (sections sampling, gibbs, lbp, loopySampling, gibbsKL and mcKL). The values
  // checked here are the ones that were written in the code before.
  struct ApproximationConfigurationTestSuite {
    public:
    static gum::BayesNet< double > buildBN() {
      // 10 nodes. The number of variables drawn between two samples of a Gibbs sampling is
      // 1 + 10 * percent / 100 (50% gives 6, 10% gives 2), and it is bounded by the number of nodes
      // only when the sampling starts (so 100% gives 11 here).
      return gum::BayesNet< double >::fastPrototype("a->b->c->d->e->f->g->h->i->j");
    }

    static void checkScheme(const gum::IApproximationSchemeConfiguration& scheme,
                            double                                        epsilon,
                            double                                        rate,
                            gum::Size                                     maxIter,
                            gum::Size                                     period,
                            bool                                          verbosity) {
      // a tolerance, since the defaults are written with decimal literals
      CHECK_LT(std::abs(scheme.epsilon() - epsilon), 1e-15);
      CHECK_LT(std::abs(scheme.minEpsilonRate() - rate), 1e-15);
      CHECK_EQ(scheme.maxIter(), maxIter);
      CHECK_EQ(scheme.periodSize(), period);
      CHECK_EQ(scheme.verbosity(), verbosity);
    }

    static void checkSampling(const gum::IApproximationSchemeConfiguration& scheme) {
      checkScheme(scheme, 1e-2, 1e-5, 10000000, 100, false);
      CHECK_EQ(scheme.maxTime(), 6000.);
      CHECK(scheme.isEnabledMaxTime());
    }

    static void checkKL(const gum::IApproximationSchemeConfiguration& scheme) {
      checkScheme(scheme, 1e-5, 1e-10, 10000000, 200, false);
      CHECK_EQ(scheme.maxTime(), 6000.);
      CHECK(scheme.isEnabledMaxTime());
    }

    // only maxIter stops the scheme: the number of iterations shows which parameters were used
    static void onlyMaxIterStops(gum::IApproximationSchemeConfiguration& scheme, gum::Size period) {
      scheme.disableEpsilon();
      scheme.disableMinEpsilonRate();
      scheme.disableMaxTime();
      scheme.setPeriodSize(period);
    }

    // counts the ends of the computations of a scheme
    class StopCounter: public gum::ApproximationSchemeListener {
      public:
      explicit StopCounter(gum::IApproximationSchemeConfiguration& scheme) :
          gum::ApproximationSchemeListener(scheme) {}

      void whenProgress(const void*, const gum::Size, const double, const double) override {}

      void whenStop(const void*, std::string_view) override { ++stops; }

      int stops = 0;
    };

    // a parameter changed after an inference: the next inference is a new computation; nothing
    // changed: the next inference does nothing
    template < typename ENGINE >
    static void checkChangedParameterInvalidatesTheInference(ENGINE& engine, gum::Size period) {
      onlyMaxIterStops(engine, period);
      engine.setMaxIter(4 * period);
      StopCounter counter(engine);
      engine.makeInference();
      CHECK_EQ(engine.nbrIterations(), 4 * period);
      const gum::Tensor< double > posterior = engine.posterior(0);
      const int                   stops     = counter.stops;
      CHECK_LT(0, stops);

      engine.makeInference();
      // not computed again (the posterior alone would not show it for a deterministic engine)
      CHECK_EQ(counter.stops, stops);
      CHECK_EQ((engine.posterior(0) - posterior).abs().max(), 0.0);

      engine.setMaxIter(10 * period);
      engine.makeInference();
      CHECK_EQ(engine.nbrIterations(), 10 * period);
    }

    // a small network with a loop and without null probability (a null probability may give an
    // infinite error to the loopy belief propagation)
    static gum::BayesNet< double > buildLoopyBN() {
      auto bn = gum::BayesNet< double >::fastPrototype("a->b->d;a->c->d");
      bn.cpt("a").fillWith({0.3, 0.7});
      bn.cpt("b").fillWith({0.8, 0.2, 0.25, 0.75});
      bn.cpt("c").fillWith({0.6, 0.4, 0.1, 0.9});
      bn.cpt("d").fillWith({0.9, 0.1, 0.4, 0.6, 0.3, 0.7, 0.05, 0.95});
      return bn;
    }

    // A sampler stops on each of the given criteria, with periods of 100 samples. The thresholds
    // fire at the first check whatever the samples: the error (length of the confidence interval of
    // the estimator) is finite once a sample is drawn, hence below an epsilon of 1e10; the rate is
    // computed from the second check on, and a finite rate (or the minimal rate itself when the
    // error is 0) is below 1e100; a draw lasts more than 1e-9 s (and the time limit is checked
    // after a draw: at least one sample, no IncompatibleEvidence). epsilonAt and rateAt are the
    // expected numbers of iterations.
    template < typename ENGINE, typename SETUP >
    static void checkSamplerStops(const gum::BayesNet< double >&              bn,
                                  std::initializer_list< ApproximationSTATE > criteria,
                                  gum::Size                                   epsilonAt,
                                  gum::Size                                   rateAt,
                                  SETUP&&                                     setup) {
      for (const auto criterion: criteria) {
        ENGINE engine(&bn);
        engine.setPeriodSize(100);
        setup(engine);
        switch (criterion) {
          case ApproximationSTATE::Epsilon :
            checkStopsOn(engine, criterion, 1e10, 100000, [&] { engine.makeInference(); });
            CHECK_EQ(engine.nbrIterations(), epsilonAt);
            break;
          case ApproximationSTATE::Rate :
            checkStopsOn(engine, criterion, 1e100, 100000, [&] { engine.makeInference(); });
            CHECK_EQ(engine.nbrIterations(), rateAt);
            break;
          case ApproximationSTATE::Limit :
            // checked at every iteration, not only at the end of a period
            checkStopsOn(engine, criterion, 250, 100000, [&] { engine.makeInference(); });
            CHECK_EQ(engine.nbrIterations(), gum::Size(250));
            break;
          default :
            checkStopsOn(engine, criterion, 1e-9, 100000, [&] { engine.makeInference(); });
            CHECK_GE(engine.nbrIterations(), gum::Size(1));
            break;
        }
      }
    }

    template < typename ENGINE >
    static void checkVirtualLBPSizeSetter(const gum::BayesNet< double >& bn) {
      ENGINE engine(&bn);
      onlyMaxIterStops(engine, 100);
      engine.setMaxIter(200);
      engine.setVirtualLBPSize(250);
      engine.makeInference();
      CHECK(engine.isInferenceDone());

      // an invalid size is refused and changes nothing
      for (const double size: {0.0,
                               -1.0,
                               std::numeric_limits< double >::quiet_NaN(),
                               std::numeric_limits< double >::infinity()}) {
        CHECK_THROWS_AS(engine.setVirtualLBPSize(size), gum::OutOfBounds);
        CHECK_EQ(engine.virtualLBPSize(), 250.0);
        CHECK(engine.isInferenceDone());
      }

      // a new size invalidates the inference
      engine.setVirtualLBPSize(100);
      CHECK_EQ(engine.virtualLBPSize(), 100.0);
      CHECK(!engine.isInferenceDone());
    }
  };

  GUM_TEST(SamplingDefaults) {
    ConfigurationGuard guard;
    auto               bn = buildBN();

    checkSampling(gum::MonteCarloSampling< double >(&bn));
    checkSampling(gum::WeightedSampling< double >(&bn));
    checkSampling(gum::ImportanceSampling< double >(&bn));
  }

  GUM_TEST(GibbsDefaults) {
    ConfigurationGuard           guard;
    auto                         bn = buildBN();
    gum::GibbsSampling< double > gibbs(&bn);

    checkScheme(gibbs, 0.01, 1e-5, 10000000, 100, false);
    CHECK_EQ(gibbs.maxTime(), 6000.);
    CHECK_EQ(gibbs.burnIn(), gum::Size(300));
    CHECK_EQ(gibbs.nbrDrawnVar(), gum::Size(6));
    CHECK(gibbs.isDrawnAtRandom());
  }

  GUM_TEST(LoopyBeliefPropagationDefaults) {
    ConfigurationGuard                    guard;
    auto                                  bn = buildBN();
    gum::LoopyBeliefPropagation< double > lbp(&bn);

    checkScheme(lbp, 1e-8, 1e-10, 100, 1, false);
    // no timeout for the loopy belief propagation
    CHECK_EQ(lbp.maxTime(), 1.);
    CHECK(!lbp.isEnabledMaxTime());
  }

  GUM_TEST(HybridSamplingDefaults) {
    ConfigurationGuard guard;
    auto               bn = buildBN();

    gum::HybridMonteCarloSampling< double > hybridMC(&bn);
    CHECK_EQ(hybridMC.virtualLBPSize(), 5000.);
    checkSampling(hybridMC);

    gum::HybridGibbsSampling< double > hybridGibbs(&bn);
    CHECK_EQ(hybridGibbs.virtualLBPSize(), 5000.);
    CHECK_EQ(hybridGibbs.burnIn(), gum::Size(300));
  }

  GUM_TEST(GibbsKLDefaults) {
    ConfigurationGuard guard;
    auto               bn1 = buildBN();
    auto               bn2 = buildBN();

    gum::GibbsBNdistance< double > fromBNs(bn1, bn2);
    checkKL(fromBNs);
    CHECK_EQ(fromBNs.burnIn(), gum::Size(2000));
    CHECK_EQ(fromBNs.nbrDrawnVar(), gum::Size(2));
    CHECK(fromBNs.isDrawnAtRandom());

    gum::ExactBNdistance< double > exact(bn1, bn2);
    gum::GibbsBNdistance< double > fromKL(exact);
    checkKL(fromKL);
    CHECK_EQ(fromKL.burnIn(), gum::Size(2000));
    CHECK_EQ(fromKL.nbrDrawnVar(), gum::Size(2));
    // the two constructors behave the same way
    CHECK(fromKL.isDrawnAtRandom());
  }

  GUM_TEST(MonteCarloKLDefaults) {
    ConfigurationGuard guard;
    auto               bn1 = buildBN();
    auto               bn2 = buildBN();

    gum::MCBNDistance< double > fromBNs(bn1, bn2);
    checkKL(fromBNs);

    gum::ExactBNdistance< double > exact(bn1, bn2);
    gum::MCBNDistance< double >    fromKL(exact);
    checkKL(fromKL);
  }

  GUM_TEST(SectionsAreIndependent) {
    ConfigurationGuard guard;
    auto               bn   = buildBN();
    auto&              conf = gum::Configuration::instance();

    conf.set("sampling", "epsilon", "0.5");
    conf.set("sampling", "maxTime", "10");
    conf.set("sampling", "periodSize", "7");
    gum::MonteCarloSampling< double > mc(&bn);
    checkScheme(mc, 0.5, 1e-5, 10000000, 7, false);
    CHECK_EQ(mc.maxTime(), 10.);

    // Gibbs sampling reads the sampling section and then overrides epsilon and rate with its own
    // section
    gum::GibbsSampling< double > gibbs(&bn);
    CHECK_EQ(gibbs.periodSize(), gum::Size(7));
    CHECK_LT(std::abs(gibbs.epsilon() - 0.01), 1e-15);

    // other schemes are not concerned
    checkScheme(gum::LoopyBeliefPropagation< double >(&bn), 1e-8, 1e-10, 100, 1, false);
    checkKL(gum::MCBNDistance< double >(bn, bn));
    conf.reset();   // the defaults again

    checkSampling(gum::MonteCarloSampling< double >(&bn));
  }

  GUM_TEST(GibbsParametersAreReadFromTheConfiguration) {
    auto  bn   = buildBN();
    auto& conf = gum::Configuration::instance();

    ConfigurationGuard guard;
    conf.set("gibbs", "epsilon", "0.3");
    conf.set("gibbs", "minEpsilonRate", "0.2");
    conf.set("gibbs", "burnIn", "11");
    conf.set("gibbs", "percentDrawnSample", "100");
    conf.set("gibbs", "drawnAtRandom", "False");

    gum::GibbsSampling< double > gibbs(&bn);
    CHECK_EQ(gibbs.epsilon(), 0.3);
    CHECK_EQ(gibbs.minEpsilonRate(), 0.2);
    CHECK_EQ(gibbs.burnIn(), gum::Size(11));
    CHECK_EQ(gibbs.nbrDrawnVar(), gum::Size(11));
    CHECK(!gibbs.isDrawnAtRandom());

    // a percentage out of [0, 100] is refused by the configuration, and the value is kept
    CHECK_THROWS_AS(conf.set("gibbs", "percentDrawnSample", "500"), gum::InvalidArgument);
    CHECK_THROWS_AS(conf.set("gibbs", "percentDrawnSample", "-5"), gum::InvalidArgument);
    CHECK_EQ(gum::GibbsSampling< double >(&bn).nbrDrawnVar(), gum::Size(11));
    conf.set("gibbs", "percentDrawnSample", "0");
    CHECK_EQ(gum::GibbsSampling< double >(&bn).nbrDrawnVar(), gum::Size(1));
  }

  GUM_TEST(LoopyParametersAreReadFromTheConfiguration) {
    auto  bn   = buildBN();
    auto& conf = gum::Configuration::instance();

    ConfigurationGuard guard;
    conf.set("lbp", "maxIter", "3");
    conf.set("lbp", "epsilon", "0.1");
    conf.set("lbp", "verbosity", "True");
    conf.set("loopySampling", "virtualLBPSize", "12");

    checkScheme(gum::LoopyBeliefPropagation< double >(&bn), 0.1, 1e-10, 3, 1, true);
    CHECK_EQ(gum::HybridWeightedSampling< double >(&bn).virtualLBPSize(), 12.);
  }

  GUM_TEST(KLParametersAreReadFromTheConfiguration) {
    auto  bn1  = buildBN();
    auto  bn2  = buildBN();
    auto& conf = gum::Configuration::instance();

    ConfigurationGuard guard;
    conf.set("gibbsKL", "burnIn", "13");
    conf.set("gibbsKL", "maxTime", "42");
    conf.set("gibbsKL", "percentDrawnSample", "30");
    conf.set("gibbsKL", "drawnAtRandom", "False");
    conf.set("mcKL", "maxIter", "99");
    conf.set("mcKL", "periodSize", "9");

    gum::ExactBNdistance< double > exact(bn1, bn2);
    gum::GibbsBNdistance< double > fromKL(exact);
    CHECK_EQ(fromKL.burnIn(), gum::Size(13));
    CHECK_EQ(fromKL.maxTime(), 42.);
    CHECK_EQ(fromKL.nbrDrawnVar(), gum::Size(4));
    CHECK(!fromKL.isDrawnAtRandom());
    gum::GibbsBNdistance< double > fromBNs(bn1, bn2);
    CHECK_EQ(fromBNs.burnIn(), gum::Size(13));
    CHECK(!fromBNs.isDrawnAtRandom());

    gum::MCBNDistance< double > mc(bn1, bn2);
    CHECK_EQ(mc.maxIter(), gum::Size(99));
    CHECK_EQ(mc.periodSize(), gum::Size(9));
  }

  GUM_TEST(InvalidParametersAreRefused) {
    ConfigurationGuard guard;
    auto               bn   = buildBN();
    auto&              conf = gum::Configuration::instance();

    // an invalid value is refused by the configuration itself (domain of the key)
    CHECK_THROWS_AS(conf.set("lbp", "periodSize", "0"), gum::InvalidArgument);
    CHECK_THROWS_AS(conf.set("sampling", "maxIter", "-3"), gum::InvalidArgument);
    CHECK_THROWS_AS(conf.set("gibbs", "burnIn", "-1"), gum::InvalidArgument);
    CHECK_THROWS_AS(conf.set("gibbs", "percentDrawnSample", "101"), gum::InvalidArgument);
    conf.reset();   // the defaults again

    checkSampling(gum::MonteCarloSampling< double >(&bn));
  }

  GUM_TEST(ChangedParameterInvalidatesTheInference) {
    ConfigurationGuard guard;
    auto               bn = buildBN();

    {
      gum::MonteCarloSampling< double > engine(&bn);
      checkChangedParameterInvalidatesTheInference(engine, 100);
    }
    {
      gum::WeightedSampling< double > engine(&bn);
      checkChangedParameterInvalidatesTheInference(engine, 100);
    }
    {
      gum::ImportanceSampling< double > engine(&bn);
      checkChangedParameterInvalidatesTheInference(engine, 100);
    }
    {
      gum::GibbsSampling< double > engine(&bn);
      engine.setBurnIn(0);
      checkChangedParameterInvalidatesTheInference(engine, 100);
    }
    {
      gum::LoopyBeliefPropagation< double > engine(&bn);
      checkChangedParameterInvalidatesTheInference(engine, 1);
    }
    {
      gum::LoopySamplingInference< double, gum::ImportanceSampling > engine(&bn);
      checkChangedParameterInvalidatesTheInference(engine, 100);
    }
  }

  GUM_TEST(ChangedBurnInInvalidatesTheGibbsInference) {
    ConfigurationGuard guard;
    auto               bn = buildBN();

    gum::GibbsSampling< double > engine(&bn);
    onlyMaxIterStops(engine, 200);
    engine.setVerbosity(true);
    engine.setBurnIn(0);
    engine.setMaxIter(400);
    engine.makeInference();
    CHECK_EQ(engine.nbrIterations(), gum::Size(400));
    CHECK_EQ(engine.history().size(), gum::Size(2));   // periods starting at 200 and 400
    // the burn-in is done before the first iteration: the checks are not shifted
    engine.setBurnIn(300);
    CHECK(!engine.isInferenceDone());
    engine.makeInference();
    CHECK_EQ(engine.nbrIterations(), gum::Size(400));
    CHECK_EQ(engine.history().size(), gum::Size(2));
  }

  GUM_TEST(VirtualLBPSizeIsCheckedAndInvalidatesTheInference) {
    ConfigurationGuard guard;
    const auto         bn = buildLoopyBN();
    checkVirtualLBPSizeSetter< gum::HybridMonteCarloSampling< double > >(bn);
    checkVirtualLBPSizeSetter< gum::HybridWeightedSampling< double > >(bn);
    checkVirtualLBPSizeSetter< gum::HybridImportanceSampling< double > >(bn);
    checkVirtualLBPSizeSetter< gum::HybridGibbsSampling< double > >(bn);
  }

  GUM_TEST(StoppingCriteriaOfGibbsStartAfterTheBurnIn) {
    ConfigurationGuard guard;
    auto               bn = buildBN();
    using STATE           = gum::IApproximationSchemeConfiguration::ApproximationSchemeSTATE;

    const auto check = [](auto& engine, const auto& run) {
      // epsilon: checked at the end of the first period, even if it is shorter than the burn-in
      engine.setBurnIn(300);
      engine.setPeriodSize(100);
      engine.disableMinEpsilonRate();
      engine.setMaxIter(1000);
      engine.setEpsilon(1e10);
      run();
      CHECK_EQ(engine.stateApproximationScheme(), STATE::Epsilon);
      CHECK_EQ(engine.nbrIterations(), gum::Size(100));

      // time: the burn-in (longer than maxTime) is not counted
      engine.disableEpsilon();
      engine.setBurnIn(200000);
      engine.setMaxIter(10);
      engine.setMaxTime(0.02);
      run();
      CHECK_EQ(engine.stateApproximationScheme(), STATE::Limit);
      CHECK_EQ(engine.nbrIterations(), gum::Size(10));
    };

    gum::GibbsSampling< double > gibbs(&bn);
    check(gibbs, [&] { gibbs.makeInference(); });

    gum::BayesNet< double > other(bn);
    other.generateCPTs();
    gum::GibbsBNdistance< double > distance(bn, other);
    check(distance, [&] { distance.compute(); });
  }

  GUM_TEST(SamplersStopOnEachCriterion) {
    ConfigurationGuard guard;
    const auto         bn      = buildLoopyBN();
    const auto         nothing = [](auto&) {};
    using S                    = ApproximationSTATE;

    // already checked elsewhere: epsilon of Monte Carlo (DeterministicBNDoesNotStopAfterAFewSamples
    // in MonteCarloSamplingTestSuite), epsilon and limit of Gibbs
    // (StoppingCriteriaOfGibbsStartAfterTheBurnIn)
    checkSamplerStops< gum::MonteCarloSampling< double > >(bn,
                                                           {S::Rate, S::Limit, S::TimeLimit},
                                                           100,
                                                           200,
                                                           nothing);
    checkSamplerStops< gum::WeightedSampling< double > >(
        bn,
        {S::Epsilon, S::Rate, S::Limit, S::TimeLimit},
        100,
        200,
        nothing);
    checkSamplerStops< gum::ImportanceSampling< double > >(
        bn,
        {S::Epsilon, S::Rate, S::Limit, S::TimeLimit},
        100,
        200,
        nothing);
    checkSamplerStops< gum::GibbsSampling< double > >(bn,
                                                      {S::Rate, S::TimeLimit},
                                                      100,
                                                      200,
                                                      nothing);
  }

  GUM_TEST(LoopySamplersStopOnEachCriterion) {
    ConfigurationGuard guard;
    const auto         bn = buildLoopyBN();
    using S               = ApproximationSTATE;

    // Epsilon and rate are suspended until the samples outnumber the virtual samples of the LBP
    // prior (250 here instead of 5000): the checks at 100 and 200 are skipped, both criteria fire
    // at 300 (the rate compares the errors at 200 and 300: the error is recorded even while the
    // criteria are suspended). The limits on time and iterations are never suspended.
    const auto prior = [](auto& engine) { engine.setVirtualLBPSize(250); };
    const auto all   = {S::Epsilon, S::Rate, S::Limit, S::TimeLimit};
    checkSamplerStops< gum::HybridMonteCarloSampling< double > >(bn, all, 300, 300, prior);
    checkSamplerStops< gum::HybridWeightedSampling< double > >(bn, all, 300, 300, prior);
    checkSamplerStops< gum::HybridImportanceSampling< double > >(bn, all, 300, 300, prior);
    checkSamplerStops< gum::HybridGibbsSampling< double > >(bn, all, 300, 300, prior);
  }

  GUM_TEST(LoopyBeliefPropagationStopsOnEachCriterion) {
    ConfigurationGuard guard;
    // a network with a loop: the propagation is not exact after one sweep (as on a tree). It is
    // deterministic (fixed CPTs, fixed order of the nodes), its error is finite (no null
    // probability): it is below an epsilon of 1e10 at the first check, and the rate (computed from
    // the second iteration on) is below 1e100 at the second one
    const auto                            bn = buildLoopyBN();
    gum::LoopyBeliefPropagation< double > lbp(&bn);
    lbp.setPeriodSize(1);
    const auto run = [&] { lbp.makeInference(); };

    checkStopsOn(lbp, ApproximationSTATE::Epsilon, 1e10, 1000, run);
    CHECK_EQ(lbp.nbrIterations(), gum::Size(1));
    checkStopsOn(lbp, ApproximationSTATE::Rate, 1e100, 1000, run);
    CHECK_EQ(lbp.nbrIterations(), gum::Size(2));
    checkStopsOn(lbp, ApproximationSTATE::Limit, 3, 1000, run);
    CHECK_EQ(lbp.nbrIterations(), gum::Size(3));
    // disabled by default, it can be enabled
    checkStopsOn(lbp, ApproximationSTATE::TimeLimit, 1e-9, 1000, run);
  }
}   // namespace gum_tests
