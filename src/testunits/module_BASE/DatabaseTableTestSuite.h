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
#include <string>
#include <vector>

#include <agrum/base/core/threads/threads.h>
#include <agrum/base/database/databaseTable.h>
#include <agrum/base/database/DBTranslator4ContinuousVariable.h>
#include <agrum/base/database/DBTranslator4DiscretizedVariable.h>
#include <agrum/base/database/DBTranslator4LabelizedVariable.h>
#include <agrum/base/database/DBTranslator4RangeVariable.h>
#include <agrum/base/database/DBTranslatorSet.h>

#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

namespace gum_tests {

  struct DatabaseTableTestSuite {
    public:


    protected:
    static void _create_handler_(gum::learning::DatabaseTable*           database,
                                 gum::learning::DatabaseTable::Handler** handler,
                                 int*                                    nb) {
      *handler = new gum::learning::DatabaseTable::Handler(*database);

      int x = 0;
      for (const auto& row: **handler) {
        CHECK_EQ(row.size(), static_cast< gum::Size >(3));
        x++;
      }

      *nb = x;
    }

    static void _create_handler_safe_(gum::learning::DatabaseTable*               database,
                                      gum::learning::DatabaseTable::HandlerSafe** handler,
                                      int*                                        nb) {
      *handler = new gum::learning::DatabaseTable::HandlerSafe(*database);

      int x = 0;
      for (const auto& row: **handler) {
        CHECK_EQ(row.size(), static_cast< gum::Size >(3));
        x++;
      }

      *nb = x;
    }
  };

  GUM_TEST(_db1) {
    {
      gum::learning::DatabaseTable database1;
      CHECK_EQ(database1.content().size(), static_cast< gum::Size >(0));
      CHECK_EQ(database1.variableNames().size(), static_cast< gum::Size >(0));

      gum::learning::DBTranslatorSet                set;
      std::vector< std::string >                    missing{"?", "N/A", "???"};
      gum::learning::DBTranslator4LabelizedVariable translator(missing, 3);
      set.insertTranslator(translator, 1);
      set.insertTranslator(translator, 3);
      set.insertTranslator(translator, 4);

      gum::learning::DatabaseTable database(set);
      CHECK_EQ(database.content().size(), static_cast< gum::Size >(0));
      CHECK_EQ(database.variableNames().size(), static_cast< gum::Size >(3));
      const auto dom1 = database.domainSizes();
      CHECK_EQ(dom1.size(), std::size_t(3));
      CHECK_EQ(dom1[0], std::size_t(0));
      CHECK_EQ(dom1[1], std::size_t(0));
      CHECK_EQ(dom1[2], std::size_t(0));

      database.setVariableNames({"v1", "v2", "v3"}, false);
      CHECK_EQ(database.variableNames().size(), static_cast< gum::Size >(3));
      CHECK_EQ(database.nbVariables(), static_cast< std::size_t >(3));
      CHECK_EQ(database.variableNames()[0], "v1");
      CHECK_EQ(database.variableNames()[1], "v2");
      CHECK_EQ(database.variableNames()[2], "v3");
      database.setVariableNames({"x1", "x2", "x3", "x4", "x5"}, true);
      CHECK_EQ(database.variableNames()[0], "x2");
      CHECK_EQ(database.variableNames()[1], "x4");
      CHECK_EQ(database.variableNames()[2], "x5");
      CHECK_THROWS_AS(database.setVariableNames({"x1", "x2", "x3", "x4"}, false),
                      const gum::SizeError&);
      CHECK_THROWS_AS(database.setVariableNames({"x1", "x2"}, true), const gum::SizeError&);
      CHECK_EQ(database.nbVariables(), static_cast< std::size_t >(3));

      std::vector< std::string > row(7, "toto");
      database.insertRow(row);
      CHECK_EQ(database.content().size(), static_cast< gum::Size >(1));
      database.insertRow(row);
      CHECK_EQ(database.content().size(), static_cast< gum::Size >(2));
      std::vector< std::string > row2(3, "toto");
      CHECK_THROWS_AS(database.insertRow(row2), const gum::SizeError&);

      gum::learning::DatabaseTable db(database);
      CHECK_EQ(db.variableNames().size(), static_cast< gum::Size >(3));
      CHECK_EQ(db.nbVariables(), static_cast< std::size_t >(3));
      CHECK_EQ(db.content().size(), static_cast< gum::Size >(2));

      gum::learning::DatabaseTable db2(db);
      CHECK_EQ(db2.variableNames().size(), static_cast< gum::Size >(3));
      CHECK_EQ(db2.nbVariables(), static_cast< std::size_t >(3));
      CHECK_EQ(db2.content().size(), static_cast< gum::Size >(2));

      gum::learning::DatabaseTable db3(std::move(db2));
      CHECK_EQ(db3.variableNames().size(), static_cast< gum::Size >(3));
      CHECK_EQ(db3.nbVariables(), static_cast< std::size_t >(3));
      CHECK_EQ(db3.content().size(), static_cast< gum::Size >(2));

      database.insertRow(row);
      gum::learning::DatabaseTable db4(std::move(database));
      CHECK_EQ(db4.variableNames().size(), static_cast< gum::Size >(3));
      CHECK_EQ(db4.nbVariables(), static_cast< std::size_t >(3));
      CHECK_EQ(db4.content().size(), static_cast< gum::Size >(3));

      CHECK_EQ(db.content().size(), static_cast< gum::Size >(2));
      db = db4;
      CHECK_EQ(db.content().size(), static_cast< gum::Size >(3));

      db2 = std::move(db4);
      CHECK_EQ(db2.variableNames().size(), static_cast< gum::Size >(3));
      CHECK_EQ(db2.nbVariables(), static_cast< std::size_t >(3));
      CHECK_EQ(db2.content().size(), static_cast< gum::Size >(3));

      gum::learning::DatabaseTable* db5 = db.clone();
      CHECK_EQ(db5->variableNames().size(), static_cast< gum::Size >(3));
      CHECK_EQ(db5->nbVariables(), static_cast< std::size_t >(3));
      CHECK_EQ(db5->content().size(), static_cast< gum::Size >(3));
      delete db5;

      gum::learning::DatabaseTable* db6 = db.clone();
      CHECK_EQ(db6->variableNames().size(), static_cast< gum::Size >(3));
      CHECK_EQ(db6->nbVariables(), static_cast< std::size_t >(3));
      CHECK_EQ(db6->content().size(), static_cast< gum::Size >(3));
      CHECK_EQ(db6->size(), static_cast< gum::Size >(3));

      delete db6;

      for (const auto& db_row: db) {
        CHECK_EQ(db_row.weight(), 1);
      }

      db.setAllRowsWeight(10.0);
      for (const auto& db_row: db) {
        CHECK_EQ(db_row.weight(), 10.0);
      }

      CHECK_EQ(db.weight(), 10.0 * db.size());

      const std::size_t nbr = db.nbRows();
      for (auto i = static_cast< std::size_t >(0); i < nbr; ++i) {
        if (i % 2) db.setWeight(i, 2.0);
      }

      auto index = static_cast< std::size_t >(0);
      for (const auto& row: db) {
        if (index % 2) {
          CHECK_EQ(row.weight(), 2.0);
          CHECK_EQ(db.weight(index), 2.0);
        } else {
          CHECK_EQ(row.weight(), 10.0);
          CHECK_EQ(db.weight(index), 10.0);
        }
        ++index;
      }
    }   // namespace gum_tests
  }

  GUM_TEST(_db2) {
    gum::learning::DBTranslatorSet                set;
    std::vector< std::string >                    missing{"?", "N/A", "???"};
    gum::LabelizedVariable                        var("var", "", {"L0", "L1", "L2"});
    gum::learning::DBTranslator4LabelizedVariable translator(var, missing, true, 3);
    set.insertTranslator(translator, 0);
    set.insertTranslator(translator, 1);
    set.insertTranslator(translator, 2);
    set[0].setVariableName("v1");
    set[1].setVariableName("v2");
    set[2].setVariableName("v3");

    gum::learning::DatabaseTable database(set);
    CHECK_EQ(database.content().size(), static_cast< gum::Size >(0));
    CHECK_EQ(database.variableNames().size(), static_cast< gum::Size >(3));
    CHECK_EQ(database.nbVariables(), static_cast< std::size_t >(3));

    const auto xmiss = gum::learning::DatabaseTable::IsMissing::False;
    gum::learning::DBRow< gum::learning::DBTranslatedValue > row(
        3,
        gum::learning::DBTranslatedValue{std::size_t(1)},
        1.0);
    database.insertRow(row, xmiss);
    CHECK_EQ(database.size(), static_cast< gum::Size >(1));

    typename gum::learning::DatabaseTable::HandlerSafe handler(database);
    typename gum::learning::DatabaseTable::Handler     uhandler(database);
    database.insertRow(row, xmiss);
    database.insertRow(row, xmiss);
    database.insertRow(row, xmiss);
    database.insertRow(row, xmiss);
    database.insertRow(std::move(row), xmiss);
    CHECK_EQ(database.content().size(), static_cast< gum::Size >(6));

    CHECK_EQ(handler.range().second, static_cast< std::size_t >(6));
    CHECK_EQ(handler.size(), static_cast< gum::Size >(6));
    CHECK_EQ(handler.DBSize(), static_cast< gum::Size >(6));
    CHECK_EQ(uhandler.size(), static_cast< gum::Size >(1));
    CHECK_EQ(uhandler.DBSize(), static_cast< gum::Size >(6));

    handler.setRange(1, 4);
    CHECK_EQ(handler.size(), static_cast< gum::Size >(3));
    CHECK_EQ(handler.DBSize(), static_cast< gum::Size >(6));
    CHECK_EQ(handler.numRow(), static_cast< std::size_t >(0));
    uhandler.setRange(1, 4);
    CHECK_EQ(uhandler.size(), static_cast< gum::Size >(3));
    CHECK_EQ(uhandler.DBSize(), static_cast< gum::Size >(6));
    CHECK_EQ(uhandler.numRow(), static_cast< std::size_t >(0));
    handler.nextRow();
    CHECK_EQ(handler.numRow(), static_cast< std::size_t >(1));

    auto handler2(handler);
    CHECK_EQ(handler2.size(), static_cast< gum::Size >(3));
    CHECK_EQ(handler2.DBSize(), static_cast< gum::Size >(6));
    CHECK_EQ(handler2.range().second, static_cast< std::size_t >(4));
    CHECK_EQ(handler2.numRow(), static_cast< std::size_t >(1));
    handler2.nextRow();
    CHECK_EQ(handler2.numRow(), static_cast< std::size_t >(2));

    auto uhandler2(uhandler);
    CHECK_EQ(uhandler2.size(), static_cast< gum::Size >(3));
    CHECK_EQ(uhandler2.DBSize(), static_cast< gum::Size >(6));
    CHECK_EQ(uhandler2.range().second, static_cast< std::size_t >(4));
    CHECK_EQ(uhandler2.numRow(), static_cast< std::size_t >(0));
    uhandler2.nextRow();
    CHECK_EQ(uhandler2.numRow(), static_cast< std::size_t >(1));

    auto handler3(std::move(handler2));
    CHECK_EQ(handler3.size(), static_cast< gum::Size >(3));
    CHECK_EQ(handler3.DBSize(), static_cast< gum::Size >(6));
    CHECK_EQ(handler3.range().first, static_cast< std::size_t >(1));
    CHECK_EQ(handler3.range().second, static_cast< std::size_t >(4));
    CHECK_EQ(handler3.numRow(), static_cast< std::size_t >(2));

    auto uhandler3(std::move(uhandler2));
    CHECK_EQ(uhandler3.size(), static_cast< gum::Size >(3));
    CHECK_EQ(uhandler3.DBSize(), static_cast< gum::Size >(6));
    CHECK_EQ(uhandler3.range().first, static_cast< std::size_t >(1));
    CHECK_EQ(uhandler3.range().second, static_cast< std::size_t >(4));
    CHECK_EQ(uhandler3.numRow(), static_cast< std::size_t >(1));

    handler2 = handler;
    CHECK_EQ(handler.range().second, static_cast< std::size_t >(4));
    CHECK_EQ(handler.size(), static_cast< gum::Size >(3));
    CHECK_EQ(handler.DBSize(), static_cast< gum::Size >(6));
    CHECK_EQ(handler.numRow(), static_cast< std::size_t >(1));

    uhandler2 = uhandler;
    CHECK_EQ(uhandler.range().second, static_cast< std::size_t >(4));
    CHECK_EQ(uhandler.size(), static_cast< gum::Size >(3));
    CHECK_EQ(uhandler.DBSize(), static_cast< gum::Size >(6));
    CHECK_EQ(uhandler.numRow(), static_cast< std::size_t >(0));

    handler2 = std::move(handler3);
    CHECK_EQ(handler2.size(), static_cast< gum::Size >(3));
    CHECK_EQ(handler2.DBSize(), static_cast< gum::Size >(6));
    CHECK_EQ(handler2.range().second, static_cast< std::size_t >(4));
    CHECK_EQ(handler2.numRow(), static_cast< std::size_t >(2));

    uhandler2 = std::move(uhandler3);
    CHECK_EQ(uhandler2.size(), static_cast< gum::Size >(3));
    CHECK_EQ(uhandler2.DBSize(), static_cast< gum::Size >(6));
    CHECK_EQ(uhandler2.range().second, static_cast< std::size_t >(4));
    CHECK_EQ(uhandler2.numRow(), static_cast< std::size_t >(1));

    auto&       row2 = handler2.rowSafe();
    const auto& xrow = row2.row();
    CHECK_EQ(xrow.size(), static_cast< gum::Size >(3));
    CHECK_EQ(xrow[1].discr_val, std::size_t(1));

    CHECK_EQ(handler2.hasRows(), true);
    handler2.nextRow();
    CHECK_EQ(handler2.hasRows(), false);
    handler2.reset();
    CHECK_EQ(handler2.hasRows(), true);
    CHECK_EQ(handler2.numRow(), static_cast< std::size_t >(0));

    const auto& vars = handler2.variableNames();
    CHECK_EQ(vars[1], "v2");
    CHECK_EQ(handler2.nbVariables(), static_cast< std::size_t >(3));

    uhandler2.nextRow();
    auto&       urow2 = uhandler2.rowSafe();
    const auto& uxrow = urow2.row();
    CHECK_EQ(uxrow.size(), static_cast< gum::Size >(3));
    CHECK_EQ(uxrow[1].discr_val, std::size_t(1));

    CHECK_EQ(uhandler2.hasRows(), true);
    uhandler2.nextRow();
    CHECK_EQ(uhandler2.hasRows(), false);
    uhandler2.reset();
    CHECK_EQ(uhandler2.hasRows(), true);
    CHECK_EQ(uhandler2.numRow(), static_cast< std::size_t >(0));

    const auto& uvars = uhandler2.variableNames();
    CHECK_EQ(uvars[1], "v2");
    CHECK_EQ(uhandler2.nbVariables(), static_cast< std::size_t >(3));

    // check that we cannot convert an unsafe handler into a safe one
    CHECK_THROWS_AS(handler2 = uhandler2, std::bad_cast&);
    gum::learning::DatabaseTable::Handler& uxhandler2 = handler2;
    CHECK_THROWS_AS(uxhandler2 = uhandler2, std::bad_cast&);
  }

  GUM_TEST(_db3) {
    gum::learning::DBTranslatorSet                set;
    std::vector< std::string >                    missing{"?", "N/A", "???"};
    gum::LabelizedVariable                        var("var", "", {"L0", "L1", "L2"});
    gum::learning::DBTranslator4LabelizedVariable translator(var, missing, true, 3);
    set.insertTranslator(translator, 0);
    set.insertTranslator(translator, 1);
    set.insertTranslator(translator, 2);
    set[0].setVariableName("v1");
    set[1].setVariableName("v2");
    set[2].setVariableName("v3");

    gum::learning::DatabaseTable database(set);
    CHECK_EQ(database.variableNames().size(), static_cast< gum::Size >(3));
    CHECK_EQ(database.nbVariables(), static_cast< std::size_t >(3));

    const auto xmiss = gum::learning::DatabaseTable::IsMissing::False;
    gum::learning::DBRow< gum::learning::DBTranslatedValue > row(
        3,
        gum::learning::DBTranslatedValue{std::size_t(2)},
        1.0f);
    database.insertRow(row, xmiss);
    CHECK_EQ(database.content().size(), static_cast< gum::Size >(1));

    const auto dom1 = database.domainSizes();
    CHECK_EQ(dom1.size(), std::size_t(3));
    CHECK_EQ(dom1[0], std::size_t(3));
    CHECK_EQ(dom1[1], std::size_t(3));
    CHECK_EQ(dom1[2], std::size_t(3));
    CHECK_EQ(database.domainSize(0), dom1[0]);
    CHECK_EQ(database.domainSize(1), dom1[1]);
    CHECK_EQ(database.domainSize(2), dom1[2]);

    gum::learning::DBRow< gum::learning::DBTranslatedValue > row2(
        3,
        gum::learning::DBTranslatedValue{std::size_t(1)},
        1.0f);
    database.insertRow(row2, xmiss);
    gum::learning::DBRow< gum::learning::DBTranslatedValue > row3(
        3,
        gum::learning::DBTranslatedValue{std::size_t(0)},
        1.0f);
    database.insertRow(std::move(row3), xmiss);
    CHECK_EQ(database.content().size(), static_cast< gum::Size >(3));

    std::vector< gum::learning::DatabaseTable::IsMissing > is_miss(
        4,
        gum::learning::DatabaseTable::IsMissing::False);
    database.insertRows(
        std::vector< gum::learning::DBRow< gum::learning::DBTranslatedValue > >(4, row),
        is_miss);
    CHECK_EQ(database.content().size(), static_cast< gum::Size >(7));
    std::vector< gum::learning::DBRow< gum::learning::DBTranslatedValue > > vectx(4, row2);
    database.insertRows(vectx, is_miss);
    CHECK_EQ(database.content().size(), static_cast< gum::Size >(11));
    std::vector< gum::learning::DBRow< gum::learning::DBTranslatedValue > > vecty(2, row);
    is_miss.resize(2);
    database.insertRows(std::move(vecty), is_miss);
    CHECK_EQ(database.content().size(), static_cast< gum::Size >(13));

    database.eraseRow(12);
    database.eraseRow(5);
    CHECK_EQ(database.content().size(), static_cast< gum::Size >(11));
    database.eraseFirstRow();
    database.eraseLastRow();
    database.eraseFirstRows(2);
    CHECK_EQ(database.content().size(), static_cast< gum::Size >(7));
    database.eraseLastRows(1);
    CHECK_EQ(database.content().size(), static_cast< gum::Size >(6));
    database.eraseRows(2, 4);
    CHECK_EQ(database.content().size(), static_cast< gum::Size >(4));
    database.eraseAllRows();
    CHECK_EQ(database.content().size(), static_cast< gum::Size >(0));
    CHECK_EQ(database.content().size(), static_cast< gum::Size >(0));

    {
      std::vector< std::string > new_names{"x1", "x2", "x3"};
      CHECK_EQ(database.variableNames()[1], "v2");
      database.setVariableNames(new_names);
      CHECK_EQ(database.variableNames()[1], "x2");
      std::vector< std::string > names2{"y1", "y2", "y3"};
      database.setVariableNames(names2);
      CHECK_EQ(database.variableNames()[1], "y2");

      database.clear();
      CHECK_EQ(database.variableNames().size(), static_cast< gum::Size >(0));
    }
  }

  GUM_TEST(_db4) {
    gum::learning::DBTranslatorSet                 set;
    std::vector< std::string >                     missing{"?", "N/A", "???"};
    gum::ContinuousVariable< double >              var("var", "");
    gum::learning::DBTranslator4ContinuousVariable translator(var, missing, true);
    set.insertTranslator(translator, 0);
    set.insertTranslator(translator, 1);
    set.insertTranslator(translator, 2);
    set[0].setVariableName("v1");
    set[1].setVariableName("v2");
    set[2].setVariableName("v3");

    gum::learning::DatabaseTable database(set);
    CHECK_EQ(database.content().size(), static_cast< gum::Size >(0));
    CHECK_EQ(database.variableNames().size(), static_cast< gum::Size >(3));
    CHECK_EQ(database.nbVariables(), static_cast< std::size_t >(3));

    const auto xmiss = gum::learning::DatabaseTable::IsMissing::False;
    gum::learning::DBRow< gum::learning::DBTranslatedValue > row(
        3,
        gum::learning::DBTranslatedValue{2.0f},
        1.0f);
    database.insertRow(row, xmiss);
    database.insertRow(row, xmiss);
    database.insertRow(row, xmiss);
    database.insertRow(row, xmiss);
    CHECK_EQ(database.content().size(), static_cast< gum::Size >(4));

    gum::learning::DatabaseTable database2 = database;
    CHECK_EQ(database2.content().size(), static_cast< gum::Size >(4));
    CHECK_EQ(database2.variableNames().size(), static_cast< gum::Size >(3));
    CHECK_EQ(database2.nbVariables(), static_cast< std::size_t >(3));

    gum::learning::DBRow< gum::learning::DBTranslatedValue > row2(
        2,
        gum::learning::DBTranslatedValue{2.0f},
        1.0f);
    CHECK_THROWS_AS(database2.insertRow(row2, xmiss), const gum::SizeError&);

    gum::learning::DBRow< gum::learning::DBTranslatedValue > row3(
        3,
        gum::learning::DBTranslatedValue{4.0f},
        1.0f);
    gum::learning::DBRow< gum::learning::DBTranslatedValue > row4(
        3,
        gum::learning::DBTranslatedValue{5.0f},
        1.0f);
    std::vector< gum::learning::DatabaseTable::IsMissing > is_miss(
        2,
        gum::learning::DatabaseTable::IsMissing::False);
    database2.insertRows({row3, row4}, is_miss);
    auto handler2 = database2.beginSafe();
    auto handler3 = database2.endSafe();
    handler2.setRange(4, 6);
    handler3.setRange(5, 6);
    CHECK_EQ(handler2.row()[0].cont_val, 4.0f);
    CHECK_EQ(handler3.row()[0].cont_val, 5.0f);
    database2.eraseLastRow();
    CHECK_EQ(handler2.row()[0].cont_val, 4.0f);
    CHECK_THROWS_AS(handler3.rowSafe()[0], const gum::OutOfBounds&);
    database2.insertRow(row4, xmiss);

    auto uhandler2 = database2.begin();
    auto uhandler3 = database2.end();
    uhandler2.setRange(4, 6);
    uhandler3.setRange(5, 6);
    CHECK_EQ(uhandler2.row()[0].cont_val, 4.0f);
    CHECK_EQ(uhandler3.row()[0].cont_val, 5.0f);
    database2.eraseLastRow();
    CHECK_EQ(uhandler2.row()[0].cont_val, 4.0f);
    CHECK_EQ(uhandler3.size(), static_cast< gum::Size >(1));

    gum::learning::DatabaseTable database3(std::move(database2));
    database2 = std::move(database);
    CHECK_EQ(database2.content().size(), static_cast< gum::Size >(4));
    CHECK_EQ(database.content().size(), static_cast< gum::Size >(0));
    database = std::move(database3);
    CHECK_EQ(database.content().size(), static_cast< gum::Size >(5));

    handler2 = database.handlerSafe();
    CHECK_EQ(handler2.range().second, static_cast< std::size_t >(5));
    handler2.nextRow();
    handler2.nextRow();
    handler2.nextRow();
    handler3 = std::move(handler2);
    CHECK_EQ(handler3.range().second, static_cast< std::size_t >(5));
    CHECK(handler3.hasRows());
    handler3.nextRow();
    CHECK(handler3.hasRows());
    handler3.nextRow();
    CHECK_EQ(handler3.hasRows(), false);
  }

  GUM_TEST(_db5) {
    {
      gum::learning::DBTranslatorSet                 set;
      std::vector< std::string >                     missing{"?", "N/A", "???"};
      gum::ContinuousVariable< double >              var("var", "");
      gum::learning::DBTranslator4ContinuousVariable translator(var, missing, true);
      set.insertTranslator(translator, 0);
      set.insertTranslator(translator, 1);
      set.insertTranslator(translator, 2);
      set[0].setVariableName("v1");
      set[1].setVariableName("v2");
      set[2].setVariableName("v3");
      gum::learning::DatabaseTable database(set);

      std::vector< std::string > vect{"v1", "v2", "v3"};
      database.setVariableNames(vect, false);
      CHECK_EQ(database.variableNames().size(), static_cast< gum::Size >(3));
      CHECK_EQ(database.nbVariables(), static_cast< std::size_t >(3));

      const auto xmiss = gum::learning::DatabaseTable::IsMissing::False;
      gum::learning::DBRow< gum::learning::DBTranslatedValue > row(
          3,
          gum::learning::DBTranslatedValue{2.0f},
          1.0f);
      database.insertRow(row, xmiss);
      database.insertRow(row, xmiss);
      database.insertRow(row, xmiss);
      database.insertRow(row, xmiss);
      CHECK_EQ(database.content().size(), static_cast< gum::Size >(4));

      gum::learning::DBRow< gum::learning::DBTranslatedValue > row3(
          3,
          gum::learning::DBTranslatedValue{4.0f},
          1.0f);
      gum::learning::DBRow< gum::learning::DBTranslatedValue > row4(
          3,
          gum::learning::DBTranslatedValue{5.0f},
          1.0f);
      std::vector< gum::learning::DatabaseTable::IsMissing > is_miss(
          2,
          gum::learning::DatabaseTable::IsMissing::False);
      database.insertRows({row3, row4}, is_miss);
      typename gum::learning::DatabaseTable::Handler handler(database);

      int x = 0;
      for (const auto& row: handler) {
        x++;
        CHECK_EQ(row.size(), static_cast< gum::Size >(3));
      }
      CHECK_EQ(x, 6);

      handler.setRange(1, 3);
      x = 0;
      for (const auto& row: handler) {
        x++;
        CHECK_EQ(row.size(), static_cast< gum::Size >(3));
      }
      CHECK_EQ(x, 2);
    }
  }

  GUM_TEST(_db6) {
    std::vector< std::string >                     missing{"?", "N/A", "???"};
    gum::ContinuousVariable< double >              var("var", "");
    gum::learning::DBTranslator4ContinuousVariable translator(var, missing, true);

    gum::learning::DatabaseTable database;
    translator.setVariableName("v1");
    database.insertTranslator(translator, 0);
    translator.setVariableName("v2");
    database.insertTranslator(translator, 1);
    translator.setVariableName("v3");
    database.insertTranslator(translator, 2);

    CHECK_EQ(database.variableNames().size(), static_cast< gum::Size >(3));
    CHECK_EQ(database.nbVariables(), static_cast< std::size_t >(3));
    CHECK_EQ(database.variableNames()[0], "v1");
    CHECK_EQ(database.variableNames()[1], "v2");
    CHECK_EQ(database.variableNames()[2], "v3");
    CHECK_EQ(database.variable(0).name(), "v1");
    CHECK_EQ(database.variable(1).name(), "v2");
    CHECK_EQ(database.variable(2).name(), "v3");

    database.ignoreColumn(4);
    CHECK_THROWS_AS(database.insertTranslator(translator, 4), const gum::OperationNotAllowed&);

    const auto xmiss = gum::learning::DatabaseTable::IsMissing::False;
    gum::learning::DBRow< gum::learning::DBTranslatedValue > row(
        3,
        gum::learning::DBTranslatedValue{2.0f},
        1.0f);
    database.insertRow(row, xmiss);
    database.insertRow(row, xmiss);
    database.insertRow(row, xmiss);
    database.insertRow(row, xmiss);
    CHECK_EQ(database.content().size(), static_cast< gum::Size >(4));
    CHECK_EQ(database.nbRows(), static_cast< std::size_t >(4));
    CHECK(!database.hasMissingValues());

    GUM_CHECK_ASSERT_THROWS_NOTHING(database.insertTranslator(translator, 5));
    GUM_CHECK_ASSERT_THROWS_NOTHING(database.insertTranslator(translator, 5, false));
    CHECK(database.hasMissingValues());
    CHECK_EQ(database.nbVariables(), static_cast< std::size_t >(5));
    database.eraseTranslators(5, true);
    CHECK(!database.hasMissingValues());
    CHECK_EQ(database.nbVariables(), static_cast< std::size_t >(3));
    CHECK_EQ(database.content()[0].size(), static_cast< gum::Size >(3));

    GUM_CHECK_ASSERT_THROWS_NOTHING(database.eraseTranslators(10));
    database.eraseTranslators(1);
    CHECK_EQ(database.variableNames().size(), static_cast< gum::Size >(2));
    CHECK_EQ(database.nbVariables(), static_cast< std::size_t >(2));
    CHECK_EQ(database.variableNames()[0], "v1");
    CHECK_EQ(database.variableNames()[1], "v3");
    CHECK_EQ(database.variable(0).name(), "v1");
    CHECK_EQ(database.variable(1).name(), "v3");
    CHECK_EQ(database.content()[0].size(), static_cast< gum::Size >(2));
    CHECK_EQ(database.content()[1].size(), static_cast< gum::Size >(2));
    CHECK_EQ(database.content()[2].size(), static_cast< gum::Size >(2));
    CHECK_EQ(database.content()[3].size(), static_cast< gum::Size >(2));

    std::vector< std::string > row2(4, "3.0");
    database.insertRow(row2);
    database.insertRow(row2);

    gum::learning::DBRow< gum::learning::DBTranslatedValue > row3(
        2,
        gum::learning::DBTranslatedValue{4.0f},
        1.0f);
    database.insertRow(row3, xmiss);
    database.insertRow(row3, xmiss);
    CHECK_EQ(database.content().size(), static_cast< gum::Size >(8));
  }

  GUM_TEST(_db_parallel) {
    {
      gum::learning::DBTranslatorSet                 set;
      std::vector< std::string >                     missing{"?", "N/A", "???"};
      gum::ContinuousVariable< double >              var("var", "");
      gum::learning::DBTranslator4ContinuousVariable translator(var, missing, true);
      set.insertTranslator(translator, 0);
      set.insertTranslator(translator, 1);
      set.insertTranslator(translator, 2);
      set[0].setVariableName("v1");
      set[1].setVariableName("v2");
      set[2].setVariableName("v3");
      gum::learning::DatabaseTable database(set);
      CHECK_EQ(database.content().size(), static_cast< gum::Size >(0));
      CHECK_EQ(database.variableNames().size(), static_cast< gum::Size >(3));

      std::vector< std::string > vect{"v1", "v2", "v3"};
      database.setVariableNames(vect);
      CHECK_EQ(database.variableNames().size(), static_cast< gum::Size >(3));
      CHECK_EQ(database.nbVariables(), static_cast< std::size_t >(3));

      const auto xmiss = gum::learning::DatabaseTable::IsMissing::False;
      gum::learning::DBRow< gum::learning::DBTranslatedValue > row(
          3,
          gum::learning::DBTranslatedValue{2.0f},
          1.0f);
      database.insertRow(row, xmiss);
      database.insertRow(row, xmiss);
      database.insertRow(row, xmiss);
      database.insertRow(row, xmiss);
      CHECK_EQ(database.content().size(), static_cast< gum::Size >(4));

      gum::learning::DBRow< gum::learning::DBTranslatedValue > row3(
          3,
          gum::learning::DBTranslatedValue{4.0f},
          1.0f);
      gum::learning::DBRow< gum::learning::DBTranslatedValue > row4(
          3,
          gum::learning::DBTranslatedValue{5.0f},
          1.0f);
      std::vector< gum::learning::DatabaseTable::IsMissing > is_miss(
          2,
          gum::learning::DatabaseTable::IsMissing::False);
      database.insertRows({row3, row4}, is_miss);

      const unsigned int num_threads = gum::getNumberOfThreads();

      std::vector< gum::learning::DatabaseTable::Handler* > handlers(num_threads);
      std::vector< std::thread* >                           threads(num_threads);
      std::vector< int >                                    nb(num_threads);

      for (unsigned int i = 0; i < num_threads; ++i) {
        threads[i] = new std::thread(&DatabaseTableTestSuite::_create_handler_,
                                     &database,
                                     &(handlers[i]),
                                     &(nb[i]));
      }

      for (unsigned int i = 0; i < num_threads; ++i) {
        threads[i]->join();
      }

      for (unsigned int i = 0; i < num_threads; ++i) {
        delete threads[i];
        delete handlers[i];
      }

      for (unsigned int i = 0; i < num_threads; ++i) {
        CHECK_EQ(nb[i], 6);
      }
    }
  }

  GUM_TEST(_db_parallel2) {
    {
      gum::learning::DBTranslatorSet                 set;
      std::vector< std::string >                     missing{"?", "N/A", "???"};
      gum::ContinuousVariable< double >              var("var", "");
      gum::learning::DBTranslator4ContinuousVariable translator(var, missing, true);
      set.insertTranslator(translator, 0);
      set.insertTranslator(translator, 1);
      set.insertTranslator(translator, 2);
      set[0].setVariableName("v1");
      set[1].setVariableName("v2");
      set[2].setVariableName("v3");
      gum::learning::DatabaseTable database(set);
      CHECK_EQ(database.content().size(), static_cast< gum::Size >(0));
      CHECK_EQ(database.variableNames().size(), static_cast< gum::Size >(3));

      std::vector< std::string > vect{"v1", "v2", "v3"};
      database.setVariableNames(vect);
      CHECK_EQ(database.variableNames().size(), static_cast< gum::Size >(3));
      CHECK_EQ(database.nbVariables(), static_cast< std::size_t >(3));

      const auto xmiss = gum::learning::DatabaseTable::IsMissing::False;
      gum::learning::DBRow< gum::learning::DBTranslatedValue > row(
          3,
          gum::learning::DBTranslatedValue{2.0f},
          1.0f);
      database.insertRow(row, xmiss);
      database.insertRow(row, xmiss);
      database.insertRow(row, xmiss);
      database.insertRow(row, xmiss);
      CHECK_EQ(database.content().size(), static_cast< gum::Size >(4));

      gum::learning::DBRow< gum::learning::DBTranslatedValue > row3(
          3,
          gum::learning::DBTranslatedValue{4.0f},
          1.0f);
      gum::learning::DBRow< gum::learning::DBTranslatedValue > row4(
          3,
          gum::learning::DBTranslatedValue{5.0f},
          1.0f);
      std::vector< gum::learning::DatabaseTable::IsMissing > is_miss(
          2,
          gum::learning::DatabaseTable::IsMissing::False);
      database.insertRows({row3, row4}, is_miss);

      const unsigned int num_threads = gum::getNumberOfThreads();

      std::vector< gum::learning::DatabaseTable::HandlerSafe* > handlers(num_threads);
      std::vector< std::thread* >                               threads(num_threads);
      std::vector< int >                                        nb(num_threads);

      for (unsigned int i = 0; i < num_threads; ++i) {
        threads[i] = new std::thread(&DatabaseTableTestSuite::_create_handler_safe_,
                                     &database,
                                     &(handlers[i]),
                                     &(nb[i]));
      }

      for (unsigned int i = 0; i < num_threads; ++i) {
        threads[i]->join();
      }

      for (unsigned int i = 0; i < num_threads; ++i) {
        delete threads[i];
        delete handlers[i];
      }

      for (unsigned int i = 0; i < num_threads; ++i) {
        CHECK_EQ(nb[i], 6);
      }
    }
  }

  GUM_TEST(_iterators) {
    {
      gum::learning::DBTranslatorSet                 set;
      std::vector< std::string >                     missing{"?", "N/A", "???"};
      gum::ContinuousVariable< double >              var("var", "");
      gum::learning::DBTranslator4ContinuousVariable translator(var, missing, true);
      set.insertTranslator(translator, 0);
      set.insertTranslator(translator, 1);
      set.insertTranslator(translator, 2);
      set[0].setVariableName("v1");
      set[1].setVariableName("v2");
      set[2].setVariableName("v3");
      gum::learning::DatabaseTable database(set);
      CHECK_EQ(database.content().size(), static_cast< gum::Size >(0));
      CHECK_EQ(database.variableNames().size(), static_cast< gum::Size >(3));

      std::vector< std::string > vect{"v1", "v2", "v3"};
      database.setVariableNames(vect);
      CHECK_EQ(database.variableNames().size(), static_cast< gum::Size >(3));
      CHECK_EQ(database.nbVariables(), static_cast< std::size_t >(3));

      const auto xmiss = gum::learning::DatabaseTable::IsMissing::False;
      gum::learning::DBRow< gum::learning::DBTranslatedValue > row(
          3,
          gum::learning::DBTranslatedValue{2.0f},
          1.0f);
      database.insertRow(row, xmiss);
      database.insertRow(row, xmiss);
      database.insertRow(row, xmiss);
      database.insertRow(row, xmiss);
      CHECK_EQ(database.content().size(), static_cast< gum::Size >(4));

      int nb_col1 = 0, nb_col2 = 0;
      for (const auto& row: database) {
        const auto& r = row.row();
        nb_col1 += (int)r[0].cont_val;
        nb_col2 += (int)r[1].cont_val;
      }
      CHECK_EQ(nb_col1, 8);
      CHECK_EQ(nb_col2, 8);

      nb_col1 = 0;
      nb_col2 = 0;
      for (auto iter = database.begin(); iter != database.end(); ++iter) {
        const auto& r = iter->row();
        nb_col1 += (int)r[0].cont_val;
        nb_col2 += (int)r[1].cont_val;
      }
      CHECK_EQ(nb_col1, 8);
      CHECK_EQ(nb_col2, 8);

      nb_col1 = 0;
      nb_col2 = 0;
      for (auto iter = database.beginSafe(); iter != database.endSafe(); ++iter) {
        const auto& r = (*iter).row();
        nb_col1 += (int)r[0].cont_val;
        nb_col2 += (int)r[1].cont_val;
      }
      CHECK_EQ(nb_col1, 8);
      CHECK_EQ(nb_col2, 8);

      nb_col1 = 0;
      nb_col2 = 0;
      for (auto iter = database.beginSafe(); iter != database.endSafe(); ++iter) {
        const auto& r = iter->row();
        nb_col1 += (int)r[0].cont_val;
        nb_col2 += (int)r[1].cont_val;
      }
      CHECK_EQ(nb_col1, 8);
      CHECK_EQ(nb_col2, 8);

      gum::learning::DBRow< gum::learning::DBTranslatedValue > row3(
          3,
          gum::learning::DBTranslatedValue{4.0f},
          1.0f);
      gum::learning::DBRow< gum::learning::DBTranslatedValue > row4(
          3,
          gum::learning::DBTranslatedValue{5.0f},
          1.0f);
      std::vector< gum::learning::DatabaseTable::IsMissing > is_miss(
          2,
          gum::learning::DatabaseTable::IsMissing::False);
      database.insertRows({row3, row4}, is_miss);

      nb_col1 = 0;
      nb_col2 = 0;
      for (const auto& row: database) {
        const auto& r = row.row();
        nb_col1 += (int)r[0].cont_val;
        nb_col2 += (int)r[1].cont_val;
      }
      CHECK_EQ(nb_col1, 17);
      CHECK_EQ(nb_col2, 17);

      nb_col1 = 0;
      nb_col2 = 0;
      for (auto iter = database.beginSafe(); iter != database.endSafe(); ++iter) {
        const auto& r = (*iter).row();
        nb_col1 += (int)r[0].cont_val;
        nb_col2 += (int)r[1].cont_val;
      }
      CHECK_EQ(nb_col1, 17);
      CHECK_EQ(nb_col2, 17);
    }
  }

  GUM_TEST(_ignored_colums) {
    gum::learning::DBTranslatorSet                 set;
    std::vector< std::string >                     missing{"?", "N/A", "???"};
    gum::ContinuousVariable< double >              var("var", "");
    gum::learning::DBTranslator4ContinuousVariable translator(var, missing, true);
    for (std::size_t i = std::size_t(0); i < std::size_t(6); ++i)
      set.insertTranslator(translator, i);
    gum::learning::DatabaseTable database(set);
    CHECK_EQ(database.content().size(), static_cast< gum::Size >(0));
    CHECK_EQ(database.variableNames().size(), static_cast< gum::Size >(6));
    std::vector< std::string > names{"v0", "v1", "v2", "v3", "v4", "v5"};
    database.setVariableNames(names, true);
    const auto& dbnames = database.variableNames();
    const auto& content = database.content();
    CHECK_EQ(dbnames[0], "v0");
    CHECK_EQ(dbnames[1], "v1");
    CHECK_EQ(dbnames[2], "v2");
    CHECK_EQ(dbnames[3], "v3");

    std::vector< std::string > row{"0", "1", "2", "3", "4", "5"};
    database.insertRow(row);
    database.insertRow(row);
    CHECK_EQ(database.content().size(), std::size_t(2));
    CHECK_EQ(content[0][0].cont_val, 0.0f);
    CHECK_EQ(content[0][1].cont_val, 1.0f);
    CHECK_EQ(content[0][2].cont_val, 2.0f);
    CHECK_EQ(content[0][3].cont_val, 3.0f);
    CHECK_EQ(content[1][0].cont_val, 0.0f);
    CHECK_EQ(content[1][1].cont_val, 1.0f);
    CHECK_EQ(content[1][2].cont_val, 2.0f);
    CHECK_EQ(content[1][3].cont_val, 3.0f);

    database.ignoreColumn(0, true);
    CHECK_EQ(dbnames.size(), std::size_t(5));
    CHECK_EQ(dbnames[0], "v1");
    CHECK_EQ(dbnames[1], "v2");
    CHECK_EQ(dbnames[2], "v3");
    CHECK_EQ(dbnames[3], "v4");
    CHECK_EQ(database.content().size(), std::size_t(2));
    CHECK_EQ(database.content()[0].size(), std::size_t(5));
    CHECK_EQ(content[0][0].cont_val, 1.0f);
    CHECK_EQ(content[0][1].cont_val, 2.0f);
    CHECK_EQ(content[0][2].cont_val, 3.0f);
    CHECK_EQ(content[0][3].cont_val, 4.0f);
    CHECK_EQ(content[1][0].cont_val, 1.0f);
    CHECK_EQ(content[1][1].cont_val, 2.0f);
    CHECK_EQ(content[1][2].cont_val, 3.0f);
    CHECK_EQ(content[1][3].cont_val, 4.0f);

    database.ignoreColumn(1, false);
    CHECK_EQ(dbnames.size(), std::size_t(4));
    CHECK_EQ(dbnames[0], "v1");
    CHECK_EQ(dbnames[1], "v3");
    CHECK_EQ(dbnames[2], "v4");
    CHECK_EQ(dbnames[3], "v5");
    CHECK_EQ(database.content().size(), std::size_t(2));
    CHECK_EQ(database.content()[0].size(), std::size_t(4));
    CHECK_EQ(content[0][0].cont_val, 1.0f);
    CHECK_EQ(content[0][1].cont_val, 3.0f);
    CHECK_EQ(content[0][2].cont_val, 4.0f);
    CHECK_EQ(content[0][3].cont_val, 5.0f);
    CHECK_EQ(content[1][0].cont_val, 1.0f);
    CHECK_EQ(content[1][1].cont_val, 3.0f);
    CHECK_EQ(content[1][2].cont_val, 4.0f);
    CHECK_EQ(content[1][3].cont_val, 5.0f);

    const auto ignored_vect = database.ignoredColumns();
    CHECK_EQ(ignored_vect.size(), std::size_t(3));
    CHECK_EQ(ignored_vect[0], std::size_t(0));
    CHECK_EQ(ignored_vect[1], std::size_t(2));
    CHECK_EQ(ignored_vect[2], std::size_t(6));

    database.ignoreColumn(3, true);
    CHECK_EQ(dbnames.size(), std::size_t(3));
    CHECK_EQ(dbnames[0], "v1");
    CHECK_EQ(dbnames[1], "v4");
    CHECK_EQ(dbnames[2], "v5");
    CHECK_EQ(database.content().size(), std::size_t(2));
    CHECK_EQ(database.content()[0].size(), std::size_t(3));
    CHECK_EQ(content[0][0].cont_val, 1.0f);
    CHECK_EQ(content[0][1].cont_val, 4.0f);
    CHECK_EQ(content[0][2].cont_val, 5.0f);
    CHECK_EQ(content[1][0].cont_val, 1.0f);
    CHECK_EQ(content[1][1].cont_val, 4.0f);
    CHECK_EQ(content[1][2].cont_val, 5.0f);

    database.ignoreColumn(5, true);
    CHECK_EQ(dbnames.size(), std::size_t(2));
    database.ignoreColumn(1, true);
    CHECK_EQ(dbnames.size(), std::size_t(1));
    CHECK_EQ(content[0][0].cont_val, 4.0f);
    CHECK_EQ(content[1][0].cont_val, 4.0f);
    database.ignoreColumn(4, true);
    CHECK_EQ(dbnames.size(), std::size_t(0));
    CHECK_EQ(database.content().size(), std::size_t(0));


    gum::learning::DatabaseTable database2;
    database2.ignoreColumn(1, true);
    database2.ignoreColumn(3, true);
    {
      const auto ignored_vect = database2.ignoredColumns();
      CHECK_EQ(ignored_vect.size(), std::size_t(1));
      CHECK_EQ(ignored_vect[0], std::size_t(0));
    }

    database2.insertTranslator(translator, 5);
    {
      const auto ignored_vect = database2.ignoredColumns();
      CHECK_EQ(ignored_vect.size(), std::size_t(6));
      CHECK_EQ(ignored_vect[0], std::size_t(0));
      CHECK_EQ(ignored_vect[4], std::size_t(4));
      CHECK_EQ(ignored_vect[5], std::size_t(6));
    }

    CHECK_THROWS_AS(database2.insertTranslator(translator, 1), const gum::OperationNotAllowed&);
    database2.insertTranslator(translator, 2);
    {
      const auto cols = database2.inputColumns();
      CHECK_EQ(cols[0], std::size_t(5));
      CHECK_EQ(cols[1], std::size_t(2));

      const auto ignored_vect = database2.ignoredColumns();
      CHECK_EQ(ignored_vect.size(), std::size_t(5));
      CHECK_EQ(ignored_vect[0], std::size_t(0));
      CHECK_EQ(ignored_vect[1], std::size_t(1));
      CHECK_EQ(ignored_vect[2], std::size_t(3));
      CHECK_EQ(ignored_vect[3], std::size_t(4));
      CHECK_EQ(ignored_vect[4], std::size_t(6));
    }
  }

  GUM_TEST(_insert_translators) {
    std::vector< std::string >   missing{"?", "N/A", "???"};
    gum::learning::DatabaseTable database;

    gum::LabelizedVariable var("var0", "", {"L0", "L1", "L2"});

    database.insertTranslator(var, 0, missing);

    var.setName("var1");
    database.insertTranslator(var, 1, missing);

    var.setName("var2");
    database.insertTranslator(var, 2, missing);

    const auto& vnames = database.variableNames();
    CHECK_EQ(vnames.size(), static_cast< gum::Size >(3));
    CHECK_EQ(vnames[0], "var0");
    CHECK_EQ(vnames[1], "var1");
    CHECK_EQ(vnames[2], "var2");

    const auto xmiss = gum::learning::DatabaseTable::IsMissing::False;
    gum::learning::DBRow< gum::learning::DBTranslatedValue > row(
        3,
        gum::learning::DBTranslatedValue{std::size_t(2)},
        1.0f);
    database.insertRow(row, xmiss);
    CHECK_EQ(database.content().size(), static_cast< gum::Size >(1));

    const auto dom1 = database.domainSizes();
    CHECK_EQ(dom1.size(), std::size_t(3));
    CHECK_EQ(dom1[0], std::size_t(3));
    CHECK_EQ(dom1[1], std::size_t(3));
    CHECK_EQ(dom1[2], std::size_t(3));
    CHECK_EQ(database.domainSize(0), dom1[0]);
    CHECK_EQ(database.domainSize(1), dom1[1]);
    CHECK_EQ(database.domainSize(2), dom1[2]);

    gum::learning::DBRow< gum::learning::DBTranslatedValue > row2(
        3,
        gum::learning::DBTranslatedValue{std::size_t(1)},
        1.0f);
    database.insertRow(row2, xmiss);
    gum::learning::DBRow< gum::learning::DBTranslatedValue > row3(
        3,
        gum::learning::DBTranslatedValue{std::size_t(0)},
        1.0f);
    database.insertRow(std::move(row3), xmiss);
    CHECK_EQ(database.nbRows(), static_cast< std::size_t >(3));

    std::vector< gum::learning::DatabaseTable::IsMissing > is_miss(
        4,
        gum::learning::DatabaseTable::IsMissing::False);
    database.insertRows(
        std::vector< gum::learning::DBRow< gum::learning::DBTranslatedValue > >(4, row),
        is_miss);
    CHECK_EQ(database.content().size(), static_cast< gum::Size >(7));
    std::vector< gum::learning::DBRow< gum::learning::DBTranslatedValue > > vectx(4, row2);
    database.insertRows(vectx, is_miss);
    CHECK_EQ(database.content().size(), static_cast< gum::Size >(11));
    is_miss.resize(2);
    std::vector< gum::learning::DBRow< gum::learning::DBTranslatedValue > > vecty(2, row);
    database.insertRows(std::move(vecty), is_miss);
    CHECK_EQ(database.content().size(), static_cast< gum::Size >(13));
  }

  GUM_TEST(_reordering) {
    std::vector< std::string >   missing{"?", "N/A", "???"};
    gum::learning::DatabaseTable database;

    gum::LabelizedVariable var("var0", "", {"L1", "L2", "L0"});

    database.insertTranslator(var, 0, missing);

    gum::LabelizedVariable var1("var1", "", {"L0", "L1", "L2"});
    database.insertTranslator(var1, 1, missing);

    var.setName("var2");
    database.insertTranslator(var, 2, missing);

    const auto& vnames = database.variableNames();
    CHECK_EQ(vnames.size(), static_cast< gum::Size >(3));
    CHECK_EQ(vnames[0], "var0");
    CHECK_EQ(vnames[1], "var1");
    CHECK_EQ(vnames[2], "var2");

    const auto xmiss = gum::learning::DatabaseTable::IsMissing::False;
    gum::learning::DBRow< gum::learning::DBTranslatedValue > row(
        3,
        gum::learning::DBTranslatedValue{std::size_t(2)},
        1.0f);
    database.insertRow(row, xmiss);
    CHECK_EQ(database.content().size(), static_cast< gum::Size >(1));

    const auto dom1 = database.domainSizes();
    CHECK_EQ(dom1.size(), std::size_t(3));
    CHECK_EQ(dom1[0], std::size_t(3));
    CHECK_EQ(dom1[1], std::size_t(3));
    CHECK_EQ(dom1[2], std::size_t(3));
    CHECK_EQ(database.domainSize(0), dom1[0]);
    CHECK_EQ(database.domainSize(1), dom1[1]);
    CHECK_EQ(database.domainSize(2), dom1[2]);

    gum::learning::DBRow< gum::learning::DBTranslatedValue > row2(
        3,
        gum::learning::DBTranslatedValue{std::size_t(1)},
        1.0f);
    database.insertRow(row2, xmiss);
    gum::learning::DBRow< gum::learning::DBTranslatedValue > row3(
        3,
        gum::learning::DBTranslatedValue{std::size_t(0)},
        1.0f);
    database.insertRow(std::move(row3), xmiss);
    CHECK_EQ(database.content().size(), static_cast< gum::Size >(3));

    CHECK(database.needsReordering(0));
    CHECK_EQ(database.needsReordering(1), false);
    CHECK(database.needsReordering(2));

    const auto& content = database.content();
    database.reorder(0);
    CHECK_EQ(content[0][0].discr_val, static_cast< std::size_t >(0));
    CHECK_EQ(content[0][1].discr_val, static_cast< std::size_t >(2));
    CHECK_EQ(content[0][2].discr_val, static_cast< std::size_t >(2));

    CHECK_EQ(content[1][0].discr_val, static_cast< std::size_t >(2));
    CHECK_EQ(content[1][1].discr_val, static_cast< std::size_t >(1));
    CHECK_EQ(content[1][2].discr_val, static_cast< std::size_t >(1));

    CHECK_EQ(content[2][0].discr_val, static_cast< std::size_t >(1));
    CHECK_EQ(content[2][1].discr_val, static_cast< std::size_t >(0));
    CHECK_EQ(content[2][2].discr_val, static_cast< std::size_t >(0));

    database.reorder();
    CHECK_EQ(content[0][0].discr_val, static_cast< std::size_t >(0));
    CHECK_EQ(content[0][1].discr_val, static_cast< std::size_t >(2));
    CHECK_EQ(content[0][2].discr_val, static_cast< std::size_t >(0));

    CHECK_EQ(content[1][0].discr_val, static_cast< std::size_t >(2));
    CHECK_EQ(content[1][1].discr_val, static_cast< std::size_t >(1));
    CHECK_EQ(content[1][2].discr_val, static_cast< std::size_t >(2));

    CHECK_EQ(content[2][0].discr_val, static_cast< std::size_t >(1));
    CHECK_EQ(content[2][1].discr_val, static_cast< std::size_t >(0));
    CHECK_EQ(content[2][2].discr_val, static_cast< std::size_t >(1));
  }

  GUM_TEST(_missing_vals) {
    std::vector< std::string >   missing{"?", "N/A", "???"};
    gum::learning::DatabaseTable database;

    gum::LabelizedVariable var("var0", "", {"L1", "L2", "L0"});

    database.insertTranslator(var, 0, missing);

    gum::LabelizedVariable var1("var1", "", {"L0", "L1", "L2"});
    database.insertTranslator(var1, 1, missing);

    var.setName("var2");
    database.insertTranslator(var, 2, missing);

    var.setName("var3");
    database.insertTranslator(var, 3, missing);

    const auto& vnames = database.variableNames();
    CHECK_EQ(vnames.size(), static_cast< gum::Size >(4));
    CHECK_EQ(vnames[0], "var0");
    CHECK_EQ(vnames[1], "var1");
    CHECK_EQ(vnames[2], "var2");
    CHECK_EQ(vnames[3], "var3");

    // row 0
    std::vector< std::string > row{"L0", "L1", "L2", "L0"};
    database.insertRow(row);

    // row 1
    row[0] = "?";
    database.insertRow(row);

    // row 2
    row[0] = "L0";
    row[1] = "?";
    database.insertRow(row);

    // row 3
    row[2] = "N/A";
    database.insertRow(row);

    // row 4
    row[0] = "???";
    database.insertRow(row);

    // row 5
    row[0] = "L0";
    row[1] = "L0";
    row[2] = "L0";
    database.insertRow(row);

    CHECK(database.hasMissingValues());

    CHECK_EQ(database.hasMissingValues(0), false);
    CHECK_EQ(database.hasMissingValues(1), true);
    CHECK_EQ(database.hasMissingValues(2), true);
    CHECK_EQ(database.hasMissingValues(3), true);
    CHECK_EQ(database.hasMissingValues(4), true);
    CHECK_EQ(database.hasMissingValues(5), false);

    database.ignoreColumn(1);
    CHECK(database.hasMissingValues());
    CHECK_EQ(database.hasMissingValues(0), false);
    CHECK_EQ(database.hasMissingValues(1), true);
    CHECK_EQ(database.hasMissingValues(2), false);
    CHECK_EQ(database.hasMissingValues(3), true);
    CHECK_EQ(database.hasMissingValues(4), true);
    CHECK_EQ(database.hasMissingValues(5), false);

    database.ignoreColumn(2);
    CHECK(database.hasMissingValues());
    CHECK_EQ(database.hasMissingValues(0), false);
    CHECK_EQ(database.hasMissingValues(1), true);
    CHECK_EQ(database.hasMissingValues(2), false);
    CHECK_EQ(database.hasMissingValues(3), false);
    CHECK_EQ(database.hasMissingValues(4), true);
    CHECK_EQ(database.hasMissingValues(5), false);

    database.ignoreColumn(0);
    CHECK_EQ(database.hasMissingValues(), false);
    CHECK_EQ(database.hasMissingValues(0), false);
    CHECK_EQ(database.hasMissingValues(1), false);
    CHECK_EQ(database.hasMissingValues(2), false);
    CHECK_EQ(database.hasMissingValues(3), false);
    CHECK_EQ(database.hasMissingValues(4), false);
    CHECK_EQ(database.hasMissingValues(5), false);

    database.ignoreColumn(3);
    CHECK_EQ(database.hasMissingValues(), false);
  }

  GUM_TEST(_threads) {
    std::vector< std::string >                     missing{"?", "N/A", "???"};
    gum::ContinuousVariable< double >              var("var", "");
    gum::learning::DBTranslator4ContinuousVariable translator(var, missing, true);

    gum::learning::DatabaseTable database;
    translator.setVariableName("v1");
    database.insertTranslator(translator, 0);
    translator.setVariableName("v2");
    database.insertTranslator(translator, 1);
    translator.setVariableName("v3");
    database.insertTranslator(translator, 2);

    CHECK_EQ(database.variableNames().size(), static_cast< gum::Size >(3));
    CHECK_EQ(database.nbVariables(), static_cast< std::size_t >(3));
    CHECK_EQ(database.variableNames()[0], "v1");
    CHECK_EQ(database.variableNames()[1], "v2");
    CHECK_EQ(database.variableNames()[2], "v3");
    CHECK_EQ(database.variable(0).name(), "v1");
    CHECK_EQ(database.variable(1).name(), "v2");
    CHECK_EQ(database.variable(2).name(), "v3");

    database.ignoreColumn(4);
    CHECK_THROWS_AS(database.insertTranslator(translator, 4), const gum::OperationNotAllowed&);

    const auto xmiss = gum::learning::DatabaseTable::IsMissing::False;
    gum::learning::DBRow< gum::learning::DBTranslatedValue > row(
        3,
        gum::learning::DBTranslatedValue{2.0f},
        1.0f);
    std::size_t xsize = 1004;
    for (std::size_t i = 0; i < xsize; ++i)
      database.insertRow(row, xmiss);
    CHECK_EQ(database.content().size(), xsize);
    CHECK_EQ(database.nbRows(), xsize);
    CHECK(!database.hasMissingValues());

    translator.setVariableName("v4");

    for (int i = 0; i < 20; ++i)
      database.insertTranslator(translator, 2, false);
    CHECK(database.hasMissingValues());
    database.setMinNbRowsPerThread(10000);
    database.insertTranslator(translator, 2, false);
  }

  GUM_TEST(SameContentForAnyNumberOfThreads) {
    const std::vector< std::string >               missing{"?"};
    gum::ContinuousVariable< double >              var("var", "");
    gum::learning::DBTranslator4ContinuousVariable translator(var, missing, true);

    for (const gum::Size nb_threads: {1, 4, 16}) {
      gum::learning::DatabaseTable database;
      database.setMaxNbThreads(nb_threads);
      database.setMinNbRowsPerThread(1);
      translator.setVariableName("v0");
      database.insertTranslator(translator, 0);
      for (std::size_t i = 0; i < 1003; ++i)
        database.insertRow(std::vector< std::string >{std::to_string(i)});
      translator.setVariableName("v1");
      database.insertTranslator(translator, 1, false);   // a column of missing values

      REQUIRE_EQ(database.nbRows(), std::size_t(1003));
      std::size_t nb_errors = 0;
      for (std::size_t i = 0; i < 1003; ++i) {
        const auto& row = database.content()[i].row();
        if (row.size() != 2 || row[0].cont_val != float(i)
            || row[1].cont_val != std::numeric_limits< float >::max())
          ++nb_errors;
      }
      CHECK_EQ(nb_errors, std::size_t(0));
    }
  }

  GUM_TEST(_changeTranslator) {
    gum::learning::DBTranslatorSet                set;
    std::vector< std::string >                    missing{"?", "N/A", "???"};
    gum::learning::DBTranslator4LabelizedVariable translator(missing);
    set.insertTranslator(translator, 0);
    set.insertTranslator(translator, 1);
    set.insertTranslator(translator, 2);

    gum::learning::DatabaseTable db1(set);
    CHECK_EQ(db1.content().size(), static_cast< gum::Size >(0));
    CHECK_EQ(db1.variableNames().size(), static_cast< gum::Size >(3));

    db1.setVariableNames({"x0", "x1", "x2"}, false);

    db1.insertRow({"1", "3", "1"});
    db1.insertRow({"3", "3", "2"});

    gum::IntegerVariable intvar("X1", "");
    intvar.addValue(1);
    intvar.addValue(2);
    intvar.addValue(3);
    gum::learning::DBTranslator4IntegerVariable trans2(intvar);
    db1.changeTranslator(trans2, 0);

    db1.insertRow({"3", "3", "?"});
    const auto& c1 = db1.content();
    const auto& r1 = c1[0];
    const auto& r2 = c1[1];
    CHECK_EQ(r1[0].discr_val, static_cast< std::size_t >(0));
    CHECK_EQ(r2[0].discr_val, static_cast< std::size_t >(2));

    CHECK_THROWS_AS(db1.changeTranslator(trans2, 2), const gum::OperationNotAllowed&);

    std::vector< std::string >                  missing2{"?", "N/A", "??", "???"};
    gum::learning::DBTranslator4IntegerVariable trans3(intvar, missing2);
    CHECK_NOTHROW(db1.changeTranslator(trans3, 2));
    CHECK_EQ(r1[2].discr_val, static_cast< std::size_t >(0));
    CHECK_EQ(r2[2].discr_val, static_cast< std::size_t >(1));

    CHECK_NOTHROW(db1.changeTranslator(intvar, 1));
    CHECK_EQ(r1[1].discr_val, static_cast< std::size_t >(2));
    CHECK_EQ(r2[1].discr_val, static_cast< std::size_t >(2));


    gum::IntegerVariable intvar2("X1", "");
    intvar2.addValue(1);
    intvar2.addValue(2);
    CHECK_THROWS_AS(db1.changeTranslator(intvar2, 1), const gum::OperationNotAllowed&);

    gum::IntegerVariable intvar3("X1", "");
    intvar3.addValue(1);
    intvar3.addValue(2);
    intvar3.addValue(3);
    std::vector< std::string > missing3{"?"};
    CHECK_NOTHROW(db1.changeTranslator(intvar3, 0, true, missing3));
    CHECK_THROWS_AS(db1.changeTranslator(intvar3, 2, true, missing3),
                    const gum::OperationNotAllowed&);

    const auto induced = db1.inducedTranslators();
    CHECK(!induced.empty());
  }

  GUM_TEST(InducedTranslators) {
    gum::learning::DBTranslatorSet                set;
    std::vector< std::string >                    missing{"?", "N/A", "???"};
    gum::learning::DBTranslator4LabelizedVariable translator1(missing);
    set.insertTranslator(translator1, 0);   // induced = integer
    set.insertTranslator(translator1, 1);   // induced = numerical (4 values)
    set.insertTranslator(translator1, 2);   // induced = range
    set.insertTranslator(translator1, 3);   // induced = labelized

    gum::IntegerVariable                        var4("x4", "", {1, 2, 3, 4});
    gum::learning::DBTranslator4IntegerVariable translator4(var4, missing);
    set.insertTranslator(translator4, 4);   // induced = range

    gum::IntegerVariable                        var5("x5", "", {1, 2, 4});
    gum::learning::DBTranslator4IntegerVariable translator5(var5, missing);
    set.insertTranslator(translator5, 5);   // induced = integer

    gum::RangeVariable                        var6("x6", "", 0, 4);
    gum::learning::DBTranslator4RangeVariable translator6(var6, missing);
    set.insertTranslator(translator6, 6);   // induced = range

    gum::learning::DatabaseTable db1(set);
    CHECK_EQ(db1.content().size(), static_cast< gum::Size >(0));
    CHECK_EQ(db1.variableNames().size(), static_cast< gum::Size >(7));

    db1.setVariableNames({"x0", "x1", "x2", "x3", "x4", "x5", "x6"}, false);

    db1.insertRow({"1", "2.4", "4", "3", "3", "1", "0"});
    db1.insertRow({"3", "4", "2", "a", "3", "2", "1"});
    db1.insertRow({"2", "5.5", "?", "?", "1", "4", "0"});
    db1.insertRow({"5", "???", "1", "???", "1", "?", "1"});
    db1.insertRow({"7", "?", "3", "bb", "4", "???", "1"});
    db1.insertRow({"?", "0.0", "1", "0", "4", "4", "?"});

    const auto induced = db1.inducedTranslators();
    CHECK(!induced.empty());
    CHECK_EQ(induced.size(), static_cast< gum::Size >(4));

    CHECK_EQ(induced[0].first, static_cast< std::size_t >(0));
    CHECK_EQ(induced[0].second->variable()->varType(), gum::VarType::INTEGER);
    CHECK_EQ(induced[1].first, static_cast< std::size_t >(1));
    CHECK_EQ(induced[1].second->variable()->varType(), gum::VarType::NUMERICAL);
    CHECK_EQ(induced[2].first, static_cast< std::size_t >(2));
    CHECK_EQ(induced[2].second->variable()->varType(), gum::VarType::RANGE);
    CHECK_EQ(induced[3].first, static_cast< std::size_t >(4));
    CHECK_EQ(induced[3].second->variable()->varType(), gum::VarType::RANGE);

    for (const auto& tr: induced) {
      CHECK_NOTHROW(db1.changeTranslator(*tr.second, tr.first));
    }

    const auto& content = db1.content();
    const auto& row0    = content[0].row();
    const auto& row1    = content[1].row();
    const auto& row2    = content[2].row();
    const auto& row3    = content[3].row();

    // col0: integer 1,2,3,5,7
    CHECK_EQ(row0[0].discr_val, static_cast< std::size_t >(0));
    CHECK_EQ(row1[0].discr_val, static_cast< std::size_t >(2));
    CHECK_EQ(row2[0].discr_val, static_cast< std::size_t >(1));
    CHECK_EQ(row3[0].discr_val, static_cast< std::size_t >(3));

    // col1: numerical 0,2.4,4,5.5
    CHECK_EQ(row0[1].discr_val, static_cast< std::size_t >(1));
    CHECK_EQ(row1[1].discr_val, static_cast< std::size_t >(2));
    CHECK_EQ(row2[1].discr_val, static_cast< std::size_t >(3));
    CHECK_EQ(row3[1].discr_val, std::numeric_limits< std::size_t >::max());

    // col2: range(1-4)
    CHECK_EQ(row0[2].discr_val, static_cast< std::size_t >(3));
    CHECK_EQ(row1[2].discr_val, static_cast< std::size_t >(1));
    CHECK_EQ(row2[2].discr_val, std::numeric_limits< std::size_t >::max());
    CHECK_EQ(row3[2].discr_val, static_cast< std::size_t >(0));

    // col4: range(1-4)
    CHECK_EQ(row0[4].discr_val, static_cast< std::size_t >(2));
    CHECK_EQ(row1[4].discr_val, static_cast< std::size_t >(2));
    CHECK_EQ(row2[4].discr_val, static_cast< std::size_t >(0));
    CHECK_EQ(row3[4].discr_val, static_cast< std::size_t >(0));
  }

  // the type of the variable induced by these labels (LABELIZED: no induced translator)
  static gum::VarType inducedType(const std::vector< std::string >& labels) {
    gum::learning::DBTranslatorSet                set;
    gum::learning::DBTranslator4LabelizedVariable translator(std::vector< std::string >{"?"});
    set.insertTranslator(translator, 0);
    gum::learning::DatabaseTable db(set);
    for (const auto& label: labels)
      db.insertRow(std::vector< std::string >{label});
    const auto induced = db.inducedTranslators();
    if (induced.empty()) return gum::VarType::LABELIZED;
    CHECK_NOTHROW(db.changeTranslator(*induced[0].second, 0));
    return induced[0].second->variable()->varType();
  }

  GUM_TEST(InducedForNumbers) {
    std::vector< std::string > reals{"?"};
    for (int i = 0; i < 25; ++i)
      reals.push_back(std::to_string(i) + ".5");
    CHECK_EQ(inducedType(reals), gum::VarType::NUMERICAL);
    reals.push_back("-3.5");
    CHECK_EQ(inducedType(reals), gum::VarType::CONTINUOUS);

    CHECK_EQ(inducedType({"1.0", "2.0"}), gum::VarType::NUMERICAL);
    CHECK_EQ(inducedType({"1", "2.5", "-3e2"}), gum::VarType::NUMERICAL);
    CHECK_EQ(inducedType({"1.0", "1.00", "2.5"}), gum::VarType::NUMERICAL);
    CHECK_EQ(inducedType({"-0.0", "0.0", "2.5"}), gum::VarType::NUMERICAL);
    CHECK_EQ(inducedType({"1e300", "1e-60"}), gum::VarType::NUMERICAL);
    CHECK_EQ(inducedType({"-2147483648", "2147483647"}), gum::VarType::INTEGER);
    // consecutive integers up to the bounds of an int
    CHECK_EQ(inducedType({"-2147483647", "-2147483648"}), gum::VarType::RANGE);
    CHECK_EQ(inducedType({"2147483646", "2147483647"}), gum::VarType::RANGE);
    CHECK_EQ(inducedType({"2147483647", "2147483648"}), gum::VarType::LABELIZED);
    CHECK_EQ(inducedType({"1", "3", "a"}), gum::VarType::LABELIZED);

    // not representable exactly enough
    CHECK_EQ(inducedType({"12345678901", "12345678902"}), gum::VarType::LABELIZED);
    CHECK_EQ(inducedType({"1.00000001", "1.00000002"}), gum::VarType::LABELIZED);
    CHECK_EQ(inducedType({"1e999", "2.5"}), gum::VarType::LABELIZED);
    reals.push_back("1e300");
    CHECK_EQ(inducedType(reals), gum::VarType::LABELIZED);
  }

  GUM_TEST(CodesStayLabels) {
    CHECK_EQ(inducedType({"01", "02", "03"}), gum::VarType::LABELIZED);
    CHECK_EQ(inducedType({"1", "01", "2"}), gum::VarType::LABELIZED);
    CHECK_EQ(inducedType({"007", "1"}), gum::VarType::LABELIZED);
    CHECK_EQ(inducedType({"-0", "1"}), gum::VarType::LABELIZED);
    CHECK_EQ(inducedType({"0", "-1", "10"}), gum::VarType::INTEGER);
  }

  GUM_TEST(InducedFollowsTheConfiguration) {
    ConfigurationGuard guard;
    gum::config().set("learning", "discretizationThreshold", "2");
    CHECK_EQ(inducedType({"0.5", "1.5"}), gum::VarType::NUMERICAL);
    CHECK_EQ(inducedType({"0.5", "1.5", "2.5"}), gum::VarType::CONTINUOUS);
    gum::config().set("learning", "discretizationThreshold", "0");
    CHECK_EQ(inducedType({"0.5", "1.5"}), gum::VarType::CONTINUOUS);
  }

  GUM_TEST(NumbersInADecimalCommaLocale) {
    DecimalCommaLocaleGuard locale;
    if (!locale.active()) return;

    CHECK_EQ(inducedType({"0.5", "1.5", "2.5"}), gum::VarType::NUMERICAL);

    const gum::NumericalDiscreteVariable                  num("x", "", {0.5, 1.5, 2.5});
    gum::learning::DBTranslator4NumericalDiscreteVariable translator(num, {"1.5", "0.7", "?"});
    CHECK_EQ(translator.missingSymbols(), gum::Set< std::string >{"0.7", "?"});
    CHECK_EQ(translator.translate("1.5").discr_val, std::size_t(1));
    CHECK_EQ(translator.translateBack(translator.translate("2.5")), "2.5");

    gum::learning::DBTranslator4ContinuousVariable continuous(std::vector< std::string >{"?"});
    CHECK_EQ(continuous.translate("0.5").cont_val, 0.5f);
    CHECK_EQ(continuous.translateBack(continuous.translate("0.5")), "0.5");

    // sorted as numbers
    gum::learning::DBTranslator4LabelizedVariable labels;
    labels.translate("10.5");
    labels.translate("9.5");
    CHECK(labels.needsReordering());
  }
} /* namespace gum_tests */
