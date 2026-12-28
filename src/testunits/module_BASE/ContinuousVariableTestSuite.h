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
#include <regex>
#include <sstream>
#include <string>

#include <agrum/base/variables/continuousVariable.h>

#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

namespace gum_tests {

  struct ContinuousVariableTestSuite {
    public:
    // namespace gum_tests
  };

  GUM_TEST(_constructors) {
    gum::ContinuousVariable<> var1("x1", "");
    CHECK_EQ(var1.upperBound(), std::numeric_limits< double >::infinity());
    CHECK_EQ(var1.lowerBound(), -std::numeric_limits< double >::infinity());

    gum::ContinuousVariable<> var2("x2", "", -10, 10);
    CHECK_EQ(var2.lowerBound(), -10.0f);
    CHECK_EQ(var2.upperBound(), 10.0f);

    gum::ContinuousVariable<> var3(var2);
    CHECK_EQ(var3.lowerBound(), -10.0f);
    CHECK_EQ(var3.upperBound(), 10.0f);

    gum::ContinuousVariable< double > var4(var3);
    CHECK_EQ(var4.lowerBound(), -10.0);
    CHECK_EQ(var4.upperBound(), 10.0);

    gum::ContinuousVariable< double > var5(std::move(var4));
    CHECK_EQ(var4.lowerBound(), -10.0);
    CHECK_EQ(var4.upperBound(), 10.0);

    gum::ContinuousVariable< double >* var6 = var5.clone();
    CHECK_EQ(var6->lowerBound(), -10.0);
    CHECK_EQ(var6->upperBound(), 10.0);
    delete var6;

    var3 = var1;
    CHECK_EQ(var3.upperBound(), std::numeric_limits< double >::infinity());
    CHECK_EQ(var3.lowerBound(), -std::numeric_limits< double >::infinity());

    var3 = var5;
    CHECK_EQ(var3.lowerBound(), -10.0f);
    CHECK_EQ(var3.upperBound(), 10.0f);

    var4.setUpperBound(5);
    var4.setLowerBound(0);
    CHECK_EQ(var4.lowerBound(), 0.0);
    CHECK_EQ(var4.upperBound(), 5.0);
    var4 = std::move(var5);
    CHECK_EQ(var4.lowerBound(), -10.0);
    CHECK_EQ(var4.upperBound(), 10.0);
  }

  GUM_TEST(_methods) {
    gum::ContinuousVariable<> var1("x1", "");
    CHECK_EQ(var1.upperBound(), std::numeric_limits< double >::infinity());
    CHECK_EQ(var1.lowerBound(), -std::numeric_limits< double >::infinity());

    gum::ContinuousVariable<> var2("x2", "xxx", -10, 10);
    CHECK_EQ(var2.lowerBound(), -10.0f);
    CHECK_EQ(var2.upperBound(), 10.0f);

    CHECK_EQ(var1["44"], 44.0f);
    CHECK_EQ(var2["4"], 4.0f);
    CHECK_THROWS_AS(var2["44"], const gum::OutOfBounds&);
    CHECK_THROWS_AS(var2["4xx"], const gum::TypeError&);
    CHECK_EQ(var2[" \t\t4\t  "], 4.0f);

    CHECK_THROWS_AS(var2.setLowerBound(44.0f), const gum::OutOfBounds&);
    var2.setLowerBound(4);
    CHECK_EQ(var2.lowerBound(), 4.0f);
    CHECK_EQ(var2.upperBound(), 10.0f);

    CHECK_THROWS_AS(var2.setUpperBound(2.0f), const gum::OutOfBounds&);
    var2.setUpperBound(8.5f);
    CHECK_EQ(var2.lowerBound(), 4.0f);
    CHECK_EQ(var2.upperBound(), 8.5f);

    CHECK_EQ(var2.varType(), gum::VarType::CONTINUOUS);
    CHECK_EQ(std::stof(var2.label(4.5)), 4.5f);
    CHECK_THROWS_AS(var2.label(10.0f), const gum::OutOfBounds&);
    CHECK(var2.belongs(5.6f));
    CHECK(!var2.belongs(15.6f));

    auto domain = var2.domain();
    /*
    std::string regexp = "\\[([0-9.\\-]+);([0-9.\\-]+)\\]";
    std::regex  reg(regexp);
    std::smatch match;
    CHECK(std::regex_match(domain, match, reg));
    CHECK_EQ(std::stof(match[1]), 4.0f);
    CHECK_EQ(std::stof(match[2]), 8.5f);
    */
    CHECK_EQ(domain, "[4;8.5]");

    CHECK_EQ(var2.toString(), ("x2" + domain));
    CHECK_EQ(var2.toStringWithDescription(), var2.description() + domain);
  }

  GUM_TEST(NumbersReadFromTexts) {
    const gum::ContinuousVariable< double > x("x", "");
    const gum::ContinuousVariable< float >  y("y", "");
    const auto                              check = [&] {
      CHECK_EQ(x["0.5"], 0.5);
      CHECK_EQ(x[" +1.5e2 "], 150.0);
      CHECK_EQ(y["0.7"], 0.7f);
      CHECK_THROWS_AS(x["0,5"], const gum::TypeError&);
      CHECK_THROWS_AS(x[""], const gum::TypeError&);
      CHECK_THROWS_AS(y["1.5 2"], const gum::TypeError&);
      CHECK_THROWS_AS(x["1e400"], const gum::OutOfBounds&);
      CHECK_THROWS_AS(x["1e-400"], const gum::OutOfBounds&);
      CHECK_THROWS_AS(y["-1e300"], const gum::OutOfBounds&);
    };
    check();

    DecimalCommaLocaleGuard locale;
    if (locale.active()) check();
  }
}   // namespace gum_tests
