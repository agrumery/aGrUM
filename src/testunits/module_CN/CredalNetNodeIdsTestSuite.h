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
#include <functional>
#include <string>
#include <vector>

#include <agrum/BN/BayesNet.h>
#include <agrum/CN/credalNet.h>
#include <agrum/CN/inference/CNGL2U.h>
#include <agrum/CN/inference/CNLoopyPropagation.h>
#include <agrum/CN/inference/CNMonteCarloSampling.h>

#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

/**
 * @file
 * @brief Inferences on credal nets whose nodes have not the ids 0..n-1, or without any node
 */

namespace gum_tests {

  struct CredalNetNodeIdsTestSuite {
    using BN  = gum::BayesNet< double >;
    using CN  = gum::credal::CredalNet< double >;
    using MC  = gum::credal::CNMonteCarloSampling< double >;
    using LBP = gum::credal::CNLoopyPropagation< double >;
    using GL  = gum::credal::CNGL2U< double >;

    // the values of a tensor over one variable
    static std::vector< double > valuesOf(const gum::Tensor< double >& t) {
      std::vector< double > res;
      for (gum::Instantiation i(t); !i.end(); ++i)
        res.push_back(t.get(i));
      return res;
    }

    // the structure without the nodes to erase: their ids are holes
    static BN withHoles(const std::string& structure, const std::vector< std::string >& toErase) {
      auto bn = BN::fastPrototype(structure);
      for (const auto& name: toErase)
        bn.erase(name);
      bn.generateCPTs();
      return bn;
    }

    // the same Bayes net, with the ids 0..n-1 in the same order
    static BN renumbered(const BN& bn) {
      BN res;
      for (const auto node: bn.nodes())
        res.add(bn.variable(node));
      for (const auto node: bn.nodes()) {
        const auto& vars = bn.cpt(node).variablesSequence();
        for (gum::Idx i = 1; i < vars.size(); ++i)
          res.addArc(vars[i]->name(), vars[0]->name());
      }
      for (const auto node: bn.nodes()) {
        std::vector< double > values;
        for (gum::Instantiation i(bn.cpt(node)); !i.end(); ++i)
          values.push_back(bn.cpt(node).get(i));
        res.cpt(bn.variable(node).name()).fillWith(values);
      }
      return res;
    }

    static void checkClose(const std::vector< double >& a, const std::vector< double >& b) {
      REQUIRE_EQ(a.size(), b.size());
      for (gum::Idx i = 0; i < a.size(); ++i)
        CHECK_LT(std::fabs(a[i] - b[i]), 1e-9);
    }

    // the same results with the ids of bn and with the ids 0..n-1
    template < typename ENGINE >
    static void checkSameResults(const BN&                             bn,
                                 const std::string&                    observed,
                                 const std::function< void(ENGINE&) >& settings) {
      const auto dense = renumbered(bn);
      REQUIRE_EQ(dense.nodes().bound(), dense.size());
      REQUIRE_NE(bn.nodes().bound(), bn.size());

      const auto                cn      = CN::fromBNWithContamination(bn, 0.1);
      const auto                cnDense = CN::fromBNWithContamination(dense, 0.1);
      ENGINE                    ie(cn);
      ENGINE                    ieDense(cnDense);
      gum::RandomGeneratorGuard randomGuard;   // the seed of the run is given back at the end
      for (auto engine: {&ie, &ieDense}) {
        settings(*engine);
        engine->storeVertices(true);
        engine->addEvidence(observed, 1);
        gum::initRandom(20);
        engine->makeInference();
      }

      for (const auto node: bn.nodes()) {
        const auto& name = bn.variable(node).name();
        CAPTURE(name);
        checkClose(valuesOf(ie.posteriorMin(node)), valuesOf(ieDense.posteriorMin(name)));
        checkClose(valuesOf(ie.posteriorMax(name)), valuesOf(ieDense.posteriorMax(name)));
        CHECK_LT(std::fabs(ie.expectationMin(name) - ieDense.expectationMin(name)), 1e-9);
        CHECK_LT(std::fabs(ie.expectationMax(name) - ieDense.expectationMax(name)), 1e-9);
      }
    }

    static void fixedSampling(MC& mc) {
      mc.disableEpsilon();
      mc.disableMinEpsilonRate();
      mc.disableMaxTime();
      mc.setMaxIter(200);
    }

    // a hole at the beginning, holes in the middle, 2 or 3 states
    static std::vector< BN > nets() {
      return {withHoles("Z->A->B->D;C->D", {"Z"}),
              withHoles("A->Z->B->D;Y->C->D", {"Z", "Y"}),
              withHoles("Z[3]->A[3]->B[3]->D[3];C[2]->D[3]", {"Z"})};
    }
  };

  GUM_TEST(LoopyPropagation) {
    for (const auto& bn: nets())
      for (const auto type: {LBP::InferenceType::nodeToNeighbours,
                             LBP::InferenceType::ordered,
                             LBP::InferenceType::randomOrder})
        checkSameResults< LBP >(bn, "D", [type](LBP& ie) { ie.inferenceType(type); });
  }

  GUM_TEST(GL2U) {
    for (const auto& bn: nets())
      checkSameResults< GL >(bn, "D", [](GL&) {});

    const auto cn = CN::fromBNWithContamination(nets()[2], 0.1);
    GL         ie(cn);
    ie.makeInference();
    const auto a = cn.idFromName("A");
    CHECK_EQ(ie.bitPosterior(a, 1).first.variable(0).name(), "A-b1");
    CHECK_EQ(ie.bitPosterior("C", 0).first.variable(0).name(), "C");
  }

  GUM_TEST(MonteCarlo) {
    NumberOfThreadsGuard threads;
    for (const auto& bn: nets())
      for (const gum::Size nt: {1, 2, 4}) {
        gum::setNumberOfThreads(nt);
        for (const bool storeBNOpt: {false, true})
          checkSameResults< MC >(bn, "D", [&](MC& mc) {
            fixedSampling(mc);
            mc.storeBNOpt(storeBNOpt);
          });
      }
  }

  GUM_TEST(MonteCarloRepetitiveIndependence) {
    const auto bn = withHoles("Z->X_0->X_1->X_2;X_0->Y_0;X_1->Y_1;X_2->Y_2", {"Z"});
    for (const bool storeBNOpt: {false, true})
      checkSameResults< MC >(bn, "Y_2", [storeBNOpt](MC& mc) {
        fixedSampling(mc);
        mc.setRepetitiveIndependence(true);
        mc.storeBNOpt(storeBNOpt);
      });
  }

  // the samples kept with storeBNOpt: a row of the sample per node, whatever the ids
  GUM_TEST(StoredSamples) {
    const auto cn = CN::fromBNWithContamination(withHoles("Z->A->B->D;C->D", {"Z"}), 0.1);
    const gum::credal::VarMod2BNsMap< double > map(cn);
    gum::Idx                                   position = 0;
    for (const auto node: cn.nodes())
      CHECK_EQ(map.position(node), position++);
    CHECK_THROWS_AS(map.position(0), const gum::NotFound&);

    MC mc(cn);
    fixedSampling(mc);
    mc.storeBNOpt(true);
    mc.makeInference();
    auto&      stored = *mc.getVarMod2BNsMap();
    const auto d      = cn.idFromName("D");
    const auto nets   = stored.getFullBNOptsFromKey({d, 0, 0});
    REQUIRE_FALSE(nets.empty());
    REQUIRE_EQ(nets[0].size(), cn.size());
    for (const auto node: cn.nodes())
      CHECK_EQ(nets[0][stored.position(node)].size(), cn.srcCredalSets()[node].size());

    // a bit per row: each node has two vertices
    gum::Size nbrBits = 0;
    for (const auto node: cn.nodes())
      nbrBits += cn.srcCredalSets()[node].size();
    CHECK_EQ(stored.getBNOptsFromKey({d, 0, 0})[0]->size(), nbrBits);
  }

  // the size of the structures depends on the number of nodes, not on their ids
  GUM_TEST(LargeId) {
    BN bn;
    bn.add(gum::RangeVariable("A", "", 0, 1), 100000);
    bn.add(gum::RangeVariable("B", "", 0, 2), 7);
    bn.addArc("A", "B");
    bn.generateCPTs();
    checkSameResults< LBP >(bn, "B", [](LBP&) {});
    checkSameResults< GL >(bn, "B", [](GL&) {});
    checkSameResults< MC >(bn, "B", fixedSampling);
  }

  GUM_TEST(EmptyCredalNet) {
    const CN empty;
    CHECK_THROWS_AS(MC{empty}, const gum::InvalidArgument&);
    CHECK_THROWS_AS(LBP{empty}, const gum::InvalidArgument&);
    CHECK_THROWS_AS(GL{empty}, const gum::InvalidArgument&);

    // emptied after the construction of the engine
    auto cn = CN::fromBNWithContamination(BN::fastPrototype("A->B"), 0.1);
    LBP  ie(cn);
    cn = CN();
    ie.invalidateTensors();
    CHECK_THROWS_AS(ie.makeInference(), const gum::InvalidArgument&);
  }
}   // namespace gum_tests
