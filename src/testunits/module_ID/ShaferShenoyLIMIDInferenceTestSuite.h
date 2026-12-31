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
#include <cmath>
#include <cstdio>
#include <fstream>
#include <functional>
#include <iostream>
#include <limits>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include <agrum/base/core/configuration/configuration.h>
#include <agrum/base/graphs/graphElements.h>
#include <agrum/base/variables/discreteVariable.h>
#include <agrum/base/variables/labelizedVariable.h>
#include <agrum/base/variables/rangeVariable.h>
#include <agrum/BN/BayesNet.h>
#include <agrum/BN/inference/lazyPropagation.h>
#include <agrum/ID/generator/influenceDiagramGenerator.h>
#include <agrum/ID/inference/ShaferShenoyLIMIDInference.h>
#include <agrum/ID/influenceDiagram.h>
#include <agrum/ID/io/BIFXML/BIFXMLIDReader.h>
#include <agrum/ID/io/BIFXML/BIFXMLIDWriter.h>

#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

// The graph used for the tests:
//           D1
//           |   D1 -> C1
//           C1
//          /  \  C1 -> C2 & C1 -> U1
//        C2   U1
//       /  \ /  C2 -> D3 & C2 -> D2 & D2 -> U1
//      D3  D2
//      |    |  D3 -> C3 & D2 -> C4
//     C3    C4
//       \  /  C3 -> C5 & C4 -> C5
//        C5   D4
//         \  /  C5 -> U2 & D4 -> U2
//          U2
namespace gum_tests {
  struct ShaferShenoyLIMIDInferenceTestSuite {
    public:
    // namespace gum_tests

    static gum::InfluenceDiagram< double > buildNeapolitanModel_() {
      gum::InfluenceDiagram< double > model;

      model.addDecisionNode(
          gum::LabelizedVariable("DoTest", "which tests to run", {"None", "First", "Both"}));
      model.addDecisionNode(gum::LabelizedVariable("Buy", "Buy the car", {"No", "Yes"}));

      model.addChanceNode(gum::LabelizedVariable("Condition", "Car Condition", {"Good", "Lemon"}));
      model.addChanceNode(
          gum::LabelizedVariable("FirstTest", "Test Results", {"NotDone", "Positive", "Negative"}));
      model.addChanceNode(gum::LabelizedVariable("SecondTest",
                                                 "Test Results",
                                                 {"NotDone", "Positive", "Negative"}));

      model.addUtilityNode(gum::RangeVariable("U", "test satisfaction", 1));
      model.addUtilityNode(gum::RangeVariable("V", "car satisfaction", 1));

      model.addArc("Condition", "V");
      model.addArc("Buy", "V");
      model.addArc("DoTest", "U");
      model.addArc("FirstTest", "Buy");
      model.addArc("SecondTest", "Buy");
      model.addArc("Condition", "FirstTest");
      model.addArc("DoTest", "FirstTest");
      model.addArc("FirstTest", "SecondTest");
      model.addArc("Condition", "SecondTest");
      model.addArc("DoTest", "SecondTest");

      model.utility("U").fillWith({0, -9, -13});

      model.utility("V").fillWith({0, 0, 60, -100});
      model.cpt("Condition").fillWith({0.8, 0.2});

      model.cpt("FirstTest")
          .fillWith(
              // clang-format off
                   {1,0,0,
                    1,0,0,
                    0,.90,.10,
                    0,.40,.60,
                    0,.90,.10,
                    0,.40,.60});   // clang-format on

      model.cpt("SecondTest")
          .fillWith(
              // clang-format off
                   {1, 0, 0,
                    1, 0, 0,
                    1, 0, 0,
                    1, 0, 0,
                    1, 0, 0,
                    1, 0, 0,
                    1, 0, 0,
                    1, 0, 0,
                    1, 0, 0,
                    1, 0, 0,
                    1, 0, 0,
                    1, 0, 0,
                    1, 0, 0,
                    0, 8.0 / 9.0, 1.0 / 9.0,
                    0, 1, 0,
                    1, 0, 0,
                    0, 1.0 / 3.0, 2.0 / 3.0,
                    0, 4.0 / 9.0, 5.0 / 9.0});   // clang-format on
      return model;
    }

    /// the pig breeding problem of Lauritzen and Nilsson (2001) over n months: health h_i, test
    /// t_i and treatment d_i (which only knows t_i), treatment cost c_i, market price v
    static gum::InfluenceDiagram< double > buildPigBreeding_(gum::Size n) {
      std::string proto = "h1{ill|healthy}";
      for (gum::Size i = 1; i < n; ++i) {
        const auto s = std::to_string(i);
        const auto t = std::to_string(i + 1);
        proto += ";h" + s + "->t" + s + "{positive|negative}->*d" + s + "{treat|pass}->$c" + s
               + ";d" + s + "->h" + t + "{ill|healthy};h" + s + "->h" + t;
      }
      proto += ";h" + std::to_string(n) + "->$v";
      auto diag = gum::InfluenceDiagram< double >::fastPrototype(proto);

      auto set = [&diag](const gum::Tensor< double >&                             tensor,
                         const std::vector< std::pair< std::string, gum::Idx > >& values,
                         double                                                   value) {
        gum::Instantiation inst(tensor);
        for (const auto& [name, val]: values)
          inst.chgVal(diag.variableFromName(name), val);
        tensor.set(inst, value);
      };

      diag.cpt("h1").fillWith({0.1, 0.9});
      for (gum::Size i = 1; i < n; ++i) {
        const auto h  = "h" + std::to_string(i);
        const auto t  = "t" + std::to_string(i);
        const auto d  = "d" + std::to_string(i);
        const auto h2 = "h" + std::to_string(i + 1);
        // P(t | h): positive with probability 0.8 if ill, 0.1 if healthy
        set(diag.cpt(t), {{h, 0}, {t, 0}}, 0.8);
        set(diag.cpt(t), {{h, 0}, {t, 1}}, 0.2);
        set(diag.cpt(t), {{h, 1}, {t, 0}}, 0.1);
        set(diag.cpt(t), {{h, 1}, {t, 1}}, 0.9);
        // P(h' = ill | h, d): 0.5 (ill, treat), 0.9 (ill, pass), 0.1 (healthy, treat), 0.2
        // (healthy, pass)
        for (const auto& [hv, dv, ill]:
             std::vector< std::tuple< gum::Idx, gum::Idx, double > >{{0, 0, 0.5},
                                                                     {0, 1, 0.9},
                                                                     {1, 0, 0.1},
                                                                     {1, 1, 0.2}}) {
          set(diag.cpt(h2), {{h, hv}, {d, dv}, {h2, 0}}, ill);
          set(diag.cpt(h2), {{h, hv}, {d, dv}, {h2, 1}}, 1 - ill);
        }
        const auto c = "c" + std::to_string(i);
        set(diag.utility(c), {{d, 0}}, -100);
        set(diag.utility(c), {{d, 1}}, 0);
      }
      const auto hn = "h" + std::to_string(n);
      set(diag.utility("v"), {{hn, 0}}, 300);
      set(diag.utility("v"), {{hn, 1}}, 1000);
      return diag;
    }

    /// exact expected utility of a strategy (a policy over each decision and its parents in diag)
    static double strategyEU_(const gum::InfluenceDiagram< double >&            diag,
                              const gum::NodeProperty< gum::Tensor< double > >& strategy) {
      gum::BayesNet< double > bn;
      for (const auto node: diag.nodes())
        if (!diag.isUtilityNode(node)) bn.add(diag.variable(node), node);
      for (const auto& arc: diag.arcs())
        if (!diag.isUtilityNode(arc.head())) bn.addArc(arc.tail(), arc.head());
      for (const auto node: diag.nodes()) {
        if (diag.isChanceNode(node)) bn.cpt(node).fillWith(diag.cpt(node));
        else if (diag.isDecisionNode(node)) bn.cpt(node).fillWith(strategy[node]);
      }

      gum::LazyPropagation< double > ie(&bn);
      for (const auto node: diag.nodes())
        if (diag.isUtilityNode(node)) {
          const auto& parents = diag.parents(node);
          if (parents.size() == 1) ie.addTarget(*parents.begin());
          else if (parents.size() > 1) ie.addJointTarget(parents);
        }
      ie.makeInference();

      // the posteriors are on the variables of bn (copies of those of diag): the utility is read
      // through the names of the variables
      auto expectation = [&diag](const gum::Tensor< double >& proba, gum::NodeId u) {
        const auto&        utility = diag.utility(u);
        gum::Instantiation iu(utility);
        double             res = 0;
        gum::Instantiation ip(proba);
        for (ip.setFirst(); !ip.end(); ip.inc()) {
          for (gum::Idx i = 0; i < ip.nbrDim(); ++i)
            iu.chgVal(diag.variableFromName(ip.variable(i).name()), ip.val(i));
          res += proba[ip] * utility[iu];
        }
        return res;
      };

      double eu = 0;
      for (const auto node: diag.nodes()) {
        if (!diag.isUtilityNode(node)) continue;
        const auto& parents = diag.parents(node);
        if (parents.empty()) eu += diag.utility(node).sum();
        else if (parents.size() == 1) eu += expectation(ie.posterior(*parents.begin()), node);
        else eu += expectation(ie.jointPosterior(parents), node);
      }
      return eu;
    }

    /// all the deterministic policies of decision d (over d and its parents in diag)
    static std::vector< gum::Tensor< double > >
        deterministicPolicies_(const gum::InfluenceDiagram< double >& diag, gum::NodeId d) {
      gum::Tensor< double > base;
      base << diag.variable(d);
      gum::Instantiation parents;
      for (const auto p: diag.parents(d)) {
        base << diag.variable(p);
        parents << diag.variable(p);
      }
      const gum::Size nbActions = diag.variable(d).domainSize();
      gum::Size       nbConfigs = 1;
      for (gum::Idx i = 0; i < parents.nbrDim(); ++i)
        nbConfigs *= parents.variable(i).domainSize();
      gum::Size nbPolicies = 1;
      for (gum::Idx i = 0; i < nbConfigs; ++i)
        nbPolicies *= nbActions;

      std::vector< gum::Tensor< double > > res;
      for (gum::Size code = 0; code < nbPolicies; ++code) {
        gum::Tensor< double > policy(base);
        policy.fillWith(0);
        gum::Instantiation inst(policy);
        gum::Size          rest = code;
        for (parents.setFirst(); !parents.end(); parents.inc()) {
          inst.setVals(parents);
          inst.chgVal(diag.variable(d), rest % nbActions);
          rest /= nbActions;
          policy.set(inst, 1);
        }
        res.push_back(policy);
      }
      return res;
    }

    /// maximum expected utility of a LIMID by enumeration of the deterministic strategies
    static double bruteForceMEU_(const gum::InfluenceDiagram< double >& diag) {
      std::vector< gum::NodeId > decisions;
      for (const auto node: diag.nodes())
        if (diag.isDecisionNode(node)) decisions.push_back(node);

      gum::NodeProperty< gum::Tensor< double > > strategy;
      double                                     best = -std::numeric_limits< double >::infinity();

      std::function< void(gum::Idx) > enumerate = [&](gum::Idx k) {
        if (k == decisions.size()) {
          best = std::max(best, strategyEU_(diag, strategy));
          return;
        }
        for (const auto& policy: deterministicPolicies_(diag, decisions[k])) {
          strategy.set(decisions[k], policy);
          enumerate(k + 1);
        }
      };
      enumerate(0);
      return best;
    }

    /// the strategy found by the inference (it must keep all the parents of the decisions)
    static gum::NodeProperty< gum::Tensor< double > >
        foundStrategy_(const gum::InfluenceDiagram< double >&     diag,
                       gum::ShaferShenoyLIMIDInference< double >& ie) {
      gum::NodeProperty< gum::Tensor< double > > strategy;
      for (const auto node: diag.nodes())
        if (diag.isDecisionNode(node)) strategy.insert(node, ie.optimalDecision(node));
      return strategy;
    }

    /// true if no change of the policy of a single decision improves the strategy
    static bool isLocalMaximum_(const gum::InfluenceDiagram< double >&            diag,
                                const gum::NodeProperty< gum::Tensor< double > >& strategy) {
      const double eu = strategyEU_(diag, strategy);
      for (const auto& [d, policy]: strategy) {
        auto other = strategy;
        for (const auto& alternative: deterministicPolicies_(diag, d)) {
          other.set(d, alternative);
          if (strategyEU_(diag, other) > eu + 1e-9 * std::max(1.0, std::abs(eu))) return false;
        }
      }
      return true;
    }
  };

  GUM_TEST(Constructor) {
    std::string                     file = GET_RESSOURCES_PATH("ID/decAsia.xml");
    gum::InfluenceDiagram< double > net;
    gum::BIFXMLIDReader< double >   reader(&net, file);
    reader.proceed();

    gum::ShaferShenoyLIMIDInference< double >* dIDI = nullptr;
    GUM_CHECK_ASSERT_THROWS_NOTHING(dIDI = new gum::ShaferShenoyLIMIDInference< double >(&net));
    GUM_CHECK_ASSERT_THROWS_NOTHING(if (dIDI != nullptr) delete dIDI);
  }

  GUM_TEST(InferenceWithOilWildCater) {
    std::string                     file = GET_RESSOURCES_PATH("ID/OilWildcatter.xml");
    gum::InfluenceDiagram< double > net;
    gum::BIFXMLIDReader< double >   reader(&net, file);
    reader.proceed();

    gum::ShaferShenoyLIMIDInference< double > dIDI(&net);

    GUM_CHECK_ASSERT_THROWS_NOTHING(dIDI.makeInference());

    // the expected utilities are given with 5 digits
    gum::config().push();
    gum::config().set("core", "epsilonStandard", "1e-5");

    CHECK((dIDI.posterior("OilContents"))
          == ((gum::Tensor< double >() << net.variableFromName("OilContents"))
                  .fillWith({0.5, 0.3, 0.2})));
    CHECK((dIDI.posteriorUtility("OilContents"))
          == ((gum::Tensor< double >() << net.variableFromName("OilContents"))
                  .fillWith({-38, 25, 170})));

    CHECK((dIDI.posterior("TestResult"))
          == ((gum::Tensor< double >() << net.variableFromName("TestResult"))
                  .fillWith({0.24, 0.35, 0.41})));
    CHECK((dIDI.posteriorUtility("TestResult"))
          == ((gum::Tensor< double >() << net.variableFromName("TestResult"))
                  .fillWith({77.5, 22.8571, -10})));

    CHECK((dIDI.posterior("Testing"))
          == ((gum::Tensor< double >() << net.variableFromName("Testing")).fillWith({1, 0})));
    CHECK((dIDI.posteriorUtility("Testing"))
          == ((gum::Tensor< double >() << net.variableFromName("Testing")).fillWith({22.5, 20})));

    CHECK(
        (dIDI.posterior("Drilling"))
        == ((gum::Tensor< double >() << net.variableFromName("Drilling")).fillWith({0.59, 0.41})));
    CHECK((dIDI.posteriorUtility("Drilling"))
          == ((gum::Tensor< double >() << net.variableFromName("Drilling"))
                  .fillWith({45.0847, -10})));

    gum::config().pop();

    CHECK((dIDI.meanVar("Cost").first) == doctest::Approx(-10).epsilon(GUM_SMALL_ERROR));
    CHECK((dIDI.meanVar("Cost").second) == doctest::Approx(0).epsilon(GUM_SMALL_ERROR));
    CHECK((dIDI.meanVar("Reward").first) == doctest::Approx(32.5).epsilon(GUM_SMALL_ERROR));
    CHECK((dIDI.meanVar("Reward").second) == doctest::Approx(7648.750).epsilon(GUM_SMALL_ERROR));
  }

  GUM_TEST(RefusedEvidenceIsNotStored) {
    std::string                     file = GET_RESSOURCES_PATH("ID/OilWildcatter.xml");
    gum::InfluenceDiagram< double > net;
    gum::BIFXMLIDReader< double >   reader(&net, file);
    reader.proceed();

    gum::ShaferShenoyLIMIDInference< double > dIDI(&net);
    // no soft evidence on a decision node
    CHECK_THROWS_AS(dIDI.addEvidence("Testing", std::vector< double >{0.5, 0.5}), gum::InvalidNode);
    CHECK(!dIDI.hasEvidence("Testing"));
    CHECK_EQ(dIDI.nbrEvidence(), 0u);
    GUM_CHECK_ASSERT_THROWS_NOTHING(dIDI.addEvidence("Testing", "No"));
    CHECK(dIDI.hasHardEvidence("Testing"));
  }

  GUM_TEST(InferenceWithOilWildCaterWithEvidenceOnDecisionNode) {
    std::string                     file = GET_RESSOURCES_PATH("ID/OilWildcatter.xml");
    gum::InfluenceDiagram< double > net;
    gum::BIFXMLIDReader< double >   reader(&net, file);
    reader.proceed();

    gum::ShaferShenoyLIMIDInference< double > dIDI(&net);

    dIDI.addEvidence("Testing", "No");
    GUM_CHECK_ASSERT_THROWS_NOTHING(dIDI.makeInference());

    GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS(
        dIDI.posterior("OilContents"),
        (gum::Tensor< double >() << net.variableFromName("OilContents")).fillWith({0.5, 0.3, 0.2}));
    GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS(
        dIDI.posteriorUtility("OilContents"),
        (gum::Tensor< double >() << net.variableFromName("OilContents")).fillWith({-70, 50, 200}));

    GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS(
        dIDI.posterior("TestResult"),
        (gum::Tensor< double >() << net.variableFromName("TestResult"))
            .fillWith({0.333333, 0.333333, 0.333333}));
    GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS(
        dIDI.posteriorUtility("TestResult"),
        (gum::Tensor< double >() << net.variableFromName("TestResult")).fillWith({20, 20, 20}));

    GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS(
        dIDI.posterior("Testing"),
        (gum::Tensor< double >() << net.variableFromName("Testing")).fillWith({0, 1}));
    GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS(
        dIDI.posteriorUtility("Testing"),
        (gum::Tensor< double >() << net.variableFromName("Testing")).fillWith({0, 20}));

    GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS(
        dIDI.posterior("Drilling"),
        (gum::Tensor< double >() << net.variableFromName("Drilling")).fillWith({1, 0}));
    GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS(
        dIDI.posteriorUtility("Drilling"),
        (gum::Tensor< double >() << net.variableFromName("Drilling")).fillWith({20, 0}));

    CHECK((dIDI.meanVar("Cost").first) == doctest::Approx(0).epsilon(GUM_SMALL_ERROR));
    CHECK((dIDI.meanVar("Cost").second) == doctest::Approx(0).epsilon(GUM_SMALL_ERROR));
    CHECK((dIDI.meanVar("Reward").first) == doctest::Approx(20).epsilon(GUM_SMALL_ERROR));
    CHECK((dIDI.meanVar("Reward").second) == doctest::Approx(10800).epsilon(GUM_SMALL_ERROR));
    CHECK((dIDI.MEU().first) == doctest::Approx(20).epsilon(GUM_SMALL_ERROR));
    CHECK((dIDI.MEU().second) == doctest::Approx(10800).epsilon(GUM_SMALL_ERROR));
  }

  GUM_TEST(InferenceWithOilWildCaterWithEvidenceOnChanceNode) {
    std::string                     file = GET_RESSOURCES_PATH("ID/OilWildcatter.xml");
    gum::InfluenceDiagram< double > net;
    gum::BIFXMLIDReader< double >   reader(&net, file);
    reader.proceed();

    gum::ShaferShenoyLIMIDInference< double > dIDI(&net);

    dIDI.addEvidence("OilContents", "Wet");
    GUM_CHECK_ASSERT_THROWS_NOTHING(dIDI.makeInference());

    GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS(
        dIDI.posterior("OilContents"),
        (gum::Tensor< double >() << net.variableFromName("OilContents")).fillWith({0.0, 1.0, 0.0}));
    GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS(
        dIDI.posteriorUtility("OilContents"),
        (gum::Tensor< double >() << net.variableFromName("OilContents")).fillWith({0, 50, 0}));

    GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS(
        dIDI.posterior("TestResult"),
        (gum::Tensor< double >() << net.variableFromName("TestResult"))
            .fillWith({0.333333, 0.333333, 0.333333}));
    GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS(
        dIDI.posteriorUtility("TestResult"),
        (gum::Tensor< double >() << net.variableFromName("TestResult")).fillWith({50, 50, 50}));

    GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS(
        dIDI.posterior("Testing"),
        (gum::Tensor< double >() << net.variableFromName("Testing")).fillWith({0, 1}));
    GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS(
        dIDI.posteriorUtility("Testing"),
        (gum::Tensor< double >() << net.variableFromName("Testing")).fillWith({40, 50}));

    GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS(
        dIDI.posterior("Drilling"),
        (gum::Tensor< double >() << net.variableFromName("Drilling")).fillWith({1, 0}));
    GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS(
        dIDI.posteriorUtility("Drilling"),
        (gum::Tensor< double >() << net.variableFromName("Drilling")).fillWith({50, 0}));

    CHECK((dIDI.meanVar("Cost").first) == doctest::Approx(0).epsilon(GUM_SMALL_ERROR));
    CHECK((dIDI.meanVar("Cost").second) == doctest::Approx(0).epsilon(GUM_SMALL_ERROR));
    CHECK((dIDI.meanVar("Reward").first) == doctest::Approx(50).epsilon(GUM_SMALL_ERROR));
    CHECK((dIDI.meanVar("Reward").second) == doctest::Approx(0).epsilon(GUM_SMALL_ERROR));
    CHECK((dIDI.MEU().first) == doctest::Approx(50).epsilon(GUM_SMALL_ERROR));
    CHECK((dIDI.MEU().second) == doctest::Approx(0).epsilon(GUM_SMALL_ERROR));
  }

  GUM_TEST(InferenceWithDecAsia) {
    std::string                     file = GET_RESSOURCES_PATH("ID/decAsia.xml");
    gum::InfluenceDiagram< double > net;
    gum::BIFXMLIDReader< double >   reader(&net, file);
    reader.proceed();
    gum::ShaferShenoyLIMIDInference< double >* dIDI = nullptr;
    GUM_CHECK_ASSERT_THROWS_NOTHING(dIDI = new gum::ShaferShenoyLIMIDInference< double >(&net));

    CHECK_THROWS_AS(dIDI->MEU(), const gum::OperationNotAllowed&);
    CHECK_THROWS_AS(dIDI->optimalDecision(0), const gum::OperationNotAllowed&);

    GUM_CHECK_ASSERT_THROWS_NOTHING(dIDI->makeInference());
    GUM_CHECK_ASSERT_THROWS_NOTHING(dIDI->MEU());
    GUM_CHECK_ASSERT_THROWS_NOTHING(dIDI->optimalDecision(0));
    CHECK_THROWS_AS(dIDI->optimalDecision(2), const gum::InvalidNode&);
    GUM_CHECK_ASSERT_THROWS_NOTHING(dIDI->makeInference());

    delete dIDI;
  }

  GUM_TEST(FromBug) {
    gum::InfluenceDiagram< double > net;

    auto c  = net.add(gum::RangeVariable("c", "chance variable", 2));
    auto c1 = net.add(gum::RangeVariable("c1", "chance variable 1", 2));
    auto d  = net.addDecisionNode(gum::RangeVariable("d", "decision variable", 2));
    auto u  = net.addUtilityNode(gum::RangeVariable("u", "decision variable", 1));

    net.addArc(c, u);
    net.addArc(c, c1);
    net.addArc(d, u);

    net.cpt(c).populate({0.5f, 0.5f});
    net.cpt(c1).populate({1, 0, 0, 1});
    net.utility(u).populate({10, 100, 21, 200});
    {
      gum::ShaferShenoyLIMIDInference< double > inf(&net);
      inf.makeInference();
      GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS(
          inf.optimalDecision(d),
          (gum::Tensor< double >() << net.variable(d)).fillWith({0, 1}));
      CHECK_EQ(inf.MEU().first, 110.5);
    }
    {
      gum::ShaferShenoyLIMIDInference< double > inf(&net);
      gum::Tensor< double >                     evidence;
      evidence.add(net.variableFromName("c"));
      evidence.populate({1, 0});
      gum::List< const gum::Tensor< double >* > l;
      l.insert(&evidence);
      inf.addListOfEvidence(l);
      inf.makeInference();
      GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS(
          inf.optimalDecision(d),
          (gum::Tensor< double >() << net.variable(d)).fillWith({0, 1}));
      CHECK_EQ(inf.MEU().first, 21);
    }
  }

  GUM_TEST(InferenceWithFloat) {
    // the same model as FromBug, with float
    gum::InfluenceDiagram< float > net;

    auto c  = net.add(gum::RangeVariable("c", "chance variable", 2));
    auto c1 = net.add(gum::RangeVariable("c1", "chance variable 1", 2));
    auto d  = net.addDecisionNode(gum::RangeVariable("d", "decision variable", 2));
    auto u  = net.addUtilityNode(gum::RangeVariable("u", "decision variable", 1));

    net.addArc(c, u);
    net.addArc(c, c1);
    net.addArc(d, u);

    net.cpt(c).populate({0.5f, 0.5f});
    net.cpt(c1).populate({1, 0, 0, 1});
    net.utility(u).populate({10, 100, 21, 200});

    gum::ShaferShenoyLIMIDInference< float > inf(&net);
    inf.makeInference();
    const auto         decision = inf.optimalDecision(d);
    gum::Instantiation inst(decision);
    CHECK_EQ(decision[inst], 0.0f);
    inst.inc();
    CHECK_EQ(decision[inst], 1.0f);
    CHECK_EQ(inf.MEU().first, 110.5f);
  }

  GUM_TEST(BugFromNeapolitan1) {
    auto                                      model = buildNeapolitanModel_();
    gum::ShaferShenoyLIMIDInference< double > inf(&model);
    inf.makeInference();
    CHECK((inf.MEU().first) == doctest::Approx(28).epsilon(GUM_SMALL_ERROR));
    // the decisions are totally ordered: no-forgetting is implicit and Buy also knows DoTest
    // (3x3x3 configurations of its parents)
    CHECK_EQ(inf.optimalDecision("Buy").sum(), 27);
  }

  GUM_TEST(BugFromNeapolitan2) {
    auto                                      model = buildNeapolitanModel_();
    gum::ShaferShenoyLIMIDInference< double > inf(&model);

    gum::Tensor< double > eDoTest;
    eDoTest.add(model.variableFromName("DoTest"));
    eDoTest.fillWith({0, 0, 1});   // both

    gum::Tensor< double > eFirstTest;
    eFirstTest.add(model.variableFromName("FirstTest"));
    eFirstTest.fillWith({0, 1, 0});   // positive

    gum::Tensor< double > eSecondTest;
    eSecondTest.add(model.variableFromName("SecondTest"));
    eSecondTest.fillWith({0, 1, 0});   // positive

    gum::List< const gum::Tensor< double >* > l;
    l.insert(&eDoTest);
    l.insert(&eFirstTest);
    l.insert(&eSecondTest);
    inf.addListOfEvidence(l);

    inf.makeInference();
    CHECK((inf.MEU().first) == doctest::Approx(40.6).epsilon(GUM_SMALL_ERROR));
    CHECK_EQ(inf.optimalDecision("Buy").sum(), 27);   // implicit no-forgetting (see above)
  }

  GUM_TEST(NewStructure) {
    {
      auto infdiag = gum::InfluenceDiagram< double >::fastPrototype("*D1->Z->*D2->X->$U");
      auto ieid    = gum::ShaferShenoyLIMIDInference< double >(&infdiag);
      auto res     = ieid.reversePartialOrder();
      CHECK_EQ(res.size(), 2U);
      CHECK_EQ(res[0], gum::NodeSet({infdiag.idFromName("D2")}));
      CHECK_EQ(res[1], gum::NodeSet({infdiag.idFromName("D1")}));
    }
    {
      auto infdiag = gum::InfluenceDiagram< double >::fastPrototype("D1->Z->D2->X->$U");
      auto ieid    = gum::ShaferShenoyLIMIDInference< double >(&infdiag);
      auto res     = ieid.reversePartialOrder();
      CHECK_EQ(res.size(), 0U);
    }

    {
      auto infdiag = gum::InfluenceDiagram< double >::fastPrototype(
          "*D1->Z->*D2->U->*D3->V->*D4<-W<-*D5<-L;"
          "*D3<-M<-*D6->N->*D4<-*D2;X<-*D1->Y->D3;D5->$Q1<-W;"
          "U->$Q2<-D4;N->$Q3;X->$Q4<-D2;Q2<-*D7->Q4");
      auto ieid = gum::ShaferShenoyLIMIDInference< double >(&infdiag);
      auto res  = ieid.reversePartialOrder();
      CHECK_EQ(res.size(), 4U);
      CHECK_EQ(res[0], gum::NodeSet({infdiag.idFromName("D4"), infdiag.idFromName("D7")}));
      CHECK_EQ(res[1], gum::NodeSet({infdiag.idFromName("D3"), infdiag.idFromName("D5")}));
      CHECK_EQ(res[2], gum::NodeSet({infdiag.idFromName("D2"), infdiag.idFromName("D6")}));
      CHECK_EQ(res[3], gum::NodeSet({infdiag.idFromName("D1")}));
    }
  }

  GUM_TEST(Solvability) {
    {
      auto infdiag = gum::InfluenceDiagram< double >::fastPrototype("*D1->Z->*D2->X->$U<-Y");
      auto ieid    = gum::ShaferShenoyLIMIDInference< double >(&infdiag);
      CHECK(ieid.isSolvable());
    }
    {
      auto infdiag = gum::InfluenceDiagram< double >::fastPrototype("*D1->Z->*D2->X->$U<-Y<-*D3");
      auto ieid    = gum::ShaferShenoyLIMIDInference< double >(&infdiag);
      CHECK(!ieid.isSolvable());
    }
    {
      auto infdiag = gum::InfluenceDiagram< double >::fastPrototype("*D1->Z->*D2->X->$U<-Y<-*D3");
      auto ieid    = gum::ShaferShenoyLIMIDInference< double >(&infdiag);
      ieid.addNoForgettingAssumption({"D1", "D3", "D2"});
      CHECK(ieid.isSolvable());
    }
    {
      // D3 is not ordered with D1 and D2 (a LIMID): no implicit no-forgetting. D3 is extremal, but
      // then neither D1 nor D2 is: U depends on D1 through X given the family of D2, and on D2
      // given the family of D1. D1 and D2 are in different levels of the partial order, and the
      // extremality was only checked against the decisions of the same level
      auto infdiag
          = gum::InfluenceDiagram< double >::fastPrototype("*D1->X->$U<-*D2;D1->Y->D2;*D3->$V");
      auto ieid = gum::ShaferShenoyLIMIDInference< double >(&infdiag);
      CHECK(!ieid.isSolvable());
      // not soluble: single policy updating is iterated up to a local maximum
      ieid.makeInference();
      CHECK(isLocalMaximum_(infdiag, foundStrategy_(infdiag, ieid)));
    }
    {
      // the same decisions, totally ordered: no-forgetting is implicit and the diagram is soluble
      auto infdiag = gum::InfluenceDiagram< double >::fastPrototype("*D1->X->$U<-*D2;D1->Y->D2");
      auto ieid    = gum::ShaferShenoyLIMIDInference< double >(&infdiag);
      CHECK(ieid.isSolvable());
      CHECK(!ieid.hasNoForgettingAssumption());
      CHECK(ieid.reducedGraph().existsArc(infdiag.idFromName("D1"), infdiag.idFromName("D2")));
      // without the implicit no-forgetting, D2 does not know D1 and the LIMID is not soluble
      ieid.setImplicitNoForgetting(false);
      CHECK(!ieid.isSolvable());
      CHECK(!ieid.reducedGraph().existsArc(infdiag.idFromName("D1"), infdiag.idFromName("D2")));
    }
  }

  GUM_TEST(NoForgettingAssumption) {
    // From "Evaluating Influence Diagrams using LIMIDs", Nilsson and Lauritzen, UAI 2000
    auto infdiag = gum::InfluenceDiagram< double >::fastPrototype(
        "*D1->$U3<-R1->R2->R3<-*D4->$U4<-R4<-R1<-*D2;"
        "R4->D4<-*D3<-D2<-D1;"
        "D3->$U1<-R2;R3->$U2");
    auto ieid = gum::ShaferShenoyLIMIDInference< double >(&infdiag);

    CHECK(!ieid.hasNoForgettingAssumption());
    const auto revord = ieid.reversePartialOrder();
    auto       dag    = ieid.reducedGraph();
    CHECK(ieid.isSolvable());

    CHECK_EQ(dag.parents(infdiag.idFromName("D1")), infdiag.nodeset({}));
    CHECK_EQ(dag.parents(infdiag.idFromName("D2")), infdiag.nodeset({"D1"}));
    CHECK_EQ(dag.parents(infdiag.idFromName("D3")), infdiag.nodeset({"D2"}));
    // the decisions are totally ordered: no-forgetting is implicit, hence the same reduction as
    // with the explicit order below (Nilsson and Lauritzen 2000)
    CHECK_EQ(dag.parents(infdiag.idFromName("D4")), infdiag.nodeset({"D2", "R4"}));

    CHECK_THROWS_AS(ieid.addNoForgettingAssumption({"D11"}), const gum::NotFound&);
    CHECK_THROWS_AS(ieid.addNoForgettingAssumption({"D4", "D1", "D2", "D3"}),
                    const gum::InvalidDirectedCycle&);
    CHECK_THROWS_AS(ieid.addNoForgettingAssumption({"D1", "D2", "D3"}), const gum::SizeError&);

    GUM_CHECK_ASSERT_THROWS_NOTHING(ieid.addNoForgettingAssumption({"D1", "D2", "D3", "D4"}));
    CHECK(ieid.hasNoForgettingAssumption());

    dag = ieid.reducedGraph();

    CHECK_EQ(dag.parents(infdiag.idFromName("D1")), infdiag.nodeset({}));
    CHECK_EQ(dag.parents(infdiag.idFromName("D2")), infdiag.nodeset({"D1"}));
    CHECK_EQ(dag.parents(infdiag.idFromName("D3")), infdiag.nodeset({"D2"}));
    CHECK_EQ(dag.parents(infdiag.idFromName("D4")), infdiag.nodeset({"D2", "R4"}));


    CHECK_EQ(dag.parents(infdiag.idFromName("R1")), infdiag.nodeset({"D2"}));
    CHECK_EQ(dag.parents(infdiag.idFromName("R2")), infdiag.nodeset({"R1"}));
    CHECK_EQ(dag.parents(infdiag.idFromName("R3")), infdiag.nodeset({"R2", "D4"}));
    CHECK_EQ(dag.parents(infdiag.idFromName("R4")), infdiag.nodeset({"R1"}));

    CHECK_EQ(dag.parents(infdiag.idFromName("U1")), infdiag.nodeset({"D3", "R2"}));
    CHECK_EQ(dag.parents(infdiag.idFromName("U2")), infdiag.nodeset({"R3"}));
    CHECK_EQ(dag.parents(infdiag.idFromName("U3")), infdiag.nodeset({"R1", "D1"}));
    CHECK_EQ(dag.parents(infdiag.idFromName("U4")), infdiag.nodeset({"R4", "D4"}));
  }

  GUM_TEST(NoForgettingAssumption2) {
    // from "LIMIDs of decision problems", Lauritzen and Nilsson, 1999 (report published as
    // "Representing and Solving Decision Problems with Limited Information", Management
    // Science, 2001)
    // p33
    auto limids = gum::InfluenceDiagram< double >::fastPrototype(
        "a->c->e->g->*d4->l->$u4;c<-b->d->f->h->k<-*d3->$u2;$u1<-*d1->d->e->*d2->"
        "i->l;g->i;f->d2;b->d1;h->j->$u3<-k");
    std::vector< std::string > order({"d1", "d2", "d3", "d4"});

    auto       ieid    = gum::ShaferShenoyLIMIDInference< double >(&limids);
    const auto revord1 = ieid.reversePartialOrder();
    CHECK_EQ(revord1.size(), static_cast< gum::Size >(2));
    CHECK_EQ(revord1[0], limids.nodeset({"d4", "d2", "d3"}));
    CHECK_EQ(revord1[1], limids.nodeset({"d1"}));

    CHECK(!ieid.isSolvable());

    ieid.addNoForgettingAssumption(order);
    CHECK(ieid.isSolvable());
    const auto revord2 = ieid.reversePartialOrder();
    CHECK_EQ(revord2.size(), static_cast< gum::Size >(4));
    for (gum::Idx i = 0; i < static_cast< gum::Size >(4); i++) {
      CHECK_EQ(revord2[i].size(), static_cast< gum::Size >(1));
      CHECK_EQ(limids.variable(*(revord2[i].begin())).name(), order[3 - i]);
    }
    auto noForgetting = ieid.reducedLIMID();

    CHECK_EQ(noForgetting.parents("d1"), limids.nodeset({"b"}));
    CHECK_EQ(noForgetting.parents("d2"), limids.nodeset({"e"}));
    CHECK_EQ(noForgetting.parents("d3"), limids.nodeset({"f"}));
    CHECK_EQ(noForgetting.parents("d4"), limids.nodeset({"d2", "g"}));
    // GUM_TRACE_VAR(noForgetting.toDot());
  }

  GUM_TEST(JunctionTree) {
    // From "Evaluating Influence Diagrams using LIMIDs", Nilsson and Lauritzen, UAI 2000
    auto infdiag = gum::InfluenceDiagram< double >::fastPrototype(
        "*D1->$U3<-R1->R2->R3<-*D4->$U4<-R4<-R1<-*D2;"
        "R4->D4<-*D3<-D2<-D1;"
        "D3->$U1<-R2;R3->$U2");
    auto ieid = gum::ShaferShenoyLIMIDInference< double >(&infdiag);

    ieid.addNoForgettingAssumption({"D1", "D2", "D3", "D4"});

    auto jt = ieid.junctionTree();
    CHECK_EQ(jt->size(), static_cast< gum::Size >(5));
    ieid.makeInference();
  }

  GUM_TEST(Pinball) {
    std::string                     file = GET_RESSOURCES_PATH("ID/Pinball.xml");
    gum::InfluenceDiagram< double > net;
    gum::BIFXMLIDReader< double >   reader(&net, file);
    reader.proceed();

    auto ieid = gum::ShaferShenoyLIMIDInference< double >(&net);
    ieid.makeInference();

    CHECK((ieid.posteriorUtility("BusinessDecision"))
          == ((gum::Tensor< double >() << net.variableFromName("BusinessDecision"))
                  .fillWith({181.0879, 276.25, 200})));


    CHECK((ieid.posterior("RentalRate"))
          == ((gum::Tensor< double >() << net.variableFromName("RentalRate"))
                  .fillWith({0.25, 0.75})));

    CHECK((ieid.posterior("RevenueLevel"))
          == ((gum::Tensor< double >() << net.variableFromName("RevenueLevel"))
                  .fillWith({0.185, 0.63, 0.185})));
  }

  GUM_TEST(DavidAndescavage) {
    std::string                     file = GET_RESSOURCES_PATH("ID/testFromDavidAndescavage.xml");
    gum::InfluenceDiagram< double > net;
    gum::BIFXMLIDReader< double >   reader(&net, file);
    reader.proceed();

    auto ieid = gum::ShaferShenoyLIMIDInference< double >(&net);
    CHECK_THROWS_AS(ieid.addEvidence("U", 0), const gum::InvalidNode&);
    CHECK_THROWS_AS(
        ieid.addEvidence(
            (gum::Tensor< double >() << net.variableFromName("DoTest")).fillWith({0.5, 1, 0})),
        const gum::InvalidNode&);
    // the refused evidence is not stored
    CHECK(!ieid.hasEvidence("DoTest"));
    GUM_CHECK_ASSERT_THROWS_NOTHING(ieid.addEvidence("DoTest", "Both"));
    ieid.addEvidence("FirstTest", "Positive");
    ieid.addEvidence("SecondTest", "Positive");
    ieid.makeInference();
    try {
      CHECK((ieid.posterior("DoTest"))
            == ((gum::Tensor< double >() << net.variableFromName("DoTest")).fillWith({0, 0, 1})));
      // are this values correct ?
      CHECK((ieid.MEU().first) == doctest::Approx(-10.600002592).epsilon(GUM_SMALL_ERROR));
      CHECK((ieid.MEU().second) == doctest::Approx(138.2398).epsilon(1e-4));
    } catch (gum::Exception& e) { GUM_SHOWERROR(e) }
  }

  GUM_TEST(BugWithEvidence) {
    auto net = gum::InfluenceDiagram< double >::fastPrototype("c1<-c->$u<-*d");
    net.cpt("c").fillWith({0.5, 0.5});
    net.cpt("c1").fillWith({1, 0, 0, 1});
    net.utility("u").fillWith({10, 100, 21, 200});


    auto ie = gum::ShaferShenoyLIMIDInference< double >(&net);
    ie.makeInference();
    CHECK((ie.optimalDecision("d"))
          == ((gum::Tensor< double >() << net.variableFromName("d")).fillWith({0, 1})));
    CHECK_EQ(ie.MEU().first, 110.5);
    CHECK((ie.posterior("c1"))
          == ((gum::Tensor< double >() << net.variableFromName("c1")).fillWith({0.5, 0.5})));
    GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS(
        ie.posteriorUtility("d"),
        (gum::Tensor< double >() << net.variableFromName("d")).fillWith({55.0, 110.5}));
  }

  GUM_TEST(BugWithEvidence2) {
    auto net = gum::InfluenceDiagram< double >::fastPrototype("c1<-c->$u<-*d");
    net.cpt("c").fillWith({0.5, 0.5});
    net.cpt("c1").fillWith({1, 0, 0, 1});
    net.utility("u").fillWith({10, 100, 21, 200});
    auto ie = gum::ShaferShenoyLIMIDInference< double >(&net);
    ie.addEvidence("c", 1);
    ie.makeInference();
    CHECK((ie.optimalDecision("d"))
          == ((gum::Tensor< double >() << net.variableFromName("d")).fillWith({0, 1})));
    CHECK_EQ(ie.MEU().first, 200);
    CHECK((ie.posterior("c1"))
          == ((gum::Tensor< double >() << net.variableFromName("c1")).fillWith({0, 1})));
    GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS(
        ie.posteriorUtility("d"),
        (gum::Tensor< double >() << net.variableFromName("d")).fillWith({100, 200}));
  }

  GUM_TEST(BugWithEvidence3) {
    auto net = gum::InfluenceDiagram< double >::fastPrototype("c1<-c->$u<-*d");
    net.cpt("c").fillWith({0.5, 0.5});
    net.cpt("c1").fillWith({1, 0, 0, 1});
    net.utility("u").fillWith({10, 100, 21, 200});

    auto ie = gum::ShaferShenoyLIMIDInference< double >(&net);
    ie.addEvidence("d", 1);
    ie.makeInference();

    GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS(
        ie.optimalDecision("d"),
        (gum::Tensor< double >() << net.variableFromName("d")).fillWith({0, 1}));
    CHECK_EQ(ie.MEU().first, 110.5);
    CHECK((ie.posterior("c1"))
          == ((gum::Tensor< double >() << net.variableFromName("c1")).fillWith({0.5, 0.5})));
    GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS(
        ie.posteriorUtility("d"),
        (gum::Tensor< double >() << net.variableFromName("d")).fillWith({0, 110.5}));
  }

  GUM_TEST(BugWithEvidence4) {
    auto net = gum::InfluenceDiagram< double >::fastPrototype("c1<-c->$u<-*d");
    net.cpt("c").fillWith({0.5, 0.5});
    net.cpt("c1").fillWith({1, 0, 0, 1});
    net.utility("u").fillWith({10, 100, 21, 200});

    auto ie = gum::ShaferShenoyLIMIDInference< double >(&net);
    ie.addEvidence("c1", std::vector< double >{0.8, 0.2});
    ie.makeInference();
    CHECK((ie.optimalDecision("d"))
          == ((gum::Tensor< double >() << net.variableFromName("d")).fillWith({0, 1})));
    CHECK_EQ(ie.MEU().first, 56.8);
    CHECK((ie.MEU().second) == doctest::Approx(5126.56).epsilon(GUM_SMALL_ERROR));
    GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS(
        ie.posterior("c"),
        (gum::Tensor< double >() << net.variableFromName("c")).fillWith({0.8, 0.2}));
    GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS(
        ie.posteriorUtility("d"),
        (gum::Tensor< double >() << net.variableFromName("d")).fillWith({28, 56.8}));
  }

  GUM_TEST(InferenceWithClemenFigure4_12) {
    try {
      std::string                     file = GET_RESSOURCES_PATH("ID/ClemenFigure04.12.xml");
      gum::InfluenceDiagram< double > net;
      gum::BIFXMLIDReader< double >   reader(&net, file);
      reader.proceed();

      gum::ShaferShenoyLIMIDInference< double > ie(&net);
      GUM_CHECK_ASSERT_THROWS_NOTHING(ie.makeInference());
      GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS(
          ie.posteriorUtility("Accept2B"),
          (gum::Tensor< double >() << net.variableFromName("Accept2B")).fillWith({2.000, 4.6348}));
      GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS(
          ie.posterior("Court_Decision"),
          (gum::Tensor< double >() << net.variableFromName("Court_Decision"))
              .fillWith({0.2, 0.5, 0.3}));
      GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS(
          ie.posterior("Texaco_Reaction"),
          (gum::Tensor< double >() << net.variableFromName("Texaco_Reaction"))
              .fillWith({0.17, 0.5, 0.33}));
    } catch (gum::Exception& e) { GUM_SHOWERROR(e) }
  }

  GUM_TEST(NegativeUtilityNonRegression) {
    auto fs = gum::InfluenceDiagram< double >::fastPrototype(
        "ActualUtility{U1|U2}->$Utility<-*Options{Opt0|Opt1}");
    fs.cpt("ActualUtility").fillWith(1).normalize();
    fs.utility("Utility").fillWith({-10, -10, -50, -50});

    auto ie = gum::ShaferShenoyLIMIDInference< double >(&fs);
    ie.makeInference();

    GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS(
        ie.optimalDecision("Options"),
        (gum::Tensor< double >() << fs.variableFromName("Options")).fillWith({1, 0}));
  }

  GUM_TEST(UtilityForDeterministicDecision) {
    auto defer = gum::InfluenceDiagram< double >::fastPrototype(
        "*D{D1|D2}->$L<-A{A1|A2}<-H->E{E1|E2|E3}->A;E->L");
    defer.cpt("H").fillWith(1).normalize();   // uniform for H
    defer.cpt("E").fillWith({0.9, 0.09, 0.01, 0.2, 0.09, 0.71});
    defer.cpt("A").fillWith({1, 0, 0, 1, 0.5, 0.5, 0.5, 0.5, 0, 1, 1, 0});
    defer.utility("L").fillWith({0, -0.1, -1, 0, -0.01, 0, -0.01, 0, 0, -1, -0.1, 0});

    auto ie = gum::ShaferShenoyLIMIDInference< double >(&defer);
    ie.makeInference();

    GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS(
        ie.posteriorUtility("D"),
        (gum::Tensor< double >() << defer.variableFromName("D")).fillWith({-0.1014, -0.400}));

    ie.addEvidence("E", "E1");
    ie.makeInference();
    GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS_DELTA(
        ie.posteriorUtility("D"),
        (gum::Tensor< double >() << defer.variableFromName("D")).fillWith({-0.1818, -0.0818}),
        1e-4);

    gum::InfluenceDiagram< double > defer2(defer);
    defer2.addArc("E", "D");
    auto ie2 = gum::ShaferShenoyLIMIDInference< double >(&defer2);
    ie2.addEvidence("E", "E1");
    ie2.makeInference();

    GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS_DELTA(
        ie2.posteriorUtility("D"),
        (gum::Tensor< double >() << defer2.variableFromName("D")).fillWith({-0.1818, -0.0818}),
        1e-4);
  }

  GUM_TEST(OtherNonRegression) {
    auto infdiag
        = gum::InfluenceDiagram< double >::fastPrototype("C1->*D1->C2->$U<-C3<-*D2<-C1->U");
    infdiag.cpt("C1").fillWith({0.6, 0.4});
    infdiag.cpt("C2").fillWith({0.85, 0.15, 0.7, 0.3});
    infdiag.cpt("C3").fillWith({0.45, 0.55, 0.80718672, 0.19281328});
    infdiag.utility("U").fillWith({6.7, 22.6, 28.5, 27, 24, -0.33, 3.67, 33.7});

    auto ie = gum::ShaferShenoyLIMIDInference< double >(&infdiag);
    ie.addNoForgettingAssumption(std::vector< std::string >{"D1", "D2"});
    ie.makeInference();
    auto q  = ie.posterior("U") * ie.posteriorUtility("U");
    auto qq = q * ie.posteriorUtility("U");

    auto m   = q.sum();
    auto m2  = qq.sum();
    auto meu = ie.MEU();
    CHECK((meu.first) == doctest::Approx(m).epsilon(GUM_SMALL_ERROR));
    CHECK((meu.second) == doctest::Approx(m2 - m * m).epsilon(GUM_SMALL_ERROR));
  }

  GUM_TEST(NonRegressionFromMikailo) {
    auto diag   = gum::InfluenceDiagram< double >::fastPrototype("*D->L2->L3->$U");
    auto iediag = gum::ShaferShenoyLIMIDInference< double >(&diag);
    iediag.addEvidence("D", 0);

    // ie.addNoForgettingAssumption(std::vector< std::string >{"D"});
    iediag.makeInference();

    gum::BayesNet< double > bn;
    for (const auto n: diag.nodes())
      if (!diag.isUtilityNode(n)) bn.add(diag.variable(n));
    for (const auto& arc: diag.arcs())
      if (!diag.isUtilityNode(arc.head())) bn.addArc(arc.tail(), arc.head());
    for (const auto n: diag.nodes())
      if (diag.isChanceNode(n)) bn.cpt(n).fillWith(diag.cpt(n));
      else if (diag.isDecisionNode(n)) bn.cpt(n).fillWith(1).normalize();

    auto ie = gum::LazyPropagation< double >(&bn);
    ie.addEvidence("D", 0);
    ie.makeInference();

    GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS(
        iediag.posterior("L2"),
        (gum::Tensor< double >() << diag.variableFromName("L2")).fillWith(ie.posterior("L2")));
    GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS(
        iediag.posterior("L3"),
        (gum::Tensor< double >() << diag.variableFromName("L3")).fillWith(ie.posterior("L3")));
  }

  GUM_TEST(NonRegressionFromMikailo2) {
    std::string                     file = GET_RESSOURCES_PATH("ID/mikailo.bifxml");
    gum::InfluenceDiagram< double > diag;
    gum::BIFXMLIDReader< double >   reader(&diag, file);
    reader.proceed();

    auto iediag = gum::ShaferShenoyLIMIDInference< double >(&diag);
    // best decision : re=0
    iediag.makeInference();

    gum::BayesNet< double > bn;
    for (const auto n: diag.nodes())
      if (!diag.isUtilityNode(n)) bn.add(diag.variable(n));
    for (const auto& arc: diag.arcs())
      if (!diag.isUtilityNode(arc.head())) bn.addArc(arc.tail(), arc.head());
    for (const auto n: diag.nodes())
      if (diag.isChanceNode(n)) bn.cpt(n).fillWith(diag.cpt(n));
      else if (diag.isDecisionNode(n)) bn.cpt(n).fillWith(1).normalize();

    auto ie = gum::LazyPropagation< double >(&bn);
    // best decision : re=0
    ie.addEvidence("re", 0);
    ie.makeInference();

    for (const auto nod: bn.nodes()) {
      const std::string& name = bn.variable(nod).name();
      GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS(
          iediag.posterior(name),
          (gum::Tensor< double >() << diag.variableFromName(name)).fillWith(ie.posterior(name)));
    }
  }

  GUM_TEST(NonRegression_BDatko) {
    // from Learning Bayesian Networks by Richard E. Neapolitan page 264, Chapter 5.
    auto diag = gum::InfluenceDiagram< double >::fastPrototype(
        "Test{positive|negative}->*D{Buy Spiffycar|Do not buy}->$U<-Tran{bad|good};"
        "Tran->Test;$U<-*R{Run test|Buy Spiffycar|Do not buy}->*D");
    diag.cpt("Tran").fillWith({0.2, 0.8});
    diag.cpt("Test").fillWith({0.9, 0.1, 0.3, 0.7});
    diag.utility("U").fillWith(
        {7800, 9800, 10800, 9800, 8000, 8000, 11000, 11000, 10000, 10000, 10000, 10000});


    auto iediag = gum::ShaferShenoyLIMIDInference< double >(&diag);
    iediag.addEvidence("R", "Do not buy");
    iediag.makeInference();

    const auto [m1, v1] = iediag.meanVar("Tran");
    CHECK_EQ(v1, 0.0);
    const auto [m2, v2] = iediag.meanVar("Test");
    CHECK_EQ(v2, 0.0);
    const auto [m3, v3] = iediag.meanVar("U");
    CHECK_EQ(v3, 0.0);
  }

  GUM_TEST(OptimalDecisionKeepsDecisionParents) {
    // Matching game: U = 10 iff D2 == D1. D1 is requisite for D2, so the optimal policy of D2
    // must be a function of D1.
    auto               diag = gum::InfluenceDiagram< double >::fastPrototype("*D1->*D2->$U<-*D1");
    auto&              u    = diag.utility("U");
    const auto&        d1   = diag.variableFromName("D1");
    const auto&        d2   = diag.variableFromName("D2");
    gum::Instantiation I(u);
    for (I.setFirst(); !I.end(); I.inc())
      u.set(I, (I.val(d1) == I.val(d2)) ? 10.0 : 0.0);

    gum::ShaferShenoyLIMIDInference< double > ie(&diag);
    ie.addNoForgettingAssumption(std::vector< std::string >{"D1", "D2"});
    ie.makeInference();

    CHECK_EQ(ie.MEU().first, doctest::Approx(10.0));

    const auto pol = ie.optimalDecision("D2");
    CHECK(pol.contains(d1));
    CHECK(pol.contains(d2));

    // on the reachable configuration of D1, the policy of D2 plays D1
    const auto         pol1 = ie.optimalDecision("D1");
    gum::Instantiation J(pol1);
    J.setFirst();
    while (!J.end() && pol1[J] != 1.0)
      J.inc();
    REQUIRE(!J.end());
    gum::Instantiation K(pol);
    K.chgVal(d1, J.val(d1));
    K.chgVal(d2, J.val(d1));
    CHECK_EQ(pol[K], 1.0);
  }

  GUM_TEST(MEUVarianceOfTheTotalUtility) {
    // the variance of MEU is the one of the sum of the utilities: Var(U1 + U2) includes 2.Cov
    auto fill = [](gum::InfluenceDiagram< double >& diag,
                   const std::string&               uname,
                   const std::string&               cname) {
      const auto&        u = diag.utility(uname);
      const auto&        c = diag.variableFromName(cname);
      gum::Instantiation I(u);
      for (I.setFirst(); !I.end(); I.inc())
        u.set(I, (I.val(c) == 1) ? 10.0 : 0.0);
    };
    {
      // U1 = U2 = 10.C with C a fair coin: Var(U1) = Var(U2) = 25 but Var(U1 + U2) = 100
      auto diag = gum::InfluenceDiagram< double >::fastPrototype("C->*D->$U1<-C;D->$U2<-C");
      diag.cpt("C").fillWith({0.5, 0.5});
      fill(diag, "U1", "C");
      fill(diag, "U2", "C");

      gum::ShaferShenoyLIMIDInference< double > ie(&diag);
      ie.makeInference();
      const auto [mean, var] = ie.MEU();
      CHECK_EQ(mean, doctest::Approx(10.0));
      CHECK_EQ(var, doctest::Approx(100.0));
    }
    {
      // U1 = 10.C1 and U2 = 10.C2 with independent fair coins: Var(U1 + U2) = 25 + 25
      auto diag = gum::InfluenceDiagram< double >::fastPrototype("C1->*D->$U1<-C1;D->$U2<-C2");
      diag.cpt("C1").fillWith({0.5, 0.5});
      diag.cpt("C2").fillWith({0.5, 0.5});
      fill(diag, "U1", "C1");
      fill(diag, "U2", "C2");

      gum::ShaferShenoyLIMIDInference< double > ie(&diag);
      ie.makeInference();
      const auto [mean, var] = ie.MEU();
      CHECK_EQ(mean, doctest::Approx(10.0));
      CHECK_EQ(var, doctest::Approx(50.0));
    }
  }

  GUM_TEST(PigBreedingWithImplicitNoForgetting) {
    // the decisions are totally ordered (d1 -> h2 -> t2 -> d2...): by default, each decision
    // remembers the previous tests and decisions
    auto                                      diag = buildPigBreeding_(4);
    gum::ShaferShenoyLIMIDInference< double > ie(&diag);
    CHECK(ie.implicitNoForgetting());
    CHECK(ie.isSolvable());
    ie.makeInference();
    CHECK_EQ(ie.MEU().first, doctest::Approx(729.225).epsilon(1e-9));
  }

  GUM_TEST(PigBreedingAsLIMID) {
    // without memory the LIMID is not soluble (Lauritzen and Nilsson, 2001): single policy updating
    // is iterated and reaches here the optimum of the LIMID (727 in Lauritzen and Nilsson)
    for (const auto& [n, meu]: std::vector< std::pair< gum::Size, double > >{{4, 726.8121},
                                                                             {5, 702.56347},
                                                                             {6, 685.589429}}) {
      auto                                      diag = buildPigBreeding_(n);
      gum::ShaferShenoyLIMIDInference< double > ie(&diag);
      ie.setImplicitNoForgetting(false);
      CHECK(!ie.implicitNoForgetting());
      CHECK(!ie.isSolvable());
      CHECK(!ie.hasNoForgettingAssumption());
      ie.makeInference();
      CHECK_EQ(ie.MEU().first, doctest::Approx(meu).epsilon(1e-9));

      const auto strategy = foundStrategy_(diag, ie);
      CHECK_EQ(strategyEU_(diag, strategy), doctest::Approx(meu).epsilon(1e-9));
      if (n == 4) {
        CHECK_EQ(bruteForceMEU_(diag), doctest::Approx(meu).epsilon(1e-9));
        // P(treat | test) in the found policy (test: 0 = positive, 1 = negative)
        auto treats = [&diag, &ie](const std::string& d, const std::string& t, gum::Idx test) {
          const auto         policy = ie.optimalDecision(d);
          gum::Instantiation inst(policy);
          inst.chgVal(diag.variableFromName(t), test);
          inst.chgVal(diag.variableFromName(d), 0);
          return policy[inst];
        };
        // d1: never treat; d2, d3: treat if and only if the test is positive
        CHECK_EQ(treats("d1", "t1", 0), 0.0);
        CHECK_EQ(treats("d1", "t1", 1), 0.0);
        for (const auto& [d, t]: {std::pair{"d2", "t2"}, std::pair{"d3", "t3"}}) {
          CHECK_EQ(treats(d, t, 0), 1.0);
          CHECK_EQ(treats(d, t, 1), 0.0);
        }
      }
    }
  }

  GUM_TEST(ExplicitNoForgettingOverridesImplicitNoForgetting) {
    auto diag = buildPigBreeding_(4);
    {
      gum::ShaferShenoyLIMIDInference< double > ie(&diag);
      ie.setImplicitNoForgetting(false);
      ie.addNoForgettingAssumption(std::vector< std::string >{"d1", "d2", "d3"});
      CHECK(ie.isSolvable());
      ie.makeInference();
      CHECK_EQ(ie.MEU().first, doctest::Approx(729.225).epsilon(1e-9));
    }
    {
      gum::ShaferShenoyLIMIDInference< double > ie(&diag);
      ie.addNoForgettingAssumption(std::vector< std::string >{"d1", "d2", "d3"});
      ie.setImplicitNoForgetting(false);
      CHECK(ie.isSolvable());
      ie.makeInference();
      CHECK_EQ(ie.MEU().first, doctest::Approx(729.225).epsilon(1e-9));
    }
    {
      // switching the implicit no-forgetting off and on again restores the influence diagram
      gum::ShaferShenoyLIMIDInference< double > ie(&diag);
      ie.setImplicitNoForgetting(false);
      ie.makeInference();
      CHECK_EQ(ie.MEU().first, doctest::Approx(726.8121).epsilon(1e-9));
      ie.setImplicitNoForgetting(true);
      CHECK(ie.isSolvable());
      ie.makeInference();
      CHECK_EQ(ie.MEU().first, doctest::Approx(729.225).epsilon(1e-9));
    }
  }

  GUM_TEST(ImplicitNoForgettingOffWithExplicitMemory) {
    // the memory arc Testing -> Drilling is in the graph: the diagram stays soluble and its MEU
    // does not change when the implicit no-forgetting is switched off
    std::string                     file = GET_RESSOURCES_PATH("ID/OilWildcatter.xml");
    gum::InfluenceDiagram< double > net;
    gum::BIFXMLIDReader< double >   reader(&net, file);
    reader.proceed();

    gum::ShaferShenoyLIMIDInference< double > withMemory(&net);
    withMemory.makeInference();
    gum::ShaferShenoyLIMIDInference< double > limid(&net);
    limid.setImplicitNoForgetting(false);
    CHECK(limid.isSolvable());
    limid.makeInference();
    CHECK_EQ(limid.MEU().first, doctest::Approx(withMemory.MEU().first).epsilon(1e-9));
  }

  GUM_TEST(NonSolubleLIMIDGivesALocalMaximum) {
    for (int k = 0; k < 10; ++k) {
      // D1 and D2 are not extremal (see Solvability)
      auto infdiag
          = gum::InfluenceDiagram< double >::fastPrototype("*D1->X->$U<-*D2;D1->Y->D2;*D3->$V");
      gum::ShaferShenoyLIMIDInference< double > ie(&infdiag);
      CHECK(!ie.isSolvable());
      ie.makeInference();
      const auto strategy = foundStrategy_(infdiag, ie);
      const auto eu       = strategyEU_(infdiag, strategy);
      CHECK_EQ(ie.MEU().first, doctest::Approx(eu).epsilon(1e-9));
      CHECK(isLocalMaximum_(infdiag, strategy));
      CHECK_LE(eu, bruteForceMEU_(infdiag) + 1e-9);
    }
  }

  GUM_TEST(NonSolubleLIMIDWithFloat) {
    // single policy updating in float ends with the strategy found in double
    const std::string proto = "*D1->X->$U<-*D2;D1->Y->D2;*D3->$V";
    for (int k = 0; k < 10; ++k) {
      auto infdiag = gum::InfluenceDiagram< double >::fastPrototype(proto);
      auto fdiag   = gum::InfluenceDiagram< float >::fastPrototype(proto);
      for (const auto node: infdiag.nodes()) {
        const auto& name = infdiag.variable(node).name();
        if (infdiag.isDecisionNode(node)) continue;
        const auto& src = infdiag.isUtilityNode(node) ? infdiag.utility(name) : infdiag.cpt(name);
        auto&       dst = fdiag.isUtilityNode(name) ? fdiag.utility(name) : fdiag.cpt(name);
        REQUIRE_EQ(dst.nbrDim(), src.nbrDim());
        for (gum::Idx i = 0; i < dst.nbrDim(); ++i)
          REQUIRE_EQ(dst.variable(i).name(), src.variable(i).name());
        gum::Instantiation is(src);
        gum::Instantiation id(dst);
        for (is.setFirst(), id.setFirst(); !is.end(); ++is, ++id)
          dst.set(id, static_cast< float >(src.get(is)));
      }

      gum::ShaferShenoyLIMIDInference< double > ie(&infdiag);
      gum::ShaferShenoyLIMIDInference< float >  fie(&fdiag);
      CHECK(!fie.isSolvable());
      ie.makeInference();
      fie.makeInference();
      CHECK_EQ(fie.MEU().first, doctest::Approx(ie.MEU().first).epsilon(1e-4));
      for (const auto d: {"D1", "D2", "D3"}) {
        const auto         dpol = ie.optimalDecision(d);
        const auto         fpol = fie.optimalDecision(d);
        gum::Instantiation is(dpol);
        gum::Instantiation id(fpol);
        for (is.setFirst(), id.setFirst(); !is.end(); ++is, ++id)
          CHECK_EQ(static_cast< double >(fpol.get(id)), dpol.get(is));
      }
    }
  }

  // the same policies for utilities divided by a power of 2 (exact in floating point numbers)
  template < typename GUM_SCALAR >
  static void checkSmallUtilities_(GUM_SCALAR factor) {
    for (int k = 0; k < 20; ++k) {
      auto infdiag = gum::InfluenceDiagram< GUM_SCALAR >::fastPrototype(
          "*D1->X->$U<-*D2;X->Y->*D3->$V<-D2;Z->D1;Z->D2;Z->$V");
      auto small = infdiag;
      for (const auto node: small.nodes())
        if (small.isUtilityNode(node)) small.utility(node).scale(factor);

      gum::ShaferShenoyLIMIDInference< GUM_SCALAR > ie(&infdiag);
      gum::ShaferShenoyLIMIDInference< GUM_SCALAR > smallIe(&small);
      CHECK(!ie.isSolvable());
      ie.makeInference();
      smallIe.makeInference();
      for (const auto d: {"D1", "D2", "D3"}) {
        const auto         pol      = ie.optimalDecision(d);
        const auto         smallPol = smallIe.optimalDecision(d);
        gum::Instantiation i(pol);
        gum::Instantiation j(smallPol);
        for (i.setFirst(), j.setFirst(); !i.end(); ++i, ++j)
          CHECK_EQ(pol.get(i), smallPol.get(j));
      }
    }
  }

  GUM_TEST(NonSolubleLIMIDWithSmallUtilities) {
    checkSmallUtilities_< double >(std::ldexp(1.0, -40));
    checkSmallUtilities_< float >(std::ldexp(1.0f, -20));
  }

  GUM_TEST(NoDecisionIsSolvable) {
    // a diagram without decision is soluble: its inference is a mere propagation
    auto infdiag = gum::InfluenceDiagram< double >::fastPrototype("X->$U");
    infdiag.cpt("X").fillWith({0.25, 0.75});
    infdiag.utility("U").fillWith({10.0, 2.0});
    gum::ShaferShenoyLIMIDInference< double > ie(&infdiag);
    CHECK(ie.isSolvable());
    ie.makeInference();
    CHECK_EQ(ie.MEU().first, doctest::Approx(0.25 * 10.0 + 0.75 * 2.0));
  }

  GUM_TEST(UnconditionalDecisionsAfterEvidenceChange) {
    // a first soft evidence makes the parents of a decision deterministic (in double: [1, 1e-20]
    // is not a hard evidence, but its normalized max is 1); after a change of this evidence, the
    // results are the ones of a new inference with the second evidence
    const auto check = [](const std::string& proto, const std::string& name) {
      auto infdiag = gum::InfluenceDiagram< double >::fastPrototype(proto);

      gum::ShaferShenoyLIMIDInference< double > ie(&infdiag);
      ie.addEvidence(name, std::vector< double >{1.0, 1e-20});
      ie.makeInference();
      ie.chgEvidence(name, std::vector< double >{0.5, 0.5});
      ie.makeInference();

      gum::ShaferShenoyLIMIDInference< double > fresh(&infdiag);
      fresh.addEvidence(name, std::vector< double >{0.5, 0.5});
      fresh.makeInference();

      for (const auto node: infdiag.nodes()) {
        if (infdiag.isUtilityNode(node)) {
          CHECK_EQ(ie.meanVar(node).first,
                   doctest::Approx(fresh.meanVar(node).first).epsilon(1e-9));
          CHECK_EQ(ie.meanVar(node).second,
                   doctest::Approx(fresh.meanVar(node).second).epsilon(1e-9));
        } else {
          GUM_CHECK_TENSOR_ALMOST_EQUALS(ie.posterior(node), fresh.posterior(node));
          GUM_CHECK_TENSOR_ALMOST_EQUALS(ie.posteriorUtility(node), fresh.posteriorUtility(node));
        }
      }
      CHECK_EQ(ie.MEU().first, doctest::Approx(fresh.MEU().first).epsilon(1e-9));
    };

    for (int k = 0; k < 10; ++k) {
      check("X->*D->$U<-X", "X");                        // soluble
      check("*D1->X->$U<-*D2;D1->Y->D2;*D3->$V", "Y");   // not soluble: single policy updating
    }
  }

  // the summary of the engine: its name, the size of its model, its evidence, its state
  GUM_TEST(Summary) {
    auto diag = gum::InfluenceDiagram< double >::fastPrototype("X->*D->$U<-X");

    gum::ShaferShenoyLIMIDInference< double > ie(&diag);
    CHECK_EQ(ie.engineName(), "ShaferShenoyLIMIDInference");
    CHECK_EQ(ie.toString(),
             "ShaferShenoyLIMIDInference{nodes: 3, evidence: 0, state: outdated structure}");

    ie.addEvidence("X", 0);
    ie.makeInference();
    CHECK_EQ(ie.toString(), "ShaferShenoyLIMIDInference{nodes: 3, evidence: 1, state: done}");
  }
}   // namespace gum_tests
