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
#include <cstdlib>   // rand
#include <iostream>
#include <string>
#include <thread>

#ifndef _WIN32
#  include <fcntl.h>
#endif

#include <agrum/CN/polytope/LpInterface.h>
#include <agrum/CN/polytope/LrsWrapper.h>

#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

namespace gum_tests {

  struct LpInterfaceTestSuite {
    public:
  };   // end of class LpInterfaceTestSuite

  GUM_TEST(LpExpr) {
    gum::credal::lp::LpInterface< double > pl;
    auto                                   v = pl.addCols(3);
    const gum::credal::lp::LpCol&          a = v[0];

    gum::credal::lp::LpExpr expr = 2 + a <= 5;
    gum::credal::lp::LpRow  row(expr, v);
  }

  GUM_TEST(LpCreation) {
    gum::credal::lp::LpInterface< double > pl;

    auto A = pl.addCols(3);
    pl.addRow(0.1 <= A[0] <= 0.7);
    pl.addRow(0.1 <= A[1] <= 0.5);
    pl.addRow(0.1 <= A[2] <= 0.6);
  }

  GUM_TEST(LpSolve) {
    gum::credal::lp::LpInterface< double > pl;
    auto                                   A = pl.addCols(2);
    pl.addRow(0.2 <= A[0] <= 0.8);
    pl.addRow(0.2 <= A[1] <= 0.8);

    auto vertices = pl.solve();

    CHECK(!vertices.empty());
    for (const auto& v: vertices)
      for (double x: v) {
        CHECK(x >= 0.0);
        CHECK(x <= 1.0);
      }
  }

  GUM_TEST(LrsWrapperH2V) {
    gum::credal::LRSWrapper< double > lrs;
    lrs.setUpH(2);
    lrs.fillH(0.3, 0.7, 0);
    lrs.fillH(0.3, 0.7, 1);
    lrs.H2V();

    const auto& output = lrs.getOutput();
    CHECK_EQ(output.size(), (std::size_t)2);

    bool found_low = false, found_high = false;
    for (const auto& v: output) {
      CHECK_EQ(v.size(), (std::size_t)2);
      if (std::abs(v[0] - 0.3) < 1e-6) found_low = true;
      if (std::abs(v[0] - 0.7) < 1e-6) found_high = true;
    }
    CHECK(found_low);
    CHECK(found_high);
  }

  // the integers of lrs do not fit in an int64_t here: the vertices used to be wrong
  GUM_TEST(LrsWrapperH2VManyStates) {
    const std::vector< double > p{0.05, 0.16, 0.09, 0.09, 0.12, 0.02, 0.13, 0.06, 0.07, 0.11, 0.1};
    gum::credal::LRSWrapper< double > lrs;
    lrs.setUpH(p.size());
    for (gum::Idx i = 0; i < p.size(); ++i)
      lrs.fillH(0.98 * p[i], 0.98 * p[i] + 0.02, i);
    lrs.H2V();

    CHECK(lrs.getOutput().size() >= p.size());
    for (const auto& v: lrs.getOutput()) {
      gum::Size atUpper = 0;
      for (gum::Idx i = 0; i < p.size(); ++i) {
        const bool lower = std::abs(v[i] - 0.98 * p[i]) < 1e-5;
        const bool upper = std::abs(v[i] - 0.98 * p[i] - 0.02) < 1e-5;
        CHECK((lower || upper));
        if (upper) ++atUpper;
      }
      CHECK_EQ(atUpper, gum::Size(1));
    }
  }

  // lrs has global variables: several wrappers used at the same time by different threads (it
  // could block)
  GUM_TEST(LrsWrapperThreads) {
    using Points    = std::vector< std::vector< double > >;
    const auto hull = [](const double shift) {
      // the center of a triangle is redundant
      gum::credal::LRSWrapper< double > lrs;
      lrs.setUpV(3, 4);
      lrs.fillV({0.5 + shift, 0.25, 0.25 - shift});
      lrs.fillV({0.25, 0.5, 0.25});
      lrs.fillV({0.25, 0.25, 0.5});
      lrs.fillV({0.3125 + shift / 4, 0.375, 0.3125 - shift / 4});
      lrs.elimRedundVrep();
      return lrs.getOutput();
    };
    const std::vector< double > shifts{0.0, 0.0625, 0.125, 0.1875};
    std::vector< Points >       expected;
    for (const auto shift: shifts) {
      expected.push_back(hull(shift));
      CHECK_EQ(expected.back().size(), std::size_t(3));
    }

    std::vector< int >         nbrErrors(shifts.size(), 0);
    std::vector< std::thread > threads;
    for (gum::Idx t = 0; t < shifts.size(); ++t)
      threads.emplace_back([&, t] {
        for (int i = 0; i < 200; ++i)
          if (hull(shifts[t]) != expected[t]) ++nbrErrors[t];
      });
    for (auto& thread: threads)
      thread.join();
    for (const auto nbr: nbrErrors)
      CHECK_EQ(nbr, 0);
  }

  // beyond the maximal number of digits of lrs: an exception (the program was ended), and lrs can
  // still be used
  GUM_TEST(LrsWrapperTooManyDigits) {
    const gum::Size                   dim = 40;
    gum::credal::LRSWrapper< double > lrs;
    lrs.setUpV(dim, dim + 10);
    for (gum::Idx v = 0; v < dim + 10; ++v) {
      std::vector< double > point(dim);
      double                sum = 0.0;
      for (gum::Idx i = 0; i < dim; ++i)
        sum += point[i] = 1.0 + std::sin(double(1 + v * dim + i * i));
      for (auto& x: point)
        x /= sum;
      lrs.fillV(point);
    }
    CHECK_THROWS_AS(lrs.elimRedundVrep(), const gum::FatalError&);

    gum::credal::LRSWrapper< double > next;
    next.setUpH(2);
    next.fillH(0.3, 0.7, 0);
    next.fillH(0.3, 0.7, 1);
    next.H2V();
    CHECK_EQ(next.getOutput().size(), std::size_t(2));
  }

#ifndef _WIN32
  // lrs closed the standard input of the program
  GUM_TEST(LrsWrapperStdin) {
    const bool                        isOpen = ::fcntl(0, F_GETFD) != -1;
    gum::credal::LRSWrapper< double > lrs;
    lrs.setUpH(2);
    lrs.fillH(0.3, 0.7, 0);
    lrs.fillH(0.3, 0.7, 1);
    lrs.H2V();
    CHECK_EQ(::fcntl(0, F_GETFD) != -1, isOpen);
  }
#endif

}   // end of namespace gum_tests
