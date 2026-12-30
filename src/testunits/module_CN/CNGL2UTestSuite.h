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
#include <map>
#include <string>
#include <vector>

#include <agrum/BN/BayesNet.h>
#include <agrum/CN/credalNet.h>
#include <agrum/CN/inference/CNGL2U.h>

#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

/**
 * @file
 * @brief Tests of GL2U: the examples of A. Antonucci, Y. Sun, C. P. de Campos and M. Zaffalon,
 * "Generalized loopy 2U: a new algorithm for approximate inference in credal networks", 2010
 */

namespace gum_tests {

  struct CNGL2UTestSuite {
    using Vec  = std::vector< double >;
    using Rows = std::vector< std::vector< Vec > >;
    using CN   = gum::credal::CredalNet< double >;
    using GL2U = gum::credal::CNGL2U< double >;

    // the values of a tensor over one variable
    static Vec valuesOf(const gum::Tensor< double >& t) {
      Vec res;
      for (gum::Instantiation i(t); !i.end(); ++i)
        res.push_back(t.get(i));
      return res;
    }

    static Vec distribution(gum::Size n) {
      Vec    p(n);
      double sum = 0;
      for (auto& v: p)
        sum += v = 0.01 + gum::randomProba();
      for (auto& v: p)
        v /= sum;
      return p;
    }

    // a credal net of this structure, with random vertices
    static CN randomNet(const std::string& structure, gum::Size nbrVertices) {
      const auto bn = gum::BayesNet< double >::fastPrototype(structure);
      CN         cn(bn, bn);
      for (const auto node: bn.nodes()) {
        const auto n = bn.variable(node).domainSize();
        Rows       rows(bn.cpt(node).domainSize() / n);
        for (auto& row: rows)
          for (gum::Idx v = 0; v < nbrVertices; ++v)
            row.push_back(distribution(n));
        cn.setAllVertices(node, rows);
      }
      return cn;
    }

    // the network of the figure 1: 2, 4 and 4 states, as many vertices as states
    static CN figure1() {
      const auto bn = gum::BayesNet< double >::fastPrototype("X1[2]->X2[4]->X3[4];X1->X3");
      CN         cn(bn, bn);
      for (const auto node: bn.nodes()) {
        const auto n = bn.variable(node).domainSize();
        Rows       rows(bn.cpt(node).domainSize() / n);
        for (auto& row: rows)
          for (gum::Idx v = 0; v < n; ++v)
            row.push_back(distribution(n));
        cn.setAllVertices(node, rows);
      }
      return cn;
    }

    // the rows of the CPTs of a credal net: each combination of their vertices is a Bayes net,
    // whose joint distribution is given to use
    template < typename USE >
    static void forEachBayesNet(const CN& cn, const USE& use) {
      gum::BayesNet< double >                           bn(cn.srcBN());
      std::vector< std::pair< gum::NodeId, gum::Idx > > rows;
      gum::Size                                         nbr = 1;
      for (const auto node: bn.nodes())
        for (gum::Idx r = 0; r < cn.srcCredalSets()[node].size(); ++r) {
          rows.push_back({node, r});
          nbr *= cn.srcCredalSets()[node][r].size();
        }
      for (gum::Idx k = 0; k < nbr; ++k) {
        gum::Idx                     choice = k;
        std::map< gum::NodeId, Vec > cpts;
        for (const auto& [node, r]: rows) {
          const auto& vertices = cn.srcCredalSets()[node][r];
          const auto& vertex   = vertices[choice % vertices.size()];
          choice /= vertices.size();
          cpts[node].insert(cpts[node].end(), vertex.begin(), vertex.end());
        }
        gum::Tensor< double > joint;
        joint.fillWith(1.0);
        for (const auto& [node, cpt]: cpts) {
          bn.cpt(node).fillWith(cpt);
          joint = joint * bn.cpt(node);
        }
        use(bn, joint);
      }
    }

    // the bounds of P(f = 1), for an event f given by the values of some variables
    static std::pair< double, double > boundsOf(const CN&                                cn,
                                                const std::map< std::string, gum::Idx >& event) {
      double lower = 2, upper = -1;
      forEachBayesNet(cn, [&](const auto& bn, const auto& joint) {
        double sum = 0;
        for (gum::Instantiation i(joint); !i.end(); ++i)
          if (std::ranges::all_of(event, [&](const auto& e) {
                return i.val(bn.variable(e.first)) == e.second;
              }))
            sum += joint.get(i);
        lower = std::min(lower, sum);
        upper = std::max(upper, sum);
      });
      return {lower, upper};
    }
  };

  // section 4.2 and figure 3: X4, X5 and X6 (here X1-c, X2-c and X3-c) have 2, 8 and 32 states
  GUM_TEST(ControlNodesOfTheFigure3) {
    const auto  cn = figure1();
    const GL2U  ie(cn);
    const auto& controlled = ie.controlledCN();
    const auto& bn         = controlled.srcBN();
    CHECK_EQ(controlled.size(), gum::Size(6));
    CHECK_EQ(bn.variable("X1-c").domainSize(), gum::Size(2));
    CHECK_EQ(bn.variable("X2-c").domainSize(), gum::Size(8));
    CHECK_EQ(bn.variable("X3-c").domainSize(), gum::Size(32));

    // the parents of the control node are those of the variable, whose only parent is the control
    CHECK_EQ(bn.sizeArcs(), gum::Size(6));
    for (const auto& [tail, head]:
         std::vector< std::pair< std::string, std::string > >{{"X1-c", "X1"},
                                                              {"X2-c", "X2"},
                                                              {"X3-c", "X3"},
                                                              {"X1", "X2-c"},
                                                              {"X1", "X3-c"},
                                                              {"X2", "X3-c"}})
      CHECK(bn.existsArc(bn.idFromName(tail), bn.idFromName(head)));

    // the variables are precise, their distributions are the vertices of the credal net
    for (const auto node: cn.nodes()) {
      gum::Idx k = 0;
      for (const auto& row: cn.srcCredalSets()[node])
        for (const auto& vertex: row) {
          REQUIRE_EQ(controlled.srcCredalSets()[node][k].size(), gum::Size(1));
          CHECK_EQ(controlled.srcCredalSets()[node][k][0], vertex);
          ++k;
        }
      CHECK_EQ(controlled.srcCredalSets()[node].size(), k);
    }
    // the control nodes are vacuous over the vertices of the row: 0 or 1 for each state
    const auto& rows = controlled.srcCredalSets()[bn.idFromName("X2-c")];
    REQUIRE_EQ(rows.size(), gum::Size(2));
    for (gum::Idx r = 0; r < 2; ++r) {
      REQUIRE_EQ(rows[r].size(), gum::Size(4));
      for (gum::Idx v = 0; v < 4; ++v)
        for (gum::Idx k = 0; k < 8; ++k)
          CHECK_EQ(rows[r][v][k], k == 4 * r + v ? 1.0 : 0.0);
    }
  }

  // section 4.1 and figure 2: log2(d) bits, the parents of a bit are all the bits of the parents of
  // the variable and the lower bits of the variable
  GUM_TEST(BitsOfTheFigure2) {
    const auto  cn = figure1();
    const GL2U  ie(cn);
    const auto  binarized = ie.binarizedCN();
    const auto& bn        = binarized.srcBN();
    // X1, X1-c: 1 bit; X2 and X3: 2 bits; X2-c: 3 bits; X3-c: 5 bits
    CHECK_EQ(bn.size(), gum::Size(14));
    const auto parentsOf = [&bn](const std::string& name) {
      gum::Set< std::string > res;
      for (const auto p: bn.parents(name))
        res.insert(bn.variable(p).name());
      return res;
    };
    CHECK_EQ(parentsOf("X1"), gum::Set< std::string >({"X1-c"}));
    CHECK_EQ(parentsOf("X2-b0"), gum::Set< std::string >({"X2-c-b0", "X2-c-b1", "X2-c-b2"}));
    CHECK_EQ(parentsOf("X2-b1"),
             gum::Set< std::string >({"X2-c-b0", "X2-c-b1", "X2-c-b2", "X2-b0"}));
    CHECK_EQ(parentsOf("X3-c-b2"),
             gum::Set< std::string >({"X1", "X2-b0", "X2-b1", "X3-c-b0", "X3-c-b1"}));
  }

  // equation 13: P(X2^0 = 0 | x1) is proportional to P(x2 = 0 | x1) + P(x2 = 2 | x1), and
  // P(X2^1 = 1 | X2^0 = 0, x1) to P(x2 = 2 | x1), for each vertex
  GUM_TEST(CredalSetsOfTheBits) {
    const auto  cn = figure1();
    const GL2U  ie(cn);
    const auto& binarized = ie.binarizedCN();
    const auto& bit0      = binarized.srcCredalSets()[binarized.idFromName("X2-b0")];
    const auto& bit1      = binarized.srcCredalSets()[binarized.idFromName("X2-b1")];
    gum::Idx    k         = 0;   // the state of the control node
    for (const auto& row: cn.srcCredalSets()[cn.idFromName("X2")])
      for (const auto& p: row) {
        for (const auto& vertex: bit0[k])
          CHECK_EQ(vertex[0], doctest::Approx(p[0] + p[2]));
        // the bits of the control node, then X2-b0 = 0
        const auto& vars = binarized.srcBN().cpt("X2-b1").variablesSequence();
        gum::Idx    r = 0, stride = 1;
        for (gum::Idx i = 1; i < vars.size(); ++i, stride *= 2) {
          const auto& name = vars[i]->name();
          if (name != "X2-b0") r += stride * ((k >> (name.back() - '0')) & 1);
        }
        for (const auto& vertex: bit1[r])
          CHECK_EQ(vertex[1], doctest::Approx(p[2] / (p[0] + p[2])));
        ++k;
      }
  }

  // theorem 1: the credal net and its exact binarization represent the same joint distributions
  // over the variables (the bounds of the probability of each configuration, and of some events)
  GUM_TEST(ExactBinarizationIsEquivalent) {
    for (const std::string structure: {"A[3]", "A[2]->B[3]", "A[4]->B[2]"}) {
      CAPTURE(structure);
      const auto  cn = randomNet(structure, 2);
      const GL2U  ie(cn);
      const auto& bn = cn.srcBN();

      const auto bitsOf = [&](const std::string& name, gum::Idx value) {
        std::map< std::string, gum::Idx > res;
        const auto                        n = bn.variable(name).domainSize();
        if (n == 2) return std::map< std::string, gum::Idx >{{name, value}};
        for (gum::Idx b = 0; b < 2; ++b)
          res[name + "-b" + std::to_string(b)] = (value >> b) & 1;
        return res;
      };
      for (gum::Idx a = 0; a < bn.variable("A").domainSize(); ++a) {
        std::vector< std::map< std::string, gum::Idx > > events{{{"A", a}}};
        if (bn.size() == 2)
          for (gum::Idx b = 0; b < bn.variable("B").domainSize(); ++b) {
            events.push_back({{"B", b}});
            events.push_back({{"A", a}, {"B", b}});
          }
        for (const auto& event: events) {
          std::map< std::string, gum::Idx > bits;
          for (const auto& [name, value]: event)
            bits.merge(bitsOf(name, value));
          const auto exact      = boundsOf(cn, event);
          const auto controlled = boundsOf(ie.controlledCN(), event);
          CHECK_EQ(controlled.first, doctest::Approx(exact.first));
          CHECK_EQ(controlled.second, doctest::Approx(exact.second));
          if (structure == "A[3]") {   // too many vertices for the other ones
            const auto binarized = boundsOf(ie.binarizedCN(), bits);
            CHECK_EQ(binarized.first, doctest::Approx(exact.first));
            CHECK_EQ(binarized.second, doctest::Approx(exact.second));
          }
        }
      }
    }
  }

  // section 5.2: with one bit per state, the queried state being the first, the bounds of a root
  // are exact
  GUM_TEST(ExactOnARoot) {
    for (const std::string structure: {"A[2]", "A[3]", "A[4]", "A[5]"}) {
      CAPTURE(structure);
      const auto cn = randomNet(structure, 2);
      GL2U       ie(cn);
      ie.makeInference();
      const auto [lower, upper] = ie.posteriorBounds("A");
      const auto lo = valuesOf(lower), hi = valuesOf(upper);
      for (gum::Idx k = 0; k < lo.size(); ++k) {
        const auto [low, high] = boundsOf(cn, {{"A", k}});
        CHECK_EQ(lo[k], doctest::Approx(low));
        CHECK_EQ(hi[k], doctest::Approx(high));
      }
    }
  }

  // a vertex for which the lower bits of a control node are impossible is ignored. The bounds are
  // then exact on chains and forks of binary variables, if the vertices of each row are sorted: the
  // first bit of a control node is the rank of the vertex, the same one in all the rows at the
  // optimum (if it changed with the row, the loopy propagation would lose this dependence)
  GUM_TEST(ExactOnBinaryChains) {
    const auto bn = gum::BayesNet< double >::fastPrototype("S->R");
    CN         cn(bn, bn);
    cn.setAllVertices("S", {{{0.8, 0.2}, {0.6, 0.4}}});
    cn.setAllVertices("R", {{{0.9, 0.1}, {0.8, 0.2}}, {{0.5, 0.5}, {0.4, 0.6}}});
    GL2U ie(cn);
    ie.makeInference();
    CHECK_EQ(valuesOf(ie.posteriorMin("R"))[1], doctest::Approx(0.18));   // 0.8 * 0.1 + 0.2 * 0.5
    CHECK_EQ(valuesOf(ie.posteriorMax("R"))[1], doctest::Approx(0.36));   // 0.6 * 0.2 + 0.4 * 0.6

    for (const std::string structure: {"A->B", "A->B->C", "A->B;A->C"}) {
      CAPTURE(structure);
      auto net = randomNet(structure, 2);
      for (const auto node: net.nodes()) {
        auto rows = net.srcCredalSets()[node];
        for (auto& row: rows)
          std::ranges::sort(row);
        net.setAllVertices(node, rows);
      }
      GL2U engine(net);
      engine.makeInference();
      for (const auto node: net.nodes()) {
        const auto& name = net.variable(node).name();
        const auto  lo   = valuesOf(engine.posteriorMin(name)),
                    hi   = valuesOf(engine.posteriorMax(name));
        for (gum::Idx k = 0; k < 2; ++k) {
          const auto [low, high] = boundsOf(net, {{name, k}});
          CHECK_EQ(lo[k], doctest::Approx(low));
          CHECK_EQ(hi[k], doctest::Approx(high));
        }
      }
    }
  }

  // the engine works on its own networks: the same bounds as a loopy propagation on binarizedCN()
  // for the binary variables, and the credal net given to the inference is not changed
  GUM_TEST(NonBinaryCredalNetIsBinarizedByTheEngine) {
    auto bn = gum::BayesNet< double >::fastPrototype("A[3]->B->C");
    bn.cpt("A").fillWith({0.2, 0.3, 0.5});
    bn.cpt("B").fillWith({0.3, 0.7, 0.6, 0.4, 0.8, 0.2});
    bn.cpt("C").fillWith({0.1, 0.9, 0.5, 0.5});
    const auto cnet     = CN::fromBNWithMargin(bn, 0.05);
    const auto vertices = cnet.verticesToString();

    GL2U                                      ie(cnet);
    const auto                                binarized = ie.binarizedCN();
    gum::credal::CNLoopyPropagation< double > expected(binarized);
    ie.addEvidence("C", gum::Idx(1));
    expected.addEvidence("C", gum::Idx(1));
    ie.makeInference();
    expected.makeInference();

    CHECK_EQ(ie.engineName(), "CNGL2U");
    CHECK_GT(ie.nbrIterations(), gum::Size(0));
    CHECK_EQ(&ie.credalNet(), &cnet);
    CHECK_EQ(cnet.verticesToString(), vertices);
    for (const auto* name: {"B", "C"}) {
      CHECK_EQ(ie.posteriorMin(name).toString(), expected.posteriorMin(name).toString());
      CHECK_EQ(ie.posteriorMax(name).toString(), expected.posteriorMax(name).toString());
    }
    for (gum::Idx b = 0; b < 2; ++b) {
      const auto bit = "A-b" + std::to_string(b);
      CHECK_EQ(valuesOf(ie.bitPosterior("A", b).first), valuesOf(expected.posteriorMin(bit)));
      CHECK_EQ(valuesOf(ie.bitPosterior("A", b).second), valuesOf(expected.posteriorMax(bit)));
    }
  }

  // a hard evidence is set on the bits of a variable, which are given by bitPosterior
  GUM_TEST(BitsOfTheBinarizedVariables) {
    const auto bn = gum::BayesNet< double >::fastPrototype("X[3]->Y[2]<-Z[3]");
    CN         cnet(bn, bn);
    GL2U       ie(cnet);
    CHECK_EQ(ie.controlledCN().size(), gum::Size(3));   // precise: no control node
    CHECK_EQ(ie.binarizedCN().size(), gum::Size(5));    // 2 + 1 + 2 bits
    CHECK_THROWS_AS(ie.bitPosterior("X", 0), const gum::OperationNotAllowed&);

    ie.addEvidence("Z", std::vector< double >{0.2, 0.3, 0.5});
    CHECK_THROWS_AS(ie.makeInference(), const gum::OperationNotAllowed&);
    ie.eraseEvidence("Z");
    ie.addEvidence("X", 2);
    ie.storeVertices(true);
    ie.makeInference();

    // X = 2 = bit0 + 2 * bit1
    for (gum::Idx b = 0; b < 2; ++b) {
      const auto [lo, hi] = ie.bitPosterior("X", b);
      CHECK_EQ(lo.variable(0).name(), "X-b" + std::to_string(b));
      CHECK_EQ(valuesOf(lo)[1], doctest::Approx(double((2 >> b) & 1)));
      CHECK_EQ(valuesOf(hi)[1], doctest::Approx(double((2 >> b) & 1)));
    }
    CHECK_EQ(valuesOf(ie.posteriorMin("X")), Vec{0, 0, 1});
    CHECK_EQ(ie.bitPosterior("Y", 0), ie.posteriorBounds("Y"));
    CHECK_THROWS_AS(ie.bitPosterior("X", 2), const gum::OutOfBounds&);
    CHECK_THROWS_AS(ie.bitPosterior("Y", 1), const gum::OutOfBounds&);
    CHECK_THROWS_AS(ie.bitPosterior("X-b0", 0), const gum::NotFound&);
    CHECK_FALSE(ie.posteriorVertices("Y").empty());
    CHECK_THROWS_AS(ie.posteriorVertices("X"), const gum::OperationNotAllowed&);
  }

  GUM_TEST(ExpectationsAndInvalidateTensors) {
    auto cn = randomNet("A[3]->B[2]", 2);
    GL2U ie(cn);
    ie.setVerbosity(true);
    ie.makeInference();
    CHECK_EQ(ie.history().size(), ie.nbrIterations());
    CHECK_NE(ie.stateApproximationScheme(),
             gum::IApproximationSchemeConfiguration::ApproximationSchemeSTATE::Stopped);
    CHECK_LT(ie.expectationMin("A"), ie.expectationMax("A"));
    const auto before = ie.posteriorMin("A").toString();

    cn.setVertices("A", 0, {{0.1, 0.2, 0.7}});
    ie.invalidateTensors();
    CHECK_THROWS_AS(ie.posteriorMin("A"), const gum::OperationNotAllowed&);
    ie.makeInference();
    CHECK_NE(ie.posteriorMin("A").toString(), before);
    CHECK_EQ(ie.expectationMin("A"), doctest::Approx(1.6));
    CHECK_EQ(ie.expectationMax("A"), doctest::Approx(1.6));

    ie.setMaxIter(3);   // a parameter of the scheme changed
    CHECK_THROWS_AS(ie.posteriorMin("A"), const gum::OperationNotAllowed&);
  }

}   // namespace gum_tests
