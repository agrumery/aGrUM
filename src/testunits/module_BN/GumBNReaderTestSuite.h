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
#include <sstream>
#include <string>

#include <agrum/base/multidim/aggregators/or.h>
#include <agrum/base/multidim/ICIModels/multiDimICIModel.h>
#include <agrum/BN/BayesNet.h>
#include <agrum/BN/io/GUM/GumBNReader.h>
#include <agrum/BN/io/GUM/GumBNWriter.h>

#include <agrum/base/external/json/json.hpp>
#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

using json = nlohmann::json;

namespace gum_tests {
  struct GumBNReaderTestSuite {
    static const std::string& jsondemo() {
      static const std::string s{R"(
{
  "nodes": [
    "A{yes|maybe|no}",
    "B[3,7]",
    "C[1.3,1.6,1.9,2.2,2.5]"
  ],
  "parents": {
    "A": [],
    "B": [
      "A",
      "C"
    ],
    "C": []
  },
  "cpt": {
    "A": [
      0.16257016307560487,
      0.22687476475247673,
      0.6105550721719185
    ],
    "B": [
      0.041281044698441745,
      0.15376048783477345,
      0.07692369182819567,
      0.356479962530545,
      0.3715548131080441,
      0.18589589055522782,
      0.2535589869525804,
      0.002668205696859853,
      0.25721770159130114,
      0.30065921520403077,
      0.024036035214958177,
      0.32247730515555506,
      0.1017324908413069,
      0.22054999277867035,
      0.3312041760095095,
      0.4117915588529451,
      0.12058045085755388,
      0.25265408228264985,
      0.05203968133013523,
      0.1629342266767159,
      0.20695693141435648,
      0.25726132473636226,
      0.26045352267605865,
      0.2560154733925188,
      0.01931274778070379,
      0.1823103393882961,
      0.36097761346630014,
      0.3733680644165876,
      0.033481293282911294,
      0.04986268944590483,
      0.2437076012575784,
      0.3109829855854673,
      0.2911149304701915,
      0.1422395085391709,
      0.011954974147592038,
      0.312799274766756,
      0.08781501619244818,
      0.3240593985895851,
      0.19367126238120058,
      0.08165504807000994,
      0.1532241482498576,
      0.35990624937523624,
      0.14418984513887345,
      0.154035714173722,
      0.1886440430623107,
      0.40369382696180434,
      0.17167775443901043,
      0.0014889575074050003,
      0.12925744673829392,
      0.2938820143534863,
      0.1957650015464493,
      0.26461026731115606,
      0.2763714355265347,
      0.03221617579304379,
      0.23103711982281613,
      0.20487169081258955,
      0.35729218755313674,
      0.10799371649568228,
      0.16630585336342132,
      0.16353655177517026
    ],
    "C": [
      0.018974912112612926,
      0.032630375972440354,
      0.3152219272008065,
      0.6331727847141403
    ]
  }
})"};
      return s;
    }
  };

  GUM_TEST(FirstTest) {
    const auto ref = json::parse(jsondemo());
    const auto k   = json::parse(ref.dump());
    CHECK_EQ(ref, k);
  }

  GUM_TEST(GetNames) {
    const auto  ref = json::parse(jsondemo());
    const auto& k   = ref["nodes"];
    CHECK_EQ(k.size(), 3u);
    CHECK_EQ(k[0], "A{yes|maybe|no}");
    CHECK_EQ(k[1], "B[3,7]");
    CHECK_EQ(k[2], "C[1.3,1.6,1.9,2.2,2.5]");
  }

  GUM_TEST(GetParents) {
    const auto  ref = json::parse(jsondemo());
    const auto& k   = ref["parents"];
    CHECK_EQ(k.size(), 3u);
    CHECK_EQ(k["A"].size(), 0u);
    CHECK_EQ(k["B"].size(), 2u);
    CHECK_EQ(k["B"][0], "A");
    CHECK_EQ(k["B"][1], "C");
    CHECK_EQ(k["C"].size(), 0u);
  }

  GUM_TEST(GetCPTs) {
    const auto  ref = json::parse(jsondemo());
    const auto& k   = ref["cpt"];
    CHECK_EQ(k.size(), 3u);
    CHECK_EQ(k["A"].size(), 3u);
    CHECK_EQ(k["A"][0], 0.16257016307560487);
    CHECK_EQ(k["B"].size(), 60u);
    CHECK_EQ(k["B"][59], 0.16353655177517026);
    CHECK_EQ(k["C"].size(), 4u);
    CHECK_EQ(k["C"][0], 0.018974912112612926);
  }

  GUM_TEST(Existence) {
    const auto ref = json::parse(jsondemo());
    CHECK(ref.contains("nodes"));
    CHECK(ref.contains("parents"));
    CHECK(ref.contains("cpt"));
    CHECK_FALSE(ref.contains("utility"));
  }

  GUM_TEST(BuildingBayesNetFromJson) {
    const auto              ref = json::parse(jsondemo());
    gum::BayesNet< double > bn;
    // iterate on nodes in json
    for (const auto& node: ref["nodes"]) {
      bn.add(node.get< std::string >());
    }
    // iterate on parents in json
    for (const auto& parent: ref["parents"].items()) {
      const auto& nodeName = parent.key();
      for (const auto& p: parent.value()) {
        const auto& pName = p.get< std::string >();
        bn.addArc(pName, nodeName);
      }
    }
    // iterate on cpt in json
    for (const auto& cpt: ref["cpt"].items()) {
      const auto& nodeName = cpt.key();
      const auto& values   = cpt.value();
      bn.cpt(nodeName).fillWith(values.get< std::vector< double > >());
    }

    const std::string       filename = GET_RESSOURCES_PATH("jsonGum/minimal.gum");
    gum::BayesNet< double > bn2;

    auto reader = gum::GumBNReader< double >(&bn2, filename);

    CHECK_EQ(reader.proceed(), 0u);
    CHECK_EQ(bn2.size(), 3u);
    CHECK_EQ(bn2.variable(0).toFast(), "A{yes|maybe|no}");
    CHECK_EQ(bn2.variable(1).toFast(), "B[3,7]");
    CHECK_EQ(bn2.variable(2).toFast(), "C[1.3,1.6,1.9,2.2,2.5]");
    CHECK_EQ(bn2.parents(0).size(), 0u);
    CHECK_EQ(bn2.parents(1).size(), 2u);
    CHECK_EQ(bn2.parents(2).size(), 0u);
    CHECK(bn2.existsArc("A", "B"));
    CHECK(bn2.existsArc("C", "B"));

    CHECK_EQ(bn2, bn);

    CHECK_EQ(bn.properties().size(), 0u);
    CHECK_EQ(bn2.properties().size(), 3u);
  }

  GUM_TEST(InvalidJsonString) {
    gum::BayesNet< double > bn;
    auto                    reader = gum::GumBNReader< double >(&bn);
    CHECK_NE(reader.proceedFromString("not valid json at all"), 0u);
    CHECK_EQ(reader.count(), 1u);
    CHECK_NE(reader.error(0).msg.find("Invalid JSON"), std::string::npos);
  }

  GUM_TEST(FileNotFound) {
    gum::BayesNet< double > bn;
    auto                    reader = gum::GumBNReader< double >(&bn, "/no/such/file.jgum");
    CHECK_THROWS_AS(reader.proceed(), gum::IOError);
  }

  GUM_TEST(BinaryRoundtrip) {
    const auto              path = GET_RESSOURCES_PATH("outputs/reader_bn.bgum");
    gum::BayesNet< double > bn;
    {
      auto r = gum::GumBNReader< double >(&bn, GET_RESSOURCES_PATH("jsonGum/minimal.gum"));
      CHECK_EQ(r.proceed(), 0u);
    }
    gum::GumBNWriter< double > writer(true, 2);
    writer.write(path, bn);
    gum::BayesNet< double > bn2;
    auto                    reader = gum::GumBNReader< double >(&bn2, path, true);
    CHECK_EQ(reader.proceed(), 0u);
    CHECK_EQ(bn, bn2);
  }

  GUM_TEST(WrongModelType) {
    const std::string       filename = GET_RESSOURCES_PATH("jsonGum/minimal.id.jgum");
    gum::BayesNet< double > bn;
    auto                    reader = gum::GumBNReader< double >(&bn, filename);
    CHECK_NE(reader.proceed(), 0u);
    CHECK_EQ(reader.count(), 1u);
    CHECK_NE(reader.error(0).msg.find("expected 'BN'"), std::string::npos);
    CHECK_NE(reader.error(0).msg.find("got 'ID'"), std::string::npos);
  }

  GUM_TEST(KeyWrittenTwiceIsRefused) {
    // the JSON library keeps the last value of a key written twice: the reader refuses it
    auto                       bn = gum::BayesNet< double >::fastPrototype("A->B");
    gum::GumBNWriter< double > writer(false, 2);
    const std::string          str = writer.toString(bn);
    REQUIRE_EQ(str[0], '{');
    const auto cpt = str.find("\"cpt\": {");
    REQUIRE_NE(cpt, std::string::npos);
    const auto sizeOfCpt = std::string("\"cpt\": {").size();
    // a key written twice at the top level, then in an inner object (the CPT of A)
    for (const auto& twice:
         {"{\"type\": \"BN\", " + str.substr(1),
          str.substr(0, cpt + sizeOfCpt) + "\"A\": [0.5, 0.5], " + str.substr(cpt + sizeOfCpt)}) {
      gum::BayesNet< double > bn2;
      auto                    reader = gum::GumBNReader< double >(&bn2);
      CHECK_NE(reader.proceedFromString(twice), 0u);
      REQUIRE_EQ(reader.count(), 1u);
      CHECK_NE(reader.error(0).msg.find("written twice"), std::string::npos);
    }
  }

  GUM_TEST(ProceedWithoutFilename) {
    gum::BayesNet< double > bn;
    auto                    reader = gum::GumBNReader< double >(&bn);
    CHECK_THROWS_AS(reader.proceed(), const gum::OperationNotAllowed&);
  }

  GUM_TEST(ProceedFromString) {
    auto bn = gum::BayesNet< double >::fastPrototype("A{Yes|Maybe|No}->B[1,5,10,100]->C<-A");
    gum::GumBNWriter< double > writer(false, 2);
    const std::string          str = writer.toString(bn);

    gum::BayesNet< double > bn2;
    auto                    reader = gum::GumBNReader< double >(&bn2);
    CHECK_EQ(reader.proceedFromString(str), 0u);
    CHECK_EQ(bn2, bn);
  }

  GUM_TEST(BuildingBayesNetFromJsonWithAggregatorAndICI) {
    // hand-written fixture, decoupled from GumBNWriter, to test the reader's
    // "kind":"aggregator"/"kind":"ici" dispatch in isolation.
    const std::string str = R"(
{
  "type": "BN",
  "nodes": ["P1{a|b}", "P2{a|b}", "Agg{a|b}", "Ici{a|b}"],
  "parents": {"P1": [], "P2": [], "Agg": ["P1", "P2"], "Ici": ["P1", "P2"]},
  "cpt": {
    "P1": [0.5, 0.5],
    "P2": [0.5, 0.5],
    "Agg": {"kind": "aggregator", "name": "or"},
    "Ici": {
      "kind": "ici",
      "name": "MultiDimNoisyORCompound",
      "externalWeight": 0.1,
      "causalWeights": {"P1": 0.3, "P2": 0.6}
    }
  }
})";

    gum::BayesNet< double > bn;
    auto                    reader = gum::GumBNReader< double >(&bn);
    CHECK_EQ(reader.proceedFromString(str), 0u);
    CHECK_EQ(bn.size(), 4u);

    CHECK(dynamic_cast< const gum::aggregator::Or< double >* >(bn.cpt("Agg").content()) != nullptr);

    const auto* ici
        = dynamic_cast< const gum::MultiDimICIModel< double >* >(bn.cpt("Ici").content());
    CHECK(ici != nullptr);
    CHECK_EQ(ici->externalWeight(), 0.1);
    CHECK_EQ(ici->causalWeight(bn.variable("P1")), 0.3);
    CHECK_EQ(ici->causalWeight(bn.variable("P2")), 0.6);
  }

  GUM_TEST(GumJsonVersion) {
    // the major versions 1 and 2 are read (whatever the minor one), another one is refused
    const auto                 bn = gum::BayesNet< double >::fastPrototype("A->B");
    gum::GumBNWriter< double > writer(false, 2);
    const std::string          str         = writer.toString(bn);
    const auto                 withVersion = [&str](const std::string& version) {
      std::string s     = str;
      const auto  key   = s.find("\"GumJsonVersion\"");
      const auto  start = s.find('"', s.find(':', key)) + 1;
      return s.replace(start, s.find('"', start) - start, version);
    };
    REQUIRE_NE(str.find("\"GumJsonVersion\""), std::string::npos);
    for (const auto& version: {"1.0", "1.9", "1", "2.0", "2.3"}) {
      gum::BayesNet< double >    model;
      gum::GumBNReader< double > reader(&model);
      CHECK_EQ(reader.proceedFromString(withVersion(version)), 0u);
    }
    gum::BayesNet< double >    model;
    gum::GumBNReader< double > reader(&model);
    CHECK_NE(reader.proceedFromString(withVersion("3.0")), 0u);
    REQUIRE_EQ(reader.count(), 1u);
    CHECK_NE(reader.error(0).msg.find("Unsupported GumJsonVersion '3.0'"), std::string::npos);
  }

  GUM_TEST(UnknownCptKindRaisesError) {
    const std::string str = R"(
{
  "type": "BN",
  "nodes": ["A{a|b}"],
  "parents": {"A": []},
  "cpt": {"A": {"kind": "unknown_kind"}}
})";

    gum::BayesNet< double > bn;
    auto                    reader = gum::GumBNReader< double >(&bn);
    CHECK_NE(reader.proceedFromString(str), 0u);
    CHECK_EQ(reader.count(), 1u);
    CHECK_NE(reader.error(0).msg.find("Unknown cpt kind"), std::string::npos);
  }

  GUM_TEST(JgumPreservesStateOnMidParseError) {
    gum::BayesNet< double > bn;
    bn.add("existing[2]");

    // Valid JSON, correct type, but CPT for Y has 3 values instead of 4
    const std::string bad    = R"({
        "type": "BN",
        "nodes": ["X[2]", "Y[2]"],
        "parents": {"X": [], "Y": ["X"]},
        "cpt": {"X": [0.3, 0.7], "Y": [0.1, 0.9, 0.4]}
      })";
    auto              reader = gum::GumBNReader< double >(&bn);
    CHECK_NE(reader.proceedFromString(bad), 0u);
    CHECK_EQ(bn.size(), 1u);
    CHECK(bn.exists("existing"));
  }

  GUM_TEST(BgumPreservesStateOnCorruptBytes) {
    const TemporaryFile     file(".bgum");   // removed at the end of the test
    const auto&             path = file.path;
    gum::BayesNet< double > bn;
    bn.add("existing[2]");

    // Valid size field, garbage msgpack payload
    {
      std::ofstream out(path, std::ios::binary);
      uint64_t      size = 10;
      out.write(reinterpret_cast< const char* >(&size), sizeof(size));
      out.write("GARBAGE!!!", 10);
    }
    auto reader = gum::GumBNReader< double >(&bn, path, true);
    CHECK_NE(reader.proceed(), 0u);
    CHECK_EQ(reader.count(), 1u);
    CHECK_EQ(bn.size(), 1u);
    CHECK(bn.exists("existing"));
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
      gum::BayesNet< double > bn;
      bn.add("existing[2]");
      auto reader = gum::GumBNReader< double >(&bn, path, true);
      CHECK_NE(reader.proceed(), 0u);
      CHECK_EQ(reader.count(), 1u);
      CHECK_EQ(bn.size(), 1u);
      CHECK(bn.exists("existing"));
    }
  }

  GUM_TEST(OneStateVariableIsRefused) {
    // a random variable needs at least 2 states
    gum::BayesNet< double > model;
    auto                    reader = gum::GumBNReader< double >(&model);
    CHECK_NE(
        reader.proceedFromString(
            R"({"type":"BN","GumJsonVersion":"1.1","nodes":["A{a0}","B{b0|b1}"],"parents":{"A":[],"B":["A"]},"cpt":{"A":[1.0],"B":[0.3,0.7]}})"),
        0u);
    CHECK_NE(reader.error(0).msg.find("Not enough labels"), std::string::npos);
  }
}   // namespace gum_tests
