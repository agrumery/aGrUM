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

#include <fstream>
#include <iterator>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include <agrum/base/variables/allDiscreteVariables.h>
#include <agrum/BN/BayesNet.h>
#include <agrum/BN/io/GUM/GumBNReader.h>
#include <agrum/BN/io/GUM/GumBNWriter.h>

#include <agrum/base/external/json/json.hpp>
#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

// The variables of a model in the GUM format (jgum, bgum): read back exactly (class, name, labels
// in their order, description, hence the same tables). The ambiguous variables (labels read as
// numbers, labels with separators, description) were read back wrong or not at all by the format
// 1.1: they are JSON objects in a document of version 2.0.

namespace gum_tests {
  struct GumVariableFormatTestSuite {
    protected:
    // a BN with var and a child of var, every table filled with distinct values
    static gum::BayesNet< double > _bnWith_(const gum::DiscreteVariable& var) {
      gum::BayesNet< double > bn;
      const auto              id    = bn.add(var);
      const auto              child = bn.add(gum::LabelizedVariable("child", "", {"u", "v"}));
      bn.addArc(id, child);
      for (const auto node: bn.nodes()) {
        std::vector< double > values;
        for (gum::Idx i = 0; i < bn.cpt(node).domainSize(); ++i)
          values.push_back(double(1 + i));
        bn.cpt(node).fillWith(values).normalizeAsCPT();
      }
      return bn;
    }

    // var read back exactly in bn2 (class, name, domain in its order, description), with the same
    // table
    static void _checkReadBack_(const gum::BayesNet< double >& bn,
                                const gum::BayesNet< double >& bn2,
                                const gum::DiscreteVariable&   var) {
      const auto& name = var.name();
      REQUIRE_MESSAGE(bn2.exists(name), name);
      const auto& w = bn2.variableFromName(name);
      CHECK_MESSAGE(w.varType() == var.varType(), var.toString());
      CHECK_MESSAGE(w == var, var.toString() << " read back as " << w.toString());
      CHECK_MESSAGE(w.description() == var.description(), var.toString());
      if (w.domainSize() != var.domainSize()) return;

      const auto&        cpt  = bn.cpt(name);
      const auto&        cpt2 = bn2.cpt(name);
      gum::Instantiation i(cpt);
      gum::Instantiation j(cpt2);
      for (i.setFirst(); !i.end(); i.inc()) {
        for (gum::Idx k = 0; k < i.nbrDim(); ++k)
          j.chgVal(bn2.variableFromName(i.variable(k).name()), i.val(k));
        CHECK_MESSAGE(cpt2[j] == cpt[i], var.toString() << " : table changed");
      }
    }

    // the round trip of a BN with var, as a jgum string and as a bgum file
    static void _roundTrip_(const gum::DiscreteVariable& var) {
      auto bn = _bnWith_(var);   // not const: BNWriter::write takes a non-const BN
      {
        gum::BayesNet< double >    bn2;
        gum::GumBNReader< double > reader(&bn2);
        CHECK_MESSAGE(reader.proceedFromString(gum::GumBNWriter< double >(false, 2).toString(bn))
                          == 0u,
                      var.toString());
        if (reader.count() == 0u) _checkReadBack_(bn, bn2, var);
      }
      {
        const std::string path = GET_RESSOURCES_PATH("outputs/variableFormat.bgum");
        gum::GumBNWriter< double >(true).write(path, bn);
        gum::BayesNet< double >    bn2;
        gum::GumBNReader< double > reader(&bn2, path, true);
        CHECK_MESSAGE(reader.proceed() == 0u, var.toString());
        if (reader.count() == 0u) _checkReadBack_(bn, bn2, var);
      }
    }

    static void _roundTripLabels_(const std::vector< std::vector< std::string > >& labelsList) {
      for (const auto& labels: labelsList)
        _roundTrip_(gum::LabelizedVariable("A", "", labels));
    }

    static std::string _fileContent_(const std::string& path) {
      std::ifstream in(path, std::ios::binary);
      return {std::istreambuf_iterator< char >(in), std::istreambuf_iterator< char >()};
    }

    // a GUM document without its properties (software version, dates), the order of the keys kept
    static std::string _withoutProperties_(nlohmann::ordered_json content) {
      content.erase("properties");
      return content.dump(2);
    }

    static std::string _jgumDocument_(const std::string& text) {
      return _withoutProperties_(nlohmann::ordered_json::parse(text));
    }

    static std::string _bgumDocument_(const std::string& bytes) {
      // 8 bytes (size of the payload) then the MessagePack payload
      return _withoutProperties_(nlohmann::ordered_json::from_msgpack(bytes.substr(8)));
    }
  };

  GUM_TEST(VariablesAlreadyReadBackExactly) {
    for (const auto& name: {"a[b", "a|b", "a b", "a{b", " ab", "it's"})
      _roundTrip_(gum::LabelizedVariable(name, "", {"x", "y"}));
    _roundTripLabels_({{"a", "b"},
                       {"nan", "z"},
                       {"inf", "z"},
                       {"x}", "z"},
                       {"x,y", "z"},
                       {" x", "z"},
                       {"it's", "z"},
                       {"\xC3\xA9t\xC3\xA9", "z"}});   // UTF-8
    _roundTrip_(gum::RangeVariable("A", "", 3, 7));
    _roundTrip_(gum::RangeVariable("A", "", -3, 2));
    _roundTrip_(gum::IntegerVariable("A", "", {1, 5, 9}));
    _roundTrip_(gum::NumericalDiscreteVariable("A", "", {0.5, 1.25, 3.0}));
    _roundTrip_(gum::NumericalDiscreteVariable("A", "", {1.00000001, 1.00000002, 3.0}));
    _roundTrip_(gum::NumericalDiscreteVariable("A", "", {-1e300, 1e-300, 1e300}));
    _roundTrip_(gum::DiscretizedVariable< double >("A", "", {1.5, 2.5, 5, 10.5}));
    _roundTrip_(gum::DiscretizedVariable< double >("A", "", {1.5, 2.5, 5}, true));
  }

  GUM_TEST(LabelizedVariableWithIntegerLabelsKeepsItsClass) {
    _roundTripLabels_({{"1", "2"}, {"0", "1"}, {"01", "2"}});
  }

  GUM_TEST(LabelizedVariableWithNumericalLabelsKeepsItsClass) {
    _roundTripLabels_({{"1.5", "2"}, {"0.0", "1.0"}, {"0.50", "1.5"}, {"1e0", "2"}});
  }

  GUM_TEST(UnsortedNumericalLabelsKeepTheirOrderAndTheirProbabilities) {
    _roundTripLabels_({{"10", "9"}, {"+1", "-1"}});
  }

  GUM_TEST(LabelsWithSeparatorsAreReadBack) {
    _roundTripLabels_({{"x|y", "z"}, {"", "z"}, {"a:b:c", "z"}, {"1:2:3", "z"}});
  }

  GUM_TEST(NonEmptyDescriptionIsReadBack) {
    _roundTrip_(gum::LabelizedVariable("A", "a description", {"x", "y"}));
    _roundTrip_(gum::LabelizedVariable("A", "A", {"x", "y"}));
  }

  GUM_TEST(ModelWithoutAmbiguousVariableKeepsTheFormat11) {
    // allVariables.jgum/.bgum were written in the format 1.1, before the format 2.0: a model whose
    // variables are all read back exactly from their fast syntax is still written in the
    // format 1.1, the same document but its properties (software version, dates)
    const std::string jgum = GET_RESSOURCES_PATH("jsonGum/allVariables.jgum");
    const std::string bgum = GET_RESSOURCES_PATH("jsonGum/allVariables.bgum");
    {
      gum::BayesNet< double >    bn;
      gum::GumBNReader< double > reader(&bn, jgum);
      REQUIRE_EQ(reader.proceed(), 0u);
      CHECK_EQ(_jgumDocument_(gum::GumBNWriter< double >(false, 2).toString(bn)),
               _jgumDocument_(_fileContent_(jgum)));
    }
    {
      gum::BayesNet< double >    bn;
      gum::GumBNReader< double > reader(&bn, bgum, true);
      REQUIRE_EQ(reader.proceed(), 0u);
      const std::string path = GET_RESSOURCES_PATH("outputs/allVariables.bgum");
      gum::GumBNWriter< double >(true).write(path, bn);
      CHECK_EQ(_bgumDocument_(_fileContent_(path)), _bgumDocument_(_fileContent_(bgum)));
    }
  }

  GUM_TEST(OneAmbiguousVariableGivesTheFormat20) {
    // only the ambiguous variable is written as an object
    auto bn = gum::BayesNet< double >::fastPrototype("L{a|b}");
    bn.add(gum::LabelizedVariable("A", "", {"10", "9"}));
    const auto str = gum::GumBNWriter< double >(false, -1).toString(bn);
    CHECK_NE(str.find(R"("GumJsonVersion":"2.0")"), std::string::npos);
    CHECK_NE(str.find(R"("L{a|b}")"), std::string::npos);
    CHECK_NE(str.find(R"({"name":"A","type":"labelized","description":"","labels":["10","9"]})"),
             std::string::npos);
  }

  GUM_TEST(ObjectInADocument1xIsRefused) {
    // an object for a variable is only read in a document 2.0
    gum::BayesNet< double >    bn;
    gum::GumBNReader< double > reader(&bn);
    CHECK_NE(
        reader.proceedFromString(
            R"({"type":"BN","GumJsonVersion":"1.1","nodes":[{"name":"A","type":"labelized","labels":["10","9"]}],)"
            R"("parents":{"A":[]},"cpt":{"A":[0.8,0.2]}})"),
        0u);
    REQUIRE_EQ(reader.count(), 1u);
    CHECK_NE(reader.error(0).msg.find("older than 2.0"), std::string::npos);
    CHECK_EQ(bn.size(), 0u);
  }

  GUM_TEST(RefusedRenamingKeepsTheModel) {
    auto       bn = gum::BayesNet< double >::fastPrototype("A->B");
    const auto a  = bn.idFromName("A");
    CHECK_THROWS_AS(bn.changeVariableName(a, ""), const gum::InvalidArgument&);
    CHECK_THROWS_AS(bn.changeVariableName(a, "a\nb"), const gum::InvalidArgument&);
    CHECK_EQ(bn.variable(a).name(), "A");
    CHECK_EQ(bn.idFromName("A"), a);
    bn.changeVariableName(a, "C");
    CHECK_EQ(bn.idFromName("C"), a);
  }
}   // namespace gum_tests
