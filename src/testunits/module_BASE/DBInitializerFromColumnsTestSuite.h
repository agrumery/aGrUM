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


#include <cstdint>
#include <format>
#include <limits>
#include <memory>
#include <string>
#include <vector>

#include <agrum/base/database/databaseTable.h>
#include <agrum/base/database/DBInitializerFromColumns.h>
#include <agrum/base/database/DBTranslator4ContinuousVariable.h>
#include <agrum/base/database/DBTranslator4DiscretizedVariable.h>
#include <agrum/base/database/DBTranslator4LabelizedVariable.h>
#include <agrum/base/database/DBTranslatorSet.h>
#include <agrum/base/variables/discretizedVariable.h>
#include <agrum/base/variables/labelizedVariable.h>

#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

namespace gum_tests {

  struct DBInitializerFromColumnsTestSuite {
    public:
    using Codes = std::vector< std::int32_t >;

    const Codes smoking{0, 1, -1, 0};
    const Codes age{0, 1, 2, 1};

    gum::learning::DBInitializerFromColumns initializer() const {
      return {{"smoking", "age"}, {{{"yes", "no"}, smoking}, {{"31.5", "45", "27"}, age}}};
    }

    static gum::learning::DatabaseTable labelizedTable(std::size_t nb_columns) {
      gum::learning::DBTranslatorSet                translators;
      gum::learning::DBTranslator4LabelizedVariable translator(std::vector< std::string >{"?"});
      for (std::size_t i = 0; i < nb_columns; ++i)
        translators.insertTranslator(translator, i);
      return gum::learning::DatabaseTable(std::vector< std::string >{"?"}, translators);
    }

    // the content of the database, as strings
    static std::vector< std::vector< std::string > >
        content(const gum::learning::DatabaseTable& database) {
      std::vector< std::vector< std::string > > res;
      for (const auto& row: database.content()) {
        res.emplace_back();
        for (std::size_t k = 0; k < row.size(); ++k)
          res.back().push_back(database.translator(k).isMissingValue(row[k])
                                   ? "<missing>"
                                   : database.translator(k).translateBack(row[k]));
      }
      return res;
    }
  };

  GUM_TEST(FillDatabase) {
    auto source   = initializer();
    auto database = labelizedTable(2);
    database.setVariableNames(source.variableNames());
    source.fillDatabase(database);

    CHECK_EQ(database.variableNames(), std::vector< std::string >{"smoking", "age"});
    const std::vector< std::vector< std::string > > expected{{"yes", "31.5"},
                                                             {"no", "45"},
                                                             {"<missing>", "27"},
                                                             {"yes", "45"}};
    CHECK_EQ(content(database), expected);
    CHECK(database.hasMissingValues());
    CHECK_FALSE(database.hasMissingValues(0));
    CHECK(database.hasMissingValues(2));
    CHECK_EQ(database.domainSizes(), std::vector< std::size_t >{2, 3});

    // the same labels in another order, after those already in the database
    const Codes                             other{1, 0};
    gum::learning::DBInitializerFromColumns source2({"a", "b"},
                                                    {{{"no", "yes"}, other}, {{"45", "0"}, other}});
    source2.fillDatabase(database);
    CHECK_EQ(database.nbRows(), std::size_t(6));
    CHECK_EQ(content(database)[4], std::vector< std::string >{"yes", "0"});
    CHECK_EQ(content(database)[5], std::vector< std::string >{"no", "45"});
    CHECK_EQ(database.domainSizes(), std::vector< std::size_t >{2, 4});

    // each call inserts all the rows
    source2.fillDatabase(database);
    CHECK_EQ(database.nbRows(), std::size_t(8));
  }

  GUM_TEST(LabelsAreUsedAsIs) {
    // characters with a meaning in a CSV file; a missing symbol is still a missing value
    const Codes                             codes{0, 1, 2, 3, 4, 5};
    gum::learning::DBInitializerFromColumns source(
        {"x"},
        {{{"#a", " a", "a", "x\"y", "u,v", "?"}, codes}});
    auto database = labelizedTable(1);
    source.fillDatabase(database);
    const std::vector< std::vector< std::string > > expected{{"#a"},
                                                             {" a"},
                                                             {"a"},
                                                             {"x\"y"},
                                                             {"u,v"},
                                                             {"<missing>"}};
    CHECK_EQ(content(database), expected);
    CHECK(database.hasMissingValues(5));
  }

  GUM_TEST(LabelsWithSpacesAreNotNumbers) {
    const Codes                             codes{0, 1, 0};
    gum::learning::DBInitializerFromColumns source(
        {"spaces", "blank", "numbers"},
        {{{" 1", "2"}, codes}, {{" ", "2"}, codes}, {{"1", "2"}, codes}});
    auto database = labelizedTable(3);
    source.fillDatabase(database);
    const auto induced = database.inducedTranslators();
    REQUIRE_EQ(induced.size(), std::size_t(1));
    CHECK_EQ(induced[0].first, gum::Idx(2));

    for (const std::string blank: {"", " ", "\t", " \n"}) {
      CHECK_FALSE(gum::learning::DBCell::isReal(blank));
      CHECK_FALSE(gum::learning::DBCell::isInteger(blank));
    }
    CHECK(gum::learning::DBCell::isInteger(" 12 "));
    CHECK(gum::learning::DBCell::isReal(" 1.5 "));
  }

  GUM_TEST(OnlyTheTranslatedColumnsAreRead) {
    auto                                           source = initializer();
    gum::learning::DatabaseTable                   database;
    gum::learning::DBTranslator4ContinuousVariable translator;
    database.insertTranslator(translator, 1);
    database.setVariableNames(source.variableNames(), true);
    source.fillDatabase(database);

    CHECK_EQ(database.variableNames(), std::vector< std::string >{"age"});
    CHECK_EQ(database.nbRows(), std::size_t(4));
    CHECK_EQ(database.content()[0][0].cont_val, 31.5f);
    CHECK_EQ(database.content()[3][0].cont_val, 45.0f);
    CHECK_FALSE(database.hasMissingValues());

    // a column that does not exist
    gum::learning::DatabaseTable wide;
    wide.insertTranslator(translator, 2);
    CHECK_THROWS_AS(source.fillDatabase(wide), const gum::SizeError&);
  }

  GUM_TEST(NoRowInsertedWhenALabelIsRefused) {
    gum::learning::DBTranslatorSet                translators;
    gum::learning::DBTranslator4LabelizedVariable translator(
        gum::LabelizedVariable("smoking", "", {"yes", "other"}));
    translators.insertTranslator(translator, 0);
    gum::learning::DatabaseTable database(translators);
    auto                         source = initializer();
    CHECK_THROWS_AS(source.fillDatabase(database), const gum::UnknownLabelInDatabase&);
    CHECK_EQ(database.nbRows(), std::size_t(0));
  }

  GUM_TEST(NumbersAreDiscretizedAsTheirTexts) {
    const std::vector< std::string > missing{"?", "-999", "2"};
    for (const bool empirical: {false, true}) {
      const gum::DiscretizedVariable< double >        var("x", "", {0.1, 1, 2.5, 1e10}, empirical);
      gum::learning::DBTranslator4DiscretizedVariable translator(var, missing);
      // ticks, neighbours of the ticks, values rounded to a tick by the conversion to float
      for (const double x: {0.1,
                            0.10000000001,
                            0.09999999999,
                            0.5,
                            0.99999999999,
                            1.0,
                            2.0,
                            2.4999,
                            2.5,
                            1e9,
                            9999999999.0,
                            1e10}) {
        INFO(x);
        CHECK_EQ(translator.translateNumber(x).discr_val,
                 translator.translate(std::format("{}", x)).discr_val);
      }
      const auto maxi = std::numeric_limits< std::size_t >::max();
      if (empirical) {
        CHECK_EQ(translator.translateNumber(-999).discr_val, std::size_t(0));
        CHECK_EQ(translator.translateNumber(1e20).discr_val, std::size_t(2));
      } else {
        CHECK_EQ(translator.translateNumber(-999).discr_val, maxi);
        CHECK_THROWS_AS(translator.translateNumber(0), const gum::UnknownLabelInDatabase&);
        CHECK_THROWS_AS(translator.translateNumber(1e20), const gum::UnknownLabelInDatabase&);
        CHECK_THROWS_AS(translator.translateNumber(1e300), const gum::Exception&);
      }
    }
    // the other translators read the text of the number
    gum::learning::DBTranslator4LabelizedVariable labels;
    CHECK_EQ(labels.translateBack(labels.translateNumber(2.5)), "2.5");
  }

  GUM_TEST(NumbersWithManyDigits) {
    // dates in seconds: more digits than a float has
    const double                             base = 1700000000.0;
    const gum::DiscretizedVariable< double > var("x", "", {base, base + 10, base + 20}, false);
    gum::learning::DBTranslator4DiscretizedVariable translator(var);
    for (const double x: {base, base + 9, base + 10, base + 11, base + 20}) {
      INFO(x);
      CHECK_EQ(translator.translateNumber(x).discr_val, var.index(std::format("{}", x)));
      CHECK_EQ(translator.translate(std::format("{}", x)).discr_val,
               translator.translateNumber(x).discr_val);
    }
    CHECK_EQ(translator.translateNumber(base + 9).discr_val, std::size_t(0));
    CHECK_EQ(translator.translateNumber(base + 11).discr_val, std::size_t(1));
    CHECK_THROWS_AS(translator.translateNumber(base + 1000), const gum::UnknownLabelInDatabase&);
  }

  GUM_TEST(EmpiricalVariablesInEveryTranslator) {
    using Translator = gum::learning::DBTranslator4DiscretizedVariable;
    const gum::DiscretizedVariable< double > var("x", "", {0, 1, 2}, true);
    const gum::IDiscretizedVariable&         ivar = var;
    const std::vector< std::string >         missing{"?"};
    for (Translator translator:
         {Translator(var, missing), Translator(var), Translator(ivar, missing), Translator(ivar)}) {
      CHECK_EQ(translator.translate("-5").discr_val, std::size_t(0));
      CHECK_EQ(translator.translate("5").discr_val, std::size_t(1));
      CHECK_EQ(translator.translateNumber(-5).discr_val, std::size_t(0));
      CHECK_EQ(translator.translateNumber(5).discr_val, std::size_t(1));
    }
  }

  GUM_TEST(ColumnsOfNumbers) {
    const double                            nan = std::numeric_limits< double >::quiet_NaN();
    const std::vector< double >             numbers{0.5, 1.5, nan, 3};
    gum::learning::DBInitializerFromColumns source({"smoking", "x"},
                                                   {{{"yes", "no"}, smoking}, {{}, {}, numbers}});

    gum::learning::DatabaseTable                  database;
    gum::learning::DBTranslator4LabelizedVariable labels;
    database.insertTranslator(labels, 0);
    database.insertTranslator(gum::DiscretizedVariable< double >("x", "", {0, 1, 3}), 1);
    source.fillDatabase(database);
    const std::vector< std::vector< std::string > > expected{{"yes", "[0;1["},
                                                             {"no", "[1;3]"},
                                                             {"<missing>", "<missing>"},
                                                             {"yes", "[1;3]"}};
    CHECK_EQ(content(database), expected);
    CHECK_FALSE(database.hasMissingValues(1));
    CHECK(database.hasMissingValues(2));

    // no row is inserted when a number is refused
    gum::learning::DatabaseTable narrow;
    narrow.insertTranslator(gum::DiscretizedVariable< double >("x", "", {0, 1, 2}), 1);
    CHECK_THROWS_AS(source.fillDatabase(narrow), const gum::UnknownLabelInDatabase&);
    CHECK_EQ(narrow.nbRows(), std::size_t(0));

    using Source = gum::learning::DBInitializerFromColumns;
    const std::vector< double > shorter{1, 2};
    CHECK_THROWS_AS(Source({"a", "x"}, {{{"yes", "no"}, smoking}, {{}, {}, shorter}}),
                    const gum::SizeError&);
    CHECK_THROWS_AS(Source({"x"}, {{{"yes", "no"}, smoking, numbers}}),
                    const gum::InvalidArgument&);
  }

  GUM_TEST(CopiesAndMoves) {
    const auto check = [](gum::learning::IDBInitializer& source) {
      CHECK_EQ(source.variableNames(), std::vector< std::string >{"smoking", "age"});
      auto database = labelizedTable(2);
      source.fillDatabase(database);
      CHECK_EQ(database.nbRows(), std::size_t(4));
      CHECK_EQ(content(database)[1], std::vector< std::string >{"no", "45"});
    };

    auto                                    source = initializer();
    gum::learning::DBInitializerFromColumns copy(source);
    check(copy);
    const std::unique_ptr< gum::learning::IDBInitializer > clone(source.clone());
    check(*clone);
    gum::learning::DBInitializerFromColumns moved(std::move(copy));
    check(moved);

    gum::learning::DBInitializerFromColumns assigned({"z"}, {{{"0"}, {}}});
    assigned = source;
    check(assigned);
    gum::learning::DBInitializerFromColumns moveAssigned({"z"}, {{{"0"}, {}}});
    moveAssigned = std::move(assigned);
    check(moveAssigned);
  }

  GUM_TEST(InvalidColumns) {
    using Source = gum::learning::DBInitializerFromColumns;
    const Codes shorter{0, 1};
    const Codes tooLarge{0, 1, 2, 0};
    CHECK_THROWS_AS(Source({"x"}, {}), const gum::SizeError&);
    CHECK_THROWS_AS(Source({"x", "y"}, {{{"a", "b"}, smoking}, {{"a", "b"}, shorter}}),
                    const gum::SizeError&);
    CHECK_THROWS_AS(Source({"x"}, {{{"a", "b"}, tooLarge}}), const gum::OutOfBounds&);

    auto database = labelizedTable(2);
    CHECK_THROWS_AS(database.insertColumns({{{"a", "b"}, smoking}, {{"a", "b"}, shorter}}),
                    const gum::SizeError&);
    CHECK_THROWS_AS(database.insertColumns({{{"a", "b"}, smoking}, {{"a", "b"}, tooLarge}}),
                    const gum::OutOfBounds&);
    CHECK_EQ(database.nbRows(), std::size_t(0));
  }

} /* namespace gum_tests */
