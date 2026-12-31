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


#include <algorithm>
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
#include <agrum/base/variables/discretizedVariable.h>
#include <agrum/base/variables/integerVariable.h>
#include <agrum/base/variables/labelizedVariable.h>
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

// insertModals, insertModalsFile, marginalMin and marginalMax are deprecated after 3.5.1: their
// behaviour is still tested until their removal
#if defined(__GNUC__) || defined(__clang__)
#  pragma GCC diagnostic push
#  pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#elif defined(_MSC_VER)
#  pragma warning(push)
#  pragma warning(disable : 4996)
#endif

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
      for (const auto node: cn->srcBN().nodes()) {
        const auto pmin = mcs.posteriorMin(node);
        const auto pmax = mcs.posteriorMax(node);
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
      for (const auto node: cn->srcBN().nodes())
        modals[cn->srcBN().variable(node).name()] = binaryModal;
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
      for (const auto node: cn->srcBN().nodes()) {
        results[run].push_back(mcs.posteriorMin(node));
        results[run].push_back(mcs.posteriorMax(node));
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
        for (const auto node: cn->srcBN().nodes()) {   // no modalities: no expectation
          const auto pmin = mcs.posteriorMin(node);
          const auto pmax = mcs.posteriorMax(node);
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
    mcs.setMaxTime(600);   // long enough for a debug build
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
    cnet.computeBinaryCPTMinMax();

    gum::credal::CNMonteCarloSampling< double > mcs(cnet);
    mcs.disableEpsilon();
    mcs.disableMaxTime();
    mcs.setMaxIter(mcs.periodSize());   // a single period
    mcs.insertEvidence(std::map< std::string, std::vector< double > >{{"B", {0.0, 1.0}}});
    GUM_CHECK_ASSERT_THROWS_NOTHING(mcs.makeInference());
    const auto& bn   = cnet.srcBN();
    const auto  pmin = mcs.posteriorMin(bn.idFromName("A"));
    const auto  pmax = mcs.posteriorMax(bn.idFromName("A"));
    for (gum::Instantiation inst(pmin); !inst.end(); inst.inc())
      CHECK_LE(pmin.get(inst), pmax.get(inst));
  }

  GUM_TEST(CNMonteCarloSamplingRaisesOnAnEvidenceImpossibleInAllVertices) {
    auto bnmin = gum::BayesNet< double >::fastPrototype("A->B");
    bnmin.cpt("A").fillWith({0.6, 0.4});
    bnmin.cpt("B").fillWith({1.0, 0.0, 1.0, 0.0});   // B never takes the value 1
    auto                             bnmax = gum::BayesNet< double >(bnmin);
    gum::credal::CredalNet< double > cnet(bnmin, bnmax);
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

    const auto id   = cnet.srcBN().idFromName("A");
    const auto pmin = mcs.posteriorMin(id);
    const auto pmax = mcs.posteriorMax(id);
    REQUIRE_EQ(pmin.domainSize(), expected.domainSize());
    gum::Instantiation inst(expected);   // one variable A, same order of its values
    gum::Instantiation inst_cn(pmin);
    for (inst.setFirst(), inst_cn.setFirst(); !inst.end(); inst.inc(), inst_cn.inc()) {
      CHECK_EQ(pmin[inst_cn], doctest::Approx(expected[inst]).epsilon(1e-9));
      CHECK_EQ(pmax[inst_cn], doctest::Approx(expected[inst]).epsilon(1e-9));
    }
  }

  // a precise credal network (bnmin = bnmax): the bounds of the expectations are the expectations
  // in the Bayes net. A -> my_var (ranges [0,1]): P(A) = [0.6, 0.4], P(my_var | A) = [0.7, 0.3],
  // [0.2, 0.8]; I (integer {0, 10}): [0.3, 0.7]; D (discretized [0, 2, 6]): [0.5, 0.5];
  // L (labelized {a, b}): [0.5, 0.5]
  static gum::BayesNet< double > expectationBN() {
    gum::BayesNet< double > bn;
    const auto              a = bn.add(gum::RangeVariable("A", "", 0, 1));
    const auto              v = bn.add(gum::RangeVariable("my_var", "", 0, 1));
    const auto              i = bn.add(gum::IntegerVariable("I", "", {0, 10}));
    const auto d = bn.add(gum::DiscretizedVariable< double >("D", "", {0.0, 2.0, 6.0}));
    const auto l = bn.add(gum::LabelizedVariable("L", "", {"a", "b"}));
    bn.addArc(a, v);
    bn.cpt(a).fillWith({0.6, 0.4});
    bn.cpt(v).fillWith({0.7, 0.3, 0.2, 0.8});
    bn.cpt(i).fillWith({0.3, 0.7});
    bn.cpt(d).fillWith({0.5, 0.5});
    bn.cpt(l).fillWith({0.5, 0.5});
    return bn;
  }

  static void oneShortInference(gum::credal::CNMonteCarloSampling< double >& mcs) {
    mcs.disableEpsilon();
    mcs.disableMaxTime();
    mcs.setMaxIter(mcs.periodSize());   // a single period
    mcs.makeInference();
  }

  // the expectations of every numerical variable use its values (the middle of the intervals of a
  // discretized variable), without any setting: E(A) = 0.4, E(my_var) = 0.6 * 0.3 + 0.4 * 0.8 =
  // 0.5 (a name with '_' is not cut), E(I) = 7, E(D) = 0.5 * 1 + 0.5 * 4 = 2.5; a labelized
  // variable has no expectation
  GUM_TEST(CNMonteCarloSamplingExpectations) {
    const auto                       bn = expectationBN();
    gum::credal::CredalNet< double > cnet(bn, bn);

    gum::credal::CNMonteCarloSampling< double > mcs(cnet);
    GUM_CHECK_ASSERT_THROWS_NOTHING(oneShortInference(mcs));

    for (const auto& [name, expected]:
         std::vector< std::pair< std::string, double > >{{"A", 0.4},
                                                         {"my_var", 0.5},
                                                         {"I", 7.0},
                                                         {"D", 2.5}}) {
      CAPTURE(name);
      CHECK_EQ(mcs.expectationMin(name), doctest::Approx(expected).epsilon(1e-9));
      CHECK_EQ(mcs.expectationMax(name), doctest::Approx(expected).epsilon(1e-9));
    }
    CHECK_EQ(mcs.expectationMin(bn.idFromName("I")), mcs.expectationMin("I"));
    CHECK_THROWS_AS(mcs.expectationMin("L"), gum::ArgumentError&);
    CHECK_THROWS_AS(mcs.expectationMax("L"), gum::ArgumentError&);
  }

  // the variables X_0, X_1 of a dynamic network give dynamic expectations (one per time step)
  // without any setting
  GUM_TEST(CNMonteCarloSamplingDynamicExpectations) {
    gum::BayesNet< double > dyn;
    for (const auto* name: {"X_0", "X_1"})
      dyn.add(gum::RangeVariable(name, "", 0, 1));
    dyn.addArc("X_0", "X_1");
    dyn.cpt("X_0").fillWith({0.5, 0.5});
    dyn.cpt("X_1").fillWith({0.9, 0.1, 0.2, 0.8});   // P(X_1 = 1) = 0.45
    gum::credal::CredalNet< double > cnet(dyn, dyn);

    gum::credal::CNMonteCarloSampling< double > mcs(cnet);
    GUM_CHECK_ASSERT_THROWS_NOTHING(oneShortInference(mcs));
    const auto& emin = mcs.dynamicExpectationMin("X");
    const auto& emax = mcs.dynamicExpectationMax("X");
    REQUIRE_EQ(emin.size(), std::size_t(2));
    REQUIRE_EQ(emax.size(), std::size_t(2));
    CHECK_EQ(emin[0], doctest::Approx(0.5).epsilon(1e-9));
    CHECK_EQ(emin[1], doctest::Approx(0.45).epsilon(1e-9));
    CHECK_EQ(emax[1], doctest::Approx(0.45).epsilon(1e-9));
  }

  // X_t form the dynamic variable X only if their steps are exactly 0..T: otherwise each variable
  // keeps its name (X_5000000 used to write far outside a vector, a missing step was 0)
  GUM_TEST(CNMonteCarloSamplingDynamicExpectationsSteps) {
    gum::BayesNet< double > bn;
    for (const auto* name: {"X_1", "X_2", "Y_5000000", "Z", "Z_0", "W_0", "W_1", "V_0", "V_x"})
      bn.add(gum::RangeVariable(name, "", 0, 1));
    bn.addArc("X_1", "X_2");
    for (const auto node: bn.nodes())
      bn.cpt(node).fillWith(0.5);
    bn.cpt("X_2").fillWith({0.9, 0.1, 0.2, 0.8});
    gum::credal::CredalNet< double > cnet(bn, bn);

    gum::credal::CNMonteCarloSampling< double > mcs(cnet);
    GUM_CHECK_ASSERT_THROWS_NOTHING(oneShortInference(mcs));
    for (const auto* missing: {"X", "Y", "W_0", "V_0"}) {
      CAPTURE(missing);
      CHECK_THROWS_AS(mcs.dynamicExpectationMin(missing), const gum::NotFound&);
    }
    // V_0 alone is the dynamic variable V; V_x is not a step
    REQUIRE_EQ(mcs.dynamicExpectationMin("V").size(), std::size_t(1));
    CHECK_EQ(mcs.dynamicExpectationMin("V")[0], doctest::Approx(mcs.expectationMin("V_0")));
    for (const auto* single: {"X_1", "X_2", "Y_5000000", "Z", "Z_0", "V_x"}) {
      CAPTURE(single);
      REQUIRE_EQ(mcs.dynamicExpectationMin(single).size(), std::size_t(1));
      CHECK_EQ(mcs.dynamicExpectationMin(single)[0], doctest::Approx(mcs.expectationMin(single)));
      CHECK_EQ(mcs.dynamicExpectationMax(single)[0], doctest::Approx(mcs.expectationMax(single)));
    }
    CHECK_EQ(mcs.dynamicExpectationMin("X_2")[0], doctest::Approx(0.45));
    const auto& w = mcs.dynamicExpectationMin("W");
    REQUIRE_EQ(w.size(), std::size_t(2));
    CHECK_EQ(w[1], doctest::Approx(mcs.expectationMin("W_1")));
  }

  // the expectations with storeVertices (they were E(A) in [20, 10])
  GUM_TEST(CNMonteCarloSamplingExpectationsWithStoredVertices) {
    auto bn = gum::BayesNet< double >::fastPrototype("A{10|20}->B");
    bn.cpt("A").fillWith({0.3, 0.7});
    gum::credal::CredalNet< double > cnet(bn, bn);
    for (const bool store: {false, true}) {
      CAPTURE(store);
      gum::credal::CNMonteCarloSampling< double > mcs(cnet);
      mcs.storeVertices(store);
      GUM_CHECK_ASSERT_THROWS_NOTHING(oneShortInference(mcs));
      CHECK_EQ(mcs.expectationMin("A"), doctest::Approx(17.0));
      CHECK_EQ(mcs.expectationMax("A"), doctest::Approx(17.0));
    }
  }

  // storeVertices does not change the expectations: they use every sample, not only the stored
  // vertices (which reach a bound of the posterior, and are not too close to each other)
  GUM_TEST(CNMonteCarloSamplingExpectationsDoNotDependOnStoreVertices) {
    gum::RandomGeneratorGuard guard;
    for (const auto* structure: {"A->B->C", "A[3]->B[3]->C[3]", "A[4]->B[3]->C[4]"})
      for (int i = 0; i < 5; ++i) {
        CAPTURE(structure);
        const auto bn   = gum::BayesNet< double >::fastPrototype(structure);
        const auto cnet = gum::credal::CredalNet< double >::fromBNWithContamination(bn, 0.1);
        const auto seed = gum::randomValue(100000);

        std::vector< std::vector< double > > bounds;
        for (const bool store: {false, true}) {
          gum::credal::CNMonteCarloSampling< double > mcs(cnet);
          mcs.disableEpsilon();
          mcs.disableMinEpsilonRate();
          mcs.disableMaxTime();
          mcs.setMaxIter(200);
          mcs.storeVertices(store);
          gum::initRandom((unsigned int)(seed + 1));
          mcs.makeInference();
          bounds.emplace_back();
          for (const auto* name: {"A", "B", "C"}) {
            bounds.back().push_back(mcs.expectationMin(name));
            bounds.back().push_back(mcs.expectationMax(name));
          }
        }
        for (gum::Idx k = 0; k < bounds[0].size(); ++k)
          CHECK_LT(std::fabs(bounds[0][k] - bounds[1][k]), 1e-9);
      }
  }

  // with the same seed, the same vertices for every run and every number of threads (a vertex was
  // kept only if it was exactly equal to a bound)
  GUM_TEST(CNMonteCarloSamplingVerticesDoNotDependOnThreads) {
    gum::RandomGeneratorGuard guard;
    for (const auto* structure: {"A[3]->C[3]", "A[3]->C[3]<-B[3]", "A[4]->C[4]<-B[4]"})
      for (int net = 0; net < 3; ++net) {
        CAPTURE(structure);
        const auto bn   = gum::BayesNet< double >::fastPrototype(structure);
        const auto cnet = gum::credal::CredalNet< double >::fromBNWithContamination(bn, 0.1);
        const auto seed = (unsigned int)(gum::randomValue(100000) + 1);

        std::vector< std::vector< gum::Tensor< double > > > expected;
        for (const gum::Size nbThreads: {1, 1, 1, 4, 8}) {
          CAPTURE(nbThreads);
          gum::credal::CNMonteCarloSampling< double > mcs(cnet);
          mcs.setNumberOfThreads(nbThreads);
          mcs.disableEpsilon();
          mcs.disableMinEpsilonRate();
          mcs.disableMaxTime();
          mcs.setMaxIter(200);
          mcs.storeVertices(true);
          gum::initRandom(seed);
          mcs.makeInference();

          std::vector< std::vector< gum::Tensor< double > > > found;
          for (const auto* name: {"A", "C"})
            found.push_back(mcs.posteriorVertices(name));
          if (expected.empty()) expected = found;
          for (gum::Idx k = 0; k < found.size(); ++k) {
            CHECK_EQ(found[k].size(), expected[k].size());
            // the order may change
            for (const auto& vertex: found[k])
              CHECK(std::ranges::any_of(expected[k], [&](const auto& other) {
                for (gum::Instantiation i(vertex); !i.end(); ++i)
                  if (std::fabs(vertex[i] - other[i]) > 2e-6) return false;
                return true;
              }));
          }
        }
        gum::initRandom(seed + 1);
      }
  }

  // lrs ended the program (exit) from 4 states: too many digits. The vertices reach the bounds and
  // stay between them; they are only a part of the vertices of the credal set
  GUM_TEST(CNMonteCarloSamplingVerticesWithManyStates) {
    for (const auto* structure:
         {"A[4]->C[4]", "A[5]->C[5]", "A[5]->C[5]<-B[5]", "A[4]->C[5];B[3]->C;D[2]->C"}) {
      CAPTURE(structure);
      const auto bn   = gum::BayesNet< double >::fastPrototype(structure);
      const auto cnet = gum::credal::CredalNet< double >::fromBNWithContamination(bn, 0.1);
      gum::credal::CNMonteCarloSampling< double > mcs(cnet);
      mcs.disableEpsilon();
      mcs.disableMinEpsilonRate();
      mcs.disableMaxTime();
      mcs.setMaxIter(200);
      mcs.storeVertices(true);
      GUM_CHECK_ASSERT_THROWS_NOTHING(mcs.makeInference());

      for (const auto node: cnet.nodes()) {
        const auto vertices = mcs.posteriorVertices(node);
        const auto low      = mcs.posteriorMin(node);
        const auto high     = mcs.posteriorMax(node);
        REQUIRE_FALSE(vertices.empty());
        for (gum::Instantiation i(low); !i.end(); ++i) {
          double least = 1.0, greatest = 0.0;
          for (const auto& vertex: vertices) {
            least    = std::min(least, vertex[i]);
            greatest = std::max(greatest, vertex[i]);
          }
          CHECK_EQ(least, doctest::Approx(low[i]).epsilon(1e-5));
          CHECK_EQ(greatest, doctest::Approx(high[i]).epsilon(1e-5));
        }
      }
    }
  }

  // the modalities given by insertModals (deprecated) replace the values of the variables, in any
  // order, also for a labelized variable; unknown variables and wrong sizes are refused, and
  // nothing is changed; the prefix of the variables of a dynamic network (X for X_0) is accepted
  GUM_TEST(CNMonteCarloSamplingInsertModals) {
    const auto                                  bn = expectationBN();
    gum::credal::CredalNet< double >            cnet(bn, bn);
    gum::credal::CNMonteCarloSampling< double > mcs(cnet);

    mcs.insertModals({{"A", {10.0, 0.0}}, {"L", {1.0, 3.0}}});
    CHECK_THROWS_AS(mcs.insertModals({{"A", {1.0, 2.0}}, {"Z", {1.0, 2.0}}}), gum::NotFound&);
    CHECK_THROWS_AS(mcs.insertModals({{"A", {1.0, 2.0, 3.0}}}), gum::InvalidArgument&);
    GUM_CHECK_ASSERT_THROWS_NOTHING(oneShortInference(mcs));
    CHECK_EQ(mcs.expectationMin("A"), doctest::Approx(6.0).epsilon(1e-9));   // 10 * 0.6
    CHECK_EQ(mcs.expectationMin("L"), doctest::Approx(2.0).epsilon(1e-9));   // 0.5 + 1.5
    CHECK_EQ(mcs.expectationMin("I"), doctest::Approx(7.0).epsilon(1e-9));   // its own values

    gum::BayesNet< double > dyn;
    for (const auto* name: {"X_0", "X_1"})
      dyn.add(gum::RangeVariable(name, "", 0, 1));
    dyn.addArc("X_0", "X_1");
    dyn.cpt("X_0").fillWith({0.5, 0.5});
    dyn.cpt("X_1").fillWith({0.9, 0.1, 0.2, 0.8});
    gum::credal::CredalNet< double >            dcnet(dyn, dyn);
    gum::credal::CNMonteCarloSampling< double > dmcs(dcnet);
    GUM_CHECK_ASSERT_THROWS_NOTHING(dmcs.insertModals({{"X", {0.0, 1.0}}}));
    CHECK_THROWS_AS(dmcs.insertModals({{"X", {0.0, 1.0, 2.0}}}), gum::InvalidArgument&);
  }

  // the results are read only after an inference with the current evidence
  GUM_TEST(CNMonteCarloSamplingResultsOutOfDate) {
    initCNet();
    gum::credal::CNMonteCarloSampling< double > mcs(*cn);
    CHECK_THROWS_AS(mcs.posteriorMin("A"), gum::OperationNotAllowed&);
    CHECK_THROWS_AS(mcs.posteriorMax("A"), gum::OperationNotAllowed&);
    GUM_CHECK_ASSERT_THROWS_NOTHING(oneShortInference(mcs));
    GUM_CHECK_ASSERT_THROWS_NOTHING(mcs.posteriorMin("A"));
    mcs.addEvidence("L", 0);
    CHECK_THROWS_AS(mcs.posteriorMin("A"), gum::OperationNotAllowed&);
    GUM_CHECK_ASSERT_THROWS_NOTHING(oneShortInference(mcs));
    GUM_CHECK_ASSERT_THROWS_NOTHING(mcs.posteriorMax("A"));
    mcs.eraseAllEvidence();
    CHECK_THROWS_AS(mcs.posteriorMax("A"), gum::OperationNotAllowed&);
    clearCNet();
  }

  // an inference after a change of the evidence forgets the former results: it gives the results
  // of a new engine (the bounds of the inference without evidence were kept)
  GUM_TEST(CNMonteCarloSamplingInferenceAfterAChangeOfTheEvidence) {
    gum::RandomGeneratorGuard randomGuard;   // the seed of the run is given back at the end
    initCNet();
    gum::credal::CNMonteCarloSampling< double > again(*cn);
    GUM_CHECK_ASSERT_THROWS_NOTHING(oneShortInference(again));
    again.addEvidence("L", 0);
    gum::initRandom(42);
    GUM_CHECK_ASSERT_THROWS_NOTHING(oneShortInference(again));

    gum::credal::CNMonteCarloSampling< double > fresh(*cn);
    fresh.addEvidence("L", 0);
    gum::initRandom(42);
    GUM_CHECK_ASSERT_THROWS_NOTHING(oneShortInference(fresh));
    for (const auto node: cn->srcBN().nodes()) {
      const auto         amin = again.posteriorMin(node), fmin = fresh.posteriorMin(node);
      const auto         amax = again.posteriorMax(node), fmax = fresh.posteriorMax(node);
      gum::Instantiation inst(amin);
      for (inst.setFirst(); !inst.end(); inst.inc()) {
        CHECK(amin.get(inst) == doctest::Approx(fmin.get(inst)).epsilon(1e-9));
        CHECK(amax.get(inst) == doctest::Approx(fmax.get(inst)).epsilon(1e-9));
      }
    }
    clearCNet();
  }

  // a precise credal network has a single vertex per node: the posterior of its Bayes net
  GUM_TEST(CNMonteCarloSamplingPosteriorVerticesOfAPreciseCredalNet) {
    const auto                                  bn = expectationBN();
    gum::credal::CredalNet< double >            cnet(bn, bn);
    gum::credal::CNMonteCarloSampling< double > mcs(cnet);
    CHECK_THROWS_AS(mcs.posteriorVertices("A"), gum::OperationNotAllowed&);
    mcs.storeVertices(true);
    CHECK(mcs.storeVertices());
    GUM_CHECK_ASSERT_THROWS_NOTHING(oneShortInference(mcs));

    gum::LazyPropagation< double > lp(&bn);
    lp.makeInference();
    for (const auto node: bn.nodes()) {
      const auto& name     = bn.variable(node).name();
      const auto  vertices = mcs.posteriorVertices(node);
      REQUIRE_EQ(vertices.size(), gum::Size(1));
      CHECK_EQ(vertices, mcs.posteriorVertices(name));
      CHECK_EQ(vertices[0].variable(0).name(), name);
      // the variables of the credal net are copies of those of bn: values compared by position
      const auto&        posterior = lp.posterior(node);
      gum::Instantiation iv(vertices[0]), ip(posterior);
      for (iv.setFirst(), ip.setFirst(); !iv.end(); iv.inc(), ip.inc())
        CHECK(vertices[0].get(iv) == doctest::Approx(posterior.get(ip)).epsilon(1e-9));
    }
  }

  // the bounds of the posterior are reached by the vertices, which stay between the bounds
  GUM_TEST(CNMonteCarloSamplingPosteriorVerticesReachTheBounds) {
    initCNet();
    gum::credal::CNMonteCarloSampling< double > mcs(*cn);
    mcs.storeVertices(true);
    GUM_CHECK_ASSERT_THROWS_NOTHING(oneShortInference(mcs));
    for (const auto node: cn->srcBN().nodes()) {
      const auto vertices = mcs.posteriorVertices(node);
      REQUIRE(!vertices.empty());
      const auto         pmin = mcs.posteriorMin(node);
      const auto         pmax = mcs.posteriorMax(node);
      gum::Instantiation inst(pmin);
      for (inst.setFirst(); !inst.end(); inst.inc()) {
        double vmin = 1.0, vmax = 0.0;
        for (const auto& v: vertices) {
          CHECK(v.get(inst) >= pmin.get(inst) - 1e-9);
          CHECK(v.get(inst) <= pmax.get(inst) + 1e-9);
          vmin = std::min(vmin, v.get(inst));
          vmax = std::max(vmax, v.get(inst));
        }
        CHECK(vmin == doctest::Approx(pmin.get(inst)).epsilon(1e-9));
        CHECK(vmax == doctest::Approx(pmax.get(inst)).epsilon(1e-9));
      }
    }
    clearCNet();
  }

  // marginalMin and marginalMax are deprecated after 3.5.1: they give posteriorMin and posteriorMax
  GUM_TEST(CNMonteCarloSamplingDeprecatedMarginals) {
    const auto                                  bn = expectationBN();
    gum::credal::CredalNet< double >            cnet(bn, bn);
    gum::credal::CNMonteCarloSampling< double > mcs(cnet);
    GUM_CHECK_ASSERT_THROWS_NOTHING(oneShortInference(mcs));
    for (const auto node: bn.nodes()) {
      const auto& name = bn.variable(node).name();
      CHECK_EQ(mcs.marginalMin(node), mcs.posteriorMin(node));
      CHECK_EQ(mcs.marginalMax(node), mcs.posteriorMax(node));
      CHECK_EQ(mcs.marginalMin(name), mcs.posteriorMin(name));
      CHECK_EQ(mcs.marginalMax(name), mcs.posteriorMax(name));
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

  // the evidence is read, changed and erased node by node, as in the inferences of a Bayes net;
  // every change makes the results out of date and the next inference uses the new evidence
  GUM_TEST(EvidenceNodeByNode) {
    auto bn = gum::BayesNet< double >::fastPrototype("A->B");
    bn.cpt("A").fillWith({0.25, 0.75});
    bn.cpt("B").fillWith({0.2, 0.8, 0.6, 0.4});
    gum::credal::CredalNet< double > cnet(bn, bn);
    const auto                       idA = bn.idFromName("A");
    const auto firstValue = [](const gum::Tensor< double >& t) {   // the value of the state 0
      return t.get(gum::Instantiation(t));
    };

    gum::credal::CNMonteCarloSampling< double > mcs(cnet);
    CHECK_FALSE(mcs.hasEvidence());
    CHECK_EQ(mcs.nbrEvidence(), gum::Size(0));

    mcs.addEvidence("A", 0);
    CHECK(mcs.hasEvidence());
    CHECK(mcs.hasEvidence("A"));
    CHECK(mcs.hasEvidence(idA));
    CHECK_FALSE(mcs.hasEvidence("B"));
    CHECK_FALSE(mcs.hasEvidence(gum::NodeId(42)));
    CHECK_THROWS_AS(mcs.hasEvidence("Z"), const gum::NotFound&);
    CHECK_EQ(mcs.nbrEvidence(), gum::Size(1));

    // no evidence to change, or an invalid one: nothing is changed
    CHECK_THROWS_AS(mcs.chgEvidence("B", 0), const gum::InvalidArgument&);
    CHECK_THROWS_AS(mcs.chgEvidence("A", 2), const gum::InvalidArgument&);
    CHECK_THROWS_AS(mcs.chgEvidence("A", std::vector< double >{1.0, 0.0, 0.0}),
                    const gum::InvalidArgument&);
    CHECK_THROWS_AS(mcs.chgEvidence("Z", 0), const gum::NotFound&);
    CHECK_FALSE(mcs.hasEvidence("B"));

    mcs.makeInference();
    CHECK(firstValue(mcs.posteriorMin("B")) == doctest::Approx(0.2));

    // the evidence of A changes (label, likelihood, tensor), then the results are out of date
    mcs.chgEvidence("A", "1");
    CHECK_THROWS_AS(mcs.posteriorMin("B"), const gum::OperationNotAllowed&);
    mcs.makeInference();
    CHECK(firstValue(mcs.posteriorMin("B")) == doctest::Approx(0.6));

    mcs.chgEvidence(idA, std::vector< double >{1.0, 0.0});
    mcs.makeInference();
    CHECK(firstValue(mcs.posteriorMax("B")) == doctest::Approx(0.2));

    gum::Tensor< double > likelihood;
    likelihood.add(bn.variable(idA));
    likelihood.fillWith({0.0, 1.0});
    mcs.chgEvidence(likelihood);
    CHECK_EQ(mcs.nbrEvidence(), gum::Size(1));
    mcs.makeInference();
    CHECK(firstValue(mcs.posteriorMax("B")) == doctest::Approx(0.6));

    // erasing the evidence: an unknown id is not an error, an unknown name is
    GUM_CHECK_ASSERT_THROWS_NOTHING(mcs.eraseEvidence(gum::NodeId(42)));
    CHECK_THROWS_AS(mcs.eraseEvidence("Z"), const gum::NotFound&);
    mcs.eraseEvidence("B");
    CHECK_EQ(mcs.nbrEvidence(), gum::Size(1));
    GUM_CHECK_ASSERT_THROWS_NOTHING(mcs.posteriorMin("B"));
    mcs.eraseEvidence("A");
    CHECK_FALSE(mcs.hasEvidence());
    CHECK_THROWS_AS(mcs.posteriorMin("B"), const gum::OperationNotAllowed&);
    mcs.makeInference();
    CHECK(firstValue(mcs.posteriorMin("B")) == doctest::Approx(0.5));
  }

  // posteriorBounds gives posteriorMin and posteriorMax in one call
  GUM_TEST(PosteriorBounds) {
    initCNet();
    gum::credal::CNMonteCarloSampling< double > mcs(*cn);
    CHECK_THROWS_AS(mcs.posteriorBounds("A"), const gum::OperationNotAllowed&);
    GUM_CHECK_ASSERT_THROWS_NOTHING(oneShortInference(mcs));
    CHECK_THROWS_AS(mcs.posteriorBounds("Z"), const gum::NotFound&);
    for (const auto node: cn->srcBN().nodes()) {
      const auto [lo, hi] = mcs.posteriorBounds(node);
      CHECK_EQ(lo, mcs.posteriorMin(node));
      CHECK_EQ(hi, mcs.posteriorMax(node));
      const auto& name      = cn->srcBN().variable(node).name();
      const auto [nlo, nhi] = mcs.posteriorBounds(name);
      CHECK_EQ(nlo, lo);
      CHECK_EQ(nhi, hi);
    }
    clearCNet();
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

  // the engine is not notified of the changes of its credal net, but told by invalidateTensors()
  GUM_TEST(InvalidateTensors) {
    auto bn = gum::BayesNet< double >::fastPrototype("A[3]->B[2]");
    bn.cpt("A").fillWith({0.2, 0.3, 0.5});
    bn.cpt("B").fillWith({0.3, 0.7, 0.6, 0.4, 0.8, 0.2});
    gum::BayesNet< double > changed(bn);
    changed.cpt("A").fillWith({0.6, 0.3, 0.1});

    gum::credal::CredalNet< double >            cn(bn, bn);   // precise: the bounds are exact
    gum::credal::CNMonteCarloSampling< double > mc(cn);
    mc.setMaxIter(50);
    mc.setPeriodSize(50);
    mc.addEvidence("B", gum::Idx(1));
    mc.makeInference();

    cn.setVertices("A", 0, {{0.6, 0.3, 0.1}});
    mc.invalidateTensors();
    CHECK_THROWS_AS(mc.posteriorMin("A"), const gum::OperationNotAllowed&);
    CHECK_EQ(mc.nbrEvidence(), gum::Size(1));
    mc.makeInference();

    gum::LazyPropagation< double > exact(&changed);
    exact.addEvidence("B", 1);
    for (const std::string name: {"A", "B"}) {
      const auto [lo, hi]  = mc.posteriorBounds(name);
      const auto&        p = exact.posterior(name);
      gum::Instantiation iLo(lo), iP(p);
      for (; !iLo.end(); ++iLo, ++iP) {
        CHECK_EQ(lo.get(iLo), doctest::Approx(p.get(iP)));
        CHECK_EQ(hi.get(iLo), doctest::Approx(p.get(iP)));
      }
    }
  }

  // the vertices of a credal net given by its bounds are computed on demand: not in each thread
  GUM_TEST(ChangeOfBoundsWithSeveralThreads) {
    const auto bn
        = gum::BayesNet< double >::fastPrototype("A[4]->B[4]->C[4]->D[4];A->C;B->D;E[4]->D");
    for (int run = 0; run < 5; ++run) {
      auto cn = gum::credal::CredalNet< double >::fromBNWithMargin(bn, 0.05);
      gum::credal::CNMonteCarloSampling< double > mc(cn);
      mc.setNumberOfThreads(8);
      mc.setMaxIter(40);
      mc.setPeriodSize(40);
      cn = gum::credal::CredalNet< double >::fromBNWithMargin(
          gum::BayesNet< double >::fastPrototype("A[4]->B[4]->C[4]->D[4];A->C;B->D;E[4]->D"),
          0.05);
      mc.invalidateTensors();
      GUM_CHECK_ASSERT_THROWS_NOTHING(mc.makeInference());
      // A has no parent: the bounds of its CPT, those of the new credal net
      const auto [lo, hi] = mc.posteriorBounds("A");
      gum::Instantiation iLo(lo), iMin(cn.minBN().cpt("A")), iMax(cn.maxBN().cpt("A"));
      for (; !iLo.end(); ++iLo, ++iMin, ++iMax) {
        CHECK_GE(lo.get(iLo), cn.minBN().cpt("A").get(iMin) - 1e-5);
        CHECK_LE(hi.get(iLo), cn.maxBN().cpt("A").get(iMax) + 1e-5);
      }
    }
  }

  // X_0 -> X_1 -> X_2 -> X_3, with the same imprecise transition at every time step
  static gum::credal::CredalNet< double > dynamicCredalNet() {
    auto bnmin = gum::BayesNet< double >::fastPrototype("X_0->X_1->X_2->X_3");
    auto bnmax = bnmin;
    bnmin.cpt("X_0").fillWith({0.4, 0.4});
    bnmax.cpt("X_0").fillWith({0.6, 0.6});
    for (const auto name: {"X_1", "X_2", "X_3"}) {
      bnmin.cpt(name).fillWith({0.1, 0.6, 0.6, 0.1});
      bnmax.cpt(name).fillWith({0.4, 0.9, 0.9, 0.4});
    }
    return gum::credal::CredalNet< double >(bnmin, bnmax);
  }

  // the option is used by the next inference, whatever the results already computed
  GUM_TEST(ChangeOfRepetitiveIndependence) {
    using MC      = gum::credal::CNMonteCarloSampling< double >;
    const auto cn = dynamicCredalNet();

    // few combinations of vertices (2 * 4 and 2 * 4^3): all are sampled
    const auto bounds = [](MC& mc) {
      mc.makeInference();
      return std::pair(mc.posteriorMin("X_3").min(), mc.posteriorMax("X_3").max());
    };

    MC strong(cn), repetitive(cn);
    CHECK_FALSE(strong.repetitiveIndependence());
    repetitive.setRepetitiveIndependence(true);
    CHECK(repetitive.repetitiveIndependence());
    const auto [sMin, sMax] = bounds(strong);
    const auto [rMin, rMax] = bounds(repetitive);
    CHECK_LT(sMin, rMin - 1e-3);
    CHECK_GT(sMax, rMax + 1e-3);

    // an unchanged option keeps the results
    strong.setRepetitiveIndependence(false);
    GUM_CHECK_ASSERT_THROWS_NOTHING(strong.posteriorMin("X_3"));

    strong.setRepetitiveIndependence(true);
    CHECK_THROWS_AS(strong.posteriorMin("X_3"), const gum::OperationNotAllowed&);
    const auto [s2rMin, s2rMax] = bounds(strong);
    CHECK_EQ(s2rMin, doctest::Approx(rMin));
    CHECK_EQ(s2rMax, doctest::Approx(rMax));

    repetitive.setRepetitiveIndependence(false);
    CHECK_THROWS_AS(repetitive.posteriorMin("X_3"), const gum::OperationNotAllowed&);
    const auto [r2sMin, r2sMax] = bounds(repetitive);
    CHECK_EQ(r2sMin, doctest::Approx(sMin));
    CHECK_EQ(r2sMax, doctest::Approx(sMax));
  }

  // refused for a network that is not dynamic: neither the option nor the results are changed
  GUM_TEST(RepetitiveIndependenceOfANonDynamicNetwork) {
    const auto bn = gum::BayesNet< double >::fastPrototype("A->B");
    const auto cn = gum::credal::CredalNet< double >::fromBNWithMargin(bn, 0.05);
    gum::credal::CNMonteCarloSampling< double > mc(cn);
    mc.makeInference();
    CHECK_THROWS_AS(mc.setRepetitiveIndependence(true), const gum::InvalidArgument&);
    CHECK_FALSE(mc.repetitiveIndependence());
    GUM_CHECK_ASSERT_THROWS_NOTHING(mc.posteriorMin("A"));

    // a network that is not dynamic any more: the option is not dropped silently
    auto                                        changing = dynamicCredalNet();
    gum::credal::CNMonteCarloSampling< double > mc2(changing);
    mc2.setRepetitiveIndependence(true);
    changing = gum::credal::CredalNet< double >::fromBNWithMargin(bn, 0.05);
    mc2.invalidateTensors();
    CHECK_THROWS_AS(mc2.makeInference(), const gum::InvalidArgument&);
    CHECK(mc2.repetitiveIndependence());
    mc2.setRepetitiveIndependence(false);
    GUM_CHECK_ASSERT_THROWS_NOTHING(mc2.makeInference());
  }

  // the deprecated names: those of the engine, even called from InferenceEngine
  GUM_TEST(DeprecatedRepetitiveInd) {
    const auto                                  cn = dynamicCredalNet();
    gum::credal::CNMonteCarloSampling< double > mc(cn);
    gum::credal::InferenceEngine< double >&     engine = mc;
    engine.setRepetitiveInd(true);
    CHECK(engine.repetitiveInd());
    CHECK(mc.repetitiveIndependence());
  }

  // an invalid change is reported by the next inference, and can be corrected
  GUM_TEST(InvalidateTensorsWithAnInvalidCredalSet) {
    const auto                                  bn = gum::BayesNet< double >::fastPrototype("A->B");
    gum::credal::CredalNet< double >            cn(bn, bn);
    gum::credal::CNMonteCarloSampling< double > mc(cn);
    mc.setMaxIter(20);
    const auto a = cn.idFromName("A");
    auto       bnmin(bn), bnmax(bn);
    bnmin.cpt("A").fillWith({0.8, 0.8});   // no distribution
    bnmax.cpt("A").fillWith({0.9, 0.9});
    cn = gum::credal::CredalNet< double >(bnmin, bnmax);
    mc.invalidateTensors();
    CHECK_THROWS_AS(mc.makeInference(), const gum::InvalidArgument&);
    CHECK_THROWS_AS(mc.posteriorMin("A"), const gum::OperationNotAllowed&);
    cn.setAllVertices(a, {{{0.25, 0.75}}});
    mc.makeInference();   // still told of the change
    CHECK_EQ(mc.posteriorMin("A").max(), doctest::Approx(0.75));
    CHECK_EQ(mc.posteriorMax("A").min(), doctest::Approx(0.25));
  }
}   // namespace gum_tests

#if defined(__GNUC__) || defined(__clang__)
#  pragma GCC diagnostic pop
#elif defined(_MSC_VER)
#  pragma warning(pop)
#endif
