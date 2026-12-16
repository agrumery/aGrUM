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


#include <chrono>
#include <cmath>
#include <future>
#include <memory>
#include <sstream>
#include <thread>
#include <utility>
#include <vector>

#include <agrum/base/graphicalModels/inference/scheduler/schedule.h>
#include <agrum/base/graphicalModels/inference/scheduler/schedulerParallel.h>
#include <agrum/base/graphicalModels/inference/scheduler/schedulerSequential.h>
#include <agrum/base/multidim/tensor.h>
#include <agrum/base/multidim/utils/tensorScaling.h>
#include <agrum/base/variables/rangeVariable.h>

#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

namespace gum_tests {

  struct ScheduleTestSuite {
    public:
    // namespace gum_tests


    protected:
    // the functions given to the operations of the post-processing tests
    static int post(gum::Tensor< double >& t) { return gum::scaleIfBeyond(t, 0); }

    static gum::Tensor< double > sum(const gum::Tensor< double >& t, const gum::VariableSet& vars) {
      return t.sumOut(vars);
    }

    static gum::Tensor< double > mult(const gum::Tensor< double >& x,
                                      const gum::Tensor< double >& y) {
      return x * y;
    }

    static int throwing(gum::Tensor< double >&) {
      GUM_ERROR(gum::FatalError, "post-processing failed");
    }

    static gum::Tensor< double > myadd(const gum::Tensor< double >& f1,
                                       const gum::Tensor< double >& f2) {
      return f1 + f2;
    }

    static gum::Tensor< double > myProjectSum(const gum::Tensor< double >& pot,
                                              const gum::VariableSet&      del_vars) {
      return gum::Tensor< double >(gum::projectSum(*(pot.content()), del_vars));
    }
  };

  GUM_TEST(_construct1) {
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
    gum::ScheduleMultiDim< gum::Tensor< double > > f1(pot1, false);

    gum::Tensor< double > pot2;
    pot2 << *(vars[1]) << *(vars[2]) << *(vars[3]);
    pot2.random();
    gum::ScheduleMultiDim< gum::Tensor< double > > f2(pot2, false);

    gum::Tensor< double > pot3;
    pot3 << *(vars[0]) << *(vars[3]) << *(vars[5]);
    pot3.random();
    gum::ScheduleMultiDim< gum::Tensor< double > > f3(pot3, false);

    gum::Tensor< double > pot4;
    pot4 << *(vars[3]) << *(vars[4]) << *(vars[5]);
    pot4.random();
    gum::ScheduleMultiDim< gum::Tensor< double > > f4(pot4, false);

    gum::ScheduleBinaryCombination< gum::Tensor< double >,
                                    gum::Tensor< double >,
                                    gum::Tensor< double > >
                                                          comb1(f1, f2, myadd);
    const gum::ScheduleMultiDim< gum::Tensor< double > >& result1 = comb1.result();

    gum::ScheduleBinaryCombination< gum::Tensor< double >,
                                    gum::Tensor< double >,
                                    gum::Tensor< double > >
                                                          comb2(f2, f3, myadd);
    const gum::ScheduleMultiDim< gum::Tensor< double > >& result2 = comb2.result();

    gum::ScheduleBinaryCombination< gum::Tensor< double >,
                                    gum::Tensor< double >,
                                    gum::Tensor< double > >
                                                          comb3(result2, f4, myadd);
    const gum::ScheduleMultiDim< gum::Tensor< double > >& result3 = comb3.result();

    gum::ScheduleBinaryCombination< gum::Tensor< double >,
                                    gum::Tensor< double >,
                                    gum::Tensor< double > >
                                                          comb4(result1, result3, myadd);
    const gum::ScheduleMultiDim< gum::Tensor< double > >& result4 = comb4.result();

    gum::ScheduleDeletion< gum::Tensor< double > > del1(result1);
    gum::ScheduleDeletion< gum::Tensor< double > > del2(result2);
    gum::ScheduleDeletion< gum::Tensor< double > > del3(result3);

    gum::Schedule schedule;
    const auto    xf1 = schedule.insertScheduleMultiDim(f1);
    CHECK(*xf1 == f1);
    CHECK_THROWS_AS(schedule.insertScheduleMultiDim(f1), const gum::DuplicateScheduleMultiDim&);
    CHECK_THROWS_AS(schedule.insertTable(pot1, true, 1), const gum::DuplicateScheduleMultiDim&);

    gum::Sequence< const gum::DiscreteVariable* > seq;
    seq << vars[1] << vars[2] << vars[3];
    gum::ScheduleMultiDim< gum::Tensor< double > > abstract_f(seq);
    CHECK_THROWS_AS(schedule.insertScheduleMultiDim(abstract_f),
                    const gum::AbstractScheduleMultiDim&);

    CHECK_THROWS_AS(schedule.insertOperation(comb1), const gum::UnknownScheduleMultiDim&);

    const auto xf2 = schedule.insertScheduleMultiDim(f2);
    CHECK(!f2.isAbstract());
    CHECK(!xf2->isAbstract());

    const auto&  xcomb1               = schedule.insertOperation(comb1);
    gum::NodeSet available_operations = schedule.availableOperations();
    CHECK(available_operations.size() == 1);
    CHECK(available_operations.contains(gum::NodeId(1)));
    CHECK(schedule.nodeId(xcomb1) == gum::NodeId(1));
    const gum::DAG& dag = schedule.internalDag();
    CHECK(dag.sizeNodes() == 1);

    const auto xf3 = schedule.insertScheduleMultiDim(f3);
    CHECK(!f3.isAbstract());
    CHECK(!xf3->isAbstract());
    GUM_CHECK_ASSERT_THROWS_NOTHING(schedule.insertOperation(comb2));
    const auto& xcomb2 = schedule.operation(gum::NodeId(2));
    CHECK(!xcomb2.isExecuted());
    available_operations = schedule.availableOperations();
    CHECK(available_operations.size() == 2);

    const auto xf4 = schedule.insertScheduleMultiDim(f4);
    CHECK(!f4.isAbstract());
    CHECK(!xf4->isAbstract());
    const auto& xr2 = xcomb2.results();
    GUM_CHECK_ASSERT_THROWS_NOTHING(schedule.insertOperation(comb3));
    const auto& xcomb3 = schedule.operation(gum::NodeId(3));
    const auto& arg3   = xcomb3.args();
    CHECK(arg3.size() == 2);
    CHECK(arg3[0] == xr2[0]);
    CHECK(arg3[1] == xf4);
    CHECK(dag.sizeNodes() == 3);
    CHECK(dag.sizeArcs() == 1);
    CHECK(dag.existsArc(2, 3));
    available_operations = schedule.availableOperations();
    CHECK(available_operations.size() == 2);

    GUM_CHECK_ASSERT_THROWS_NOTHING(schedule.insertOperation(del2));
    available_operations = schedule.availableOperations();
    CHECK(available_operations.size() == 2);
    CHECK(dag.sizeNodes() == 4);
    CHECK(dag.sizeArcs() == 3);
    CHECK(dag.existsArc(2, 3));
    CHECK(dag.existsArc(2, 4));
    CHECK(dag.existsArc(3, 4));

    GUM_CHECK_ASSERT_THROWS_NOTHING(schedule.insertOperation(del1));
    available_operations = schedule.availableOperations();
    CHECK(available_operations.size() == 2);
    CHECK(dag.sizeNodes() == 5);
    CHECK(dag.sizeArcs() == 4);
    CHECK(dag.existsArc(1, 5));

    GUM_CHECK_ASSERT_THROWS_NOTHING(schedule.emplaceBinaryCombination(result1, result3, myadd));
    const auto& xcomb4 = schedule.operation(6);
    const auto& args4  = xcomb4.args();
    CHECK(result1 == *args4[0]);
    CHECK(result3 == *args4[1]);
    available_operations = schedule.availableOperations();
    CHECK(available_operations.size() == 2);
    CHECK(dag.sizeNodes() == 6);
    CHECK(dag.sizeArcs() == 7);
    CHECK(dag.existsArc(1, 5));
    CHECK(dag.existsArc(1, 6));
    CHECK(dag.existsArc(2, 3));
    CHECK(dag.existsArc(2, 4));
    CHECK(dag.existsArc(3, 4));
    CHECK(dag.existsArc(3, 6));
    CHECK(dag.existsArc(6, 5));

    const auto& xxcomb4
        = dynamic_cast< const gum::ScheduleBinaryCombination< gum::Tensor< double >,
                                                              gum::Tensor< double >,
                                                              gum::Tensor< double > >& >(xcomb4);
    const gum::ScheduleMultiDim< gum::Tensor< double > >&      xres4 = xxcomb4.result();
    std::vector< gum::Tensor< double > >                       vect4;
    gum::ScheduleStorage< gum::Tensor< double >, std::vector > store4(xres4, vect4);
    GUM_CHECK_ASSERT_THROWS_NOTHING(schedule.insertOperation(store4));
    available_operations = schedule.availableOperations();
    CHECK(available_operations.size() == 2);
    CHECK(dag.sizeNodes() == 7);
    CHECK(dag.sizeArcs() == 8);
    CHECK(dag.existsArc(6, 7));

    GUM_CHECK_ASSERT_THROWS_NOTHING(schedule.insertOperation(del3));
    available_operations = schedule.availableOperations();
    CHECK(available_operations.size() == 2);
    CHECK(dag.sizeNodes() == 8);
    CHECK(dag.sizeArcs() == 10);
    CHECK(dag.existsArc(3, 8));
    CHECK(dag.existsArc(6, 8));

    gum::Schedule   schedule2(schedule);
    const gum::DAG& dag2 = schedule2.internalDag();
    available_operations = schedule2.availableOperations();
    CHECK(available_operations.size() == 2);
    CHECK(dag2.sizeNodes() == 8);
    CHECK(dag2.sizeArcs() == 10);
    CHECK(dag2.existsArc(1, 5));
    CHECK(dag2.existsArc(1, 6));
    CHECK(dag2.existsArc(2, 3));
    CHECK(dag2.existsArc(2, 4));
    CHECK(dag2.existsArc(3, 4));
    CHECK(dag2.existsArc(3, 6));
    CHECK(dag2.existsArc(6, 5));
    CHECK(dag2.existsArc(6, 7));
    CHECK(dag2.existsArc(3, 8));
    CHECK(dag2.existsArc(6, 8));

    gum::Schedule   schedule3(std::move(schedule2));
    const gum::DAG& dag3 = schedule3.internalDag();
    available_operations = schedule3.availableOperations();
    CHECK(available_operations.size() == 2);
    CHECK(dag3.sizeNodes() == 8);
    CHECK(dag3.sizeArcs() == 10);
    CHECK(dag3.existsArc(1, 5));
    CHECK(dag3.existsArc(1, 6));
    CHECK(dag3.existsArc(2, 3));
    CHECK(dag3.existsArc(2, 4));
    CHECK(dag3.existsArc(3, 4));
    CHECK(dag3.existsArc(3, 6));
    CHECK(dag3.existsArc(6, 5));
    CHECK(dag3.existsArc(6, 7));
    CHECK(dag3.existsArc(3, 8));
    CHECK(dag3.existsArc(6, 8));

    CHECK(schedule3 == schedule);
    CHECK(schedule2 != schedule);

    gum::Schedule*  schedule4 = schedule3.clone();
    const gum::DAG& dag4      = schedule4->internalDag();
    available_operations      = schedule4->availableOperations();
    CHECK(available_operations.size() == 2);
    CHECK(dag4.sizeNodes() == 8);
    CHECK(dag4.sizeArcs() == 10);
    CHECK(dag4.existsArc(1, 5));
    CHECK(dag4.existsArc(1, 6));
    CHECK(dag4.existsArc(2, 3));
    CHECK(dag4.existsArc(2, 4));
    CHECK(dag4.existsArc(3, 4));
    CHECK(dag4.existsArc(3, 6));
    CHECK(dag4.existsArc(6, 5));
    CHECK(dag4.existsArc(6, 7));
    CHECK(dag4.existsArc(3, 8));
    CHECK(dag4.existsArc(6, 8));
    CHECK(*schedule4 == schedule);
    delete schedule4;

    auto& op2 = const_cast< gum::ScheduleOperator& >(schedule3.operation(gum::NodeId(2)));
    op2.execute();
    CHECK(op2.isExecuted());
    std::vector< gum::NodeId > available_nodes;
    schedule3.updateAfterExecution(op2, available_nodes, true);
    CHECK(available_nodes.size() == 1);
    CHECK(available_nodes[0] == gum::NodeId(3));

    available_operations = schedule3.availableOperations();
    CHECK(available_operations.size() == 2);
    CHECK(available_operations.contains(gum::NodeId(1)));
    CHECK(available_operations.contains(gum::NodeId(3)));

    available_operations = schedule.availableOperations();
    CHECK(available_operations.size() == 2);
    CHECK(available_operations.contains(gum::NodeId(1)));
    CHECK(available_operations.contains(gum::NodeId(2)));

    comb2.execute();
    const auto& op2_res
        = dynamic_cast< const gum::ScheduleMultiDim< gum::Tensor< double > >& >(*op2.results()[0]);
    CHECK(result2.hasSameVariables(op2_res));
    CHECK(result2.hasSameContent(op2_res));
    CHECK(!op2_res.isAbstract());
    CHECK(!result2.isAbstract());

    auto& op1 = const_cast< gum::ScheduleOperator& >(schedule3.operation(gum::NodeId(1)));
    op1.execute();
    schedule3.updateAfterExecution(gum::NodeId(1), available_nodes, true);
    CHECK(available_nodes.size() == 0);
    available_operations = schedule3.availableOperations();
    CHECK(available_operations.size() == 1);
    CHECK(available_operations.contains(gum::NodeId(3)));

    CHECK_THROWS_AS(schedule3.updateAfterExecution(gum::NodeId(3), available_nodes, true),
                    const gum::UnexecutedScheduleOperation&);
    CHECK_THROWS_AS(schedule3.updateAfterExecution(gum::NodeId(1), available_nodes, true),
                    const gum::UnknownScheduleOperation&);
    CHECK_THROWS_AS(schedule3.updateAfterExecution(gum::NodeId(4), available_nodes, true),
                    const gum::UnavailableScheduleOperation&);

    comb1.execute();
    const auto& op1_res
        = dynamic_cast< const gum::ScheduleMultiDim< gum::Tensor< double > >& >(*op1.results()[0]);
    CHECK(result1.hasSameVariables(op1_res));
    CHECK(result1.hasSameContent(op1_res));

    auto& op3 = const_cast< gum::ScheduleOperator& >(schedule3.operation(gum::NodeId(3)));
    op3.execute();
    schedule3.updateAfterExecution(gum::NodeId(3), available_nodes, true);
    CHECK(available_nodes.size() == 2);
    CHECK(((available_nodes[0] == gum::NodeId(4)) || (available_nodes[0] == gum::NodeId(6))));
    CHECK(((available_nodes[1] == gum::NodeId(4)) || (available_nodes[1] == gum::NodeId(6))));
    available_operations = schedule3.availableOperations();
    CHECK(available_operations.size() == 2);
    CHECK(available_operations.contains(gum::NodeId(4)));
    CHECK(available_operations.contains(gum::NodeId(6)));

    comb3.execute();
    const auto& op3_res
        = dynamic_cast< const gum::ScheduleMultiDim< gum::Tensor< double > >& >(*op3.results()[0]);
    CHECK(result3.hasSameVariables(op3_res));
    CHECK(result3.hasSameContent(op3_res));

    auto& op4 = const_cast< gum::ScheduleOperator& >(schedule3.operation(gum::NodeId(4)));
    CHECK(!op2_res.isAbstract());
    op4.execute();
    CHECK(op2_res.isAbstract());
    schedule3.updateAfterExecution(gum::NodeId(4), available_nodes, true);
    CHECK(available_nodes.size() == 0);
    available_operations = schedule3.availableOperations();
    CHECK(available_operations.size() == 1);
    CHECK(available_operations.contains(gum::NodeId(6)));

    auto& op6 = const_cast< gum::ScheduleOperator& >(schedule3.operation(gum::NodeId(6)));
    op6.execute();
    schedule3.updateAfterExecution(gum::NodeId(6), available_nodes, true);
    CHECK(available_nodes.size() == 3);
    available_operations = schedule3.availableOperations();
    CHECK(available_operations.size() == 3);
    CHECK(available_operations.contains(gum::NodeId(5)));
    CHECK(available_operations.contains(gum::NodeId(7)));
    CHECK(available_operations.contains(gum::NodeId(8)));

    comb4.execute();
    const auto& op6_res
        = dynamic_cast< const gum::ScheduleMultiDim< gum::Tensor< double > >& >(*op6.results()[0]);
    CHECK(result4.hasSameVariables(op6_res));
    CHECK(result4.hasSameContent(op6_res));
    CHECK(!result4.isAbstract());
    CHECK(!op6_res.isAbstract());

    for (unsigned int i = 0; i < vars.size(); ++i)
      delete vars[i];
  }

  GUM_TEST(_del_store) {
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
    gum::ScheduleMultiDim< gum::Tensor< double > > f1(pot1, false);

    gum::Tensor< double > pot2;
    pot2 << *(vars[1]) << *(vars[2]) << *(vars[3]);
    pot2.random();
    gum::ScheduleMultiDim< gum::Tensor< double > > f2(pot2, false);

    gum::Tensor< double > pot3;
    pot3 << *(vars[4]) << *(vars[6]) << *(vars[3]);
    pot3.random();
    gum::ScheduleMultiDim< gum::Tensor< double > > f3(pot3, false);

    gum::ScheduleBinaryCombination< gum::Tensor< double >,
                                    gum::Tensor< double >,
                                    gum::Tensor< double > >
                                                          comb(f1, f2, myadd);
    const gum::ScheduleMultiDim< gum::Tensor< double > >& result1 = comb.result();

    gum::ScheduleDeletion< gum::Tensor< double > > del(result1);

    gum::VariableSet del_vars;
    del_vars << vars[2] << vars[1];
    gum::ScheduleProjection< gum::Tensor< double > >      myproj(result1, del_vars, myProjectSum);
    const gum::ScheduleMultiDim< gum::Tensor< double > >& result2 = myproj.result();

    std::vector< gum::Tensor< double > >                       vect;
    gum::ScheduleStorage< gum::Tensor< double >, std::vector > store(result2, vect);

    gum::Schedule schedule;
    GUM_CHECK_ASSERT_THROWS_NOTHING(schedule.insertScheduleMultiDim(f1));
    GUM_CHECK_ASSERT_THROWS_NOTHING(schedule.insertScheduleMultiDim(f2));
    GUM_CHECK_ASSERT_THROWS_NOTHING(schedule.insertScheduleMultiDim(f3));
    GUM_CHECK_ASSERT_THROWS_NOTHING(schedule.insertOperation(comb));
    GUM_CHECK_ASSERT_THROWS_NOTHING(schedule.insertOperation(myproj));
    GUM_CHECK_ASSERT_THROWS_NOTHING(schedule.insertOperation(del));
    GUM_CHECK_ASSERT_THROWS_NOTHING(schedule.insertOperation(store));

    gum::NodeSet               available_operations = schedule.availableOperations();
    std::vector< gum::NodeId > available_nodes;
    CHECK(available_operations.size() == 1);
    gum::ScheduleOperator& op1
        = const_cast< gum::ScheduleOperator& >(schedule.operation(*available_operations.begin()));
    op1.execute();
    CHECK(op1.isExecuted());
    schedule.updateAfterExecution(op1, available_nodes, true);

    available_operations = schedule.availableOperations();
    CHECK(available_operations.size() == 1);
    gum::ScheduleOperator& op2
        = const_cast< gum::ScheduleOperator& >(schedule.operation(*available_operations.begin()));
    op2.execute();
    CHECK(op2.isExecuted());
    schedule.updateAfterExecution(op2, available_nodes, false);

    available_operations = schedule.availableOperations();
    CHECK(available_operations.size() == 2);
    gum::ScheduleOperator& op3
        = const_cast< gum::ScheduleOperator& >(schedule.operation(*available_operations.begin()));
    op3.execute();
    CHECK(op3.isExecuted());
    schedule.updateAfterExecution(op3, available_nodes, false);

    available_operations = schedule.availableOperations();
    CHECK(available_operations.size() == 1);
    gum::ScheduleOperator& op4
        = const_cast< gum::ScheduleOperator& >(schedule.operation(*available_operations.begin()));
    op4.execute();
    CHECK(op4.isExecuted());

    CHECK(vect.size() == 1);
    comb.execute();
    myproj.execute();
    del.execute();
    CHECK(result2.multiDim() == vect[0]);

    gum::Schedule schedule2;
    schedule2.insertScheduleMultiDim(f1);
    schedule2.insertScheduleMultiDim(f2);
    schedule2.insertScheduleMultiDim(f3);
    const auto& xcomb = schedule2.emplaceBinaryCombination(f1, f2, myadd);
    const auto  xres1
        = static_cast< const gum::ScheduleMultiDim< gum::Tensor< double > >* >(xcomb.results()[0]);
    const auto& xproj = schedule2.emplaceProjection(*xres1, del_vars, myProjectSum);
    const auto  xres2
        = static_cast< const gum::ScheduleMultiDim< gum::Tensor< double > >* >(xproj.results()[0]);
    schedule2.emplaceDeletion(*xres1);
    schedule2.emplaceStorage(*xres2, vect);

    CHECK(schedule2.internalDag().sizeNodes() == 4);

    available_operations = schedule2.availableOperations();
    CHECK(available_operations.size() == 1);
    gum::ScheduleOperator& xop1
        = const_cast< gum::ScheduleOperator& >(schedule2.operation(*available_operations.begin()));
    xop1.execute();
    CHECK(xop1.isExecuted());
    schedule2.updateAfterExecution(xop1, available_nodes, true);

    available_operations = schedule2.availableOperations();
    CHECK(available_operations.size() == 1);
    gum::ScheduleOperator& xop2
        = const_cast< gum::ScheduleOperator& >(schedule2.operation(*available_operations.begin()));
    xop2.execute();
    CHECK(xop2.isExecuted());
    schedule2.updateAfterExecution(xop2, available_nodes, false);

    available_operations = schedule2.availableOperations();
    CHECK(available_operations.size() == 2);
    gum::ScheduleOperator& xop3
        = const_cast< gum::ScheduleOperator& >(schedule2.operation(*available_operations.begin()));
    xop3.execute();
    CHECK(xop3.isExecuted());
    schedule2.updateAfterExecution(xop3, available_nodes, false);

    available_operations = schedule2.availableOperations();
    CHECK(available_operations.size() == 1);
    gum::ScheduleOperator& xop4
        = const_cast< gum::ScheduleOperator& >(schedule2.operation(*available_operations.begin()));
    xop4.execute();
    CHECK(xop4.isExecuted());

    CHECK(vect.size() == 2);
    CHECK(result2.multiDim() == vect[0]);
    CHECK(result2.multiDim() == vect[1]);

    for (unsigned int i = 0; i < vars.size(); ++i)
      delete vars[i];
  }

  // a post-processing set on an operation of a schedule: the operations using its result see the
  // post-processed table
  GUM_TEST(ResultPostProcessing) {
    gum::RangeVariable    a("a", "", 0, 1);
    gum::RangeVariable    b("b", "", 0, 2);
    gum::RangeVariable    c("c", "", 0, 1);
    gum::Tensor< double > pot;
    pot << a << b << c;
    pot.fillWith(
        {1e-300, 3e-301, 0, 7e-302, 2e-300, 5e-305, 4e-301, 1e-300, 6e-302, 0, 1e-301, 2e-300});

    for (const bool parallel: {false, true}) {
      gum::ScheduleMultiDim< gum::Tensor< double > >   f(pot, false);
      gum::ScheduleProjection< gum::Tensor< double > > proj(f, gum::VariableSet{&c}, sum);
      gum::ScheduleProjection< gum::Tensor< double > > after(proj.result(),
                                                             gum::VariableSet{&b},
                                                             sum);
      gum::Schedule                                    schedule;
      const auto                                       xf     = schedule.insertScheduleMultiDim(f);
      const auto&                                      xproj  = schedule.insertOperation(proj);
      const auto&                                      xafter = schedule.insertOperation(after);

      int value = 1000;
      schedule.setResultPostProcessing(*xproj.results()[0], post, &value);
      CHECK_THROWS_AS(schedule.setResultPostProcessing(*xf, post, &value),
                      const gum::OperationNotAllowed&);   // a source, not computed
      CHECK_THROWS_AS(schedule.setResultPostProcessing(f, post, &value),
                      const gum::NotFound&);              // not in the schedule (it holds a copy)

      if (parallel) gum::SchedulerParallel().execute(schedule);
      else gum::SchedulerSequential().execute(schedule);

      const auto ac = pot.sumOut(gum::VariableSet{&c});
      int        expected;
      CHECK(gum::exponentOfMax(ac, expected));
      CHECK_EQ(value, expected);

      const auto& res    = dynamic_cast< const gum::ScheduleMultiDim< gum::Tensor< double > >& >(
                               *xafter.results()[0])
                               .multiDim();
      const auto  a_only = ac.sumOut(gum::VariableSet{&b});
      gum::Instantiation inst(a_only);
      for (inst.setFirst(); !inst.end(); ++inst)
        CHECK_EQ(res[inst], std::ldexp(a_only[inst], -value));   // exact

      // the projection is executed: a post-processing would have no effect, it is refused
      CHECK_THROWS_AS(schedule.setResultPostProcessing(*xproj.results()[0], post, &value),
                      const gum::OperationNotAllowed&);
    }
  }

  // a post-processing is set only on an operation whose arguments and result have its type: a
  // combination of two Tensor<double> into a Tensor<float>, or a post-processing of Tensor<float>
  // on an operation of Tensor<double>, are refused
  GUM_TEST(ResultPostProcessingOfAnotherType) {
    gum::RangeVariable    a("a", "", 0, 1);
    gum::RangeVariable    b("b", "", 0, 2);
    gum::Tensor< double > t1, t2;
    t1 << a << b;
    t1.fillWith({1, 2, 3, 4, 5, 6});
    t2 << b;
    t2.fillWith({1, 2, 3});
    // never executed: the schedule is only built
    gum::Tensor< float > (*to_float)(const gum::Tensor< double >&, const gum::Tensor< double >&)
        = [](const gum::Tensor< double >&, const gum::Tensor< double >&) {
            return gum::Tensor< float >();
          };
    int (*post_float)(gum::Tensor< float >&)
        = [](gum::Tensor< float >& t) { return gum::scaleIfBeyond(t, 0); };

    gum::ScheduleMultiDim< gum::Tensor< double > > f1(t1, false);
    gum::ScheduleMultiDim< gum::Tensor< double > > f2(t2, false);
    gum::ScheduleBinaryCombination< gum::Tensor< double >,
                                    gum::Tensor< double >,
                                    gum::Tensor< float > >
                                                     hetero(f1, f2, to_float);
    gum::ScheduleProjection< gum::Tensor< double > > proj(f1, gum::VariableSet{&a}, sum);
    gum::Schedule                                    schedule;
    schedule.insertScheduleMultiDim(f1);
    schedule.insertScheduleMultiDim(f2);
    const auto& xhetero = schedule.insertOperation(hetero);
    const auto& xproj   = schedule.insertOperation(proj);

    int value = 1000;
    CHECK_THROWS_AS(schedule.setResultPostProcessing(*xhetero.results()[0], post_float, &value),
                    const gum::OperationNotAllowed&);
    CHECK_THROWS_AS(schedule.setResultPostProcessing(*xhetero.results()[0], post, &value),
                    const gum::OperationNotAllowed&);
    CHECK_THROWS_AS(schedule.setResultPostProcessing(*xproj.results()[0], post_float, &value),
                    const gum::OperationNotAllowed&);
    CHECK_EQ(value, 1000);
  }

  // two post-processings of a schedule, on a binary combination and on a projection, executed in
  // parallel each with its own value; the post-processing is part of the schedule (operator==),
  // and setting nullptr removes it
  GUM_TEST(ResultPostProcessingOfSeveralOperations) {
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
    gum::Tensor< double > t3;
    t3 << a;
    t3.fillWith({1e250, 3e250});

    int expected_comb, expected_proj;
    CHECK(gum::exponentOfMax(t1 * t2, expected_comb));
    CHECK(gum::exponentOfMax(t3.sumOut(gum::VariableSet{&a}), expected_proj));

    gum::ScheduleMultiDim< gum::Tensor< double > >   f1(t1, false);
    gum::ScheduleMultiDim< gum::Tensor< double > >   f2(t2, false);
    gum::ScheduleMultiDim< gum::Tensor< double > >   f3(t3, false);
    Combination                                      comb(f1, f2, mult);
    gum::ScheduleProjection< gum::Tensor< double > > proj(f3, gum::VariableSet{&a}, sum);
    const auto                                       build = [&](gum::Schedule& schedule) {
      schedule.insertScheduleMultiDim(f1);
      schedule.insertScheduleMultiDim(f2);
      schedule.insertScheduleMultiDim(f3);
      return std::pair< const gum::ScheduleOperator*, const gum::ScheduleOperator* >{
          &schedule.insertOperation(comb),
          &schedule.insertOperation(proj)};
    };

    gum::Schedule schedule, reference;
    const auto [xcomb, xproj] = build(schedule);
    build(reference);
    CHECK(schedule == reference);

    int value_comb = 1000, value_proj = 1000;
    schedule.setResultPostProcessing(*xcomb->results()[0], post, &value_comb);
    schedule.setResultPostProcessing(*xproj->results()[0], post, &value_proj);
    CHECK(schedule != reference);
    const gum::Schedule copy(schedule);
    CHECK(copy == schedule);

    gum::SchedulerParallel().execute(schedule);
    CHECK_EQ(value_comb, expected_comb);
    CHECK_EQ(value_proj, expected_proj);
    for (const auto* op: {xcomb, xproj}) {
      const auto& res
          = dynamic_cast< const gum::ScheduleMultiDim< gum::Tensor< double > >& >(*op->results()[0])
                .multiDim();
      CHECK_GE(res.max(), 0.5);
      CHECK_LT(res.max(), 1.0);
    }

    // nullptr removes the post-processing: the same schedule as the reference again
    gum::Schedule removed;
    const auto*   rcomb = build(removed).first;
    removed.setResultPostProcessing(*rcomb->results()[0], post, &value_comb);
    removed.setResultPostProcessing< gum::Tensor< double > >(*rcomb->results()[0],
                                                             nullptr,
                                                             nullptr);
    CHECK(removed == reference);
  }

  // an operation raising under SchedulerParallel (here, its post-processing): the exception
  // reaches the caller. Before the fix, the other threads waited forever for the operations
  // that would never be executed. The schedule is built and executed in a detached thread so
  // that a regression fails the test (after the timeout) instead of blocking the whole suite.
  GUM_TEST(ExceptionInAnOperationExecutedInParallel) {
    auto raised = std::make_shared< std::promise< bool > >();
    auto future = raised->get_future();

    std::thread([raised] {
      gum::RangeVariable    a("a", "", 0, 1);
      gum::RangeVariable    b("b", "", 0, 2);
      gum::Tensor< double > pot;
      pot << a << b;
      pot.fillWith({1, 2, 3, 4, 5, 6});

      // 8 independent chains of 2 projections: several threads are busy when one raises
      using Source     = gum::ScheduleMultiDim< gum::Tensor< double > >;
      using Projection = gum::ScheduleProjection< gum::Tensor< double > >;
      std::vector< std::unique_ptr< Source > >     sources;
      std::vector< std::unique_ptr< Projection > > projections;
      gum::Schedule                                schedule;
      std::vector< const gum::ScheduleOperator* >  first_projections;
      for (int i = 0; i < 8; ++i) {
        sources.push_back(std::make_unique< Source >(pot, false));
        schedule.insertScheduleMultiDim(*sources.back());
        projections.push_back(
            std::make_unique< Projection >(*sources.back(), gum::VariableSet{&b}, sum));
        first_projections.push_back(&schedule.insertOperation(*projections.back()));
        projections.push_back(std::make_unique< Projection >(projections.back()->result(),
                                                             gum::VariableSet{&a},
                                                             sum));
        schedule.insertOperation(*projections.back());
      }
      int value = 0;
      schedule.setResultPostProcessing(*first_projections[3]->results()[0], throwing, &value);

      try {
        gum::SchedulerParallel(4).execute(schedule);
        raised->set_value(false);
      } catch (const gum::FatalError&) { raised->set_value(true); } catch (...) {
        raised->set_value(false);
      }
    }).detach();

    const auto status = future.wait_for(std::chrono::seconds(30));
    CHECK_MESSAGE(status == std::future_status::ready, "SchedulerParallel blocked");
    if (status == std::future_status::ready) CHECK(future.get());
  }

} /* namespace gum_tests */
