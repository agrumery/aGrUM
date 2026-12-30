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

#include <string>
#include <vector>

#include <agrum/BN/inference/lazyPropagation.h>
#include <agrum/CN/tools/binarizedNet.h>

#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

/**
 * @file
 * @brief Tests of the binarization of a credal network (used by CNLoopyPropagation)
 */

namespace gum_tests {

  namespace {
    // the values of a tensor over one variable
    std::vector< double > valuesOf(const gum::Tensor< double >& t) {
      std::vector< double > res;
      for (gum::Instantiation i(t); !i.end(); ++i)
        res.push_back(t.get(i));
      return res;
    }
  }   // namespace

  struct BinarizedNetTestSuite {
    public:
    // the Bayes net of the bits of a precise credal net (two identical vertices per row)
    static gum::BayesNet< double > preciseBN(const gum::credal::BinarizedNet< double >& bin) {
      gum::BayesNet< double > res(bin.bn());
      for (const auto& [node, rows]: bin.credalSets()) {
        std::vector< double > values;
        for (const auto& vertices: rows)
          values.insert(values.end(), vertices[0].begin(), vertices[0].end());
        res.cpt(node).fillWith(values);
      }
      return res;
    }
  };

  // the bits and the indicators of each variable
  GUM_TEST(BitsAndIndicators) {
    const auto bn = gum::BayesNet< double >::fastPrototype("X[3]->Y[2]<-Z[5]");
    gum::credal::CredalNet< double >    cn(bn, bn);
    gum::credal::BinarizedNet< double > bin(cn);
    const auto&                         b = bin.bn();
    CHECK_EQ(b.size(), gum::Size(2 + 1 + 3 + 3 + 5));
    CHECK_EQ(bin.bits(cn.idFromName("X")).size(), gum::Size(2));
    CHECK_EQ(b.variable(bin.bits(cn.idFromName("X"))[1]).name(), "X-b1");
    CHECK_EQ(bin.bits(cn.idFromName("Z")).size(), gum::Size(3));
    CHECK_EQ(bin.indicators(cn.idFromName("Z")).size(), gum::Size(5));
    CHECK_EQ(b.variable(bin.indicators(cn.idFromName("X"))[2]).name(), "X-v2");
    CHECK_EQ(bin.bits(cn.idFromName("Y")).size(), gum::Size(1));
    CHECK_EQ(b.variable(bin.bits(cn.idFromName("Y"))[0]).name(), "Y");
    CHECK(bin.indicators(cn.idFromName("Y")).empty());
    CHECK(bin.isIndicator(bin.indicators(cn.idFromName("X"))[0]));
    CHECK_FALSE(bin.isIndicator(bin.bits(cn.idFromName("X"))[0]));
    CHECK_THROWS_AS(bin.bits(gum::NodeId(42)), const gum::NotFound&);
    CHECK_THROWS_AS(bin.indicators(gum::NodeId(42)), const gum::NotFound&);

    // the k-th indicator of a variable with 3 values is 1 iff its 2 bits encode k
    const auto  v1   = bin.indicators(cn.idFromName("X"))[1];
    const auto& rows = bin.credalSets()[v1];
    REQUIRE_EQ(rows.size(), std::size_t(4));
    for (gum::Idx entry = 0; entry < 4; ++entry) {
      CAPTURE(entry);
      REQUIRE_EQ(rows[entry].size(), std::size_t(1));
      CHECK_EQ(rows[entry][0][1], entry == 1 ? 1.0 : 0.0);
    }
  }

  // a precise credal network binarized with parents whose domain size is not a power of 2: the
  // indicators of the binarized Bayes net have the exact posteriors of the variables
  GUM_TEST(ParentConfigurationsAreKept) {
    auto bn = gum::BayesNet< double >::fastPrototype("X[3]->Y[2]<-Z[3];Y->W[3]");
    gum::credal::CredalNet< double >    cn(bn, bn);
    gum::credal::BinarizedNet< double > bin(cn);
    auto                                bits = BinarizedNetTestSuite::preciseBN(bin);

    gum::LazyPropagation< double > exact(&bn);
    exact.makeInference();
    gum::LazyPropagation< double > binary(&bits);
    binary.makeInference();
    CHECK_EQ(valuesOf(binary.posterior("Y"))[1],
             doctest::Approx(valuesOf(exact.posterior("Y"))[1]).epsilon(1e-9));
    for (const std::string name: {"X", "Z", "W"})
      for (gum::Idx k = 0; k < 3; ++k) {
        CAPTURE(name);
        CAPTURE(k);
        CHECK_EQ(valuesOf(binary.posterior(name + "-v" + std::to_string(k)))[1],
                 doctest::Approx(valuesOf(exact.posterior(name))[k]).epsilon(1e-9));
      }
  }

  // each bit has the lowest and the highest probability of its value 1 over the vertices
  GUM_TEST(BitsHaveTheEnvelopeOfTheVertices) {
    const auto                       bn = gum::BayesNet< double >::fastPrototype("A[3]");
    gum::credal::CredalNet< double > cn(bn, bn);
    cn.setVertices("A", 0, {{0.2, 0.3, 0.5}, {0.6, 0.1, 0.3}});
    gum::credal::BinarizedNet< double > bin(cn);
    const auto&                         bits = bin.bits(cn.idFromName("A"));
    // bit 0 is 1 for the value 1: p in {0.3, 0.1}
    const auto& bit0 = bin.credalSets()[bits[0]][0];
    REQUIRE_EQ(bit0.size(), std::size_t(2));
    CHECK_EQ(bit0[0][1], doctest::Approx(0.1));
    CHECK_EQ(bit0[1][1], doctest::Approx(0.3));
  }

  // the binarization is a copy: a later change of the credal net is not seen, a new binarization
  // uses it
  GUM_TEST(BinarizationIsACopy) {
    auto bn = gum::BayesNet< double >::fastPrototype("A[3]->B[2]");
    bn.cpt("A").fillWith({0.2, 0.3, 0.5});
    gum::credal::CredalNet< double >    cn(bn, bn);
    gum::credal::BinarizedNet< double > before(cn);
    const auto                          bit0 = before.bits(cn.idFromName("A"))[0];
    const auto                          old  = before.credalSets()[bit0];
    cn.setVertices("A", 0, {{0, 1, 0}});
    CHECK_EQ(before.credalSets()[bit0], old);
    gum::credal::BinarizedNet< double > after(cn);
    for (const auto& vertex: after.credalSets()[after.bits(cn.idFromName("A"))[0]][0])
      CHECK_EQ(vertex, std::vector< double >{0.0, 1.0});
  }

}   // namespace gum_tests
