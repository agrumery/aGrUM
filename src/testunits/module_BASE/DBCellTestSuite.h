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

#include <agrum/base/database/DBCell.h>

#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

namespace gum_tests {

  struct DBCellTestSuite {
    public:
    // namespace gum_tests
  };

  GUM_TEST(_cell1) {
    const std::vector< std::string > miss{"N/A", "???"};

    gum::learning::DBCell cell1;
    CHECK_EQ(cell1.type(), gum::learning::DBCell::EltType::MISSING);
    CHECK_THROWS_AS(cell1.integer(), const gum::TypeError&);
    CHECK_THROWS_AS(cell1.string(), const gum::TypeError&);
    CHECK_THROWS_AS(cell1.real(), const gum::TypeError&);
    CHECK_EQ(cell1.toString(miss), "N/A");

    gum::learning::DBCell cell2(3.5f);
    CHECK_EQ(cell2.type(), gum::learning::DBCell::EltType::REAL);
    CHECK_THROWS_AS(cell2.integer(), const gum::TypeError&);
    CHECK_THROWS_AS(cell2.string(), const gum::TypeError&);
    CHECK_EQ(cell2.isMissing(), false);
    CHECK_EQ(cell2.real(), 3.5f);
    CHECK_EQ(std::stof(cell2.toString(miss)), 3.5f);

    gum::learning::DBCell cell3(int(3));
    CHECK_EQ(cell3.type(), gum::learning::DBCell::EltType::INTEGER);
    CHECK_THROWS_AS(cell3.real(), const gum::TypeError&);
    CHECK_THROWS_AS(cell3.string(), const gum::TypeError&);
    CHECK_EQ(cell3.isMissing(), false);
    CHECK_EQ(cell3.integer(), 3);

    gum::learning::DBCell cell3b("toto");
    CHECK_EQ(cell3b.type(), gum::learning::DBCell::EltType::STRING);
    CHECK_THROWS_AS(cell3b.real(), const gum::TypeError&);
    CHECK_THROWS_AS(cell3b.integer(), const gum::TypeError&);
    CHECK_EQ(cell3b.isMissing(), false);
    CHECK_EQ(cell3b.string(), "toto");

    gum::learning::DBCell cell4(4);
    CHECK_EQ(cell4.type(), gum::learning::DBCell::EltType::INTEGER);
    CHECK_EQ(cell4.integer(), 4);

    gum::learning::DBCell cell5(cell4);
    CHECK_EQ(cell5.type(), gum::learning::DBCell::EltType::INTEGER);
    CHECK_EQ(cell5.integer(), 4);
    gum::learning::DBCell cell6(std::move(cell3));
    CHECK_EQ(cell6.type(), gum::learning::DBCell::EltType::INTEGER);
    CHECK_EQ(cell6.integer(), 3);

    cell2 = cell3;
    CHECK_EQ(cell3.type(), gum::learning::DBCell::EltType::INTEGER);
    CHECK_EQ(cell3.integer(), 3);
    cell3 = cell1;
    CHECK_EQ(cell3.type(), gum::learning::DBCell::EltType::MISSING);
    cell4 = 5.2f;
    CHECK_EQ(cell4.type(), gum::learning::DBCell::EltType::REAL);
    CHECK_EQ(cell4.real(), 5.2f);
    cell4 = 2;
    CHECK_EQ(cell4.type(), gum::learning::DBCell::EltType::INTEGER);
    CHECK_EQ(cell4.integer(), 2);
    cell4 = std::move(cell6);
    CHECK_EQ(cell4.type(), gum::learning::DBCell::EltType::INTEGER);
    CHECK_EQ(cell4.integer(), 3);

    cell4.convertType(gum::learning::DBCell::EltType::REAL);
    CHECK_EQ(cell4.type(), gum::learning::DBCell::EltType::REAL);
    CHECK_EQ(cell4.real(), 3.0f);
    cell4.convertType(gum::learning::DBCell::EltType::INTEGER);
    CHECK_EQ(cell4.type(), gum::learning::DBCell::EltType::INTEGER);
    CHECK_EQ(cell4.integer(), 3);
    cell4.convertType(gum::learning::DBCell::EltType::STRING);
    CHECK_EQ(cell4.type(), gum::learning::DBCell::EltType::STRING);
    CHECK_EQ(cell4.string(), "3");
    cell4.convertType(gum::learning::DBCell::EltType::INTEGER);
    CHECK_EQ(cell4.type(), gum::learning::DBCell::EltType::INTEGER);
    CHECK_EQ(cell4.integer(), 3);
    cell4.convertType(gum::learning::DBCell::EltType::INTEGER);
    CHECK_EQ(cell4.type(), gum::learning::DBCell::EltType::INTEGER);
    CHECK_EQ(cell4.integer(), 3);
    cell4.convertType(gum::learning::DBCell::EltType::MISSING);
    CHECK_EQ(cell4.type(), gum::learning::DBCell::EltType::MISSING);
    CHECK_THROWS_AS(cell4.real(), const gum::TypeError&);
    CHECK_THROWS_AS(cell4.integer(), const gum::TypeError&);
    CHECK_THROWS_AS(cell4.string(), const gum::TypeError&);

    cell4.setReal(4.5);
    CHECK_EQ(cell4.type(), gum::learning::DBCell::EltType::REAL);
    CHECK_EQ(cell4.real(), 4.5f);
    CHECK_EQ(cell4.convertType(gum::learning::DBCell::EltType::INTEGER), false);

    cell4.setReal(5);
    CHECK_EQ(cell4.type(), gum::learning::DBCell::EltType::REAL);
    CHECK_EQ(cell4.real(), 5.0f);
    cell4.setReal("55");
    CHECK_EQ(cell4.type(), gum::learning::DBCell::EltType::REAL);
    CHECK_EQ(cell4.real(), 55.0f);
    CHECK_THROWS_AS(cell4.setReal("toto"), const gum::TypeError&);
    CHECK_EQ(cell4.type(), gum::learning::DBCell::EltType::REAL);
    CHECK_EQ(cell4.real(), 55.0f);
    CHECK_THROWS_AS(cell4.setReal("3.4toto"), const gum::TypeError&);
    CHECK_EQ(cell4.type(), gum::learning::DBCell::EltType::REAL);
    CHECK_EQ(cell4.real(), 55.0f);

    cell4.setInteger(6);
    CHECK_EQ(cell4.type(), gum::learning::DBCell::EltType::INTEGER);
    CHECK_EQ(cell4.integer(), 6);
    cell4.setInteger("55");
    CHECK_EQ(cell4.type(), gum::learning::DBCell::EltType::INTEGER);
    CHECK_EQ(cell4.integer(), 55);

    CHECK_EQ(cell4.toString(miss), "55");

    cell4.setString("titi");
    CHECK_EQ(cell4.type(), gum::learning::DBCell::EltType::STRING);
    CHECK_EQ(cell4.string(), "titi");
    CHECK_EQ(cell4.toString(miss), "titi");

    CHECK_EQ(gum::learning::DBCell::string(0), "toto");
    CHECK_EQ(gum::learning::DBCell::string(2), "titi");
    CHECK_EQ(cell4.stringIndex(), 2);

    cell4.setMissingState();
    CHECK_EQ(cell4.type(), gum::learning::DBCell::EltType::MISSING);
    CHECK_THROWS_AS(cell4.integer(), const gum::TypeError&);
    CHECK_THROWS_AS(cell4.string(), const gum::TypeError&);
    CHECK_THROWS_AS(cell4.real(), const gum::TypeError&);
  }

  GUM_TEST(NumbersRecognized) {
    for (const std::string str: {"0", "12", "-3", " 12 ", "\t12\r\n", "\n-3"}) {
      CHECK_MESSAGE(gum::learning::DBCell::isInteger(str), str);
      CHECK_MESSAGE(gum::learning::DBCell::isReal(str), str);
    }
    for (const std::string str: {"1.5", "-1.5", ".5", "5.", "1e3", "-1.5e-3", "2E-10", "1e+16"}) {
      CHECK_FALSE_MESSAGE(gum::learning::DBCell::isInteger(str), str);
      CHECK_MESSAGE(gum::learning::DBCell::isReal(str), str);
    }
    for (const std::string str:
         {"",  " \t\r\n", "- 1", "1 2",    "-",     ".", "-.", "--1", "1-2", "2020-01-01", "1-",
          "e", "1e",      "1e-", "1e-2-3", "1.2.3", "+", "+5", "1e+", "1+2", "1e+-2"}) {
      CHECK_FALSE_MESSAGE(gum::learning::DBCell::isInteger(str), str);
      CHECK_FALSE_MESSAGE(gum::learning::DBCell::isReal(str), str);
    }
  }

  GUM_TEST(NumbersOutOfBounds) {
    using gum::learning::DBCell;
    using EltType = DBCell::EltType;
    const std::vector< std::string > missing{"?", "1e301"};
    const auto                       check = [&](const std::string& str, EltType type) {
      CHECK_EQ(DBCell::inducedTypeFromString(str, missing), type);
      CHECK_EQ(DBCell::inducedCellFromString(str, missing).type(), type);
    };
    check("2147483647", EltType::INTEGER);
    check("-2147483648", EltType::INTEGER);
    check("1e-60", EltType::REAL);
    check("1e301", EltType::MISSING);

    // the numbers that do not fit in an int or a float stay strings
    for (const std::string str: {"2147483648", "-2147483649", "99999999999999999999999", "1e300"}) {
      check(str, EltType::STRING);
      CHECK_EQ(DBCell::inducedCellFromString(str, missing).string(), str);
      DBCell cell(str);
      CHECK_THROWS_AS(cell.setInteger(str), const gum::TypeError&);
      CHECK(!cell.convertType(EltType::INTEGER));
      CHECK_EQ(cell.string(), str);
    }
    DBCell cell(std::string("-1e300"));
    CHECK_THROWS_AS(cell.setReal("-1e300"), const gum::TypeError&);
    CHECK(!cell.convertType(EltType::REAL));
    CHECK_EQ(cell.string(), "-1e300");

    cell.setReal("1e-60");
    CHECK_EQ(cell.real(), 0.0f);
    cell.setReal(-2147483648.0f);
    CHECK(cell.convertType(EltType::INTEGER));
    CHECK_EQ(cell.integer(), std::numeric_limits< int >::min());
    for (const float x: {2147483648.0f, 1e20f, -1e20f, std::numeric_limits< float >::infinity()}) {
      cell.setReal(x);
      CHECK(!cell.convertType(EltType::INTEGER));
    }
  }

  GUM_TEST(DecimalCommaLocale) {
    DecimalCommaLocaleGuard locale;
    if (!locale.active()) return;

    gum::learning::DBCell cell;
    cell.setReal("0.5");
    CHECK_EQ(cell.real(), 0.5f);
    CHECK(cell.convertType(gum::learning::DBCell::EltType::STRING));
    CHECK_EQ(cell.string(), "0.5");
    CHECK(cell.convertType(gum::learning::DBCell::EltType::REAL));
    CHECK_EQ(cell.real(), 0.5f);
  }
}   // namespace gum_tests
