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
#include <vector>

#include <agrum/base/core/fastSyntax.h>
#include <agrum/base/variables/allDiscreteVariables.h>

#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

namespace gum_tests {
  struct AllDiscreteVariablesTestSuite {
    public:
  };

  GUM_TEST(CreationRange) {
    try {
      {
        auto a = FASTVARDBL("A1", 2);
        CHECK_EQ(a->toString(), "A1:Range([0,1])");
      }   // namespace gum_tests

      {
        // a way to create a variable with only one value
        auto a = FASTVARDBL("A2", 1);
        CHECK_EQ(a->toString(), "A2:Range([0,0])");
      }
      {
        auto a = FASTVARDBL("A3", 4);
        CHECK_EQ(a->toString(), "A3:Range([0,3])");
      }
      {
        auto a = FASTVARDBL("A4[3]", 4);
        CHECK_EQ(a->toString(), "A4:Range([0,2])");
      }
      {
        auto a = FASTVARDBL("A5[3,7]", 4);
        CHECK_EQ(a->toString(), "A5:Range([3,7])");
      }
      {
        auto a = FASTVARDBL("A6[-7,-3]", 4);
        CHECK_EQ(a->toString(), "A6:Range([-7,-3])");
      }
      {
        auto a = FASTVARDBL("A7{0|1|2|3}", 4);
        CHECK_EQ(a->toString(), "A7:Range([0,3])");
        CHECK_EQ(a->toFast(), "A7[4]");
      }
      {
        auto a = FASTVARDBL("A8{1|2|3}", 4);
        CHECK_EQ(a->toString(), "A8:Range([1,3])");
      }
      {
        auto a = FASTVARDBL("A9{0|1}", 4);
        CHECK_EQ(a->toString(), "A9:Range([0,1])");
        CHECK_EQ(a->toFast(), "A9[2]");
      }

      CHECK_THROWS_AS(auto a = FASTVARDBL("A7[7,3]", 4), const gum::InvalidArgument&);

      CHECK_THROWS_AS(auto a = FASTVARDBL("A8[-5]", 4), const gum::InvalidArgument&);

      CHECK_THROWS_AS(auto a = FASTVARDBL("A9[1,1]", 4), const gum::InvalidArgument&);

      {
        auto a = FASTVARDBL("AA[1,1]", 1);
        CHECK_EQ(a->toString(), "AA:Range([1,1])");
      }
    } catch (gum::Exception const& e) GUM_SHOWERROR(e);
  }

  GUM_TEST(CreationLabelized) {
    try {
      {
        auto a = FASTVARDBL("A{a|b|c}", 4);
        CHECK_EQ(a->toString(), "A:Labelized({a|b|c})");
      }
      CHECK_THROWS_AS(auto a = FASTVARDBL("A{a}", 4), const gum::InvalidArgument&);

      {
        auto a = FASTVARDBL("A{a}", 1);
        CHECK_EQ(a->toString(), "A:Labelized({a})");
      }
    } catch (gum::Exception const& e) { GUM_SHOWERROR(e); }
  }

  GUM_TEST(CreationInteger) {
    {
      auto a = FASTVARDBL("A{0|3|5}", 4);
      CHECK_EQ(a->toString(), "A:Integer({0|3|5})");
    }
    {
      auto a = FASTVARDBL("A{-3|0|3}", 4);
      CHECK_EQ(a->toString(), "A:Integer({-3|0|3})");
    }
    {
      auto a = FASTVARDBL("A{15|-3|0|3}", 4);
      CHECK_EQ(a->toString(), "A:Integer({-3|0|3|15})");
    }
    CHECK_THROWS_AS(auto a = FASTVARDBL("A{15}", 4), gum::InvalidArgument&);

    {
      auto a = FASTVARDBL("A{15}", 1);
      CHECK_EQ(a->toString(), "A:Integer({15})");
    }
    {
      auto a = FASTVARDBL("A{15|14|12|13|11}");
      CHECK_EQ(a->toString(), "A:Range([11,15])");
    }
  }

  GUM_TEST(CreationDiscretized) {
    {
      auto a = FASTVARDBL("A[1,2,3,4,5,6]", 4);
      CHECK_EQ(a->toString(), "A:Discretized(<[1;2[,[2;3[,[3;4[,[4;5[,[5;6]>)");
      CHECK(!a->isEmpirical());
    }
    {
      auto a = FASTVARDBL("A+[1,2,3,4,5,6]", 4);
      CHECK_EQ(a->toString(), "A:Discretized(<(1;2[,[2;3[,[3;4[,[4;5[,[5;6)>)");
      CHECK(a->isEmpirical());
    }

    CHECK_THROWS_AS(auto a = FASTVARDBL("A[0.3]", 4), gum::InvalidArgument&);
    CHECK_THROWS_AS(auto a = FASTVARDBL("A[0.3]", 1), gum::InvalidArgument&);
  }

  GUM_TEST(CreationDiscretized2) {
    {
      auto a = FASTVARDBL("A[1:6:5]", 4);
      CHECK_EQ(a->toString(), "A:Discretized(<[1;2[,[2;3[,[3;4[,[4;5[,[5;6]>)");
      CHECK(!a->isEmpirical());
    }
    {
      auto a = FASTVARDBL("A[1:6:2]", 4);
      CHECK_EQ(a->toString(), "A:Discretized(<[1;3.5[,[3.5;6]>)");
      CHECK(!a->isEmpirical());
    }
    {
      auto a = FASTVARDBL("A+[1:6:5]", 4);
      CHECK_EQ(a->toString(), "A:Discretized(<(1;2[,[2;3[,[3;4[,[4;5[,[5;6)>)");
      CHECK(a->isEmpirical());
    }
    {
      auto a = FASTVARDBL("A+[1:6:2]", 4);
      CHECK_EQ(a->toString(), "A:Discretized(<(1;3.5[,[3.5;6)>)");
      CHECK(a->isEmpirical());
    }

    CHECK_THROWS_AS(auto a = FASTVARDBL("A[1:6:1]", 4), gum::InvalidArgument&);
  }

  GUM_TEST(CreationNumerical) {
    try {
      {
        auto a = FASTVARDBL("A{1|1.5|6|2.9|3.14}", 4);
        CHECK_EQ(a->toString(), "A:NumericalDiscrete({1|1.5|2.9|3.14|6})");
      }
      CHECK_THROWS_AS(auto a = FASTVARDBL("A{3.14}", 4), const gum::InvalidArgument&);
      {
        auto a = FASTVARDBL("A{3.14}", 1);
        CHECK_EQ(a->toString(), "A:NumericalDiscrete({3.14})");
      }
      {
        auto a = FASTVARDBL("A{1.2:5.2:5}", 5);
        CHECK_EQ(a->toString(), "A:NumericalDiscrete({1.2|2.2|3.2|4.2|5.2})");
      }
      {
        auto a = FASTVARDBL("A{1.2:5.2:2}", 2);
        CHECK_EQ(a->toString(), "A:NumericalDiscrete({1.2|5.2})");
        auto b = FASTVARDBL("A{1.2|5.2}", 2);
        CHECK_EQ(b->toString(), "A:NumericalDiscrete({1.2|5.2})");
      }
      {
        auto a = FASTVARDBL("A{1.2:5.2:2.8}", 2);
        CHECK_EQ(a->toString(), "A:NumericalDiscrete({1.2|5.2})");
      }
    } catch (gum::Exception const& e) {
      GUM_SHOWERROR(e);
      GUM_TRACE(e.errorCallStack());
    }
  }

  GUM_TEST(ToFastMethod) {
    std::string s;
    s = "A{On|Off|Defun}";
    CHECK_EQ(s, (FASTVARDBL(s)->toFast()));              // labelized
    s = "A{0|1.15|2.3}";
    CHECK_EQ(s, (FASTVARDBL(s)->toFast()));              // NumericalDiscrete
    CHECK_EQ(s, (FASTVARDBL("A{0:2.3:3}")->toFast()));   // NumericalDiscrete
    s = "A{1|3|5}";
    CHECK_EQ(s, (FASTVARDBL(s)->toFast()));              // Integer
    CHECK_EQ(s, (FASTVARDBL("A{1:5:3}")->toFast()));     // Integer
    s = "A[3,5]";
    CHECK_EQ(s, (FASTVARDBL(s)->toFast()));              // Range
    s = "A[5]";
    CHECK_EQ(s, (FASTVARDBL(s)->toFast()));              // Range
    s = "A[1,2,3,4,5,6]";
    CHECK_EQ(s, (FASTVARDBL(s)->toFast()));              // Discretized
    CHECK_EQ(s, (FASTVARDBL("A[1:6:5]")->toFast()));     // Discretized
    s = "A+[1,2,3,4,5,6]";
    CHECK_EQ(s, (FASTVARDBL(s)->toFast()));              // Discretized
    CHECK_EQ(s, (FASTVARDBL("A+[1:6:5]")->toFast()));    // Discretized
  }

  GUM_TEST(QuotedNames) {
    CHECK_EQ(FASTVARDBL("'Visit Asia'{yes|no}")->name(), "Visit Asia");
    CHECK_EQ(FASTVARDBL("'l''eau'[3]")->name(), "l'eau");
    // a quoted name is not trimmed
    CHECK_EQ(FASTVARDBL("' x '")->name(), " x ");
    CHECK_EQ(FASTVARDBL("' x '")->domainSize(), static_cast< gum::Size >(2));
    CHECK_EQ(FASTVARDBL("'X[0]'{a|b}")->name(), "X[0]");
    CHECK_EQ(FASTVARDBL("'a{b'{x|y}")->name(), "a{b");
    // '+' is the empirical mark only after the quoted name
    const auto notEmpirical = FASTVARDBL("'X+'[0,1,2]");
    CHECK_EQ(notEmpirical->name(), "X+");
    CHECK_FALSE(static_cast< const gum::IDiscretizedVariable& >(*notEmpirical).isEmpirical());
    const auto empirical = FASTVARDBL("'X'+[0,1,2]");
    CHECK_EQ(empirical->name(), "X");
    CHECK(static_cast< const gum::IDiscretizedVariable& >(*empirical).isEmpirical());
    // a quote in a label, or inside a word, is an ordinary character
    CHECK_EQ(FASTVARDBL("A{l'eau|x}")->label(0), "l'eau");
    CHECK_EQ(FASTVARDBL("O'Brien[3]")->name(), "O'Brien");
    // legacy names are unchanged
    CHECK_EQ(FASTVARDBL("X[0][2]")->name(), "X[0]");
    CHECK_EQ(FASTVARDBL("Hello World ![3]")->name(), "Hello World !");
    for (const std::string_view desc: {"'A", "''[2]", "'A'x[2]", "'A'+{a|b}", "'A'[2]x"}) {
      CHECK_THROWS_AS(FASTVARDBL(std::string(desc)), const gum::InvalidArgument&);
    }
  }

  GUM_TEST(MalformedDescriptions) {
    // a number which cannot be read, a variable without name
    for (const std::string_view desc: {"A[x]",
                                       "A[1,x]",
                                       "A[1:2:x]",
                                       "A[99999999999]",
                                       "A{1:x:3}",
                                       "[3]",
                                       "{a|b}",
                                       "  [0,1,2]",
                                       "+[0,1,2]",
                                       " + [0,1,2]"}) {
      CHECK_THROWS_AS(FASTVARDBL(std::string(desc)), const gum::InvalidArgument&);
    }
  }

  GUM_TEST(ToFastQuotesTheNamesIfNeeded) {
    for (const std::string_view domain:
         {"{a|b}", "{1|3|5}", "{0.5|1.5}", "[3]", "[2,4]", "[0,1,2]", "+[0,1,2]"}) {
      for (const std::string_view name: {"A",
                                         "Visit Asia",
                                         "O'Brien",
                                         "X-ray",
                                         "X[0]",
                                         "l'eau",
                                         " a",
                                         "X+",
                                         "*x",
                                         "'q",
                                         "rock 'n roll",
                                         "a;b"}) {
        const auto desc = gum::quoteFastName(name) + std::string(domain);
        const auto var  = FASTVARDBL(desc);
        CHECK_MESSAGE(var->name() == name, desc);
        CHECK_MESSAGE(var->toFast() == desc, desc);
        CHECK_MESSAGE(FASTVARDBL(var->toFast())->toFast() == desc, desc);
      }
    }
    // a simple name is written as before
    CHECK_EQ(FASTVARDBL("Visit Asia{yes|no}")->toFast(), "Visit Asia{yes|no}");
    CHECK_EQ(FASTVARDBL("'X-ray'[3]")->toFast(), "'X-ray'[3]");
  }

  GUM_TEST(FastNumericalWithoutInfinity) {
    std::string s;
    s = "A{0|1.15|inf}";   // NumericalDiscrete
    CHECK_THROWS_AS(FASTVARDBL(s), const gum::DefaultInLabel&);
    s = "A{1|3|inf}";      // Integer
    CHECK_THROWS_AS(FASTVARDBL(s), const gum::DefaultInLabel&);
    s = "A[3,2.5,inf]";    // Discretized
    // CHECK_THROWS_AS(FASTVARDBL(s), const gum::DefaultInLabel&);
    s = "A[inf]";             // Range
    CHECK_THROWS_AS(FASTVARDBL(s), const gum::InvalidArgument&);
    s = "A[2,inf]";           // Range
    CHECK_THROWS_AS(FASTVARDBL(s), const gum::InvalidArgument&);
    s = "A[inf,2,3,4,5,6]";   // Integer
    // CHECK_THROWS_AS(FASTVARDBL(s), const gum::DefaultInLabel&);
  }

  GUM_TEST(LabelizedComparison) {
    CHECK_EQ(*FASTVARDBL("A{On|Off|Defun}"), *FASTVARDBL("A{On|Off|Defun}"));
    CHECK_NE(*FASTVARDBL("A{On|Off|Defun}"), *FASTVARDBL("A{Off|On|Defun}"));
    CHECK_NE(*FASTVARDBL("A{On|Off|Defun}"), *FASTVARDBL("B{On|Off|Defun}"));
    CHECK_NE(*FASTVARDBL("A{On|Off|Defun}"), *FASTVARDBL("A{On|Off}"));
    CHECK_NE(*FASTVARDBL("A{On|Off|Defun}"), *FASTVARDBL("A{On|Off|Defun|Beurk}"));
  }

  GUM_TEST(RangeComparison) {
    CHECK_EQ(*FASTVARDBL("A[3,5]"), *FASTVARDBL("A[3,5]"));
    CHECK_EQ(*FASTVARDBL("A[5]  "), *FASTVARDBL("A[0,4]"));
    CHECK_NE(*FASTVARDBL("A[3,5]"), *FASTVARDBL("B[3,5]"));
    CHECK_NE(*FASTVARDBL("A[3,5]"), *FASTVARDBL("A[2,5]"));
    CHECK_NE(*FASTVARDBL("A[3,5]"), *FASTVARDBL("A[3,6]"));
  }

  GUM_TEST(IntegerComparison) {
    CHECK_EQ(*FASTVARDBL("A{3|5|9}"), *FASTVARDBL("A{3|5|9}"));
    CHECK_EQ(*FASTVARDBL("A{3|5|9}"), *FASTVARDBL("A{3|9|5}"));
    CHECK_NE(*FASTVARDBL("A{3|5|9}"), *FASTVARDBL("B{3|9|5}"));
    CHECK_NE(*FASTVARDBL("A{3|5|9}"), *FASTVARDBL("A{3|9}"));
    CHECK_NE(*FASTVARDBL("A{3|5|9}"), *FASTVARDBL("A{3|9|5|12}"));
    CHECK_EQ(*FASTVARDBL("A{1:7:4}"), *FASTVARDBL("A{1|3|5|7}"));
  }

  GUM_TEST(NumericalDiscreteComparison) {
    CHECK_EQ(*FASTVARDBL("A{3.4|5.4|9.4}"), *FASTVARDBL("A{3.4|5.4|9.4}"));
    CHECK_EQ(*FASTVARDBL("A{3.4|5.4|9.4}"), *FASTVARDBL("A{3.4|9.4|5.4}"));
    CHECK_NE(*FASTVARDBL("A{3.4|5.4|9.4}"), *FASTVARDBL("B{3.4|9.4|5.4}"));
    CHECK_NE(*FASTVARDBL("A{3.4|5.4|9.4}"), *FASTVARDBL("A{3.4|9.4}"));
    CHECK_NE(*FASTVARDBL("A{3.4|5.4|9.4}"), *FASTVARDBL("A{3.4|9.4|5|12.4}"));
    CHECK_EQ(*FASTVARDBL("A{1.4:7.4:4}"), *FASTVARDBL("A{1.4|3.4|5.4|7.4}"));
  }

  GUM_TEST(FastDiscretizedVariableWithIntegerTicks) {
    // with T_TICKS = int, the ticks 1.1, 1.542, ..., 3.31 are 1, 1, 1, 2, 2, 3: duplicates refused
    CHECK_THROWS_AS(gum::fastVariable< int >("n[1.1:3.31:5]"), const gum::DuplicateElement&);

    // distinct integer ticks are accepted
    const auto  v   = gum::fastVariable< int >("n[1.1:5.1:2]");
    const auto& var = dynamic_cast< const gum::DiscretizedVariable< int >& >(*v);
    CHECK_EQ(var.ticks(), std::vector< int >{1, 3, 5});
    CHECK_EQ(var.domainSize(), gum::Size(2));
  }

  GUM_TEST(EquallySpacedIntervall) {
    auto v = gum::fastVariable("alpha { 0 : 1 : 101 }");
    for (const auto& la: v->labels()) {
      CHECK_LE(la.length(), 5u);   // 0.94 for instance
    }
  }

  GUM_TEST(ClosestIndex) {
    CHECK_THROWS_AS(FASTVARDBL("A{On|Off|Defun}")->closestIndex(1.5),
                    const gum::NotImplementedYet&);

    CHECK_EQ(FASTVARDBL("A{0|1.15|2.3}")->closestIndex(-1.0), 0u);
    CHECK_EQ(FASTVARDBL("A{0|1.15|2.3}")->closestIndex(0.0), 0u);
    CHECK_EQ(FASTVARDBL("A{0|1.15|2.3}")->closestIndex(0.575), 0u);
    CHECK_EQ(FASTVARDBL("A{0|1.15|2.3}")->closestIndex(1.2), 1u);
    CHECK_EQ(FASTVARDBL("A{0|1.15|2.3}")->closestIndex(1.15), 1u);
    CHECK_EQ(FASTVARDBL("A{0|1.15|2.3}")->closestIndex(3.0), 2u);
    CHECK_EQ(FASTVARDBL("A{0|1.15|2.3}")->closestIndex(2.0), 2u);
    CHECK_EQ(FASTVARDBL("A{0|1.15|2.3}")->closestIndex(2.3), 2u);

    CHECK_EQ(FASTVARDBL("A{1|3|5}")->closestIndex(0.1), 0u);
    CHECK_EQ(FASTVARDBL("A{1|3|5}")->closestIndex(1.0), 0u);
    CHECK_EQ(FASTVARDBL("A{1|3|5}")->closestIndex(1.5), 0u);
    CHECK_EQ(FASTVARDBL("A{1|3|5}")->closestIndex(2.0), 0u);
    CHECK_EQ(FASTVARDBL("A{1|3|5}")->closestIndex(2.5), 1u);
    CHECK_EQ(FASTVARDBL("A{1|3|5}")->closestIndex(3.1), 1u);
    CHECK_EQ(FASTVARDBL("A{1|3|5}")->closestIndex(3.0), 1u);
    CHECK_EQ(FASTVARDBL("A{1|3|5}")->closestIndex(3.9), 1u);
    CHECK_EQ(FASTVARDBL("A{1|3|5}")->closestIndex(4.9), 2u);
    CHECK_EQ(FASTVARDBL("A{1|3|5}")->closestIndex(5.0), 2u);
    CHECK_EQ(FASTVARDBL("A{1|3|5}")->closestIndex(9.9), 2u);

    CHECK_EQ(FASTVARDBL("A[3,5]")->closestIndex(1.5), 0u);
    CHECK_EQ(FASTVARDBL("A[3,5]")->closestIndex(3.0), 0u);
    CHECK_EQ(FASTVARDBL("A[3,5]")->closestIndex(3.2), 0u);
    CHECK_EQ(FASTVARDBL("A[3,5]")->closestIndex(3.5), 0u);
    CHECK_EQ(FASTVARDBL("A[3,5]")->closestIndex(3.8), 1u);
    CHECK_EQ(FASTVARDBL("A[3,5]")->closestIndex(4.0), 1u);
    CHECK_EQ(FASTVARDBL("A[3,5]")->closestIndex(4.2), 1u);
    CHECK_EQ(FASTVARDBL("A[3,5]")->closestIndex(4.5), 1u);
    CHECK_EQ(FASTVARDBL("A[3,5]")->closestIndex(4.7), 2u);
    CHECK_EQ(FASTVARDBL("A[3,5]")->closestIndex(5.0), 2u);
    CHECK_EQ(FASTVARDBL("A[3,5]")->closestIndex(9.0), 2u);

    CHECK_EQ(FASTVARDBL("A[-5,-3]")->closestIndex(-1.5), 2u);
    CHECK_EQ(FASTVARDBL("A[-5,-3]")->closestIndex(-3.2), 2u);
    CHECK_EQ(FASTVARDBL("A[-5,-3]")->closestIndex(-3.5), 1u);
    CHECK_EQ(FASTVARDBL("A[-5,-3]")->closestIndex(-3.8), 1u);
    CHECK_EQ(FASTVARDBL("A[-5,-3]")->closestIndex(-4.0), 1u);
    CHECK_EQ(FASTVARDBL("A[-5,-3]")->closestIndex(-4.2), 1u);
    CHECK_EQ(FASTVARDBL("A[-5,-3]")->closestIndex(-4.5), 0u);
    CHECK_EQ(FASTVARDBL("A[-5,-3]")->closestIndex(-4.7), 0u);
    CHECK_EQ(FASTVARDBL("A[-5,-3]")->closestIndex(-5.0), 0u);
    CHECK_EQ(FASTVARDBL("A[-5,-3]")->closestIndex(-9.0), 0u);

    CHECK_EQ(FASTVARDBL("A[1,2,3,4,5,6]")->closestIndex(0.5), 0u);
    CHECK_EQ(FASTVARDBL("A[1,2,3,4,5,6]")->closestIndex(1.0), 0u);
    CHECK_EQ(FASTVARDBL("A[1,2,3,4,5,6]")->closestIndex(1.3), 0u);
    CHECK_EQ(FASTVARDBL("A[1,2,3,4,5,6]")->closestIndex(1.5), 0u);
    CHECK_EQ(FASTVARDBL("A[1,2,3,4,5,6]")->closestIndex(1.7), 0u);
    CHECK_EQ(FASTVARDBL("A[1,2,3,4,5,6]")->closestIndex(2.0), 1u);
    CHECK_EQ(FASTVARDBL("A[1,2,3,4,5,6]")->closestIndex(2.5), 1u);
    CHECK_EQ(FASTVARDBL("A[1,2,3,4,5,6]")->closestIndex(3.0), 2u);
    CHECK_EQ(FASTVARDBL("A[1,2,3,4,5,6]")->closestIndex(5.5), 4u);
    CHECK_EQ(FASTVARDBL("A[1,2,3,4,5,6]")->closestIndex(6.0), 4u);
    CHECK_EQ(FASTVARDBL("A[1,2,3,4,5,6]")->closestIndex(9.9), 4u);
  }

  GUM_TEST(RegressionTestFromChristopheEveland) {
    auto var = FASTVARDBL("A[0.0, 100.000001, 100.000002, 200.0]");
    CHECK((var->toString())
          == ("A:Discretized(<[0;100.000001[,[100.000001;100.000002[,[100.000002;200]>)"));
    CHECK_EQ(var->toFast(), "A[0,100.000001,100.000002,200]");
  }

  GUM_TEST(FastVariableDuplicateValuesRefused) {
    CHECK_THROWS_AS(FASTVARDBL("A{5|1|9|1}"), const gum::DuplicateElement&);
    CHECK_THROWS_AS(FASTVARDBL("A{1.5|0.5|1.5}"), const gum::DuplicateElement&);
    CHECK_THROWS_AS(FASTVARDBL("A{x|y|x}"), const gum::DuplicateElement&);
    CHECK_THROWS_AS(FASTVARDBL("A[5,1,9,1]"), const gum::DuplicateElement&);
  }

  GUM_TEST(FastNumbersIndependentOfTheLocale) {
    // ticks, bounds and numerical labels are read the same way whatever the locale of the program
    const std::vector< std::string > specs{"A[0.5,1.5,2.5]",
                                           "A[0.5:2.5:4]",
                                           "A{0.25|1.5|3}",
                                           "A{0.5:2.5:5}",
                                           "A+[0.1,0.3333333333333333,1]"};
    std::vector< std::string >       expected;
    for (const auto& s: specs)
      expected.push_back(FASTVARDBL(s)->toFast());

    DecimalCommaLocaleGuard locale;
    if (!locale.active()) {
      MESSAGE("no locale with a decimal comma installed: test skipped");
      return;
    }
    for (std::size_t i = 0; i < specs.size(); ++i) {
      std::string read;
      GUM_CHECK_ASSERT_THROWS_NOTHING(read = FASTVARDBL(specs[i])->toFast());
      CHECK_EQ(read, expected[i]);
    }
  }

  GUM_TEST(FastInfinityStillRefused) {
    // inf and nan are not numbers for the fast syntax: an empirical variable (A+[...]) covers the
    // values beyond its first and last ticks
    for (const auto* s: {"A[3,2.5,inf]", "A[-inf,0,1]", "A[0,1,NaN]", "A[0:inf:3]"}) {
      CHECK_THROWS(FASTVARDBL(s));
    }
  }
}   // namespace gum_tests
