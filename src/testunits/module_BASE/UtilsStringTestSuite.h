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


#include <clocale>
#include <string>
#include <utility>
#include <vector>

#include <agrum/base/core/utils_string.h>
#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

namespace gum_tests {

  struct UtilsStringTestSuite {
    public:
    // namespace gum_tests
  };

  GUM_TEST(IsInteger) {
    CHECK(gum::isInteger("12"));
    CHECK(!gum::isInteger("foo"));
    CHECK(!gum::isInteger("12foo"));
    CHECK(!gum::isInteger("foo12"));
    CHECK(!gum::isInteger("foo12bar"));

    CHECK(gum::isInteger("+12"));
    CHECK(!gum::isInteger("1+2"));

    CHECK(gum::isInteger("-12"));
    CHECK(!gum::isInteger("1-2"));
  }

  GUM_TEST(isNumerical) {
    CHECK(gum::isNumerical("12"));
    CHECK(!gum::isNumerical("foo"));
    CHECK(!gum::isNumerical("12foo"));
    CHECK(!gum::isNumerical("foo12"));
    CHECK(!gum::isNumerical("foo12bar"));

    CHECK(gum::isNumerical("12.5"));
    CHECK(!gum::isNumerical("12.5foo"));
    CHECK(!gum::isNumerical("foo12.5"));
    CHECK(!gum::isNumerical("foo12.5bar"));

    CHECK(gum::isNumerical("+12"));
    CHECK(!gum::isNumerical("1+2"));

    CHECK(gum::isNumerical("-12"));
    CHECK(!gum::isNumerical("1-2"));

    CHECK(gum::isNumerical("-1.2"));
    CHECK(gum::isNumerical("1.2"));
    CHECK(gum::isNumerical("+1.2"));
    CHECK(gum::isNumerical("1.2e-8"));
  }

  GUM_TEST(ParseDecimal) {
    double res = 0;

    for (const auto& [s, expected]:
         std::vector< std::pair< std::string, double > >{{"0.5", 0.5},
                                                         {"-2.25", -2.25},
                                                         {".5", 0.5},
                                                         {"1e-3", 1e-3},
                                                         {"+1.5E2", 150.0},
                                                         {"3", 3.0},
                                                         // subnormal numbers
                                                         {"4.9e-324", 4.9e-324},
                                                         {"1e-310", 1e-310},
                                                         {"-1e-310", -1e-310}}) {
      CHECK(gum::parseDecimal(s, res));
      CHECK_EQ(res, expected);
    }

    for (const auto* ko: {"",
                          "0,5",
                          "1.5x",
                          "0x10",
                          "nan",
                          "inf",
                          "1e999",
                          "1e-400",
                          "1e",
                          "--1",
                          "+-1",
                          "++1",
                          "+",
                          "1 2",
                          "1e-310e"}) {
      CHECK(!gum::parseDecimal(ko, res));
    }

    // the decimal separator of the locale of the program is ignored
    const std::string previous = std::setlocale(LC_NUMERIC, nullptr);
    if (std::setlocale(LC_NUMERIC, "fr_FR.UTF-8") != nullptr
        || std::setlocale(LC_NUMERIC, "de_DE.UTF-8") != nullptr) {
      CHECK(gum::parseDecimal("0.25", res));
      CHECK_EQ(res, 0.25);
      CHECK(!gum::parseDecimal("0,25", res));
    }
    std::setlocale(LC_NUMERIC, previous.c_str());
  }

  GUM_TEST(ParseDecimalOfARefusedNumber) {
    const double inf = std::numeric_limits< double >::infinity();
    double       res = 0;
    for (const auto& [s, expected]:
         std::vector< std::pair< std::string, double > >{{"1e400", inf},
                                                         {"-1e400", -inf},
                                                         {"1e-400", 0.0},
                                                         {"-0.001e-400", 0.0}}) {
      INFO(s);
      CHECK(!gum::parseDecimal(s, res));
      CHECK_EQ(res, expected);
    }
    for (const std::string s: {"", "0,5", "1.5x", "inf", "1e", " 1"}) {
      INFO(s);
      res = 0;
      CHECK(!gum::parseDecimal(s, res));
      CHECK(std::isnan(res));
    }
    for (const std::string s: {"0", "-0", "0.00", "0e5", ".0e-400"}) {
      INFO(s);
      CHECK(gum::parseDecimal(s, res));
      CHECK_EQ(res, 0.0);
    }
    for (const std::string s: {"0x10", "inf", "nan"})
      CHECK(!gum::isNumerical(s));
  }

  GUM_TEST(ParseFloatLabel) {
    float res = 5.0f;
    for (const std::string s: {"1e300", "-1e300", "1e400", "1,5", "", "abc"}) {
      INFO(s);
      CHECK(!gum::parseFloatLabel(s, res));
      CHECK_EQ(res, 5.0f);
    }
    CHECK(gum::parseFloatLabel(" +0.7 ", res));
    CHECK_EQ(res, 0.7f);
    CHECK(gum::parseFloatLabel("1e-60", res));
    CHECK_EQ(res, 0.0f);
    CHECK_EQ(gum::compact_tostr(2.5), "2.5");
    CHECK_EQ(gum::compact_tostr(1.23456789), "1.234568");
    CHECK_EQ(gum::compact_tostr(-1e20), "-1e+20");
  }

  GUM_TEST(ParseDecimals) {
    CHECK_EQ(gum::parseDecimals("0.5 1e-3\t -2"), std::vector< double >{0.5, 1e-3, -2.0});
    CHECK(gum::parseDecimals("").empty());
    CHECK(gum::parseDecimals(" \t ").empty());
    CHECK_THROWS_AS(gum::parseDecimals("1 x"), gum::InvalidArgument);
    CHECK_THROWS_AS(gum::parseDecimals("0,25"), gum::InvalidArgument);

    // the decimal separator of the locale of the program is ignored
    DecimalCommaLocaleGuard locale;
    if (!locale.active()) {
      MESSAGE("no locale with a decimal comma installed: test skipped");
      return;
    }
    CHECK_EQ(gum::parseDecimals("0.25 1.5"), std::vector< double >{0.25, 1.5});
  }

  GUM_TEST(IsIntegerWithResult) {
    int res;
    CHECK(gum::isIntegerWithResult("12", &res));
    CHECK_EQ(res, 12);
    CHECK(!gum::isIntegerWithResult("foo", &res));
    CHECK(!gum::isIntegerWithResult("12foo", &res));
    CHECK(!gum::isIntegerWithResult("foo12", &res));
    CHECK(!gum::isIntegerWithResult("foo12bar", &res));

    CHECK(gum::isIntegerWithResult("+12", &res));
    CHECK_EQ(res, 12);
    CHECK(!gum::isIntegerWithResult("1+2", &res));

    CHECK(gum::isIntegerWithResult("-12", &res));
    CHECK_EQ(res, -12);
    CHECK(!gum::isIntegerWithResult("1-2", &res));

    // a sign alone, two signs or a value out of the range of an int are not integers, and res is
    // left unchanged
    res = 7;
    for (const char* bad:
         {"", "+", "-", "+-1", "--1", "2147483648", "-2147483649", "99999999999"}) {
      CHECK_MESSAGE(!gum::isIntegerWithResult(bad, &res), bad);
      CHECK_MESSAGE(!gum::isInteger(bad), bad);
    }
    CHECK_EQ(res, 7);
    CHECK(gum::isIntegerWithResult("2147483647", &res));
    CHECK_EQ(res, 2147483647);
    CHECK(gum::isIntegerWithResult("-2147483648", &res));
    CHECK_EQ(res, -2147483648);
  }

  GUM_TEST(isNumericalWithResWithResult) {
    double res;
    CHECK(gum::isNumericalWithResult("12", &res));
    CHECK_EQ(res, 12.0);
    CHECK(!gum::isNumericalWithResult("foo", &res));
    CHECK(!gum::isNumericalWithResult("12foo", &res));
    CHECK(!gum::isNumericalWithResult("foo12", &res));
    CHECK(!gum::isNumericalWithResult("foo12bar", &res));

    CHECK(gum::isNumericalWithResult("12.5", &res));
    CHECK_EQ(res, 12.5);
    CHECK(!gum::isNumericalWithResult("12.5foo", &res));
    CHECK(!gum::isNumericalWithResult("foo12.5", &res));
    CHECK(!gum::isNumericalWithResult("foo12.5bar", &res));

    CHECK(gum::isNumericalWithResult("+12", &res));
    CHECK_EQ(res, 12.0);
    CHECK(!gum::isNumericalWithResult("1+2", &res));

    CHECK(gum::isNumericalWithResult("-12", &res));
    CHECK_EQ(res, -12.0);
    CHECK(!gum::isNumericalWithResult("1-2", &res));

    CHECK(gum::isNumericalWithResult("-1.2", &res));
    CHECK(gum::isNumericalWithResult("1.2", &res));
    CHECK_EQ(res, 1.2);
    CHECK(gum::isNumericalWithResult("+1.2", &res));
    CHECK_EQ(res, 1.2);
    CHECK(gum::isNumericalWithResult("1.2e-8", &res));
    CHECK_EQ(res, 1.2e-8);
  }

  GUM_TEST(WithoutBlanks) {
    for (const std::string val: {"a b", " a b", "a b \t", "\r\n a b\n"})
      CHECK_EQ(gum::withoutBlanks(val), "a b");
    for (const std::string val: {"", " ", " \t\r\n"})
      CHECK(gum::withoutBlanks(val).empty());
  }

  GUM_TEST(ParseLabels) {
    double x = 0;
    long   n = 0;
    CHECK(gum::parseNumericalLabel(" -2.5\n", x));
    CHECK_EQ(x, -2.5);
    CHECK(!gum::parseNumericalLabel("2 5", x));

    // an integer is exact, even when a double is not
    CHECK(gum::parseIntegerLabel(" -12 ", n));
    CHECK_EQ(n, -12L);
    const long largest = std::numeric_limits< long >::max();
    CHECK(gum::parseIntegerLabel(std::to_string(largest), n));
    CHECK_EQ(n, largest);
    CHECK(gum::parseIntegerLabel("-2e3", n));
    CHECK_EQ(n, -2000L);
    for (const std::string label:
         {"2.7", "1e-3", "1e30", "99999999999999999999999", "2 5", "", " "})
      CHECK(!gum::parseIntegerLabel(label, n));
  }

  // the function did not end when the new text contained the old one
  GUM_TEST(Replace) {
    CHECK_EQ(gum::replace("a.b.c", ".", "-"), "a-b-c");
    CHECK_EQ(gum::replace("a.b.c", ".", ""), "abc");
    CHECK_EQ(gum::replace("abc", "x", "y"), "abc");
    CHECK_EQ(gum::replace("", "x", "y"), "");
    CHECK_EQ(gum::replace("abcb", "b", "bb"), "abbcbb");
    CHECK_EQ(gum::replace("abc", "b", "b"), "abc");
    CHECK_EQ(gum::replace("aaa", "aa", "b"), "ba");
    // the inserted texts are not searched again
    CHECK_EQ(gum::replace("aab", "ab", "b"), "ab");
    CHECK_EQ(gum::replace("abc", "", "x"), "abc");
  }
}   // namespace gum_tests
