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

#include <utility>

#include <agrum/base/core/hashTable.h>
#include <agrum/BN/learning/structureUtils/graphChange.h>

#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

namespace gum_tests {

  struct GraphChangeTestSuite {};

  GUM_TEST(CopyAndMoveKeepNodesAndType) {
    const gum::learning::ArcTriangleDeletion1 triangle(1, 2, 3);

    const gum::learning::GraphChange copy(triangle);
    CHECK_EQ(copy.type(), gum::learning::GraphChangeType::ARC_TRIANGLE_DELETION1);
    CHECK_EQ(copy.node1(), gum::NodeId(1));
    CHECK_EQ(copy.node2(), gum::NodeId(2));
    CHECK_EQ(copy.node3(), gum::NodeId(3));

    gum::learning::GraphChange toMove(triangle);
    gum::learning::GraphChange moved(std::move(toMove));
    CHECK_EQ(moved, copy);

    gum::learning::GraphChange assigned(gum::learning::ArcAddition(4, 5));
    assigned = copy;
    CHECK_EQ(assigned, copy);
    CHECK_EQ(assigned.node3(), gum::NodeId(3));

    gum::learning::GraphChange moveAssigned(gum::learning::ArcAddition(4, 5));
    moveAssigned = gum::learning::GraphChange(triangle);
    CHECK_EQ(moveAssigned, copy);
  }

  GUM_TEST(SelfAssignmentKeepsNodesAndType) {
    gum::learning::GraphChange change(gum::learning::ArcTriangleDeletion1(1, 2, 3));
    auto&                      same = change;   // a reference avoids the self-assignment warning
    change                          = same;
    change                          = std::move(same);
    CHECK_EQ(change.type(), gum::learning::GraphChangeType::ARC_TRIANGLE_DELETION1);
    CHECK_EQ(change.node1(), gum::NodeId(1));
    CHECK_EQ(change.node2(), gum::NodeId(2));
    CHECK_EQ(change.node3(), gum::NodeId(3));
  }

  GUM_TEST(EqualityAndHashTakeTheTypeIntoAccount) {
    const gum::learning::GraphChange addition(gum::learning::ArcAddition(1, 2));
    const gum::learning::GraphChange deletion(gum::learning::ArcDeletion(1, 2));
    CHECK_NE(addition, deletion);
    CHECK_EQ(addition, gum::learning::GraphChange(gum::learning::ArcAddition(1, 2)));
    CHECK_NE(addition, gum::learning::GraphChange(gum::learning::ArcAddition(2, 1)));

    gum::HashTable< gum::learning::GraphChange, int > table;
    table.insert(addition, 1);
    table.insert(deletion, 2);
    table.insert(gum::learning::ArcTriangleDeletion1(1, 2, 3), 3);
    table.insert(gum::learning::ArcTriangleDeletion1(1, 2, 4), 4);
    CHECK_EQ(table.size(), gum::Size(4));
    CHECK_EQ(table[gum::learning::ArcAddition(1, 2)], 1);
    CHECK_EQ(table[gum::learning::ArcDeletion(1, 2)], 2);
    CHECK_EQ(table[gum::learning::ArcTriangleDeletion1(1, 2, 4)], 4);

    gum::HashTable< gum::learning::ArcAddition, int > additions;
    additions.insert(gum::learning::ArcAddition(1, 2), 1);
    additions.insert(gum::learning::ArcAddition(2, 1), 2);
    CHECK_EQ(additions[gum::learning::ArcAddition(2, 1)], 2);
  }

} /* namespace gum_tests */
