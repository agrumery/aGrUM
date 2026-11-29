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

#include <sstream>
#include <string>

#include <agrum/MRF/io/GUM/GumMRFReader.h>
#include <agrum/MRF/io/GUM/GumMRFWriter.h>
#include <agrum/MRF/MarkovRandomField.h>

#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

namespace gum_tests {
  struct GumMRFReaderTestSuite {};

  GUM_TEST(BuildingMRFFromJson) {
    // Read minimal.mrf.jgum: nodes A[2], B[2], C[2], factors {A,B} and {B,C}
    const std::string                filename = GET_RESSOURCES_PATH("jsonGum/minimal.mrf.jgum");
    gum::MarkovRandomField< double > mrf;
    auto                             reader = gum::GumMRFReader< double >(&mrf, filename);
    CHECK_EQ(reader.proceed(), 0u);

    CHECK_EQ(mrf.size(), 3u);
    CHECK_EQ(mrf.factors().size(), 2u);

    // verify nodes exist (idFromName throws if not found)
    CHECK_NOTHROW(mrf.idFromName("A"));
    CHECK_NOTHROW(mrf.idFromName("B"));
    CHECK_NOTHROW(mrf.idFromName("C"));

    CHECK_EQ(mrf.variable("A").domainSize(), 2u);
    CHECK_EQ(mrf.variable("B").domainSize(), 2u);
    CHECK_EQ(mrf.variable("C").domainSize(), 2u);

    CHECK(mrf.existsEdge(mrf.idFromName("A"), mrf.idFromName("B")));
    CHECK(mrf.existsEdge(mrf.idFromName("B"), mrf.idFromName("C")));

    // factor {A,B}: [0.5, 0.2, 0.3, 0.8]
    const auto& factorAB = mrf.factor({"A", "B"});
    CHECK_EQ(factorAB.domainSize(), 4u);

    // factor {B,C}: [0.9, 0.1, 0.4, 0.6]
    const auto& factorBC = mrf.factor({"B", "C"});
    CHECK_EQ(factorBC.domainSize(), 4u);

    // properties from file
    CHECK(mrf.existsProperty("software"));
    // CHECK_EQ(mrf.property("software"), "aGrUM test");
    CHECK(mrf.property("software").starts_with("aGrUM"));
  }

  GUM_TEST(InvalidJsonString) {
    gum::MarkovRandomField< double > mrf;
    auto                             reader = gum::GumMRFReader< double >(&mrf);
    CHECK_NE(reader.proceedFromString("not valid json at all"), 0u);
    CHECK_EQ(reader.count(), 1u);
    CHECK_NE(reader.error(0).msg.find("Invalid JSON"), std::string::npos);
  }

  GUM_TEST(FileNotFound) {
    gum::MarkovRandomField< double > mrf;
    auto reader = gum::GumMRFReader< double >(&mrf, "/no/such/file.jgum");
    CHECK_THROWS_AS(reader.proceed(), gum::IOError);
  }

  GUM_TEST(BinaryRoundtrip) {
    constexpr auto                   path = GET_RESSOURCES_PATH("outputs/reader_mrf.bgum");
    gum::MarkovRandomField< double > mrf;
    {
      auto r = gum::GumMRFReader< double >(&mrf, GET_RESSOURCES_PATH("jsonGum/minimal.mrf.jgum"));
      CHECK_EQ(r.proceed(), 0u);
    }
    gum::GumMRFWriter< double > writer(true, 2);
    writer.write(path, mrf);
    gum::MarkovRandomField< double > mrf2;
    auto                             reader = gum::GumMRFReader< double >(&mrf2, path, true);
    CHECK_EQ(reader.proceed(), 0u);
    CHECK_EQ(mrf, mrf2);
  }

  GUM_TEST(WrongModelType) {
    const std::string                filename = GET_RESSOURCES_PATH("jsonGum/minimal.id.jgum");
    gum::MarkovRandomField< double > mrf;
    auto                             reader = gum::GumMRFReader< double >(&mrf, filename);
    CHECK_NE(reader.proceed(), 0u);
    CHECK_EQ(reader.count(), 1u);
    CHECK_NE(reader.error(0).msg.find("expected 'MRF'"), std::string::npos);
    CHECK_NE(reader.error(0).msg.find("got 'ID'"), std::string::npos);
  }

  GUM_TEST(GumJsonVersion) {
    // the same major version is read (whatever the minor one), another major version is refused
    const auto                  mrf = gum::MarkovRandomField< double >::fastPrototype("A--B;B--C");
    gum::GumMRFWriter< double > writer(false, 2);
    const std::string           str         = writer.toString(mrf);
    const auto                  withVersion = [&str](const std::string& version) {
      std::string s     = str;
      const auto  key   = s.find("\"GumJsonVersion\"");
      const auto  start = s.find('"', s.find(':', key)) + 1;
      return s.replace(start, s.find('"', start) - start, version);
    };
    REQUIRE_NE(str.find("\"GumJsonVersion\""), std::string::npos);
    for (const auto& version: {"1.0", "1.9", "1"}) {
      gum::MarkovRandomField< double > model;
      gum::GumMRFReader< double >      reader(&model);
      CHECK_EQ(reader.proceedFromString(withVersion(version)), 0u);
    }
    gum::MarkovRandomField< double > model;
    gum::GumMRFReader< double >      reader(&model);
    CHECK_NE(reader.proceedFromString(withVersion("2.0")), 0u);
    REQUIRE_EQ(reader.count(), 1u);
    CHECK_NE(reader.error(0).msg.find("Unsupported GumJsonVersion '2.0'"), std::string::npos);
  }

  GUM_TEST(KeyWrittenTwiceIsRefused) {
    // the JSON library keeps the last value of a key written twice: the reader refuses it
    auto                        mrf = gum::MarkovRandomField< double >::fastPrototype("A--B;B--C");
    gum::GumMRFWriter< double > writer(false, 2);
    const std::string           str = writer.toString(mrf);
    REQUIRE_EQ(str[0], '{');
    gum::MarkovRandomField< double > mrf2;
    auto                             reader = gum::GumMRFReader< double >(&mrf2);
    CHECK_NE(reader.proceedFromString("{\"type\": \"MRF\", " + str.substr(1)), 0u);
    REQUIRE_EQ(reader.count(), 1u);
    CHECK_NE(reader.error(0).msg.find("written twice"), std::string::npos);
  }

  GUM_TEST(ProceedWithoutFilename) {
    gum::MarkovRandomField< double > mrf;
    auto                             reader = gum::GumMRFReader< double >(&mrf);
    CHECK_THROWS_AS(reader.proceed(), const gum::OperationNotAllowed&);
  }

  GUM_TEST(ProceedFromString) {
    gum::MarkovRandomField< double > mrf;
    mrf.add("A[2]");
    mrf.add("B[2]");
    mrf.add("C[2]");
    mrf.addFactor({"A", "B"});
    mrf.addFactor({"B", "C"});
    mrf.factor({"A", "B"}).fillWith({0.5, 0.2, 0.3, 0.8});
    mrf.factor({"B", "C"}).fillWith({0.9, 0.1, 0.4, 0.6});

    gum::GumMRFWriter< double > writer(false, 2);
    const std::string           str = writer.toString(mrf);

    gum::MarkovRandomField< double > mrf2;
    auto                             reader = gum::GumMRFReader< double >(&mrf2);
    CHECK_EQ(reader.proceedFromString(str), 0u);
    CHECK_EQ(mrf2, mrf);
  }

  GUM_TEST(JgumPreservesStateOnMidParseError) {
    gum::MarkovRandomField< double > mrf;
    mrf.add("existing[2]");

    // Valid JSON, correct type, but factor values count is wrong (1 instead of 4)
    const std::string bad    = R"({
        "type": "MRF",
        "nodes": ["X[2]", "Y[2]"],
        "factors": [{"vars": ["X", "Y"], "values": [0.5, 0.2, 0.3]}]
      })";
    auto              reader = gum::GumMRFReader< double >(&mrf);
    CHECK_NE(reader.proceedFromString(bad), 0u);
    CHECK_EQ(mrf.size(), 1u);
    CHECK(mrf.exists("existing"));
  }

  GUM_TEST(BgumPreservesStateOnCorruptBytes) {
    const TemporaryFile              file(".bgum");   // removed at the end of the test
    const auto&                      path = file.path;
    gum::MarkovRandomField< double > mrf;
    mrf.add("existing[2]");

    {
      std::ofstream out(path, std::ios::binary);
      uint64_t      size = 10;
      out.write(reinterpret_cast< const char* >(&size), sizeof(size));
      out.write("GARBAGE!!!", 10);
    }
    auto reader = gum::GumMRFReader< double >(&mrf, path, true);
    CHECK_NE(reader.proceed(), 0u);
    CHECK_EQ(reader.count(), 1u);
    CHECK_EQ(mrf.size(), 1u);
    CHECK(mrf.exists("existing"));
  }

  GUM_TEST(BgumRefusesAWrongLength) {
    const TemporaryFile file(".bgum");   // removed at the end of the test
    const auto&         path = file.path;
    // a truncated length field (4 bytes instead of 8), a length far above the size of the file,
    // a length above the size of the payload (truncated data)
    const std::string contents[] = {std::string(4, '\0'),
                                    std::string(8, '\xFF'),
                                    std::string("\x64\0\0\0\0\0\0\0", 8) + std::string(10, 'x')};
    for (const auto& content: contents) {
      {
        std::ofstream out(path, std::ios::binary);
        out << content;
      }
      gum::MarkovRandomField< double > mrf;
      mrf.add("existing[2]");
      auto reader = gum::GumMRFReader< double >(&mrf, path, true);
      CHECK_NE(reader.proceed(), 0u);
      CHECK_EQ(reader.count(), 1u);
      CHECK_EQ(mrf.size(), 1u);
      CHECK(mrf.exists("existing"));
    }
  }

  GUM_TEST(OneStateVariableIsRefused) {
    // a random variable needs at least 2 states
    gum::MarkovRandomField< double > model;
    auto                             reader = gum::GumMRFReader< double >(&model);
    CHECK_NE(
        reader.proceedFromString(
            R"({"type":"MRF","GumJsonVersion":"1.1","nodes":["A{a0}","B{b0|b1}"],"factors":[{"vars":["A","B"],"values":[0.3,0.7]}]})"),
        0u);
    CHECK_NE(reader.error(0).msg.find("Not enough labels"), std::string::npos);
  }
}   // namespace gum_tests
