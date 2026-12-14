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
#include <sstream>
#include <utility>

#include <agrum/base/graphicalModels/inference/scheduler/scheduleBinaryCombination.h>
#include <agrum/base/multidim/tensor.h>
#include <agrum/base/multidim/utils/tensorScaling.h>
#include <agrum/base/variables/rangeVariable.h>

#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

namespace gum_tests {

  struct ScheduleBinaryCombinationTestSuite {
    public:
    // namespace gum_tests


    protected:
    static gum::Tensor< double > myadd(const gum::Tensor< double >& f1,
                                       const gum::Tensor< double >& f2) {
      return f1 + f2;
    }

    static gum::Tensor< double > mymult(const gum::Tensor< double >& f1,
                                        const gum::Tensor< double >& f2) {
      return f1 * f2;
    }
  };

  GUM_TEST(_construct) {
    // reset the ids of the ScheduleMultiDim to avoid conflicts with other
    // testunits
    gum::IScheduleMultiDim::resetIdGenerator();

    std::vector< gum::RangeVariable* > vars(10);

    for (unsigned int i = 0; i < 10; ++i) {
      std::stringstream str;
      str << "x" << i;
      std::string s = str.str();
      vars[i]       = new gum::RangeVariable(s, s, 2);
    }

    gum::Tensor< double > pot1;
    pot1 << *(vars[0]) << *(vars[2]) << *(vars[4]);
    pot1.random();
    gum::ScheduleMultiDim< gum::Tensor< double > > f1(pot1, true);

    gum::Tensor< double > pot2;
    pot2 << *(vars[1]) << *(vars[2]) << *(vars[3]);
    pot2.random();
    gum::ScheduleMultiDim< gum::Tensor< double > > f2(pot2, true);

    gum::Tensor< double > pot3;
    pot3 << *(vars[0]) << *(vars[3]) << *(vars[5]);
    pot3.random();
    gum::ScheduleMultiDim< gum::Tensor< double > > f3(pot3, true);

    gum::ScheduleBinaryCombination< gum::Tensor< double >,
                                    gum::Tensor< double >,
                                    gum::Tensor< double > >
        comb1(f1, f2, myadd);
    CHECK(!comb1.implyDeletion());

    const gum::ScheduleMultiDim< gum::Tensor< double > >& result1 = comb1.result();
    CHECK(result1.isAbstract());

    const auto&                                           comb1const   = comb1;
    const gum::ScheduleMultiDim< gum::Tensor< double > >& result1const = comb1const.result();
    CHECK(result1const.isAbstract());
    CHECK(!comb1const.implyDeletion());

    CHECK(comb1.nbOperations() == 32.0);
    std::pair< double, double > xxx = comb1.memoryUsage();
    CHECK(xxx.first == 32.0 * sizeof(double) + sizeof(gum::Tensor< double >));
    CHECK(xxx.second == 32.0 * sizeof(double) + sizeof(gum::Tensor< double >));

    std::stringstream s1;
    s1 << result1.toString() << " = combine ( " << f1.toString() << " , " << f2.toString() << " )";
    CHECK(s1.str() == comb1.toString());

    gum::ScheduleBinaryCombination< gum::Tensor< double >,
                                    gum::Tensor< double >,
                                    gum::Tensor< double > >
                                                          comb2(result1, f3, myadd);
    const gum::ScheduleMultiDim< gum::Tensor< double > >& result2 = comb2.result();

    CHECK(!comb2.implyDeletion());
    CHECK(result1.isAbstract());
    CHECK(!comb1.isExecuted());
    comb1.execute();
    CHECK(comb1.isExecuted());
    CHECK(!result1.isAbstract());
    comb2.execute();
    CHECK(!result2.isAbstract());

    gum::Tensor< double > pot4(pot1 + pot2);
    gum::Tensor< double > pot5(pot4 + pot3);

    CHECK(result1.multiDim() == pot4);
    CHECK(result2.multiDim() == pot5);

    CHECK(comb2.arg1() == result1);
    CHECK(comb2.arg2() == f3);

    const auto& args = comb2.args();
    CHECK(args.size() == gum::Size(2));
    CHECK(result1 == *(args[0]));
    CHECK(f3 == *(args[1]));

    const auto& results = comb2.results();
    CHECK(results.size() == gum::Size(1));
    CHECK(result2 == *(results[0]));

    const auto&                                          comb2const   = comb2;
    const gum::Sequence< const gum::IScheduleMultiDim* > resultsconst = comb2const.results();
    CHECK(!comb2const.implyDeletion());
    CHECK(resultsconst.size() == gum::Size(1));
    CHECK(result2.hasSameVariables(*(resultsconst[0])));
    CHECK(comb2const.hasSameArguments(comb2));
    CHECK(comb2const.hasSimilarArguments(comb2));
    CHECK(comb2const.isSameOperator(comb2));
    CHECK(comb2const == comb2);
    CHECK(!(comb2const != comb2));

    const gum::ScheduleOperator& comb2op = comb2;
    CHECK(!comb2op.implyDeletion());
    CHECK(comb2const == comb2op);
    CHECK(!(comb2const != comb2op));
    CHECK(comb2const.hasSameArguments(comb2op));
    CHECK(comb2const.isSameOperator(comb2op));

    gum::ScheduleBinaryCombination< gum::Tensor< double >,
                                    gum::Tensor< double >,
                                    gum::Tensor< double > >
        comb3(comb2);
    CHECK(!comb3.implyDeletion());
    CHECK(comb3 == comb2);
    CHECK(comb3 != comb1);
    CHECK(&(comb3.result()) != &(comb2.result()));
    CHECK(comb3.result().hasSameVariables(comb2.result()));
    CHECK(comb3.result().hasSameContent(comb2.result()));
    CHECK(comb3.isExecuted());

    comb3.undo();
    CHECK(comb3.result() == comb2.result());
    CHECK(!comb3.result().hasSameContent(comb2.result()));
    CHECK(comb3.result().isAbstract());
    CHECK(!comb3.isExecuted());
    comb3.execute();
    CHECK(comb3.result().hasSameContent(comb2.result()));
    CHECK(&(comb3.result()) != &(comb2.result()));

    comb3.undo();
    comb3 = comb1;
    CHECK(!comb3.implyDeletion());
    CHECK(comb3 == comb1);
    CHECK(comb3 != comb2);
    CHECK(comb3.result().hasSameContent(result1));
    CHECK(comb3.isExecuted());

    gum::ScheduleBinaryCombination< gum::Tensor< double >,
                                    gum::Tensor< double >,
                                    gum::Tensor< double > >
        comb3b = comb1;
    CHECK(!comb3b.implyDeletion());
    gum::ScheduleBinaryCombination< gum::Tensor< double >,
                                    gum::Tensor< double >,
                                    gum::Tensor< double > >
        comb3c = comb2;
    CHECK(!comb3c.implyDeletion());
    CHECK(comb3b == comb1);
    CHECK(comb3b.isExecuted());
    CHECK(comb3b.result().hasSameContent(result1));

    comb3b = std::move(comb3c);
    CHECK(!comb3b.implyDeletion());
    CHECK(comb3b == comb2);
    CHECK(comb3b != comb1);
    comb3b.undo();
    comb2.undo();
    CHECK(!comb3b.implyDeletion());

    comb3.execute();
    CHECK(comb3.result().multiDim() == pot4);

    gum::ScheduleBinaryCombination< gum::Tensor< double >,
                                    gum::Tensor< double >,
                                    gum::Tensor< double > >
        comb4(std::move(comb3));
    CHECK(!comb4.implyDeletion());
    CHECK_EQ(comb4, comb1);
    CHECK_NE(comb4, comb2);
    CHECK_EQ(comb4.result().multiDim(), pot4);

    gum::ScheduleBinaryCombination< gum::Tensor< double >,
                                    gum::Tensor< double >,
                                    gum::Tensor< double > >* comb5 = comb4.clone();
    CHECK(!comb5->implyDeletion());
    CHECK(*comb5 == comb4);
    CHECK(comb5->result().multiDim() == pot4);
    comb5->undo();
    delete comb5;

    gum::ScheduleBinaryCombination< gum::Tensor< double >,
                                    gum::Tensor< double >,
                                    gum::Tensor< double > >* comb6 = comb4.clone();
    CHECK(!comb6->implyDeletion());
    CHECK_EQ(*comb6, comb4);
    CHECK_EQ(comb6->result().multiDim(), pot4);
    delete comb6;

    gum::ScheduleBinaryCombination< gum::Tensor< double >,
                                    gum::Tensor< double >,
                                    gum::Tensor< double > >
        comb7 = comb1;

    const gum::Sequence< const gum::IScheduleMultiDim* > new_args32{&f3, &f2};
    comb1.updateArgs(new_args32);
    CHECK(!comb1.isExecuted());
    comb1.execute();
    gum::Tensor< double > pot32(pot3 + pot2);
    CHECK(comb1.result().multiDim() == pot32);

    CHECK(!comb1.hasSameArguments(comb7));
    CHECK(!comb1.hasSimilarArguments(comb7));
    CHECK(!comb1.hasSimilarArguments(dynamic_cast< gum::ScheduleOperator& >(comb7)));
    CHECK(comb1.isSameOperator(comb7));
    CHECK(comb1.isSameOperator(dynamic_cast< gum::ScheduleOperator& >(comb7)));
    CHECK_NE(comb1, comb7);

    comb1.setCombinationFunction(mymult);
    CHECK(!comb1.isExecuted());
    comb1.execute();
    gum::Tensor< double > mult32(pot3 * pot2);
    CHECK_EQ(comb1.result().multiDim(), mult32);
    CHECK(!comb1.implyDeletion());
    CHECK(!comb1.isSameOperator(comb7));


    for (unsigned int i = 0; i < vars.size(); ++i)
      delete vars[i];
  }

  GUM_TEST(Constants) {
    gum::IScheduleMultiDim::resetIdGenerator();

    gum::Tensor< double > p1;
    p1.fillWith({3.0});
    gum::Tensor< double > p2;
    p2.fillWith({5.5});

    gum::ScheduleMultiDim< gum::Tensor< double > > f1(p1, false);
    gum::ScheduleMultiDim< gum::Tensor< double > > f2(p2, false);
    gum::ScheduleBinaryCombination< gum::Tensor< double >,
                                    gum::Tensor< double >,
                                    gum::Tensor< double > >
                                                          comb1(f1, f2, myadd);
    const gum::ScheduleMultiDim< gum::Tensor< double > >& result1 = comb1.result();
    CHECK(result1.isAbstract());

    comb1.execute();
    CHECK(comb1.isExecuted());
    CHECK(!result1.isAbstract());
    CHECK_EQ(result1.multiDim().max(), 8.5);
    CHECK_EQ(result1.multiDim().min(), 8.5);
    CHECK_EQ(result1.domainSize(), 1u);
    CHECK_EQ(result1.multiDim().domainSize(), 1u);


    std::vector< gum::RangeVariable* > vars(10);
    for (unsigned int i = 0; i < 10; ++i) {
      std::stringstream str;
      str << "x" << i;
      std::string s = str.str();
      vars[i]       = new gum::RangeVariable(s, s, 2);
    }

    gum::Tensor< double > p3;
    p3 << *(vars[0]);
    p3.random();
    gum::ScheduleMultiDim< gum::Tensor< double > > f3(p3, false);

    gum::Tensor< double > p4;
    p4 << *(vars[1]) << *(vars[2]);
    p4.random();
    gum::ScheduleMultiDim< gum::Tensor< double > > f4(p4, true);

    gum::ScheduleBinaryCombination< gum::Tensor< double >,
                                    gum::Tensor< double >,
                                    gum::Tensor< double > >
        comb2(f1, f3, myadd);
    comb2.execute();
    const gum::Tensor< double >& result2 = comb2.result().multiDim();
    CHECK_EQ(result2.domainSize(), 2u);
    CHECK_EQ(comb2.result().domainSize(), 2u);

    gum::Instantiation i2(result2);
    for (i2.setFirst(); !i2.end(); ++i2) {
      CHECK_EQ(result2[i2], p3[i2] + 3.0);
    }

    gum::ScheduleBinaryCombination< gum::Tensor< double >,
                                    gum::Tensor< double >,
                                    gum::Tensor< double > >
        comb3(f1, f4, myadd);
    comb3.execute();
    const gum::Tensor< double >& result3 = comb3.result().multiDim();
    CHECK_EQ(result3.domainSize(), 4u);
    CHECK_EQ(comb3.result().domainSize(), 4u);

    gum::Instantiation i3(result3);
    for (i3.setFirst(); !i3.end(); ++i3) {
      CHECK(result3[i3] == p4[i3] + 3.0);
    }

    for (unsigned int i = 0; i < vars.size(); ++i)
      delete vars[i];
  }

  // the post-processing used by the tests: a rescaling by a power of 2 returning its exponent
  GUM_TEST(ResultPostProcessing) {
    gum::RangeVariable    a("a", "", 0, 1);
    gum::RangeVariable    b("b", "", 0, 2);
    gum::Tensor< double > pot;
    pot << a << b;
    pot.fillWith({1e-300, 3e-301, 0, 7e-302, 2e-300, 5e-305});
    gum::ScheduleMultiDim< gum::Tensor< double > > f(pot, false);

    int (*post)(gum::Tensor< double >&)
        = [](gum::Tensor< double >& t) { return gum::scaleIfBeyond(t, 0); };
    gum::Tensor< double > (*mult)(const gum::Tensor< double >&, const gum::Tensor< double >&)
        = [](const gum::Tensor< double >& t1, const gum::Tensor< double >& t2) { return t1 * t2; };
    gum::Tensor< double > other;
    other << b;
    other.fillWith({0.5, 0.25, 1});
    gum::ScheduleMultiDim< gum::Tensor< double > > g(other, false);
    gum::ScheduleBinaryCombination< gum::Tensor< double >,
                                    gum::Tensor< double >,
                                    gum::Tensor< double > >
        c1(f, g, mult);
    gum::ScheduleBinaryCombination< gum::Tensor< double >,
                                    gum::Tensor< double >,
                                    gum::Tensor< double > >
        c2(f, g, mult);
    int value = 1000;
    c1.setResultPostProcessing(post, &value);
    CHECK(c1 != c2);
    CHECK(!c1.isSameOperator(c2));

    // the address receiving the value is an output, not a part of the operation
    gum::ScheduleBinaryCombination< gum::Tensor< double >,
                                    gum::Tensor< double >,
                                    gum::Tensor< double > >
        c3(f, g, mult);
    int other_value = 1000;
    c3.setResultPostProcessing(post, &other_value);
    CHECK(c3 == c1);
    CHECK(c3.isSameOperator(c1));
    gum::ScheduleBinaryCombination< gum::Tensor< double >,
                                    gum::Tensor< double >,
                                    gum::Tensor< double > >
        copy(c1);
    CHECK(copy == c1);

    c1.execute();
    c2.execute();
    const auto& scaled = c1.result().multiDim();
    const auto& plain  = c2.result().multiDim();
    int         expected;
    CHECK(gum::exponentOfMax(plain, expected));
    CHECK_EQ(value, expected);
    gum::Instantiation inst(plain);
    for (inst.setFirst(); !inst.end(); ++inst)
      CHECK_EQ(scaled[inst], std::ldexp(plain[inst], -value));   // exact
  }

  // a post-processing that raises leaves the operator not executed (its value is not written)
  GUM_TEST(ResultPostProcessingRaising) {
    gum::RangeVariable    a("a", "", 0, 1);
    gum::RangeVariable    b("b", "", 0, 2);
    gum::Tensor< double > t1;
    t1 << a << b;
    t1.fillWith({1, 2, 3, 4, 5, 6});
    gum::Tensor< double > t2;
    t2 << b;
    t2.fillWith({0.5, 0.25, 1});
    gum::ScheduleMultiDim< gum::Tensor< double > > f(t1, false);
    gum::ScheduleMultiDim< gum::Tensor< double > > g(t2, false);
    gum::Tensor< double > (*mult)(const gum::Tensor< double >&, const gum::Tensor< double >&)
        = [](const gum::Tensor< double >& x, const gum::Tensor< double >& y) { return x * y; };
    int (*throwing)(gum::Tensor< double >&) = [](gum::Tensor< double >&) -> int {
      GUM_ERROR(gum::FatalError, "post-processing failed");
    };

    gum::ScheduleBinaryCombination< gum::Tensor< double >,
                                    gum::Tensor< double >,
                                    gum::Tensor< double > >
        comb(f, g, mult);
    int value = 1000;
    comb.setResultPostProcessing(throwing, &value);
    CHECK_THROWS_AS(comb.execute(), const gum::FatalError&);
    CHECK(!comb.isExecuted());
    CHECK_EQ(value, 1000);

    comb.setResultPostProcessing(nullptr, nullptr);
    comb.execute();
    CHECK(comb.isExecuted());
    GUM_CHECK_TENSOR_ALMOST_EQUALS(comb.result().multiDim(), t1 * t2);
  }

  // the post-processing is kept by the moves and the assignments, applied again after undo(), and
  // its value may be written nowhere
  GUM_TEST(ResultPostProcessingKeptAndReapplied) {
    using Combination = gum::ScheduleBinaryCombination< gum::Tensor< double >,
                                                        gum::Tensor< double >,
                                                        gum::Tensor< double > >;
    gum::RangeVariable    a("a", "", 0, 1);
    gum::RangeVariable    b("b", "", 0, 2);
    gum::Tensor< double > t1;
    t1 << a << b;
    t1.fillWith({1e-200, 3e-200, 0, 7e-201, 2e-200, 5e-205});
    gum::Tensor< double > t2;
    t2 << b;
    t2.fillWith({1e-50, 2e-50, 4e-50});
    gum::ScheduleMultiDim< gum::Tensor< double > > f(t1, false);
    gum::ScheduleMultiDim< gum::Tensor< double > > g(t2, false);
    int (*post)(gum::Tensor< double >&)
        = [](gum::Tensor< double >& t) { return gum::scaleIfBeyond(t, 0); };
    gum::Tensor< double > (*mult)(const gum::Tensor< double >&, const gum::Tensor< double >&)
        = [](const gum::Tensor< double >& x, const gum::Tensor< double >& y) { return x * y; };
    int expected;
    CHECK(gum::exponentOfMax(t1 * t2, expected));

    int         value = 1000;
    Combination c1(f, g, mult);
    c1.setResultPostProcessing(post, &value);
    const Combination plain(f, g, mult);

    Combination moved(std::move(c1));
    CHECK(!moved.isSameOperator(plain));
    Combination assigned(f, g, mult);
    assigned = moved;
    CHECK(assigned == moved);
    Combination move_assigned(f, g, mult);
    move_assigned = std::move(assigned);
    CHECK(!move_assigned.isSameOperator(plain));

    move_assigned.execute();
    CHECK_EQ(value, expected);
    CHECK_GE(move_assigned.result().multiDim().max(), 0.5);

    // undo, then execute again: post-processed again, the value written again
    value = 1000;
    move_assigned.undo();
    CHECK(!move_assigned.isExecuted());
    move_assigned.execute();
    CHECK_EQ(value, expected);
    CHECK_GE(move_assigned.result().multiDim().max(), 0.5);

    // no address: the result is post-processed, no value written
    Combination nowhere(f, g, mult);
    nowhere.setResultPostProcessing(post, nullptr);
    nowhere.execute();
    CHECK_GE(nowhere.result().multiDim().max(), 0.5);
    CHECK_LT(nowhere.result().multiDim().max(), 1.0);
  }

} /* namespace gum_tests */
