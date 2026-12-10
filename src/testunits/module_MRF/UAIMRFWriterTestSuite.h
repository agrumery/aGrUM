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


#include <format>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include <agrum/base/variables/rangeVariable.h>
#include <agrum/MRF/io/UAI/UAIMRFReader.h>
#include <agrum/MRF/io/UAI/UAIMRFWriter.h>
#include <agrum/MRF/MarkovRandomField.h>

#include <sys/stat.h>
#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

// The graph used for the tests:
//          0   1_
//         / \ / /
//        2   3 /
//         \ / /
//          4_/
//

namespace gum_tests {

  struct UAIMRFWriterTestSuite {
    public:
    gum::MarkovRandomField< double >* mn;
    gum::NodeId                       i1, i2, i3, i4, i5;

    UAIMRFWriterTestSuite() {
      mn = new gum::MarkovRandomField< double >();

      // the UAI readers create RangeVariables: the round trip compares equal models
      gum::RangeVariable n1("0", "", 2), n2("1", "", 2), n3("2", "", 2);

      gum::RangeVariable n4("3", "", 2), n5("4", "", 3);

      i1 = mn->add(n1);

      i2 = mn->add(n2);

      i3 = mn->add(n3);

      i4 = mn->add(n4);

      i5 = mn->add(n5);

      mn->addFactor({i1, i3});

      mn->addFactor({i1, i4});

      mn->addFactor({i3, i5});

      mn->addFactor({i2, i4, i5});

      _fill_(*mn);
    }

    ~UAIMRFWriterTestSuite() { delete mn; }


    protected:
    // Builds a MRF to test the inference
    static void _fill_(gum::MarkovRandomField< double >& mn) {
      try {
        mn.factor({"0", "2"}).fillWith({1, 2, 3, 4});
        mn.factor({"0", "3"}).fillWith({11, 12, 13, 14});
        mn.factor({"2", "4"}).fillWith({21, 22, 23, 24, 25, 26});
        mn.factor({"4", "1", "3"}).fillWith({1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12});
      } catch (gum::Exception& e) { GUM_SHOWERROR(e); }
    }
  };

  GUM_TEST(Constructor) {
    gum::UAIMRFWriter< double >* writer = nullptr;
    GUM_CHECK_ASSERT_THROWS_NOTHING(writer = new gum::UAIMRFWriter< double >());
    delete writer;
  }

  GUM_TEST(Writer_ostream) {
    gum::UAIMRFWriter< double > writer;
    std::string                 file = GET_RESSOURCES_PATH("outputs/uaimn_generated.uai");
    writer.write(file, *mn);

    gum::MarkovRandomField< double > net;
    gum::UAIMRFReader< double >      reader(&net, file);

    gum::Size nbErr = 0;
    GUM_CHECK_ASSERT_THROWS_NOTHING(nbErr = reader.proceed());
    CHECK_EQ(nbErr, static_cast< gum::Size >(0));
    CHECK_EQ(*mn, net);
  }

  // writes an MRF whose values are not kept by 6 significant digits or a float, reads it back and
  // checks that every value is read back exactly (UAI names the variables by their ids)
  inline void checkExactUAIMRFRoundTrip() {
    auto mrf = gum::MarkovRandomField< double >::fastPrototype("'0'[3]--'1'[2]");
    mrf.factor(std::vector< std::string >{"0", "1"})
        .fillWith({1.0 / 3, 1.0 / 7, 1e-12, 1e-300, 1e300, 123456.789012345});

    TemporaryFile               file(".uai");
    gum::UAIMRFWriter< double > writer;
    GUM_CHECK_ASSERT_THROWS_NOTHING(writer.write(file.path, mrf));

    gum::MarkovRandomField< double > read;
    gum::UAIMRFReader< double >      reader(&read, file.path);
    gum::Size                        errors = 0;
    GUM_CHECK_ASSERT_THROWS_NOTHING(errors = reader.proceed());
    CHECK_EQ(errors, static_cast< gum::Size >(0));
    CHECK_EQ(read.size(), mrf.size());
    if (read.size() != mrf.size()) return;

    checkSameValues(mrf.factor(std::vector< std::string >{"0", "1"}),
                    read.factor(std::vector< std::string >{"0", "1"}),
                    "factor");
  }

  GUM_TEST(ExactRoundTrip) { checkExactUAIMRFRoundTrip(); }

  GUM_TEST(ExactRoundTripWithDecimalCommaLocale) {
    // neither the writer nor the reader may depend on the locale of the program
    DecimalCommaLocaleGuard locale;
    if (!locale.active()) {
      MESSAGE("no locale with a decimal comma installed: test skipped");
      return;
    }
    checkExactUAIMRFRoundTrip();
  }

  GUM_TEST(IntegersBeyondIntAreReadExactly) {
    // 2147483648 and 3000000000 are written as integers (no point): read as their exact value, not
    // as INT_MAX
    auto mrf = gum::MarkovRandomField< double >::fastPrototype("'0'[2]--'1'[2]");
    mrf.factor(std::vector< std::string >{"0", "1"}).fillWith({2147483648.0, 3e9, 1e20, 0.5});
    TemporaryFile               file(".uai");
    gum::UAIMRFWriter< double > writer;
    GUM_CHECK_ASSERT_THROWS_NOTHING(writer.write(file.path, mrf));

    gum::MarkovRandomField< double > read;
    gum::UAIMRFReader< double >      reader(&read, file.path);
    gum::Size                        errors = 0;
    GUM_CHECK_ASSERT_THROWS_NOTHING(errors = reader.proceed());
    CHECK_EQ(errors, static_cast< gum::Size >(0));
    if (errors != 0) return;
    const auto&           factor = read.factor(std::vector< std::string >{"0", "1"});
    gum::Instantiation    I(factor);
    std::vector< double > values;
    for (I.setFirst(); !I.end(); I.inc())
      values.push_back(factor[I]);
    CHECK_EQ(values, std::vector< double >{2147483648.0, 3e9, 1e20, 0.5});
  }

  GUM_TEST(IntegerBeyondIntRefusedWhereAnIntIsExpected) {
    // a number of variables beyond int: an error, not INT_MAX variables
    TemporaryFile file(".uai");
    {
      std::ofstream out(file.path);
      out << "MARKOV\n3000000000\n2 2\n1\n2 0 1\n4\n1 2 3 4\n";
    }
    gum::MarkovRandomField< double > read;
    gum::UAIMRFReader< double >      reader(&read, file.path);
    gum::Size                        errors = 0;
    GUM_CHECK_ASSERT_THROWS_NOTHING(errors = reader.proceed());
    CHECK_EQ(errors, static_cast< gum::Size >(1));
    if (errors == 0) return;
    CHECK_EQ(reader.errLine(0), static_cast< gum::Idx >(2));
    CHECK_MESSAGE(reader.errMsg(0).find("int expected") != std::string::npos, reader.errMsg(0));
  }

  GUM_TEST(RefusedNumberReportedAtItsPosition) {
    // 1e400 (out of the range of a double) in the file: one error at its position
    auto mrf = gum::MarkovRandomField< double >::fastPrototype("'0'[2]--'1'[2]");
    mrf.factor(std::vector< std::string >{"0", "1"}).fillWith({0.125, 0.875, 0.5, 0.5});
    const std::string           what = ".uai (MRF)";
    TemporaryFile               file(".uai");
    gum::UAIMRFWriter< double > writer;
    GUM_CHECK_ASSERT_THROWS_NOTHING(writer.write(file.path, mrf));
    const auto pos = replaceFirstInFile(file.path, "0.125", "1e400");
    CHECK_NE(pos.first, static_cast< std::size_t >(0));

    gum::MarkovRandomField< double > read;
    gum::UAIMRFReader< double >      reader(&read, file.path);
    gum::Size                        errors = 0;
    GUM_CHECK_ASSERT_THROWS_NOTHING(errors = reader.proceed());
    CHECK_MESSAGE(errors == 1, std::format("{}: {} errors instead of 1", what, errors));
    if (errors == 0) return;
    CHECK_MESSAGE((reader.errLine(0) == pos.first && reader.errCol(0) == pos.second),
                  std::format("{}: error at {}:{} instead of {}:{}",
                              what,
                              reader.errLine(0),
                              reader.errCol(0),
                              pos.first,
                              pos.second));
    CHECK_MESSAGE(reader.errMsg(0).find("'1e400' is not a decimal number") != std::string::npos,
                  std::format("{}: {}", what, reader.errMsg(0)));
  }

}   // namespace gum_tests
