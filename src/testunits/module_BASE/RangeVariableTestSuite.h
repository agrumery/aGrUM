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
#include <limits>
#include <sstream>
#include <string>

#include <agrum/base/variables/rangeVariable.h>

#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

namespace gum_tests {

  struct RangeVariableTestSuite {
    public:
    // namespace gum_tests
  };

  GUM_TEST(Copy) {
    gum::RangeVariable var1("var1", "this is var1");
    gum::RangeVariable var2("var2", "this is var2", 1, 4);

    gum::RangeVariable var3(var1);
    gum::RangeVariable var4("var4", "this is var4");
    GUM_CHECK_ASSERT_THROWS_NOTHING(var4 = var2);

    CHECK_EQ(var4.minVal(), var2.minVal());
    CHECK_EQ(var1.maxVal(), var3.maxVal());
    CHECK_NE(var4.minVal(), var1.minVal());
  }

  GUM_TEST(Labels) {
    gum::RangeVariable var1("var1", "this is var1");
    CHECK_EQ(var1.domainSize(), static_cast< gum::Size >(2));
    CHECK(!var1.empty());

    var1.setMinVal(1);
    var1.setMaxVal(0);
    CHECK(var1.empty());

    var1.setMaxVal(9);
    CHECK(!var1.empty());
    CHECK_EQ(var1.domainSize(), static_cast< gum::Size >(9));
    CHECK(var1.belongs(3L));
    CHECK(!var1.belongs(0L));
    CHECK(!var1.belongs(10L));

    var1.setMinVal(3);

    CHECK_EQ(var1.label(1), "4");
    CHECK_EQ(var1["4"], static_cast< gum::Idx >(1));

    gum::DiscreteVariable& v = var1;

    CHECK_EQ(v.label(1), "4");
    CHECK_EQ(v["4"], static_cast< gum::Idx >(1));

    std::stringstream s;
    s << v;
    CHECK_EQ(s.str(), "var1:Range([3,9])");
    CHECK_EQ(v.toString(), "var1:Range([3,9])");
  }

  GUM_TEST(Numerical) {
    gum::RangeVariable var1("var1", "this is var1", 10, 20);
    CHECK_EQ(var1.domainSize(), static_cast< gum::Size >(11));

    for (gum::Idx i = 0; i < var1.domainSize(); i++) {
      CHECK_EQ(var1.numerical(i), var1.minVal() + i);
    }
  }

  GUM_TEST(IsNumerical) {
    gum::RangeVariable var("var", "var", 0, 5);
    CHECK(var.isNumerical());
  }

  GUM_TEST(NumberOfValues) {
    // Arrange & Act
    gum::RangeVariable var("var", "var", 4);   // an int literal: the number of values
    gum::RangeVariable empty("empty", "empty", 0);
    // Assert
    CHECK_EQ(var.minVal(), 0L);
    CHECK_EQ(var.maxVal(), 3L);
    CHECK_EQ(var.domainSize(), static_cast< gum::Size >(4));
    CHECK_EQ(var.toString(), "var:Range([0,3])");
    CHECK(empty.empty());
    CHECK_EQ(empty.domainSize(), static_cast< gum::Size >(0));
    CHECK_THROWS_AS(gum::RangeVariable("big", "big", std::numeric_limits< gum::Size >::max()),
                    gum::OutOfBounds);
  }

  GUM_TEST(WholeLabelIsRead) {
    gum::RangeVariable var("var", "", 0, 5);
    for (const std::string label: {"2", " 2", "2 \t", "+2", "2.0", "2e0", "0.2E1"})
      CHECK_EQ(var[label], gum::Idx(2));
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
