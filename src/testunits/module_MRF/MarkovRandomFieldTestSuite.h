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
#include <string>
#include <vector>

#include <agrum/base/graphs/parts/listeners/undiGraphListener.h>
#include <agrum/base/multidim/tensor.h>
#include <agrum/base/variables/discretizedVariable.h>
#include <agrum/base/variables/labelizedVariable.h>
#include <agrum/base/variables/rangeVariable.h>
#include <agrum/MRF/MarkovRandomField.h>

#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

// The graph used for the tests:
//          1   2_
//         / \ / /
//        3   4 /
//         \ / /
//          5_/
//

namespace gum_tests {
  struct MarkovRandomFieldTestSuite {
    protected:
    static void _fill(gum::MarkovRandomField< double >& mn) {
      for (const auto i: {11, 21, 31, 41}) {
        mn.add(std::to_string(i), 3);
      }
      mn.add(std::to_string(51), 7);
      mn.addFactor({"11", "31"}).fillWith({0.0, 0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8});
      mn.addFactor({"11", "41"}).fillWith({0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8, 0.9, 1.0});
      mn.addFactor({"31", "51"}).fillWith(0.97);
      mn.addFactor({"21", "41", "51"}).fillWith(0.03);
    }

    class StructureCounter: public gum::UndiGraphListener {
      public:
      int nodesAdded = 0, nodesDeleted = 0, edgesAdded = 0, edgesDeleted = 0;

      explicit StructureCounter(const gum::UndiGraph* g) : gum::UndiGraphListener(g) {}

      void whenNodeAdded(const void*, gum::NodeId) override { nodesAdded++; }

      void whenNodeDeleted(const void*, gum::NodeId) override { nodesDeleted++; }

      void whenEdgeAdded(const void*, gum::NodeId, gum::NodeId) override { edgesAdded++; }

      void whenEdgeDeleted(const void*, gum::NodeId, gum::NodeId) override { edgesDeleted++; }
    };

    public:
  };

  GUM_TEST(SimpleConstructor) {
    GUM_CHECK_ASSERT_THROWS_NOTHING({
      gum::MarkovRandomField< double > mn;
      GUM_UNUSED(mn);
    });
  }

  GUM_TEST(Constructor) {
    gum::MarkovRandomField< double > mn;
    _fill(mn);

    CHECK_EQ(mn.size(), static_cast< gum::Idx >(5));
    CHECK_EQ(mn.sizeEdges(), static_cast< gum::Idx >(6));
    CHECK_EQ(mn.dim(), (gum::Idx)(3 * 3 + 3 * 3 + 3 * 7 + 3 * 3 * 7));
    CHECK_EQ(mn.toString(), "MRF{nodes: 5, edges: 6, domainSize: 567, dim: 102}");
    CHECK_EQ(mn.neighbours("41"), gum::NodeSet({0, 1, 4}));
    CHECK_EQ(mn.neighbours(3), gum::NodeSet({0, 1, 4}));

    CHECK_EQ(mn.variable(1).name(), "21");
    CHECK_EQ(mn.nodeId(mn.variable(2)), gum::NodeId(2));
    CHECK_EQ(mn.idFromName("31"), gum::NodeId(2));
    CHECK_EQ(mn.variableFromName("41").name(), "41");

    CHECK_EQ(mn.maxVarDomainSize(), static_cast< gum::Size >(7));
    CHECK_EQ(mn.minParam(), 0.0);
    CHECK_EQ(mn.minNonZeroParam(), 0.03);
    CHECK_EQ(mn.maxParam(), 1.0);
    CHECK_EQ(mn.maxNonOneParam(), 0.97);
  }

  GUM_TEST(CopyConstructor) {
    gum::MarkovRandomField< double > mn;
    _fill(mn);
    gum::MarkovRandomField< double > mn2(mn);
    CHECK_EQ(mn2.toString(), "MRF{nodes: 5, edges: 6, domainSize: 567, dim: 102}");

    GUM_CHECK_ASSERT_THROWS_NOTHING({
      for (const auto n: mn.nodes()) {
        CHECK_EQ(mn.variable(n).name(), mn2.variable(n).name());
        CHECK_EQ(mn.neighbours(n), mn2.neighbours(n));
      }
    });
  }

  GUM_TEST(CopyOperator) {
    gum::MarkovRandomField< double > mn;
    gum::MarkovRandomField< double > mn2;
    _fill(mn);
    mn2 = mn;
    CHECK_EQ(mn2.toString(), "MRF{nodes: 5, edges: 6, domainSize: 567, dim: 102}");
    for (const auto n: mn.nodes()) {
      CHECK_EQ(mn.variable(n).name(), mn2.variable(n).name());
      CHECK_EQ(mn.neighbours(n), mn2.neighbours(n));
    }
  }

  GUM_TEST(EqualityOperators) {
    gum::MarkovRandomField< double > mn1;
    _fill(mn1);
    gum::MarkovRandomField< double > mn2;
    CHECK_NE(mn1, mn2);
    _fill(mn2);
    CHECK_EQ(mn1, mn2);
    mn2.generateFactors();
    CHECK_NE(mn1, mn2);
  }

  GUM_TEST(OrderInsertion) {
    gum::MarkovRandomField< double > mn;
    mn.add("V0", 2);
    mn.add("V1", 2);
    mn.add("V2", 2);
    mn.add("V3", 2);

    // V0 should be the first
    mn.addFactor({"V0", "V1"});
    CHECK_EQ(mn.factor({"V0", "V1"}).variable(0).name(), "V0");
    CHECK_EQ(mn.factor({"V1", "V0"}).variable(0).name(), "V0");

    // V2 should be the first
    mn.addFactor({"V2", "V1"});
    CHECK_EQ(mn.factor({"V2", "V1"}).variable(0).name(), "V2");
    CHECK_EQ(mn.factor({"V1", "V2"}).variable(0).name(), "V2");

    // 2 should be the first
    gum::NodeSet s1{2, 3};
    mn.addFactor(s1);
    CHECK_EQ(mn.factor(s1).variable(0).name(), mn.variable(2).name());

    // 1 should be the first
    gum::NodeSet s2{3, 1};
    mn.addFactor(s2);
    CHECK_EQ(mn.factor(s2).variable(0).name(), mn.variable(1).name());
  }

  GUM_TEST(InsertionFromTensor) {
    gum::MarkovRandomField< double > mn;
    _fill(mn);
    CHECK_THROWS_AS(mn.addFactor(gum::Tensor< double >()),
                    const gum::InvalidArgument&);   // no empty factor
    CHECK_THROWS_AS(mn.addFactor({"11", "31"}),
                    const gum::InvalidArgument&);   // already exists

    {
      gum::MarkovRandomField< double > mn1;
      _fill(mn1);
      gum::Tensor< double > pot;
      pot.add(mn1.variable("11"));
      pot.add(mn1.variable("21"));
      pot.randomDistribution();
      GUM_CHECK_ASSERT_THROWS_NOTHING(mn1.addFactor(pot));
      CHECK_EQ(pot.toString(), mn1.factor({"11", "21"}).toString());
    }
    {
      gum::MarkovRandomField< double > mn1;
      _fill(mn1);
      gum::Tensor< double > pot;
      pot.add(mn1.variable("21"));
      pot.add(mn1.variable("11"));
      pot.randomDistribution();
      GUM_CHECK_ASSERT_THROWS_NOTHING(mn1.addFactor(pot));

      // should be equal because no sorting by order of the vars in pot.
      CHECK_EQ(pot.toString(), mn1.factor({"11", "21"}).toString());

      // but the data should be the same
      gum::Instantiation I(pot);
      const auto&        factor = mn1.factor({"21", "11"});
      for (I.setFirst(); !I.end(); I.inc()) {
        CHECK((pot.get(I)) == doctest::Approx(factor.get(I)).epsilon(1e-10));
      }
    }
  }

  GUM_TEST(Iterations) {
    gum::MarkovRandomField< double > mn;
    _fill(mn);
    gum::Size cpt = static_cast< gum::Size >(0);

    for (const auto node: mn.nodes()) {
      GUM_UNUSED(node);
      cpt++;
    }

    CHECK_EQ(cpt, mn.size());

    cpt = static_cast< gum::Size >(0);

    for (const auto& edg: mn.edges()) {
      GUM_UNUSED(edg);
      cpt++;
    }

    CHECK_EQ(cpt, mn.sizeEdges());
  }

  GUM_TEST(EraseFactor) {
    gum::MarkovRandomField< double > mn;
    _fill(mn);
    CHECK_THROWS_AS(mn.eraseFactor({12, 14}), const gum::InvalidArgument&);
    GUM_CHECK_ASSERT_THROWS_NOTHING(mn.eraseFactor({2, 4}));

    CHECK_EQ(mn.size(), static_cast< gum::Idx >(5));
    CHECK_EQ(mn.sizeEdges(), static_cast< gum::Idx >(5));
    CHECK_EQ(mn.dim(), (gum::Idx)(3 * 3 + 3 * 3 + 3 * 3 * 7));
    CHECK_EQ(mn.toString(), "MRF{nodes: 5, edges: 5, domainSize: 567, dim: 81}");
  }

  GUM_TEST(EraseFactorWithNames) {
    gum::MarkovRandomField< double > mn;
    _fill(mn);
    CHECK_THROWS_AS(mn.eraseFactor({"31", "21"}), const gum::InvalidArgument&);
    GUM_CHECK_ASSERT_THROWS_NOTHING(mn.eraseFactor({"31", "51"}));

    CHECK_EQ(mn.size(), static_cast< gum::Idx >(5));
    CHECK_EQ(mn.sizeEdges(), static_cast< gum::Idx >(5));
    CHECK_EQ(mn.dim(), (gum::Idx)(3 * 3 + 3 * 3 + 3 * 3 * 7));
    CHECK_EQ(mn.toString(), "MRF{nodes: 5, edges: 5, domainSize: 567, dim: 81}");
  }

  GUM_TEST(Erase) {
    gum::MarkovRandomField< double > mn;
    _fill(mn);
    CHECK_THROWS_AS(mn.erase(36), const gum::InvalidArgument&);
    GUM_CHECK_ASSERT_THROWS_NOTHING(mn.erase(3));

    CHECK_EQ(mn.size(), static_cast< gum::Idx >(4));
    CHECK_EQ(mn.sizeEdges(), static_cast< gum::Idx >(3));
    CHECK_EQ(mn.dim(), (gum::Idx)(3 * 3 + 3 * 7 + 3 * 7));
    CHECK_EQ(mn.toString(), "MRF{nodes: 4, edges: 3, domainSize: 189, dim: 51}");
  }

  GUM_TEST(EraseWithNames) {
    gum::MarkovRandomField< double > mn;
    _fill(mn);
    CHECK_THROWS_AS(mn.erase("36"), const gum::NotFound&);
    GUM_CHECK_ASSERT_THROWS_NOTHING(mn.erase("41"));

    CHECK_EQ(mn.size(), static_cast< gum::Idx >(4));
    CHECK_EQ(mn.sizeEdges(), static_cast< gum::Idx >(3));
    CHECK_EQ(mn.dim(), (gum::Idx)(3 * 3 + 3 * 7 + 3 * 7));
    CHECK_EQ(mn.toString(), "MRF{nodes: 4, edges: 3, domainSize: 189, dim: 51}");
  }

  GUM_TEST(ToDot) {
    gum::MarkovRandomField< double > mn
        = gum::MarkovRandomField< double >::fastPrototype("A--B--C;B--D;C--E;D--E--F");
    const auto s1 = mn.toDot();
    const auto s2 = mn.toDotAsFactorGraph();
    GUM_UNUSED(s1);
    GUM_UNUSED(s2);
  }

  GUM_TEST(FromBN) {
    auto bn = gum::BayesNet< double >::fastPrototype("A->B->C<-D;C<-E->F<-G;F<-A");
    auto mn = gum::MarkovRandomField< double >::fromBN(bn);

    gum::Tensor< double > pbn;
    pbn.fill(1);
    for (gum::NodeId nod: bn.nodes()) {
      CHECK_EQ(bn.variable(nod).toString(), mn.variable(nod).toString());

      pbn *= bn.cpt(nod);
    }

    gum::Tensor< double > pmn;
    pmn.fill(1);
    for (const auto& key: mn.factors()) {
      CHECK_EQ(mn.factor(key.first), *key.second);
      pmn *= *key.second;
    }
    pmn.normalize();

    gum::NodeSet s;
    s.clear();
    s << 0 << 4 << 5 << 6;
    GUM_CHECK_ASSERT_THROWS_NOTHING(mn.factor(s));
    s.clear();
    s << 4 << 0 << 6 << 5;
    GUM_CHECK_ASSERT_THROWS_NOTHING(mn.factor(s));

    gum::Tensor< double > ppmn(pbn);
    ppmn.fillWith(pmn);   // copy of pmn using pbn's variables
    auto diff = (pbn - ppmn).new_abs();
    CHECK_EQ(pbn.domainSize(), diff.domainSize());
    CHECK_LT(diff.max(), 1e-10);

    CHECK_EQ(mn.internalGraph(), bn.moralGraph());
  }

  GUM_TEST(ExistsEdge) {
    auto mn = gum::MarkovRandomField< double >::fastPrototype("A--B--C;C--D;E--F--G");

    CHECK(mn.existsEdge(0, 1));
    CHECK(mn.existsEdge("A", "B"));
    CHECK(mn.existsEdge(1, 0));
    CHECK(mn.existsEdge("B", "A"));
    CHECK(mn.existsEdge(0, 2));
    CHECK(mn.existsEdge("A", "C"));
    CHECK(!mn.existsEdge(3, 7));
    CHECK(!mn.existsEdge("C", "G"));
  }

  GUM_TEST(MinimalCondSet) {
    auto mn = gum::MarkovRandomField< double >::fastPrototype("A--B--C;C--D;E--F--G;B--E");

    CHECK_EQ(mn.minimalCondSet(0, {1, 2, 3, 4, 5, 6}), gum::NodeSet({1, 2}));
    CHECK_EQ(mn.minimalCondSet({0, 6}, {1, 2, 3, 4, 5}), gum::NodeSet({1, 2, 4, 5}));
    CHECK_EQ(mn.minimalCondSet(3, {0, 4, 5, 6}), gum::NodeSet({0, 4}));
  }

  GUM_TEST(Independence) {
    auto mn = gum::MarkovRandomField< double >::fastPrototype("A--B--C;C--D;E--F--G;B--E;D--G;X");
    CHECK(mn.isIndependent("D", "X", {}));
    CHECK(!mn.isIndependent("D", "A", {"C"}));
    CHECK(mn.isIndependent("D", "A", {"C", "G"}));
    CHECK(!mn.isIndependent("G", "A", {"C", "F"}));
    CHECK(mn.isIndependent("G", "A", {"D", "E"}));
  }

  GUM_TEST(FastPrototypeVarType) {
    auto mn = gum::MarkovRandomField< float >::fastPrototype(
        "a{1|4|6}--b{1|-4|6};c{1|toto|6}--d{1.0|-4.0|6.0};e{1|-4|6.0}--f{1.0|-4.0|+6.0}");
    CHECK_EQ(mn.variable("a").varType(), gum::VarType::INTEGER);
    CHECK_EQ(mn.variable("b").varType(), gum::VarType::INTEGER);
    CHECK_EQ(mn.variable("c").varType(), gum::VarType::LABELIZED);
    CHECK_EQ(mn.variable("d").varType(), gum::VarType::NUMERICAL);
    CHECK_EQ(mn.variable("e").varType(), gum::VarType::NUMERICAL);
    CHECK_EQ(mn.variable("f").varType(), gum::VarType::NUMERICAL);
  }

  GUM_TEST(FastPrototypeLineBreaksAndBlankChains) {
    // a line break separates two factors (it used to glue B and C), a blank chain is ignored (it
    // created a variable with an empty name)
    for (const std::string_view desc: {"A--B\nC--D", "A--B\r\nC--D", "A--B; ;C--D"}) {
      const auto mn = gum::MarkovRandomField< double >::fastPrototype(desc);
      CHECK_EQ(mn.size(), static_cast< gum::Size >(4));
      GUM_CHECK_ASSERT_THROWS_NOTHING(mn.factor({"A", "B"}));
      GUM_CHECK_ASSERT_THROWS_NOTHING(mn.factor({"C", "D"}));
    }
  }

  GUM_TEST(FastPrototypeQuotedNames) {
    // the fast description of an MRF is read back by fastPrototype
    {
      const auto mrf  = gum::MarkovRandomField< double >::fastPrototype("'a--b'--C[3]--D;E");
      const auto copy = gum::MarkovRandomField< double >::fastPrototype(mrf.toFast());
      CHECK_EQ(copy.toFast(), mrf.toFast());
      CHECK_EQ(copy.size(), mrf.size());
      GUM_CHECK_ASSERT_THROWS_NOTHING(copy.factor({"a--b", "C", "D"}));
    }

    const auto mn = gum::MarkovRandomField< double >::fastPrototype("'a--b'--C;'x\ny'--C");
    CHECK_EQ(mn.size(), static_cast< gum::Size >(3));
    GUM_CHECK_ASSERT_THROWS_NOTHING(mn.factor({"a--b", "C"}));
    GUM_CHECK_ASSERT_THROWS_NOTHING(mn.factor({"x\ny", "C"}));
    // a single dash is part of a name (legacy), an arc is refused unless the name is quoted
    CHECK(gum::MarkovRandomField< double >::fastPrototype("A-B--C").exists("A-B"));
    CHECK_THROWS_AS(gum::MarkovRandomField< double >::fastPrototype("A->B--C"),
                    const gum::InvalidArgument&);
    CHECK(gum::MarkovRandomField< double >::fastPrototype("'A->B'--C").exists("A->B"));
  }

  GUM_TEST(MonoClique) {
    auto mn2 = gum::MarkovRandomField< float >::fastPrototype("A--B");
    GUM_CHECK_ASSERT_THROWS_NOTHING(mn2.factor({"A", "B"}));
  }

  GUM_TEST(ShortCutAddFastVar) {
    gum::MarkovRandomField< double > mn;

    gum::NodeId i1, i2, i3;
    i1 = i2 = i3 = 0;

    CHECK_NOTHROW(i1 = mn.add("A", 2));
    CHECK_NOTHROW(i2 = mn.add("B", 3));
    CHECK_EQ(i1, gum::NodeId(0));
    CHECK_EQ(i2, gum::NodeId(1));

    CHECK_THROWS_AS(i3 = mn.add("A", 5), const gum::DuplicateLabel&);
    // the variable "C",1 can be created but the BN does not allow to add such a variable
    CHECK_THROWS_AS(i3 = mn.add("C", 1), const gum::OperationNotAllowed&);
    GUM_UNUSED(i3);

    CHECK_NOTHROW(mn.add("X{top|middle|bottom}"));
    CHECK_EQ(mn.variable("X").toString(), "X:Labelized({top|middle|bottom})");

    // a mono-label with default 4 is impossible
    CHECK_THROWS_AS(mn.add("Y[1,1]", 4), const gum::ArgumentError&);

    // a mono-label with default 1 is possible but can not be integrated in the model
    CHECK_THROWS_AS(mn.add("Y[1,1]", 1), const gum::OperationNotAllowed&);
  }

  GUM_TEST(OneStateVariableIsRefused) {
    gum::MarkovRandomField< double > mn;
    const gum::LabelizedVariable     one("A", "", 1);
    CHECK_THROWS_AS(mn.add(one), const gum::OperationNotAllowed&);
    CHECK_THROWS_AS(mn.add(one, gum::NodeId(3)), const gum::OperationNotAllowed&);
    CHECK_EQ(mn.size(), gum::Size(0));
  }

  GUM_TEST(NamedGraph) {
    auto mrf = gum::MarkovRandomField< double >::fastPrototype("A--B--C;D--E");

    // graph() returns a named copy: nameFromId/idFromName work
    auto g = mrf.graph();
    for (auto id: g.nodes()) {
      CHECK(g.hasName(id));
      CHECK_EQ(g.nameFromId(id), mrf.variable(id).name());
      CHECK(g.idFromName(mrf.variable(id).name()).has_value());
      CHECK_EQ(g.idFromName(mrf.variable(id).name()).value(), id);
    }

    // internalGraph() returns an unnamed const reference: no names attached
    const auto& ig = mrf.internalGraph();
    for (auto id: ig.nodes()) {
      CHECK_FALSE(ig.hasName(id));
      CHECK_EQ(ig.nameFromId(id), std::to_string(id));
      CHECK_FALSE(ig.idFromName(mrf.variable(id).name()).has_value());
    }
  }

  GUM_TEST(ConnectedComponents) {
    // A--B connected, C--D connected, E isolated: 3 components
    auto mrf = gum::MarkovRandomField< double >::fastPrototype("A--B;C--D;E");
    auto cc  = mrf.connectedComponents();
    CHECK_EQ(cc.size(), gum::Size(5));
    CHECK_EQ(cc[mrf.idFromName("A")], cc[mrf.idFromName("B")]);
    CHECK_EQ(cc[mrf.idFromName("C")], cc[mrf.idFromName("D")]);
    CHECK_NE(cc[mrf.idFromName("A")], cc[mrf.idFromName("C")]);
    CHECK_NE(cc[mrf.idFromName("A")], cc[mrf.idFromName("E")]);
    gum::NodeSet roots;
    for (const auto& [node, root]: cc)
      roots.insert(root);
    CHECK_EQ(roots.size(), gum::Size(3));

    // Fully connected: 1 component
    auto         mrf2 = gum::MarkovRandomField< double >::fastPrototype("A--B--C--D--E");
    auto         cc2  = mrf2.connectedComponents();
    gum::NodeSet roots2;
    for (const auto& [node, root]: cc2)
      roots2.insert(root);
    CHECK_EQ(roots2.size(), gum::Size(1));
  }

  GUM_TEST(StructureListener) {
    gum::MarkovRandomField< double > mn;
    StructureCounter                 counter(&mn.internalGraph());

    // each edge is signaled once, even if adding a factor rebuilds the graph
    _fill(mn);
    CHECK_EQ(counter.nodesAdded, 5);
    CHECK_EQ(counter.edgesAdded, 6);
    CHECK_EQ(counter.edgesDeleted, 0);

    mn.eraseFactor({"31", "51"});
    CHECK_EQ(counter.edgesAdded, 6);
    CHECK_EQ(counter.edgesDeleted, 1);

    // 21-41 and 21-51 disappear with the node, 41-51 remains (sub-factor {41,51})
    mn.erase("21");
    CHECK_EQ(counter.nodesDeleted, 1);
    CHECK_EQ(counter.edgesAdded, 6);
    CHECK_EQ(counter.edgesDeleted, 3);
    CHECK(mn.existsEdge("41", "51"));
  }

  GUM_TEST(CopyOperatorKeepsTheEdges) {
    gum::MarkovRandomField< double > source;
    _fill(source);
    gum::MarkovRandomField< double > copy;
    StructureCounter                 counter(&copy.internalGraph());

    // the factors are copied without erasing then adding again the edges of the copied graph
    copy = source;
    CHECK_EQ(counter.edgesDeleted, 0);
    CHECK(copy.internalGraph() == source.internalGraph());
    CHECK_EQ(copy.factors().size(), source.factors().size());
  }

  GUM_TEST(ChangeVariableLabel) {
    auto mn = gum::MarkovRandomField< double >::fastPrototype("a{yes|no}--b{1|2|3}");

    // happy path: rename label on labelized variable
    auto id_a = mn.idFromName("a");
    GUM_CHECK_ASSERT_THROWS_NOTHING(mn.changeVariableLabel(id_a, "yes", "oui"));
    CHECK_EQ(mn.variable("a").label(0), "oui");
    CHECK_EQ(mn.variable("a").label(1), "no");

    // error path: non-labelized variable raises NotFound
    auto id_b = mn.idFromName("b");
    CHECK_THROWS_AS(mn.changeVariableLabel(id_b, "1", "one"), const gum::NotFound&);
  }

  GUM_TEST(MaxNonOneParamIgnoresFactorsOfOnes) {
    auto mrf = gum::MarkovRandomField< double >::fastPrototype("A--B;C--D");
    mrf.factor({"A", "B"}).fillWith({0.6, 0.1, 0.2, 0.3});
    mrf.factor({"C", "D"}).fillWith(1.0);
    CHECK_EQ(mrf.maxNonOneParam(), 0.6);

    mrf.factor({"A", "B"}).fillWith({1.0, 2.0, 3.0, 4.0});   // not normalized
    CHECK_EQ(mrf.maxNonOneParam(), 4.0);

    mrf.factor({"A", "B"}).fillWith(1.0);
    CHECK_EQ(mrf.maxNonOneParam(), 1.0);   // no parameter different from 1
  }
}   // namespace gum_tests
