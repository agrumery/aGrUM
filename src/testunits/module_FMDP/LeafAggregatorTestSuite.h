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


#include <memory>
#include <vector>

#include <agrum/base/graphs/parts/nodeGraphPart.h>
#include <agrum/base/variables/labelizedVariable.h>
#include <agrum/FMDP/learning/datastructure/leaves/leafAggregator.h>

#include <testunits/gumtest/AgrumTestSuite.h>

namespace gum_tests {

  struct LeafAggregatorTestSuite {
    using Database = gum::NodeDatabase< gum::GTEST, false >;
    using Leaf     = gum::ConcreteLeaf< gum::GTEST, false >;

    // n leaves, each one with its own (empty) database on a binary value variable
    struct Leaves {
      gum::LabelizedVariable                     value{"value", "", 2};
      gum::VariableSet                           attributes;
      std::vector< std::unique_ptr< Database > > databases;
      std::vector< std::unique_ptr< Leaf > >     leaves;

      explicit Leaves(gum::Size n) {
        for (gum::Idx i = 0; i < n; ++i) {
          databases.emplace_back(new Database(&attributes, &value));
          leaves.emplace_back(new Leaf(gum::NodeId(i), databases.back().get(), nullptr));
        }
      }
    };
  };

  GUM_TEST(DestructorDeletesEveryPairOnce) {
    // every pair of leaves is stored in the sets of its two leaves: the destructor must
    // delete it once and never read it after (the leaves outlive the aggregator)
    LeafAggregatorTestSuite::Leaves leaves(5);
    gum::NodeGraphPart              idSource;
    {
      gum::LeafAggregator aggregator(&idSource, 0.3);
      for (const auto& leaf: leaves.leaves)
        GUM_CHECK_ASSERT_THROWS_NOTHING(aggregator.addLeaf(leaf.get()));
    }
    {
      gum::LeafAggregator aggregator(&idSource, 0.3);
      for (const auto& leaf: leaves.leaves)
        aggregator.addLeaf(leaf.get());
      GUM_CHECK_ASSERT_THROWS_NOTHING(aggregator.removeLeaf(leaves.leaves[2].get()));
    }
    {
      gum::LeafAggregator aggregator(&idSource, 0.3);
      for (const auto& leaf: leaves.leaves)
        aggregator.addLeaf(leaf.get());
      GUM_CHECK_ASSERT_THROWS_NOTHING(aggregator.update());
    }
  }
}   // namespace gum_tests
