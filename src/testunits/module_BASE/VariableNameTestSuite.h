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

#include <string>
#include <vector>

#include <agrum/base/variables/allDiscreteVariables.h>
#include <agrum/base/variables/continuousVariable.h>

#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

// The names and the labels of the variables: an empty name and the ASCII control characters are
// refused (gum::InvalidArgument).

namespace gum_tests {
  struct VariableNameTestSuite {};

  GUM_TEST(EmptyNameIsRefused) {
    CHECK_THROWS_AS(gum::LabelizedVariable("", "", std::vector< std::string >{"0", "1"}),
                    const gum::InvalidArgument&);
    CHECK_THROWS_AS(gum::LabelizedVariable("", "", std::vector< std::string >{"a", "b"}),
                    const gum::InvalidArgument&);
    CHECK_THROWS_AS(gum::RangeVariable("", "", 0, 1), const gum::InvalidArgument&);
    CHECK_THROWS_AS(gum::IntegerVariable("", "", std::vector< int >{1, 5}),
                    const gum::InvalidArgument&);
    CHECK_THROWS_AS(gum::NumericalDiscreteVariable("", "", std::vector< double >{0.5, 1.5}),
                    const gum::InvalidArgument&);
    CHECK_THROWS_AS(
        gum::DiscretizedVariable< double >("", "", std::vector< double >{0.5, 1.5, 2.5}),
        const gum::InvalidArgument&);
    CHECK_THROWS_AS(gum::ContinuousVariable< double >("", ""), const gum::InvalidArgument&);
    gum::LabelizedVariable var("A", "", std::vector< std::string >{"0", "1"});
    CHECK_THROWS_AS(var.setName(""), const gum::InvalidArgument&);
    CHECK_EQ(var.name(), "A");
  }

  GUM_TEST(ControlCharacterInNameIsRefused) {
    for (const std::string name: {"a\nb",
                                  "a\tb",
                                  "\ra",
                                  "a\x01"
                                  "b",
                                  "a\x7f"}) {
      CHECK_THROWS_AS_MESSAGE(
          gum::LabelizedVariable(name, "", std::vector< std::string >{"0", "1"}),
          const gum::InvalidArgument&,
          name);
      CHECK_THROWS_AS_MESSAGE(gum::RangeVariable(name, "", 0, 1),
                              const gum::InvalidArgument&,
                              name);
      gum::LabelizedVariable var("A", "", std::vector< std::string >{"0", "1"});
      CHECK_THROWS_AS_MESSAGE(var.setName(name), const gum::InvalidArgument&, name);
    }
    // a quoted name of the fast syntax
    CHECK_THROWS_AS(gum::fastVariable< double >("'a\nb'{x|y}"), const gum::InvalidArgument&);
    // the message shows the escaped character
    try {
      gum::LabelizedVariable("a\nb", "", std::vector< std::string >{"0", "1"});
      FAIL("no exception");
    } catch (const gum::InvalidArgument& e) {
      CHECK_NE(e.errorContent().find("'a\\nb'"), std::string::npos);
      CHECK_NE(e.errorContent().find("'\\n'"), std::string::npos);
    }
  }

  GUM_TEST(ControlCharacterInLabelIsRefused) {
    for (const std::string label: {"x\ny", "x\ty", "\x1f", "x\x7f"}) {
      CHECK_THROWS_AS_MESSAGE(
          gum::LabelizedVariable("A", "", std::vector< std::string >{label, "z"}),
          const gum::InvalidArgument&,
          label);
      gum::LabelizedVariable var("A", "", std::vector< std::string >{});
      CHECK_THROWS_AS_MESSAGE(var.addLabel(label), const gum::InvalidArgument&, label);
      CHECK_EQ(var.domainSize(), 0u);
      gum::LabelizedVariable var2("A", "", std::vector< std::string >{"x", "z"});
      CHECK_THROWS_AS_MESSAGE(var2.changeLabel(0, label), const gum::InvalidArgument&, label);
      CHECK_EQ(var2.label(0), "x");
    }
  }

  GUM_TEST(OtherCharactersAreAccepted) {
    // an empty label, spaces, quotes, separators of the fast syntax, UTF-8
    const gum::LabelizedVariable var(
        " a b ",
        "",
        std::vector< std::string >{"", " x", "it's", "a|b:c", "\xC3\xA9t\xC3\xA9"});
    CHECK_EQ(var.domainSize(), 5u);
    CHECK_EQ(var.label(0), "");
    CHECK_EQ(gum::LabelizedVariable("it's", "", std::vector< std::string >{"0", "1"}).name(),
             "it's");
  }
}   // namespace gum_tests
