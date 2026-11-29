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

#include <agrum/base/multidim/implementations/multiDimArray.h>
#include <agrum/base/multidim/instantiation.h>
#include <agrum/base/variables/discretizedVariable.h>
#include <agrum/base/variables/labelizedVariable.h>
#include <agrum/BN/BayesNet.h>

#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

namespace gum_tests {

  struct InstantiationTestSuite {
    gum::BayesNet< double >* bn;
    gum::NodeId              i1, i2, i3, i4, i5;

    public:
    InstantiationTestSuite() {
      bn = new gum::BayesNet< double >();

      gum::LabelizedVariable n1("1", "", 2), n2("2", "", 2), n3("3", "", 2);
      gum::LabelizedVariable n4("4", "", 2), n5("5", "", 2);

      i1 = bn->add(n1);
      i2 = bn->add(n2);
      i3 = bn->add(n3);
      i4 = bn->add(n4);
      i5 = bn->add(n5);

      bn->addArc(i1, i3);
      bn->addArc(i1, i4);
      bn->addArc(i3, i5);
      bn->addArc(i4, i5);
      bn->addArc(i2, i4);
      bn->addArc(i2, i5);

      fill(*bn);
    }

    ~InstantiationTestSuite() { delete bn; }

    // regression test for CRIT-17: operator== with exactly one side in overflow


    protected:
    // Builds a BN to test the inference
    void fill(gum::BayesNet< double >& bn) const {
      bn.cpt(i1).fillWith({0.5, 0.5});
      bn.cpt(i2).fillWith({0.3, 0.7});
      bn.cpt(i3).fillWith({0.1, 0.9, 0.9, 0.1});
      bn.cpt(i4).fillWith(   // clang-format off
                             {0.4, 0.6,
                              0.5, 0.5,
                              0.5, 0.5,
                              1.0, 0.0});                                   // clang-format on
      bn.cpt(i5).fillWith(   // clang-format off
                             {1.0,0.0,
                              0.0,1.0,
                              0.0,1.0,
                              0.0,1.0,
                              0.0,1.0,
                              0.0,1.0,
                              0.0,1.0,
                              0.0,1.0});   // clang-format on
    }
  };

  GUM_TEST(Creation) {
    gum::Instantiation i;
    CHECK_EQ(i.nbrDim(), static_cast< gum::Size >(0));
  }

  GUM_TEST(InsertSupprVariables) {
    gum::LabelizedVariable a("a", "first var", 2), b("b", "second var", 4), c("c", "third var", 5);
    gum::Instantiation     i;

    GUM_CHECK_ASSERT_THROWS_NOTHING(i << a << b << c);
    CHECK_THROWS_AS(i << a, const gum::DuplicateElement&);
    CHECK_EQ(i.nbrDim(), static_cast< gum::Size >(3));
    CHECK_EQ(i.domainSize(), (gum::Size)(2 * 4 * 5));

    CHECK(i.contains(a));

    CHECK_EQ(i.pos(b), static_cast< gum::Size >(1));
    CHECK_EQ(&(i.variable(1)), &b);

    i.chgVal(a, 1).chgVal(b, 2).chgVal(c, 4);
    CHECK_EQ(i.toString(), "<a:1|b:2|c:4>");

    GUM_CHECK_ASSERT_THROWS_NOTHING(i >> b);
    CHECK_THROWS_AS(i >> b, const gum::NotFound&);
    CHECK_EQ(i.nbrDim(), static_cast< gum::Size >(2));
    CHECK_EQ(i.domainSize(), (gum::Size)(2 * 5));

    CHECK_EQ(i.toString(), "<a:1|c:4>");

    CHECK(!i.contains(b));
  }

  GUM_TEST(Incrementations) {
    gum::LabelizedVariable a("a", "first var", 2), b("b", "second var", 4), c("c", "third var", 5);
    gum::Instantiation     i;
    i << a << b << c;
    gum::Instantiation j;
    j << c << b;
    gum::Size nb;

    for (nb = 0, i.setFirst(); !i.end(); ++i)
      nb++;

    CHECK_EQ(nb, i.domainSize());

    for (nb = 0, i.setFirstNotVar(b); !i.end(); i.incNotVar(b))
      nb++;

    CHECK_EQ(nb, (gum::Size)(2 * 5));

    for (nb = 0, i.setFirstVar(b); !i.end(); i.incVar(b))
      nb++;

    CHECK_EQ(nb, static_cast< gum::Size >(4));

    for (nb = 0, i.setFirstIn(j); !i.end(); i.incIn(j))
      nb++;

    CHECK_EQ(nb, (gum::Size)(4 * 5));

    for (nb = 0, i.setFirstOut(j); !i.end(); i.incOut(j))
      nb++;

    CHECK_EQ(nb, static_cast< gum::Size >(2));
  }

  GUM_TEST(Decrementations) {
    gum::LabelizedVariable a("a", "first var", 2), b("b", "second var", 4), c("c", "third var", 5);
    gum::Instantiation     i;
    i << a << b << c;
    gum::Instantiation j;
    j << c << b;
    gum::Size nb;

    for (nb = 0, i.setLast(); !i.rend(); --i)
      nb++;

    CHECK_EQ(nb, i.domainSize());

    for (nb = 0, i.setLastNotVar(b); !i.rend(); i.decNotVar(b))
      nb++;

    CHECK_EQ(nb, (gum::Size)(2 * 5));

    for (nb = 0, i.setLastVar(b); !i.rend(); i.decVar(b))
      nb++;

    CHECK_EQ(nb, static_cast< gum::Size >(4));

    for (nb = 0, i.setLastIn(j); !i.rend(); i.decIn(j))
      nb++;

    CHECK_EQ(nb, (gum::Size)(4 * 5));

    for (nb = 0, i.setLastOut(j); !i.rend(); i.decOut(j))
      nb++;

    CHECK_EQ(nb, static_cast< gum::Size >(2));
  }

  GUM_TEST(Reordering) {
    gum::LabelizedVariable a("a", "first var", 2), b("b", "second var", 4), c("c", "third var", 5);
    gum::Instantiation     i;
    i << a << b << c;
    gum::Instantiation j;
    j << c << a;

    // reordering in {in|de}crementation
    i.setFirst();
    CHECK_EQ(i.toString(), "<a:0|b:0|c:0>");
    i.inc();
    CHECK_EQ(i.toString(), "<a:1|b:0|c:0>");
    i.incIn(j);
    CHECK_EQ(i.toString(), "<a:1|b:0|c:1>");
    i.decIn(j);
    CHECK_EQ(i.toString(), "<a:1|b:0|c:0>");

    // reordering
    i.reorder(j);
    CHECK_EQ(i.toString(), "<c:0|a:1|b:0>");
  }

  GUM_TEST(Reordering_cpt) {
    gum::Instantiation Order;

    for (const auto node: bn->topologicalOrder())
      Order.add(bn->variable(node));

    const gum::Tensor< double >& pot = bn->cpt(i5);

    gum::Instantiation inst(pot);
    gum::Instantiation instcomp(inst);
    CHECK_THROWS_AS(instcomp.reorder(Order), const gum::OperationNotAllowed&);

    inst.forgetMaster();

    for (inst.setFirst(); !inst.end(); ++inst) {
      gum::Instantiation instcomp(inst);

      instcomp.reorder(Order);
      CHECK_EQ(pot[inst], pot[instcomp]);
    }

    gum::Instantiation inst2(pot);
    inst2.forgetMaster();
    inst2.reorder(Order);

    for (inst2.setFirst(); !inst2.end(); ++inst2) {
      inst.setVals(inst2);
      CHECK_EQ(pot[inst2], pot[inst]);
    }
  }

  GUM_TEST(Slavery) {
    gum::LabelizedVariable a("a", "first var", 2), b("b", "second var", 4), c("c", "third var", 5);
    gum::MultiDimArray< double > t;
    t << a << b << c;
    gum::MultiDimArray< double > t2;
    t2 << b << a << c;

    gum::Instantiation i(t);
    i.setFirst();
    CHECK_EQ(i.toString(), "<a:0|b:0|c:0>");
    CHECK_THROWS_AS(i.actAsSlave(t2), const gum::OperationNotAllowed&);

    gum::Instantiation j;
    j << b << c;
    CHECK(!j.actAsSlave(t));
    j << a;
    j.chgVal(a, 1);
    CHECK(j.actAsSlave(t));
    CHECK_EQ(j.toString(), "<a:1|b:0|c:0>");
    j.forgetMaster();
    CHECK(j.actAsSlave(t2));
    CHECK_EQ(j.toString(), "<b:0|a:1|c:0>");

    gum::DiscretizedVariable< double > d("d", "Discretized variable");
    GUM_CHECK_ASSERT_THROWS_NOTHING(d.addTick(3.1).addTick(2.0).addTick(4.0));
    CHECK_THROWS_AS(j << d, const gum::OperationNotAllowed&);
    j.forgetMaster();
    GUM_CHECK_ASSERT_THROWS_NOTHING(j << d);
    j.chgVal(d, d["2.5"]);
    CHECK(!j.actAsSlave(t));
  }

  GUM_TEST(ChgValIn) {
    gum::LabelizedVariable a("a", "first var", 2), b("b", "second var", 4), c("c", "third var", 5),
        d("d", "fourth var", 2);

    gum::Instantiation i;
    i << b << c << d;
    gum::Instantiation j;
    j << b << a << c;

    i.chgVal(b, 2).chgVal(c, 3).chgVal(d, 1);
    j.chgVal(b, 1).chgVal(a, 0).chgVal(c, 1);
    CHECK_EQ(i.toString(), "<b:2|c:3|d:1>");
    CHECK_EQ(j.toString(), "<b:1|a:0|c:1>");

    j.setVals(i);
    CHECK_EQ(j.toString(), "<b:2|a:0|c:3>");

    j.chgVal("a", "1");
    j.chgVal("b", 0);
    j.chgVal("c", "2");
    CHECK_EQ(j.toString(), "<b:0|a:1|c:2>");
  }

  GUM_TEST(OperatorEgal) {
    gum::LabelizedVariable a("a", "first var", 2), b("b", "second var", 4), c("c", "third var", 5),
        d("d", "fourth var", 2);
    gum::MultiDimArray< char > p, q;
    p << a << b << c;
    q << c << d;

    gum::Instantiation ip(p), ip2(p), iq(q), j, k;

    ++(++ip);

    // free = slave
    GUM_CHECK_ASSERT_THROWS_NOTHING(j = ip);
    CHECK_EQ(p.toOffset(j), p.toOffset(ip));
    CHECK_EQ(j.toString(), ip.toString());

    // slave_same_master=slave_same_master
    GUM_CHECK_ASSERT_THROWS_NOTHING(ip2 = ip);
    CHECK_EQ(p.toOffset(ip2), p.toOffset(ip));
    CHECK_EQ(ip2.toString(), ip.toString());

    // slave = free - same variables set
    k << b << a << c;
    ++k;
    GUM_CHECK_ASSERT_THROWS_NOTHING(ip2 = k);
    CHECK_EQ(p.toOffset(k), p.toOffset(ip2));
    CHECK_EQ(k.val(a), ip2.val(a));
    CHECK_EQ(k.val(b), ip2.val(b));
    CHECK_EQ(k.val(c), ip2.val(c));

    // slave = free- not same variables set
    CHECK_THROWS_AS(iq = k, const gum::OperationNotAllowed&);

    // slave = slave - not same master
    CHECK_THROWS_AS(iq = ip, const gum::OperationNotAllowed&);
  }

  GUM_TEST(OffsetOperation) {
    gum::LabelizedVariable a("a", "first var", 2), b("b", "second var", 4), c("c", "third var", 5),
        d("d", "fourth var", 2);
    gum::MultiDimArray< char > p;
    p << a << b << c;

    gum::Instantiation i1(p), i2(p);

    for (i1.setFirst(); !i1.end(); ++i1) {
      gum::Size l = p.toOffset(i1);
      p.fromOffset(i2, l);
      CHECK_EQ(p.toOffset(i1), p.toOffset(i2));
    }
  }

  GUM_TEST(OperatorEqual) {
    gum::LabelizedVariable a("a", "first var", 2), b("b", "second var", 4), c("c", "third var", 5),
        d("d", "fourth var", 2);
    gum::MultiDimArray< char > p;
    p << a << b << c;

    gum::Instantiation i1(p), i2(p);
    i2.setFirst();
    ++i2;   // for i2 to be !=i1 in the first iteration
    for (i1.setFirst(); !i1.end(); ++i1) {
      CHECK_NE(i1, i2);
      p.fromOffset(i2, p.toOffset(i1));
      CHECK_EQ(i1, i2);
    }

    gum::Instantiation j;
    CHECK_NE(i1, j);
    j.inc();           // j is in overflow
    CHECK_EQ(i1, j);   // both are in overflow => equals
  }

  GUM_TEST(OperatorEqualAsymmetricOverflow) {
    gum::LabelizedVariable a("a", "first var", 2);
    gum::Instantiation     i, j;
    j << a;
    j.setFirst();

    i.inc();          // empty i → overflow
    CHECK(i.inOverflow());
    CHECK_FALSE(j.inOverflow());
    CHECK_NE(i, j);   // one in overflow, one not → must be unequal

    j.setLast();
    ++j;              // j now in overflow
    CHECK(j.inOverflow());
    CHECK_EQ(i, j);   // both in overflow → equal
  }

  GUM_TEST(EmptyInstantiationOverflows) {
    // HIGH-23: inc/dec methods on empty Instantiation must set overflow, not crash
    gum::LabelizedVariable a("a", "var a", 3);

    gum::Instantiation ref;
    ref << a;
    ref.setFirst();

    gum::Instantiation empty_ref;   // stays empty

    {
      gum::Instantiation i;         // empty *this
      i.incOut(ref);
      CHECK(i.inOverflow());
    }
    {
      gum::Instantiation i;
      i.decOut(ref);
      CHECK(i.inOverflow());
    }
    {
      gum::Instantiation i;
      i.incNotVar(a);
      CHECK(i.inOverflow());
    }
    {
      gum::Instantiation i;
      i.decNotVar(a);
      CHECK(i.inOverflow());
    }
    {
      gum::Instantiation i;
      i << a;
      i.setLast();
      i.decIn(empty_ref);   // empty argument → overflow
      CHECK(i.inOverflow());
    }
  }

  GUM_TEST(IsSlave) {
    const auto bn = gum::BayesNet< double >::fastPrototype("A->B");
    {
      gum::Instantiation slave(bn.cpt("B"));   // registered to the tensor
      CHECK(slave.isSlave());
      CHECK(slave.forgetMaster());
      CHECK_FALSE(slave.isSlave());
    }
    gum::Instantiation free;
    free.add(bn.variable("A"));
    CHECK_FALSE(free.isSlave());
  }

  GUM_TEST(ReorderByNames) {
    const auto         bn = gum::BayesNet< double >::fastPrototype("A->B->C;D");
    gum::Instantiation inst;
    for (const auto* name: {"A", "B", "C", "D"})
      inst.add(bn.variable(name));
    const auto order = [&inst] {
      std::vector< std::string > res;
      for (const auto* var: inst.variablesSequence())
        res.push_back(var->name());
      return res;
    };

    inst.reorder(std::vector< std::string >{"C", "unknown", "A"});   // an unknown name is ignored
    CHECK_EQ(order(), std::vector< std::string >{"C", "A", "B", "D"});
    CHECK_THROWS_AS(inst.reorder(std::vector< std::string >{"A", "A"}),
                    const gum::DuplicateElement&);

    gum::Instantiation slave(bn.cpt("B"));
    CHECK_THROWS_AS(slave.reorder(std::vector< std::string >{"B", "A"}),
                    const gum::OperationNotAllowed&);
  }
}   // namespace gum_tests
