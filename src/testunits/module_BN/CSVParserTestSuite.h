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

#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

#include <agrum/base/database/CSVParser.h>


namespace gum_tests {

  struct CSVParserTestSuite {
    protected:
    std::size_t _noParsedLine_ = 0u;

    std::size_t testParseString(std::string csvstring, std::string& res) {
      std::istringstream       in(csvstring);
      gum::learning::CSVParser parser(in, "(stream)");

      // no data parser for now
      CHECK_THROWS_AS(parser.current(), const gum::NullElement&);
      CHECK_THROWS_AS(parser.nbLine(), const gum::NullElement&);

      std::size_t count = 0;
      res               = "";

      while (parser.next()) {
        count++;
        const std::vector< std::string >& v = parser.current();

        for (auto i = static_cast< std::size_t >(0); i < v.size(); i++) {
          res += v[i];
          res += (i == v.size() - 1) ? '|' : ':';
        }
      }

      _noParsedLine_ = parser.nbLine();
      return count;
    }

    public:



    

    

    

    
  };

  GUM_TEST(SimpleCSV) {
      std::string res;
      std::size_t count;

      // simpleCSV

      count = testParseString("1,2,3,4 \n 5,6,7,8 \n 9,10,11,12", res);

      CHECK((count) == static_cast< std::size_t >(3));
      CHECK((_noParsedLine_) == static_cast< std::size_t >(3));
      CHECK_EQ(res, std::string("1:2:3:4|5:6:7:8|9:10:11:12|"));

      count = testParseString("1,2,3,4 \r\n 5,6,7,8 \r\n 9,10,11,12", res);
      CHECK((count) == static_cast< std::size_t >(3));
      CHECK((_noParsedLine_) == static_cast< std::size_t >(3));
      CHECK_EQ(res, std::string("1:2:3:4|5:6:7:8|9:10:11:12|"));

      // simpleCSV

      count = testParseString("1,2\t,3,4 \n 5,\t6,,8  \n\n\t\n 9,10,11,12", res);
      CHECK((count) == static_cast< std::size_t >(3));
      CHECK((_noParsedLine_) == static_cast< std::size_t >(5));
      CHECK_EQ(res, std::string("1:2:3:4|5:6::8|9:10:11:12|"));

      // simpleCSV

      count = testParseString(",,,, \n ,,,, \n ,,,,", res);
      CHECK((count) == static_cast< std::size_t >(3));
      CHECK((_noParsedLine_) == static_cast< std::size_t >(3));
      CHECK_EQ(res, std::string("::::|::::|::::|"));
    }
  GUM_TEST(SimpleCSVwithComment) {
      std::string res;
      std::size_t count;

      // simpleCSV with comment line

      count = testParseString("1,2,3,4 \n# this is a comment \n 5,6,7,8 \n 9,10,11,12", res);
      CHECK((count) == static_cast< std::size_t >(3));
      CHECK((_noParsedLine_) == static_cast< std::size_t >(4));
      CHECK_EQ(res, std::string("1:2:3:4|5:6:7:8|9:10:11:12|"));

      // simpleCSV with comment line

      count = testParseString("1,2,3,4 \n\t  # this is a comment \n 5,6,7,8 \n 9,10,11,12", res);
      CHECK((count) == static_cast< std::size_t >(3));
      CHECK((_noParsedLine_) == static_cast< std::size_t >(4));
      CHECK_EQ(res, std::string("1:2:3:4|5:6:7:8|9:10:11:12|"));

      // simpleCSV with commented pa

      count = testParseString("1#,2,3,4 \n\t# this is a comment \n 5,6,7,8 \n 9,10,11,12", res);
      CHECK((count) == static_cast< std::size_t >(3));
      CHECK((_noParsedLine_) == static_cast< std::size_t >(4));
      CHECK_EQ(res, std::string("1|5:6:7:8|9:10:11:12|"));

      count = testParseString("1  #,2,3,4 \n\t# this is a comment \n 5,6,7,8 \n 9,10,11,12", res);
      CHECK((count) == static_cast< std::size_t >(3));
      CHECK((_noParsedLine_) == static_cast< std::size_t >(4));
      CHECK_EQ(res, std::string("1|5:6:7:8|9:10:11:12|"));

      count = testParseString("1 , # 2,3,4 \n\t# this is a comment \n 5,6,7,8 \n 9,10,11,12", res);
      CHECK((count) == static_cast< std::size_t >(3));
      CHECK((_noParsedLine_) == static_cast< std::size_t >(4));
      CHECK_EQ(res, std::string("1:|5:6:7:8|9:10:11:12|"));

      count = testParseString("1 ,2 # ,3,4 \n\t# this is a comment \n 5,6,7,8 \n 9,10,11,12", res);
      CHECK((count) == static_cast< std::size_t >(3));
      CHECK((_noParsedLine_) == static_cast< std::size_t >(4));
      CHECK_EQ(res, std::string("1:2|5:6:7:8|9:10:11:12|"));
    }
  GUM_TEST(SimpleCSVwithDoubleQuote) {
      std::string res;
      std::size_t count;

      // simpleCSV with double quoted token
      count = testParseString("1,\"fjkdls2\",3,4 \n# this is a comment \n 5,6,7,8 \n 9,10,11,12",
                              res);
      CHECK((count) == static_cast< std::size_t >(3));
      CHECK((_noParsedLine_) == static_cast< std::size_t >(4));
      CHECK_EQ(res, std::string("1:fjkdls2:3:4|5:6:7:8|9:10:11:12|"));

      // simpleCSV with double quoted token with separator in the double-quoted
      // token

      count = testParseString("1,\"fjk,dls2\",3,4 \n# this is a comment \n 5,6,7,8 \n 9,10,11,12",
                              res);
      CHECK((count) == static_cast< std::size_t >(3));
      CHECK((_noParsedLine_) == static_cast< std::size_t >(4));
      CHECK_EQ(res, std::string("1:fjk,dls2:3:4|5:6:7:8|9:10:11:12|"));

      // simpleCSV with double quoted token with # in the double-quoted token
      count = testParseString("1,\"fjk,dl#s2\",3,4 \n# this is a comment \n 5,6,7,8 \n 9,10,11,12",
                              res);
      CHECK((count) == static_cast< std::size_t >(3));
      CHECK((_noParsedLine_) == static_cast< std::size_t >(4));
      CHECK_EQ(res, std::string("1:fjk,dl#s2:3:4|5:6:7:8|9:10:11:12|"));

      // simpleCSV with double quoted token with double quote in the
      // double-quoted
      // token
      count = testParseString("1,\"fjk,dl\\\"s2\",3,4 \n# this is a comment \n "
                              "5,6,7,8 \n 9,10,11,12",
                              res);
      CHECK((count) == static_cast< std::size_t >(3));
      CHECK((_noParsedLine_) == static_cast< std::size_t >(4));
      CHECK_EQ(res, std::string("1:fjk,dl\\\"s2:3:4|5:6:7:8|9:10:11:12|"));

      // simpleCSV with not ending double quoted token
      CHECK_THROWS_AS(
          count
          = testParseString("1,\"fjk,dls2,3,4 \n# this is a comment \n 5,6,7,8 \n 9,10,11,12", res),
          const gum::SyntaxError&);

      try {
        count = testParseString("1,\"fjk,dls2,3,4 \n# this is a comment \n 5,6,7,8 \n 9,10,11,12",
                                res);
        FAIL("gum::SyntaxError should have been thrown");
      } catch (gum::SyntaxError& f) {
        CHECK_NE(f.errorContent().find("String quote missing", 0), std::string::npos);
        CHECK((f.col()) == static_cast< std::size_t >(2));
        CHECK((f.line()) == static_cast< std::size_t >(1));
      }

      // simpleCSV with double quoted following by something
      CHECK_THROWS_AS(count = testParseString("1,\"fjkdls2\" nothing should be here,3,4 \n# "
                                              "this is a comment \n 5,6,7,8 \n 9,10,11,12",
                                              res),
                      const gum::SyntaxError&);

      try {
        count = testParseString("1,\"fjkdls2\" nothing should be here,3,4 \n# this "
                                "is a comment \n 5,6,7,8 \n 9,10,11,12",
                                res);
        FAIL("gum::FatalError should have been thrown");
      } catch (gum::SyntaxError& f) {
        CHECK_NE(f.errorContent().find("Delimiter missing", 0), std::string::npos);
        CHECK((f.col()) == static_cast< std::size_t >(12));
        CHECK((f.line()) == static_cast< std::size_t >(1));
      }
    }
  GUM_TEST(SimpleCSVwithLabelsBeginningWithNumbers) {
      std::string res;
      std::size_t count;

      // simpleCSV with double quoted token
      count = testParseString("1,1a,1b\n2a,2,3c", res);
      CHECK((count) == static_cast< std::size_t >(2));
      CHECK((_noParsedLine_) == static_cast< std::size_t >(2));
      CHECK_EQ(res, std::string("1:1a:1b|2a:2:3c|"));
    }
  GUM_TEST(UseNewStream) {
      std::string              csvstring1 = "1,2,3,4 \n 5,6,7,8 \n 9,10,11,12";
      std::istringstream       in1(csvstring1);
      gum::learning::CSVParser parser(in1, "(stream)");

      CHECK_THROWS_AS(parser.current(), const gum::NullElement&);
      CHECK_THROWS_AS(parser.nbLine(), const gum::NullElement&);

      parser.next();
      const std::vector< std::string >& v1 = parser.current();
      CHECK_EQ(v1[0], "1");
      CHECK_EQ(v1[2], "3");

      std::string        csvstring2 = "a,b,c,d\ne,f,g,h\n";
      std::istringstream in2(csvstring2);
      parser.useNewStream(in2);

      CHECK_THROWS_AS(parser.current(), const gum::NullElement&);
      CHECK_THROWS_AS(parser.nbLine(), const gum::NullElement&);

      parser.next();
      const std::vector< std::string >& v2 = parser.current();
      CHECK_EQ(v2[0], "a");
      CHECK_EQ(v2[2], "c");
    }
  GUM_TEST(Guillemet) {
      {
        std::string              csvstring1 = "\"a\",\"b\",\"c d,e\" \n 9,10,11";
        std::istringstream       in1(csvstring1);
        gum::learning::CSVParser parser(in1, "(stream)");

        CHECK_THROWS_AS(parser.current(), const gum::NullElement&);
        CHECK_THROWS_AS(parser.nbLine(), const gum::NullElement&);

        parser.next();
        const std::vector< std::string >& v1 = parser.current();
        CHECK_EQ(v1[0], "a");
        CHECK_EQ(v1[1], "b");
        CHECK_EQ(v1[2], "c d,e");
      }
      {
        std::string              csvstring1 = "\"\",\"\",\"c d,e\" \n 9,10,11";
        std::istringstream       in1(csvstring1);
        gum::learning::CSVParser parser(in1, "(stream)");

        CHECK_THROWS_AS(parser.current(), const gum::NullElement&);
        CHECK_THROWS_AS(parser.nbLine(), const gum::NullElement&);

        parser.next();
        const std::vector< std::string >& v1 = parser.current();
        CHECK_EQ(v1[0], "");
        CHECK_EQ(v1[1], "");
        CHECK_EQ(v1[2], "c d,e");
      }
    }
  GUM_TEST(Apostrophe) {
      {
        std::string              csvstring1 = "'a','b','c d,e' \n 9,10,11";
        std::istringstream       in1(csvstring1);
        gum::learning::CSVParser parser(in1, "(stream)");

        CHECK_THROWS_AS(parser.current(), const gum::NullElement&);
        CHECK_THROWS_AS(parser.nbLine(), const gum::NullElement&);

        parser.next();
        const std::vector< std::string >& v1 = parser.current();
        CHECK_EQ(v1[0], "'a'");
        CHECK_EQ(v1[1], "'b'");
        CHECK_EQ(v1[2], "'c d");
        CHECK_EQ(v1[3], "e'");
      }
      {
        std::string              csvstring1 = "'a','b','c d,e' \n 9,10,11";
        std::istringstream       in1(csvstring1);
        gum::learning::CSVParser parser(in1, "(stream)", ",", '#', '\'');

        CHECK_THROWS_AS(parser.current(), const gum::NullElement&);
        CHECK_THROWS_AS(parser.nbLine(), const gum::NullElement&);

        parser.next();
        const std::vector< std::string >& v1 = parser.current();
        CHECK_EQ(v1[0], "a");
        CHECK_EQ(v1[1], "b");
        CHECK_EQ(v1[2], "c d,e");
      }
    }

}   // namespace gum_tests
