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


#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include <agrum/base/core/approximations/approximationSchemeListener.h>
#include <agrum/base/core/configuration/configuration.h>
#include <agrum/base/core/threads/threadExecutor.h>
#include <agrum/base/core/threads/threads.h>
#include <agrum/BN/BayesNet.h>
#include <agrum/BN/inference/loopyBeliefPropagation.h>
#include <agrum/CN/credalNet.h>
#include <agrum/CN/inference/CNLoopyPropagation.h>

#include <agrum/base/core/utils_string.h>
#include <testunits/gumtest/AgrumApproximationUtils.h>
#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

/**
 * @file
 * @brief Mono-threaded version
 * @author Matthieu HOURBRACQ and Pierre-Henri WUILLEMIN(_at_LIP6)
 *
 * TestSuite operations are NOT thread safe (yet ?)
 */

// insertModals and insertModalsFile are deprecated after 3.5.1: their behaviour is still tested
// until their removal
#if defined(__GNUC__) || defined(__clang__)
#  pragma GCC diagnostic push
#  pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#elif defined(_MSC_VER)
#  pragma warning(push)
#  pragma warning(disable : 4996)
#endif

namespace gum_tests {

  ////////////////////////////////////////////////////////////////////
  class L2UListener: public gum::ApproximationSchemeListener {
    protected:
    int         nbr_;
    std::string msg_;

    public:
    explicit L2UListener(gum::ApproximationScheme& aS) :
        gum::ApproximationSchemeListener(aS), nbr_(0), msg_("") {}

    void whenProgress(const void*     buffer,
                      const gum::Size a,
                      const double    b,
                      const double    c) override {
      nbr_++;
    }

    // the last period is notified by whenStop, not by whenProgress
    void whenStop(const void* buffer, std::string_view s) override {
      nbr_++;
      msg_ = s;
    }

    int nbr() const { return nbr_; }

    std::string msg() const { return msg_; }
  };   // end of : class l2uListener

  ////////////////////////////////////////////////////////////////
  struct CNLoopyPropagationTestSuite {
    public:
    gum::credal::CredalNet< double >* cn;

    // not dynamic (2U network - fast)
    void initCNet() {
#ifdef _OPENMP
      gum::threadsOMP::setNumberOfThreads(1);
#endif
      gum::BayesNet< double >  monBNa;
      gum::BIFReader< double > readera(&monBNa, GET_RESSOURCES_PATH("cn/2Umin.bif"));
      REQUIRE_EQ(readera.proceed(), gum::Size(0));

      gum::BayesNet< double >  monBNb;
      gum::BIFReader< double > readerb(&monBNb, GET_RESSOURCES_PATH("cn/2Umax.bif"));
      REQUIRE_EQ(readerb.proceed(), gum::Size(0));

      cn = new gum::credal::CredalNet< double >(monBNa, monBNb);

      cn->computeBinaryCPTMinMax();
    }

    // dynamic (dynaCheese network - slow)
    void initDCNet() {
#ifdef _OPENMP
      gum::threadsOMP::setNumberOfThreads(1);
#endif
      gum::BayesNet< double >  monBNa;
      gum::BIFReader< double > readera(&monBNa, GET_RESSOURCES_PATH("cn/dbn_bin_min.bif"));
      REQUIRE_EQ(readera.proceed(), gum::Size(0));

      gum::BayesNet< double >  monBNb;
      gum::BIFReader< double > readerb(&monBNb, GET_RESSOURCES_PATH("cn/dbn_bin_max.bif"));
      REQUIRE_EQ(readerb.proceed(), gum::Size(0));

      cn = new gum::credal::CredalNet< double >(monBNa, monBNb);

      cn->computeBinaryCPTMinMax();
    }

    void clearCNet() { delete cn; }

    // not dynamic (2U network) - with evidence
    // end of : testL2UInference (2U network)

    // dynamic (dynaCheese) - strong indep
    // end of : testL2UInferenceD

    // with dynamic network
    // end of : testL2UListener

    // not dynamic (2U network) - with evidence


  };   // end of : class L2UInferenceTestSuite

  GUM_TEST(L2UInference) {
    initCNet();

    gum::credal::CNLoopyPropagation< double > lp = gum::credal::CNLoopyPropagation< double >(*cn);

    // evidence from file
    try {
      lp.insertEvidenceFile(GET_RESSOURCES_PATH("cn/L2U.evi"));
    } catch (gum::Exception&) { CHECK(false); }

    try {
      lp.eraseAllEvidence();
    } catch (gum::Exception&) { CHECK(false); }

    // evidence from map
    std::map< std::string, std::vector< double > > eviMap;
    std::vector< double >                          evi0(2, 0);
    evi0[0] = 1;
    std::vector< double > evi1(2, 0);
    evi1[1]     = 1;
    eviMap["L"] = evi1;
    eviMap["G"] = evi0;

    try {
      lp.insertEvidence(eviMap);
    } catch (gum::Exception&) { CHECK(false); }

    try {
      lp.eraseAllEvidence();
    } catch (gum::Exception&) { CHECK(false); }

    std::map< std::string, std::vector< double > > modals;
    std::vector< double >                          binaryModal(2, 0);
    binaryModal[1] = 1;

    // modalities from map
    // from file with dynamic network, not 2U
    try {
      for (const auto node: cn->srcBN().nodes())
        modals[cn->srcBN().variable(node).name()] = binaryModal;
    } catch (gum::Exception&) { CHECK(false); }

    /*try {
      lp.insertModals( modals );
    } catch ( gum::Exception & ) {
      CHECK( false );
    }*/

    try {
      lp.makeInference();
    } catch (gum::Exception&) { CHECK(false); }

    try {
      for (const auto node: cn->srcBN().nodes()) {
        auto tmin = lp.posteriorMin(node);
        auto tmax = lp.posteriorMax(node);
        for (gum::Instantiation i(tmin); !i.end(); ++i) {
          CHECK(tmin.get(i) >= 0.0);
          CHECK(tmin.get(i) <= 1.0);
          CHECK(tmax.get(i) >= 0.0);
          CHECK(tmax.get(i) <= 1.0);
          CHECK(tmin.get(i) <= tmax.get(i));
        }
      }
    } catch (gum::Exception&) { CHECK(false); }

    try {
      lp.eraseAllEvidence();
    } catch (gum::Exception&) { CHECK(false); }

    clearCNet();
  }

  GUM_TEST(L2UInferenceD) {
    initDCNet();

    gum::credal::CNLoopyPropagation< double > lp = gum::credal::CNLoopyPropagation< double >(*cn);

    //////////////////////////////////////////////////////
    // strong independence
    //////////////////////////////////////////////////////

    // evidence from file
    try {
      lp.insertEvidenceFile(GET_RESSOURCES_PATH("cn/dbn_bin_evi.evi"));
    } catch (gum::Exception&) { CHECK(false); }

    // modalities from file
    /*try {
      lp.insertModalsFile( GET_RESSOURCES_PATH ( modalities.modal ) );
    } catch ( gum::Exception & ) {
      CHECK( false );
    }*/

    try {
      lp.makeInference();
    } catch (gum::Exception&) { CHECK(false); }

    try {
      for (const auto node: cn->srcBN().nodes()) {
        auto tmin(lp.posteriorMin(node));
        auto tmax(lp.posteriorMax(node));
        for (gum::Instantiation i(tmin); !i.end(); ++i) {
          CHECK(tmin.get(i) >= 0.0);
          CHECK(tmin.get(i) <= 1.0);
          CHECK(tmax.get(i) >= 0.0);
          CHECK(tmax.get(i) <= 1.0);
          CHECK(tmin.get(i) <= tmax.get(i));
        }
      }
    } catch (gum::Exception&) { CHECK(false); }

    /*
    try {
      lp.dynamicExpectations();
    } catch ( gum::Exception & ) {
      CHECK( false );
    }*/
    /*
            try {
              //std::vector< double >  ekm_inf ( mcs.dynamicExpectationMin ( "km" ) );
              //std::vector< double >  ekm_sup ( mcs.dynamicExpectationMax ( "km" ) );
              //std::vector< double >  elo_inf ( mcs.dynamicExpectationMin ( "lo" ) );
              //std::vector< double >  elo_sup ( mcs.dynamicExpectationMax ( "lo" ) );
              //std::vector< double >  etemp_inf ( lp.dynamicExpectationMin ( "temp" )
       );
              //std::vector< double >  etemp_sup ( lp.dynamicExpectationMax ( "temp" )
       );
            } catch ( gum::Exception & ) {
              CHECK( false );
            }*/

    try {
      lp.eraseAllEvidence();
    } catch (gum::Exception&) { CHECK(false); }

    clearCNet();
  }

  GUM_TEST(L2UListener) {
    initDCNet();
    gum::credal::CNLoopyPropagation< double > lp = gum::credal::CNLoopyPropagation< double >(*cn);

    // evidence from file
    try {
      lp.insertEvidenceFile(GET_RESSOURCES_PATH("cn/dbn_bin_evi.evi"));
    } catch (gum::Exception&) { CHECK(false); }

    // lp.inferenceType(gum::CNLoopyPropagation<double>::InferenceType::randomOrder);
    L2UListener mcl(lp);

    try {
      lp.makeInference();
    } catch (gum::Exception&) { CHECK(false); }

    CHECK_EQ(mcl.nbr() * lp.periodSize(), lp.nbrIterations());
    CHECK_NE(mcl.msg(), std::string(""));

    try {
      lp.eraseAllEvidence();
    } catch (gum::Exception&) { CHECK(false); }

    clearCNet();
  }

  GUM_TEST(L2UInferenceFromBug) {
    initCNet();

    gum::credal::CNLoopyPropagation< double > lp = gum::credal::CNLoopyPropagation< double >(*cn);

    // evidence from file
    lp.eraseAllEvidence();
    try {
      lp.insertEvidenceFile(GET_RESSOURCES_PATH("cn/L2U.evi"));
    } catch (gum::Exception&) { CHECK(false); }

    try {
      lp.makeInference();
    } catch (gum::Exception&) { CHECK(false); }

    try {
      for (const auto node: cn->srcBN().nodes()) {
        auto tmin(lp.posteriorMin(node));
        auto tmax(lp.posteriorMax(node));
        for (gum::Instantiation i(tmin); !i.end(); ++i) {
          CHECK(tmin.get(i) >= 0.0);
          CHECK(tmin.get(i) <= 1.0);
          CHECK(tmax.get(i) >= 0.0);
          CHECK(tmax.get(i) <= 1.0);
          CHECK(tmin.get(i) <= tmax.get(i));
        }
      }
    } catch (gum::Exception&) { CHECK(false); }

    try {
      lp.eraseAllEvidence();
    } catch (gum::Exception&) { CHECK(false); }

    clearCNet();
  }

  // the results are read only after an inference with the current evidence
  GUM_TEST(ResultsOutOfDate) {
    initCNet();
    gum::credal::CNLoopyPropagation< double > lp(*cn);
    CHECK_THROWS_AS(lp.posteriorMin("A"), gum::OperationNotAllowed&);
    lp.makeInference();
    GUM_CHECK_ASSERT_THROWS_NOTHING(lp.posteriorMin("A"));
    lp.addEvidence("L", 0);
    CHECK_THROWS_AS(lp.posteriorMin("A"), gum::OperationNotAllowed&);
    lp.makeInference();
    GUM_CHECK_ASSERT_THROWS_NOTHING(lp.posteriorMax("A"));
    lp.eraseAllEvidence();
    CHECK_THROWS_AS(lp.posteriorMax("A"), gum::OperationNotAllowed&);
    clearCNet();
  }

  // an inference after a new evidence is done (it returned at once with the former results)
  GUM_TEST(InferenceAfterAChangeOfTheEvidence) {
    initCNet();
    gum::credal::CNLoopyPropagation< double > again(*cn);
    again.makeInference();
    again.addEvidence("L", 0);
    again.makeInference();

    gum::credal::CNLoopyPropagation< double > fresh(*cn);
    fresh.addEvidence("L", 0);
    fresh.makeInference();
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

  // the vertices are stored for labelized variables too (they were stored with the expectations
  // only)
  // the messages whose inputs did not change are not computed again: nothing must be left from the
  // former evidence, for any order of the messages, with and without cycles
  GUM_TEST(SuccessiveEvidenceGivesTheResultsOfAFreshEngine) {
    using Engine = gum::credal::CNLoopyPropagation< double >;
    using enum Engine::InferenceType;
    for (const auto* net: {"A[3]->X[3];B->X;C[4]->X;X->Y[3]->Z;D->Y",
                           "A[3]->B->D[3]->F;A->C[3]->D;C->E->F;B->E;F->G[4];D->G"}) {
      const auto bn   = gum::BayesNet< double >::fastPrototype(net);
      const auto cn   = gum::credal::CredalNet< double >::fromBNWithContamination(bn, 0.1);
      const auto last = bn.nodes().size() - 1;
      for (const auto order: {nodeToNeighbours, ordered, randomOrder}) {
        Engine again(cn);
        again.inferenceType(order);
        for (const auto observed: {last, gum::Size(0), gum::Size(1), last}) {
          Engine fresh(cn);
          fresh.inferenceType(order);
          again.eraseAllEvidence();
          for (auto* ie: {&again, &fresh}) {
            ie->addEvidence(gum::NodeId(observed), 1);
            ie->makeInference();
          }
          for (const auto node: bn.nodes()) {
            const auto         amin = again.posteriorMin(node), fmin = fresh.posteriorMin(node);
            const auto         amax = again.posteriorMax(node), fmax = fresh.posteriorMax(node);
            gum::Instantiation inst(amin);
            for (inst.setFirst(); !inst.end(); inst.inc()) {
              CHECK(amin.get(inst) == doctest::Approx(fmin.get(inst)).epsilon(1e-6));
              CHECK(amax.get(inst) == doctest::Approx(fmax.get(inst)).epsilon(1e-6));
            }
          }
        }
      }
    }
  }

  GUM_TEST(PosteriorVerticesOfLabelizedVariables) {
    initCNet();
    gum::credal::CNLoopyPropagation< double > lp(*cn);
    CHECK_THROWS_AS(lp.posteriorVertices(0), gum::OperationNotAllowed&);
    lp.storeVertices(true);
    lp.makeInference();
    for (const auto node: cn->srcBN().nodes()) {
      REQUIRE(!cn->srcBN().variable(node).isNumerical());
      const auto vertices = lp.posteriorVertices(node);
      REQUIRE(!vertices.empty());
      CHECK(vertices.size() <= gum::Size(2));
      const auto pmin = lp.posteriorMin(node);
      const auto pmax = lp.posteriorMax(node);
      for (const auto& v: vertices) {
        CHECK(v.sum() == doctest::Approx(1.0).epsilon(1e-9));
        gum::Instantiation inst(v);
        for (inst.setFirst(); !inst.end(); inst.inc())
          CHECK((v.get(inst) == doctest::Approx(pmin.get(inst)).epsilon(1e-9)
                 || v.get(inst) == doctest::Approx(pmax.get(inst)).epsilon(1e-9)));
      }
    }
    clearCNet();
  }

  // no file is written without results or vertices to save
  GUM_TEST(SaveWithoutResults) {
    initCNet();
    namespace fs            = std::filesystem;
    const fs::path vertices = gum_tests::getTempFilePath("_gum_saveWithoutResults.txt");
    const fs::path given    = gum_tests::getTempFilePath("_gum_saveWithoutResults.json");
    const fs::path res      = fs::path(given).replace_extension(".res");
    for (const auto& file: {vertices, res})
      fs::remove(file);

    gum::credal::CNLoopyPropagation< double > lp(*cn);
    CHECK_THROWS_AS(lp.saveInference(given.string()), const gum::OperationNotAllowed&);
    CHECK(!fs::exists(res));

    lp.makeInference();
    CHECK_THROWS_AS(lp.saveVertices(vertices.string()), const gum::OperationNotAllowed&);
    CHECK(!fs::exists(vertices));
    GUM_CHECK_ASSERT_THROWS_NOTHING(lp.saveInference(given.string()));
    CHECK(fs::exists(res));

    lp.storeVertices(true);   // the results are out of date
    CHECK_THROWS_AS(lp.saveVertices(vertices.string()), const gum::OperationNotAllowed&);
    lp.makeInference();
    GUM_CHECK_ASSERT_THROWS_NOTHING(lp.saveVertices(vertices.string()));
    CHECK_GT(fs::file_size(vertices), 0);

    for (const auto& file: {vertices, res})
      fs::remove(file);
    clearCNet();
  }

  GUM_TEST(SaveVerticesFormat) {
    // Bug5: saveVertices wrote [v0v1] instead of [v0,v1] because first=false was
    // only set inside the if(!first) block and never triggered.
    initCNet();

    gum::credal::CNLoopyPropagation< double > lp(*cn);
    lp.storeVertices(true);

    // insertModals required so computeExpectations_() fills marginalSets_
    std::map< std::string, std::vector< double > > modals;
    std::vector< double >                          binaryModal(2, 0.0);
    binaryModal[1] = 1.0;
    for (const auto node: cn->srcBN().nodes())
      modals[cn->srcBN().variable(node).name()] = binaryModal;
    lp.insertModals(modals);

    lp.makeInference();

    std::string path = gum_tests::getTempFilePath("_gum_saveVertices.txt");
    lp.saveVertices(path);

    std::ifstream f(path);
    CHECK(f.good());

    std::string line;
    bool        found_vertex_line = false;
    while (std::getline(f, line)) {
      if (!line.empty() && line.front() == '[') {
        found_vertex_line = true;
        CHECK(line.find(',') != std::string::npos);
      }
    }
    f.close();
    CHECK(found_vertex_line);
    std::remove(path.c_str());

    clearCNet();
  }

  GUM_TEST(ExactFiles) {
    // the marginals are saved exactly, and the modalities read from a file are the ones given
    // directly, whatever the locale of the program
    auto check = [&]() {
      initCNet();

      std::map< std::string, std::vector< double > > modals;
      for (const auto node: cn->srcBN().nodes())
        modals[cn->srcBN().variable(node).name()] = {0.1, 1.0 / 3};

      gum::credal::CNLoopyPropagation< double > direct(*cn);
      direct.insertModals(modals);
      direct.makeInference();

      TemporaryFile modalsFile(".modal");
      {
        std::ofstream out(modalsFile.path);
        for (const auto& elt: modals)
          out << elt.first << " 0.1 0.3333333333333333\n";
      }
      gum::credal::CNLoopyPropagation< double > fromFile(*cn);
      fromFile.insertModalsFile(modalsFile.path);
      fromFile.makeInference();

      for (const auto& elt: modals) {
        CHECK(fromFile.dynamicExpectationMin(elt.first) == direct.dynamicExpectationMin(elt.first));
        CHECK(fromFile.dynamicExpectationMax(elt.first) == direct.dynamicExpectationMax(elt.first));
      }

      TemporaryFile marginals(".marginals");
      direct.saveMarginals(marginals.path);
      std::ifstream in(marginals.path);
      gum::Size     lines = 0;
      for (std::string name, mod, min, max; in >> name >> mod >> min >> max; ++lines) {
        double vmin = 0, vmax = 0;
        CHECK_MESSAGE(gum::parseDecimal(min, vmin), ("unreadable value " + min));
        CHECK_MESSAGE(gum::parseDecimal(max, vmax), ("unreadable value " + max));
        const auto         m = static_cast< gum::Idx >(std::stoul(mod));
        gum::Instantiation i(direct.posteriorMin(name));
        i.chgVal(0, m);
        CHECK_EQ(vmin, direct.posteriorMin(name)[i]);
        CHECK_EQ(vmax, direct.posteriorMax(name)[i]);
      }
      CHECK_GT(lines, gum::Size(0));

      clearCNet();
    };
    check();

    DecimalCommaLocaleGuard locale;
    if (!locale.active()) {
      MESSAGE("no locale with a decimal comma installed: locale part skipped");
      return;
    }
    check();
  }

  GUM_TEST(L2UDynamicExpectationsWithoutVertices) {
    // computeExpectations_() used to fill marginalSets_ even when the vertices are not stored
    // (NotFound) and never computed the dynamic expectations (OperationNotAllowed)
    initCNet();

    gum::credal::CNLoopyPropagation< double > lp(*cn);

    std::map< std::string, std::vector< double > > modals;
    for (const auto node: cn->srcBN().nodes())
      modals[cn->srcBN().variable(node).name()] = {0.0, 10.0};
    lp.insertModals(modals);

    GUM_CHECK_ASSERT_THROWS_NOTHING(lp.makeInference());

    for (const auto node: cn->srcBN().nodes()) {
      const auto& name = cn->srcBN().variable(node).name();
      const auto  emin = lp.dynamicExpectationMin(name);
      const auto  emax = lp.dynamicExpectationMax(name);
      CHECK((emin.size()) == (static_cast< std::size_t >(1)));
      CHECK((emax.size()) == (static_cast< std::size_t >(1)));
      CHECK((emin[0]) == doctest::Approx(lp.expectationMin(name)));
      CHECK((emax[0]) == doctest::Approx(lp.expectationMax(name)));
      CHECK(emin[0] <= emax[0]);
      CHECK(emin[0] >= 0.0);
      CHECK(emax[0] <= 10.0);
    }

    clearCNet();
  }

  GUM_TEST(EpsilonIsTheLargestChangeOfTheMarginals) {
    // epsilon is the largest change of a marginal bound between two iterations: it lies in [0,1],
    // and with the default settings the scheme runs until it falls below the threshold
    initCNet();
    gum::credal::CNLoopyPropagation< double > lp(*cn);
    lp.setVerbosity(true);   // needed to read the history
    lp.insertEvidence(std::map< std::string, std::vector< double > >{{"L", {0.0, 1.0}}});
    lp.makeInference();

    const auto& history = lp.history();
    REQUIRE_FALSE(history.empty());
    for (const auto eps: history) {
      CHECK_GE(eps, 0.0);
      CHECK_LE(eps, 1.0);
    }
    CHECK_LE(history.back(), lp.epsilon());

    clearCNet();
  }

  GUM_TEST(L2UIsExactOnABinaryPolytreeWithEvidence) {
    // on a binary polytree, L2U gives the exact bounds; the evidence below A and B makes them
    // depend on the likelihood intervals sent by the children
    auto bnmin = gum::BayesNet< double >::fastPrototype("A->B->C");
    auto bnmax = gum::BayesNet< double >(bnmin);
    bnmin.cpt("A").fillWith({0.6, 0.3});
    bnmax.cpt("A").fillWith({0.7, 0.4});
    bnmin.cpt("B").fillWith({0.7, 0.2, 0.2, 0.6});
    bnmax.cpt("B").fillWith({0.8, 0.3, 0.4, 0.8});
    bnmin.cpt("C").fillWith({0.8, 0.1, 0.3, 0.5});
    bnmax.cpt("C").fillWith({0.9, 0.2, 0.5, 0.7});

    gum::credal::CredalNet< double > cnet(bnmin, bnmax);
    cnet.computeBinaryCPTMinMax();

    gum::credal::CNLoopyPropagation< double > lp(cnet);
    lp.insertEvidence(std::map< std::string, std::vector< double > >{{"C", {0.0, 1.0}}});
    lp.makeInference();

    // probability of the k-th value in a tensor over one variable
    const auto proba = [](const gum::Tensor< double >& t, gum::Idx k) {
      gum::Instantiation inst(t);
      inst.chgVal(0, k);
      return t.get(inst);
    };
    // exact bounds, computed by enumerating the vertices of the credal sets
    const auto& bn = cnet.srcBN();
    CHECK_EQ(proba(lp.posteriorMin(bn.idFromName("A")), 1),
             doctest::Approx(0.3596214511).epsilon(1e-6));
    CHECK_EQ(proba(lp.posteriorMax(bn.idFromName("A")), 1),
             doctest::Approx(0.6373626374).epsilon(1e-6));
    CHECK_EQ(proba(lp.posteriorMin(bn.idFromName("B")), 1),
             doctest::Approx(0.5405405405).epsilon(1e-6));
    CHECK_EQ(proba(lp.posteriorMax(bn.idFromName("B")), 1), doctest::Approx(0.875).epsilon(1e-6));
  }

  // the message lambda to each parent of a node with several parents: on a polytree, L2U is exact
  GUM_TEST(ExactOnPolytreeWithSeveralParents) {
    auto bnmin = gum::BayesNet< double >::fastPrototype("E->H<-F;G->H");
    auto bnmax = gum::BayesNet< double >(bnmin);
    bnmin.cpt("E").fillWith({0.6, 0.3});
    bnmax.cpt("E").fillWith({0.7, 0.4});
    bnmin.cpt("F").fillWith({0.2, 0.7});
    bnmax.cpt("F").fillWith({0.3, 0.8});
    bnmin.cpt("G").fillWith({0.5, 0.4});
    bnmax.cpt("G").fillWith({0.6, 0.5});
    // P(H=1 | E, F, G) = p +/- 0.05, E varying the fastest
    const std::vector< double > p = {0.1, 0.8, 0.3, 0.9, 0.2, 0.6, 0.4, 0.95};
    std::vector< double >       hmin;
    std::vector< double >       hmax;
    for (const double v: p) {
      hmin.insert(hmin.end(), {1 - v - 0.05, v - 0.05});
      hmax.insert(hmax.end(), {1 - v + 0.05, v + 0.05});
    }
    bnmin.cpt("H").fillWith(hmin);
    bnmax.cpt("H").fillWith(hmax);

    gum::credal::CredalNet< double >          cnet(bnmin, bnmax);
    gum::credal::CNLoopyPropagation< double > lp(cnet);
    lp.addEvidence("H", 1);
    lp.makeInference();

    const auto proba = [](const gum::Tensor< double >& t, gum::Idx k) {
      gum::Instantiation inst(t);
      inst.chgVal(0, k);
      return t.get(inst);
    };
    // exact bounds, computed by enumerating the vertices of the credal sets (2^11 Bayes nets): E, F
    // and G are the parents of rank 0, 1 and 2 of H
    const std::vector< std::tuple< std::string, double, double > > expected
        = {{"E", 0.4970059880, 0.7250996016},
           {"F", 0.7426829268, 0.8962818004},
           {"G", 0.3770114943, 0.5883575884}};
    for (const auto& [name, low, high]: expected) {
      CHECK_EQ(proba(lp.posteriorMin(name), 1), doctest::Approx(low).epsilon(1e-6));
      CHECK_EQ(proba(lp.posteriorMax(name), 1), doctest::Approx(high).epsilon(1e-6));
    }
  }

  // 2U is a polytree: L2U is exact whatever the order of the messages. Exact bounds of P(B=1|e)
  // computed by enumerating the vertices of the credal sets (2^19 Bayes nets). A message was not
  // sent again when only the messages received from the other neighbours had changed: B stayed in
  // [0.19618, 0.51590]
  GUM_TEST(ExactOn2UWithEvidence) {
    initCNet();
    for (const auto type:
         {gum::credal::CNLoopyPropagation< double >::InferenceType::nodeToNeighbours,
          gum::credal::CNLoopyPropagation< double >::InferenceType::ordered,
          gum::credal::CNLoopyPropagation< double >::InferenceType::randomOrder}) {
      gum::credal::CNLoopyPropagation< double > lp(*cn);
      lp.inferenceType(type);
      lp.insertEvidenceFile(GET_RESSOURCES_PATH("cn/L2U.evi"));
      lp.makeInference();

      gum::Instantiation inst(lp.posteriorMin("B"));
      inst.chgVal(0, 1);
      CHECK_EQ(lp.posteriorMin("B").get(inst), doctest::Approx(0.1961634163).epsilon(1e-6));
      CHECK_EQ(lp.posteriorMax("B").get(inst), doctest::Approx(0.5164069964).epsilon(1e-6));
    }
    clearCNet();
  }

  GUM_TEST(InvalidEvidenceIsRefused) {
    auto                             bn = gum::BayesNet< double >::fastPrototype("A->B->C");
    gum::credal::CredalNet< double > cnet(bn, bn);
    cnet.computeBinaryCPTMinMax();
    gum::credal::CNLoopyPropagation< double > lp(cnet);

    const double nan = std::numeric_limits< double >::quiet_NaN();
    const double inf = std::numeric_limits< double >::infinity();
    using V          = std::vector< double >;
    for (const auto& values: {V{nan, 1.0}, V{inf, 0.0}, V{-0.5, 1.5}, V{0.0, 0.0}, V{1.0}}) {
      CHECK_THROWS_AS(lp.addEvidence("A", values), const gum::InvalidArgument&);
      CHECK_THROWS_AS(lp.insertEvidence(std::map< std::string, V >{{"A", values}}),
                      const gum::InvalidArgument&);
    }
    // a hard evidence outside the domain of the variable
    CHECK_THROWS_AS(lp.addEvidence("A", gum::Idx(2)), const gum::InvalidArgument&);
    // an unknown variable
    CHECK_THROWS_AS(lp.insertEvidence(std::map< std::string, V >{{"Z", V{0.0, 1.0}}}),
                    const gum::NotFound&);
  }

  GUM_TEST(L2URaisesOnImpossibleEvidence) {
    // B (resp. C) never takes the value 1: no message can be computed from an observation B=1
    // (resp. C=1), the inference must fail instead of returning arbitrary bounds
    for (const auto& observed: {"B", "C"}) {
      auto bnmin = gum::BayesNet< double >::fastPrototype("A->B->C");
      bnmin.cpt("A").fillWith({0.6, 0.4});
      bnmin.cpt("B").fillWith({0.7, 0.3, 0.2, 0.8});
      bnmin.cpt("C").fillWith({0.8, 0.2, 0.3, 0.7});
      bnmin.cpt(observed).fillWith({1.0, 0.0, 1.0, 0.0});
      auto bnmax = gum::BayesNet< double >(bnmin);

      gum::credal::CredalNet< double > cnet(bnmin, bnmax);
      cnet.computeBinaryCPTMinMax();

      gum::credal::CNLoopyPropagation< double > lp(cnet);
      lp.insertEvidence(std::map< std::string, std::vector< double > >{{observed, {0.0, 1.0}}});
      CHECK_THROWS_AS(lp.makeInference(), gum::IncompatibleEvidence&);
    }
  }

  GUM_TEST(ChangedParameterInvalidatesTheInference) {
    initCNet();
    gum::credal::CNLoopyPropagation< double > lp(*cn);
    // only maxIter stops the scheme (the default inference type also stops when no message
    // changes): the number of iterations shows which parameters were used
    lp.inferenceType(gum::credal::CNLoopyPropagation< double >::InferenceType::ordered);
    lp.disableEpsilon();
    lp.disableMinEpsilonRate();
    lp.disableMaxTime();
    lp.setPeriodSize(1);
    lp.setMaxIter(3);
    lp.makeInference();
    CHECK_EQ(lp.nbrIterations(), static_cast< gum::Size >(3));

    lp.setMaxIter(5);
    lp.makeInference();   // a new computation
    CHECK_EQ(lp.nbrIterations(), static_cast< gum::Size >(5));

    clearCNet();
  }

  GUM_TEST(ANewComputationForgetsTheFormerExpectations) {
    // the expectations, dynamic expectations and vertices of a new computation (after a change of
    // the approximation scheme) are those of a fresh inference: they were accumulated
    initCNet();
    std::map< std::string, std::vector< double > > modals;
    gum::NodeId                                    last = 0;
    for (const auto node: cn->srcBN().nodes()) {
      modals[cn->srcBN().variable(node).name()] = {0.0, 10.0};
      last                                      = node;
    }
    // with evidence, one iteration does not give the result of ten
    const std::map< std::string, std::vector< double > > evidence{
        {cn->srcBN().variable(last).name(), {1.0, 0.0}}};
    const auto configure
        = [&modals, &evidence](gum::credal::CNLoopyPropagation< double >& lp, gum::Size iter) {
            lp.disableEpsilon();
            lp.disableMinEpsilonRate();
            lp.disableMaxTime();
            lp.setPeriodSize(1);
            lp.storeVertices(true);
            lp.insertModals(modals);
            lp.insertEvidence(evidence);
            lp.setMaxIter(iter);
          };

    gum::credal::CNLoopyPropagation< double > again(*cn);
    configure(again, 1);
    again.makeInference();
    gum::NodeProperty< double > firstMin, firstMax;
    for (const auto node: cn->srcBN().nodes()) {
      firstMin.insert(node, again.expectationMin(node));
      firstMax.insert(node, again.expectationMax(node));
    }
    again.setMaxIter(10);
    again.makeInference();

    gum::credal::CNLoopyPropagation< double > fresh(*cn);
    configure(fresh, 10);
    fresh.makeInference();
    // the two computations differ (otherwise the test would not show the accumulation)
    bool differ = false;
    for (const auto node: cn->srcBN().nodes())
      differ = differ || firstMin[node] != doctest::Approx(fresh.expectationMin(node))
            || firstMax[node] != doctest::Approx(fresh.expectationMax(node));
    REQUIRE(differ);

    for (const auto node: cn->srcBN().nodes()) {
      const auto& name = cn->srcBN().variable(node).name();
      CHECK(again.expectationMin(node) == doctest::Approx(fresh.expectationMin(node)));
      CHECK(again.expectationMax(node) == doctest::Approx(fresh.expectationMax(node)));
      CHECK(again.dynamicExpectationMin(name) == fresh.dynamicExpectationMin(name));
      CHECK(again.dynamicExpectationMax(name) == fresh.dynamicExpectationMax(name));
      CHECK(again.posteriorVertices(node) == fresh.posteriorVertices(node));
    }
    clearCNet();
  }

  GUM_TEST(L2UConvergesWithTheDefaultCriteria) {
    // on a binary network with loops and evidence, the first error is close to 1 (0.995 here: the
    // evidence changes the bounds of the observed variable): the scheme must not stop there, and
    // the default criteria must give the bounds obtained with very strict criteria. The CPTs are
    // fixed: with node-to-neighbours messages, the error may decrease non monotonically and the
    // default epsilon be reached on a quiet iteration before the convergence (rare, about 1e-5 off)
    auto bn = gum::BayesNet< double >::fastPrototype("A->B->D;A->C->D;D->E;C->E;B->F;E->F");
    bn.cpt("A").fillWith({0.3, 0.7});
    bn.cpt("B").fillWith({0.8, 0.2, 0.25, 0.75});
    bn.cpt("C").fillWith({0.6, 0.4, 0.1, 0.9});
    bn.cpt("D").fillWith({0.9, 0.1, 0.4, 0.6, 0.3, 0.7, 0.05, 0.95});
    bn.cpt("E").fillWith({0.7, 0.3, 0.2, 0.8, 0.35, 0.65, 0.15, 0.85});
    bn.cpt("F").fillWith({0.95, 0.05, 0.5, 0.5, 0.6, 0.4, 0.1, 0.9});
    gum::credal::CredalNet< double > cnet(bn, bn);
    cnet.contaminate(0.8, false);
    cnet.computeBinaryCPTMinMax();

    const auto evidence = std::map< std::string, std::vector< double > >{{"F", {0.0, 1.0}}};

    gum::credal::CNLoopyPropagation< double > byDefault(cnet);
    byDefault.setVerbosity(true);   // needed to read the history
    byDefault.insertEvidence(evidence);
    byDefault.makeInference();

    gum::credal::CNLoopyPropagation< double > strict(cnet);
    strict.setEpsilon(1e-12);
    strict.setMinEpsilonRate(1e-14);
    strict.setMaxIter(10000);
    strict.insertEvidence(evidence);
    strict.makeInference();

    // one entry of the history per computed iteration (the period size is 1)
    CHECK_EQ(byDefault.history().size(), byDefault.nbrIterations());
    CHECK_GT(byDefault.nbrIterations(), static_cast< gum::Size >(1));
    for (const auto node: cnet.srcBN().nodes()) {
      const auto         defaultMin = byDefault.posteriorMin(node);
      const auto         defaultMax = byDefault.posteriorMax(node);
      const auto         strictMin  = strict.posteriorMin(node);
      const auto         strictMax  = strict.posteriorMax(node);
      gum::Instantiation inst(defaultMin);
      for (inst.setFirst(); !inst.end(); ++inst) {
        CHECK_EQ(defaultMin[inst], doctest::Approx(strictMin[inst]).epsilon(1e-6));
        CHECK_EQ(defaultMax[inst], doctest::Approx(strictMax[inst]).epsilon(1e-6));
      }
    }
  }

  GUM_TEST(L2UDefaultsComeFromTheConfiguration) {
    initCNet();
    {
      gum::credal::CNLoopyPropagation< double > lp(*cn);
      CHECK_EQ(lp.epsilon(), doctest::Approx(1e-8));
      CHECK_EQ(lp.minEpsilonRate(), doctest::Approx(1e-10));
      CHECK_EQ(lp.maxIter(), static_cast< gum::Size >(100));
      CHECK_EQ(lp.periodSize(), static_cast< gum::Size >(1));
      CHECK(!lp.verbosity());
      CHECK(!lp.isEnabledMaxTime());   // no timeout
    }
    {
      auto&              conf = gum::Configuration::instance();
      ConfigurationGuard guard;
      conf.set("CNLoopy", "maxIter", "7");
      conf.set("CNLoopy", "epsilon", "0.001");
      conf.set("CNLoopy", "minEpsilonRate", "0.0001");
      conf.set("CNLoopy", "periodSize", "2");
      conf.set("CNLoopy", "verbosity", "True");
      gum::credal::CNLoopyPropagation< double > lp(*cn);
      CHECK_EQ(lp.epsilon(), doctest::Approx(0.001));
      CHECK_EQ(lp.minEpsilonRate(), doctest::Approx(0.0001));
      CHECK_EQ(lp.maxIter(), static_cast< gum::Size >(7));
      CHECK_EQ(lp.periodSize(), static_cast< gum::Size >(2));
      CHECK(lp.verbosity());
    }
    clearCNet();
  }

  GUM_TEST(L2UStopsOnEachCriterion) {
    // the ordered messages: the default inference type also stops when no message changes. The
    // propagation is deterministic and its error (largest change of a bound) lies in [0,1]: below
    // an epsilon of 1e10 at the first iteration; the rate is computed from the second iteration on,
    // and a finite rate (or the minimal rate itself when no bound changed) is below 1e100
    initCNet();
    gum::credal::CNLoopyPropagation< double > lp(*cn);
    lp.inferenceType(gum::credal::CNLoopyPropagation< double >::InferenceType::ordered);
    lp.setPeriodSize(1);
    const auto run = [&lp] { lp.makeInference(); };

    gum_tests::checkStopsOn(lp, gum_tests::ApproximationSTATE::Epsilon, 1e10, 1000, run);
    CHECK_EQ(lp.nbrIterations(), static_cast< gum::Size >(1));
    gum_tests::checkStopsOn(lp, gum_tests::ApproximationSTATE::Rate, 1e100, 1000, run);
    CHECK_EQ(lp.nbrIterations(), static_cast< gum::Size >(2));
    gum_tests::checkStopsOn(lp, gum_tests::ApproximationSTATE::Limit, 3, 1000, run);
    CHECK_EQ(lp.nbrIterations(), static_cast< gum::Size >(3));
    // no timeout by default, it can be enabled
    gum_tests::checkStopsOn(lp, gum_tests::ApproximationSTATE::TimeLimit, 1e-9, 1000, run);
    CHECK_GE(lp.nbrIterations(), static_cast< gum::Size >(1));

    clearCNet();
  }

  namespace {
    void writeFile(const std::string& filename, const std::string& content) {
      std::ofstream f(filename, std::ios::out | std::ios::trunc);
      f << content;
    }

    // true if the state mod of the variable var is queried
    bool isQueried(const gum::credal::CNLoopyPropagation< double >& lp,
                   const std::string&                               var,
                   gum::Idx                                         mod) {
      const auto states = lp.queries().tryGet(lp.credalNet().srcBN().idFromName(var));
      return states && (*states)[mod];
    }
  }   // namespace

  // L2U binarizes a copy of a credal net that is not binary: the expectations are those of the
  // variables of the credal net (kept as one bit or not), with their values or the modalities
  GUM_TEST(ExpectationsOfANetBinarizedByTheEngine) {
    const auto bn = gum::BayesNet< double >::fastPrototype("X_0{10|20}->X_1{10|20};X_0->K_0[0,2]");
    const auto cnet = gum::credal::CredalNet< double >::fromBNWithMargin(bn, 0.05);
    for (const bool modals: {false, true}) {
      CAPTURE(modals);
      gum::credal::CNLoopyPropagation< double > lp(cnet);
      if (modals) lp.insertModals({{"X", {0.0, 100.0}}});
      GUM_CHECK_ASSERT_THROWS_NOTHING(lp.makeInference());
      const double v0 = modals ? 0.0 : 10.0, v1 = modals ? 100.0 : 20.0;
      const auto&  emin = lp.dynamicExpectationMin("X");
      const auto&  emax = lp.dynamicExpectationMax("X");
      REQUIRE_EQ(emin.size(), std::size_t(2));
      for (const auto* name: {"X_0", "X_1"}) {
        CAPTURE(name);
        const auto [lo, hi] = lp.posteriorBounds(name);
        gum::Instantiation i(lo);
        const auto         p0min = lo.get(i), p0max = hi.get(i);
        i.inc();
        const auto p1min = lo.get(i), p1max = hi.get(i);
        CHECK_EQ(lp.expectationMin(name), doctest::Approx(v0 * p0max + v1 * p1min));
        CHECK_EQ(lp.expectationMax(name), doctest::Approx(v0 * p0min + v1 * p1max));
      }
      CHECK_EQ(emin[1], doctest::Approx(lp.expectationMin("X_1")));
      CHECK_EQ(emax[0], doctest::Approx(lp.expectationMax("X_0")));
      // K_0 has several bits: it is the only step of K
      REQUIRE_EQ(lp.dynamicExpectationMin("K").size(), std::size_t(1));
      CHECK_EQ(lp.dynamicExpectationMin("K")[0], lp.expectationMin("K_0"));
      CHECK_EQ(lp.dynamicExpectationMax("K")[0], lp.expectationMax("K_0"));
      for (const auto* missing: {"K_0", "K_0-b0"}) {
        CAPTURE(missing);
        CHECK_THROWS_AS(lp.dynamicExpectationMin(missing), const gum::NotFound&);
      }
    }
  }

  namespace {
    // the extreme expectations over {p | lo <= p <= hi, sum(p) = 1}, by enumeration of its
    // vertices: every state but one is at one of its bounds
    std::pair< double, double > enumeratedExpectations(const std::vector< double >& lo,
                                                       const std::vector< double >& hi,
                                                       const std::vector< double >& values) {
      double     emin = std::numeric_limits< double >::infinity(), emax = -emin;
      const auto n = values.size();
      for (std::size_t free = 0; free < n; ++free)
        for (std::size_t mask = 0; mask < (std::size_t(1) << n); ++mask) {
          if (((mask >> free) & 1) != 0) continue;
          double rest = 1.0, e = 0.0;
          for (std::size_t i = 0; i < n; ++i) {
            if (i == free) continue;
            const double p = ((mask >> i) & 1) != 0 ? hi[i] : lo[i];
            rest -= p;
            e += p * values[i];
          }
          if (rest < lo[free] - 1e-9 || rest > hi[free] + 1e-9) continue;
          e += rest * values[free];
          emin = std::min(emin, e);
          emax = std::max(emax, e);
        }
      return {emin, emax};
    }
  }   // namespace

  // the expectation of a variable encoded by several bits: the extreme ones over the
  // distributions that respect the bounds of its posterior
  GUM_TEST(ExpectationsOfVariablesWithSeveralBits) {
    auto bn = gum::BayesNet< double >::fastPrototype("K{1|2|5}->M[5]->B;K->L{a|b|c}");
    bn.cpt("K").fillWith({0.2, 0.3, 0.5});
    bn.cpt("M").fillWith(
        {0.1, 0.2, 0.3, 0.2, 0.2, 0.3, 0.1, 0.1, 0.4, 0.1, 0.2, 0.2, 0.2, 0.2, 0.2});
    bn.cpt("B").fillWith({0.1, 0.9, 0.3, 0.7, 0.5, 0.5, 0.6, 0.4, 0.8, 0.2});
    const auto cnet = gum::credal::CredalNet< double >::fromBNWithMargin(bn, 0.05);
    for (const bool modals: {false, true})
      for (const bool evidence: {false, true}) {
        CAPTURE(modals);
        CAPTURE(evidence);
        gum::credal::CNLoopyPropagation< double > lp(cnet);
        // not sorted, with negative and equal values
        if (modals) lp.insertModals({{"K", {4.0, -3.0, 1.0}}, {"M", {0.0, 7.0, -2.0, 7.0, 1.0}}});
        if (evidence) lp.addEvidence("B", 1);
        GUM_CHECK_ASSERT_THROWS_NOTHING(lp.makeInference());
        const std::vector< double > valK
            = modals ? std::vector{4.0, -3.0, 1.0} : std::vector{1.0, 2.0, 5.0};
        const std::vector< double > valM
            = modals ? std::vector{0.0, 7.0, -2.0, 7.0, 1.0} : std::vector{0.0, 1.0, 2.0, 3.0, 4.0};
        for (const auto& [name, values]: {std::pair{"K", valK}, std::pair{"M", valM}}) {
          CAPTURE(name);
          std::vector< double > lo, hi;
          const auto [tlo, thi] = lp.posteriorBounds(name);
          for (gum::Instantiation i(tlo); !i.end(); ++i) {
            lo.push_back(tlo.get(i));
            hi.push_back(thi.get(i));
          }
          const auto [emin, emax] = enumeratedExpectations(lo, hi, values);
          CHECK_LT(emin, emax);
          CHECK_EQ(lp.expectationMin(name), doctest::Approx(emin));
          CHECK_EQ(lp.expectationMax(name), doctest::Approx(emax));
        }
        CHECK_THROWS_AS(lp.expectationMin("L"), const gum::ArgumentError&);
      }

    // the expectation of an observed variable is its value
    gum::credal::CNLoopyPropagation< double > lp(cnet);
    lp.addEvidence("K", 2);
    lp.makeInference();
    CHECK_EQ(lp.expectationMin("K"), doctest::Approx(5.0));
    CHECK_EQ(lp.expectationMax("K"), doctest::Approx(5.0));
    CHECK_THROWS_AS(lp.expectationMin(gum::NodeId(100)), const gum::NotFound&);
  }

  // the steps of a dynamic variable may have several bits
  GUM_TEST(DynamicExpectationsOfVariablesWithSeveralBits) {
    const auto bn   = gum::BayesNet< double >::fastPrototype("X_0[3]->X_1[3]->X_2[3]");
    const auto cnet = gum::credal::CredalNet< double >::fromBNWithMargin(bn, 0.05);
    gum::credal::CNLoopyPropagation< double > lp(cnet);
    lp.makeInference();
    const auto& emin = lp.dynamicExpectationMin("X");
    const auto& emax = lp.dynamicExpectationMax("X");
    REQUIRE_EQ(emin.size(), std::size_t(3));
    REQUIRE_EQ(emax.size(), std::size_t(3));
    for (const auto t: {0, 1, 2}) {
      CHECK_EQ(emin[t], lp.expectationMin("X_" + std::to_string(t)));
      CHECK_EQ(emax[t], lp.expectationMax("X_" + std::to_string(t)));
      CHECK_LT(emin[t], emax[t]);
    }
  }

  GUM_TEST(ModalsFileSplitsWordsOnBlanks) {
    // a line of spaces is skipped; the words are separated by any blank (here tabulations)
    initCNet();
    gum::credal::CNLoopyPropagation< double > lp(*cn);
    const std::string                         file = GET_RESSOURCES_PATH("outputs/cn_modals.modal");
    writeFile(file, "A 10 20\n   \nB\t3\t7\n");

    GUM_CHECK_ASSERT_THROWS_NOTHING(lp.insertModalsFile(file));
    lp.makeInference();
    // binary variables: the vertices of L2U are (min0, max1) and (max0, min1), hence the bounds
    // of the expectations with the values (v0, v1) read in the file
    const auto values = [](const gum::Tensor< double >& t) {
      std::vector< double > res;
      gum::Instantiation    inst(t);
      for (inst.setFirst(); !inst.end(); inst.inc())
        res.push_back(t.get(inst));
      return res;
    };
    const auto check = [&lp, &values](const std::string& name, double v0, double v1) {
      const auto pmin = values(lp.posteriorMin(name));
      const auto pmax = values(lp.posteriorMax(name));
      CHECK(lp.expectationMin(name) == doctest::Approx(v0 * pmax[0] + v1 * pmin[1]));
      CHECK(lp.expectationMax(name) == doctest::Approx(v0 * pmin[0] + v1 * pmax[1]));
    };
    check("A", 10.0, 20.0);
    check("B", 3.0, 7.0);
    clearCNet();
  }

  GUM_TEST(QueryFile) {
    // a line of spaces and an unknown variable are skipped; a variable without modality is queried
    // on all its modalities; the lines after [EVIDENCE] are not queries
    initCNet();
    gum::credal::CNLoopyPropagation< double > lp(*cn);
    const std::string                         file = GET_RESSOURCES_PATH("outputs/cn_query.qry");
    writeFile(file, "[QUERY]\nA 1\n   \nZ 0\nB\nC\t0\n[EVIDENCE]\nD 1\n");

    GUM_CHECK_ASSERT_THROWS_NOTHING(lp.insertQueryFile(file));
    CHECK_FALSE(isQueried(lp, "A", 0));
    CHECK(isQueried(lp, "A", 1));
    CHECK(isQueried(lp, "B", 0));
    CHECK(isQueried(lp, "B", 1));
    CHECK(isQueried(lp, "C", 0));
    CHECK_FALSE(isQueried(lp, "C", 1));
    CHECK_FALSE(isQueried(lp, "D", 1));
    CHECK_EQ(lp.toString(),
             "CNLoopyPropagation{nodes: 9, evidence: 0, queries: 3, results: out of date}");
    clearCNet();
  }

  GUM_TEST(QueryFileModalityOutOfBounds) {
    initCNet();
    gum::credal::CNLoopyPropagation< double > lp(*cn);
    const std::string file = GET_RESSOURCES_PATH("outputs/cn_query_bounds.qry");
    for (const auto* mod: {"2", "-1"}) {
      writeFile(file, std::string("[QUERY]\nA ") + mod + "\n");
      CHECK_THROWS_AS(lp.insertQueryFile(file), const gum::OutOfBounds&);
    }
    clearCNet();
  }

  GUM_TEST(QueryFileWithCRLFAndTrailingBlanks) {
    // the markers are recognized with the '\r' of a CRLF file or with trailing blanks
    initCNet();
    gum::credal::CNLoopyPropagation< double > lp(*cn);
    const std::string file = GET_RESSOURCES_PATH("outputs/cn_query_crlf.qry");
    writeFile(file, "[QUERY] \r\nA 1\r\n[EVIDENCE]\t\r\nD 1\r\n");

    GUM_CHECK_ASSERT_THROWS_NOTHING(lp.insertQueryFile(file));
    CHECK_FALSE(isQueried(lp, "A", 0));
    CHECK(isQueried(lp, "A", 1));
    CHECK_FALSE(isQueried(lp, "D", 1));
    clearCNet();
  }

  GUM_TEST(EvidenceFileWithCRLF) {
    // the evidence on A is read; the lines after the [QUERY] marker are not evidence
    initCNet();
    gum::credal::CNLoopyPropagation< double > lp(*cn);
    const std::string file = GET_RESSOURCES_PATH("outputs/cn_evidence_crlf.evi");
    writeFile(file, "[EVIDENCE]\r\nA 1 0\r\n[QUERY] \r\nB 1\r\n");

    GUM_CHECK_ASSERT_THROWS_NOTHING(lp.insertEvidenceFile(file));
    lp.makeInference();
    const auto         tmin = lp.posteriorMin("A");
    const auto         tmax = lp.posteriorMax("A");
    gum::Instantiation i(tmin);
    CHECK_EQ(tmin.get(i), doctest::Approx(1.0));   // A=0
    ++i;
    CHECK_EQ(tmax.get(i), doctest::Approx(0.0));   // A=1
    clearCNet();
  }

  GUM_TEST(QueryFileModalityNotAnInteger) {
    // a modality which is not an integer is refused, and the previous query is left unchanged
    initCNet();
    gum::credal::CNLoopyPropagation< double > lp(*cn);
    const std::string file = GET_RESSOURCES_PATH("outputs/cn_query_word.qry");
    writeFile(file, "[QUERY]\nA 1\n");
    lp.insertQueryFile(file);

    for (const auto* mod: {"x", "1x", "2"}) {
      writeFile(file, std::string("[QUERY]\nB 0\nA ") + mod + "\n");
      if (std::string(mod) == "2")
        CHECK_THROWS_AS(lp.insertQueryFile(file), const gum::OutOfBounds&);
      else CHECK_THROWS_AS(lp.insertQueryFile(file), const gum::InvalidArgument&);
      CHECK(isQueried(lp, "A", 1));
      CHECK_FALSE(isQueried(lp, "B", 0));
    }
    clearCNet();
  }

  GUM_TEST(BinaryBoundsUseAllTheVertices) {
    // the bounds of P(A = 1) are the min and max over all the vertices, not only the first two
    auto                             bn = gum::BayesNet< double >::fastPrototype("A->B");
    gum::credal::CredalNet< double > cnet(bn, bn);
    cnet.setVertices("A", 0, {{0.5, 0.5}, {0.4, 0.6}, {0.9, 0.1}});

    gum::credal::CNLoopyPropagation< double > lp(cnet);
    lp.makeInference();
    gum::Instantiation inst(lp.posteriorMin("A"));
    inst.chgVal(0, 1);
    CHECK_EQ(lp.posteriorMin("A").get(inst), doctest::Approx(0.1));
    CHECK_EQ(lp.posteriorMax("A").get(inst), doctest::Approx(0.6));
  }

  // the engine is not notified of the changes of its credal net, but told by invalidateTensors():
  // the same bounds as a new engine, binary or not
  GUM_TEST(InvalidateTensors) {
    for (const std::string structure: {"A[2]->B[2]->C[2]", "A[3]->B[2]->C[2]"}) {
      INFO(structure);
      const auto bn = gum::BayesNet< double >::fastPrototype(structure);
      auto       cn = gum::credal::CredalNet< double >::fromBNWithMargin(bn, 0.05);
      gum::credal::CNLoopyPropagation< double > lp(cn);
      lp.addEvidence("C", gum::Idx(1));
      lp.makeInference();
      const auto former = lp.posteriorMin("A").toString();

      std::vector< double > vertex(cn.variable("A").domainSize(), 0.0);
      vertex[0] = 0.25;
      vertex[1] = 0.75;
      cn.setVertices("A", 0, {vertex});
      CHECK_EQ(lp.posteriorMin("A").toString(), former);   // not notified
      lp.invalidateTensors();
      CHECK_THROWS_AS(lp.posteriorMin("A"), const gum::OperationNotAllowed&);
      lp.makeInference();

      gum::credal::CNLoopyPropagation< double > expected(cn);
      expected.addEvidence("C", gum::Idx(1));
      expected.makeInference();
      for (const std::string name: {"A", "B", "C"}) {
        CHECK_EQ(lp.posteriorMin(name).toString(), expected.posteriorMin(name).toString());
        CHECK_EQ(lp.posteriorMax(name).toString(), expected.posteriorMax(name).toString());
      }
      CHECK_EQ(&lp.credalNet(), &cn);
    }
  }

  // a soft evidence is refused by makeInference: the engine can still be used
  GUM_TEST(InferenceAfterARefusedSoftEvidence) {
    const auto bn = gum::BayesNet< double >::fastPrototype("A->B->C");
    const auto cn = gum::credal::CredalNet< double >::fromBNWithMargin(bn, 0.05);
    gum::credal::CNLoopyPropagation< double > lp(cn), expected(cn);
    expected.makeInference();
    lp.addEvidence("A", std::vector< double >{0.2, 0.9});
    for (int i = 0; i < 2; ++i)
      CHECK_THROWS_AS(lp.makeInference(), const gum::OperationNotAllowed&);
    lp.eraseAllEvidence();
    GUM_CHECK_ASSERT_THROWS_NOTHING(lp.makeInference());
    CHECK_EQ(lp.posteriorMin("C").toString(), expected.posteriorMin("C").toString());
  }

  // with precise credal sets, the messages are those of the loopy propagation of a Bayes net: the
  // three orders of the messages have the same fixed point, also when the marginals do not change
  // during an iteration (the diamond with its last node observed)
  // the tolerance is the one of LoopyBeliefPropagation, whose results are precise to about 1e-6
  GUM_TEST(SameFixedPointAsLoopyBeliefPropagation) {
    using LP = gum::credal::CNLoopyPropagation< double >;
    for (const std::string structure:
         {"A->B->D;A->C->D",
          "A[3]->B->D;A->C[4]->D",
          "A->B->D;A->D",
          "A->J;A->F;B->D;A->B;C->J;D->E;D->I;H->I;A->G;B->E;D->F;C->H;B->C"}) {
      for (gum::Idx k = 0; k < 10; ++k) {
        CAPTURE(structure);
        const auto bn = gum::BayesNet< double >::fastPrototype(structure);
        gum::LoopyBeliefPropagation< double > lbp(&bn);
        lbp.addEvidence("D", gum::Idx(0));
        lbp.setEpsilon(1e-12);
        lbp.setMinEpsilonRate(1e-300);
        lbp.setMaxIter(5000);
        lbp.makeInference();

        const gum::credal::CredalNet< double > cn(bn, bn);
        for (const auto type: {LP::InferenceType::nodeToNeighbours,
                               LP::InferenceType::ordered,
                               LP::InferenceType::randomOrder}) {
          LP lp(cn);
          lp.inferenceType(type);
          lp.setEpsilon(1e-12);
          lp.setMinEpsilonRate(1e-300);
          lp.setMaxIter(5000);
          lp.addEvidence("D", gum::Idx(0));
          lp.makeInference();
          for (const auto node: bn.nodes()) {
            const auto         lower     = lp.posteriorMin(node);
            const auto         upper     = lp.posteriorMax(node);
            const auto         posterior = lbp.posterior(node);
            gum::Instantiation j(posterior), l(upper);
            for (gum::Instantiation i(lower); !i.end(); ++i, ++j, ++l) {
              CHECK_LT(std::abs(lower.get(i) - posterior.get(j)), 1e-5);
              CHECK_LT(std::abs(upper.get(l) - posterior.get(j)), 1e-5);
            }
          }
        }
      }
    }
  }

  // the repetitive independence is an option of CNMonteCarloSampling only: ignored here
  GUM_TEST(DeprecatedRepetitiveIndHasNoEffect) {
    const auto bn = gum::BayesNet< double >::fastPrototype("X_0->X_1->X_2");
    const auto cn = gum::credal::CredalNet< double >::fromBNWithMargin(bn, 0.05);
    gum::credal::CNLoopyPropagation< double > lp(cn);
    lp.makeInference();
    lp.setRepetitiveInd(true);
    CHECK_FALSE(lp.repetitiveInd());
    GUM_CHECK_ASSERT_THROWS_NOTHING(lp.posteriorMin("X_2"));
  }

}   // namespace gum_tests

#if defined(__GNUC__) || defined(__clang__)
#  pragma GCC diagnostic pop
#elif defined(_MSC_VER)
#  pragma warning(pop)
#endif
