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

#include <cmath>
#include <limits>
#include <memory>
#include <string>
#include <vector>

#include <agrum/base/io/GumVariableJson.h>
#include <agrum/base/variables/allDiscreteVariables.h>

#include <agrum/base/external/json/json.hpp>
#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

// The variables in the GUM formats: a fast syntax string when it is read back exactly, a JSON
// object otherwise.

namespace gum_tests {
  struct GumVariableJsonTestSuite {
    protected:
    using json = nlohmann::json;

    // the variables whose fast syntax is read back exactly
    static std::vector< std::unique_ptr< gum::DiscreteVariable > > _stringVariables_() {
      std::vector< std::unique_ptr< gum::DiscreteVariable > > vars;
      for (const auto& name: {"a[b", "a|b", "a b", "a{b", " ab", "it's"})
        vars.push_back(
            std::make_unique< gum::LabelizedVariable >(name,
                                                       "",
                                                       std::vector< std::string >{"x", "y"}));
      for (const auto& labels: std::vector< std::vector< std::string > >{{"a", "b"},
                                                                         {"nan", "z"},
                                                                         {"inf", "z"},
                                                                         {"x}", "z"},
                                                                         {"x,y", "z"},
                                                                         {" x", "z"},
                                                                         {"it's", "z"}})
        vars.push_back(std::make_unique< gum::LabelizedVariable >("A", "", labels));
      vars.push_back(std::make_unique< gum::RangeVariable >("A", "", 3, 7));
      vars.push_back(std::make_unique< gum::RangeVariable >("A", "", -3, 2));
      vars.push_back(
          std::make_unique< gum::IntegerVariable >("A", "", std::vector< int >{1, 5, 9}));
      vars.push_back(std::make_unique< gum::NumericalDiscreteVariable >(
          "A",
          "",
          std::vector< double >{1.00000001, 1.00000002, 3.0}));
      vars.push_back(std::make_unique< gum::DiscretizedVariable< double > >(
          "A",
          "",
          std::vector< double >{1.5, 2.5, 5}));
      vars.push_back(
          std::make_unique< gum::DiscretizedVariable< double > >("A",
                                                                 "",
                                                                 std::vector< double >{1.5, 2.5, 5},
                                                                 true));
      return vars;
    }

    // the variables whose fast syntax is not read back exactly
    static std::vector< std::unique_ptr< gum::DiscreteVariable > > _objectVariables_() {
      std::vector< std::unique_ptr< gum::DiscreteVariable > > vars;
      for (const auto& labels: std::vector< std::vector< std::string > >{{"10", "9"},
                                                                         {"+1", "-1"},
                                                                         {"1", "2"},
                                                                         {"0", "1"},
                                                                         {"01", "2"},
                                                                         {"1.5", "2"},
                                                                         {"0.0", "1.0"},
                                                                         {"0.50", "1.5"},
                                                                         {"1e0", "2"},
                                                                         {"x|y", "z"},
                                                                         {"", "z"},
                                                                         {"a:b:c", "z"},
                                                                         {"1:2:3", "z"}})
        vars.push_back(std::make_unique< gum::LabelizedVariable >("A", "", labels));
      vars.push_back(
          std::make_unique< gum::LabelizedVariable >("A",
                                                     "a description",
                                                     std::vector< std::string >{"x", "y"}));
      vars.push_back(
          std::make_unique< gum::LabelizedVariable >("A",
                                                     "A",
                                                     std::vector< std::string >{"x", "y"}));
      vars.push_back(std::make_unique< gum::RangeVariable >("A", "a description", 3, 7));
      return vars;
    }

    // the object of a variable, read back from a JSON text and from msgpack
    static void _checkRoundTrip_(const gum::DiscreteVariable& var) {
      const auto element = gum::detail::variableToGumJson< double >(var);
      for (const auto& read:
           {json::parse(element.dump()), json::from_msgpack(json::to_msgpack(json(element)))}) {
        const auto var2 = gum::detail::variableFromGumJson< double >(read, true);
        CHECK_MESSAGE(gum::detail::isSameVariable(*var2, var),
                      var.toStringWithDescription()
                          << " read back as " << var2->toStringWithDescription());
      }
    }

    template < typename EXCEPTION >
    static void _checkRefused_(const std::string& text) {
      CHECK_THROWS_AS_MESSAGE(gum::detail::variableFromGumJson< double >(json::parse(text), true),
                              const EXCEPTION&,
                              text);
    }
  };

  GUM_TEST(FastSyntaxWhenReadBackExactly) {
    for (const auto& var: _stringVariables_()) {
      const auto element = gum::detail::variableToGumJson< double >(*var);
      CHECK_MESSAGE(element.is_string(), var->toString());
      if (element.is_string()) CHECK_EQ(element.get< std::string >(), var->toFast());
    }
  }

  GUM_TEST(ObjectOtherwise) {
    for (const auto& var: _objectVariables_())
      CHECK_MESSAGE(gum::detail::variableToGumJson< double >(*var).is_object(), var->toString());
    // the object names the class and gives the domain in its order
    CHECK_EQ(gum::detail::variableToGumJson< double >(gum::LabelizedVariable("A", "", {"10", "9"}))
                 .dump(),
             R"({"name":"A","type":"labelized","description":"","labels":["10","9"]})");
    CHECK_EQ(gum::detail::variableToGumObject(gum::RangeVariable("B", "b", 3, 7)).dump(),
             R"({"name":"B","type":"range","description":"b","min":3,"max":7})");
    CHECK_EQ(gum::detail::variableToGumObject(gum::IntegerVariable("C", "", {9, 1, 5})).dump(),
             R"({"name":"C","type":"integer","description":"","values":[1,5,9]})");
    CHECK_EQ(gum::detail::variableToGumObject(gum::NumericalDiscreteVariable("D", "", {3.0, 0.5}))
                 .dump(),
             R"({"name":"D","type":"numerical","description":"","values":[0.5,3.0]})");
    CHECK_EQ(
        gum::detail::variableToGumObject(
            gum::DiscretizedVariable< double >("E", "", {1.5, 2.5, 5}, true))
            .dump(),
        R"({"name":"E","type":"discretized","description":"","ticks":[1.5,2.5,5.0],"empirical":true})");
  }

  GUM_TEST(ExactRoundTrip) {
    for (const auto& var: _stringVariables_())
      _checkRoundTrip_(*var);
    for (const auto& var: _objectVariables_())
      _checkRoundTrip_(*var);
    // every class as an object
    _checkRoundTrip_(gum::IntegerVariable("C", "c", {-7, 1, 5}));
    _checkRoundTrip_(gum::NumericalDiscreteVariable("D", "d", {-1e300, 1e-300, 1e300}));
    _checkRoundTrip_(gum::DiscretizedVariable< double >("E", "e", {1.5, 2.5, 5}, true));
  }

  GUM_TEST(DoublesReadBackExactly) {
    // nlohmann writes the shortest text read back as the same double
    const std::vector< double > values{0.1,
                                       1.0 / 3.0,
                                       1e-300,
                                       std::numeric_limits< double >::denorm_min(),
                                       1.00000001,
                                       1.00000002,
                                       std::numeric_limits< double >::max()};
    _checkRoundTrip_(gum::NumericalDiscreteVariable("D", "d", values));
    _checkRoundTrip_(gum::DiscretizedVariable< double >("E", "e", values));
  }

  GUM_TEST(TicksHaveTheTypeOfTheModel) {
    const auto element = json::parse(R"({"name":"E","type":"discretized","ticks":[0.5,1.5,2.5]})");
    const auto var     = gum::detail::variableFromGumJson< float >(element, true);
    const auto ptr     = dynamic_cast< const gum::DiscretizedVariable< float >* >(var.get());
    REQUIRE_NE(ptr, nullptr);
    CHECK_EQ(ptr->ticks(), std::vector< float >{0.5f, 1.5f, 2.5f});
    CHECK_FALSE(ptr->isEmpirical());
  }

  GUM_TEST(OptionalKeys) {
    // no description: an empty one; no empirical flag: false
    const auto var = gum::detail::variableFromGumJson< double >(
        json::parse(R"({"name":"A","type":"labelized","labels":["10","9"]})"),
        true);
    CHECK_EQ(var->description(), "");
    CHECK_EQ(var->label(0), "10");
    CHECK_EQ(var->varType(), gum::VarType::LABELIZED);
  }

  GUM_TEST(MalformedObjectsAreRefused) {
    _checkRefused_< gum::InvalidArgument >(R"(3)");
    _checkRefused_< gum::InvalidArgument >(R"(["A{a|b}"])");
    _checkRefused_< gum::InvalidArgument >(R"({"type":"labelized","labels":["a","b"]})");
    _checkRefused_< gum::InvalidArgument >(R"({"name":3,"type":"labelized","labels":["a","b"]})");
    _checkRefused_< gum::InvalidArgument >(R"({"name":"A","labels":["a","b"]})");
    _checkRefused_< gum::InvalidArgument >(R"({"name":"A","type":"boolean","labels":["a","b"]})");
    _checkRefused_< gum::InvalidArgument >(
        R"({"name":"A","type":"labelized","labels":["a","b"],"color":1})");
    _checkRefused_< gum::InvalidArgument >(
        R"({"name":"A","type":"labelized","description":3,"labels":["a","b"]})");
    _checkRefused_< gum::InvalidArgument >(R"({"name":"A","type":"labelized"})");
    _checkRefused_< gum::InvalidArgument >(R"({"name":"A","type":"labelized","labels":[]})");
    _checkRefused_< gum::InvalidArgument >(R"({"name":"A","type":"labelized","labels":["a",1]})");
    _checkRefused_< gum::InvalidArgument >(R"({"name":"A","type":"labelized","labels":"a"})");
    _checkRefused_< gum::InvalidArgument >(R"({"name":"A","type":"range","min":3})");
    _checkRefused_< gum::InvalidArgument >(R"({"name":"A","type":"range","min":3.5,"max":7})");
    _checkRefused_< gum::InvalidArgument >(R"({"name":"A","type":"range","min":7,"max":3})");
    _checkRefused_< gum::InvalidArgument >(
        R"({"name":"A","type":"range","min":3,"max":7,"labels":["a"]})");
    _checkRefused_< gum::InvalidArgument >(R"({"name":"A","type":"integer","values":[1,1.5]})");
    _checkRefused_< gum::InvalidArgument >(R"({"name":"A","type":"integer","values":[1,"2"]})");
    _checkRefused_< gum::InvalidArgument >(
        R"({"name":"A","type":"integer","values":[1,3000000000]})");
    _checkRefused_< gum::InvalidArgument >(R"({"name":"A","type":"integer","values":[5,1,9]})");
    _checkRefused_< gum::InvalidArgument >(R"({"name":"A","type":"numerical","values":[]})");
    _checkRefused_< gum::InvalidArgument >(R"({"name":"A","type":"numerical","values":[3.0,0.5]})");
    _checkRefused_< gum::InvalidArgument >(
        R"({"name":"A","type":"numerical","values":[0.5,null]})");
    _checkRefused_< gum::InvalidArgument >(
        R"({"name":"A","type":"numerical","values":[0.5,1],"empirical":true})");
    _checkRefused_< gum::InvalidArgument >(
        R"({"name":"A","type":"discretized","ticks":[2.5,1.5,5]})");
    _checkRefused_< gum::InvalidArgument >(R"({"name":"A","type":"discretized"})");
    _checkRefused_< gum::InvalidArgument >(
        R"({"name":"A","type":"discretized","ticks":[1,2],"empirical":1})");
  }

  GUM_TEST(DuplicatesAreRefused) {
    _checkRefused_< gum::DuplicateElement >(
        R"({"name":"A","type":"labelized","labels":["a","b","a"]})");
    _checkRefused_< gum::DuplicateElement >(R"({"name":"A","type":"integer","values":[1,5,5]})");
    _checkRefused_< gum::DuplicateElement >(
        R"({"name":"A","type":"numerical","values":[0.5,0.5]})");
    _checkRefused_< gum::DuplicateElement >(
        R"({"name":"A","type":"discretized","ticks":[1.5,1.5,2]})");
    // ticks merged by the conversion to the type of the model
    CHECK_THROWS_AS(gum::detail::variableFromGumJson< int >(
                        json::parse(R"({"name":"A","type":"discretized","ticks":[1.1,1.5,2]})"),
                        true),
                    const gum::DuplicateElement&);
  }

  GUM_TEST(ObjectRefusedWhenNotAllowed) {
    // a document older than the version 2.0 has only fast syntax strings
    const auto object = json::parse(R"({"name":"A","type":"labelized","labels":["10","9"]})");
    CHECK_THROWS_AS(gum::detail::variableFromGumJson< double >(object, false),
                    const gum::InvalidArgument&);
    CHECK_EQ(gum::detail::variableFromGumJson< double >(json("A{a|b}"), false)->toFast(), "A{a|b}");
    // the default domain of a fast syntax string
    CHECK_EQ(gum::detail::variableFromGumJson< double >(json("U"), false, "[1]")->domainSize(), 1u);
    CHECK_THROWS_AS(gum::detail::variableFromGumJson< double >(json("U[1]"), false),
                    const gum::InvalidArgument&);
  }

  GUM_TEST(JsonText) {
    // the storage of a variable by the models of pyAgrum (CTBN): a JSON text
    const gum::LabelizedVariable ambiguous("A", "", {"10", "9"});
    const auto                   text = gum::detail::variableToGumJsonText(ambiguous);
    CHECK_EQ(text, R"({"name":"A","type":"labelized","description":"","labels":["10","9"]})");
    CHECK(gum::detail::isSameVariable(*gum::detail::variableFromGumJsonText(text), ambiguous));
    CHECK_EQ(gum::detail::variableToGumJsonText(gum::LabelizedVariable("B", "", {"x", "y"})),
             R"("B{x|y}")");
    // a fast syntax string (the former storage of the CTBN)
    CHECK_EQ(gum::detail::variableFromGumJsonText(R"("B{x|y}")")->toFast(), "B{x|y}");
    CHECK_THROWS_AS(gum::detail::variableFromGumJsonText("B{x|y}"), const gum::IOError&);
  }

  GUM_TEST(DefaultDomainOfTheReader) {
    // the fast syntax is checked with the default domain of the reader: "[2]", "[1]" for the
    // utilities
    const gum::LabelizedVariable one("U", "", std::vector< std::string >{"u"});
    CHECK(gum::detail::variableToGumJson< double >(one).is_object());
    CHECK(gum::detail::variableToGumJson< double >(one, "[1]").is_string());
    CHECK(gum::detail::isSameVariable(
        *gum::detail::variableFromGumJsonText(gum::detail::variableToGumJsonText(one)),
        one));
    // a name without domain: the default domain of the reader
    CHECK_EQ(gum::detail::variableFromGumJsonText(R"("A")")->domainSize(), 2u);
  }
}   // namespace gum_tests
