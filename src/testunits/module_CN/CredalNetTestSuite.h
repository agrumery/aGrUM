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
#include <cstdlib>   // rand
#include <fstream>
#include <functional>
#include <iostream>
#include <limits>
#include <memory>
#include <numeric>
#include <string>

#include <agrum/base/core/threads/threadExecutor.h>
#include <agrum/base/core/threads/threads.h>
#include <agrum/base/variables/rangeVariable.h>
#include <agrum/BN/inference/lazyPropagation.h>
#include <agrum/BN/io/GUM/GumBNWriter.h>
#include <agrum/CN/credalNet.h>
#include <agrum/CN/inference/CNMonteCarloSampling.h>
#include <agrum/CN/io/GUM/GumCNReader.h>
#include <agrum/CN/io/GUM/GumCNWriter.h>
#include <agrum/CN/polytope/LpInterface.h>

#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

/**
 * @file
 * @brief Mono-threaded version
 * @author Matthieu HOURBRACQ and Pierre-Henri WUILLEMIN(_at_LIP6)
 *
 * TestSuite operations are NOT thread safe (yet ?)
 */

namespace gum_tests {

  struct CredalNetTestSuite {
    public:
    gum::credal::CredalNet< double >* cn;

    void initCNet() {
#ifdef _OPENMP
      gum::threadsOMP::setNumberOfThreads(1);
#endif

      cn = new gum::credal::CredalNet< double >();
    }

    void clearCNet() { delete cn; }

    /// network : A --> C <-- B built manually


  };   // end of class CredalNetTestSuite

  GUM_TEST(CredalNetByLP) {
    initCNet();

    std::vector< gum::NodeId > ids;
    ids.push_back(cn->addVariable("A", 3));   // id 0
    ids.push_back(cn->addVariable("B", 3));   // id 1
    ids.push_back(cn->addVariable("C", 3));   // id 2

    CHECK_EQ(ids[0], 0U);
    CHECK_EQ(ids[1], 1U);
    CHECK_EQ(ids[2], 2U);

    cn->addArc(ids[0], ids[2]);
    cn->addArc(ids[1], ids[2]);

    /// hardcoded lps to check solutions
    std::vector< std::vector< gum::credal::lp::LpInterface< double > > > lps(3);
    std::vector< std::vector< std::vector< std::vector< double > > > >   lps_sols(3);

    lps[0]      = std::vector< gum::credal::lp::LpInterface< double > >(1);   // A lp
    lps_sols[0] = std::vector< std::vector< std::vector< double > > >(1);

    lps[1]      = std::vector< gum::credal::lp::LpInterface< double > >(1);   // B lp
    lps_sols[1] = std::vector< std::vector< std::vector< double > > >(1);

    lps[2]      = std::vector< gum::credal::lp::LpInterface< double > >(9);   // C lps
    lps_sols[2] = std::vector< std::vector< std::vector< double > > >(9);

    /// A - intervals ( not a linear - vacuous mixture, i.e. exists i : max
    /// Pxi +
    /// sum_(j != i) min Pxj != 1 )
    std::vector< gum::credal::lp::LpCol > A = lps[0][0].addCols(3);

    /// gum::credal::LpExpr expr = 0.1 <= A[ 0 ] <= 0.7;
    lps[0][0].addRow(0.1 <= A[0] <= 0.7);
    lps[0][0].addRow(0.1 <= A[1] <= 0.5);
    lps[0][0].addRow(0.1 <= A[2] <= 0.6);
    lps[0][0].addSumIsOne();   // positivity constraints are obviously redundant

    lps_sols[0][0] = {{7. / 10, 1. / 5, 1. / 10},
                      {7. / 10, 1. / 10, 1. / 5},
                      {3. / 10, 1. / 10, 3. / 5},
                      {2. / 5, 1. / 2, 1. / 10},
                      {1. / 10, 1. / 2, 2. / 5},
                      {1. / 10, 3. / 10, 3. / 5}};   // A lp solution

    /// B : x1 = x2, x0 >= x1
    A = lps[1][0].addCols(3);
    lps[1][0].addRow(A[1] <= A[2]);
    lps[1][0].addRow(A[2] <= A[1]);
    lps[1][0].addRow(A[1] <= A[0]);
    lps[1][0].addProba();

    lps_sols[1][0] = {{1. / 3, 1. / 3, 1. / 3}, {1, 0, 0}};   // B lp solution

    /// C
    /// C : ins idx = 0, A:0 B:0
    /// 2 * x0 <= x1, x1 <= x0 + x2
    A = lps[2][0].addCols(3);
    lps[2][0].addRow(2 * A[0] <= A[1]);
    lps[2][0].addRow(A[1] <= A[0] + A[2]);
    lps[2][0].addProba();

    lps_sols[2][0]
        = {{1. / 4, 1. / 2, 1. / 4}, {0, 0, 1}, {0, 1. / 2, 1. / 2}};   // C lp solution A:0 B:0

    /// C : ins idx = 1, A:1 B:0
    /// 2 * x0 + x1 <= x2 written as x0 + x1 <= x2 - x0
    /// x0 + 0.4 <= x2
    A = lps[2][1].addCols(3);
    lps[2][1].addRow(A[0] + A[1] <= A[2] - A[0]);
    lps[2][1].addRow(A[0] + 0.4 <= A[2]);
    lps[2][1].addProba();

    lps_sols[2][1] = {{0, 1. / 2, 1. / 2},
                      {1. / 5, 1. / 5, 3. / 5},
                      {3. / 10, 0, 7. / 10},
                      {0, 0, 1}};   // C lp solution A:1 B:0

    /// C : ins idx = 2, A:2 B:0
    /// 0.5 * x0 + 0.5 * x1 = x2 ( i.e. x0 + x1 = 2 * x2 )
    A = lps[2][2].addCols(3);
    lps[2][2].addRow(0.5 * A[0] + 0.5 * A[1] <= A[2]);
    lps[2][2].addRow(A[2] <= 0.5 * A[0] + 0.5 * A[1]);
    lps[2][2].addProba();

    lps_sols[2][2] = {{2. / 3, 0, 1. / 3}, {0, 2. / 3, 1. / 3}};   // C lp solution A:2 B:0

    /// C : ins idx = 3, A:0 B:1
    /// vacuous
    A = lps[2][3].addCols(3);
    lps[2][3].addProba();

    lps_sols[2][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};   // C lp solution A:0 B:1

    /// C : ins idx = 4, A:1 B:1
    /// x0 <= x1 <= x2
    /// x0 = 2 * x1 ( => x0 = x1 = 0 with above )
    A = lps[2][4].addCols(3);
    lps[2][4].addRow(A[0] <= A[1] <= A[2]);
    lps[2][4].addRow(A[0] <= 2 * A[1]);
    lps[2][4].addRow(2 * A[1] <= A[0]);
    lps[2][4].addProba();

    lps_sols[2][4] = {{0, 0, 1}};   // C lp solution A:1 B:1

    /// C : ins idx = 5, A:2 B:1
    /// at least 2 times x2 than x1 and 2 times x1 than x0
    /// 2 * x1 <= x2
    /// 2 * x0 <= x1
    A = lps[2][5].addCols(3);
    lps[2][5].addRow(2 * A[1] <= A[2]);
    lps[2][5].addRow(2 * A[0] <= A[1]);
    lps[2][5].addProba();

    lps_sols[2][5]
        = {{1. / 7, 2. / 7, 4. / 7}, {0, 1. / 3, 2. / 3}, {0, 0, 1}};   // C lp solution A:2 B:1

    /// C : ins idx = 6, A:0 B:2
    /// x2 - x1 <= x0
    A = lps[2][6].addCols(3);
    lps[2][6].addRow(A[2] - A[1] <= A[0]);
    lps[2][6].addProba();

    lps_sols[2][6] = {{1, 0, 0},
                      {1. / 2, 0, 1. / 2},
                      {0, 1. / 2, 1. / 2},
                      {0, 1, 0}};   // C lp solution A:0 B:2

    /// C : ins idx = 7, A:1 B:2
    /// vacuous
    A = lps[2][7].addCols(3);
    lps[2][7].addProba();

    lps_sols[2][7] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};   // C lp solution A:1 B:2

    /// C : ins idx = 8, A:2 B:2
    /// x2 = 1 / 3 * x0 + 2 / 3 * x1
    A = lps[2][8].addCols(3);
    lps[2][8].addRow(A[2] <= 1. / 3 * A[0] + 2. / 3 * A[1]);
    lps[2][8].addRow(1. / 3 * A[0] + 2. / 3 * A[1] <= A[2]);
    lps[2][8].addProba();

    lps_sols[2][8] = {{3. / 4, 0, 1. / 4}, {0, 3. / 5, 2. / 5}};   // C lp solution A:2 B:2

    /// compute solutions, check bijection
    for (const auto& id: ids) {
      gum::Instantiation ins(cn->cptInstantiation(id));
      ins.setFirst();

      gum::Size entry(0);

      while (!ins.end()) {
        std::vector< std::vector< double > > vertices(lps[id][entry].solve());   // we solve the lp

        gum::Size sols_size = gum::Size(lps_sols[id][entry].size());
        CHECK_EQ(vertices.size(), sols_size);

        std::vector< bool > checked(sols_size, false);

        for (const auto& vertex: vertices) {
          for (gum::Size sol = 0; sol < sols_size; sol++) {
            bool eq = true;

            for (gum::Size i = 0, end = cn->domainSize(id); i < end; i++) {
              if (fabs(vertex[i] - lps_sols[id][entry][sol][i]) > 1e-6) {
                eq = false;
                break;
              }
            }

            if (eq) {
              CHECK(!checked[sol]);
              checked[sol] = true;
              break;
            }
          }
        }

        bool r = true;

        for (const auto b: checked) {
          r = r && b;
        }

        CHECK(r);

        cn->setVertices(id, ins, vertices);

        ins += cn->domainSize(id);   // next instantiation without taking into
        // account the head variable; ins increased by
        // cardinality of head variable
        entry++;
      }
    }

    clearCNet();
  }

// deprecated after 3.5.1: computeBinaryCPTMinMax, hasComputedBinaryCPTMinMax, get_binaryCPT_min/max
#if defined(__GNUC__) || defined(__clang__)
#  pragma GCC diagnostic push
#  pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#elif defined(_MSC_VER)
#  pragma warning(push)
#  pragma warning(disable : 4996)
#endif
  // the bounds of p(X = 1) of a binary credal net; none if a variable is not binary
  GUM_TEST(DeprecatedBinaryBounds) {
    auto bn = gum::BayesNet< double >::fastPrototype("A->B");
    bn.cpt("A").fillWith({0.3, 0.7});
    bn.cpt("B").fillWith({0.5, 0.5, 0.9, 0.1});
    gum::credal::CredalNet< double > cnet(bn, bn);
    cnet.setVertices("A", 0, {{0.3, 0.7}, {0.6, 0.4}});
    CHECK_FALSE(cnet.hasComputedBinaryCPTMinMax());
    cnet.computeBinaryCPTMinMax();
    CHECK(cnet.hasComputedBinaryCPTMinMax());
    const auto a = cnet.idFromName("A"), b = cnet.idFromName("B");
    CHECK_EQ(cnet.get_binaryCPT_min()[a], std::vector< double >{0.4});
    CHECK_EQ(cnet.get_binaryCPT_max()[a], std::vector< double >{0.7});
    CHECK_EQ(cnet.get_binaryCPT_min()[b], (std::vector< double >{0.5, 0.1}));

    const auto                       other = gum::BayesNet< double >::fastPrototype("A[2]->B[3]");
    gum::credal::CredalNet< double > notBinary(other, other);
    notBinary.computeBinaryCPTMinMax();
    CHECK(notBinary.hasComputedBinaryCPTMinMax());
    CHECK(notBinary.get_binaryCPT_min().empty());
    CHECK(notBinary.get_binaryCPT_max().empty());

    // vectors indexed by the ids of the nodes: none if they are not contiguous
    auto holes = gum::BayesNet< double >::fastPrototype("Z->A->B");
    holes.erase("Z");
    holes.generateCPTs();
    gum::credal::CredalNet< double > notContiguous(holes, holes);
    notContiguous.computeBinaryCPTMinMax();
    CHECK(notContiguous.get_binaryCPT_min().empty());
    CHECK(notContiguous.get_binaryCPT_max().empty());
  }
#if defined(__GNUC__) || defined(__clang__)
#  pragma GCC diagnostic pop
#elif defined(_MSC_VER)
#  pragma warning(pop)
#endif


  GUM_TEST(VacuousNodeType) {
    // Binary node with interval [0,1] per modality → full simplex (vacuous).
    // Bug6: _sort_varType_ exited vertex loop after first vertex, misclassifying as Credal.
    gum::BayesNet< double > bn_min, bn_max;
    auto                    a = bn_min.add(gum::RangeVariable("A", "A", 2));
    bn_min.cpt(a).fillWith({0.0, 0.0});
    bn_max.add(gum::RangeVariable("A", "A", 2));
    bn_max.cpt(bn_max.idFromName("A")).fillWith({1.0, 1.0});

    gum::credal::CredalNet< double > cn(bn_min, bn_max);

    auto id = cn.srcBN().idFromName("A");
    CHECK_EQ(cn.nodeType(id), gum::credal::CredalNet< double >::NodeType::Vacuous);
  }

  GUM_TEST(SetIntervalsByName) {
    gum::BayesNet< double > bn;
    bn.add(gum::RangeVariable("A", "A", 2));
    bn.add(gum::RangeVariable("B", "B", 2));
    bn.addArc("A", "B");
    bn.cpt("A").fillWith({0.5, 0.5});
    bn.cpt("B").fillWith({0.5, 0.5, 0.5, 0.5});

    gum::credal::CredalNet< double > by_id(bn, bn);
    gum::credal::CredalNet< double > by_name(bn, bn);
    const auto                       a = bn.idFromName("A");
    const auto                       b = bn.idFromName("B");

    by_id.setAllIntervals(a, {0.1, 0.6}, {0.4, 0.9});
    by_id.setInterval(b, 0, {0.2, 0.7}, {0.3, 0.8});
    by_id.setInterval(b, by_id.cptInstantiation(b), {0.2, 0.7}, {0.3, 0.8});
    by_name.setAllIntervals("A", {0.1, 0.6}, {0.4, 0.9});
    by_name.setInterval("B", 0, {0.2, 0.7}, {0.3, 0.8});
    by_name.setInterval("B", by_name.cptInstantiation(b), {0.2, 0.7}, {0.3, 0.8});

    CHECK_EQ(by_name.srcCredalSets(), by_id.srcCredalSets());

    CHECK_THROWS_AS(by_name.setAllIntervals("Z", {0.1, 0.6}, {0.4, 0.9}), const gum::NotFound&);
  }

  GUM_TEST(BadMinMaxFile) {
    gum::BayesNet< double >  monBNa;
    gum::BIFReader< double > readera(
        &monBNa,
        GET_RESSOURCES_PATH("cn/errorBN_min.bif"));   // not well defined
    REQUIRE_EQ(readera.proceed(), gum::Size(0));

    gum::BayesNet< double >  monBNb;
    gum::BIFReader< double > readerb(
        &monBNb,
        GET_RESSOURCES_PATH("cn/errorBN_max.bif"));   // not well defined
    REQUIRE_EQ(readerb.proceed(), gum::Size(0));

    gum::credal::CredalNet< double > cn(monBNa, monBNb);
    CHECK_THROWS_AS(cn.checkCredalSets(), const gum::CPTError&);
  }

  GUM_TEST(SyntaxErrorInFile) {
    // BIF reader errors used to be ignored (the network repaired by the parser was used)
    const std::string file = GET_RESSOURCES_PATH("outputs/cn_syntax_error.bif");
    {
      std::ofstream out(file);
      out << "network N {}\n"
             "variable A {\n   type discrete[2] {0, 1};\n}\n"
             "variable B\n   type discrete[2] {0, 1};\n}\n"   // '{' missing
             "probability (A) {\n   default 0.4 0.6;\n}\n"
             "probability (B) {\n   default 0.4 0.6;\n}\n";
    }
    CHECK_THROWS_AS(gum::credal::CredalNet< double >(file, file), const gum::FatalError&);
    CHECK_THROWS_AS(gum::credal::CredalNet< double >{file}, const gum::FatalError&);

    const std::string good = GET_RESSOURCES_PATH("cn/2Umin.bif");
    CHECK_NOTHROW(gum::credal::CredalNet< double >(good, GET_RESSOURCES_PATH("cn/2Umax.bif")));
  }

  // the two files may be bif, jgum (text) or bgum (binary) files, the format given by the extension
  GUM_TEST(ReadFormats) {
    const gum::credal::CredalNet< double > cn(GET_RESSOURCES_PATH("cn/2Umin.bif"),
                                              GET_RESSOURCES_PATH("cn/2Umax.bif"));
    auto                                   bmin = cn.minBN();
    auto                                   bmax = cn.maxBN();

    for (const bool binary: {false, true}) {
      const std::string ext  = binary ? ".bgum" : ".JGUM";   // case of the extension ignored
      const std::string fmin = GET_RESSOURCES_PATH("outputs/cn_formats_min") + ext;
      const std::string fmax = GET_RESSOURCES_PATH("outputs/cn_formats_max") + ext;
      gum::GumBNWriter< double >(binary).write(fmin, bmin);
      gum::GumBNWriter< double >(binary).write(fmax, bmax);

      const gum::credal::CredalNet< double > read(fmin, fmax);
      for (const auto node: bmin.nodes()) {
        const auto& name = bmin.variable(node).name();
        CHECK_EQ(read.minBN().cpt(name).toString(), bmin.cpt(name).toString());
        CHECK_EQ(read.maxBN().cpt(name).toString(), bmax.cpt(name).toString());
      }
      // a bif file and a GUM file
      CHECK_NOTHROW(gum::credal::CredalNet< double >(GET_RESSOURCES_PATH("cn/2Umin.bif"), fmax));
    }

    const std::string other = GET_RESSOURCES_PATH("outputs/cn_formats.net");
    { std::ofstream(other) << "net {}\n"; }
    CHECK_THROWS_AS(gum::credal::CredalNet< double >{other}, const gum::InvalidArgument&);
    CHECK_THROWS_AS(gum::credal::CredalNet< double >(GET_RESSOURCES_PATH("cn/2Umin.bif"), other),
                    const gum::InvalidArgument&);

    // a jgum file with errors
    const std::string broken = GET_RESSOURCES_PATH("outputs/cn_broken.jgum");
    { std::ofstream(broken) << "{ not json"; }
    CHECK_THROWS_AS(gum::credal::CredalNet< double >{broken}, const gum::FatalError&);
  }

  // toString is a summary (numbers of nodes, arcs, vertices); verticesToString gives the vertices
  GUM_TEST(Summary) {
    auto bmin = gum::BayesNet< double >::fastPrototype("A->B");
    bmin.cpt("A").fillWith({0.2, 0.6});
    bmin.cpt("B").fillWith({0.5, 0.5, 0.1, 0.9});
    auto bmax = gum::BayesNet< double >(bmin);
    bmax.cpt("A").fillWith({0.4, 0.8});

    // A in [0.2, 0.4] x [0.6, 0.8]: 2 vertices; each row of B: a single vertex
    gum::credal::CredalNet< double > cnet(bmin, bmax);
    CHECK_EQ(cnet.toString(),
             "CredalNet{nodes: 2, arcs: 1, domainSize: 4, vertices: 4 (max 2 per row)}");

    const auto vertices = cnet.verticesToString();
    CHECK_NE(vertices.find("A:"), std::string::npos);
    CHECK_NE(vertices.find("<A:1> : [[0.1 , 0.9]]"), std::string::npos);
  }

  // a copy is deep and outlives its original; a moved-from credal network can still be destroyed
  // or assigned
// deprecated after 3.5.1: computeBinaryCPTMinMax, hasComputedBinaryCPTMinMax, get_binaryCPT_min/max
#if defined(__GNUC__) || defined(__clang__)
#  pragma GCC diagnostic push
#  pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#elif defined(_MSC_VER)
#  pragma warning(push)
#  pragma warning(disable : 4996)
#endif
  GUM_TEST(CopyAndMove) {
    auto bn    = gum::BayesNet< double >::fastPrototype("A[3]->B");
    auto bnmax = gum::BayesNet< double >(bn);
    for (const auto nod: bn.nodes())
      bnmax.cpt(nod).fillWith(bn.cpt(nod)).translate(0.05);

    auto original = std::make_unique< gum::credal::CredalNet< double > >(bn, bnmax);
    original->computeBinaryCPTMinMax();
    const auto expected = original->verticesToString();

    gum::credal::CredalNet< double > copy(*original);
    gum::credal::CredalNet< double > assigned;
    assigned = *original;
    CHECK_NE(&copy.srcBN(), &original->srcBN());
    original.reset();

    for (const auto* cn: {&copy, &assigned}) {
      CHECK_EQ(cn->verticesToString(), expected);
      CHECK_EQ(cn->srcBN().size(), gum::Size(2));
      CHECK(cn->hasComputedBinaryCPTMinMax());
    }

    gum::credal::CredalNet< double > moved(std::move(copy));
    CHECK_EQ(moved.verticesToString(), expected);
    CHECK_EQ(moved.srcBN().size(), gum::Size(2));
    gum::credal::CredalNet< double > moveAssigned;
    moveAssigned = std::move(assigned);
    CHECK_EQ(moveAssigned.verticesToString(), expected);

    copy = moved;   // a moved-from credal network can be assigned again
    CHECK_EQ(copy.verticesToString(), expected);
  }

  // the bounds of the credal set of a CPT row, for each value: (min, max) over its vertices
  static std::vector< std::pair< double, double > >
      rowBounds(const gum::credal::CredalNet< double >& cn, const std::string& name, gum::Idx row) {
    const auto& vertices = cn.srcCredalSets()[cn.idFromName(name)][row];
    std::vector< std::pair< double, double > > res(vertices[0].size(), {1.0, 0.0});
    for (const auto& vertex: vertices)
      for (gum::Idx i = 0; i < vertex.size(); ++i)
        res[i] = {std::min(res[i].first, vertex[i]), std::max(res[i].second, vertex[i])};
    return res;
  }

#if defined(__GNUC__) || defined(__clang__)
#  pragma GCC diagnostic pop
#elif defined(_MSC_VER)
#  pragma warning(pop)
#endif

  // fromBNWithMargin: [max(0, p - delta), min(1, p + delta)] around each probability p
  GUM_TEST(FromBNWithMargin) {
    auto bn = gum::BayesNet< double >::fastPrototype("A[3]->B");
    bn.cpt("A").fillWith({0.2, 0.3, 0.5});
    bn.cpt("B").fillWith({0.0, 1.0, 0.6, 0.4, 0.95, 0.05});

    const auto cn = gum::credal::CredalNet< double >::fromBNWithMargin(bn, 0.1);
    CHECK_EQ(cn.names(), gum::Set< std::string >({"A", "B"}));
    const std::vector< std::pair< double, double > > expectedA{{0.1, 0.3}, {0.2, 0.4}, {0.4, 0.6}};
    const auto                                       boundsA = rowBounds(cn, "A", 0);
    for (gum::Idx i = 0; i < 3; ++i) {
      CHECK_EQ(boundsA[i].first, doctest::Approx(expectedA[i].first));
      CHECK_EQ(boundsA[i].second, doctest::Approx(expectedA[i].second));
    }
    // clipped to [0, 1]
    const auto boundsB0 = rowBounds(cn, "B", 0);
    CHECK_EQ(boundsB0[0].first, doctest::Approx(0.0));
    CHECK_EQ(boundsB0[0].second, doctest::Approx(0.1));
    CHECK_EQ(boundsB0[1].first, doctest::Approx(0.9));
    CHECK_EQ(boundsB0[1].second, doctest::Approx(1.0));

    // the bounds of a posterior contain the posterior of the Bayes net
    gum::credal::CNMonteCarloSampling< double > mc(cn);
    mc.makeInference();
    gum::LazyPropagation< double > exact(&bn);
    exact.makeInference();
    const auto [lo, hi] = mc.posteriorBounds("B");
    gum::Instantiation inst(lo);
    gum::Instantiation instExact(exact.posterior("B"));
    for (inst.setFirst(), instExact.setFirst(); !inst.end(); inst.inc(), instExact.inc()) {
      CHECK_LE(lo.get(inst), exact.posterior("B").get(instExact) + 1e-9);
      CHECK_GE(hi.get(inst), exact.posterior("B").get(instExact) - 1e-9);
    }

    CHECK_THROWS_AS(gum::credal::CredalNet< double >::fromBNWithMargin(bn, -0.1),
                    const gum::InvalidArgument&);
    CHECK_THROWS_AS(gum::credal::CredalNet< double >::fromBNWithMargin(bn, 1.5),
                    const gum::InvalidArgument&);
    CHECK_THROWS_AS(gum::credal::CredalNet< double >::fromBNWithMargin(bn, std::nan("")),
                    const gum::InvalidArgument&);
  }

  // fromBNWithContamination: [(1 - epsilon) p, (1 - epsilon) p + epsilon] around each probability p
  GUM_TEST(FromBNWithContamination) {
    auto bn = gum::BayesNet< double >::fastPrototype("A[3]->B");
    bn.cpt("A").fillWith({0.2, 0.3, 0.5});

    const auto cn      = gum::credal::CredalNet< double >::fromBNWithContamination(bn, 0.1);
    const auto boundsA = rowBounds(cn, "A", 0);
    const std::vector< double > p{0.2, 0.3, 0.5};
    for (gum::Idx i = 0; i < 3; ++i) {
      CHECK_EQ(boundsA[i].first, doctest::Approx(0.9 * p[i]));
      CHECK_EQ(boundsA[i].second, doctest::Approx(0.9 * p[i] + 0.1));
    }
    // epsilon = 0: the Bayes net itself; epsilon = 1: the vacuous credal net
    const auto precise = gum::credal::CredalNet< double >::fromBNWithContamination(bn, 0.0);
    CHECK_EQ(precise.srcCredalSets()[precise.idFromName("A")][0].size(), gum::Size(1));
    const auto vacuous = gum::credal::CredalNet< double >::fromBNWithContamination(bn, 1.0);
    const auto boundsV = rowBounds(vacuous, "A", 0);
    for (const auto& [lo, hi]: boundsV) {
      CHECK_EQ(lo, doctest::Approx(0.0));
      CHECK_EQ(hi, doctest::Approx(1.0));
    }

    CHECK_THROWS_AS(gum::credal::CredalNet< double >::fromBNWithContamination(bn, -0.1),
                    const gum::InvalidArgument&);
    CHECK_THROWS_AS(gum::credal::CredalNet< double >::fromBNWithContamination(bn, 2.0),
                    const gum::InvalidArgument&);
  }

  // the vertices of a credal set, whatever their order (each expected vertex found once)
  static bool sameVertices(const std::vector< std::vector< double > >& vertices,
                           const std::vector< std::vector< double > >& expected) {
    if (vertices.size() != expected.size()) return false;
    std::vector< bool > found(expected.size(), false);
    for (const auto& vertex: vertices) {
      bool match = false;
      for (gum::Size e = 0; e < expected.size() && !match; ++e) {
        if (found[e] || vertex.size() != expected[e].size()) continue;
        bool eq = true;
        for (gum::Size i = 0; i < vertex.size(); ++i)
          if (std::fabs(vertex[i] - expected[e][i]) > 1e-6) eq = false;
        if (eq) found[e] = match = true;
      }
      if (!match) return false;
    }
    return true;
  }

  // the vertices must be distributions: a value outside [0, 1] (or NaN) is refused, nothing changed
  GUM_TEST(VerticesAreDistributions) {
    const auto                       bn = gum::BayesNet< double >::fastPrototype("A->B");
    gum::credal::CredalNet< double > cn(bn, bn);
    const auto                       before = cn.verticesToString();
    const auto                       nan    = std::numeric_limits< double >::quiet_NaN();
    CHECK_THROWS_AS(cn.setVertices("A", 0, {{-0.5, 1.5}}), const gum::CPTError&);
    CHECK_THROWS_AS(cn.setVertices("A", 0, {{nan, 1.0}}), const gum::CPTError&);
    CHECK_THROWS_AS(cn.setAllVertices(cn.idFromName("B"), {{{0.5, 0.5}}, {{1.2, -0.2}}}),
                    const gum::CPTError&);
    CHECK_THROWS_AS(cn.setVertices("A", 0, {{0.5, 0.6}}), const gum::CPTError&);
    CHECK_THROWS_AS(cn.setVertices("A", 0, {}), const gum::SizeError&);
    CHECK_THROWS_AS(cn.setVertices("A", 0, {{1.0}}), const gum::SizeError&);
    CHECK_EQ(cn.verticesToString(), before);
    GUM_CHECK_ASSERT_THROWS_NOTHING(cn.setVertices("A", 0, {{0.0, 1.0}}));
  }

  // the bounds of an interval are brought back into [0, 1] (the same credal set), NaN is refused:
  // a NaN used to make the conversion into fractions loop for ever, an infinite bound gave "no
  // solution"
  GUM_TEST(IntervalsInTheUnitInterval) {
    const auto                       bn  = gum::BayesNet< double >::fastPrototype("A->B");
    const auto                       inf = std::numeric_limits< double >::infinity();
    const auto                       nan = std::numeric_limits< double >::quiet_NaN();
    const auto                       a   = gum::NodeId(0);
    gum::credal::CredalNet< double > cn(bn, bn), expected(bn, bn);
    cn.setInterval("A", 0, {-0.5, 0.2}, {1.5, 0.8});
    expected.setInterval("A", 0, {0.0, 0.2}, {1.0, 0.8});
    CHECK(sameVertices(cn.srcCredalSets()[a][0], expected.srcCredalSets()[a][0]));
    CHECK_EQ(cn.minBN().cpt(a).toString(), expected.minBN().cpt(a).toString());
    CHECK_EQ(cn.maxBN().cpt(a).toString(), expected.maxBN().cpt(a).toString());

    cn.setAllIntervals("A", {-inf, -inf}, {inf, inf});   // vacuous
    CHECK(sameVertices(cn.srcCredalSets()[a][0], {{1.0, 0.0}, {0.0, 1.0}}));

    const auto before = cn.verticesToString();
    CHECK_THROWS_AS(cn.setInterval("A", 0, {nan, 0.2}, {0.9, 0.8}), const gum::InvalidArgument&);
    CHECK_THROWS_AS(cn.setAllIntervals("A", {0.1, 0.1}, {nan, 0.9}), const gum::InvalidArgument&);
    CHECK_EQ(cn.verticesToString(), before);

    // the bounds given to the constructor: their vertices are computed when needed
    auto bnmin(bn), bnmax(bn);
    bnmin.cpt("A").fillWith({-0.5, 0.2});
    bnmax.cpt("A").fillWith({1.5, 0.8});
    gum::credal::CredalNet< double > given(bnmin, bnmax);
    CHECK_NOTHROW(given.checkCredalSets());
    CHECK(sameVertices(given.srcCredalSets()[a][0], expected.srcCredalSets()[a][0]));
    bnmax.cpt("A").fillWith({nan, 0.8});
    gum::credal::CredalNet< double > withNaN(bnmin, bnmax);
    CHECK_THROWS_AS(withNaN.checkCredalSets(), const gum::InvalidArgument&);
  }

  GUM_TEST(LinearConstraintsAreFinite) {
    const auto                       bn = gum::BayesNet< double >::fastPrototype("A[3]");
    gum::credal::CredalNet< double > cn(bn, bn);
    const auto                       a   = cn.idFromName("A");
    const auto                       inf = std::numeric_limits< double >::infinity();
    const auto                       nan = std::numeric_limits< double >::quiet_NaN();
    CHECK_THROWS_AS(cn.setLinearConstraints(a, 0, {{1, 0, 0}}, {inf}), const gum::InvalidArgument&);
    CHECK_THROWS_AS(cn.setLinearConstraints(a, 0, {{nan, 0, 0}}, {0.5}),
                    const gum::InvalidArgument&);
    CHECK_THROWS_AS(cn.setLinearConstraints(a, 0, {}, {}, {{1, 1, 0}}, {-inf}),
                    const gum::InvalidArgument&);
    GUM_CHECK_ASSERT_THROWS_NOTHING(cn.setLinearConstraints(a, 0, {{1, 0, 0}}, {0.5}));
  }

  // contaminate and learnImpreciseDirichletModel check everything before changing the bounds
  GUM_TEST(ContaminationChecksBeforeChanging) {
    auto bn = gum::BayesNet< double >::fastPrototype("A->B");
    bn.cpt("A").fillWith({0.3, 0.7});
    bn.cpt("B").fillWith({0.5, 0.5, 0.9, 0.3});   // the second row does not sum to one
    gum::credal::CredalNet< double > cn(bn, bn);
    const auto                       minA = cn.minBN().cpt("A").toString();
    const auto                       maxA = cn.maxBN().cpt("A").toString();
    for (const double beta: {-1.0, 2.0, std::numeric_limits< double >::quiet_NaN()}) {
      CAPTURE(beta);
      CHECK_THROWS_AS(cn.contaminate(beta, false), const gum::InvalidArgument&);
    }
    CHECK_THROWS_AS(cn.contaminate(0.5, false), const gum::CPTError&);
    CHECK_EQ(cn.minBN().cpt("A").toString(), minA);
    CHECK_EQ(cn.maxBN().cpt("A").toString(), maxA);

    // counts: no count in the second row of B
    auto counts = gum::BayesNet< double >::fastPrototype("A->B");
    counts.cpt("A").fillWith({3, 7});
    counts.cpt("B").fillWith({2, 8, 0, 0});
    gum::credal::CredalNet< double > idm(counts, counts);
    const auto                       minIdm = idm.minBN().toString();
    CHECK_THROWS_AS(idm.learnImpreciseDirichletModel(0), const gum::InvalidArgument&);
    CHECK_THROWS_AS(idm.learnImpreciseDirichletModel(1, true), const gum::InvalidArgument&);
    CHECK_EQ(idm.minBN().cpt("A").toString(), counts.cpt("A").toString());
    GUM_CHECK_ASSERT_THROWS_NOTHING(idm.learnImpreciseDirichletModel(1));
    CHECK_NOTHROW(idm.checkCredalSets());
    CHECK_FALSE(minIdm.empty());
  }

  // the vertices of the set { (1 - w) * p + w * q, for any distribution q }
  static std::vector< std::vector< double > > linearVacuous(const std::vector< double >& p,
                                                            double                       w) {
    std::vector< std::vector< double > > vertices;
    for (gum::Size k = 0; k < p.size(); ++k) {
      vertices.push_back(p);
      for (auto& x: vertices.back())
        x *= 1 - w;
      vertices.back()[k] += w;
    }
    return vertices;
  }

  // p becomes (1 - epsilon) p + epsilon q, with epsilon = beta^ln(N + 1) for N cases
  GUM_TEST(VerticesOfContaminate) {
    auto bn = gum::BayesNet< double >::fastPrototype("A[3]->B[2]");
    bn.cpt("A").fillWith({0.3, 0.0, 0.7});
    bn.cpt("B").fillWith({0.2, 0.8, 0.5, 0.5, 0.9, 0.1});
    auto counts = bn;   // number of cases for each configuration of the parents
    counts.cpt("A").fillWith({20, 20, 20});
    counts.cpt("B").fillWith({4, 4, 0, 0, 16, 16});
    const auto a = bn.idFromName("A");
    const auto b = bn.idFromName("B");

    gum::credal::CredalNet< double > cn(bn, counts);
    cn.contaminate(0.1, false);
    const auto epsilon = [](double n) { return std::pow(0.1, std::log(n + 1)); };
    CHECK(sameVertices(cn.srcCredalSets()[a][0], linearVacuous({0.3, 0.0, 0.7}, epsilon(20))));
    CHECK(sameVertices(cn.srcCredalSets()[b][0], linearVacuous({0.2, 0.8}, epsilon(4))));
    CHECK(sameVertices(cn.srcCredalSets()[b][1], {{1, 0}, {0, 1}}));   // no case: vacuous
    CHECK(sameVertices(cn.srcCredalSets()[b][2], linearVacuous({0.9, 0.1}, epsilon(16))));
    CHECK_EQ(cn.perturbationMin(), doctest::Approx(epsilon(20)));
    CHECK_EQ(cn.perturbationMax(), doctest::Approx(1.0));
    CHECK_EQ(cn.perturbationMean(),
             doctest::Approx((epsilon(20) + epsilon(4) + 1 + epsilon(16)) / 4));

    // keepZeroes: a null probability remains null
    gum::credal::CredalNet< double > zeroes(bn, counts);
    zeroes.contaminate(0.1, false, true);
    const double eps = epsilon(20);
    CHECK(sameVertices(zeroes.srcCredalSets()[a][0],
                       {{0.3 * (1 - eps) + eps, 0, 0.7 * (1 - eps)},
                        {0.3 * (1 - eps), 0, 0.7 * (1 - eps) + eps}}));

    // beta = 0: precise, beta = 1: vacuous
    gum::credal::CredalNet< double > precise(bn, counts);
    precise.contaminate(0, false);
    CHECK(sameVertices(precise.srcCredalSets()[a][0], {{0.3, 0.0, 0.7}}));
    CHECK(sameVertices(precise.srcCredalSets()[b][1], {{0.5, 0.5}}));
    gum::credal::CredalNet< double > vacuous(bn, counts);
    vacuous.contaminate(1, false);
    CHECK(sameVertices(vacuous.srcCredalSets()[a][0], {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}}));
    CHECK(sameVertices(vacuous.srcCredalSets()[b][0], {{1, 0}, {0, 1}}));
  }

  // counts n of sum N: the vertices are (n + s e_k) / (N + s)
  GUM_TEST(VerticesOfTheImpreciseDirichletModel) {
    auto counts = gum::BayesNet< double >::fastPrototype("A[3]->B[2]");
    counts.cpt("A").fillWith({3, 0, 7});
    counts.cpt("B").fillWith({2, 8, 5, 5, 0, 4});
    const auto a = counts.idFromName("A");
    const auto b = counts.idFromName("B");

    gum::credal::CredalNet< double > cn(counts, counts);
    cn.learnImpreciseDirichletModel(2);
    CHECK(
        sameVertices(cn.srcCredalSets()[a][0],
                     {{5. / 12, 0, 7. / 12}, {3. / 12, 2. / 12, 7. / 12}, {3. / 12, 0, 9. / 12}}));
    CHECK(sameVertices(cn.srcCredalSets()[b][0], {{4. / 12, 8. / 12}, {2. / 12, 10. / 12}}));
    CHECK(sameVertices(cn.srcCredalSets()[b][1], {{7. / 12, 5. / 12}, {5. / 12, 7. / 12}}));
    CHECK(sameVertices(cn.srcCredalSets()[b][2], {{2. / 6, 4. / 6}, {0, 1}}));

    // keepZeroes: a value never observed remains impossible
    gum::credal::CredalNet< double > zeroes(counts, counts);
    zeroes.learnImpreciseDirichletModel(2, true);
    CHECK(
        sameVertices(zeroes.srcCredalSets()[a][0], {{5. / 12, 0, 7. / 12}, {3. / 12, 0, 9. / 12}}));
    CHECK(sameVertices(zeroes.srcCredalSets()[b][2], {{0, 1}}));

    // s = 0: the frequencies
    gum::credal::CredalNet< double > precise(counts, counts);
    precise.learnImpreciseDirichletModel(0);
    CHECK(sameVertices(precise.srcCredalSets()[a][0], {{0.3, 0, 0.7}}));
    CHECK(sameVertices(precise.srcCredalSets()[b][0], {{0.2, 0.8}}));
  }

  // the credal set of a CPT row given by linear constraints A x <= b, Aeq x = beq on its
  // probabilities (the polytopes of CredalNetByLP)
  GUM_TEST(SetLinearConstraints) {
    gum::credal::CredalNet< double > cn;
    const auto                       a = cn.addVariable("A", 3);
    const auto                       c = cn.addVariable("C", 3);
    cn.addArc(a, c);

    // intervals: 0.1 <= x0 <= 0.7, 0.1 <= x1 <= 0.5, 0.1 <= x2 <= 0.6
    cn.setLinearConstraints(a,
                            0,
                            {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}},
                            {0.7, -0.1, 0.5, -0.1, 0.6, -0.1});
    CHECK(sameVertices(cn.srcCredalSets()[a][0],
                       {{0.7, 0.2, 0.1},
                        {0.7, 0.1, 0.2},
                        {0.3, 0.1, 0.6},
                        {0.4, 0.5, 0.1},
                        {0.1, 0.5, 0.4},
                        {0.1, 0.3, 0.6}}));

    // given A=0: 2 x0 <= x1, x1 <= x0 + x2
    cn.setLinearConstraints(c, 0, {{2, -1, 0}, {-1, 1, -1}}, {0, 0});
    CHECK(sameVertices(cn.srcCredalSets()[c][0], {{0.25, 0.5, 0.25}, {0, 0, 1}, {0, 0.5, 0.5}}));

    // given A=1 (an instantiation), by the name: the equality x0 + x1 = 2 x2
    gum::Instantiation ins(cn.cptInstantiation(c));
    ins.chgVal(cn.srcBN().variable(a), 1);
    cn.setLinearConstraints("C", ins, {}, {}, {{1, 1, -2}}, {0});
    CHECK(sameVertices(cn.srcCredalSets()[c][1], {{2. / 3, 0, 1. / 3}, {0, 2. / 3, 1. / 3}}));

    // given A=2: no constraint, the vacuous credal set; a row of zeros is always true here
    cn.setLinearConstraints("C", 2, {{0, 0, 0}}, {1});
    CHECK(sameVertices(cn.srcCredalSets()[c][2], {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}}));

    // already set: replaced (P(c0) >= 0.5, given as -x0 <= -0.5)
    cn.setLinearConstraints(c, 0, {{-1, 0, 0}}, {-0.5});
    CHECK(sameVertices(cn.srcCredalSets()[c][0], {{1, 0, 0}, {0.5, 0.5, 0}, {0.5, 0, 0.5}}));
    gum::Instantiation first(cn.minBN().cpt(c));   // C=0 given A=0
    first.setFirst();
    CHECK_EQ(cn.minBN().cpt(c)[first], doctest::Approx(0.5));
    // sizes
    CHECK_THROWS_AS(cn.setLinearConstraints(c, 0, {{1, 0, 0}}, {}), const gum::InvalidArgument&);
    CHECK_THROWS_AS(cn.setLinearConstraints(c, 0, {}, {}, {{1, 0}}, {0.5}),
                    const gum::InvalidArgument&);
    // no solution: x0 >= 0.6 and x1 >= 0.6; a row of zeros never true
    CHECK_THROWS_AS(cn.setLinearConstraints(c, 0, {{-1, 0, 0}, {0, -1, 0}}, {-0.6, -0.6}),
                    const gum::InvalidArgument&);
    CHECK_THROWS_AS(cn.setLinearConstraints(c, 0, {{0, 0, 0}}, {-1}), const gum::InvalidArgument&);
    CHECK_THROWS_AS(cn.setLinearConstraints(c, 0, {}, {}, {{0, 0, 0}}, {1}),
                    const gum::InvalidArgument&);
    // unknown name
    CHECK_THROWS_AS(cn.setLinearConstraints("Z", 0, {}, {}), const gum::NotFound&);
  }

  // intervals or constraints with no solution: InvalidArgument, and lrs can still be used after
  // (it used to stay in a failed state: every later computation of vertices failed)
  GUM_TEST(CredalSetWithoutSolution) {
    const auto intervalsOfX = [](const std::vector< double >& lower) {
      gum::credal::CredalNet< double > cn;
      const auto                       x = cn.addVariable("X", 3);
      cn.setInterval(x, 0, lower, {1, 1, 1});
      return cn.srcCredalSets()[x][0].size();
    };
    CHECK_THROWS_AS(intervalsOfX({0.6, 0.6, 0}), const gum::InvalidArgument&);
    CHECK_EQ(intervalsOfX({0.1, 0.1, 0.1}), 3U);

    gum::credal::CredalNet< double > cn;
    const auto                       x = cn.addVariable("X", 3);
    CHECK_THROWS_AS(cn.setLinearConstraints(x, 0, {{-1, 0, 0}, {0, -1, 0}}, {-0.6, -0.6}),
                    const gum::InvalidArgument&);
    cn.setLinearConstraints(x, 0, {{2, -1, 0}, {-1, 1, -1}}, {0, 0});
    CHECK(sameVertices(cn.srcCredalSets()[x][0], {{0.25, 0.5, 0.25}, {0, 0, 1}, {0, 0.5, 0.5}}));
  }

  // lower bounds summing to one: the credal set is this single distribution (lrs used to find no
  // solution for one network out of two, the bounds being rounded to fractions)
  GUM_TEST(IntervalsWithLowerBoundsSummingToOne) {
    const std::vector< std::vector< double > > lowers{
        {0.8676498067379077, 0.06960502830341486, 0.06274516495867744},
        {0.7627803886548441, 0.0492128653395717, 0.1880067460055842},
        {0.4047144087018606, 0.40305686948012664, 0.19222872181801276}};
    for (const auto& lower: lowers) {
      gum::credal::CredalNet< double > cn;
      const auto                       x = cn.addVariable("X", 3);
      cn.setInterval(x, 0, lower, {lower[0] + 0.05, lower[1] + 0.05, lower[2] + 0.05});
      CHECK(sameVertices(cn.srcCredalSets()[x][0], {lower}));
    }
  }

  // a contamination (1 - eps) p + eps q has exactly one vertex per state; from 8 states, some
  // vertices used to have negative values or values greater than 1 (integer overflow)
  GUM_TEST(IntervalsOfVariablesWithManyStates) {
    const double eps = 0.02;
    for (const gum::Size n: {2, 4, 6, 8, 10, 12, 30}) {
      std::vector< double > p(n);
      double                sum = 0;
      for (gum::Idx i = 0; i < n; ++i)
        sum += p[i] = 1.0 + std::fabs(std::sin(double(3 * i + n)));
      std::vector< double > lower, upper;
      for (const auto value: p) {
        lower.push_back((1 - eps) * value / sum);
        upper.push_back(lower.back() + eps);
      }
      std::vector< std::vector< double > > expected(n, lower);
      for (gum::Idx i = 0; i < n; ++i)
        expected[i][i] = upper[i];

      gum::credal::CredalNet< double > cn;
      const auto                       x = cn.addVariable("X", n);
      cn.setInterval(x, 0, lower, upper);
      CHECK_EQ(cn.srcCredalSets()[x][0].size(), n);
      CHECK(sameVertices(cn.srcCredalSets()[x][0], expected));
    }
  }

  // the vertices of any intervals are those of lrs (which gives some of them several times)
  GUM_TEST(VerticesOfIntervalsAgainstLrs) {
    const auto contains = [](const auto& vertices, const auto& v) {
      return std::ranges::any_of(vertices, [&v](const auto& w) {
        return std::ranges::equal(v, w, [](double a, double b) { return std::fabs(a - b) < 1e-5; });
      });
    };
    for (const gum::Size n: {2, 3, 5, 8})
      for (int k = 0; k < 5; ++k) {
        std::vector< double > lower, upper;
        for (gum::Idx i = 0; i < n; ++i) {
          lower.push_back(0.8 * std::fabs(std::sin(double(7 * i + 3 * k + n))) / double(n));
          upper.push_back(lower.back() + 0.1 + std::fabs(std::cos(double(5 * i + k))) / 2);
        }
        if (std::accumulate(upper.begin(), upper.end(), 0.0) <= 1) continue;
        gum::credal::CredalNet< double > cn;
        const auto                       x = cn.addVariable("X", n);
        cn.setInterval(x, 0, lower, upper);
        const auto vertices = cn.srcCredalSets()[x][0];

        gum::credal::LRSWrapper< double > lrs;
        lrs.setUpH(n);
        for (gum::Idx i = 0; i < n; ++i)
          lrs.fillH(lower[i], std::min(upper[i], 1.0), i);
        lrs.H2V();
        for (const auto& v: vertices)
          CHECK(contains(lrs.getOutput(), v));
        for (const auto& v: lrs.getOutput())
          CHECK(contains(vertices, v));
      }
  }

  // the values of the row of a CPT of bn for x, given the value parentVal of its parent (if any)
  static std::vector< double > cptRow(const gum::BayesNet< double >& bn,
                                      const std::string&             x,
                                      const std::string&             parent    = "",
                                      gum::Idx                       parentVal = 0) {
    const auto&           cpt = bn.cpt(x);
    gum::Instantiation    inst(cpt);
    std::vector< double > row;
    if (!parent.empty()) inst.chgVal(bn.variable(parent), parentVal);
    for (gum::Idx k = 0; k < bn.variable(x).domainSize(); ++k) {
      inst.chgVal(bn.variable(x), k);
      row.push_back(cpt[inst]);
    }
    return row;
  }

  // minBN and maxBN: the bounds of the intervals, or the envelope of the vertices
  GUM_TEST(MinAndMaxBN) {
    gum::credal::CredalNet< double > cn;
    const auto                       a = cn.addVariable("A", 2);
    const auto                       c = cn.addVariable("C", 3);
    const auto                       d = cn.addVariable("D", 2);
    cn.addArc(a, c);
    cn.addArc(a, d);

    // intervals in the row 1 of a CPT (they were written over the row 0)
    cn.setInterval(a, 0, {0.2, 0.6}, {0.4, 0.8});
    cn.setInterval(d, 0, {0.1, 0.2}, {0.8, 0.9});
    cn.setInterval(d, 1, {0.3, 0.4}, {0.6, 0.7});
    CHECK_EQ(cptRow(cn.minBN(), "D", "A", 0), std::vector< double >{0.1, 0.2});
    CHECK_EQ(cptRow(cn.maxBN(), "D", "A", 0), std::vector< double >{0.8, 0.9});
    CHECK_EQ(cptRow(cn.minBN(), "D", "A", 1), std::vector< double >{0.3, 0.4});
    CHECK_EQ(cptRow(cn.maxBN(), "D", "A", 1), std::vector< double >{0.6, 0.7});
    CHECK_EQ(cptRow(cn.minBN(), "A"), std::vector< double >{0.2, 0.6});

    // vertices: their envelope
    cn.setVertices(c, 0, {{0.2, 0.3, 0.5}, {0.4, 0.4, 0.2}});
    cn.setLinearConstraints(c, 1, {{1, 0, 0}}, {0.5});   // P(c0) <= 0.5
    CHECK_EQ(cptRow(cn.minBN(), "C", "A", 0), std::vector< double >{0.2, 0.3, 0.2});
    CHECK_EQ(cptRow(cn.maxBN(), "C", "A", 0), std::vector< double >{0.4, 0.4, 0.5});
    CHECK_EQ(cptRow(cn.minBN(), "C", "A", 1), std::vector< double >{0, 0, 0});
    CHECK_EQ(cptRow(cn.maxBN(), "C", "A", 1), std::vector< double >{0.5, 1, 1});

    CHECK(sameVertices(cn.srcCredalSets()[d][1], {{0.3, 0.7}, {0.6, 0.4}}));

    gum::credal::CredalNet< double > cn2;
    const auto                       x = cn2.addVariable("X", 2);
    cn2.setAllVertices(x, {{{0.1, 0.9}, {0.7, 0.3}}});
    CHECK_EQ(cptRow(cn2.minBN(), "X"), std::vector< double >{0.1, 0.3});
    CHECK_EQ(cptRow(cn2.maxBN(), "X"), std::vector< double >{0.7, 0.9});
  }

  // the credal sets of cn and other are the same, given by vertices or by intervals
  static void checkSameCredalNet(const gum::credal::CredalNet< double >& cn,
                                 const gum::credal::CredalNet< double >& other) {
    CHECK_EQ(other.srcBN().toString(), cn.srcBN().toString());   // nodes and arcs
    for (const auto node: cn.srcBN().nodes()) {
      const auto& name = cn.srcBN().variable(node).name();
      CHECK_EQ(other.minBN().cpt(name).toString(), cn.minBN().cpt(name).toString());
      CHECK_EQ(other.maxBN().cpt(name).toString(), cn.maxBN().cpt(name).toString());
      const auto  id    = other.srcBN().idFromName(name);
      const auto& sets  = cn.srcCredalSets();
      const auto& osets = other.srcCredalSets();
      const auto nrows = cn.srcBN().cpt(node).domainSize() / cn.srcBN().variable(node).domainSize();
      for (gum::Idx row = 0; row < nrows; ++row) {
        const bool known  = sets.exists(node) && !sets[node][row].empty();
        const bool oknown = osets.exists(id) && !osets[id][row].empty();
        CHECK_EQ(oknown, known);
        if (known && oknown) CHECK_EQ(osets[id][row], sets[node][row]);
      }
    }
  }

  // GUM format: the vertices of a row if known, otherwise its intervals
  GUM_TEST(GumFormat) {
    gum::credal::CredalNet< double > cn;
    const auto                       a = cn.addVariable("A", 2);
    const auto                       c = cn.addVariable("C", 3);
    const auto                       d = cn.addVariable("D", 2);
    cn.addArc(a, c);
    cn.addArc(a, d);
    cn.setInterval(a, 0, {0.2, 0.6}, {0.4, 0.8});
    cn.setVertices(c, 0, {{0.2, 0.3, 0.5}, {0.4, 0.4, 0.2}});
    cn.setInterval(c, 1, {0.1, 0.2, 0.3}, {0.5, 0.6, 0.7});
    cn.setInterval(d, 0, {0.1, 0.2}, {0.8, 0.9});
    cn.setInterval(d, 1, {0.3, 0.4}, {0.6, 0.7});

    // as a string
    const auto text = gum::credal::GumCNWriter< double >().toString(cn);
    {
      gum::credal::CredalNet< double >   read;
      gum::credal::GumCNReader< double > reader(&read);
      CHECK_EQ(reader.proceedFromString(text), gum::Size(0));
      checkSameCredalNet(cn, read);
      CHECK(read.srcCredalSets().exists(read.srcBN().idFromName("C")));
      CHECK(read.credalSetSpecification("C", 1)
            == gum::credal::CredalNet< double >::CredalSetSpecification::Intervals);
    }

    // in jgum and bgum files, before and after checkCredalSets (every row has its vertices)
    for (const bool withVertices: {false, true}) {
      if (withVertices) cn.checkCredalSets();
      for (const bool binary: {false, true}) {
        const std::string file = std::string(GET_RESSOURCES_PATH("outputs/cn_gum_format"))
                               + (binary ? ".bgum" : ".jgum");
        gum::credal::GumCNWriter< double >(binary).write(file, cn);
        gum::credal::CredalNet< double >   read;
        gum::credal::GumCNReader< double > reader(&read, file, binary);
        CHECK_EQ(reader.proceed(), gum::Size(0));
        checkSameCredalNet(cn, read);
      }
    }

    // errors: the network is unchanged
    const std::vector< std::string > wrong = {
        "{ not json",
        gum::GumBNWriter< double >().toString(cn.srcBN()),   // a Bayes net
        R"({"type":"CN","GumJsonVersion":"1.1","nodes":["A[2]"],"parents":{"A":[]},"credalSets":{}})",
        R"({"type":"CN","GumJsonVersion":"1.1","nodes":["A[2]"],"parents":{"A":[]},)"
        R"("credalSets":{"A":[{"vertices":[[0.5,0.5,0]]}]}})",
        R"({"type":"CN","GumJsonVersion":"1.1","nodes":["A[2]"],"parents":{"A":[]},)"
        R"("credalSets":{"A":[{"min":[0.5,0.5]}]}})",
        R"({"type":"CN","GumJsonVersion":"1.1","nodes":["A[2]"],"parents":{"A":[]},)"
        R"("credalSets":{"A":[{"vertices":[[0.5,0.6]]}]}})"};   // not summing to 1
    for (const auto& content: wrong) {
      gum::credal::CredalNet< double >   read;
      gum::credal::GumCNReader< double > reader(&read);
      CHECK_EQ(reader.proceedFromString(content), gum::Size(1));
      CHECK_EQ(read.srcBN().size(), gum::Size(0));
    }
  }

  // the values of the CPT of a node of bn
  static std::vector< double > cptValues(const gum::BayesNet< double >& bn,
                                         const std::string&             name) {
    std::vector< double > values;
    for (gum::Instantiation inst(bn.cpt(name)); !inst.end(); ++inst)
      values.push_back(bn.cpt(name).get(inst));
    return values;
  }

  // the bounds, the vertices (in any order), the CPTs of srcBN() and the perturbations are the same
  static void checkSameSource(const gum::credal::CredalNet< double >& cn,
                              const gum::credal::CredalNet< double >& other) {
    for (const auto node: cn.srcBN().nodes()) {
      const auto& name = cn.srcBN().variable(node).name();
      CHECK_EQ(cptValues(other.srcBN(), name), cptValues(cn.srcBN(), name));
      CHECK_EQ(cptValues(other.minBN(), name), cptValues(cn.minBN(), name));
      CHECK_EQ(cptValues(other.maxBN(), name), cptValues(cn.maxBN(), name));
      const auto& sets  = cn.srcCredalSets()[node];
      const auto& osets = other.srcCredalSets()[other.idFromName(name)];
      CHECK_EQ(osets.size(), sets.size());
      for (gum::Idx row = 0; row < sets.size(); ++row)
        CHECK(sameVertices(osets[row], sets[row]));
    }
    CHECK_EQ(other.perturbationMin(), cn.perturbationMin());
    CHECK_EQ(other.perturbationMax(), cn.perturbationMax());
    CHECK_EQ(other.perturbationMean(), cn.perturbationMean());
  }

  // the CPTs of srcBN() and the perturbations are written when they are not the default ones
  GUM_TEST(GumFormatKeepsTheSource) {
    auto bn = gum::BayesNet< double >::fastPrototype("A[2]->B[3]");
    bn.cpt("A").fillWith({0.25, 0.75});
    bn.cpt("B").fillWith({0.2, 0.3, 0.5, 0.6, 0.3, 0.1});
    auto counts = bn;
    counts.cpt("A").fillWith(10.0);
    counts.cpt("B").fillWith({4.0, 4.0, 4.0, 6.0, 6.0, 6.0});

    gum::credal::CredalNet< double > contaminated(bn, counts);
    contaminated.contaminate(0.6, false);
    CHECK_GT(contaminated.perturbationMin(), 0.0);
    CHECK_LT(contaminated.perturbationMin(), contaminated.perturbationMax());
    CHECK_EQ(cptRow(contaminated.srcBN(), "A"), std::vector< double >{0.25, 0.75});

    // credal sets changed after the construction: the CPT of A in srcBN() is the former one
    gum::credal::CredalNet< double > changed(bn, bn);
    changed.setVertices("A", 0, {{0.5, 0.5}, {0.4, 0.6}});
    changed.setLinearConstraints("B", 1, {{2, -1, 0}, {-1, 1, -1}}, {0, 0}, {{1, 1, 1}}, {1});

    const auto margin  = gum::credal::CredalNet< double >::fromBNWithMargin(bn, 0.1);
    const auto epsilon = gum::credal::CredalNet< double >::fromBNWithContamination(bn, 0.1);
    for (const auto* cn: {&margin, &epsilon})   // srcBN() is bn, not its lower bounds
      for (const std::string name: {"A", "B"})
        CHECK_EQ(cptValues(cn->srcBN(), name), cptValues(bn, name));

    for (const auto* cn:
         std::initializer_list< const gum::credal::CredalNet< double >* >{&contaminated,
                                                                          &changed,
                                                                          &margin,
                                                                          &epsilon}) {
      for (const bool binary: {false, true}) {
        const std::string file = std::string(GET_RESSOURCES_PATH("outputs/cn_gum_source"))
                               + (binary ? ".bgum" : ".jgum");
        gum::credal::GumCNWriter< double >(binary).write(file, *cn);
        gum::credal::CredalNet< double >   read;
        gum::credal::GumCNReader< double > reader(&read, file, binary);
        CHECK_EQ(reader.proceed(), gum::Size(0));
        checkSameSource(*cn, read);
      }
    }

    // the same operation gives the same result on the network read
    gum::credal::CredalNet< double > read;
    CHECK_EQ(gum::credal::GumCNReader< double >(&read).proceedFromString(
                 gum::credal::GumCNWriter< double >().toString(contaminated)),
             gum::Size(0));
    read.contaminate(0.5, false);
    contaminated.contaminate(0.5, false);
    checkSameSource(contaminated, read);

    // nothing more is written for a credal net given by its bounds
    const auto text
        = gum::credal::GumCNWriter< double >().toString(gum::credal::CredalNet< double >(bn, bn));
    CHECK_EQ(text.find("\"cpt\""), std::string::npos);
    CHECK_EQ(text.find("\"perturbations\""), std::string::npos);
  }

  // A[2]->B[2] in GUM format, some sections being replaced
  struct GumFile {
    std::string head      = R"("type":"CN","GumJsonVersion":"2.0")";
    std::string nodes     = R"("nodes":["A[2]","B[2]"])";
    std::string parents   = R"("parents":{"A":[],"B":["A"]})";
    std::string setOfA    = R"("A":[{"min":[0.1,0.6],"max":[0.4,0.9]}])";
    std::string rowOfB    = R"({"vertices":[[0.2,0.8],[0.3,0.7]]})";
    std::string otherRows = R"(,{"min":[0.2,0.7],"max":[0.3,0.8]})";
    std::string otherSets = "";
    std::string end       = "";

    std::string text() const {
      return "{" + head + "," + nodes + "," + parents + R"(,"credalSets":{)" + setOfA + R"(,"B":[)"
           + rowOfB + otherRows + "]" + otherSets + "}" + end + "}";
    }
  };

  // an altered file is refused, the credal net is unchanged
  GUM_TEST(AlteredGumFilesAreRefused) {
    const auto errors = [](const GumFile& file, gum::Size size) {
      gum::credal::CredalNet< double > read;
      const auto nb = gum::credal::GumCNReader< double >(&read).proceedFromString(file.text());
      CHECK_EQ(read.srcBN().size(), size);
      return nb;
    };
    CHECK_EQ(errors(GumFile{}, 2), gum::Size(0));

    using Section = std::string                            GumFile::*;
    const std::vector< std::pair< Section, std::string > > altered = {
        {&GumFile::head, R"("type":"BN","GumJsonVersion":"2.0")"},
        {&GumFile::head, R"("GumJsonVersion":"2.0")"},
        {&GumFile::head, R"("type":"CN","GumJsonVersion":"99.0")"},
        {&GumFile::nodes, R"("other":[])"},
        {&GumFile::nodes, R"("nodes":["A[2]","B[2]","A[2]"])"},
        {&GumFile::parents, R"("other":{})"},
        {&GumFile::parents, R"("parents":{"A":[],"B":["Z"]})"},
        {&GumFile::parents, R"("parents":{"A":[],"B":["A"],"Z":["A"]})"},
        {&GumFile::parents, R"("parents":{"A":["B"],"B":["A"]})"},
        {&GumFile::parents, R"("parents":{"A":[],"B":["A","A"]})"},
        {&GumFile::setOfA, R"("Z":[{"min":[0.1,0.6],"max":[0.4,0.9]}])"},
        {&GumFile::setOfA, R"("A":[{"min":[0.1,0.6]}])"},
        {&GumFile::setOfA, R"("A":[{"min":[0.1],"max":[0.4,0.9]}])"},
        {&GumFile::setOfA, R"("A":[{}])"},
        {&GumFile::setOfA, R"("A":[{"A":[[1,1,1]],"b":[0.5],"Aeq":[],"beq":[]}])"},
        {&GumFile::otherSets, R"(,"Z":[{"min":[0.1,0.6],"max":[0.4,0.9]}])"},
        {&GumFile::otherRows, ""},
        {&GumFile::otherRows, R"(,{"min":[0,0],"max":[1,1]},{"min":[0,0],"max":[1,1]})"},
        {&GumFile::rowOfB, R"({"vertices":[]})"},
        {&GumFile::rowOfB, R"({"vertices":[[1.0]]})"},
        {&GumFile::rowOfB, R"({"vertices":[[-0.2,1.2]]})"},
        {&GumFile::rowOfB, R"({"vertices":[[null,1]]})"},
        {&GumFile::rowOfB, R"({"vertices":[["a",1]]})"},
        // several descriptions of the same credal set
        {&GumFile::rowOfB, R"({"vertices":[[0.5,0.5]],"min":[0.1,0.6],"max":[0.4,0.9]})"},
        {&GumFile::rowOfB, R"({"vertices":[[0.5,0.5]],"min":[0.1,0.6]})"},
        {&GumFile::rowOfB, R"({"min":[0,0],"max":[1,1],"A":[[1,0]],"b":[0.5],"Aeq":[],"beq":[]})"}};
    for (const auto& [section, content]: altered) {
      CAPTURE(content);
      GumFile file;
      file.*section = content;
      CHECK_EQ(errors(file, 0), gum::Size(1));
    }

    // not errors: no version, an unknown key, a node without "parents", a bound out of [0, 1]
    // (clamped)
    const std::vector< std::pair< Section, std::string > > accepted
        = {{&GumFile::head, R"("type":"CN")"},
           {&GumFile::end, R"(,"other":1)"},
           {&GumFile::parents, R"("parents":{"B":["A"]})"},
           {&GumFile::setOfA, R"("A":[{"min":[0.1,0.6],"max":[0.4,1.9],"other":1}])"}};
    for (const auto& [section, content]: accepted) {
      CAPTURE(content);
      GumFile file;
      file.*section = content;
      CHECK_EQ(errors(file, 2), gum::Size(0));
    }
  }

  // a credal net still to be completed (no bounds, counts) can be written and read: its intervals
  // are checked when the credal sets are needed
  GUM_TEST(GumFormatOfAnIncompleteCredalNet) {
    gum::credal::CredalNet< double > created;
    created.addVariable("A", 3);
    auto counts = gum::BayesNet< double >::fastPrototype("A");
    counts.cpt("A").fillWith({3, 7});
    gum::credal::CredalNet< double > withCounts(counts, counts);
    for (const auto* cn: {&created, &withCounts}) {
      gum::credal::CredalNet< double > read;
      CHECK_EQ(gum::credal::GumCNReader< double >(&read).proceedFromString(
                   gum::credal::GumCNWriter< double >().toString(*cn)),
               gum::Size(0));
      CHECK_EQ(cptValues(read.minBN(), "A"), cptValues(cn->minBN(), "A"));
      CHECK_EQ(cptValues(read.maxBN(), "A"), cptValues(cn->maxBN(), "A"));
      CHECK_THROWS_AS(read.checkCredalSets(), const gum::InvalidArgument&);
    }
  }

  GUM_TEST(GumFormatWithAWrongSource) {
    const std::string begin
        = R"({"type":"CN","GumJsonVersion":"1.1","nodes":["A[2]"],"parents":{"A":[]},)"
          R"("credalSets":{"A":[{"min":[0.2,0.6],"max":[0.4,0.8]}]})";
    const auto nbErrors = [&begin](const std::string& section, bool replaced) {
      gum::credal::CredalNet< double >   read;
      gum::credal::GumCNReader< double > reader(&read);
      const auto                         errors = reader.proceedFromString(begin + section + "}");
      CHECK_EQ(read.srcBN().size(), gum::Size(replaced ? 1 : 0));
      return errors;
    };
    CHECK_EQ(nbErrors("", true), gum::Size(0));
    CHECK_EQ(nbErrors(R"(,"cpt":{"A":[0.3,0.7]})", true), gum::Size(0));
    CHECK_EQ(nbErrors(R"(,"perturbations":{"min":0.1,"max":0.3,"mean":0.2})", true), gum::Size(0));
    for (const std::string section: {R"(,"cpt":{"A":[0.3]})",
                                     R"(,"cpt":{"Z":[0.3,0.7]})",
                                     R"(,"cpt":{"A":["a","b"]})",
                                     R"(,"cpt":{"A":[null,0.7]})",
                                     R"(,"cpt":[0.3,0.7])",
                                     R"(,"perturbations":{"min":0.1})",
                                     R"(,"perturbations":[0.1,0.3,0.2])",
                                     R"(,"perturbations":{"min":"a","max":0.3,"mean":0.2})"}) {
      CAPTURE(section);
      CHECK_EQ(nbErrors(section, false), gum::Size(1));
    }
  }

  // the bounds are matched by the names of the variables, whatever the order of the nodes and of
  // the parents in the two networks
  GUM_TEST(TwoNetworksInAnotherOrder) {
    using CN   = gum::credal::CredalNet< double >;
    auto bnmin = gum::BayesNet< double >::fastPrototype("A[2]->C[2];B[2]->C");
    bnmin.cpt("A").fillWith({0.1, 0.6});
    bnmin.cpt("B").fillWith({0.2, 0.3});
    bnmin.cpt("C").fillWith({0.1, 0.5, 0.2, 0.4, 0.3, 0.3, 0.4, 0.2});
    auto bnmax = bnmin;
    bnmax.cpt("A").fillWith({0.4, 0.9});
    bnmax.cpt("B").fillWith({0.7, 0.8});
    bnmax.cpt("C").fillWith({0.5, 0.9, 0.6, 0.8, 0.7, 0.7, 0.8, 0.6});

    auto other = gum::BayesNet< double >::fastPrototype("B[2]->C[2];A[2]->C");
    CHECK_NE(other.idFromName("A"), bnmax.idFromName("A"));
    CHECK_NE(other.cpt("C").variable(1).name(), bnmax.cpt("C").variable(1).name());
    for (const std::string name: {"A", "B", "C"})
      other.cpt(name).fillWith(bnmax.cpt(name));   // by the names of the variables

    const CN expected(bnmin, bnmax);
    checkSameSource(expected, CN(bnmin, other));
    CHECK_EQ(cptValues(CN(bnmin, other).maxBN(), "A"), std::vector< double >{0.4, 0.9});

    const std::string fmin = GET_RESSOURCES_PATH("outputs/cn_order_min.jgum");
    const std::string fmax = GET_RESSOURCES_PATH("outputs/cn_order_max.jgum");
    gum::GumBNWriter< double >().write(fmin, bnmin);
    gum::GumBNWriter< double >().write(fmax, other);
    checkSameSource(expected, CN(fmin, fmax));

    // the counts of contaminate
    for (const std::string name: {"A", "B"})
      bnmin.cpt(name).fillWith({0.25, 0.75});
    bnmin.cpt("C").fillWith({0.1, 0.9, 0.2, 0.8, 0.3, 0.7, 0.4, 0.6});
    bnmax.cpt("A").fillWith(10.0);
    bnmax.cpt("B").fillWith(20.0);
    bnmax.cpt("C").fillWith({2.0, 2.0, 3.0, 3.0, 4.0, 4.0, 5.0, 5.0});
    for (const std::string name: {"A", "B", "C"})
      other.cpt(name).fillWith(bnmax.cpt(name));
    CN ref(bnmin, bnmax), cn(bnmin, other);
    ref.contaminate(0.6, false);
    cn.contaminate(0.6, false);
    checkSameSource(ref, cn);
  }

  // two networks with different structures: refused by the constructor
  GUM_TEST(TwoNetworksWithDifferentStructures) {
    using BN        = gum::BayesNet< double >;
    auto       bn   = BN::fastPrototype("A{yes|no}->B[3];C[2]");
    const auto file = [](const std::string& name) {
      return std::string(GET_RESSOURCES_PATH("outputs/")) + name;
    };
    gum::GumBNWriter< double >().write(file("cn_struct_min.jgum"), bn);
    for (const std::string wrong: {"A{yes|no}->B[3]",             // C missing
                                   "A{yes|no}->B[3];C[2];D[2]",   // D added
                                   "A{yes|no}->B[3];Z[2]",        // Z instead of C
                                   "A{yes|no}->B[4];C[2]",        // another size
                                   "A{no|yes}->B[3];C[2]",        // another order of the labels
                                   "A{yes|no};B[3];C[2]",         // an arc missing
                                   "A{yes|no}->B[3]<-C[2]",       // an arc added
                                   "A{yes|no}<-B[3];C[2]"}) {     // a reversed arc
      CAPTURE(wrong);
      auto other = BN::fastPrototype(wrong);
      CHECK_THROWS_AS(gum::credal::CredalNet< double >(bn, other), const gum::InvalidArgument&);
      gum::GumBNWriter< double >().write(file("cn_struct_max.jgum"), other);
      CHECK_THROWS_AS(
          gum::credal::CredalNet< double >(file("cn_struct_min.jgum"), file("cn_struct_max.jgum")),
          const gum::InvalidArgument&);
    }
    CHECK_NOTHROW(gum::credal::CredalNet< double >{bn});
    CHECK_NOTHROW(gum::credal::CredalNet< double >{file("cn_struct_min.jgum")});
  }

  // each row of a CPT is written at its place, whatever the sizes of the parents
  GUM_TEST(RowsOfACPTWithSeveralParents) {
    const auto bn
        = gum::BayesNet< double >::fastPrototype("P[2]->X[3];Q[3]->X;R[4]->X", gum::Size(2));
    const auto& cpt  = bn.cpt("X");
    const auto  rows = cpt.domainSize() / 3;
    CHECK_EQ(rows, gum::Size(24));

    // the row r has the vertices (p, 0.5 - p, 0.5) and (p, 0.5, 0.5 - p), with p = (r + 1) / 100
    const auto vertices = [](gum::Idx r) {
      const double p = double(r + 1) / 100;
      return std::vector< std::vector< double > >{{p, 0.5 - p, 0.5}, {p, 0.5, 0.5 - p}};
    };
    std::vector< std::vector< std::vector< double > > > all;
    for (gum::Idx r = 0; r < rows; ++r)
      all.push_back(vertices(r));

    gum::credal::CredalNet< double > atOnce(bn, bn), oneByOne(bn, bn), intervals(bn, bn);
    atOnce.setAllVertices(bn.idFromName("X"), all);
    for (gum::Idx r = rows; r-- > 0;) {   // from the last row to the first one
      const double p = double(r + 1) / 100;
      oneByOne.setVertices("X", r, vertices(r));
      intervals.setInterval("X", r, {p, 0.5 - p, 0.5 - p}, {p, 0.5, 0.5});
    }

    for (const auto* cn: {&atOnce, &oneByOne, &intervals}) {
      gum::Instantiation lower(cn->minBN().cpt("X")), upper(cn->maxBN().cpt("X"));
      for (; !lower.end(); ++lower, ++upper) {
        // the parents of X in the order of its CPT, the first one varying fastest
        const auto   r = lower.val(1)
                       + lower.variable(1).domainSize()
                             * (lower.val(2) + lower.variable(2).domainSize() * lower.val(3));
        const double p = double(r + 1) / 100;
        CHECK_EQ(cn->minBN().cpt("X").get(lower), lower.val(0) == 0 ? p : 0.5 - p);
        CHECK_EQ(cn->maxBN().cpt("X").get(upper), upper.val(0) == 0 ? p : 0.5);
      }
    }
  }

  // the nodes given by their names or by their ids
  GUM_TEST(NodesByName) {
    gum::credal::CredalNet< double > byName, byId;
    for (auto* cn: {&byName, &byId}) {
      cn->addVariable("A", 2);
      cn->addVariable("X", 3);
    }
    const auto a = byId.idFromName("A");
    const auto x = byId.idFromName("X");

    byName.addArc("A", "X");
    byId.addArc(a, x);
    CHECK(byName.srcBN().parents("X") == gum::NodeSet{a});
    CHECK(byName.minBN().parents("X") == gum::NodeSet{a});

    const std::vector< std::vector< std::vector< double > > > sets{
        {{0.2, 0.3, 0.5}},
        {{0.1, 0.1, 0.8}, {0.4, 0.4, 0.2}}};
    byName.setAllVertices("X", sets);
    byId.setAllVertices(x, sets);
    CHECK_EQ(byName.srcCredalSets()[x], sets);
    CHECK_EQ(cptValues(byName.minBN(), "X"), cptValues(byId.minBN(), "X"));
    CHECK_EQ(cptValues(byName.maxBN(), "X"), cptValues(byId.maxBN(), "X"));

    CHECK_EQ(byName.domainSize("X"), gum::Size(3));
    CHECK_EQ(byName.cptInstantiation("X").nbrDim(), gum::Size(2));
    CHECK_EQ(byName.nodeType("X"), byId.nodeType(x));

    CHECK_THROWS_AS(byName.addArc("X", "Z"), const gum::NotFound&);
    CHECK_THROWS_AS(byName.addArc("Z", "X"), const gum::NotFound&);
    CHECK_THROWS_AS(byName.setAllVertices("Z", sets), const gum::NotFound&);
    CHECK_THROWS_AS(byName.domainSize("Z"), const gum::NotFound&);
    CHECK_THROWS_AS(byName.cptInstantiation("Z"), const gum::NotFound&);
    CHECK_THROWS_AS(byName.nodeType("Z"), const gum::NotFound&);
  }

  // a row out of the CPT, a wrong number of bounds or vertices: nothing is changed
  GUM_TEST(RowsAndSizesOutOfBounds) {
    const auto                       bn = gum::BayesNet< double >::fastPrototype("A->X[3]");
    gum::credal::CredalNet< double > cn(bn, bn);
    const auto                       x = cn.idFromName("X");
    cn.setInterval("X", 0, {0.1, 0.2, 0.3}, {0.5, 0.6, 0.7});
    const auto lower    = cptValues(cn.minBN(), "X");
    const auto upper    = cptValues(cn.maxBN(), "X");
    const auto vertices = cn.srcCredalSets()[x];

    using Vertices = std::vector< std::vector< double > >;
    const Vertices              set{{0.2, 0.3, 0.5}};
    const std::vector< double > zeros(3, 0.0), ones(3, 1.0), two(2, 0.5);

    const auto rowError = [](const auto& f) -> std::string {
      try {
        f();
      } catch (const gum::OutOfBounds& e) { return e.errorContent(); }
      return "no OutOfBounds";
    };
    const std::string message = "the CPT of 'X' has 2 rows: no row 2 (the first one is 0)";
    const auto        has
        = [&message](const std::string& s) { return s.find(message) != std::string::npos; };
    CHECK(has(rowError([&] { cn.setVertices("X", 2, set); })));
    CHECK(has(rowError([&] { cn.setInterval("X", 2, zeros, ones); })));
    CHECK(has(rowError([&] { cn.setLinearConstraints("X", 2, {{1, 0, 0}}, {0.5}); })));
    CHECK(has(rowError([&] { cn.credalSetSpecification("X", 2); })));
    CHECK(has(rowError([&] { cn.linearConstraints("X", 2); })));

    CHECK_THROWS_AS(cn.setAllVertices(x, {set}), const gum::SizeError&);
    CHECK_THROWS_AS(cn.setAllVertices(x, {set, Vertices{}}), const gum::SizeError&);
    CHECK_THROWS_AS(cn.setAllVertices(x, {set, Vertices{two}}), const gum::SizeError&);
    CHECK_THROWS_AS(cn.setVertices("X", 0, Vertices{two}), const gum::SizeError&);
    CHECK_THROWS_AS(cn.setAllIntervals("X", zeros, ones), const gum::SizeError&);
    CHECK_THROWS_AS(cn.setInterval("X", 0, two, ones), const gum::SizeError&);
    CHECK_THROWS_AS(cn.setInterval("X", 0, zeros, two), const gum::SizeError&);

    CHECK_EQ(cptValues(cn.minBN(), "X"), lower);
    CHECK_EQ(cptValues(cn.maxBN(), "X"), upper);
    CHECK_EQ(cn.srcCredalSets()[x], vertices);
  }

  // the CPTs of the nodes given by an aggregator or a noisy-OR in a file can be changed
  GUM_TEST(FileWithAnAggregator) {
    gum::BayesNet< double > bn;
    bn.add("A", 2);
    bn.add("B", 2);
    bn.addAND(gum::RangeVariable("C", "", 0, 1));
    bn.addNoisyOR(gum::RangeVariable("D", "", 0, 1), 0.1);
    bn.addArc("A", "C");
    bn.addArc("B", "C");
    bn.addWeightedArc("A", "D", 0.4);
    bn.addWeightedArc("B", "D", 0.6);
    bn.cpt("A").fillWith({0.3, 0.7});
    bn.cpt("B").fillWith({0.6, 0.4});
    const std::string file = GET_RESSOURCES_PATH("outputs/cn_aggregator.jgum");
    gum::GumBNWriter< double >().write(file, bn);

    using CN = gum::credal::CredalNet< double >;
    for (CN cn: {CN(file), CN(file, file), CN(bn)}) {
      for (const std::string name: {"C", "D"}) {
        CHECK_EQ(cptValues(cn.minBN(), name), cptValues(bn, name));
        CHECK_EQ(cptValues(cn.maxBN(), name), cptValues(bn, name));
        cn.setVertices(name, 1, {{0.5, 0.5}, {0.25, 0.75}});
        const auto lower = cptValues(cn.minBN(), name);
        CHECK_EQ(lower[2], 0.25);
        CHECK_EQ(lower[3], 0.5);
      }
    }
  }

  // setVertices for a node given by its name
  GUM_TEST(SetVerticesByName) {
    gum::credal::CredalNet< double > cn;
    const auto                       a = cn.addVariable("A", 2);
    const auto                       b = cn.addVariable("B", 2);
    cn.addArc(a, b);
    cn.setVertices("B", 1, {{0.3, 0.7}, {0.5, 0.5}});
    gum::Instantiation ins(cn.cptInstantiation(b));
    ins.chgVal(cn.srcBN().variable(a), 0);
    cn.setVertices("B", ins, {{0.1, 0.9}});
    CHECK(sameVertices(cn.srcCredalSets()[b][0], {{0.1, 0.9}}));
    CHECK(sameVertices(cn.srcCredalSets()[b][1], {{0.3, 0.7}, {0.5, 0.5}}));
    CHECK_THROWS_AS(cn.setVertices("Z", 0, {{0.5, 0.5}}), const gum::NotFound&);
  }

  // the vertices of the credal sets given by intervals are computed when needed: no call needed
  // before an inference; a row whose intervals contain no distribution raises at the construction
  // of the inference (or by checkCredalSets), not when reading or saving the credal network
  GUM_TEST(VerticesComputedWhenNeeded) {
    auto bn = gum::BayesNet< double >::fastPrototype("A[2]->B[2]");
    auto bnmin(bn), bnmax(bn);
    bnmin.cpt("A").fillWith({0.2, 0.6});
    bnmax.cpt("A").fillWith({0.4, 0.8});
    bnmin.cpt("B").fillWith({0.1, 0.8, 0.5, 0.3});
    bnmax.cpt("B").fillWith({0.2, 0.9, 0.7, 0.5});
    gum::credal::CredalNet< double > cn(bnmin, bnmax);
    CHECK(sameVertices(cn.srcCredalSets()[cn.idFromName("A")][0], {{0.2, 0.8}, {0.4, 0.6}}));
    CHECK_NOTHROW(cn.checkCredalSets());
    {
      gum::credal::CNMonteCarloSampling< double > mc(cn);
      CHECK_NOTHROW(mc.makeInference());
    }

    // B given A=0: [0.1, 0.2] and [0.8, 0.9]; given A=1: lower bounds summing to more than 1
    bnmin.cpt("B").fillWith({0.1, 0.8, 0.6, 0.6});
    bnmax.cpt("B").fillWith({0.2, 0.9, 0.7, 0.7});
    gum::credal::CredalNet< double > wrong(bnmin, bnmax);
    const auto                       b = wrong.idFromName("B");
    CHECK(sameVertices(wrong.srcCredalSets()[b][0], {{0.1, 0.9}, {0.2, 0.8}}));
    CHECK(wrong.srcCredalSets()[b][1].empty());   // no vertex
    CHECK_NOTHROW(wrong.verticesToString());
    CHECK_NOTHROW(gum::credal::GumCNWriter< double >().toString(wrong));
    CHECK_THROWS_AS(wrong.checkCredalSets(), const gum::InvalidArgument&);
    CHECK_THROWS_AS(gum::credal::CNMonteCarloSampling< double >{wrong},
                    const gum::InvalidArgument&);

    // min > max: CPTError
    bnmin.cpt("B").fillWith({0.1, 0.8, 0.5, 0.6});
    bnmax.cpt("B").fillWith({0.2, 0.9, 0.4, 0.7});
    gum::credal::CredalNet< double > inverted(bnmin, bnmax);
    CHECK_THROWS_AS(inverted.checkCredalSets(), const gum::CPTError&);

    // setInterval and setAllIntervals raise at once, the credal net being unchanged
    gum::credal::CredalNet< double > copy(cn);
    CHECK_THROWS_AS(copy.setInterval(b, 1, {0.6, 0.6}, {0.7, 0.7}), const gum::InvalidArgument&);
    CHECK_THROWS_AS(copy.setInterval(b, 1, {0.5, 0.3}, {0.4, 0.5}), const gum::CPTError&);
    CHECK_THROWS_AS(copy.setAllIntervals(b, {0.1, 0.8, 0.6, 0.6}, {0.2, 0.9, 0.7, 0.7}),
                    const gum::InvalidArgument&);
    checkSameCredalNet(cn, copy);
  }

  // each row keeps how its credal set was given, through copies and the GUM format
  GUM_TEST(CredalSetSpecification) {
    using Spec = gum::credal::CredalNet< double >::CredalSetSpecification;
    gum::credal::CredalNet< double > cn;
    const auto                       a = cn.addVariable("A", 2);
    const auto                       c = cn.addVariable("C", 3);
    cn.addArc(a, c);
    cn.setInterval(a, 0, {0.2, 0.6}, {0.4, 0.8});
    cn.setVertices(c, 0, {{0.2, 0.3, 0.5}, {0.4, 0.4, 0.2}});
    cn.setLinearConstraints(c, 1, {{2, -1, 0}, {-1, 1, -1}}, {0, 0}, {{1, 1, 1}}, {1});
    CHECK_EQ(cn.credalSetSpecification(a, 0), Spec::Intervals);
    CHECK_EQ(cn.credalSetSpecification("C", 0), Spec::Vertices);
    CHECK_EQ(cn.credalSetSpecification("C", 1), Spec::LinearConstraints);
    CHECK_THROWS_AS(cn.credalSetSpecification("C", 2), const gum::OutOfBounds&);
    CHECK_THROWS_AS(cn.credalSetSpecification("Z", 0), const gum::NotFound&);
    CHECK_THROWS_AS(cn.linearConstraints("C", 0), const gum::OperationNotAllowed&);
    CHECK_EQ(cn.linearConstraints("C", 1).b, std::vector< double >{0, 0});
    CHECK_EQ(cn.linearConstraints(c, 1).beq, std::vector< double >{1});

    // a row given by an instantiation of the CPT (the value of C does not matter)
    auto ins = cn.cptInstantiation(c);
    ins.chgVal(cn.srcBN().variable(a), 1);
    ins.chgVal(cn.srcBN().variable(c), 2);
    CHECK_EQ(cn.credalSetSpecification(c, ins), Spec::LinearConstraints);
    CHECK_EQ(cn.credalSetSpecification("C", ins), Spec::LinearConstraints);
    CHECK_EQ(cn.linearConstraints(c, ins).A, cn.linearConstraints(c, 1).A);
    CHECK_EQ(cn.linearConstraints("C", ins).b, cn.linearConstraints(c, 1).b);
    CHECK_EQ(cn.linearConstraintsToString(c, ins), cn.linearConstraintsToString(c, 1));
    CHECK_EQ(cn.linearConstraintsToString("C", ins), cn.linearConstraintsToString(c, 1));
    ins.chgVal(cn.srcBN().variable(a), 0);
    CHECK_EQ(cn.credalSetSpecification(c, ins), Spec::Vertices);
    // an instantiation of another CPT
    CHECK_THROWS_AS(cn.credalSetSpecification(c, cn.cptInstantiation(a)),
                    const gum::OperationNotAllowed&);

    for (const bool binary: {false, true}) {
      gum::credal::CredalNet< double >   read;
      gum::credal::GumCNReader< double > reader(&read);
      if (binary) {
        const std::string file = GET_RESSOURCES_PATH("outputs/cn_specification.bgum");
        gum::credal::GumCNWriter< double >(true).write(file, cn);
        gum::credal::GumCNReader< double > fromFile(&read, file, true);
        CHECK_EQ(fromFile.proceed(), gum::Size(0));
      } else {
        CHECK_EQ(reader.proceedFromString(gum::credal::GumCNWriter< double >().toString(cn)),
                 gum::Size(0));
      }
      checkSameCredalNet(cn, read);
      CHECK_EQ(read.credalSetSpecification("A", 0), Spec::Intervals);
      CHECK_EQ(read.credalSetSpecification("C", 0), Spec::Vertices);
      CHECK_EQ(read.credalSetSpecification("C", 1), Spec::LinearConstraints);
      CHECK_EQ(read.linearConstraints("C", 1).A, cn.linearConstraints("C", 1).A);
    }

    // a copy, then setInterval replaces the constraints
    gum::credal::CredalNet< double > copy(cn);
    CHECK_EQ(copy.credalSetSpecification("C", 1), Spec::LinearConstraints);
    copy.setInterval(c, 1, {0.1, 0.2, 0.3}, {0.5, 0.6, 0.7});
    CHECK_EQ(copy.credalSetSpecification("C", 1), Spec::Intervals);
    CHECK_EQ(cn.credalSetSpecification("C", 1), Spec::LinearConstraints);
  }

  // the linear constraints written with the labels, as they could be typed
  GUM_TEST(LinearConstraintsToString) {
    gum::credal::CredalNet< double > cn;
    const auto                       x = cn.addVariable("X", 3);   // labels 0, 1, 2
    cn.setLinearConstraints(
        x,
        0,
        {{2, -1, 0}, {-1, 1, -1}, {1, 0, 0}, {-1, 0, 0}, {0, -1, 0}, {0, 0, 0.5}},
        {0, 0.1, 0.5, -0.1, -0.2, 0.4},
        {{1, 1, -2}},
        {0});
    CHECK_EQ(cn.linearConstraintsToString(x, 0),
             std::vector< std::string >{"2 * P(0) <= P(1)",
                                        "P(1) <= P(0) + P(2) + 0.1",
                                        "0.1 <= P(0) <= 0.5",
                                        "P(1) >= 0.2",
                                        "0.5 * P(2) <= 0.4",
                                        "P(0) + P(1) == 2 * P(2)"});
  }

  // a null bound is written 0, whatever its sign and the side where it is written
  GUM_TEST(LinearConstraintsToStringNullBounds) {
    gum::credal::CredalNet< double > cn;
    const auto                       x = cn.addVariable("X", 3);   // labels 0, 1, 2
    cn.setLinearConstraints(x,
                            0,
                            {{-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}},
                            {0, 0.5, 0, -0.0},
                            {{0, 0, -1}},
                            {0});
    CHECK_EQ(cn.linearConstraintsToString(x, 0),
             std::vector< std::string >{"P(0) >= 0", "0 <= P(1) <= 0.5", "P(2) <= 0", "P(2) == 0"});
  }

  // a label which is not an identifier (nor a Python keyword) or an integer is quoted
  GUM_TEST(LinearConstraintsToStringQuotesLabels) {
    gum::BayesNet< double > bn;
    bn.add(gum::LabelizedVariable("V", "", {"low", "très haut", "01", "if", "say \"hi\""}));
    bn.cpt("V").fillWith({0.2, 0.2, 0.2, 0.2, 0.2});
    gum::credal::CredalNet< double > cn(bn, bn);
    cn.setLinearConstraints("V", 0, {{1, -1, 1, -1, 1}}, {0});
    // outside of CHECK_EQ: MSVC fails to stringize a raw string literal containing \"
    const std::vector< std::string > expected
        = {R"(P(low) + P("01") + P("say \"hi\"") <= P("très haut") + P("if"))"};
    CHECK_EQ(cn.linearConstraintsToString("V", 0), expected);
  }

  GUM_TEST(IntervalsToVerticesKeepsTheGivenVertices) {
    gum::credal::CredalNet< double > cn;
    const auto                       a = cn.addVariable("A", 2);
    const auto                       c = cn.addVariable("C", 3);
    cn.addArc(a, c);
    cn.setAllIntervals(a, {0.2, 0.6}, {0.4, 0.8});
    const std::vector< std::vector< double > > given = {{0.2, 0.3, 0.5}, {0.4, 0.4, 0.2}};
    cn.setVertices(c, 0, given);
    cn.setInterval(c, 1, {0.1, 0.2, 0.3}, {0.5, 0.6, 0.7});
    cn.checkCredalSets();
    // the given vertices, not the 4 vertices of their envelope
    CHECK(sameVertices(cn.srcCredalSets()[c][0], given));
    CHECK(sameVertices(cn.srcCredalSets()[c][1],
                       {{0.5, 0.2, 0.3}, {0.1, 0.6, 0.3}, {0.1, 0.2, 0.7}}));

    // new bounds for the row 0 (the envelope of the given vertices): its vertices at once
    cn.setInterval(c, 0, {0.2, 0.3, 0.2}, {0.4, 0.4, 0.5});
    CHECK(sameVertices(cn.srcCredalSets()[c][0],
                       {{0.2, 0.3, 0.5}, {0.4, 0.4, 0.2}, {0.4, 0.3, 0.3}, {0.2, 0.4, 0.4}}));
    {
      gum::credal::CNMonteCarloSampling< double > mc(cn);
      CHECK_NOTHROW(mc.makeInference());
    }
    cn.checkCredalSets();
    CHECK(sameVertices(cn.srcCredalSets()[c][0],
                       {{0.2, 0.3, 0.5}, {0.4, 0.4, 0.2}, {0.4, 0.3, 0.3}, {0.2, 0.4, 0.4}}));
    CHECK(sameVertices(cn.srcCredalSets()[c][1],
                       {{0.5, 0.2, 0.3}, {0.1, 0.6, 0.3}, {0.1, 0.2, 0.7}}));

    // setVertices replaces the computed vertices; a copy and setAllIntervals
    cn.setVertices(c, 1, given);
    CHECK(sameVertices(cn.srcCredalSets()[c][1], given));
    gum::credal::CredalNet< double > copy(cn);
    copy.checkCredalSets();
    CHECK(sameVertices(copy.srcCredalSets()[c][1], given));
    copy.setAllIntervals(c, {0.1, 0.2, 0.3, 0.1, 0.2, 0.3}, {0.5, 0.6, 0.7, 0.5, 0.6, 0.7});
    CHECK(sameVertices(copy.srcCredalSets()[c][0],
                       {{0.5, 0.2, 0.3}, {0.1, 0.6, 0.3}, {0.1, 0.2, 0.7}}));
    CHECK(sameVertices(copy.srcCredalSets()[c][1],
                       {{0.5, 0.2, 0.3}, {0.1, 0.6, 0.3}, {0.1, 0.2, 0.7}}));
    CHECK(sameVertices(cn.srcCredalSets()[c][1], given));
    copy.checkCredalSets();
    CHECK(sameVertices(copy.srcCredalSets()[c][1],
                       {{0.5, 0.2, 0.3}, {0.1, 0.6, 0.3}, {0.1, 0.2, 0.7}}));
    gum::credal::CNMonteCarloSampling< double > mc(copy);
    CHECK_NOTHROW(mc.makeInference());
  }

#if defined(__GNUC__) || defined(__clang__)
#  pragma GCC diagnostic push
#  pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#elif defined(_MSC_VER)
#  pragma warning(push)
#  pragma warning(disable : 4996)
#endif
  GUM_TEST(DeprecatedNamesCallTheNewOnes) {
    const auto build = []() {
      gum::credal::CredalNet< double > cn;
      cn.addArc(cn.addVariable("A", 2), cn.addVariable("B", 2));
      return cn;
    };

    auto       old_cn = build();
    auto       new_cn = build();
    const auto a      = old_cn.idFromName("A");
    const auto b      = old_cn.idFromName("B");
    old_cn.setCPTs(a, {{{0.3, 0.7}, {0.4, 0.6}}});
    new_cn.setAllVertices(a, {{{0.3, 0.7}, {0.4, 0.6}}});
    old_cn.setCPT(b, 0, {{0.2, 0.8}});
    new_cn.setVertices(b, 0, {{0.2, 0.8}});
    auto old_ins = old_cn.instantiation(b);
    auto new_ins = new_cn.cptInstantiation(b);
    old_ins.chgVal(old_cn.srcBN().variable(a), 1);
    new_ins.chgVal(new_cn.srcBN().variable(a), 1);
    old_cn.setCPT(b, old_ins, {{0.5, 0.5}});
    new_cn.setVertices(b, new_ins, {{0.5, 0.5}});
    CHECK_EQ(old_cn.srcCredalSets()[b], new_cn.srcCredalSets()[b]);
    CHECK_EQ(old_cn.srcCredalSets()[a], new_cn.srcCredalSets()[a]);

    old_cn = build();
    new_cn = build();
    old_cn.fillConstraints(a, {0.2, 0.6}, {0.4, 0.8});
    new_cn.setAllIntervals(a, {0.2, 0.6}, {0.4, 0.8});
    old_cn.fillConstraint(b, 0, {0.1, 0.7}, {0.3, 0.9});
    new_cn.setInterval(b, 0, {0.1, 0.7}, {0.3, 0.9});
    old_cn.fillConstraint("B", 1, {0.5, 0.3}, {0.7, 0.5});
    new_cn.setInterval("B", 1, {0.5, 0.3}, {0.7, 0.5});
    old_cn.intervalToCredal();
    CHECK_EQ(old_cn.srcCredalSets()[b], new_cn.srcCredalSets()[b]);
    // the binarization is internal to CNLoopyPropagation: approximatedBinarization does nothing
    const auto vertices = old_cn.verticesToString();
    old_cn.approximatedBinarization();
    CHECK_EQ(old_cn.verticesToString(), vertices);
    CHECK_EQ(&old_cn.current_bn(), &old_cn.srcBN());
    CHECK_EQ(&old_cn.credalNet_currentCpt(), &old_cn.srcCredalSets());
    CHECK_EQ(old_cn.currentNodeType(b), old_cn.nodeType(b));

    gum::BayesNet< double >          bn = gum::BayesNet< double >::fastPrototype("A->B");
    gum::credal::CredalNet< double > old_bn(bn, bn);
    gum::credal::CredalNet< double > new_bn(bn, bn);
    old_bn.bnToCredal(0.1, false);
    new_bn.contaminate(0.1, false);
    CHECK_EQ(old_bn.srcCredalSets()[b], new_bn.srcCredalSets()[b]);
    bn.cpt("A").fillWith({3, 7});   // counts of events, for the imprecise Dirichlet model
    bn.cpt("B").fillWith({2, 8, 5, 5});
    gum::credal::CredalNet< double > old_idm(bn, bn);
    gum::credal::CredalNet< double > new_idm(bn, bn);
    old_idm.idmLearning(1);
    new_idm.learnImpreciseDirichletModel(1);
    CHECK_EQ(old_idm.minBN().cpt(b).toString(), new_idm.minBN().cpt(b).toString());

    // three different perturbations: they are all 0 without a contamination
    bn.cpt("A").fillWith({0.3, 0.7});
    bn.cpt("B").fillWith({0.2, 0.8, 0.5, 0.5});
    auto counts = bn;   // number of cases for each configuration of the parents
    counts.cpt("A").fillWith({20, 20});
    counts.cpt("B").fillWith({4, 4, 16, 16});
    gum::credal::CredalNet< double > contaminated(bn, counts);
    contaminated.contaminate(0.1, false);
    CHECK_LT(0.0, contaminated.perturbationMin());
    CHECK_LT(contaminated.perturbationMin(), contaminated.perturbationMean());
    CHECK_LT(contaminated.perturbationMean(), contaminated.perturbationMax());
    CHECK_EQ(contaminated.epsilonMin(), contaminated.perturbationMin());
    CHECK_EQ(contaminated.epsilonMax(), contaminated.perturbationMax());
    CHECK_EQ(contaminated.epsilonMean(), contaminated.perturbationMean());
  }
#if defined(__GNUC__) || defined(__clang__)
#  pragma GCC diagnostic pop
#elif defined(_MSC_VER)
#  pragma warning(pop)
#endif

}   // end of namespace gum_tests
