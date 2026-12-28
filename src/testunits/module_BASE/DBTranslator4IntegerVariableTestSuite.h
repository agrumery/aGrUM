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

#include <agrum/base/database/DBTranslator4IntegerVariable.h>

#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

namespace gum_tests {

  struct DBTranslator4IntegerVariableTestSuite {
    public:
    // namespace gum_tests
  };

  GUM_TEST(_trans1) {
    gum::IntegerVariable var("X1", "");
    var.addValue(1);
    var.addValue(3);
    var.addValue(10);
    var.addValue(12);

    gum::learning::DBTranslator4IntegerVariable translator(var);
    CHECK(translator.isLossless());
    GUM_CHECK_ASSERT_THROWS_NOTHING(translator.translate("1"));
    CHECK_EQ(translator.translate("1").discr_val, (std::size_t)0);
    CHECK_EQ(translator.translate("3").discr_val, (std::size_t)1);
    CHECK_EQ(translator.translate("10").discr_val, (std::size_t)2);
    CHECK_THROWS_AS(translator.translate("0"), const gum::UnknownLabelInDatabase&);
    CHECK_THROWS_AS(translator.translate("11"), const gum::UnknownLabelInDatabase&);
    CHECK_THROWS_AS(translator.translate("aaa"), const gum::TypeError&);

    CHECK_EQ(translator.missingValue().discr_val, std::numeric_limits< std::size_t >::max());

    GUM_CHECK_ASSERT_THROWS_NOTHING(translator.translate("12"));
    CHECK(translator.translateBack(gum::learning::DBTranslatedValue{std::size_t{0}}) == "1");
    CHECK(translator.translateBack(gum::learning::DBTranslatedValue{std::size_t{1}}) == "3");

    const auto& tr_var = *(translator.variable());
    int         good   = 1;
    try {
      const gum::IntegerVariable& xvar_discr = dynamic_cast< const gum::IntegerVariable& >(tr_var);
      CHECK_EQ(xvar_discr.domainSize(), static_cast< gum::Size >(4));
      CHECK_EQ(xvar_discr.label(0), "1");
      CHECK_EQ(xvar_discr.label(1), "3");
      CHECK_EQ(xvar_discr.label(2), "10");
      CHECK_EQ(xvar_discr.label(3), "12");
    } catch (std::bad_cast&) { good = 0; }
    CHECK_EQ(good, 1);

    std::vector< std::string >                  missing{"?", "N/A", "???"};
    gum::learning::DBTranslator4IntegerVariable translator2(var, missing);
    GUM_CHECK_ASSERT_THROWS_NOTHING(translator2.translate("1"));
    GUM_CHECK_ASSERT_THROWS_NOTHING(translator2.translate("12"));
    CHECK_EQ(translator2.translate("1").discr_val, (std::size_t)0);
    CHECK_EQ(translator2.translate("3").discr_val, (std::size_t)1);
    CHECK((translator2.translate("N/A").discr_val) == (std::numeric_limits< std::size_t >::max()));
    CHECK_EQ(translator2.translate("?").discr_val, std::numeric_limits< std::size_t >::max());
    CHECK((translator2.translate("???").discr_val) == (std::numeric_limits< std::size_t >::max()));
    CHECK_THROWS_AS(translator2.translate("??"), const gum::TypeError&);
    CHECK_EQ(translator.translateBack(gum::learning::DBTranslatedValue{std::size_t{0}}), "1");
    CHECK_EQ(translator.translateBack(gum::learning::DBTranslatedValue{std::size_t{2}}), "10");

    gum::learning::DBTranslator4IntegerVariable translator3(var, missing, 4);
    GUM_CHECK_ASSERT_THROWS_NOTHING(translator3.translate("1"));
    GUM_CHECK_ASSERT_THROWS_NOTHING(translator3.translate("10"));
    CHECK_EQ(translator3.translate("1").discr_val, (std::size_t)0);
    CHECK_EQ(translator3.translate("3").discr_val, (std::size_t)1);
    CHECK((translator3.translate("N/A").discr_val) == (std::numeric_limits< std::size_t >::max()));
    CHECK_EQ(translator3.translate("?").discr_val, std::numeric_limits< std::size_t >::max());
    CHECK((translator3.translate("???").discr_val) == (std::numeric_limits< std::size_t >::max()));
    CHECK_THROWS_AS(translator3.translate("??"), const gum::TypeError&);
    CHECK_THROWS_AS(translator3.translate("a"), const gum::TypeError&);

    CHECK(translator3.translateBack(gum::learning::DBTranslatedValue{std::size_t{0}}) == "1");
    CHECK(translator3.translateBack(gum::learning::DBTranslatedValue{std::size_t{1}}) == "3");
    CHECK_THROWS_AS(translator3.translateBack(gum::learning::DBTranslatedValue{std::size_t{4}}),
                    const gum::UnknownLabelInDatabase&);
    CHECK((translator3.translateBack(
              gum::learning::DBTranslatedValue{std::numeric_limits< std::size_t >::max()}))
          == ("?"));

    CHECK_EQ(translator3.domainSize(), static_cast< gum::Size >(4));

    CHECK_THROWS_AS(gum::learning::DBTranslator4IntegerVariable translator4(var, missing, 1),
                    const gum::SizeError&);

    CHECK_EQ(translator3.variable()->toString(), "X1:Integer({1|3|10|12})");
    CHECK_EQ(translator3.domainSize(), static_cast< gum::Size >(4));
    CHECK(!translator3.hasEditableDictionary());
    translator3.setEditableDictionaryMode(true);
    CHECK(!translator3.hasEditableDictionary());
    CHECK(!translator3.needsReordering());
    CHECK(translator3.reorder().empty());
  }

  GUM_TEST(_trans2) {
    {
      gum::IntegerVariable var("X1", "");
      var.addValue(1);
      var.addValue(3);
      var.addValue(10);
      var.addValue(12);

      gum::learning::DBTranslator4IntegerVariable translator(var);
      CHECK_EQ(translator.translate("1").discr_val, (std::size_t)0);
      CHECK_EQ(translator.translate("12").discr_val, (std::size_t)3);
      CHECK((translator.translateBack(gum::learning::DBTranslatedValue{std::size_t{0}})) == ("1"));
      CHECK((translator.translateBack(gum::learning::DBTranslatedValue{std::size_t{1}})) == ("3"));
      CHECK((translator.translateBack(gum::learning::DBTranslatedValue{std::size_t{2}})) == ("10"));
      CHECK_EQ(translator.variable()->toString(), "X1:Integer({1|3|10|12})");

      CHECK((translator.translate(translator.translateBack(translator.translate("1"))).discr_val)
            == ((std::size_t)0));

      gum::IntegerVariable var2("X2", "");
      var2.addValue(1);
      var2.addValue(2);
      var2.addValue(3);
      var2.addValue(4);

      gum::learning::DBTranslator4IntegerVariable translator2(var2);
      CHECK_EQ(translator2.translate("1").discr_val, (std::size_t)0);
      CHECK_EQ(translator2.translate("2").discr_val, (std::size_t)1);
      CHECK_EQ(translator2.translate("4").discr_val, (std::size_t)3);
      CHECK((translator2.translateBack(gum::learning::DBTranslatedValue{std::size_t{0}})) == ("1"));
      CHECK((translator2.translateBack(gum::learning::DBTranslatedValue{std::size_t{1}})) == ("2"));
      CHECK((translator2.translateBack(gum::learning::DBTranslatedValue{std::size_t{2}})) == ("3"));
      CHECK_EQ(translator2.variable()->toString(), "X2:Integer({1|2|3|4})");

      gum::learning::DBTranslator4IntegerVariable translator3(translator);
      CHECK_EQ(translator3.translate("1").discr_val, (std::size_t)0);
      CHECK_EQ(translator3.translate("10").discr_val, (std::size_t)2);
      CHECK_EQ(translator3.translate("12").discr_val, (std::size_t)3);
      CHECK((translator3.translateBack(gum::learning::DBTranslatedValue{std::size_t{0}})) == ("1"));
      CHECK((translator3.translateBack(gum::learning::DBTranslatedValue{std::size_t{1}})) == ("3"));
      CHECK((translator3.translateBack(gum::learning::DBTranslatedValue{std::size_t{2}}))
            == ("10"));
      CHECK_EQ(translator3.variable()->toString(), "X1:Integer({1|3|10|12})");

      gum::learning::DBTranslator4IntegerVariable translator4(translator2);
      CHECK_EQ(translator4.translate("1").discr_val, (std::size_t)0);
      CHECK_EQ(translator4.translate("2").discr_val, (std::size_t)1);
      CHECK_EQ(translator4.translate("4").discr_val, (std::size_t)3);
      CHECK((translator4.translateBack(gum::learning::DBTranslatedValue{std::size_t{0}})) == ("1"));
      CHECK((translator4.translateBack(gum::learning::DBTranslatedValue{std::size_t{1}})) == ("2"));
      CHECK((translator4.translateBack(gum::learning::DBTranslatedValue{std::size_t{2}})) == ("3"));
      CHECK_EQ(translator4.variable()->toString(), "X2:Integer({1|2|3|4})");

      gum::learning::DBTranslator4IntegerVariable translator5(std::move(translator3));
      CHECK_EQ(translator5.translate("1").discr_val, (std::size_t)0);
      CHECK_EQ(translator5.translate("10").discr_val, (std::size_t)2);
      CHECK_EQ(translator5.translate("12").discr_val, (std::size_t)3);
      CHECK((translator5.translateBack(gum::learning::DBTranslatedValue{std::size_t{0}})) == ("1"));
      CHECK((translator5.translateBack(gum::learning::DBTranslatedValue{std::size_t{1}})) == ("3"));
      CHECK((translator5.translateBack(gum::learning::DBTranslatedValue{std::size_t{2}}))
            == ("10"));
      CHECK_EQ(translator5.variable()->toString(), "X1:Integer({1|3|10|12})");

      gum::learning::DBTranslator4IntegerVariable translator6(std::move(translator4));
      CHECK_EQ(translator6.translate("1").discr_val, (std::size_t)0);
      CHECK_EQ(translator6.translate("2").discr_val, (std::size_t)1);
      CHECK_EQ(translator6.translate("4").discr_val, (std::size_t)3);
      CHECK((translator6.translateBack(gum::learning::DBTranslatedValue{std::size_t{0}})) == ("1"));
      CHECK((translator6.translateBack(gum::learning::DBTranslatedValue{std::size_t{1}})) == ("2"));
      CHECK((translator6.translateBack(gum::learning::DBTranslatedValue{std::size_t{2}})) == ("3"));
      CHECK_EQ(translator6.variable()->toString(), "X2:Integer({1|2|3|4})");

      gum::learning::DBTranslator4IntegerVariable* translator7 = translator6.clone();
      CHECK_EQ(translator7->translate("1").discr_val, (std::size_t)0);
      CHECK_EQ(translator7->translate("2").discr_val, (std::size_t)1);
      CHECK_EQ(translator7->translate("4").discr_val, (std::size_t)3);
      CHECK((translator7->translateBack(gum::learning::DBTranslatedValue{std::size_t{0}}))
            == ("1"));
      CHECK((translator7->translateBack(gum::learning::DBTranslatedValue{std::size_t{1}}))
            == ("2"));
      CHECK((translator7->translateBack(gum::learning::DBTranslatedValue{std::size_t{2}}))
            == ("3"));
      CHECK_EQ(translator7->variable()->toString(), "X2:Integer({1|2|3|4})");

      delete translator7;

      gum::learning::DBTranslator4IntegerVariable translator8(var);
      translator8 = translator6;
      CHECK_EQ(translator8.translate("1").discr_val, (std::size_t)0);
      CHECK_EQ(translator8.translate("2").discr_val, (std::size_t)1);
      CHECK_EQ(translator8.translate("4").discr_val, (std::size_t)3);
      CHECK((translator8.translateBack(gum::learning::DBTranslatedValue{std::size_t{0}})) == ("1"));
      CHECK((translator8.translateBack(gum::learning::DBTranslatedValue{std::size_t{1}})) == ("2"));
      CHECK((translator8.translateBack(gum::learning::DBTranslatedValue{std::size_t{2}})) == ("3"));
      CHECK_EQ(translator8.variable()->toString(), "X2:Integer({1|2|3|4})");

      gum::learning::DBTranslator4IntegerVariable translator8bis(var);
      gum::learning::DBTranslator4IntegerVariable translator9(var2);
      translator9 = translator8bis;
      CHECK_EQ(translator9.translate("1").discr_val, (std::size_t)0);
      CHECK_EQ(translator9.translate("3").discr_val, (std::size_t)1);
      CHECK_EQ(translator9.translate("10").discr_val, (std::size_t)2);
      CHECK((translator9.translateBack(gum::learning::DBTranslatedValue{std::size_t{0}})) == ("1"));
      CHECK((translator9.translateBack(gum::learning::DBTranslatedValue{std::size_t{1}})) == ("3"));
      CHECK((translator9.translateBack(gum::learning::DBTranslatedValue{std::size_t{2}}))
            == ("10"));
      CHECK_EQ(translator9.variable()->toString(), "X1:Integer({1|3|10|12})");

      translator8 = std::move(translator9);
      CHECK_EQ(translator8.translate("1").discr_val, (std::size_t)0);
      CHECK_EQ(translator8.translate("3").discr_val, (std::size_t)1);
      CHECK_EQ(translator8.translate("10").discr_val, (std::size_t)2);
      CHECK((translator8.translateBack(gum::learning::DBTranslatedValue{std::size_t{0}})) == ("1"));
      CHECK((translator8.translateBack(gum::learning::DBTranslatedValue{std::size_t{1}})) == ("3"));
      CHECK((translator8.translateBack(gum::learning::DBTranslatedValue{std::size_t{2}}))
            == ("10"));
      CHECK_EQ(translator8.variable()->toString(), "X1:Integer({1|3|10|12})");

      CHECK_THROWS_AS(translator8.translate("5"), gum::UnknownLabelInDatabase&);
    }
  }

  GUM_TEST(MissingSymbolsOutOfBounds) {
    // 4294967297 is 1 when it is truncated to an int
    gum::IntegerVariable             var("X1", "", {1, 3, 2147483647});
    const std::vector< std::string > missing{"4294967297", "99999999999999999999999", "3", "?"};

    gum::learning::DBTranslator4IntegerVariable translator(var, missing);
    CHECK_EQ(translator.missingSymbols(),
             gum::Set< std::string >{"4294967297", "99999999999999999999999", "?"});
    CHECK_EQ(translator.translate("4294967297").discr_val,
             std::numeric_limits< std::size_t >::max());
    CHECK_EQ(translator.translate("3").discr_val, std::size_t(1));
  }

  GUM_TEST(IntegersWrittenAsReals) {
    const auto                 is_missing = std::numeric_limits< std::size_t >::max();
    const gum::IntegerVariable var("x", "", {1, 2, 3});
    gum::learning::DBTranslator4IntegerVariable translator(
        var,
        std::vector< std::string >{"2.0", "4.0", "?"});
    // 2.0 is a value of the variable
    CHECK_EQ(translator.missingSymbols(), gum::Set< std::string >{"4.0", "?"});
    for (const std::string str: {"2", "2.0", "+2", "2e0", " 2.00 "}) {
      INFO(str);
      CHECK_EQ(translator.translate(str).discr_val, var.index(str));
    }
    CHECK_EQ(translator.translate("4.0").discr_val, is_missing);
    CHECK_EQ(translator.translate("?").discr_val, is_missing);
    CHECK_THROWS_AS(translator.translate("5.0"), const gum::UnknownLabelInDatabase&);
    CHECK_THROWS_AS(translator.translate("1.5"), const gum::TypeError&);
  }
} /* namespace gum_tests */
