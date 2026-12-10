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
#include <iostream>
#include <string>

#include <agrum/base/variables/labelizedVariable.h>
#include <agrum/BN/BayesNet.h>
#include <agrum/BN/io/BIF/BIFReader.h>
#include <agrum/BN/io/BIF/BIFWriter.h>
#include <agrum/BN/io/BIFXML/BIFXMLBNReader.h>
#include <agrum/BN/io/BIFXML/BIFXMLBNWriter.h>
#include <agrum/BN/io/DSL/DSLReader.h>
#include <agrum/BN/io/DSL/DSLWriter.h>
#include <agrum/BN/io/net/netReader.h>
#include <agrum/BN/io/net/netWriter.h>
#include <agrum/BN/io/UAI/UAIBNReader.h>
#include <agrum/BN/io/UAI/UAIBNWriter.h>
#include <agrum/BN/io/XDSL/XDSLBNReader.h>
#include <agrum/BN/io/XDSL/XDSLBNWriter.h>

#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

namespace gum_tests {

  struct BayesNetIOTestSuite {
    public:
    // X -> Y with values that 6 significant digits or a float do not keep: 1/3, 1/7, 1e-12, 1e-310
    // (a subnormal number, refused by a stream under libc++).
    // The UAI format names the variables by their ids: numericNames gives the names "0" and "1".
    static gum::BayesNet< double > precisionBN(bool numericNames) {
      auto       bn = numericNames ? gum::BayesNet< double >::fastPrototype("'0'[4]->'1'[2]")
                                   : gum::BayesNet< double >::fastPrototype("X{a|b|c|d}->Y{y0|y1}");
      const auto x  = bn.idFromName(numericNames ? "0" : "X");
      const auto y  = bn.idFromName(numericNames ? "1" : "Y");
      bn.cpt(x).fillWith({1.0 / 3, 1.0 / 7, 1e-12, 1.0 - 1.0 / 3 - 1.0 / 7 - 1e-12});
      bn.cpt(y).fillWith({1e-310, 1.0, 2.0 / 3, 1.0 / 3, 0.1, 0.9, 1.0 / 7, 6.0 / 7});
      return bn;
    }

    // writes bn, reads it back and checks that every value is read back exactly
    template < typename WRITER, typename READER >
    static void checkExactRoundTrip(gum::BayesNet< double >& bn, const std::string& suffix) {
      TemporaryFile file(suffix);
      WRITER        writer;
      GUM_CHECK_ASSERT_THROWS_NOTHING(writer.write(file.path, bn));

      gum::BayesNet< double > read;
      READER                  reader(&read, file.path);
      gum::Size               errors = 0;
      GUM_CHECK_ASSERT_THROWS_NOTHING(errors = reader.proceed());
      CHECK_MESSAGE(errors == 0, std::format("{}: {} errors while reading", suffix, errors));
      CHECK_EQ(read.size(), bn.size());
      if (read.size() != bn.size()) return;

      for (const auto n: bn.nodes())
        checkSameValues(bn.cpt(n), read.cpt(bn.variable(n).name()), std::format("{}: P", suffix));
    }

    static void checkAllTextFormats() {
      auto bn = precisionBN(false);
      checkExactRoundTrip< gum::BIFWriter< double >, gum::BIFReader< double > >(bn, ".bif");
      checkExactRoundTrip< gum::NetWriter< double >, gum::NetReader< double > >(bn, ".net");
      checkExactRoundTrip< gum::DSLWriter< double >, gum::DSLReader< double > >(bn, ".dsl");
      checkExactRoundTrip< gum::BIFXMLBNWriter< double >, gum::BIFXMLBNReader< double > >(
          bn,
          ".bifxml");
      checkExactRoundTrip< gum::XDSLBNWriter< double >, gum::XDSLBNReader< double > >(bn, ".xdsl");

      auto uai = precisionBN(true);
      checkExactRoundTrip< gum::UAIBNWriter< double >, gum::UAIBNReader< double > >(uai, ".uai");
    }

    // writes bn (where 0.125 is written once), replaces 0.125 by 1e400 (out of the range of a
    // double) in the file: the reader reports one error at the position of 1e400
    template < typename WRITER, typename READER >
    static void checkRefusedNumber(gum::BayesNet< double >& bn, const std::string& what) {
      TemporaryFile file(what);
      WRITER        writer;
      GUM_CHECK_ASSERT_THROWS_NOTHING(writer.write(file.path, bn));
      const auto pos = replaceFirstInFile(file.path, "0.125", "1e400");
      CHECK_MESSAGE(pos.first != 0, std::format("{}: 0.125 not written", what));
      if (pos.first == 0) return;

      gum::BayesNet< double > read;
      READER                  reader(&read, file.path);
      gum::Size               errors = 0;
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

    // X -> Y where 0.125 is written once
    static gum::BayesNet< double > refusedNumberBN(const std::string& x, const std::string& y) {
      auto bn = gum::BayesNet< double >::fastPrototype(std::format("'{}'[2]->'{}'[2]", x, y));
      bn.cpt(bn.idFromName(x)).fillWith({0.25, 0.75});
      bn.cpt(bn.idFromName(y)).fillWith({0.125, 0.875, 0.5, 0.5});
      return bn;
    }

    static void checkRefusedNumberInAllTextFormats() {
      auto bn = refusedNumberBN("X", "Y");
      checkRefusedNumber< gum::BIFWriter< double >, gum::BIFReader< double > >(bn, ".bif");
      checkRefusedNumber< gum::NetWriter< double >, gum::NetReader< double > >(bn, ".net");
      checkRefusedNumber< gum::DSLWriter< double >, gum::DSLReader< double > >(bn, ".dsl");

      auto uai = refusedNumberBN("0", "1");   // UAI names the variables by their ids
      checkRefusedNumber< gum::UAIBNWriter< double >, gum::UAIBNReader< double > >(uai, ".uai");
    }
  };

  GUM_TEST(ExactRoundTripOfTextFormats) { BayesNetIOTestSuite::checkAllTextFormats(); }

  GUM_TEST(RefusedNumberReportedAtItsPosition) {
    BayesNetIOTestSuite::checkRefusedNumberInAllTextFormats();
  }

  GUM_TEST(ExactRoundTripWithDecimalCommaLocale) {
    // neither the writers nor the readers may depend on the locale of the program
    DecimalCommaLocaleGuard locale;
    if (!locale.active()) {
      MESSAGE("no locale with a decimal comma installed: test skipped");
      return;
    }
    BayesNetIOTestSuite::checkAllTextFormats();
  }

  GUM_TEST(NetImportExport) {
    std::string filebif = GET_RESSOURCES_PATH("bif/alarm.bif");
    std::string filenet = GET_RESSOURCES_PATH("net/alarm.net");

    gum::BayesNet< double >  bifbn;
    gum::BIFReader< double > bifreader(&bifbn, filebif);
    bifreader.proceed();

    gum::BayesNet< double >  netbn;
    gum::NetReader< double > netreader(&netbn, filenet);
    netreader.proceed();

    CHECK_EQ(netbn.size(), bifbn.size());
    CHECK_EQ(netbn.sizeArcs(), bifbn.sizeArcs());
    CHECK_EQ(netbn.toString(), bifbn.toString());
    for (const auto n: bifbn.nodes()) {
      const gum::Tensor< double > p(bifbn.cpt(n));
      p.fillWith(netbn.cpt(bifbn.variable(n).name()));
      double err = (bifbn.cpt(n) - p).abs().max();
      CHECK_LE(err, 1e-6);
    }

    gum::NetWriter< double > netwriter;
    std::string              netwritefile = GET_RESSOURCES_PATH("outputs/alarm_writer.net");
    GUM_CHECK_ASSERT_THROWS_NOTHING(netwriter.write(netwritefile, netbn));

    gum::BayesNet< double >  netbn2;
    gum::NetReader< double > netreader2(&netbn2, netwritefile);
    netreader2.proceed();

    CHECK_EQ(netbn.size(), netbn2.size());
    CHECK_EQ(netbn.sizeArcs(), netbn2.sizeArcs());
    CHECK_EQ(netbn.toString(), netbn2.toString());
    for (const auto n: netbn2.nodes()) {
      const gum::Tensor< double > p(netbn2.cpt(n));
      p.fillWith(netbn.cpt(netbn2.variable(n).name()));
      double err = (netbn2.cpt(n) - p).abs().max();
      CHECK_LT(err, 1e-6);
    }

    CHECK_EQ(bifbn.size(), netbn2.size());
    CHECK_EQ(bifbn.sizeArcs(), netbn2.sizeArcs());
    CHECK_EQ(bifbn.toString(), netbn2.toString());
    for (const auto n: netbn2.nodes()) {
      const gum::Tensor< double > p(netbn2.cpt(n));
      p.fillWith(bifbn.cpt(netbn2.variable(n).name()));
      double err = (netbn2.cpt(n) - p).abs().max();
      CHECK_LT(err, 1e-6);
    }
  }
}   // namespace gum_tests
