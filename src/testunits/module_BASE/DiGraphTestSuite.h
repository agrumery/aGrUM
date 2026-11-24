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

#include <agrum/base/graphs/diGraph.h>
#include <agrum/base/graphs/graphElements.h>

#include <testunits/gumtest/AgrumTestSuite.h>

// The graph used for the tests:
//          0   1_          0 -> 2
//         / \ / /          0 -> 3
//        2   3 /           2 -> 4
//         \ / /            3 -> 4
//          4_/             1 -> 3
//                          4 -> 1

namespace gum_tests {

  struct DiGraphTestSuite {
    protected:
    static gum::Size simpleDoubleFunction(const gum::NodeId& aNodeId) { return aNodeId * 2; }

    static gum::Size simpleArcMapFunction(const gum::Arc& anArc) {
      return anArc.tail() + anArc.head();
    }

    static gum::Size twistedMapFunction(const gum::NodeId& aNode) { throw(aNode); }

    gum::DiGraph buildGraph() {
      gum::DiGraph g;
      id1 = g.addNode();
      id2 = g.addNode();
      id3 = g.addNode();
      id4 = g.addNode();
      id5 = g.addNode();

      g.addArc(id1, id3);
      g.addArc(id3, id5);
      g.addArc(id2, id4);
      g.addArc(id1, id4);
      g.addArc(id4, id5);
      g.addArc(id5, id2);

      return g;
    }

    public:
    gum::NodeId id1, id2, id3, id4, id5;


    // this test should be in NodeGraphPartTestSuite.h which does not exist for
    // now
    // ...
  };

  GUM_TEST(Constructor1) {
    gum::DiGraph* graph = nullptr;
    GUM_CHECK_ASSERT_THROWS_NOTHING((graph = new gum::DiGraph()));
    GUM_CHECK_ASSERT_THROWS_NOTHING((delete (graph)));
  }

  GUM_TEST(Insert1) {
    gum::DiGraph graph;
    gum::NodeId  id1 = 0;
    gum::NodeId  id2 = 0;
    gum::NodeId  id3 = 0;
    gum::NodeId  id4 = 0;
    gum::NodeId  id5 = 0;

    GUM_CHECK_ASSERT_THROWS_NOTHING(id1 = graph.addNode());
    GUM_CHECK_ASSERT_THROWS_NOTHING(id2 = graph.addNode());
    GUM_CHECK_ASSERT_THROWS_NOTHING(id3 = graph.addNode());
    GUM_CHECK_ASSERT_THROWS_NOTHING(id4 = graph.addNode());
    GUM_CHECK_ASSERT_THROWS_NOTHING(id5 = graph.addNode());

    GUM_CHECK_ASSERT_THROWS_NOTHING(graph.addArc(id1, id3));
    GUM_CHECK_ASSERT_THROWS_NOTHING(graph.addArc(id3, id5));
    GUM_CHECK_ASSERT_THROWS_NOTHING(graph.addArc(id2, id4));
    GUM_CHECK_ASSERT_THROWS_NOTHING(graph.addArc(id1, id4));
    GUM_CHECK_ASSERT_THROWS_NOTHING(graph.addArc(id4, id5));
    GUM_CHECK_ASSERT_THROWS_NOTHING(graph.addArc(id5, id2));
  }

  GUM_TEST(CopyConstructor) {
    gum::DiGraph graph = buildGraph();

    gum::DiGraph* copy = nullptr;
    GUM_CHECK_ASSERT_THROWS_NOTHING((copy = new gum::DiGraph(graph)));
    CHECK_EQ(graph, *copy);
    delete (copy);

    GUM_CHECK_ASSERT_THROWS_NOTHING(gum::DiGraph copy2 = graph);
    GUM_CHECK_ASSERT_THROWS_NOTHING(gum::DiGraph copy3(graph));
  }

  GUM_TEST(CopyOperator) {
    gum::DiGraph graph = buildGraph();

    gum::DiGraph g2 = buildGraph();
    g2.addNode();

    gum::DiGraph g3;

    g2 = g3 = graph;

    CHECK_EQ(g2, graph);
    CHECK_EQ(g3, graph);

    g2.clear();
    g3.clearArcs();

    CHECK_NE(g2, graph);
    CHECK_NE(g3, graph);
  }

  GUM_TEST(EmptyNodes) {
    gum::DiGraph graph;

    CHECK(graph.empty());
    graph = buildGraph();
    CHECK(!graph.empty());
  }

  GUM_TEST(EmptyArcs) {
    gum::DiGraph graph;
    CHECK(graph.emptyArcs());
    graph = buildGraph();
    CHECK(!graph.emptyArcs());
  }

  GUM_TEST(ClearNodes) {
    gum::DiGraph graph = buildGraph();
    CHECK(!graph.empty());
    GUM_CHECK_ASSERT_THROWS_NOTHING(graph.clear());
    CHECK((graph.empty() && graph.emptyArcs()));
  }

  GUM_TEST(ClearArcs) {
    gum::DiGraph graph = buildGraph();
    CHECK(!graph.emptyArcs());
    GUM_CHECK_ASSERT_THROWS_NOTHING(graph.clearArcs());
    CHECK(graph.emptyArcs());
    CHECK(!graph.empty());
  }

  GUM_TEST(AddDelNodes_2) {
    gum::DiGraph graph = buildGraph();

    CHECK(graph.exists(id1));
    CHECK(graph.exists(id2));
    CHECK(graph.exists(id3));
    CHECK(graph.exists(id4));
    CHECK(graph.exists(id5));
    CHECK(!graph.exists(id5 + id4 + id3 + id2 + id1));

    CHECK(graph.existsArc(id3, id5));
    CHECK(!graph.existsArc(id5, id3));
    CHECK(!graph.existsArc(id1, id1));

    gum::Size nodeCount = graph.size();
    gum::Size arcCount  = graph.sizeArcs();

    GUM_CHECK_ASSERT_THROWS_NOTHING(graph.eraseNode(id2));

    CHECK_EQ(nodeCount, graph.size() + 1);
    CHECK_EQ(arcCount, graph.sizeArcs() + 2);

    CHECK(!graph.exists(id2));
    CHECK(!graph.existsArc(id2, id4));
    CHECK(!graph.existsArc(id5, id2));
  }

  GUM_TEST(RemoveNodes_1) {
    gum::DiGraph graph = buildGraph();

    gum::Size nodeCount = graph.size();
    gum::Size arcCount  = graph.sizeArcs();

    CHECK_EQ(nodeCount, static_cast< gum::Size >(5));
    CHECK_EQ(arcCount, static_cast< gum::Size >(6));

    for (int i = 0; i < 10; i++) {
      GUM_CHECK_ASSERT_THROWS_NOTHING(graph.eraseNode(id5));
    }

    CHECK_EQ(nodeCount, graph.size() + 1);

    CHECK_EQ(arcCount, graph.sizeArcs() + 3);

    CHECK(!graph.existsArc(id3, id5));
    CHECK(!graph.existsArc(id4, id5));
    CHECK(!graph.existsArc(id5, id2));
  }

  GUM_TEST(AddDelArcs_2) {
    gum::DiGraph graph = buildGraph();

    CHECK(graph.existsArc(id1, id4));
    CHECK(graph.existsArc(id4, id5));
    CHECK(graph.existsArc(id5, id2));

    gum::Size nodeCount = graph.size();
    gum::Size arcCount  = graph.sizeArcs();

    GUM_CHECK_ASSERT_THROWS_NOTHING(graph.eraseArc(gum::Arc(id5, id2)));

    CHECK_EQ(nodeCount, graph.size());
    CHECK_EQ(arcCount, graph.sizeArcs() + 1);

    CHECK(!graph.existsArc(id5, id2));
  }

  GUM_TEST(GetNodes) {
    gum::DiGraph graph = buildGraph();

    gum::NodeSet nodelist = graph.asNodeSet();
    CHECK_EQ(nodelist.size(), graph.size());
    gum::Size nodeCount = graph.size();

    for (const auto node: nodelist)
      graph.eraseNode(node);

    CHECK(graph.empty());

    CHECK_EQ(nodeCount, nodelist.size());
  }

  GUM_TEST(GetArcs) {
    gum::DiGraph graph = buildGraph();

    gum::ArcSet arclist = graph.arcs();
    CHECK_EQ(arclist.size(), graph.sizeArcs());
    gum::Size arcCount = graph.sizeArcs();

    for (const auto& arc: arclist)
      graph.eraseArc(arc);

    CHECK(graph.emptyArcs());

    CHECK_EQ(arcCount, arclist.size());
  }

  GUM_TEST(NodeListMapNodes) {
    gum::DiGraph graph = buildGraph();

    gum::List< gum::Size > list = graph.listMapNodes(&simpleDoubleFunction);
    CHECK_EQ(list.size(), graph.size());

    gum::Size s = 0;

    for (gum::List< gum::Size >::iterator iter = list.begin(); iter != list.end(); ++iter) {
      s += *iter;
    }

    CHECK_EQ(s, (gum::Size)(2 * (id1 + id2 + id3 + id4 + id5)));
  }

  GUM_TEST(TwistedNodeListMapNodes) {
    gum::DiGraph graph = buildGraph();

    gum::List< gum::Size > list;
    CHECK_THROWS(list = graph.listMapNodes(&twistedMapFunction));

    CHECK_EQ(list.size(), static_cast< gum::Size >(0));
  }

  GUM_TEST(HashMapNodes) {
    gum::DiGraph graph = buildGraph();

    gum::NodeProperty< gum::Size > hashmap = graph.nodesPropertyFromFunction(&simpleDoubleFunction);
    CHECK_EQ(hashmap.size(), graph.size());

    gum::Size sk = 0;
    gum::Size sv = 0;

    for (const auto& elt: hashmap) {
      sk += elt.first;
      sv += elt.second;
    }

    CHECK_EQ(sk * 2, sv);
  }

  GUM_TEST(TwistedHashMapNodes) {
    gum::DiGraph graph = buildGraph();

    gum::NodeProperty< gum::Size > hashmap;
    CHECK_THROWS(hashmap = graph.nodesPropertyFromFunction(&twistedMapFunction));

    CHECK_EQ(hashmap.size(), static_cast< gum::Size >(0));
  }

  GUM_TEST(ListMapArcs) {
    gum::DiGraph graph = buildGraph();

    gum::List< gum::Size > list = graph.listMapArcs(&simpleArcMapFunction);
    CHECK_EQ(list.size(), graph.sizeArcs());

    gum::Size s = 0;

    for (gum::List< gum::Size >::iterator iter = list.begin(); iter != list.end(); ++iter) {
      s += *iter;
    }

    CHECK_EQ(s, (gum::Size)(0 + 0 + 2 + 3 + 1 + 4 + 2 + 3 + 4 + 4 + 3 + 1));
  }

  GUM_TEST(HashMapArcs) {
    gum::DiGraph graph = buildGraph();

    gum::ArcProperty< gum::Size > hashmap = graph.arcsProperty(&simpleArcMapFunction);
    CHECK_EQ(hashmap.size(), graph.sizeArcs());

    gum::Size sk = 0;
    gum::Size sv = 0;

    for (const auto& elt: hashmap) {
      sv += elt.second;
      sk += elt.first.head() + elt.first.tail();
    }

    CHECK_EQ(sk, sv);
  }

  GUM_TEST(NodeId) {
    gum::DiGraph graph = buildGraph();

    gum::NodeId id  = graph.nextNodeId();
    gum::NodeId id2 = graph.addNode();
    CHECK_EQ(id, id2);
  }

  GUM_TEST(DirectedPaths) {
    try {
      gum::DiGraph graph = buildGraph();

      auto path_opt = graph.directedPath(0, 1);
      CHECK(path_opt.has_value());
      const auto& path = *path_opt;
      CHECK_EQ(path.size(), 4U);
      CHECK_EQ(path[0], 0U);
      CHECK_EQ(path[1], 3U);
      CHECK_EQ(path[2], 4U);
      CHECK_EQ(path[3], 1U);

      CHECK_EQ(graph.hasDirectedPath(0, 1), true);
      CHECK_EQ(graph.hasDirectedPath(0, 0), false);
      CHECK_EQ(graph.hasDirectedPath(0, 4), true);
      CHECK_EQ(graph.hasDirectedPath(1, 1), true);

      CHECK_FALSE(graph.directedPath(1, 2).has_value());

      auto path2_opt = graph.directedUnorientedPath(1, 2);
      CHECK(path2_opt.has_value());
      const auto& path2 = *path2_opt;
      CHECK_EQ(path2.size(), 3U);
      CHECK_EQ(path2[0], 1U);
      CHECK_EQ(path2[1], 4U);
      CHECK_EQ(path2[2], 2U);
    } catch (gum::Exception& e) { GUM_SHOWERROR(e) }
  }

  GUM_TEST(AncestorsDescendants) {
    // DAG: 0→1, 0→2, 1→3, 2→3, 3→4
    gum::DiGraph g;
    g.addNodes(5);
    g.addArc(0, 1);
    g.addArc(0, 2);
    g.addArc(1, 3);
    g.addArc(2, 3);
    g.addArc(3, 4);

    // ancestors
    CHECK(g.ancestors(0).empty());

    gum::NodeSet anc3 = g.ancestors(3);
    CHECK_EQ(anc3.size(), 3U);
    CHECK(anc3.contains(0));
    CHECK(anc3.contains(1));
    CHECK(anc3.contains(2));

    gum::NodeSet anc4 = g.ancestors(4);
    CHECK_EQ(anc4.size(), 4U);
    CHECK(anc4.contains(0));
    CHECK(anc4.contains(1));
    CHECK(anc4.contains(2));
    CHECK(anc4.contains(3));
    CHECK(!anc4.contains(4));

    // descendants
    CHECK(g.descendants(4).empty());

    gum::NodeSet desc0 = g.descendants(0);
    CHECK_EQ(desc0.size(), 4U);
    CHECK(desc0.contains(1));
    CHECK(desc0.contains(2));
    CHECK(desc0.contains(3));
    CHECK(desc0.contains(4));
    CHECK(!desc0.contains(0));

    gum::NodeSet desc1 = g.descendants(1);
    CHECK_EQ(desc1.size(), 2U);
    CHECK(desc1.contains(3));
    CHECK(desc1.contains(4));

    // family = {self} ∪ parents(self)
    gum::NodeSet fam0 = g.family(0);
    CHECK_EQ(fam0.size(), 1U);
    CHECK(fam0.contains(0));

    gum::NodeSet fam3 = g.family(3);
    CHECK_EQ(fam3.size(), 3U);
    CHECK(fam3.contains(1));
    CHECK(fam3.contains(2));
    CHECK(fam3.contains(3));

    // family of a NodeSet = union of individual families
    gum::NodeSet ids{1, 3};
    gum::NodeSet fam13 = g.family(ids);
    CHECK_EQ(fam13.size(), 4U);   // {0,1} ∪ {1,2,3}
    CHECK(fam13.contains(0));
    CHECK(fam13.contains(1));
    CHECK(fam13.contains(2));
    CHECK(fam13.contains(3));
  }

  GUM_TEST(ConnectedComponents) {
    // 0→1→2 and 3→4: two weakly connected components; 5: isolated
    gum::DiGraph g;
    g.addNodes(6);
    g.addArc(0, 1);
    g.addArc(1, 2);
    g.addArc(3, 4);

    auto cc = g.connectedComponents();
    CHECK_EQ(cc.size(), 6U);

    CHECK_EQ(cc[0], cc[1]);
    CHECK_EQ(cc[1], cc[2]);
    CHECK_NE(cc[0], cc[3]);
    CHECK_EQ(cc[3], cc[4]);
    CHECK_NE(cc[5], cc[0]);
    CHECK_NE(cc[5], cc[3]);

    // a single-node graph has one component
    gum::DiGraph g2;
    g2.addNode();
    auto cc2 = g2.connectedComponents();
    CHECK_EQ(cc2.size(), 1U);
  }

  GUM_TEST(TopologicalOrder) {
    // 0 -> 1 -> 3
    //  \-> 2 -> 3 -> 4
    gum::DiGraph g;
    g.addNodes(5);
    g.addArc(0, 1);
    g.addArc(0, 2);
    g.addArc(1, 3);
    g.addArc(2, 3);
    g.addArc(3, 4);

    auto order = g.topologicalOrder();
    CHECK_EQ(order.size(), 5U);

    // each node must appear exactly once
    for (gum::NodeId n = 0; n < 5; ++n)
      CHECK(order.exists(n));

    // every arc must go from an earlier to a later position
    for (const auto& arc: g.arcs())
      CHECK_LT(order.pos(arc.tail()), order.pos(arc.head()));

    // empty graph returns empty sequence
    gum::DiGraph empty;
    CHECK_EQ(empty.topologicalOrder().size(), 0U);

    // graph with a cycle must throw
    gum::DiGraph cyclic;
    cyclic.addNodes(3);
    cyclic.addArc(0, 1);
    cyclic.addArc(1, 2);
    cyclic.addArc(2, 0);
    CHECK_THROWS_AS(cyclic.topologicalOrder(), gum::InvalidDirectedCycle);

    // a cycle separated from the nodes without parent (0->1 and 2->3->2): it must throw too
    gum::DiGraph separated;
    separated.addNodes(4);
    separated.addArc(0, 1);
    separated.addArc(2, 3);
    separated.addArc(3, 2);
    CHECK_THROWS_AS(separated.topologicalOrder(), gum::InvalidDirectedCycle);
  }

  GUM_TEST(ToDotWithNames) {
    gum::DiGraph g;
    g.addNodes(3);
    g.setName(0, "alpha");
    g.setName(2, "gamma\"slash\\");   // names with chars to escape
    g.addArc(0, 1);
    g.addArc(1, 2);

    std::string dot = g.toDot();

    // named nodes get label attribute
    CHECK(dot.find("0 [label=\"(0) alpha\"]") != std::string::npos);
    CHECK(dot.find("2 [label=\"(2) gamma\\\"slash\\\\\"]") != std::string::npos);

    // unnamed node: just id, no label
    CHECK(dot.find("1;") != std::string::npos);
    CHECK(dot.find("1 [label=") == std::string::npos);

    // arcs use raw ids
    CHECK(dot.find("0 -> 1") != std::string::npos);
    CHECK(dot.find("1 -> 2") != std::string::npos);
  }

  GUM_TEST(AncestorsAndDescendantsByName) {
    gum::DiGraph g;
    g.addNodes(3);
    g.addArc(0, 1);
    g.addArc(1, 2);
    CHECK_THROWS_AS(g.ancestors("gamma"), const gum::NotFound&);   // no name at all
    g.setName(0, "alpha");
    g.setName(2, "gamma");
    CHECK_EQ(g.ancestors("gamma"), g.ancestors(2));
    CHECK_EQ(g.descendants("alpha"), g.descendants(0));
    CHECK_THROWS_AS(g.ancestors("1"), const gum::NotFound&);   // not a name
    CHECK_THROWS_AS(g.descendants("beta"), const gum::NotFound&);
    CHECK_EQ(g.checkedIdFromName("gamma"), gum::NodeId(2));
    CHECK_THROWS_AS(g.checkedIdFromName("beta"), const gum::NotFound&);
  }
}   // namespace gum_tests
