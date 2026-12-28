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
#include <string>

#include <agrum/base/database/DBTranslator4ContinuousVariable.h>

#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

namespace gum_tests {

  struct DBTranslator4ContinuousVariableTestSuite {
    public:
    // namespace gum_tests
  };

  GUM_TEST(_trans1) {
    gum::learning::DBTranslator4ContinuousVariable translator;
    CHECK(translator.isLossless());
    GUM_CHECK_ASSERT_THROWS_NOTHING(translator.translate("3"));
    CHECK_EQ(translator.translate("3").cont_val, 3);
    CHECK_EQ(std::stof(translator.translateBack(gum::learning::DBTranslatedValue{3.0f})), 3);

    CHECK_EQ(translator.missingValue().cont_val, std::numeric_limits< float >::max());

    GUM_CHECK_ASSERT_THROWS_NOTHING(translator.translate("5"));
    CHECK_EQ(translator.translate("4.22").cont_val, 4.22f);
    CHECK_EQ(translator.translate("-5.34").cont_val, -5.34f);
    CHECK_EQ(translator.translate("-5.34e3").cont_val, -5.34e3f);
    CHECK_EQ(translator.translate("-5.34e-34").cont_val, -5.34e-34f);
    CHECK(std::stof(translator.translateBack(gum::learning::DBTranslatedValue{-5.34f})) == -5.34f);
    CHECK(std::stof(translator.translateBack(gum::learning::DBTranslatedValue{-5.34e3f}))
          == -5.34e3f);
    CHECK(std::stof(translator.translateBack(gum::learning::DBTranslatedValue{-5.34e-34f}))
          == -5.34e-34f);
    CHECK_THROWS_AS(translator.translate("4.22x"), const gum::TypeError&);
    CHECK_THROWS_AS(translator.translate("0x422"), const gum::TypeError&);

    std::vector< std::string >                     missing{"2", "N/A", "20", "4", "xxx"};
    gum::learning::DBTranslator4ContinuousVariable translator2(missing);
    CHECK(!translator2.missingSymbols().exists("2"));
    CHECK(!translator2.missingSymbols().exists("20"));
    CHECK(!translator2.missingSymbols().exists("4"));
    CHECK_EQ(translator.translate("4.22").cont_val, 4.22f);
    CHECK_THROWS_AS(translator2.translate("yyy"), const gum::TypeError&);
    CHECK_EQ(translator2.translate("N/A").cont_val, std::numeric_limits< float >::max());
    CHECK_EQ(translator2.translate("xxx").cont_val, std::numeric_limits< float >::max());

    gum::ContinuousVariable< double >              var("X2", "", -2, 10);
    gum::learning::DBTranslator4ContinuousVariable translator3(var, missing);
    CHECK(!translator3.missingSymbols().exists("2"));
    CHECK(!translator3.missingSymbols().exists("4"));
    CHECK(translator3.missingSymbols().exists("20"));
    CHECK(translator3.missingSymbols().exists("N/A"));
    CHECK(translator3.missingSymbols().exists("xxx"));

    CHECK_EQ(translator3.translate("4.22").cont_val, 4.22f);
    CHECK_EQ(translator3.translate("-2").cont_val, -2.0f);
    CHECK_EQ(translator3.translate("10").cont_val, 10.0f);
    CHECK_THROWS_AS(translator3.translate("11"), const gum::UnknownLabelInDatabase&);
    CHECK_EQ(translator3.translate("N/A").cont_val, std::numeric_limits< float >::max());
    CHECK_EQ(translator3.translate("xxx").cont_val, std::numeric_limits< float >::max());

    const auto& tr_var    = *(translator3.variable());
    int         good_cont = 1;
    try {
      const gum::ContinuousVariable< double >& xvar_cont
          = dynamic_cast< const gum::ContinuousVariable< double >& >(tr_var);
      CHECK_EQ(xvar_cont.lowerBound(), -2.0);
      CHECK_EQ(xvar_cont.upperBound(), 10.0);
    } catch (std::bad_cast&) { good_cont = 0; }
    CHECK_EQ(good_cont, 1);

    std::vector< std::string >                     missing4{"2", "N/A", "20", "4", "xxx", "-10"};
    gum::learning::DBTranslator4ContinuousVariable translator4(var, missing4, true);
    CHECK(!translator4.missingSymbols().exists("2"));
    CHECK(!translator4.missingSymbols().exists("4"));
    CHECK(translator4.missingSymbols().exists("20"));
    CHECK(translator4.missingSymbols().exists("N/A"));
    CHECK(translator4.missingSymbols().exists("xxx"));
    CHECK_EQ(translator4.translate("4.22").cont_val, 4.22f);
    CHECK_EQ(translator4.translate("-2").cont_val, -2.0f);
    CHECK_EQ(translator4.translate("10").cont_val, 10.0f);
    CHECK_EQ(translator4.translate("18").cont_val, 18.0f);
    CHECK_EQ(translator4.translate("20").cont_val, std::numeric_limits< float >::max());
    CHECK_EQ(translator4.translate("19.5").cont_val, 19.5f);
    CHECK_THROWS_AS(translator4.translate("21"), const gum::OperationNotAllowed&);
    CHECK_EQ(translator4.translate("-12").cont_val, -12.0f);
    CHECK_EQ(translator4.translate("-10").cont_val, -10.0f);
    CHECK(std::stof(translator4.translateBack(gum::learning::DBTranslatedValue{5.3f})) == 5.3f);
    CHECK_THROWS_AS(translator4.translateBack(gum::learning::DBTranslatedValue{50.0f}),
                    const gum::UnknownLabelInDatabase&);
    CHECK_THROWS_AS(translator4.translateBack(gum::learning::DBTranslatedValue{-50.0f}),
                    const gum::UnknownLabelInDatabase&);
    CHECK(translator4.missingSymbols().exists(translator4.translateBack(
        gum::learning::DBTranslatedValue{std::numeric_limits< float >::max()})));


    gum::learning::DBTranslator4ContinuousVariable translator5(var, missing4, true);
    CHECK(!translator5.missingSymbols().exists("2"));
    CHECK(!translator5.missingSymbols().exists("4"));
    CHECK_EQ(translator5.translate("-10").cont_val, std::numeric_limits< float >::max());
    CHECK_THROWS_AS(translator5.translate("-11"), const gum::OperationNotAllowed&);
    CHECK_EQ(translator5.translate("220").cont_val, 220.0f);
    CHECK_EQ(translator5.translate("20").cont_val, 20.0f);

    CHECK_EQ(translator5.needsReordering(), false);
    CHECK(translator5.reorder().empty());
  }

  GUM_TEST(_trans2) {
    {
      gum::ContinuousVariable< double > var("X2", "", -2, 10);
      std::vector< std::string >        missing{"2", "N/A", "20", "4", "xxx", "-10"};

      gum::learning::DBTranslator4ContinuousVariable translator(var, missing, true);
      CHECK(!translator.missingSymbols().exists("2"));
      CHECK(!translator.missingSymbols().exists("4"));
      CHECK_EQ(translator.translate("-10").cont_val, std::numeric_limits< float >::max());

      CHECK(std::stof(translator.translateBack(gum::learning::DBTranslatedValue{5.3f})) == 5.3f);
      CHECK_THROWS_AS(translator.translateBack(gum::learning::DBTranslatedValue{50.0f}),
                      const gum::UnknownLabelInDatabase&);
      CHECK_THROWS_AS(translator.translateBack(gum::learning::DBTranslatedValue{-50.0f}),
                      const gum::UnknownLabelInDatabase&);
      CHECK(translator.missingSymbols().exists(translator.translateBack(
          gum::learning::DBTranslatedValue{std::numeric_limits< float >::max()})));

      gum::learning::DBTranslator4ContinuousVariable translator2(translator);
      CHECK(!translator2.missingSymbols().exists("2"));
      CHECK(!translator2.missingSymbols().exists("4"));
      CHECK_EQ(translator2.translate("-10").cont_val, std::numeric_limits< float >::max());

      CHECK(std::stof(translator2.translateBack(gum::learning::DBTranslatedValue{5.3f})) == 5.3f);
      CHECK_THROWS_AS(translator2.translateBack(gum::learning::DBTranslatedValue{50.0f}),
                      const gum::UnknownLabelInDatabase&);
      CHECK_THROWS_AS(translator2.translateBack(gum::learning::DBTranslatedValue{-50.0f}),
                      const gum::UnknownLabelInDatabase&);
      CHECK(translator2.missingSymbols().exists(translator2.translateBack(
          gum::learning::DBTranslatedValue{std::numeric_limits< float >::max()})));

      gum::learning::DBTranslator4ContinuousVariable translator3(translator2);
      CHECK(!translator3.missingSymbols().exists("2"));
      CHECK(!translator3.missingSymbols().exists("4"));
      CHECK_EQ(translator3.translate("-10").cont_val, std::numeric_limits< float >::max());

      CHECK(std::stof(translator3.translateBack(gum::learning::DBTranslatedValue{5.3f})) == 5.3f);
      CHECK_THROWS_AS(translator3.translateBack(gum::learning::DBTranslatedValue{50.0f}),
                      const gum::UnknownLabelInDatabase&);
      CHECK_THROWS_AS(translator3.translateBack(gum::learning::DBTranslatedValue{-50.0f}),
                      const gum::UnknownLabelInDatabase&);
      CHECK(translator3.missingSymbols().exists(translator3.translateBack(
          gum::learning::DBTranslatedValue{std::numeric_limits< float >::max()})));

      gum::learning::DBTranslator4ContinuousVariable translator4(std::move(translator3));
      CHECK(!translator4.missingSymbols().exists("2"));
      CHECK(!translator4.missingSymbols().exists("4"));
      CHECK_EQ(translator4.translate("-10").cont_val, std::numeric_limits< float >::max());

      CHECK(std::stof(translator4.translateBack(gum::learning::DBTranslatedValue{5.3f})) == 5.3f);
      CHECK_THROWS_AS(translator4.translateBack(gum::learning::DBTranslatedValue{50.0f}),
                      const gum::UnknownLabelInDatabase&);
      CHECK_THROWS_AS(translator4.translateBack(gum::learning::DBTranslatedValue{-50.0f}),
                      const gum::UnknownLabelInDatabase&);
      CHECK(translator4.missingSymbols().exists(translator4.translateBack(
          gum::learning::DBTranslatedValue{std::numeric_limits< float >::max()})));

      gum::learning::DBTranslator4ContinuousVariable* translator5 = translator4.clone();

      CHECK(!translator5->missingSymbols().exists("2"));
      CHECK(!translator5->missingSymbols().exists("4"));
      CHECK_EQ(translator5->translate("-10").cont_val, std::numeric_limits< float >::max());

      CHECK(std::stof(translator5->translateBack(gum::learning::DBTranslatedValue{5.3f})) == 5.3f);
      CHECK_THROWS_AS(translator5->translateBack(gum::learning::DBTranslatedValue{50.0f}),
                      const gum::UnknownLabelInDatabase&);
      CHECK_THROWS_AS(translator5->translateBack(gum::learning::DBTranslatedValue{-50.0f}),
                      const gum::UnknownLabelInDatabase&);
      CHECK(translator5->missingSymbols().exists(translator5->translateBack(
          gum::learning::DBTranslatedValue{std::numeric_limits< float >::max()})));

      delete translator5;

      CHECK_EQ(translator4.translate("12").cont_val, 12.0f);
      CHECK_EQ(translator4.variable()->lowerBoundAsDouble(), -2.0f);
      CHECK_EQ(translator4.variable()->upperBoundAsDouble(), 12.0f);
      translator4 = translator2;
      CHECK_EQ(translator4.variable()->lowerBoundAsDouble(), -2.0f);
      CHECK_EQ(translator4.variable()->upperBoundAsDouble(), 10.0f);

      CHECK_EQ(translator.translate("12").cont_val, 12.0f);
      CHECK_EQ(translator.variable()->lowerBoundAsDouble(), -2.0f);
      CHECK_EQ(translator.variable()->upperBoundAsDouble(), 12.0f);
      translator = translator2;
      CHECK_EQ(translator.variable()->lowerBoundAsDouble(), -2.0f);
      CHECK_EQ(translator.variable()->upperBoundAsDouble(), 10.0f);

      CHECK_EQ(translator.translate("12").cont_val, 12.0f);
      CHECK_EQ(translator.variable()->lowerBoundAsDouble(), -2.0f);
      CHECK_EQ(translator.variable()->upperBoundAsDouble(), 12.0f);
      translator = std::move(translator2);
      CHECK_EQ(translator.variable()->lowerBoundAsDouble(), -2.0f);
      CHECK_EQ(translator.variable()->upperBoundAsDouble(), 10.0f);
    }
  }

  GUM_TEST(NumbersOutOfBounds) {
    const float                      is_missing = std::numeric_limits< float >::max();
    const std::vector< std::string > missing{"1e300", "1e-60", "?"};

    // [1;3], as a template and as an interface
    gum::ContinuousVariable< double >              var("X1", "", 1, 3);
    const gum::IContinuousVariable&                ivar = var;
    const gum::Set< std::string >                  all{"1e300", "1e-60", "?"};
    gum::learning::DBTranslator4ContinuousVariable translator(var, missing, true);
    gum::learning::DBTranslator4ContinuousVariable itranslator(ivar, missing, true);
    CHECK_EQ(translator.missingSymbols(), all);
    CHECK_EQ(itranslator.missingSymbols(), all);
    CHECK_EQ(translator.translate("1e300").cont_val, is_missing);
    // the domain can still be extended, up to 0 here
    CHECK_EQ(translator.translate("5").cont_val, 5.0f);
    CHECK_EQ(translator.translate("-1").cont_val, -1.0f);
    CHECK_EQ(translator.missingSymbols(), gum::Set< std::string >{"1e300", "?"});
    CHECK_THROWS_AS(translator.translate("-1e300"), const gum::TypeError&);

    // not bounded: 1e300 is not a float, 1e-60 is 0
    gum::learning::DBTranslator4ContinuousVariable translator2(missing);
    CHECK_EQ(translator2.missingSymbols(), gum::Set< std::string >{"1e300", "?"});
    CHECK_EQ(translator2.translate("1e300").cont_val, is_missing);
    CHECK_EQ(translator2.translate("1e-60").cont_val, 0.0f);
    CHECK_THROWS_AS(translator2.translate("-1e300"), const gum::TypeError&);
  }

  GUM_TEST(NumbersWithASign) {
    gum::learning::DBTranslator4ContinuousVariable translator(
        std::vector< std::string >{"+7", "?"});
    CHECK_EQ(translator.missingSymbols(), gum::Set< std::string >{"?"});
    CHECK_EQ(translator.translate("+2.5").cont_val, 2.5f);
    CHECK_EQ(translator.translate("-2.5").cont_val, -2.5f);
    CHECK_THROWS_AS(translator.translate("+-2.5"), const gum::TypeError&);
    CHECK_THROWS_AS(translator.translate("+"), const gum::TypeError&);
  }

} /* namespace gum_tests */
