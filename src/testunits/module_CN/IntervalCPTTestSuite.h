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
#include <random>
#include <vector>

#include <agrum/CN/tools/intervalCPT.h>

#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

/**
 * @file
 * @brief Tests of the messages of the interval propagation (IntervalMessage and IntervalCPT),
 * against the enumeration of the vertices of all the sets
 */

namespace gum_tests {

  struct IntervalCPTTestSuite {
    using Vec     = std::vector< double >;
    using Message = gum::credal::IntervalMessage< double >;
    using CPT     = gum::credal::IntervalCPT< double >;

    static constexpr gum::Size ALL  = 1000000;   // every combination is enumerated
    static constexpr gum::Size NONE = 0;         // never
    static constexpr double    TOL  = 1e-12;

    std::mt19937 gen{20261224};

    double uniform() { return std::uniform_real_distribution< double >(0, 1)(gen); }

    gum::Size size() { return std::uniform_int_distribution< gum::Size >(2, 4)(gen); }

    // a random distribution, with null probabilities if zeros
    Vec distribution(gum::Size n, bool zeros) {
      Vec    p(n);
      double sum = 0;
      while (sum == 0) {
        for (auto& v: p)
          v = (zeros && uniform() < 0.35) ? 0.0 : uniform();
        sum = 0;
        for (const auto v: p)
          sum += v;
      }
      for (auto& v: p)
        v /= sum;
      return p;
    }

    Message message(gum::Size n, bool zeros) {
      const auto p = distribution(n, zeros);
      const auto q = distribution(n, zeros);
      Vec        lower(n);
      Vec        upper(n);
      for (gum::Idx i = 0; i < n; ++i) {
        lower[i] = std::min(p[i], q[i]);
        upper[i] = std::max(p[i], q[i]);
      }
      return Message(lower, upper);
    }

    std::pair< Vec, Vec > likelihood(gum::Size n, bool zeros) {
      Vec lower(n);
      Vec upper(n);
      for (gum::Idx i = 0; i < n; ++i) {
        const auto a = (zeros && uniform() < 0.35) ? 0.0 : uniform();
        const auto b = (zeros && uniform() < 0.35) ? 0.0 : uniform();
        lower[i]     = std::min(a, b);
        upper[i]     = std::max(a, b);
      }
      return {lower, upper};
    }

    CPT::Rows rows(gum::Size nbrRows, gum::Size n, gum::Size nbrVertices, bool zeros) {
      CPT::Rows res(nbrRows);
      for (auto& row: res)
        for (gum::Idx v = 0; v < nbrVertices; ++v)
          row.push_back(distribution(n, zeros));
      return res;
    }

    static std::vector< Vec > corners(const Vec& lower, const Vec& upper) {
      std::vector< Vec > res;
      for (gum::Idx c = 0; c < (gum::Idx(1) << lower.size()); ++c) {
        res.push_back(lower);
        for (gum::Idx x = 0; x < lower.size(); ++x)
          if ((c >> x) & 1) res.back()[x] = upper[x];
      }
      return res;
    }

    // the smallest and the largest values met, state by state, of vectors to be normalized
    struct Envelope {
      Vec lower;
      Vec upper;

      explicit Envelope(gum::Size n) : lower(n, 1), upper(n, 0) {}

      bool add(const Vec& f) {
        double sum = 0;
        for (const auto v: f)
          sum += v;
        if (sum <= 0) return false;
        for (gum::Idx i = 0; i < f.size(); ++i) {
          lower[i] = std::min(lower[i], f[i] / sum);
          upper[i] = std::max(upper[i], f[i] / sum);
        }
        return true;
      }
    };

    static void checkEqual(const Message& m, const Vec& lower, const Vec& upper) {
      for (gum::Idx i = 0; i < m.size(); ++i) {
        CHECK_LE(std::abs(m.lower()[i] - lower[i]), TOL);
        CHECK_LE(std::abs(m.upper()[i] - upper[i]), TOL);
      }
    }

    // inner is included in outer
    static void checkInside(const Vec& lower, const Vec& upper, const Message& outer) {
      for (gum::Idx i = 0; i < outer.size(); ++i) {
        CHECK_LE(outer.lower()[i], lower[i] + TOL);
        CHECK_GE(outer.upper()[i], upper[i] - TOL);
      }
    }
  };

  GUM_TEST(Construction) {
    const Message uniform(4);
    CHECK_EQ(uniform.lower(), Vec(4, 0.25));
    CHECK_EQ(uniform.upper(), Vec(4, 0.25));
    CHECK_EQ(uniform.vertices(), std::vector< Vec >{Vec(4, 0.25)});

    // 0.3 and 0.9 are not reachable: the other states have at least 0.3, at most 0.5
    const Message m({0.3, 0.1, 0.2}, {0.9, 0.2, 0.3});
    checkEqual(m, {0.5, 0.1, 0.2}, {0.7, 0.2, 0.3});
    CHECK_THROWS_AS(Message({0.1, 0.2}, {0.3, 0.4, 0.5}), const gum::SizeError&);
  }

  GUM_TEST(VerticesAndExpectations) {
    for (int k = 0; k < 200; ++k) {
      const auto n = size() + 1;
      const auto m = message(n, k % 2 == 0);
      Vec        values(n);
      for (auto& v: values)
        v = uniform();

      const auto vertices = m.vertices();
      CHECK_LE(double(vertices.size()), m.maxNbrVertices());
      double lowest  = 2;
      double highest = -1;
      Vec    lower(n, 1);
      Vec    upper(n, 0);
      for (const auto& p: vertices) {
        double sum         = 0;
        double expectation = 0;
        for (gum::Idx i = 0; i < n; ++i) {
          sum += p[i];
          expectation += p[i] * values[i];
          lower[i] = std::min(lower[i], p[i]);
          upper[i] = std::max(upper[i], p[i]);
        }
        CHECK_LE(std::abs(sum - 1), TOL);
        lowest  = std::min(lowest, expectation);
        highest = std::max(highest, expectation);
      }
      checkEqual(m, lower, upper);   // the bounds are reached
      CHECK_LE(std::abs(m.minExpectation(values.data()) - lowest), TOL);
      CHECK_LE(std::abs(m.maxExpectation(values.data()) - highest), TOL);
    }
  }

  GUM_TEST(Combine) {
    for (int k = 0; k < 300; ++k) {
      const auto n              = size();
      const bool zeros          = k % 2 == 0;
      const auto m              = message(n, zeros);
      const auto [lower, upper] = likelihood(n, zeros);

      Envelope exact(n);
      bool     possible = false;
      for (const auto& p: m.vertices())
        for (const auto& l: corners(lower, upper)) {
          Vec f(n);
          for (gum::Idx i = 0; i < n; ++i)
            f[i] = p[i] * l[i];
          possible = exact.add(f) || possible;
        }
      if (possible) {
        const auto res = m.combine(lower, upper);
        checkEqual(res, exact.lower, exact.upper);
      } else {
        CHECK_THROWS_AS(m.combine(lower, upper), const gum::IncompatibleEvidence&);
      }
    }
    CHECK_THROWS_AS(Message(3).combine({1, 1}, {1, 1}), const gum::SizeError&);
  }

  GUM_TEST(Pi) {
    for (int k = 0; k < 100; ++k) {
      const bool zeros = k % 2 == 0;
      const auto n = size(), d0 = size(), d1 = size();
      const auto r  = rows(d0 * d1, n, 3, zeros);
      const auto m0 = message(d0, zeros);
      const auto m1 = message(d1, zeros);
      const CPT  cpt({d0, d1}, r);

      // the extreme rows of a state do not depend on the messages
      Vec lower(n, 1);
      Vec upper(n, 0);
      for (const auto& p0: m0.vertices())
        for (const auto& p1: m1.vertices())
          for (gum::Idx x = 0; x < n; ++x) {
            double low  = 0;
            double high = 0;
            for (gum::Idx i = 0; i < d0; ++i)
              for (gum::Idx j = 0; j < d1; ++j) {
                const auto& row = r[i + d0 * j];
                low += p0[i] * p1[j] * std::min({row[0][x], row[1][x], row[2][x]});
                high += p0[i] * p1[j] * std::max({row[0][x], row[1][x], row[2][x]});
              }
            lower[x] = std::min(lower[x], low);
            upper[x] = std::max(upper[x], high);
          }
      const Message expected(lower, upper);
      checkEqual(cpt.pi({&m0, &m1}, ALL), expected.lower(), expected.upper());
      checkInside(expected.lower(), expected.upper(), cpt.pi({&m0, &m1}, NONE));
    }
  }

  // every choice of a vertex per row, the rows of two states of the parent being independent
  GUM_TEST(Lambda) {
    for (int k = 0; k < 60; ++k) {
      const bool      zeros = k % 2 == 0;
      const gum::Size n = 3, du = 2 + (k % 3 == 0), dv = 2;
      const auto      r         = rows(du * dv, n, 2, zeros);
      const auto      other     = message(dv, zeros);
      const auto [lower, upper] = likelihood(n, zeros);
      const Message ignored(du);
      const CPT     cpt({du, dv}, r);

      Envelope exact(du);
      bool     possible = false;
      for (const auto& l: corners(lower, upper))
        for (const auto& p: other.vertices())
          for (gum::Idx choice = 0; choice < (gum::Idx(1) << (du * dv)); ++choice) {
            Vec f(du, 0);
            for (gum::Idx u = 0; u < du; ++u)
              for (gum::Idx v = 0; v < dv; ++v)
                for (gum::Idx x = 0; x < n; ++x)
                  f[u] += p[v] * l[x] * r[u + du * v][(choice >> (u + du * v)) & 1][x];
            possible = exact.add(f) || possible;
          }
      const CPT::Messages messages{&ignored, &other};
      if (possible) {
        checkEqual(cpt.lambda(0, lower, upper, messages, ALL), exact.lower, exact.upper);
        // 8: the corners are enumerated, not the vertices of the messages (at most 8 * 4)
        checkInside(exact.lower, exact.upper, cpt.lambda(0, lower, upper, messages, 8));
        checkInside(exact.lower, exact.upper, cpt.lambda(0, lower, upper, messages, NONE));
      } else {
        CHECK_THROWS_AS(cpt.lambda(0, lower, upper, messages, ALL),
                        const gum::IncompatibleEvidence&);
      }
    }
  }

  // the messages do not depend on the order of the parents
  GUM_TEST(OrderOfTheParents) {
    const gum::Size d0 = 2, d1 = 3, d2 = 4, n = 3;
    const auto      r = rows(d0 * d1 * d2, n, 2, false);
    CPT::Rows       reversed(r.size());
    for (gum::Idx i = 0; i < d0; ++i)
      for (gum::Idx j = 0; j < d1; ++j)
        for (gum::Idx k = 0; k < d2; ++k)
          reversed[k + d2 * (j + d1 * i)] = r[i + d0 * (j + d1 * k)];
    const auto m0 = message(d0, false), m1 = message(d1, false), m2 = message(d2, false);
    const auto [lower, upper] = likelihood(n, false);
    const CPT           cpt({d0, d1, d2}, r);
    const CPT           rev({d2, d1, d0}, reversed);
    const CPT::Messages messages{&m0, &m1, &m2};
    const CPT::Messages revMessages{&m2, &m1, &m0};
    CHECK_EQ(cpt.nbrParents(), gum::Size(3));
    CHECK_EQ(cpt.size(), n);

    const auto pi = rev.pi(revMessages, ALL);
    checkEqual(cpt.pi(messages, ALL), pi.lower(), pi.upper());
    for (gum::Idx i = 0; i < 3; ++i) {
      const auto lambda = rev.lambda(2 - i, lower, upper, revMessages, ALL);
      checkEqual(cpt.lambda(i, lower, upper, messages, ALL), lambda.lower(), lambda.upper());
      checkInside(lambda.lower(), lambda.upper(), cpt.lambda(i, lower, upper, messages, NONE));
    }
  }

  // with precise messages and credal sets, the messages are those of Pearl, for every method
  GUM_TEST(PreciseMessages) {
    const auto    r = rows(6, 4, 1, false);
    const auto    p = distribution(2, false), q = distribution(3, false);
    const Message m0(p, p), m1(q, q);
    const Vec     l = distribution(4, false);
    const CPT     cpt({2, 3}, r);
    Vec           pi(4, 0);
    Vec           lambda(3, 0);
    for (gum::Idx i = 0; i < 2; ++i)
      for (gum::Idx j = 0; j < 3; ++j)
        for (gum::Idx x = 0; x < 4; ++x) {
          pi[x] += p[i] * q[j] * r[i + 2 * j][0][x];
          lambda[j] += p[i] * l[x] * r[i + 2 * j][0][x];
        }
    const auto sum = lambda[0] + lambda[1] + lambda[2];
    for (auto& v: lambda)
      v /= sum;
    for (const auto max: {ALL, NONE}) {
      checkEqual(cpt.pi({&m0, &m1}, max), pi, pi);
      checkEqual(cpt.lambda(1, l, l, {&m0, &m1}, max), lambda, lambda);
    }
  }

  GUM_TEST(SpecialCases) {
    // a root
    const CPT root({}, {{{0.2, 0.8}, {0.6, 0.4}}});
    checkEqual(root.pi({}, ALL), {0.2, 0.4}, {0.6, 0.8});

    // no evidence below X: no information on its parents
    const CPT     cpt({2}, {{{0.2, 0.8}, {0.6, 0.4}}, {{0.1, 0.9}, {0.7, 0.3}}});
    const Message m(2);
    const auto    none = cpt.lambda(0, {0.5, 0.5}, {0.5, 0.5}, {&m}, ALL);
    CHECK_EQ(none.lower(), Vec(2, 0.5));
    CHECK_EQ(none.upper(), Vec(2, 0.5));

    // the evidence makes the state 1 of the parent impossible
    const CPT  logical({2}, {{{0.2, 0.8}, {0.6, 0.4}}, {{0, 1}, {0, 1}}});
    const auto sure = logical.lambda(0, {1, 0}, {1, 0}, {&m}, ALL);
    CHECK_EQ(sure.lower(), Vec{1, 0});
    CHECK_EQ(sure.upper(), Vec{1, 0});

    CHECK_THROWS_AS(CPT({2}, {{{0.2, 0.8}}}), const gum::SizeError&);
    CHECK_THROWS_AS(CPT({2}, {{{0.2, 0.8}}, {}}), const gum::SizeError&);
    CHECK_THROWS_AS(CPT({2}, {{{0.2, 0.8}}, {{0.2, 0.3, 0.5}}}), const gum::SizeError&);
  }

}   // namespace gum_tests
