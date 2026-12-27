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


#include <iostream>
#include <sstream>
#include <string>

#include <agrum/base/variables/numericalDiscreteVariable.h>

#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

namespace gum_tests {

  struct NumericalDiscreteVariableTestSuite {
    public:
    // namespace gum_tests


    // LOW-4: index() with non-numeric string must throw NotFound, not std::exception
  };

  GUM_TEST(All) {
    gum::NumericalDiscreteVariable var1("var1", "this is var1");
    gum::NumericalDiscreteVariable var2("var2", "this is var2", {1.0, 9.45, 7.0});

    CHECK_EQ(var1.domainSize(), static_cast< gum::Size >(0));
    const auto& vect1 = var1.numericalDomain();
    CHECK_EQ(vect1.size(), (gum::Size) static_cast< gum::Size >(0));
    CHECK_EQ(var2.domainSize(), static_cast< gum::Size >(3));
    const auto& vect2 = var2.numericalDomain();
    CHECK_EQ(vect2[0], 1.0);
    CHECK_EQ(vect2[1], 7.0);
    CHECK_EQ(vect2[2], 9.45);

    gum::NumericalDiscreteVariable var3(var2);
    CHECK_EQ(var3.domainSize(), static_cast< gum::Size >(3));
    const auto& vect3 = var3.numericalDomain();
    CHECK_EQ(vect3[0], 1.0);
    CHECK_EQ(vect3[1], 7.0);
    CHECK_EQ(vect3[2], 9.45);

    gum::NumericalDiscreteVariable var4(std::move(var3));
    CHECK_EQ(var4.domainSize(), static_cast< gum::Size >(3));
    const auto& vect4 = var4.numericalDomain();
    CHECK_EQ(vect4[0], 1.0);
    CHECK_EQ(vect4[1], 7.0);
    CHECK_EQ(vect4[2], 9.45);
    CHECK(vect3.empty());
    CHECK_EQ(var3.domainSize(), static_cast< gum::Size >(0));

    gum::NumericalDiscreteVariable* var5 = var4.clone();
    CHECK_EQ(var5->domainSize(), static_cast< gum::Size >(3));
    const auto& vect5 = var5->numericalDomain();
    CHECK_EQ(vect5[0], 1.0);
    CHECK_EQ(vect5[1], 7.0);
    CHECK_EQ(vect5[2], 9.45);

    gum::NumericalDiscreteVariable var6("var6", "", {-2, -1, 4.25, 8});
    gum::NumericalDiscreteVariable var7 = var2;
    CHECK_EQ(var7.domainSize(), static_cast< gum::Size >(3));
    var7 = var6;
    CHECK_EQ(var7.domainSize(), static_cast< gum::Size >(4));
    const auto& vect7 = var7.numericalDomain();
    CHECK_EQ(vect7[0], -2);
    CHECK_EQ(vect7[1], -1);
    CHECK_EQ(vect7[2], 4.25);
    CHECK_EQ(vect7[3], 8);

    var3 = std::move(var7);
    CHECK_EQ(vect3[0], -2);
    CHECK_EQ(vect3[1], -1);
    CHECK_EQ(vect3[2], 4.25);
    CHECK_EQ(vect3[3], 8);
    CHECK_EQ(var7.domainSize(), static_cast< gum::Size >(0));

    CHECK_NE(var7, var6);
    CHECK_EQ(var3, var6);

    CHECK_EQ(var3.varType(), gum::VarType::NUMERICAL);
    CHECK_THROWS_AS(var3.index("0"), const gum::NotFound&);
    GUM_CHECK_ASSERT_THROWS_NOTHING(var3.index("-1"));
    CHECK_EQ(var3.index("-2"), gum::Idx(0));
    CHECK_EQ(var3.index("-1"), gum::Idx(1));
    CHECK_EQ(var3.index("4.25"), gum::Idx(2));
    CHECK_EQ(var3.index("8"), gum::Idx(3));
    CHECK_EQ(var3.index("  8.0  "), gum::Idx(3));
    CHECK_EQ(var3.index("  8"), gum::Idx(3));

    CHECK_EQ(var3.label(0), "-2");
    CHECK_EQ(var3.label(1), "-1");
    CHECK_EQ(var3.label(2), "4.25");
    CHECK_EQ(var3.label(3), "8");
    CHECK_THROWS_AS(var3.label(4), const gum::OutOfBounds&);

    CHECK_EQ(var3.numerical(0), -2.0);
    CHECK_EQ(var3.numerical(1), -1.0);
    CHECK_EQ(var3.numerical(2), 4.25);
    CHECK_EQ(var3.numerical(3), 8.0);
    CHECK_THROWS_AS(var3.numerical(4), const gum::OutOfBounds&);

    CHECK_EQ(var3.domain(), "{-2|-1|4.25|8}");
    CHECK_EQ(var1.domain(), "{}");

    var1.addValue(4.25);
    CHECK_EQ(vect1.size(), static_cast< gum::Size >(1));
    CHECK_EQ(vect1[0], 4.25);
    var1.addValue(8);
    CHECK_EQ(vect1.size(), static_cast< gum::Size >(2));
    CHECK_EQ(vect1[0], 4.25);
    CHECK_EQ(vect1[1], 8);
    var1.addValue(6);
    CHECK_EQ(vect1.size(), static_cast< gum::Size >(3));
    CHECK_EQ(vect1[0], 4.25);
    CHECK_EQ(vect1[1], 6);
    CHECK_EQ(vect1[2], 8);
    var1.addValue(2);
    CHECK_EQ(vect1.size(), static_cast< gum::Size >(4));
    CHECK_EQ(vect1[0], 2);
    CHECK_EQ(vect1[1], 4.25);
    CHECK_EQ(vect1[2], 6);
    CHECK_EQ(vect1[3], 8);
    CHECK_THROWS_AS(var1.addValue(2), const gum::DuplicateElement&);
    CHECK_THROWS_AS(var1.addValue(4.25), const gum::DuplicateElement&);
    CHECK_THROWS_AS(var1.addValue(6), const gum::DuplicateElement&);
    CHECK_THROWS_AS(var1.addValue(8), const gum::DuplicateElement&);

    var1.changeValue(6, 7);
    CHECK_EQ(vect1.size(), static_cast< gum::Size >(4));
    CHECK_EQ(vect1[0], 2);
    CHECK_EQ(vect1[1], 4.25);
    CHECK_EQ(vect1[2], 7);
    CHECK_EQ(vect1[3], 8);

    var1.changeValue(7, 3);
    CHECK_EQ(vect1.size(), static_cast< gum::Size >(4));
    CHECK_EQ(vect1[0], 2);
    CHECK_EQ(vect1[1], 3);
    CHECK_EQ(vect1[2], 4.25);
    CHECK_EQ(vect1[3], 8);

    var1.changeValue(3, 0);
    CHECK_EQ(vect1.size(), static_cast< gum::Size >(4));
    CHECK_EQ(vect1[0], 0);
    CHECK_EQ(vect1[1], 2);
    CHECK_EQ(vect1[2], 4.25);
    CHECK_EQ(vect1[3], 8);

    var1.changeValue(0, 10);
    CHECK_EQ(vect1.size(), static_cast< gum::Size >(4));
    CHECK_EQ(vect1[0], 2);
    CHECK_EQ(vect1[1], 4.25);
    CHECK_EQ(vect1[2], 8);
    CHECK_EQ(vect1[3], 10);

    var1.changeValue(4.25, 12.25);
    CHECK_EQ(vect1.size(), static_cast< gum::Size >(4));
    CHECK_EQ(vect1[0], 2);
    CHECK_EQ(vect1[1], 8);
    CHECK_EQ(vect1[2], 10);
    CHECK_EQ(vect1[3], 12.25);

    CHECK_THROWS_AS(var1.changeValue(12.25, 10), const gum::DuplicateElement&);
    CHECK_EQ(vect1.size(), static_cast< gum::Size >(4));
    CHECK_EQ(vect1[0], 2);
    CHECK_EQ(vect1[1], 8);
    CHECK_EQ(vect1[2], 10);
    CHECK_EQ(vect1[3], 12.25);

    CHECK_NOTHROW(var1.changeValue(22, 10));

    var1.eraseValue(8);
    CHECK_EQ(vect1.size(), static_cast< gum::Size >(3));
    CHECK_EQ(vect1[0], 2);
    CHECK_EQ(vect1[1], 10);
    CHECK_EQ(vect1[2], 12.25);

    GUM_CHECK_ASSERT_THROWS_NOTHING(var1.eraseValue(22));
    var1.eraseValue(2);
    CHECK_EQ(vect1.size(), static_cast< gum::Size >(2));
    CHECK_EQ(vect1[0], 10);
    CHECK_EQ(vect1[1], 12.25);
    var1.eraseValue(12.25);
    CHECK_EQ(vect1.size(), static_cast< gum::Size >(1));
    CHECK_EQ(vect1[0], 10);

    CHECK_EQ(var6.domainSize(), static_cast< gum::Size >(4));
    var6.eraseValues();
    CHECK_EQ(var6.domainSize(), static_cast< gum::Size >(0));

    delete var5;
  }

  GUM_TEST(SecondConstructor) {
    {
      gum::NumericalDiscreteVariable var("var", "this is var2", 0.0, 2.5, gum::Size(6));

      CHECK_EQ(var.domainSize(), static_cast< gum::Size >(6));
      const auto& vect = var.numericalDomain();
      CHECK_EQ(vect.size(), (gum::Size) static_cast< gum::Size >(6));
      CHECK_EQ(vect[0], 0.0);
      CHECK_EQ(vect[1], 0.5);
      CHECK_EQ(vect[2], 1.0);
      CHECK_EQ(vect[3], 1.5);
      CHECK_EQ(vect[4], 2.0);
      CHECK_EQ(vect[5], 2.5);
    }
    {
      gum::NumericalDiscreteVariable var("var", "this is var2", 0.0, 2.5, gum::Size(7));

      CHECK_EQ(var.domainSize(), static_cast< gum::Size >(7));
      const auto& vect = var.numericalDomain();
      CHECK_EQ(vect.size(), (gum::Size) static_cast< gum::Size >(7));
      CHECK_EQ(vect[0], 0.0);
      CHECK_EQ(vect[1], 0.4167);
      CHECK_EQ(vect[2], 0.8333);
      CHECK_EQ(vect[3], 1.25);
      CHECK_EQ(vect[4], 1.6667);
      CHECK_EQ(vect[5], 2.0833);
      CHECK_EQ(vect[6], 2.5);
    }
  }

  GUM_TEST(InfiniteValue) {
    CHECK_THROWS_AS(gum::NumericalDiscreteVariable(
                        "var",
                        "this is var2",
                        {-std::numeric_limits< double >::infinity(), 0.0, 2.5, 3.7, 4.9}),
                    const gum::DefaultInLabel&);
  }

  GUM_TEST(Positions) {
    gum::NumericalDiscreteVariable var("var", "this is var2", {-2.1, 0.0, 2.5, 3.7, 4.9});
    CHECK_EQ(var.closestIndex(-3.9), gum::Idx(0));
    CHECK_EQ(var.closestIndex(532.2), gum::Idx(4));
    CHECK_EQ(var.closestIndex(0), gum::Idx(1));
    CHECK_EQ(var.closestIndex(-2.05), gum::Idx(0));
    CHECK_EQ(var.closestIndex(-0.05), gum::Idx(1));
    CHECK_EQ(var.closestIndex(-1.05), gum::Idx(0));   // arbitrary
    CHECK_EQ(var.closestIndex(4.8), gum::Idx(4));
    CHECK_EQ(var.closestIndex(3.8), gum::Idx(3));
    CHECK_EQ(var.closestIndex(4.3), gum::Idx(3));     // arbitrary

    gum::NumericalDiscreteVariable v("v", "v", 4, 14, 300);
    CHECK_EQ(v.closestLabel(9.0), "8.9833");
    CHECK_EQ(v.closestLabel(8.983), "8.9833");
    CHECK_EQ(v.closestLabel(8.984), "8.9833");
    CHECK_EQ(v.closestLabel(8.9), "8.9164");
    CHECK_EQ(v.closestLabel(9.1), "9.0836");
    CHECK_EQ(v.closestLabel(1.0), "4");
    CHECK_EQ(v.closestLabel(15.0), "14");
  }

  GUM_TEST(IsNumerical) {
    gum::NumericalDiscreteVariable var("var", "var", {0.0, 1.5, 3.0});
    CHECK(var.isNumerical());
  }

  GUM_TEST(IndexInvalidLabel) {
    gum::NumericalDiscreteVariable var("var", "var", {0.0, 1.5, 3.0});
    CHECK_THROWS_AS(var.index("abc"), const gum::NotFound&);
    CHECK_THROWS_AS(var.index(""), const gum::NotFound&);
    // valid label still works
    CHECK_EQ(var.index("1.5"), gum::Idx(1));
  }

  GUM_TEST(DuplicateValuesRefused) {
    CHECK_THROWS_AS(gum::NumericalDiscreteVariable("var", "", {5.0, 1.0, 9.0, 1.0}),
                    const gum::DuplicateElement&);
    CHECK_THROWS_AS(gum::NumericalDiscreteVariable("var", "", {0.5, 0.5}),
                    const gum::DuplicateElement&);
    // the values are still sorted
    gum::NumericalDiscreteVariable var("var", "", {5.0, 1.0, 9.0});
    CHECK_EQ(var.numericalDomain(), std::vector< double >{1.0, 5.0, 9.0});
  }

  GUM_TEST(WholeLabelIsRead) {
    gum::NumericalDiscreteVariable var("var", "", {1.5, 2, 2.5});
    for (const std::string label: {"2", " 2", "2 \t", "+2", "2.0", "2e0", "0.2E1"})
      CHECK_EQ(var[label], gum::Idx(1));
    for (const std::string label: {"2,5",
                                   "2-3",
                                   "2 3",
                                   "2kg",
                                   "0x2",
                                   "inf",
                                   "nan",
                                   "-",
                                   "",
                                   " ",
                                   "1e400",
                                   "2.7",
                                   "99999999999999999999999"})
      CHECK_THROWS_AS(var[label], const gum::NotFound&);
  }
}   // namespace gum_tests
