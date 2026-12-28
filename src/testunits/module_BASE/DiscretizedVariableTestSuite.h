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


#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

#include <agrum/base/core/list.h>
#include <agrum/base/variables/discretizedVariable.h>

#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

namespace gum_tests {

  struct DiscretizedVariableTestSuite {
    public:
    // namespace gum_tests


    // regression test for HIGH-14: copy ctor/assign did not copy _is_empirical
  };

  GUM_TEST(Creation) {
    GUM_CHECK_ASSERT_THROWS_NOTHING(gum::DiscretizedVariable< int > v("var", "a var"));
  }

  GUM_TEST(DiscreteVariableProperties) {
    gum::DiscretizedVariable< int > v("var", "a var");
    CHECK_EQ(v.name(), "var");
    v.setName("toto");
    CHECK_EQ(v.name(), "toto");

    CHECK_EQ(v.description(), "a var");
    v.setDescription("toto");
    CHECK_EQ(v.description(), "toto");

    CHECK_EQ(v.varType(), gum::VarType::DISCRETIZED);

    const gum::DiscretizedVariable< int >& w = v;
    w.setDescription("Lol");   // change description does not change a variable
  }

  GUM_TEST(ConstructorWithTicks) {
    gum::DiscretizedVariable< double > d("d", "Discretized variable", {3.1, 2.0, 4.0});
    GUM_CHECK_ASSERT_THROWS_NOTHING(d["2.5"]);
    CHECK_THROWS_AS(d["0.5"], const gum::OutOfBounds&);
    CHECK_THROWS_AS(d["4.5"], const gum::OutOfBounds&);

    CHECK_EQ(d.numerical(0), (2.0 + 3.1) / 2);
    CHECK_EQ(d.numerical(1), (4.0 + 3.1) / 2);

    CHECK_THROWS_AS(d.addTick(-std::numeric_limits< double >::infinity()),
                    const gum::DefaultInLabel&);
    CHECK_THROWS_AS(d.addTick(std::numeric_limits< double >::infinity()),
                    const gum::DefaultInLabel&);

    CHECK_THROWS_AS(d["0.5"], const gum::OutOfBounds&);
    CHECK_THROWS_AS(d["4.5"], const gum::OutOfBounds&);

    d.setEmpirical(true);

    GUM_CHECK_ASSERT_THROWS_NOTHING(d["0.5"]);
    GUM_CHECK_ASSERT_THROWS_NOTHING(d["4.5"]);
  }

  GUM_TEST(AccessorWithIntervallsForGaspard) {
    gum::DiscretizedVariable< double > d("d", "Discretized variable", {3.1, 2.0, 4.0, 10.0});

    GUM_CHECK_ASSERT_THROWS_NOTHING(d["[2.0,3.1]"]);
    GUM_CHECK_ASSERT_THROWS_NOTHING(d["[3.1,4.0]"]);
    GUM_CHECK_ASSERT_THROWS_NOTHING(d["[4.0,10]"]);

    GUM_CHECK_ASSERT_THROWS_NOTHING(d["[2.0;3.1]"]);
    GUM_CHECK_ASSERT_THROWS_NOTHING(d["[3.1;4.0]"]);
    GUM_CHECK_ASSERT_THROWS_NOTHING(d["[4.0;10]"]);

    CHECK_THROWS_AS(d["x10y20.0z"], const gum::NotFound&);
    CHECK_THROWS_AS(d["[10,20]"], const gum::NotFound&);

    CHECK_EQ(d["[2.0,3.1]"], d["2.5"]);
    CHECK_EQ(d["[3.1,4.0]"], d["3.5"]);
    CHECK_EQ(d["[4.0,10]"], d["6.5"]);

    d.setEmpirical(true);
    GUM_CHECK_ASSERT_THROWS_NOTHING(d["[2.0,3.1]"]);
    GUM_CHECK_ASSERT_THROWS_NOTHING(d["[3.1,4.0]"]);
    GUM_CHECK_ASSERT_THROWS_NOTHING(d["[4.0,10]"]);

    CHECK_EQ(d["[2.0,3.1]"], d["2.5"]);
    CHECK_EQ(d["[3.1,4.0]"], d["3.5"]);
    CHECK_EQ(d["[4.0,10]"], d["6.5"]);
  }

  template < typename T_TICKS >
  static void _checkTextsReadAsNumbers_() {
    gum::DiscretizedVariable< T_TICKS > d("d", "", {0, 1, 2, 3});

    for (const std::string text: {"1.5", " 1.5", "1.5 \t", "+1.5", "1.5e0", "15E-1"})
      CHECK_EQ(d[text], gum::Idx(1));
    CHECK_EQ(d["1."], gum::Idx(1));
    CHECK_EQ(d[".5"], gum::Idx(0));
    // very small numbers, even for a float
    for (const std::string text: {"0", "-0", "1e-30", "1e-40", "1e-60", "1e-300"})
      CHECK_EQ(d[text], gum::Idx(0));

    // the whole text must be a number
    for (const std::string text: {"2,5",
                                  "2-3",
                                  "1 2",
                                  "2.5kg",
                                  "2.5abc",
                                  "2020-01-01",
                                  "0x2",
                                  "inf",
                                  "nan",
                                  "-",
                                  "",
                                  " ",
                                  "[1;2",
                                  "[1;3["})
      CHECK_THROWS_AS(d[text], const gum::NotFound&);
    CHECK_EQ(d["[1;2["], gum::Idx(1));

    // very large numbers
    CHECK_THROWS_AS(d["1e300"], const gum::OutOfBounds&);
    CHECK_THROWS_AS(d["-1e300"], const gum::OutOfBounds&);
    d.setEmpirical(true);
    CHECK_EQ(d["1e300"], gum::Idx(2));
    CHECK_EQ(d["-1e300"], gum::Idx(0));
  }

  // indexes gives the same results as index on the text of each number
  template < typename T_TICKS >
  static void _checkIndexes_() {
    const std::vector< T_TICKS > ticks{T_TICKS(-2), T_TICKS(0), T_TICKS(1), T_TICKS(4)};
    std::vector< double >        inside{-1.5, -0.0, 0.5, 3.999, 1e-300};
    for (const auto tick: ticks)
      inside.push_back(static_cast< double >(tick));
    std::vector< double > values = inside;
    for (const double x: {-1e300, -7.0, 4.5, 1e300})
      values.push_back(x);

    gum::DiscretizedVariable< T_TICKS > d("d", "", ticks);
    gum::DiscretizedVariable< T_TICKS > empirical("e", "", ticks, true);
    const auto                          text = [](double x) {
      std::stringstream s;
      s << std::setprecision(17) << x;
      return s.str();
    };

    const auto res = d.indexes(inside);
    REQUIRE_EQ(res.size(), inside.size());
    for (std::size_t i = 0; i < inside.size(); ++i)
      CHECK_MESSAGE(res[i] == d.index(text(inside[i])), inside[i]);

    const auto res2 = empirical.indexes(values);
    REQUIRE_EQ(res2.size(), values.size());
    for (std::size_t i = 0; i < values.size(); ++i)
      CHECK_MESSAGE(res2[i] == empirical.index(text(values[i])), values[i]);

    for (const double x: {-1e300, -7.0, 5.0, 1e300}) {
      CHECK_THROWS_AS(d.indexes(std::vector< double >{0.5, x}), const gum::OutOfBounds&);
      CHECK_THROWS_AS(d.index(text(x)), const gum::OutOfBounds&);
    }
    for (const double x:
         {std::numeric_limits< double >::infinity(), std::numeric_limits< double >::quiet_NaN()})
      CHECK_THROWS_AS(empirical.indexes(std::vector< double >{0.5, x}), const gum::NotFound&);
  }

  GUM_TEST(IndexesOfNumbers) {
    _checkIndexes_< double >();
    _checkIndexes_< float >();
    _checkIndexes_< int >();

    // the bounds are not strict: rounding errors are accepted, as by index
    const gum::DiscretizedVariable< double > d("d", "", {0.0, 1.0, 2.0});
    CHECK_EQ(d.indexes(std::vector< double >{-1e-15, 2.0 + 1e-15}), std::vector< gum::Idx >{0, 1});

    const gum::DiscretizedVariable< double > empty("empty", "");
    CHECK(empty.indexes({}).empty());
    CHECK_THROWS_AS(empty.indexes(std::vector< double >{1.0}), const gum::OutOfBounds&);
  }

  GUM_TEST(TextsReadAsNumbers) {
    _checkTextsReadAsNumbers_< double >();
    _checkTextsReadAsNumbers_< float >();
  }

  GUM_TEST(AddTicks) {
    gum::DiscretizedVariable< int > v("var", "a var");

    CHECK_THROWS_AS(v.tick(static_cast< gum::Idx >(1)), const gum::OutOfBounds&);

    CHECK(v.empty());
    CHECK_EQ(v.domainSize(), static_cast< gum::Idx >(0));
    v.addTick(1);
    CHECK(v.empty());
    CHECK_EQ(v.domainSize(), static_cast< gum::Idx >(0));
    v.addTick(3);
    CHECK(v.empty());
    CHECK_EQ(v.domainSize(), static_cast< gum::Idx >(1));
    v.addTick(2);
    CHECK(!v.empty());
    CHECK_EQ(v.domainSize(), static_cast< gum::Idx >(2));

    CHECK_THROWS_AS(v.addTick(2), const gum::DuplicateElement&);

    std::stringstream s;
    s << v;
    CHECK_EQ(s.str(), "var:Discretized(<[1;2[,[2;3]>)");
    CHECK_EQ(v.toString(), "var:Discretized(<[1;2[,[2;3]>)");

    CHECK_EQ(v.tick(static_cast< gum::Idx >(0)), 1);
    CHECK_EQ(v.tick(static_cast< gum::Idx >(1)), 2);
    CHECK_EQ(v.tick(static_cast< gum::Idx >(2)), 3);

    CHECK_THROWS_AS(v.tick(static_cast< gum::Idx >(3)), const gum::OutOfBounds&);
  }

  GUM_TEST(NormalLimits) {
    gum::DiscretizedVariable< unsigned int > v("var", "a var");
    v.addTick(1).addTick(5).addTick(3).addTick(7);

    CHECK_EQ(v.toString(), "var:Discretized(<[1;3[,[3;5[,[5;7]>)");

    gum::Size vv = static_cast< gum::Size >(0);

    CHECK_THROWS_AS(v["0"], const gum::OutOfBounds&);

    GUM_CHECK_ASSERT_THROWS_NOTHING(vv = v["1"]);
    CHECK_EQ(vv, static_cast< gum::Size >(0));

    GUM_CHECK_ASSERT_THROWS_NOTHING(vv = v["2"]);
    CHECK_EQ(vv, static_cast< gum::Size >(0));

    GUM_CHECK_ASSERT_THROWS_NOTHING(vv = v["3"]);
    CHECK_EQ(vv, static_cast< gum::Size >(1));

    GUM_CHECK_ASSERT_THROWS_NOTHING(vv = v["4"]);
    CHECK_EQ(vv, static_cast< gum::Size >(1));

    GUM_CHECK_ASSERT_THROWS_NOTHING(vv = v["5"]);
    CHECK_EQ(vv, static_cast< gum::Size >(2));

    GUM_CHECK_ASSERT_THROWS_NOTHING(vv = v["6"]);
    CHECK_EQ(vv, static_cast< gum::Size >(2));

    GUM_CHECK_ASSERT_THROWS_NOTHING(vv = v["7"]);
    CHECK_EQ(vv, static_cast< gum::Size >(2));

    CHECK_THROWS_AS(v["8"], const gum::OutOfBounds&);
  }

  GUM_TEST(NormalLimitsWithEmpirical) {
    gum::DiscretizedVariable< unsigned int > v("var", "a var");
    v.addTick(1).addTick(5).addTick(3).addTick(7);

    v.setEmpirical(true);

    CHECK_EQ(v.toString(), "var:Discretized(<(1;3[,[3;5[,[5;7)>)");

    gum::Size vv = static_cast< gum::Size >(0);

    GUM_CHECK_ASSERT_THROWS_NOTHING(vv = v["0"]);
    CHECK_EQ(vv, static_cast< gum::Size >(0));

    GUM_CHECK_ASSERT_THROWS_NOTHING(vv = v["1"]);
    CHECK_EQ(vv, static_cast< gum::Size >(0));

    GUM_CHECK_ASSERT_THROWS_NOTHING(vv = v["2"]);
    CHECK_EQ(vv, static_cast< gum::Size >(0));

    GUM_CHECK_ASSERT_THROWS_NOTHING(vv = v["3"]);
    CHECK_EQ(vv, static_cast< gum::Size >(1));

    GUM_CHECK_ASSERT_THROWS_NOTHING(vv = v["4"]);
    CHECK_EQ(vv, static_cast< gum::Size >(1));

    GUM_CHECK_ASSERT_THROWS_NOTHING(vv = v["5"]);
    CHECK_EQ(vv, static_cast< gum::Size >(2));

    GUM_CHECK_ASSERT_THROWS_NOTHING(vv = v["6"]);
    CHECK_EQ(vv, static_cast< gum::Size >(2));

    GUM_CHECK_ASSERT_THROWS_NOTHING(vv = v["7"]);
    CHECK_EQ(vv, static_cast< gum::Size >(2));

    GUM_CHECK_ASSERT_THROWS_NOTHING(vv = v["8"]);
    CHECK_EQ(vv, static_cast< gum::Size >(2));
  }

  GUM_TEST(NormalLimitsWithEmpiricalInConstructor) {
    gum::DiscretizedVariable< unsigned int > v("var",
                                               "a var",
                                               {1, 3, 5, 7},
                                               true);   // empirical is true

    CHECK_EQ(v.toString(), "var:Discretized(<(1;3[,[3;5[,[5;7)>)");

    gum::Size vv = static_cast< gum::Size >(0);

    GUM_CHECK_ASSERT_THROWS_NOTHING(vv = v["0"]);
    CHECK_EQ(vv, static_cast< gum::Size >(0));

    GUM_CHECK_ASSERT_THROWS_NOTHING(vv = v["1"]);
    CHECK_EQ(vv, static_cast< gum::Size >(0));

    GUM_CHECK_ASSERT_THROWS_NOTHING(vv = v["2"]);
    CHECK_EQ(vv, static_cast< gum::Size >(0));

    GUM_CHECK_ASSERT_THROWS_NOTHING(vv = v["3"]);
    CHECK_EQ(vv, static_cast< gum::Size >(1));

    GUM_CHECK_ASSERT_THROWS_NOTHING(vv = v["4"]);
    CHECK_EQ(vv, static_cast< gum::Size >(1));

    GUM_CHECK_ASSERT_THROWS_NOTHING(vv = v["5"]);
    CHECK_EQ(vv, static_cast< gum::Size >(2));

    GUM_CHECK_ASSERT_THROWS_NOTHING(vv = v["6"]);
    CHECK_EQ(vv, static_cast< gum::Size >(2));

    GUM_CHECK_ASSERT_THROWS_NOTHING(vv = v["7"]);
    CHECK_EQ(vv, static_cast< gum::Size >(2));

    GUM_CHECK_ASSERT_THROWS_NOTHING(vv = v["8"]);
    CHECK_EQ(vv, static_cast< gum::Size >(2));
  }

  GUM_TEST(NormalLimitsWithNoEmpiricalInConstructor) {
    gum::DiscretizedVariable< unsigned int > v("var",
                                               "a var",
                                               {1, 3, 5, 7});   // empirical is false

    CHECK_EQ(v.toString(), "var:Discretized(<[1;3[,[3;5[,[5;7]>)");

    auto vv = static_cast< gum::Size >(0);

    CHECK_THROWS_AS(vv = v["0"], gum::OutOfBounds&);

    GUM_CHECK_ASSERT_THROWS_NOTHING(vv = v["1"]);
    CHECK_EQ(vv, static_cast< gum::Size >(0));

    GUM_CHECK_ASSERT_THROWS_NOTHING(vv = v["2"]);
    CHECK_EQ(vv, static_cast< gum::Size >(0));

    GUM_CHECK_ASSERT_THROWS_NOTHING(vv = v["3"]);
    CHECK_EQ(vv, static_cast< gum::Size >(1));

    GUM_CHECK_ASSERT_THROWS_NOTHING(vv = v["4"]);
    CHECK_EQ(vv, static_cast< gum::Size >(1));

    GUM_CHECK_ASSERT_THROWS_NOTHING(vv = v["5"]);
    CHECK_EQ(vv, static_cast< gum::Size >(2));

    GUM_CHECK_ASSERT_THROWS_NOTHING(vv = v["6"]);
    CHECK_EQ(vv, static_cast< gum::Size >(2));

    GUM_CHECK_ASSERT_THROWS_NOTHING(vv = v["7"]);
    CHECK_EQ(vv, static_cast< gum::Size >(2));

    CHECK_THROWS_AS(vv = v["8"], gum::OutOfBounds&);
  }

  GUM_TEST(OrderTicks) {
    for (int i = 1; i < 7; i++)
      for (int j = 1; j < 7; j++)
        for (int k = 1; k < 7; k++)
          for (int l = 1; l < 7; l++)
            for (int m = 1; m < 7; m++)
              for (int n = 1; n < 7; n++) {
                if ((i + j + k + l + m + n == 21) && (i * j * k * l * m * n == 720)) {
                  gum::DiscretizedVariable< int > d("d", "Discretized variable");
                  d.addTick(i).addTick(j).addTick(k).addTick(l).addTick(m).addTick(n);
                  CHECK_EQ(d.domainSize(), static_cast< gum::Size >(5));
                  CHECK_EQ(d.toString(), "d:Discretized(<[1;2[,[2;3[,[3;4[,[4;5[,[5;6]>)");
                  int s = 1;
                  for (auto tick: d.ticks()) {
                    CHECK_EQ(tick, s++);
                  }
                }
              }
  }

  GUM_TEST(FloatLimits) {
    gum::DiscretizedVariable< double > d("d", "Discretized variable");
    d.addTick(3.1).addTick(2.0).addTick(4.0);

    GUM_CHECK_ASSERT_THROWS_NOTHING(d["2.5"]);
    CHECK_THROWS_AS(d["0.5"], const gum::OutOfBounds&);
    CHECK_THROWS_AS(d["4.5"], const gum::OutOfBounds&);

    d.setEmpirical(true);

    GUM_CHECK_ASSERT_THROWS_NOTHING(d["2.5"]);
    GUM_CHECK_ASSERT_THROWS_NOTHING(d["0.5"]);
    GUM_CHECK_ASSERT_THROWS_NOTHING(d["4.5"]);
  }

  GUM_TEST(FloatLimitsEmpirical) {
    gum::DiscretizedVariable< double > d("d", "Discretized variable");
    d.addTick(3.1).addTick(2.0).addTick(4.0);

    d.setEmpirical(true);

    GUM_CHECK_ASSERT_THROWS_NOTHING(d["2.5"]);
    GUM_CHECK_ASSERT_THROWS_NOTHING(d["0.5"]);
    GUM_CHECK_ASSERT_THROWS_NOTHING(d["4.5"]);
  }

  GUM_TEST(Numerical) {
    gum::DiscretizedVariable< double > d("d", "Discretized variable");
    d.addTick(3.1).addTick(2.0).addTick(4.0);

    CHECK_EQ(d.numerical(0), (2.0 + 3.1) / 2);
    CHECK_EQ(d.numerical(1), (4.0 + 3.1) / 2);
  }

  GUM_TEST(CopyEmptyVariableWithZeros) {
    gum::DiscretizedVariable< double > source("angle", "");

    auto copy = source;

    CHECK_NOTHROW(copy.addTick(0));
    CHECK_NOTHROW(copy.addTick(90));
    CHECK_NOTHROW(copy.addTick(180));

    CHECK_EQ(copy.domainSize(), 2u);
    CHECK_EQ(copy.toString(), "angle:Discretized(<[0;90[,[90;180]>)");
    CHECK(!copy.empty());
    CHECK_EQ(copy["[0,90["], static_cast< gum::Size >(0));
    CHECK_EQ(copy.index("[0,90["), static_cast< gum::Size >(0));
  }

  GUM_TEST(CopyEmptyVariableWithoutZeros) {
    gum::DiscretizedVariable< double > source("angle", "");
    auto                               copy = source;

    CHECK_NOTHROW(copy.addTick(1));
    CHECK_NOTHROW(copy.addTick(90));
    CHECK_NOTHROW(copy.addTick(180));

    CHECK_EQ(copy.domainSize(), 2u);
    CHECK_EQ(copy.toString(), "angle:Discretized(<[1;90[,[90;180]>)");
    CHECK(!copy.empty());
  }

  GUM_TEST(IsNumerical) {
    gum::DiscretizedVariable< double > var("var", "var");
    var.addTick(0.0).addTick(1.0).addTick(2.0);
    CHECK(var.isNumerical());
  }

  GUM_TEST(CopyPreservesEmpirical) {
    gum::DiscretizedVariable< double > src("x", "");
    src.addTick(0.0).addTick(1.0).addTick(2.0);
    src.setEmpirical(true);

    gum::DiscretizedVariable< double > byCopy(src);
    CHECK(byCopy.isEmpirical());

    gum::DiscretizedVariable< double > byAssign("y", "");
    byAssign.addTick(0.0).addTick(1.0);
    byAssign = src;
    CHECK(byAssign.isEmpirical());

    src.setEmpirical(false);
    gum::DiscretizedVariable< double > byCopyFalse(src);
    CHECK_FALSE(byCopyFalse.isEmpirical());
  }

  GUM_TEST(DuplicateTicksRefused) {
    CHECK_THROWS_AS(gum::DiscretizedVariable< double >("d", "", {5.0, 1.0, 9.0, 1.0}),
                    const gum::DuplicateElement&);
    CHECK_THROWS_AS(gum::DiscretizedVariable< double >("d", "", {5.0, 1.0, 9.0, 1.0}, true),
                    const gum::DuplicateElement&);
    CHECK_THROWS_AS(gum::DiscretizedVariable< float >("d", "", {1.5f, 2.5f, 1.5f}),
                    const gum::DuplicateElement&);
    // the ticks are still sorted
    gum::DiscretizedVariable< double > d("d", "", {5.0, 1.0, 9.0});
    CHECK_EQ(d.ticks(), std::vector< double >{1.0, 5.0, 9.0});
  }

  GUM_TEST(EqualityOfDifferentTypesOfTicks) {
    // a DiscretizedVariable<float> and a DiscretizedVariable<double> are compared by their values
    const gum::DiscretizedVariable< float >  f("x", "", {0.5f, 1.5f, 2.5f});
    const gum::DiscretizedVariable< double > d("x", "", {0.5, 1.5, 2.5});
    CHECK(f == d);
    CHECK(d == f);

    const gum::DiscretizedVariable< double > other("x", "", {0.5, 1.5, 3.5});
    CHECK(f != other);
    CHECK(other != f);

    // 0.1f is not 0.1
    const gum::DiscretizedVariable< float >  f1("x", "", {0.1f, 1.0f});
    const gum::DiscretizedVariable< double > d1("x", "", {0.1, 1.0});
    CHECK(f1 != d1);

    // the empirical flag is part of the domain
    const gum::DiscretizedVariable< float > empirical("x", "", {0.5f, 1.5f, 2.5f}, true);
    CHECK(empirical != d);
  }

  GUM_TEST(IndexOfAnInterval) {
    gum::DiscretizedVariable< double > d("d", "", {0.0, 0.7, 1e-3 + 1.0, 2.5});
    gum::DiscretizedVariable< float >  f("f", "", {0.0f, 0.7f, 2.5f});
    const auto                         check = [&] {
      for (gum::Idx i = 0; i < d.domainSize(); ++i)
        CHECK_EQ(d.index(d.label(i)), i);
      CHECK_EQ(d.index("[0;0.7["), gum::Idx(0));
      CHECK_EQ(d.index(" ( 0.7 , 1.001 ] "), gum::Idx(1));
      CHECK_EQ(f.index("[0.7;2.5]"), gum::Idx(1));
      for (const std::string bad: {"",
                                   "[",
                                   "[]",
                                   "[;]",
                                   ";",
                                   "[0;0.7",
                                   "0;0.7]",
                                   "[0;0.7]x",
                                   "[0:0.7]",
                                   "[0;0,7]",
                                   "[0;0.7;1.001]"}) {
        INFO(bad);
        CHECK_THROWS_AS(d.index(bad), const gum::NotFound&);
      }
    };
    check();

    DecimalCommaLocaleGuard locale;
    if (locale.active()) check();
  }
}   // namespace gum_tests
