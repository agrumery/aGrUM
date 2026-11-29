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

#include <gumtest/AgrumTestSuite.h>
#include <gumtest/utils.h>

#include <agrum/base/database/nanodbcParser.h>


namespace gum_tests {

  struct NanodbcParserTestSuite {
    public:
    

    

    
  };

  GUM_TEST(SimpleSQL) {
#ifdef ODBC_

      try {
        const std::string dataSource = "PostgreSQL";
        const std::string login      = "gonzales";
        const std::string password   = "agrum";
        const std::string query      = "SELECT * FROM testunit.asia";

        // the database contains the following rows:
        // smoking lung_cancer bronchitis visit_to_Asia tuberculosis
        // tuberculos_or_cancer dyspnoea positive_XraY
        //
        // Their types are:
        // boolean  boolean  boolean  boolean  boolean  character varying
        // text numeric
        //
        // Their content:
        // FALSE FALSE FALSE TRUE TRUE "false" "toto titi" -1.2
        // TRUE  TRUE  FALSE TRUE TRUE "true"  "toto titi"  2.45
        // TRUE  TRUE  TRUE  TRUE TRUE "true"  "toto titi"  4

        const std::string   current_locale = std::setlocale(LC_NUMERIC, NULL);
        nanodbc::connection connection(dataSource, login, password, 0);
        std::setlocale(LC_NUMERIC, current_locale.c_str());

        gum::learning::NanodbcParser parser(connection, query);
        CHECK_EQ(parser.nbColumns(), std::size_t(8));

        parser.next();
        CHECK_EQ(parser.nbLine(), std::size_t(0));
        const auto& row1 = parser.current();
        CHECK_EQ(row1[0], "0");
        CHECK_EQ(row1[1], "0");
        CHECK_EQ(row1[2], "0");
        CHECK_EQ(row1[3], "1");
        CHECK_EQ(row1[4], "1");
        CHECK_EQ(row1[5], "false");
        CHECK_EQ(row1[6], "toto titi");
        CHECK_EQ(row1[7], "-1.2");

        parser.next();
        CHECK_EQ(parser.nbLine(), std::size_t(1));
        const auto& row2 = parser.current();
        CHECK_EQ(row2[0], "1");
        CHECK_EQ(row2[1], "1");
        CHECK_EQ(row2[2], "0");
        CHECK_EQ(row2[3], "1");
        CHECK_EQ(row2[4], "1");
        CHECK_EQ(row2[5], "true");
        CHECK_EQ(row2[6], "toto titi");
        CHECK_EQ(row2[7], "2.45");

        parser.next();
        CHECK_EQ(parser.nbLine(), std::size_t(2));
        const auto& row3 = parser.current();
        CHECK_EQ(row3[0], "1");
        CHECK_EQ(row3[1], "1");
        CHECK_EQ(row3[2], "1");
        CHECK_EQ(row3[3], "1");
        CHECK_EQ(row3[4], "1");
        CHECK_EQ(row3[5], "true");
        CHECK_EQ(row3[6], "toto titi");
        CHECK_EQ(row3[7], "4");

        CHECK_EQ(parser.columnName(std::size_t(0)), "smoking");
        CHECK_EQ(parser.columnName(std::size_t(1)), "lung_cancer");
        CHECK_EQ(parser.columnName(std::size_t(2)), "bronchitis");
        CHECK_EQ(parser.columnName(std::size_t(3)), "visit_to_Asia");
        CHECK_EQ(parser.columnName(std::size_t(4)), "tuberculosis");
        CHECK_EQ(parser.columnName(std::size_t(5)), "tuberculos_or_cancer");
        CHECK_EQ(parser.columnName(std::size_t(6)), "dyspnoea");
        CHECK_EQ(parser.columnName(std::size_t(7)), "positive_XraY");

        CHECK_EQ(parser.next(), false);

        parser.useNewQuery(connection, query);
        parser.next();
        CHECK_EQ(parser.nbLine(), std::size_t(0));
        const auto& xrow1 = parser.current();
        CHECK_EQ(xrow1[0], "0");
        CHECK_EQ(xrow1[1], "0");
        CHECK_EQ(xrow1[2], "0");
        CHECK_EQ(xrow1[3], "1");
        CHECK_EQ(xrow1[4], "1");
        CHECK_EQ(xrow1[5], "false");
        CHECK_EQ(xrow1[6], "toto titi");
        CHECK_EQ(xrow1[7], "-1.2");

        parser.next();
        CHECK_EQ(parser.nbLine(), std::size_t(1));
        const auto& xrow2 = parser.current();
        CHECK_EQ(xrow2[0], "1");
        CHECK_EQ(xrow2[1], "1");
        CHECK_EQ(xrow2[2], "0");
        CHECK_EQ(xrow2[3], "1");
        CHECK_EQ(xrow2[4], "1");
        CHECK_EQ(xrow2[5], "true");
        CHECK_EQ(xrow2[6], "toto titi");
        CHECK_EQ(xrow2[7], "2.45");

        parser.next();
        CHECK_EQ(parser.nbLine(), std::size_t(2));
        const auto& xrow3 = parser.current();
        CHECK_EQ(xrow3[0], "1");
        CHECK_EQ(xrow3[1], "1");
        CHECK_EQ(xrow3[2], "1");
        CHECK_EQ(xrow3[3], "1");
        CHECK_EQ(xrow3[4], "1");
        CHECK_EQ(xrow3[5], "true");
        CHECK_EQ(xrow3[6], "toto titi");
        CHECK_EQ(xrow3[7], "4");

        CHECK_EQ(parser.columnName(std::size_t(0)), "smoking");
        CHECK_EQ(parser.columnName(std::size_t(1)), "lung_cancer");
        CHECK_EQ(parser.columnName(std::size_t(2)), "bronchitis");
        CHECK_EQ(parser.columnName(std::size_t(3)), "visit_to_Asia");
        CHECK_EQ(parser.columnName(std::size_t(4)), "tuberculosis");
        CHECK_EQ(parser.columnName(std::size_t(5)), "tuberculos_or_cancer");
        CHECK_EQ(parser.columnName(std::size_t(6)), "dyspnoea");
        CHECK_EQ(parser.columnName(std::size_t(7)), "positive_XraY");

        CHECK_EQ(parser.next(), false);

      } catch (nanodbc::database_error& e) {
        // no database. see e.what()
        std::cout << "[PostgreSQL error]";
      }
#endif   // ODBC_
    }
  GUM_TEST(AlarmSQL) {
#ifdef ODBC_
      const std::string driver_name = "SQLite3";
#  ifdef _WIN32
      driver_name += " ODBC Driver";
#  endif   // _WIN32

      try {
        const std::string connection_string = "Driver=" + driver_name + ";Database="
                                            + GET_RESSOURCES_PATH("sqlite/alarm.sqlite") + ";";

        const std::string   current_locale = std::setlocale(LC_NUMERIC, NULL);
        nanodbc::connection connection(connection_string, 0);
        std::setlocale(LC_NUMERIC, current_locale.c_str());

      } catch (nanodbc::database_error& e) {
        // no database. see e.what()
        std::cout << "[SQLite error]" << e.what();
      }

#endif   // ODBC_
    }
  GUM_TEST(AsiaSQL) {
#ifdef _ODBC
      const std::string driver_name = "SQLite3";
#  ifdef _WIN32
      driver_name += " ODBC Driver";
#  endif   // _WIN32

      try {
        const std::string connection_string = "Driver=" + driver_name + ";Database="
                                            + GET_RESSOURCES_PATH("sqlite/asia.sqlite") + ";";

        // the database contains the following rows:
        // smoking lung_cancer bronchitis visit_to_Asia tuberculosis
        // tuberculos_or_cancer dyspnoea positive_XraY
        //
        // Their types are:
        // boolean  boolean  boolean  boolean  boolean  character varying
        // text numeric
        //
        // Their content:
        // FALSE FALSE FALSE TRUE TRUE "false" "toto titi" -1.2
        // TRUE  TRUE  FALSE TRUE TRUE "true"  "toto titi"  2.45
        // TRUE  TRUE  TRUE  TRUE TRUE "true"  "toto titi"  4

        const std::string   current_locale = std::setlocale(LC_NUMERIC, NULL);
        nanodbc::connection connection(connection_string, 0);
        CHECK(connection.connected());
        std::setlocale(LC_NUMERIC, current_locale.c_str());

        const std::string query_count = "select count(*) from asia;";

        auto row_count = nanodbc::execute(connection, query_count);
        row_count.next();
        CHECK_EQ(row_count.get< int >(0), 3);

        const std::string query = "select * from asia;";

        auto row = nanodbc::execute(connection, query);
        row.next();
        CHECK_EQ(row.column_name(0), "smoking");
        CHECK_EQ(row.columns(), 8);

        CHECK_EQ(row.get< int >(0, 5), 1);
        CHECK_EQ(row.get< std::string >(6), "toto titi");
        CHECK_EQ(row.get< double >(7), -1.2);

        gum::learning::NanodbcParser parser(connection, query);
        CHECK_EQ(parser.nbColumns(), std::size_t(8));

        parser.next();
        CHECK_EQ(parser.nbLine(), std::size_t(0));
        const auto& row1 = parser.current();
        CHECK_EQ(row1[0], "1");
        CHECK_EQ(row1[1], "0");
        CHECK_EQ(row1[2], "0");
        CHECK_EQ(row1[3], "1");
        CHECK_EQ(row1[4], "1");
        CHECK_EQ(row1[5], "0");
        CHECK_EQ(row1[6], "toto titi");
        CHECK_EQ(row1[7], "-1.2");

        parser.next();
        CHECK_EQ(parser.nbLine(), std::size_t(1));
        const auto& row2 = parser.current();
        CHECK_EQ(row2[0], "1");
        CHECK_EQ(row2[1], "1");
        CHECK_EQ(row2[2], "0");
        CHECK_EQ(row2[3], "1");
        CHECK_EQ(row2[4], "1");
        CHECK_EQ(row2[5], "1");
        CHECK_EQ(row2[6], "toto titi");
        CHECK_EQ(row2[7], "2.45");

        parser.next();
        CHECK_EQ(parser.nbLine(), std::size_t(2));
        const auto& row3 = parser.current();
        CHECK_EQ(row3[0], "1");
        CHECK_EQ(row3[1], "1");
        CHECK_EQ(row3[2], "1");
        CHECK_EQ(row3[3], "1");
        CHECK_EQ(row3[4], "1");
        CHECK_EQ(row3[5], "1");
        CHECK_EQ(row3[6], "toto titi");
        CHECK_EQ(row3[7], "4");

        CHECK_EQ(parser.columnName(std::size_t(0)), "smoking");
        CHECK_EQ(parser.columnName(std::size_t(1)), "lung_cancer");
        CHECK_EQ(parser.columnName(std::size_t(2)), "bronchitis");
        CHECK_EQ(parser.columnName(std::size_t(3)), "visit_to_Asia");
        CHECK_EQ(parser.columnName(std::size_t(4)), "tuberculosis");
        CHECK_EQ(parser.columnName(std::size_t(5)), "tuberculos_or_cancer");
        CHECK_EQ(parser.columnName(std::size_t(6)), "dyspnoea");
        CHECK_EQ(parser.columnName(std::size_t(7)), "positive_XraY");

        CHECK_EQ(parser.next(), false);

        parser.useNewQuery(connection, query);
        parser.next();
        CHECK_EQ(parser.nbLine(), std::size_t(0));
        const auto& xrow1 = parser.current();
        CHECK_EQ(xrow1[0], "1");
        CHECK_EQ(xrow1[1], "0");
        CHECK_EQ(xrow1[2], "0");
        CHECK_EQ(xrow1[3], "1");
        CHECK_EQ(xrow1[4], "1");
        CHECK_EQ(xrow1[5], "0");
        CHECK_EQ(xrow1[6], "toto titi");
        CHECK_EQ(xrow1[7], "-1.2");

        parser.next();
        CHECK_EQ(parser.nbLine(), std::size_t(1));
        const auto& xrow2 = parser.current();
        CHECK_EQ(xrow2[0], "1");
        CHECK_EQ(xrow2[1], "1");
        CHECK_EQ(xrow2[2], "0");
        CHECK_EQ(xrow2[3], "1");
        CHECK_EQ(xrow2[4], "1");
        CHECK_EQ(xrow2[5], "1");
        CHECK_EQ(xrow2[6], "toto titi");
        CHECK_EQ(xrow2[7], "2.45");

        parser.next();
        CHECK_EQ(parser.nbLine(), std::size_t(2));
        const auto& xrow3 = parser.current();
        CHECK_EQ(xrow3[0], "1");
        CHECK_EQ(xrow3[1], "1");
        CHECK_EQ(xrow3[2], "1");
        CHECK_EQ(xrow3[3], "1");
        CHECK_EQ(xrow3[4], "1");
        CHECK_EQ(xrow3[5], "1");
        CHECK_EQ(xrow3[6], "toto titi");
        CHECK_EQ(xrow3[7], "4");

        CHECK_EQ(parser.columnName(std::size_t(0)), "smoking");
        CHECK_EQ(parser.columnName(std::size_t(1)), "lung_cancer");
        CHECK_EQ(parser.columnName(std::size_t(2)), "bronchitis");
        CHECK_EQ(parser.columnName(std::size_t(3)), "visit_to_Asia");
        CHECK_EQ(parser.columnName(std::size_t(4)), "tuberculosis");
        CHECK_EQ(parser.columnName(std::size_t(5)), "tuberculos_or_cancer");
        CHECK_EQ(parser.columnName(std::size_t(6)), "dyspnoea");
        CHECK_EQ(parser.columnName(std::size_t(7)), "positive_XraY");

        CHECK_EQ(parser.next(), false);

      } catch (nanodbc::database_error& e) {
        // no database. see e.what()
        std::cout << "[SQLite error]";
      }
#endif   // _ODBC
    }

} /* namespace gum_tests */
