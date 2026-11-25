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

#include <agrum/base/graphs/algorithms/simplicialSet.h>
#include <agrum/base/graphs/algorithms/triangulations/defaultTriangulation.h>
#include <agrum/base/graphs/undiGraph.h>

#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

namespace gum_tests {

  struct SimplicialSetTestSuite {
    public:
    // node 0 is linked to nodes 1..21, which are all linked together except for the
    // two disjoint pairs {1,2} and {3,4}: 208 of the 210 possible edges between the
    // neighbours of 0 exist (ratio 0.9905), and removing a single neighbour does not
    // make the others a clique
    static gum::UndiGraph quasiSimplicialHub() {
      gum::UndiGraph g;
      g.addNodes(22);
      for (gum::NodeId i = 1; i <= 21; ++i) {
        g.addEdge(0, i);
        for (gum::NodeId j = i + 1; j <= 21; ++j)
          if (!((i == 1 && j == 2) || (i == 3 && j == 4))) g.addEdge(i, j);
      }
      return g;
    }
  };

  GUM_TEST(QuasiSimplicialNodesAreDetected) {
    auto                        g = quasiSimplicialHub();
    gum::NodeProperty< double > log_domains;
    gum::NodeProperty< double > log_weights;
    for (const auto node: g.nodes())
      log_domains.insert(node, std::log(2.0));

    gum::SimplicialSet set(&g, &log_domains, &log_weights);   // default ratio: 0.99
    CHECK(!set.isSimplicial(0));
    CHECK(!set.allAlmostSimplicialNodes().contains(0));
    CHECK(set.allQuasiSimplicialNodes().contains(0));

    // with a ratio above 208/210, node 0 is no longer quasi simplicial
    auto                        g2 = quasiSimplicialHub();
    gum::NodeProperty< double > log_weights2;
    gum::SimplicialSet          strict(&g2, &log_domains, &log_weights2, 0.995);
    CHECK(!strict.allQuasiSimplicialNodes().contains(0));
  }

  GUM_TEST(DefaultTriangulationUsesItsQuasiRatio) {
    // a graph whose elimination order depends on the quasi-simplicial rule:
    // nodes 0, 1, 2 are linked to nodes 3..6, plus the edges 3-4, 3-5 and 4-6
    gum::UndiGraph g;
    g.addNodes(7);
    for (gum::NodeId i = 0; i < 3; ++i)
      for (gum::NodeId j = 3; j < 7; ++j)
        g.addEdge(i, j);
    g.addEdge(3, 4);
    g.addEdge(3, 5);
    g.addEdge(4, 6);
    gum::NodeProperty< gum::Size > domains;
    for (const auto node: g.nodes())
      domains.insert(node, 2);

    gum::DefaultTriangulation everyNodeIsQuasi(&g, &domains, false, 0.0);
    gum::DefaultTriangulation noNodeIsQuasi(&g, &domains, false, 2.0);
    CHECK(everyNodeIsQuasi.eliminationOrder() != noNodeIsQuasi.eliminationOrder());

    // a triangulation created by the factory keeps the ratio
    auto* factory = everyNodeIsQuasi.newFactory();
    factory->setGraph(&g, &domains);
    CHECK(factory->eliminationOrder() == everyNodeIsQuasi.eliminationOrder());
    delete factory;
  }

}   // namespace gum_tests
