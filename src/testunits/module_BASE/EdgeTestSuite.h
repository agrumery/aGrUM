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
#include <sstream>

#include <agrum/base/graphs/graphElements.h>

#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

namespace gum_tests {

  struct EdgeTestSuite {
    public:
    // namespace gum_tests
  };

  GUM_TEST(Constructor1) {
    GUM_CHECK_ASSERT_THROWS_NOTHING(gum::Edge edge1(1, 2));
    GUM_CHECK_ASSERT_THROWS_NOTHING(gum::Edge edge1(1, 1));
  }

  GUM_TEST(Constructor2) {
    gum::Edge edge1(1, 2);
    GUM_CHECK_ASSERT_THROWS_NOTHING(gum::Edge copy(edge1));
  }

  GUM_TEST(Equality) {
    gum::Edge edge1(1, 2);
    gum::Edge edge2(2, 1);
    gum::Edge copy(edge1);
    gum::Edge edge3(6, 7);

    CHECK_EQ(edge1, edge1);
    CHECK_EQ(edge1, edge2);
    CHECK_EQ(edge2, edge1);
    CHECK_EQ(copy, edge1);
    CHECK_EQ(edge2, copy);

    CHECK_NE(edge1, edge3);
    CHECK_NE(edge3, edge1);
    CHECK_NE(copy, edge3);
    CHECK_NE(edge2, edge3);
  }

  GUM_TEST(Getters) {
    const gum::Edge edge1((gum::NodeId)1, (gum::NodeId)2);
    const gum::Edge edge2((gum::NodeId)2, (gum::NodeId)1);

    CHECK_EQ(edge1, edge1);
    CHECK_EQ(edge1, edge2);
    CHECK_EQ(edge2, edge1);

    const gum::Edge edge3((gum::NodeId)3, (gum::NodeId)4);
    const gum::Edge edge4((gum::NodeId)1, (gum::NodeId)2);

    gum::NodeId n;

    GUM_CHECK_ASSERT_THROWS_NOTHING(n = edge1.first());
    GUM_CHECK_ASSERT_THROWS_NOTHING(n = edge1.second());

    GUM_CHECK_ASSERT_THROWS_NOTHING(n = edge4.first());
    GUM_CHECK_ASSERT_THROWS_NOTHING(n = edge4.second());

    CHECK_EQ(n = edge2.first(), (gum::NodeId)1);
    CHECK_EQ(n = edge2.second(), (gum::NodeId)2);

    GUM_CHECK_ASSERT_THROWS_NOTHING(n = edge3.other((gum::NodeId)3));
    GUM_CHECK_ASSERT_THROWS_NOTHING(n = edge3.other((gum::NodeId)4));

    CHECK_EQ(n = edge3.other((gum::NodeId)3), (gum::NodeId)4);
    CHECK_EQ(n = edge3.other((gum::NodeId)4), (gum::NodeId)3);

    CHECK_THROWS(n = edge4.other((gum::NodeId)42));
  }

  GUM_TEST(Hash) {
    gum::HashTable< gum::Edge, gum::NodeId > hash;

    for (gum::NodeId x = 0; x < 1000; ++x) {
      for (gum::NodeId y = x; y < 1000; ++y) {
        gum::Edge edge(x, y);
        hash.insert(edge, x + y);
      }
    }

    for (gum::NodeId x = 0; x < 1000; ++x) {
      for (gum::NodeId y = x; y < 1000; ++y) {
        gum::Edge edge(x, y);
        CHECK_EQ(hash[edge], (x + y));
      }
    }
  }

  // std::format and operator<< give the same text; the options of a string are taken into account
  GUM_TEST(Format) {
    const gum::Edge edge(2, 1);

    CHECK_EQ(std::format("{}", edge), "1--2");
    CHECK_EQ(std::format("[{:>6}] [{:*<6}]", edge, edge), "[  1--2] [1--2**]");

    std::ostringstream stream;
    stream << edge;
    CHECK_EQ(stream.str(), "1--2");
  }
}   // namespace gum_tests
