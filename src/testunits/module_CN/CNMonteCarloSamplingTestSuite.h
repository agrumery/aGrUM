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


#include <format>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include <agrum/base/core/approximations/approximationSchemeListener.h>
#include <agrum/base/core/configuration/configuration.h>
#include <agrum/base/core/threads/threads.h>
#include <agrum/base/variables/rangeVariable.h>
#include <agrum/BN/BayesNet.h>
#include <agrum/BN/inference/lazyPropagation.h>
#include <agrum/BN/inference/ShaferShenoyInference.h>
#include <agrum/BN/inference/variableElimination.h>
#include <agrum/CN/credalNet.h>
#include <agrum/CN/inference/CNMonteCarloSampling.h>

#include <agrum/base/core/utils_string.h>
#include <testunits/gumtest/AgrumApproximationUtils.h>
#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>


#define GET_CN_PATH_STR(x) xstrfy(GUM_SRC_PATH) "/testunits/ressources/cn/" #x

/**
 * @file
 * @brief Mono-threaded version
 * @author Matthieu HOURBRACQ and Pierre-Henri WUILLEMIN(_at_LIP6)
 *
 * TestSuite operations are NOT thread safe (yet ?)
 */

namespace gum_tests {
  ////////////////////////////////////////////////////////////////////
  class CNMonteCarloSamplingListener: public gum::ApproximationSchemeListener {
    protected:
    int         nbr_;
    std::string msg_;

    public:
    CNMonteCarloSamplingListener(gum::ApproximationScheme& aS) :
        gum::ApproximationSchemeListener(aS), nbr_(0), msg_("") {}

    void whenProgress(const void* buffer, const gum::Size a, const double b, const double c) {
      nbr_++;
    }

    // the last period is notified by whenStop, not by whenProgress
    void whenStop(const void* buffer, std::string_view s) {
      nbr_++;
      msg_ = s;
    }

    int nbr() { return nbr_; }

    std::string& msg() { return msg_; }
  };   // end of : class mcSamplingListener

  ////////////////////////////////////////////////////////////////
  // whether CNMonteCarloSampling accepts ENGINE as the inference engine of its threads
  template < class ENGINE >
  concept CanSampleWith
      = requires { typename gum::credal::CNMonteCarloSampling< double, ENGINE >; };

  struct CNMonteCarloSamplingTestSuite {
    protected:

    protected:

    public:
    gum::credal::CredalNet< double >* cn;

    // not dynamic (2U network - fast)
    void initCNet() {
#ifdef _OPENMP
      GUM_DEBUG_ONLY(gum::setNumberOfThreads(1););
#endif

      gum::BayesNet< double >  monBNa;
      gum::BIFReader< double > readera(&monBNa, GET_CN_PATH_STR(2Umin.bif));
      REQUIRE_EQ(readera.proceed(), gum::Size(0));

      gum::BayesNet< double >  monBNb;
      gum::BIFReader< double > readerb(&monBNb, GET_CN_PATH_STR(2Umax.bif));
      REQUIRE_EQ(readerb.proceed(), gum::Size(0));

      cn = new gum::credal::CredalNet< double >(monBNa, monBNb);

      cn->intervalToCredal();
    }

    // dynamic (dynaCheese network - slow)
    void initDCNet() {
#ifdef _OPENMP
      GUM_DEBUG_ONLY(gum::setNumberOfThreads(1);)
#endif

      gum::BayesNet< double >  monBNa;
      gum::BIFReader< double > readera(&monBNa, GET_CN_PATH_STR(bn_c_3.bif));
      REQUIRE_EQ(readera.proceed(), gum::Size(0));

      gum::BayesNet< double >  monBNb;
      gum::BIFReader< double > readerb(&monBNb, GET_CN_PATH_STR(den_c_3.bif));
      REQUIRE_EQ(readerb.proceed(), gum::Size(0));

      cn = new gum::credal::CredalNet< double >(monBNa, monBNb);

      double beta = 0.8;
      cn->contaminate(beta, false);
    }

    void clearCNet() { delete cn; }

    // the lower and upper marginals are probabilities with min <= max, and so are the expectations
    void checkTheBounds(const gum::credal::CNMonteCarloSampling< double >& mcs) const {
      const double eps = gum::config().epsilonStandard();
      for (const auto node: cn->current_bn().nodes()) {
        const auto pmin = mcs.marginalMin(node);
        const auto pmax = mcs.marginalMax(node);
        for (gum::Instantiation inst(pmin); !inst.end(); inst.inc()) {
          CHECK(pmin.get(inst) >= -eps);
          CHECK(pmin.get(inst) <= pmax.get(inst) + eps);
          CHECK(pmax.get(inst) <= 1.0 + eps);
        }
        CHECK(mcs.expectationMin(node) <= mcs.expectationMax(node) + eps);
      }
    }

    // not dynamic (2U network) - with evidence
    // end of : testCNMonteCarloSamplingInference (2U network)

    // dynamic (dynaCheese) - strong indep
    // end of : testCNMonteCarloSamplingInferenceDStrong

    // dynamic (dynaCheese) - repetitive indep
    // end of : testCNMonteCarloSamplingInferenceDRep (dynamic - dynacheese)

    // with dynamic network
    // end of : testCNMonteCarloSamplingListener

  };   // end of : class CNMonteCarloSamplingTestSuite

  GUM_TEST(CNMonteCarloSamplingInference) {
    initCNet();

    // using gum::LazyPropagation<double> by default
    gum::credal::CNMonteCarloSampling< double > mcs(*cn);

    // evidence from file
    GUM_CHECK_ASSERT_THROWS_NOTHING(mcs.insertEvidenceFile(GET_CN_PATH_STR(L2U.evi)););

    GUM_CHECK_ASSERT_THROWS_NOTHING(mcs.eraseAllEvidence(););


    // evidence from map
    std::map< std::string, std::vector< double > > eviMap;
    std::vector< double >                          evi0(2, 0);
    evi0[0] = 1;
    std::vector< double > evi1(2, 0);
    evi1[1]     = 1;
    eviMap["L"] = evi1;
    eviMap["G"] = evi0;


    GUM_CHECK_ASSERT_THROWS_NOTHING(mcs.insertEvidence(eviMap););

    GUM_CHECK_ASSERT_THROWS_NOTHING(mcs.eraseAllEvidence(););


    mcs.setRepetitiveIndependence(false);
    mcs.setMaxTime(1);

    // mcs.storeBNOpt ( true );

    std::map< std::string, std::vector< double > > modals;
    std::vector< double >                          binaryModal(2, 0);
    binaryModal[1] = 1;


    // modalities from map
    // from file with dynamic network, not 2U
    try {
      for (const auto node: cn->current_bn().nodes())
        modals[cn->current_bn().variable(node).name()] = binaryModal;
    } catch (gum::Exception& e) {
      GUM_SHOWERROR(e);
      CHECK(false);
    }


    GUM_CHECK_ASSERT_THROWS_NOTHING(mcs.insertModals(modals););
    try {
      mcs.makeInference();
    } catch (gum::Exception& e) {
      GUM_SHOWERROR(e);
      CHECK(false);
    }


    try {
      checkTheBounds(mcs);
    } catch (gum::Exception& e) {
      GUM_SHOWERROR(e);
      CHECK(false);
    }


    GUM_CHECK_ASSERT_THROWS_NOTHING(mcs.eraseAllEvidence(););

    clearCNet();
  }

  GUM_TEST(CNMonteCarloSamplingInferenceDStrong) {
    initDCNet();

    using exp = std::vector< double >;

    gum::credal::CNMonteCarloSampling< double > mcs(*cn);

    //////////////////////////////////////////////////////
    // strong independence
    //////////////////////////////////////////////////////

    // evidence from file

    GUM_CHECK_ASSERT_THROWS_NOTHING(mcs.insertEvidenceFile(GET_CN_PATH_STR(f_3.evi)););

    mcs.setRepetitiveIndependence(false);
    mcs.setMaxTime(1);

    // modalities from file
    GUM_CHECK_ASSERT_THROWS_NOTHING(mcs.insertModalsFile(GET_CN_PATH_STR(modalities.modal)););

    GUM_CHECK_ASSERT_THROWS_NOTHING(mcs.makeInference(););

    try {
      checkTheBounds(mcs);
    } catch (gum::Exception& e) {
      GUM_SHOWERROR(e);
      CHECK(false);
    }

    GUM_CHECK_ASSERT_THROWS_NOTHING(mcs.dynamicExpectations(););

    try {
      // exp ekm_inf ( mcs.dynamicExpectationMin ( "km" ) );
      // exp ekm_sup ( mcs.dynamicExpectationMax ( "km" ) );
      // exp elo_inf ( mcs.dynamicExpectationMin ( "lo" ) );
      // exp elo_sup ( mcs.dynamicExpectationMax ( "lo" ) );
      exp etemp_inf(mcs.dynamicExpectationMin("temp"));
      exp etemp_sup(mcs.dynamicExpectationMax("temp"));
    } catch (gum::Exception& e) {
      GUM_SHOWERROR(e);
      CHECK(false);
    }

    // saveExpectations: one line per variable (its name, then its expectations), the minima then
    // the maxima, every number read back exactly
    {
      TemporaryFile file(".exp");
      GUM_CHECK_ASSERT_THROWS_NOTHING(mcs.saveExpectations(file.path));
      std::vector< std::string > lines;
      {
        std::ifstream in(file.path);
        for (std::string line; std::getline(in, line);)
          lines.push_back(line);
      }
      CHECK_FALSE(lines.empty());
      CHECK_EQ(lines.size() % 2, static_cast< std::size_t >(0));
      std::set< std::string > minNames, maxNames;
      for (std::size_t l = 0; l < lines.size(); ++l) {
        std::istringstream words(lines[l]);
        std::string        name, rest;
        words >> name;
        std::getline(words, rest);
        const bool isMin = l < lines.size() / 2;
        (isMin ? minNames : maxNames).insert(name);
        CHECK_EQ(gum::parseDecimals(rest),
                 isMin ? mcs.dynamicExpectationMin(name) : mcs.dynamicExpectationMax(name));
      }
      CHECK_EQ(minNames.size(), lines.size() / 2);   // each name once among the minima
      CHECK_EQ(minNames, maxNames);
    }

    GUM_CHECK_ASSERT_THROWS_NOTHING(mcs.eraseAllEvidence(););

    clearCNet();
  }

  GUM_TEST(CNMonteCarloSamplingInferenceDRep) {
    initDCNet();
    using exp = std::vector< double >;

    gum::credal::CNMonteCarloSampling< double > mcs(*cn);

    //////////////////////////////////////////////////////
    // repetitive independence
    //////////////////////////////////////////////////////

    // evidence from file
    GUM_CHECK_ASSERT_THROWS_NOTHING(mcs.insertEvidenceFile(GET_CN_PATH_STR(f_3.evi)););

    mcs.setRepetitiveIndependence(true);
    mcs.setMaxTime(1);

    // modalities from file
    GUM_CHECK_ASSERT_THROWS_NOTHING(mcs.insertModalsFile(GET_CN_PATH_STR(modalities.modal)););

    GUM_CHECK_ASSERT_THROWS_NOTHING(mcs.makeInference(););

    try {
      checkTheBounds(mcs);
    } catch (gum::Exception& e) {
      GUM_SHOWERROR(e);
      CHECK(false);
    }

    GUM_CHECK_ASSERT_THROWS_NOTHING(mcs.dynamicExpectations(););

    try {
      // exp ekm_inf ( mcs.dynamicExpectationMin ( "km" ) );
      // exp ekm_sup ( mcs.dynamicExpectationMax ( "km" ) );
      // exp elo_inf ( mcs.dynamicExpectationMin ( "lo" ) );
      // exp elo_sup ( mcs.dynamicExpectationMax ( "lo" ) );
      exp etemp_inf(mcs.dynamicExpectationMin("temp"));
      exp etemp_sup(mcs.dynamicExpectationMax("temp"));
    } catch (gum::Exception& e) {
      GUM_SHOWERROR(e);
      CHECK(false);
    }

    GUM_CHECK_ASSERT_THROWS_NOTHING(mcs.eraseAllEvidence(););

    clearCNet();
  }

  // each sample has its own seed: the same samples, hence the same result, whatever the number of
  // threads (a seed gives the same result on every machine; the inference engine of each thread may
  // round the posteriors differently). The inference stops on the number of samples only: the same
  // number in both runs, whatever the speed of the machine (a debug build never reaches the default
  // epsilon within the default maximum time)
  GUM_TEST(CNMonteCarloSamplingDoesNotDependOnTheNumberOfThreads) {
    gum::RandomGeneratorGuard randomGuard;   // the seed of the run is given back at the end

    initCNet();
    const auto seed
        = static_cast< unsigned int >(gum::randomValue(1u << 30)) + 1;   // not 0 (clock)

    std::vector< gum::Tensor< double > > results[2];
    for (int run = 0; run < 2; ++run) {
      gum::initRandom(seed);
      gum::credal::CNMonteCarloSampling< double > mcs(*cn);
      mcs.setNumberOfThreads(run == 0 ? 1 : 4);
      mcs.disableEpsilon();
      mcs.disableMaxTime();
      mcs.setMaxIter(1000);
      GUM_CHECK_ASSERT_THROWS_NOTHING(mcs.makeInference());
      REQUIRE(mcs.stateApproximationScheme()
              == gum::IApproximationSchemeConfiguration::ApproximationSchemeSTATE::Limit);
      REQUIRE_EQ(mcs.nbrIterations(), static_cast< gum::Size >(1000));
      for (const auto node: cn->current_bn().nodes()) {
        results[run].push_back(mcs.marginalMin(node));
        results[run].push_back(mcs.marginalMax(node));
      }
    }
    REQUIRE_EQ(results[0].size(), results[1].size());
    for (std::size_t k = 0; k < results[0].size(); ++k)
      GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS_DELTA(results[0][k],
                                                    results[1][k],
                                                    gum::config().epsilonStandard());

    clearCNet();
  }

  // the Bayes nets, inference engines and evidence of the threads are released by a new inference
  // and by the destructor, not only by eraseAllEvidence (checked by the object counters of the
  // debug mode)
  GUM_TEST(CNMonteCarloSamplingCanRunTwiceWithoutErasingTheEvidence) {
    initCNet();
    const double eps = gum::config().epsilonStandard();
    for (const bool storeBNOpt: {false, true}) {
      gum::credal::CNMonteCarloSampling< double > mcs(*cn);
      mcs.storeBNOpt(storeBNOpt);
      mcs.disableEpsilon();
      mcs.disableMaxTime();
      mcs.setMaxIter(mcs.periodSize());   // a single period
      for (int run = 0; run < 2; ++run) {
        GUM_CHECK_ASSERT_THROWS_NOTHING(mcs.makeInference());
        CHECK_EQ(mcs.nbrIterations(), mcs.periodSize());
        for (const auto node: cn->current_bn().nodes()) {   // no modalities: no expectation
          const auto pmin = mcs.marginalMin(node);
          const auto pmax = mcs.marginalMax(node);
          for (gum::Instantiation inst(pmin); !inst.end(); inst.inc()) {
            CHECK(pmin.get(inst) >= -eps);
            CHECK(pmin.get(inst) <= pmax.get(inst) + eps);
            CHECK(pmax.get(inst) <= 1.0 + eps);
          }
        }
      }
    }
    clearCNet();
  }

  // the marginals of all the nodes are merged whatever the number of threads at construction (with
  // 1 or 2 threads, the ranges of the threads used to stop after the first nodes, which kept their
  // initial bounds min=1, max=0)
  GUM_TEST(CNMonteCarloSamplingWithFewThreads) {
    initDCNet();
    NumberOfThreadsGuard threads;   // the global number of threads is restored even on failure
    for (const unsigned int nt: {1u, 2u, 4u}) {
      gum::setNumberOfThreads(nt);
      gum::credal::CNMonteCarloSampling< double > mcs(*cn);
      mcs.setMaxTime(60);   // stop on epsilon, never on the time
      GUM_CHECK_ASSERT_THROWS_NOTHING(mcs.insertModalsFile(GET_CN_PATH_STR(modalities.modal)));
      GUM_CHECK_ASSERT_THROWS_NOTHING(mcs.makeInference());
      checkTheBounds(mcs);
    }
    clearCNet();
  }

  // the constructor sets the default criteria; the inference keeps the user's ones
  GUM_TEST(CNMonteCarloSamplingKeepsTheUserCriteria) {
    initCNet();
    gum::credal::CNMonteCarloSampling< double > mcs(*cn);

    const double floor = 1000 * std::numeric_limits< double >::epsilon();
    CHECK(mcs.isEnabledEpsilon());
    CHECK_EQ(mcs.epsilon(), floor);
    CHECK(!mcs.isEnabledMinEpsilonRate());
    CHECK(!mcs.isEnabledMaxIter());
    CHECK(mcs.isEnabledMaxTime());

    // below the floor, the result would depend on the number of threads
    CHECK_THROWS_AS(mcs.setEpsilon(floor / 2), gum::OutOfBounds);
    CHECK_THROWS_AS(mcs.setEpsilon(0), gum::OutOfBounds);
    CHECK_EQ(mcs.epsilon(), floor);

    // only maxIter stops the inference
    mcs.disableEpsilon();
    mcs.setMaxIter(3000);
    mcs.setMaxTime(60);
    GUM_CHECK_ASSERT_THROWS_NOTHING(mcs.makeInference());
    CHECK_EQ(mcs.stateApproximationScheme(),
             gum::IApproximationSchemeConfiguration::ApproximationSchemeSTATE::Limit);
    CHECK_EQ(mcs.nbrIterations(), static_cast< gum::Size >(3000));
    CHECK(!mcs.isEnabledEpsilon());
    CHECK(mcs.isEnabledMaxIter());

    clearCNet();
  }

  GUM_TEST(CNMonteCarloSamplingDefaultsComeFromTheConfiguration) {
    initCNet();
    {
      gum::credal::CNMonteCarloSampling< double > mcs(*cn);
      CHECK_EQ(mcs.maxTime(), 60.);
      CHECK(mcs.isEnabledMaxTime());
      CHECK_EQ(mcs.periodSize(), static_cast< gum::Size >(1000));
    }
    {
      auto&              conf = gum::Configuration::instance();
      ConfigurationGuard guard;
      conf.set("CNMontecarlo", "maxTime", "12.5");
      conf.set("CNMontecarlo", "periodSize", "20");
      gum::credal::CNMonteCarloSampling< double > mcs(*cn);
      CHECK_EQ(mcs.maxTime(), 12.5);
      CHECK(mcs.isEnabledMaxTime());
      CHECK_EQ(mcs.periodSize(), static_cast< gum::Size >(20));
    }
    clearCNet();
  }

  GUM_TEST(CNMonteCarloSamplingHistoryHasOneErrorPerPeriod) {
    // the history only contains the errors of the sampled periods
    initCNet();
    gum::credal::CNMonteCarloSampling< double > mcs(*cn);
    mcs.setVerbosity(true);
    mcs.disableEpsilon();
    mcs.setPeriodSize(100);
    mcs.setMaxIter(500);
    GUM_CHECK_ASSERT_THROWS_NOTHING(mcs.makeInference());
    CHECK_EQ(mcs.nbrIterations(), static_cast< gum::Size >(500));
    CHECK_EQ(mcs.history().size(), static_cast< gum::Size >(5));
    clearCNet();
  }

  GUM_TEST(CNMonteCarloSamplingListener) {
    initDCNet();
    gum::credal::CNMonteCarloSampling< double > mcs(*cn);

    // evidence from file
    GUM_CHECK_ASSERT_THROWS_NOTHING(mcs.insertEvidenceFile(GET_CN_PATH_STR(f_3.evi)););

    mcs.setRepetitiveIndependence(false);
    mcs.setMaxTime(1);

    /// mcs.setBurnIn( 100000 ); // so we can test time out criterion during
    /// burn
    /// in
    mcs.setPeriodSize(10);

    CNMonteCarloSamplingListener mcl(mcs);

    GUM_CHECK_ASSERT_THROWS_NOTHING(mcs.makeInference(););

    /// time out criterion during burn in test
    CHECK_EQ(mcl.nbr() * mcs.periodSize(), mcs.nbrIterations());
    CHECK_NE(mcl.msg(), std::string(""));

    GUM_CHECK_ASSERT_THROWS_NOTHING(mcs.eraseAllEvidence(););

    clearCNet();
  }

  GUM_TEST(ApproximatedBinarizationKeepsTheParentConfigurations) {
    // a precise credal network (min = max) binarized with parents whose domain size is not a power
    // of 2: sampling gives the exact posteriors of the Bayesian network
    auto                           bn = gum::BayesNet< double >::fastPrototype("X[3]->Y[2]<-Z[3]");
    gum::LazyPropagation< double > exact(&bn);
    exact.makeInference();

    gum::credal::CredalNet< double > cnet(bn, bn);
    cnet.intervalToCredal();
    cnet.approximatedBinarization();
    cnet.computeBinaryCPTMinMax();

    gum::credal::CNMonteCarloSampling< double > mc(cnet);
    mc.makeInference();

    // probability of the k-th value in a tensor over one variable
    const auto proba = [](const gum::Tensor< double >& t, gum::Idx k) {
      gum::Instantiation inst(t);
      inst.chgVal(0, k);
      return t.get(inst);
    };
    const auto& bin = cnet.current_bn();
    CHECK_EQ(proba(mc.marginalMin(bin.idFromName("Y")), 1),
             doctest::Approx(proba(exact.posterior("Y"), 1)).epsilon(1e-9));
    for (const std::string name: {"X", "Z"})
      for (gum::Idx k = 0; k < 3; ++k) {
        const auto indic = bin.idFromName(std::format("{}-v{}", name, k));
        CHECK_EQ(proba(mc.marginalMin(indic), 1),
                 doctest::Approx(proba(exact.posterior(name), k)).epsilon(1e-9));
      }
  }

  // the sampling stops on each criterion enabled by the user (the limit of iterations is checked by
  // CNMonteCarloSamplingKeepsTheUserCriteria). The criteria are checked after each period of 10
  // samples, whatever the samples: the error (largest change of a bound) is finite, hence below an
  // epsilon of 1e10 at the first check; the rate is computed from the second check on, and a finite
  // rate (or the minimal rate itself when no bound changed) is below 1e100; a period lasts more
  // than 1e-9 s
  GUM_TEST(CNMonteCarloSamplingStopsOnEachCriterion) {
    initCNet();
    for (const auto criterion: {gum_tests::ApproximationSTATE::Epsilon,
                                gum_tests::ApproximationSTATE::Rate,
                                gum_tests::ApproximationSTATE::TimeLimit}) {
      gum::credal::CNMonteCarloSampling< double > mcs(*cn);
      mcs.setPeriodSize(10);
      const auto run = [&mcs] { mcs.makeInference(); };
      switch (criterion) {
        case gum_tests::ApproximationSTATE::Epsilon :
          gum_tests::checkStopsOn(mcs, criterion, 1e10, 100000, run);
          CHECK_EQ(mcs.nbrIterations(), static_cast< gum::Size >(10));
          break;
        case gum_tests::ApproximationSTATE::Rate :
          // disabled by default, it can be enabled
          gum_tests::checkStopsOn(mcs, criterion, 1e100, 100000, run);
          CHECK_EQ(mcs.nbrIterations(), static_cast< gum::Size >(20));
          break;
        default :
          gum_tests::checkStopsOn(mcs, criterion, 1e-9, 100000, run);
          CHECK_EQ(mcs.nbrIterations(), static_cast< gum::Size >(10));
          break;
      }
    }
    clearCNet();
  }

  // the engine of the threads must give log2 P(e): VariableElimination does not
  // the sampled Bayes nets in which the evidence is impossible are skipped; the inference raises
  // only if the evidence is impossible in all of them
  GUM_TEST(CNMonteCarloSamplingWithAnEvidenceImpossibleInSomeVertices) {
    // B=1 is impossible only when both rows of the CPT of B take their vertex (1, 0)
    auto bnmin = gum::BayesNet< double >::fastPrototype("A->B");
    bnmin.cpt("A").fillWith({0.6, 0.4});
    bnmin.cpt("B").fillWith({0.7, 0.0, 0.7, 0.0});
    auto bnmax = gum::BayesNet< double >(bnmin);
    bnmax.cpt("B").fillWith({1.0, 0.3, 1.0, 0.3});
    gum::credal::CredalNet< double > cnet(bnmin, bnmax);
    cnet.intervalToCredal();
    cnet.computeBinaryCPTMinMax();

    gum::credal::CNMonteCarloSampling< double > mcs(cnet);
    mcs.disableEpsilon();
    mcs.disableMaxTime();
    mcs.setMaxIter(mcs.periodSize());   // a single period
    mcs.insertEvidence(std::map< std::string, std::vector< double > >{{"B", {0.0, 1.0}}});
    GUM_CHECK_ASSERT_THROWS_NOTHING(mcs.makeInference());
    const auto& bn   = cnet.current_bn();
    const auto  pmin = mcs.marginalMin(bn.idFromName("A"));
    const auto  pmax = mcs.marginalMax(bn.idFromName("A"));
    for (gum::Instantiation inst(pmin); !inst.end(); inst.inc())
      CHECK_LE(pmin.get(inst), pmax.get(inst));
  }

  GUM_TEST(CNMonteCarloSamplingRaisesOnAnEvidenceImpossibleInAllVertices) {
    auto bnmin = gum::BayesNet< double >::fastPrototype("A->B");
    bnmin.cpt("A").fillWith({0.6, 0.4});
    bnmin.cpt("B").fillWith({1.0, 0.0, 1.0, 0.0});   // B never takes the value 1
    auto                             bnmax = gum::BayesNet< double >(bnmin);
    gum::credal::CredalNet< double > cnet(bnmin, bnmax);
    cnet.intervalToCredal();
    cnet.computeBinaryCPTMinMax();

    gum::credal::CNMonteCarloSampling< double > mcs(cnet);
    mcs.disableEpsilon();
    mcs.disableMaxTime();
    mcs.setMaxIter(mcs.periodSize());
    mcs.insertEvidence(std::map< std::string, std::vector< double > >{{"B", {0.0, 1.0}}});
    CHECK_THROWS_AS(mcs.makeInference(), gum::IncompatibleEvidence&);
  }

  // A -> O0..O399, Oi = 0 observed, of probability 0.1 (A = 0) or 0.15 (A = 1): P(e) is about
  // 1e-400, below the smallest double. The credal network is precise (bnmin = bnmax): the bounds of
  // A are the posterior of the Bayes net, no sample is skipped as incompatible
  GUM_TEST(CNMonteCarloSamplingWithAnEvidenceBelowTheSmallestDouble) {
    constexpr int           n = 400;
    gum::BayesNet< double > bn;
    const auto              a = bn.add(gum::RangeVariable("A", "", 0, 1));
    bn.cpt(a).fillWith({0.6, 0.4});
    for (int i = 0; i < n; ++i) {
      const auto o = bn.add(gum::RangeVariable("O" + std::to_string(i), "", 0, 1));
      bn.addArc(a, o);
      bn.cpt(o).fillWith({0.1, 0.9, 0.15, 0.85});
    }

    gum::LazyPropagation< double > lp(&bn);
    for (int i = 0; i < n; ++i)
      lp.addEvidence("O" + std::to_string(i), 0);
    CHECK_EQ(lp.evidenceProbability(), 0.0);   // the underflow regime
    const auto& expected = lp.posterior("A");

    gum::credal::CredalNet< double > cnet(bn, bn);
    cnet.intervalToCredal();
    cnet.computeBinaryCPTMinMax();

    gum::credal::CNMonteCarloSampling< double > mcs(cnet);
    mcs.disableEpsilon();
    mcs.disableMaxTime();
    mcs.setMaxIter(mcs.periodSize());   // a single period
    std::map< std::string, std::vector< double > > evidence;
    for (int i = 0; i < n; ++i)
      evidence["O" + std::to_string(i)] = {1.0, 0.0};
    mcs.insertEvidence(evidence);
    GUM_CHECK_ASSERT_THROWS_NOTHING(mcs.makeInference());

    const auto id   = cnet.current_bn().idFromName("A");
    const auto pmin = mcs.marginalMin(id);
    const auto pmax = mcs.marginalMax(id);
    REQUIRE_EQ(pmin.domainSize(), expected.domainSize());
    gum::Instantiation inst(expected);   // one variable A, same order of its values
    gum::Instantiation inst_cn(pmin);
    for (inst.setFirst(), inst_cn.setFirst(); !inst.end(); inst.inc(), inst_cn.inc()) {
      CHECK_EQ(pmin[inst_cn], doctest::Approx(expected[inst]).epsilon(1e-9));
      CHECK_EQ(pmax[inst_cn], doctest::Approx(expected[inst]).epsilon(1e-9));
    }
  }

  GUM_TEST(CNMonteCarloSamplingEngines) {
    CHECK(CanSampleWith< gum::LazyPropagation< double > >);
    CHECK(CanSampleWith< gum::ShaferShenoyInference< double > >);
    CHECK(!CanSampleWith< gum::VariableElimination< double > >);

    initCNet();
    gum::credal::CNMonteCarloSampling< double, gum::ShaferShenoyInference< double > > mcs(*cn);
    mcs.setMaxTime(1);
    mcs.makeInference();
    CHECK(mcs.nbrIterations() > 0);
    clearCNet();
  }

  // the summary of the engine (name, nodes, evidence, queries, whether the results are up to date)
  // and the bounds of every state, readable only when the results are up to date
  GUM_TEST(Summary) {
    auto bn = gum::BayesNet< double >::fastPrototype("A->B");
    bn.cpt("A").fillWith({0.25, 0.75});
    bn.cpt("B").fillWith({0.5, 0.5, 0.5, 0.5});
    gum::credal::CredalNet< double > cnet(bn, bn);

    gum::credal::CNMonteCarloSampling< double > mcs(cnet);
    CHECK_EQ(mcs.engineName(), "CNMonteCarloSampling");
    CHECK_EQ(mcs.toString(),
             "CNMonteCarloSampling{nodes: 2, evidence: 0, queries: 0, results: out of date}");
    CHECK_THROWS_AS(mcs.posteriorsToString(), const gum::OperationNotAllowed&);

    gum::NodeProperty< std::vector< bool > > query;
    query.insert(bn.idFromName("B"), {false, true});
    mcs.insertQuery(query);
    mcs.makeInference();
    CHECK_EQ(mcs.toString(),
             "CNMonteCarloSampling{nodes: 2, evidence: 0, queries: 1, results: up to date}");
    CHECK_EQ(mcs.posteriorsToString(),
             "P(A=0|e) = [0.25, 0.25]\n"
             "P(A=1|e) = [0.75, 0.75]\n"
             "P(B=0|e) = [0.5, 0.5]\n"
             "P(B=1|e) = [0.5, 0.5] QUERY\n");

    mcs.addEvidence("A", 0);
    CHECK_EQ(mcs.toString(),
             "CNMonteCarloSampling{nodes: 2, evidence: 1, queries: 1, results: out of date}");
    CHECK_THROWS_AS(mcs.posteriorsToString(), const gum::OperationNotAllowed&);
  }

  // a tensor given as evidence is over a single variable of the credal net, with its domain size
  GUM_TEST(EvidenceTensorIsChecked) {
    const auto                                  bn = gum::BayesNet< double >::fastPrototype("A->B");
    gum::credal::CredalNet< double >            cn(bn, bn);
    gum::credal::CNMonteCarloSampling< double > mc(cn);
    gum::Tensor< double >                       two;
    two.add(bn.variable("A"));
    two.add(bn.variable("B"));
    two.fillWith(1.0);
    gum::LabelizedVariable bigger("A", "", 5);
    gum::Tensor< double >  large;
    large.add(bigger);
    large.fillWith(1.0);
    gum::Tensor< double > good;
    good.add(bn.variable("A"));
    good.fillWith({0.2, 0.8});
    CHECK_THROWS_AS(mc.addEvidence(two), const gum::InvalidArgument&);
    CHECK_THROWS_AS(mc.addEvidence(large), const gum::InvalidArgument&);
    CHECK_EQ(mc.nbrEvidence(), gum::Size(0));
    mc.addEvidence(good);
    CHECK_THROWS_AS(mc.chgEvidence(large), const gum::InvalidArgument&);
    CHECK_THROWS_AS(mc.chgEvidence(two), const gum::InvalidArgument&);
    GUM_CHECK_ASSERT_THROWS_NOTHING(mc.chgEvidence(good));
  }

}   // namespace gum_tests
