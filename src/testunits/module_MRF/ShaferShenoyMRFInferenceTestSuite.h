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
#include <limits>
#include <string>
#include <vector>

#include <agrum/base/core/configuration/configuration.h>
#include <agrum/base/multidim/tensor.h>
#include <agrum/base/variables/discretizedVariable.h>
#include <agrum/base/variables/rangeVariable.h>
#include <agrum/BN/BayesNet.h>
#include <agrum/BN/inference/lazyPropagation.h>
#include <agrum/MRF/inference/ShaferShenoyMRFInference.h>
#include <agrum/MRF/MarkovRandomField.h>

#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

namespace gum_tests {
  struct ShaferShenoyMRFInferenceTestSuite {
    public:
    // namespace gum_tests

    static gum::Tensor< double > pAC(const gum::MarkovRandomField< double >& mn) {
      gum::Tensor< double > joint;
      for (auto& [nods, factor]: mn.factors()) {
        joint *= *factor;
      }
      joint.normalize();
      return joint.sumOut({&mn.variable("B")});
    }

    static gum::Tensor< double > pAB(const gum::MarkovRandomField< double >& mn) {
      gum::Tensor< double > joint;
      for (auto& [nods, factor]: mn.factors()) {
        joint *= *factor;
      }
      joint.normalize();
      return joint.sumOut({&mn.variable("C")});
    }

    // chain of factors {X(i-2), X(i-1), Xi} over n variables with 10 values. Each factor is filled
    // with value, or randomly if value < 0. With uniform factors, the partition function is
    // 10^n * value^(n-2) and every configuration has the same probability
    static gum::MarkovRandomField< double > chain(gum::Size n, double value) {
      gum::MarkovRandomField< double > mn;
      for (gum::Idx i = 0; i < n; ++i)
        mn.add(gum::RangeVariable("X" + std::to_string(i), "", 0, 9));
      for (gum::Idx i = 2; i < n; ++i) {
        const auto& factor = mn.addFactor(gum::NodeSet{i - 2, i - 1, i});
        if (value >= 0) factor.fillWith(value);
        else factor.random();
      }
      return mn;
    }

    // A--B--C: f(A, B=0) = 1, f(A, B=1) = [1e-200, 3e-200] ; g(B=0, C) = 0, g(B=1, C) = [1e-150,
    // 3e-150]. The message sent to {B, C} (B = 1 at 4e-200) times g underflows (4e-350) although
    // the posteriors are well defined. with_pad: B--Pad, Pad with 600001 values and a uniform
    // factor, so that the cliques hold more than 10^6 values (schedules)
    static gum::MarkovRandomField< double > messageAndFactorBelowTheSmallestDouble(bool with_pad) {
      auto        mn = gum::MarkovRandomField< double >::fastPrototype("A--B;B--C");
      const auto& a  = mn.variable("A");
      const auto& b  = mn.variable("B");
      const auto& c  = mn.variable("C");

      gum::Tensor< double > f;
      f << a << b;
      for (gum::Instantiation inst(f); !inst.end(); ++inst)
        f.set(inst, inst.val(b) == 0 ? 1.0 : (inst.val(a) == 0 ? 1e-200 : 3e-200));
      mn.factor(std::vector< std::string >{"A", "B"}).fillWith(f);

      gum::Tensor< double > g;
      g << b << c;
      for (gum::Instantiation inst(g); !inst.end(); ++inst)
        g.set(inst, inst.val(b) == 0 ? 0.0 : (inst.val(c) == 0 ? 1e-150 : 3e-150));
      mn.factor(std::vector< std::string >{"B", "C"}).fillWith(g);

      if (with_pad) {
        mn.add(gum::RangeVariable("Pad", "", 0, 600000));
        mn.addFactor(std::vector< std::string >{"B", "Pad"}).fillWith(1.0 / 600001.0);
      }
      return mn;
    }

    // the same MRF with every factor multiplied by k
    static gum::MarkovRandomField< double > scaled(const gum::MarkovRandomField< double >& mn,
                                                   double                                  k) {
      gum::MarkovRandomField< double > res(mn);
      for (const auto& [nodes, factor]: res.factors())
        factor->scale(k);
      return res;
    }
  };

  GUM_TEST(Constructor) {
    auto mn = gum::MarkovRandomField< double >::fastPrototype("A--B--C;C--D;C--E--F");
    gum::ShaferShenoyMRFInference< double > ie(&mn);
  }

  GUM_TEST(SimpleInference) {
    auto mn = gum::MarkovRandomField< double >::fastPrototype("A--B--C;C--D;C--E--F");
    gum::ShaferShenoyMRFInference< double > ie(&mn);
    ie.makeInference();
  }

  GUM_TEST(CompareInferenceTree) {
    auto bn = gum::BayesNet< double >::fastPrototype("A->B<-C->D<-E;B->F;D->G;");
    gum::LazyPropagation< double > iebn(&bn);
    iebn.makeInference();

    auto                                    mn = gum::MarkovRandomField< double >::fromBN(bn);
    gum::ShaferShenoyMRFInference< double > iemn(&mn);
    iemn.makeInference();

    for (const auto n: bn.nodes()) {
      const std::string&           name   = bn.variable(n).name();
      const gum::Tensor< double >& postbn = iebn.posterior(name);

      gum::Tensor< double > postmn;
      postmn.add(bn.variable(n));
      postmn.fillWith(iemn.posterior(name));   // postmn using bn variable

      GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS_DELTA(postbn, postmn, 1e-7);
    }
  }

  GUM_TEST(CompareInferenceDAG) {
    auto bn = gum::BayesNet< double >::fastPrototype("A->B<-C->D<-E;B->F;D->F;");
    gum::LazyPropagation< double > iebn(&bn);
    iebn.makeInference();

    auto                                    mn = gum::MarkovRandomField< double >::fromBN(bn);
    gum::ShaferShenoyMRFInference< double > iemn(&mn);
    iemn.makeInference();

    for (const auto n: bn.nodes()) {
      const std::string&           name   = bn.variable(n).name();
      const gum::Tensor< double >& postbn = iebn.posterior(name);

      gum::Tensor< double > postmn;
      postmn.add(bn.variable(n));
      postmn.fillWith(iemn.posterior(name));   // postmn using bn variable

      GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS_DELTA(postbn, postmn, 1e-7);
    }
  }

  GUM_TEST(CompareInferenceTreeWithEvidence) {
    auto bn = gum::BayesNet< double >::fastPrototype("A->B<-C->D<-E;B->F;D->G;");
    gum::LazyPropagation< double > iebn(&bn);
    iebn.addEvidence("B", 1);
    iebn.makeInference();

    auto                                    mn = gum::MarkovRandomField< double >::fromBN(bn);
    gum::ShaferShenoyMRFInference< double > iemn(&mn);
    iemn.addEvidence("B", 1);
    iemn.makeInference();

    for (const auto n: bn.nodes()) {
      const std::string&           name   = bn.variable(n).name();
      const gum::Tensor< double >& postbn = iebn.posterior(name);

      gum::Tensor< double > postmn;
      postmn.add(bn.variable(n));
      postmn.fillWith(iemn.posterior(name));   // postmn using bn variable

      GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS_DELTA(postbn, postmn, 1e-7);
    }
  }

  GUM_TEST(CompareInferenceDAGWithEvidence) {
    auto bn = gum::BayesNet< double >::fastPrototype("A->B<-C->D<-E;B->F;D->F;");
    gum::LazyPropagation< double > iebn(&bn);
    iebn.addEvidence("B", 1);
    iebn.makeInference();

    auto                                    mn = gum::MarkovRandomField< double >::fromBN(bn);
    gum::ShaferShenoyMRFInference< double > iemn(&mn);
    iemn.addEvidence("B", 1);
    iemn.makeInference();

    for (const auto n: bn.nodes()) {
      const std::string&           name   = bn.variable(n).name();
      const gum::Tensor< double >& postbn = iebn.posterior(name);

      gum::Tensor< double > postmn;
      postmn.add(bn.variable(n));
      postmn.fillWith(iemn.posterior(name));   // postmn using bn variable

      GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS_DELTA(postbn, postmn, 1e-8);
    }
  }

  GUM_TEST(CompareInferenceDAGWithSoftEvidence) {
    auto bn = gum::BayesNet< double >::fastPrototype("A->B<-C->D<-E;B->F;D->F;");
    gum::LazyPropagation< double > iebn(&bn);
    iebn.addEvidence("B", std::vector< double >{0.8, 0.5});
    iebn.makeInference();

    auto                                    mn = gum::MarkovRandomField< double >::fromBN(bn);
    gum::ShaferShenoyMRFInference< double > iemn(&mn);
    iemn.addEvidence("B", std::vector< double >{0.8, 0.5});
    iemn.makeInference();

    for (const auto n: bn.nodes()) {
      const std::string&           name   = bn.variable(n).name();
      const gum::Tensor< double >& postbn = iebn.posterior(name);

      gum::Tensor< double > postmn;
      postmn.add(bn.variable(n));
      postmn.fillWith(iemn.posterior(name));   // postmn using bn variable

      GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS_DELTA(postbn, postmn, 1e-8);
    }
  }

  GUM_TEST(ClassicalInference) {
    auto mn = gum::MarkovRandomField< double >::fastPrototype("A--B--C;C--D;D--E--F;F--A");
    gum::ShaferShenoyMRFInference< double > iemn(&mn);
    iemn.addEvidence("B", 1);
    iemn.makeInference();

    for (const auto n: mn.nodes()) {
      CHECK((iemn.posterior(n).sum()) == doctest::Approx(1.0).epsilon(1e-8));
    }
  }

  GUM_TEST(SeparationInInference) {
    auto mn = gum::MarkovRandomField< double >::fastPrototype("A--B--C;C--D;D--E--F;F--A");
    gum::ShaferShenoyMRFInference< double > iemn(&mn);
    iemn.addEvidence("A", 0);
    iemn.addEvidence("D", 1);
    iemn.makeInference();
    gum::Tensor< double > Cwithout_evB(iemn.posterior("C"));
    gum::Tensor< double > Ewithout_evB(iemn.posterior("E"));

    iemn.eraseAllEvidence();
    iemn.addEvidence("A", 0);
    iemn.addEvidence("D", 1);
    iemn.addEvidence("B", 0);
    iemn.makeInference();
    gum::Tensor< double > Cwith_evB0(iemn.posterior("C"));
    gum::Tensor< double > Ewith_evB0(iemn.posterior("E"));

    iemn.eraseAllEvidence();
    iemn.addEvidence("A", 0);
    iemn.addEvidence("D", 1);
    iemn.addEvidence("B", 1);
    iemn.makeInference();
    gum::Tensor< double > Cwith_evB1(iemn.posterior("C"));
    gum::Tensor< double > Ewith_evB1(iemn.posterior("E"));

    CHECK_GT(gum_tests::maxAbsDiff(Cwithout_evB, Cwith_evB0), 1e-8);
    CHECK_GT(gum_tests::maxAbsDiff(Cwithout_evB, Cwith_evB1), 1e-8);
    CHECK_GT(gum_tests::maxAbsDiff(Cwith_evB1, Cwith_evB0), 1e-8);

    GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS_DELTA(Ewithout_evB, Ewith_evB0, 1e-8);
    GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS_DELTA(Ewithout_evB, Ewith_evB1, 1e-8);
    GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS_DELTA(Ewith_evB1, Ewith_evB0, 1e-8);
  }

  GUM_TEST(IndependencyInference) {
    auto mn = gum::MarkovRandomField< double >::fastPrototype("A;B;C;D;E;F");
    gum::ShaferShenoyMRFInference< double > iemn(&mn);
    iemn.addEvidence("B", 1);
    iemn.makeInference();

    for (const auto n: mn.nodes()) {
      CHECK((iemn.posterior(n).sum()) == doctest::Approx(1.0).epsilon(1e-8));
    }
  }

  GUM_TEST(IncrementalInference) {
    auto mn = gum::MarkovRandomField< double >::fastPrototype("A--B--C;C--D;D--E--F;F--A");

    {
      gum::ShaferShenoyMRFInference< double > ie(&mn);
      ie.addEvidence("A", 0);
      ie.addEvidence("D", 1);
      ie.addEvidence("B", 0);
      ie.makeInference();

      gum::ShaferShenoyMRFInference< double > ie2(&mn);
      ie2.addEvidence("A", 1);
      ie2.addEvidence("D", 1);
      ie2.addEvidence("B", 1);
      ie2.makeInference();

      ie2.chgEvidence("A", 0);
      ie2.chgEvidence("B", 0);
      ie2.makeInference();

      for (const auto n: mn.nodes()) {
        GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS_DELTA(ie2.posterior(n), ie.posterior(n), 1e-8);
      }
    }

    {
      gum::ShaferShenoyMRFInference< double > ie(&mn);
      ie.addEvidence("A", 0);
      ie.addEvidence("D", 1);
      ie.addEvidence("B", 0);
      ie.makeInference();

      gum::ShaferShenoyMRFInference< double > ie2(&mn);
      ie2.addEvidence("A", 0);
      ie2.addEvidence("D", 0);
      ie2.addEvidence("B", 0);
      ie2.makeInference();

      ie2.chgEvidence("D", 1);
      ie2.makeInference();

      for (const auto n: mn.nodes()) {
        GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS_DELTA(ie2.posterior(n), ie.posterior(n), 1e-8);
      }
    }
  }

  GUM_TEST(IncrementalInferenceWithSoftEvidence) {
    auto mn = gum::MarkovRandomField< double >::fastPrototype("A--B--C;C--D;D--E--F;F--A");

    {
      gum::ShaferShenoyMRFInference< double > ie(&mn);
      ie.addEvidence("A", std::vector< double >{0.3, 0.9});
      ie.addEvidence("D", std::vector< double >{0.5, 0.2});
      ie.addEvidence("B", 0);
      ie.makeInference();

      gum::ShaferShenoyMRFInference< double > ie2(&mn);
      ie2.addEvidence("A", std::vector< double >{0.5, 0.2});
      ie2.addEvidence("D", std::vector< double >{0.5, 0.2});
      ie2.addEvidence("B", std::vector< double >{0.5, 0.2});
      ie2.makeInference();

      ie2.chgEvidence("A", std::vector< double >{0.3, 0.9});
      ie2.chgEvidence("B", 0);
      ie2.makeInference();

      for (const auto n: mn.nodes()) {
        GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS_DELTA(ie2.posterior(n), ie.posterior(n), 1e-8);
      }
    }
  }

  GUM_TEST(JointTargetFromExistingJoint) {
    // explicit jointtarget
    // gum::Tensor< double > p;
    {
      auto mn = gum::MarkovRandomField< double >::fastPrototype("A--B;B--C");

      gum::ShaferShenoyMRFInference< double > ie(&mn);
      ie.makeInference();
      CHECK_THROWS_AS(auto p = ie.jointPosterior({0, 2}), const gum::UndefinedElement&);
    }
    {
      auto mn = gum::MarkovRandomField< double >::fastPrototype("A--B;B--C");
      gum::ShaferShenoyMRFInference< double > ie(&mn);
      ie.addJointTarget({0, 2});
      ie.makeInference();
      auto p = ie.jointPosterior({0, 2});
      GUM_CHECK_TENSOR_ALMOST_EQUALS(p, pAC(mn));
    }
    {
      auto mn = gum::MarkovRandomField< double >::fastPrototype("A--B;B--C");
      gum::ShaferShenoyMRFInference< double > ie(&mn);
      ie.addJointTarget({0, 2});

      try {
        auto p = ie.jointPosterior({0, 2});
        GUM_CHECK_TENSOR_ALMOST_EQUALS(p, pAC(mn));
      } catch (gum::Exception& e) { GUM_SHOWERROR(e) }
    }
    // implicit jointtarget as factor
    {
      auto mn = gum::MarkovRandomField< double >::fastPrototype("A--B;B--C");
      gum::ShaferShenoyMRFInference< double > ie(&mn);
      ie.makeInference();
      auto p = ie.jointPosterior({0, 1});
      GUM_CHECK_TENSOR_ALMOST_EQUALS(p, pAB(mn));
    }
    {
      auto mn = gum::MarkovRandomField< double >::fastPrototype("A--B;B--C");
      gum::ShaferShenoyMRFInference< double > ie(&mn);
      ie.addJointTarget({0, 1});
      ie.makeInference();
      auto p = ie.jointPosterior({0, 1});
      GUM_CHECK_TENSOR_ALMOST_EQUALS(p, pAB(mn));
    }
    // implicit jointtarget as subset of clique in junction tree
    {
      auto mn = gum::MarkovRandomField< double >::fastPrototype("A--B;B--C;A--C");
      gum::ShaferShenoyMRFInference< double > ie(&mn);
      ie.makeInference();
      auto p = ie.jointPosterior({0, 2});
      GUM_CHECK_TENSOR_ALMOST_EQUALS(p, pAC(mn));
    }
    {
      auto mn = gum::MarkovRandomField< double >::fastPrototype("A--B;B--C;A--C");
      gum::ShaferShenoyMRFInference< double > ie(&mn);
      ie.addJointTarget({0, 2});
      ie.makeInference();
      auto p = ie.jointPosterior({0, 2});
      GUM_CHECK_TENSOR_ALMOST_EQUALS(p, pAC(mn));
    }
  }

  GUM_TEST(DeclaredJointTargetsAreListed) {
    // a joint target included in a factor (or in a clique) is listed as in a Bayesian network
    auto mn = gum::MarkovRandomField< double >::fastPrototype("A--B;B--C;C--D");
    gum::ShaferShenoyMRFInference< double > ie(&mn);
    ie.addTarget(mn.idFromName("D"));
    ie.addJointTarget(mn.nodeset({"A", "B"}));
    CHECK(ie.isJointTarget(mn.nodeset({"A", "B"})));
    CHECK_EQ(ie.nbrJointTargets(), static_cast< gum::Size >(1));
    CHECK_EQ(ie.jointTargets(), gum::Set< gum::NodeSet >{mn.nodeset({"A", "B"})});
    gum::Tensor< double > joint;
    for (const auto& [nodes, factor]: mn.factors())
      joint *= *factor;
    const auto expected = joint.normalize().sumIn({&mn.variable("A"), &mn.variable("B")});
    GUM_CHECK_TENSOR_ALMOST_EQUALS(ie.jointPosterior(mn.nodeset({"A", "B"})), expected);

    // a subset of a joint target is not listed (it is computed from the joint target)
    ie.addJointTarget(mn.nodeset({"A"}));
    CHECK_EQ(ie.nbrJointTargets(), static_cast< gum::Size >(1));

    ie.eraseJointTarget(mn.nodeset({"A", "B"}));
    CHECK_EQ(ie.nbrJointTargets(), static_cast< gum::Size >(0));
  }

  GUM_TEST(IrrelevantSoftEvidence) {
    auto                  mn = gum::MarkovRandomField< double >::fastPrototype("A--B--C;D--C--E");
    gum::Tensor< double > psoft;
    gum::Tensor< double > phard;

    auto hardevC = gum::Tensor< double >();
    hardevC.add(mn.variable("C"));
    hardevC.fillWith({0, 1});

    {
      auto hardev = gum::Tensor< double >();
      hardev.add(mn.variable("A"));
      hardev.fillWith({0, 1});

      gum::ShaferShenoyMRFInference ie(&mn);
      ie.addEvidence(hardevC);
      ie.addEvidence(hardev);
      ie.addTarget("E");
      GUM_CHECK_ASSERT_THROWS_NOTHING(ie.makeInference());
      phard = gum::Tensor(ie.posterior("E"));
    }
    {
      auto softev = gum::Tensor< double >();
      softev.add(mn.variable("A"));
      softev.fillWith({0.5, 1});

      gum::ShaferShenoyMRFInference ie(&mn);
      ie.addEvidence(hardevC);
      ie.addEvidence(softev);
      ie.addTarget("E");
      GUM_CHECK_ASSERT_THROWS_NOTHING(ie.makeInference());
      psoft = gum::Tensor(ie.posterior("E"));
    }
    GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS(phard, psoft);
  }

  GUM_TEST(JointPosteriorOfSubsetOfFactorScope) {
    // {A} is not a declared joint target: it is computed from the scope {A,B} of a factor, which
    // must be marginalized down to {A}.
    auto mn = gum::MarkovRandomField< double >::fastPrototype("A--B;B--C");
    mn.factor(std::vector< std::string >{"A", "B"}).fillWith({0.8, 0.2, 0.2, 0.8});
    mn.factor(std::vector< std::string >{"B", "C"}).fillWith({0.8, 0.2, 0.2, 0.8});

    gum::ShaferShenoyMRFInference< double > ie(&mn);
    ie.makeInference();

    const auto& joint = ie.jointPosterior(gum::NodeSet{mn.idFromName("A")});
    CHECK_EQ(joint.nbrDim(), static_cast< gum::Size >(1));
    CHECK(joint.contains(mn.variable("A")));
    GUM_CHECK_TENSOR_ALMOST_EQUALS(joint, ie.posterior("A"));
  }

  GUM_TEST(EvidenceProbabilityIsNormalizedOverAllComponents) {
    // two connected components; the only target (A) is not in the component with evidence (C).
    // P(e) = Z(e) / Z with Z = 2 * 2 and Z(e) = 2 * (0.2 + 0.4) (both factors have rows summing
    // to 1).
    auto mn = gum::MarkovRandomField< double >::fastPrototype("A--B;C--D");
    mn.factor(std::vector< std::string >{"A", "B"}).fillWith({0.8, 0.2, 0.2, 0.8});
    mn.factor(std::vector< std::string >{"C", "D"}).fillWith({0.6, 0.4, 0.4, 0.6});

    gum::ShaferShenoyMRFInference< double > ie(&mn);
    ie.eraseAllTargets();
    ie.addTarget("A");
    ie.addEvidence("C", std::vector< double >{0.2, 0.4});
    CHECK_EQ(ie.evidenceProbability(), doctest::Approx(0.3));

    // Z is kept by the engine: changing the evidence still gives the right P(e) = 2 * 0.8 / 4
    ie.chgEvidence("C", std::vector< double >{0.4, 0.4});
    CHECK_EQ(ie.evidenceProbability(), doctest::Approx(0.4));

    // without evidence, P(e) = 1
    gum::ShaferShenoyMRFInference< double > ie2(&mn);
    CHECK_EQ(ie2.evidenceProbability(), doctest::Approx(1.0));
  }

  GUM_TEST(ImpactsKeepTheTargetsAndTheEvidence) {
    // evidenceImpact, evidenceJointImpact and jointMutualInformation run their own inferences: the
    // targets and the evidence of the user must be restored afterwards. ({B,D} is not covered by a
    // factor, hence it is a true joint target)
    auto mn = gum::MarkovRandomField< double >::fastPrototype("A--B--C;A--D");
    gum::ShaferShenoyMRFInference< double > ie(&mn);
    ie.addTarget("A");
    ie.addJointTarget(mn.nodeset({"B", "D"}));
    ie.addEvidence("C", 1);
    ie.addEvidence("D", std::vector< double >{0.2, 0.6});
    ie.makeInference();
    const auto posterior = gum::Tensor< double >(ie.posterior("A"));

    auto check = [&]() {
      CHECK_EQ(ie.targets(), gum::NodeSet{mn.idFromName("A")});
      CHECK(ie.isJointTarget(mn.nodeset({"B", "D"})));
      CHECK_EQ(ie.hardEvidenceNodes(), gum::NodeSet{mn.idFromName("C")});
      CHECK_EQ(ie.softEvidenceNodes(), gum::NodeSet{mn.idFromName("D")});
      GUM_CHECK_TENSOR_ALMOST_EQUALS(ie.posterior("A"), posterior);
    };
    check();

    GUM_CHECK_ASSERT_THROWS_NOTHING(ie.evidenceImpact("A", std::vector< std::string >{"B"}));
    check();
    GUM_CHECK_ASSERT_THROWS_NOTHING(ie.evidenceJointImpact(std::vector< std::string >{"A", "B"},
                                                           std::vector< std::string >{"D"}));
    check();
    GUM_CHECK_ASSERT_THROWS_NOTHING(ie.jointMutualInformation(mn.nodeset({"A", "B"})));
    check();
  }

  // a factor changed in place is used by the next inference after invalidateTensors()
  GUM_TEST(InvalidateTensors) {
    auto mrf = gum::MarkovRandomField< double >::fastPrototype("A--B;B--C");
    gum::ShaferShenoyMRFInference< double > ie(&mrf);
    ie.makeInference();
    (void)ie.posterior("A");

    const auto& factor = mrf.factor({"A", "B"});
    const_cast< gum::Tensor< double >& >(factor).fillWith({1.0, 2.0, 3.0, 4.0});
    ie.invalidateTensors();
    ie.makeInference();

    gum::ShaferShenoyMRFInference< double > fresh(&mrf);
    fresh.makeInference();
    const double epsilon = gum::config().epsilonStandard();
    for (const auto& name: {"A", "B", "C"})
      GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS_DELTA(ie.posterior(name),
                                                    fresh.posterior(name),
                                                    epsilon);

    // with a hard evidence: the factor projected on B=1 changes
    ie.addEvidence("B", 1);
    fresh.addEvidence("B", 1);
    ie.makeInference();
    (void)ie.posterior("A");
    const_cast< gum::Tensor< double >& >(factor).fillWith({1.0, 5.0, 1.0, 1.0});
    ie.invalidateTensors();
    ie.makeInference();
    fresh.invalidateTensors();
    fresh.makeInference();
    GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS_DELTA(ie.posterior("A"), fresh.posterior("A"), epsilon);
  }

  // the partition function Z kept for P(e) = Z(e) / Z is computed again after invalidateTensors()
  GUM_TEST(EvidenceProbabilityAfterInvalidateTensors) {
    auto  mrf       = gum::MarkovRandomField< double >::fastPrototype("A--B;B--C");
    auto& factor_ab = mrf.factor(std::vector< std::string >{"A", "B"});
    auto& factor_bc = mrf.factor(std::vector< std::string >{"B", "C"});
    factor_ab.fillWith({1.0, 1.0, 1.0, 1.0});
    factor_bc.fillWith({1.0, 2.0, 3.0, 4.0});

    gum::ShaferShenoyMRFInference< double > ie(&mrf);
    ie.addEvidence("C", 0);
    const double pe_before = ie.evidenceProbability();   // Z is computed and kept here

    // the factor over (A, B) changes the marginal of B, hence P(C = 0)
    factor_ab.fillWith({1.0, 9.0, 1.0, 1.0});
    ie.invalidateTensors();

    gum::ShaferShenoyMRFInference< double > fresh(&mrf);
    fresh.addEvidence("C", 0);
    const double pe_after = fresh.evidenceProbability();
    CHECK_GT(std::abs(pe_after - pe_before), 1e-3);   // the change really modifies P(e)

    CHECK_EQ(ie.evidenceProbability(), doctest::Approx(pe_after));
    CHECK_EQ(ie.evidenceLog2Probability(), doctest::Approx(fresh.evidenceLog2Probability()));

    // a second change, once P(e) and the posteriors were computed again
    (void)ie.posterior("A");
    factor_bc.fillWith({4.0, 1.0, 1.0, 4.0});
    ie.invalidateTensors();
    fresh.invalidateTensors();
    CHECK_EQ(ie.evidenceProbability(), doctest::Approx(fresh.evidenceProbability()));
    GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS_DELTA(ie.posterior("A"),
                                                  fresh.posterior("A"),
                                                  gum::config().epsilonStandard());
  }

  // a soft evidence which did not change keeps its tensor: the clique of E (without factor)
  // holds only its soft evidence and is not invalidated by a change of the evidence on A
  GUM_TEST(UnchangedSoftEvidenceAfterAChangeOfAnotherEvidence) {
    auto mrf = gum::MarkovRandomField< double >::fastPrototype("A--B");
    mrf.add("E");

    gum::ShaferShenoyMRFInference< double > ie(&mrf);
    ie.addEvidence("A", std::vector< double >{0.2, 0.8});
    ie.addEvidence("E", std::vector< double >{0.3, 0.6});
    (void)ie.evidenceLog2Probability();
    ie.chgEvidence("A", std::vector< double >{0.7, 0.1});

    gum::ShaferShenoyMRFInference< double > fresh(&mrf);
    fresh.addEvidence("A", std::vector< double >{0.7, 0.1});
    fresh.addEvidence("E", std::vector< double >{0.3, 0.6});
    CHECK_EQ(ie.evidenceLog2Probability(), doctest::Approx(fresh.evidenceLog2Probability()));
    GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS_DELTA(ie.posterior("E"),
                                                  fresh.posterior("E"),
                                                  gum::config().epsilonStandard());

    // without its evidence, the clique of E has no tensor at all
    ie.eraseEvidence("E");
    fresh.eraseEvidence("E");
    CHECK_EQ(ie.evidenceLog2Probability(), doctest::Approx(fresh.evidenceLog2Probability()));
    GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS_DELTA(ie.posterior("E"),
                                                  fresh.posterior("E"),
                                                  gum::config().epsilonStandard());
  }

  // a variable without factor nor evidence has a clique without tensor: uniform posterior
  GUM_TEST(PosteriorOfAVariableWithoutFactor) {
    auto mrf = gum::MarkovRandomField< double >::fastPrototype("A--B");
    mrf.add("E");
    gum::Tensor< double > uniform;
    uniform << mrf.variableFromName("E");
    uniform.fillWith({0.5, 0.5});

    gum::ShaferShenoyMRFInference< double > ie(&mrf);
    ie.addJointTarget(gum::NodeSet{mrf.idFromName("E")});
    GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS_DELTA(ie.posterior("E"),
                                                  uniform,
                                                  gum::config().epsilonStandard());
    GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS_DELTA(
        ie.jointPosterior(gum::NodeSet{mrf.idFromName("E")}),
        uniform,
        gum::config().epsilonStandard());
  }

  // the mass carried by the messages grows (or decreases) exponentially with the number of
  // factors: the inference must neither overflow (NaN) nor underflow (IncompatibleEvidence).
  // n = 400: direct computations; n = 1100: more than 10^6 values in the cliques, schedules
  GUM_TEST(NoOverflowNorUnderflowOfTheMessages) {
    for (const gum::Size n: {gum::Size(400), gum::Size(1100)}) {
      for (const double value: {1.0, 0.01}) {   // Z = 10^n * value^(n-2)
        const auto mn = ShaferShenoyMRFInferenceTestSuite::chain(n, value);
        gum::ShaferShenoyMRFInference< double > ie(&mn);
        ie.addEvidence("X0", 1);
        ie.addEvidence("X" + std::to_string(n / 2), 2);
        ie.addEvidence("X" + std::to_string(n - 1), 3);
        GUM_CHECK_ASSERT_THROWS_NOTHING(ie.makeInference());
        for (const auto& name: {std::string("X1"), "X" + std::to_string(n / 2 + 1)}) {
          const auto& posterior = ie.posterior(name);
          for (gum::Instantiation inst(posterior); !inst.end(); ++inst)
            CHECK_EQ(posterior.get(inst), doctest::Approx(0.1));
        }
        // all the configurations have the same probability: P(e) = 0.1^3
        CHECK_EQ(ie.evidenceProbability(), doctest::Approx(1e-3));
      }
    }
  }

  // the values of an evidence must be finite and non-negative, and not all null
  GUM_TEST(InvalidEvidenceIsRefused) {
    const auto   mn  = gum::MarkovRandomField< double >::fastPrototype("A--B--C");
    const double nan = std::numeric_limits< double >::quiet_NaN();
    const double inf = std::numeric_limits< double >::infinity();
    for (const auto& values: {std::vector< double >{nan, 1.0},
                              std::vector< double >{inf, 0.0},
                              std::vector< double >{-0.5, 1.5},
                              std::vector< double >{0.0, 0.0}}) {
      gum::ShaferShenoyMRFInference< double > ie(&mn);
      CHECK_THROWS_AS(ie.addEvidence("A", values), const gum::InvalidArgument&);
      CHECK(!ie.hasEvidence("A"));
    }
  }

  // multiplying all the factors by a constant changes neither the posteriors nor P(e)
  GUM_TEST(InferenceDoesNotDependOnTheScaleOfTheFactors) {
    const auto mn = ShaferShenoyMRFInferenceTestSuite::chain(400, -1.0);
    for (const double k: {4.0, 0.25}) {
      const auto mnk = ShaferShenoyMRFInferenceTestSuite::scaled(mn, k);
      gum::ShaferShenoyMRFInference< double > ie(&mn);
      gum::ShaferShenoyMRFInference< double > iek(&mnk);
      for (auto* engine: {&ie, &iek}) {
        engine->addEvidence("X0", 1);
        engine->addEvidence("X200", 2);
        engine->makeInference();
      }
      for (const auto& name: {"X1", "X100", "X399"})
        GUM_CHECK_TENSOR_ALMOST_EQUALS_DELTA(ie.posterior(name), iek.posterior(name), 1e-9);
      const double pe = ie.evidenceProbability();
      CHECK(pe > 0.0);
      CHECK(pe <= 1.0);
      CHECK_EQ(iek.evidenceProbability(), doctest::Approx(pe));
    }
  }

  // the factors of a clique are multiplied together: P(e) must not overflow (nor underflow) when
  // their product is out of the range of double
  GUM_TEST(EvidenceProbabilityOfACliqueOfLargeFactors) {
    gum::MarkovRandomField< double > mn;
    for (const auto* name: {"A", "B", "C", "D"})
      mn.add(gum::RangeVariable(name, "", 2));
    for (const auto& scope:
         {gum::NodeSet{0, 1}, gum::NodeSet{1, 2}, gum::NodeSet{0, 2}, gum::NodeSet{2, 3}})
      mn.addFactor(scope).random();   // {A,B,C} is a clique of 3 factors

    gum::ShaferShenoyMRFInference< double > ie(&mn);
    ie.addEvidence("D", 1);
    const double pe = ie.evidenceProbability();
    CHECK(pe > 0.0);
    CHECK(pe <= 1.0);

    for (const double k: {1e150, 1e-150}) {   // a product of 3 factors out of the range of double
      const auto mnk = ShaferShenoyMRFInferenceTestSuite::scaled(mn, k);
      gum::ShaferShenoyMRFInference< double > iek(&mnk);
      iek.addEvidence("D", 1);
      CHECK_EQ(iek.evidenceProbability(), doctest::Approx(pe));
      for (const auto* name: {"A", "B", "C"})
        GUM_CHECK_TENSOR_ALMOST_EQUALS_DELTA(iek.posterior(name), ie.posterior(name), 1e-9);
    }
  }

  // log2 P(e) stays finite when P(e) underflows: chain of 2000 variables with 10 values, uniform
  // factors, one variable out of two observed, P(e) = 10^-1000 = 2^-(1000 log2 10)
  GUM_TEST(EvidenceLog2ProbabilityBelowTheSmallestDouble) {
    const gum::Size                         n  = 2000;
    const auto                              mn = ShaferShenoyMRFInferenceTestSuite::chain(n, 1.0);
    gum::ShaferShenoyMRFInference< double > ie(&mn);
    for (gum::Idx i = 0; i < n; i += 2)
      ie.addEvidence("X" + std::to_string(i), 3);
    CHECK_EQ(ie.evidenceLog2Probability(), doctest::Approx(-1000.0 * std::log2(10.0)));
    CHECK_EQ(ie.evidenceProbability(), 0.0);

    // also through the interface of the engines computing P(e)
    gum::EvidenceMRFInference< double >& evidence_inference = ie;
    CHECK_EQ(evidence_inference.evidenceLog2Probability(),
             doctest::Approx(-1000.0 * std::log2(10.0)));

    // without evidence, log2 P(e) = 0
    gum::ShaferShenoyMRFInference< double > ie2(&mn);
    CHECK_EQ(ie2.evidenceLog2Probability(), 0.0);
  }

  // an impossible evidence: P(e) = 0 and log2 P(e) = -inf without exception, the posteriors raise
  GUM_TEST(ImpossibleEvidenceProbability) {
    auto                  mn = gum::MarkovRandomField< double >::fastPrototype("A--B;B--C");
    gum::Tensor< double > b_is_0;   // the factor of A and B is null for B = 1
    b_is_0 << mn.variable("A") << mn.variable("B");
    for (gum::Instantiation inst(b_is_0); !inst.end(); ++inst)
      b_is_0.set(inst, inst.val(mn.variable("B")) == 0 ? 1.0 : 0.0);
    mn.factor(std::vector< std::string >{"A", "B"}).fillWith(b_is_0);
    constexpr double minus_infinity = -std::numeric_limits< double >::infinity();

    // B = 1: a null mass in a clique
    gum::ShaferShenoyMRFInference< double > ie(&mn);
    ie.addEvidence("B", 1);
    CHECK_EQ(ie.evidenceLog2Probability(), minus_infinity);
    CHECK_EQ(ie.evidenceProbability(), 0.0);
    CHECK_THROWS_AS(ie.posterior("A"), const gum::IncompatibleEvidence&);

    // A and B observed: the factor of A and B is a null constant
    ie.addEvidence("A", 0);
    CHECK_EQ(ie.evidenceLog2Probability(), minus_infinity);
    CHECK_EQ(ie.evidenceProbability(), 0.0);

    // a possible evidence again
    ie.chgEvidence("B", 0);
    CHECK(std::isfinite(ie.evidenceLog2Probability()));
    CHECK(ie.evidenceProbability() > 0.0);
  }

  // a message concentrated on B = 0 (B = 1 at 1e-200) multiplied by a factor null for B = 0 whose
  // maximum (1e-150) is not rescaled: the product (1e-350) underflows although the posteriors are
  // well defined, P(A) = P(C) = [0.25, 0.75] and P(B) = [0, 1]
  GUM_TEST(ProductOfAMessageAndAFactorBelowTheSmallestDouble) {
    const auto mn
        = ShaferShenoyMRFInferenceTestSuite::messageAndFactorBelowTheSmallestDouble(false);

    gum::ShaferShenoyMRFInference< double > ie(&mn);
    GUM_CHECK_ASSERT_THROWS_NOTHING(ie.makeInference());
    for (const auto* name: {"A", "C"}) {
      const auto&        posterior = ie.posterior(name);
      gum::Instantiation inst(posterior);
      CHECK_EQ(posterior.get(inst), doctest::Approx(0.25));
      ++inst;
      CHECK_EQ(posterior.get(inst), doctest::Approx(0.75));
    }
    const auto&        posterior_b = ie.posterior("B");
    gum::Instantiation inst(posterior_b);
    CHECK_EQ(posterior_b.get(inst), doctest::Approx(0.0));
    ++inst;
    CHECK_EQ(posterior_b.get(inst), doctest::Approx(1.0));

    // a possible evidence: log2 P(e) stays finite, P(e) = 0.25 * 1 + 0.75 * 0.5 = 0.625
    gum::ShaferShenoyMRFInference< double > iee(&mn);
    iee.addEvidence("C", std::vector< double >{1.0, 0.5});
    CHECK_EQ(iee.evidenceLog2Probability(), doctest::Approx(std::log2(0.625)));
    CHECK_EQ(iee.evidenceProbability(), doctest::Approx(0.625));
    GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS_DELTA(iee.posterior("A"), ie.posterior("A"), 1e-9);
  }

  // the model of messageAndFactorBelowTheSmallestDouble: after an inference with scaled products,
  // the evidence on the leaf C changes (hard: 0 -> 1, soft: [1, 0.5] -> [0.2, 1]). The kept
  // messages were computed with scaled products, the new ones are plain first, then scaled again
  // (they still underflow). The posteriors and P(e) are the ones of a new engine.
  // P(A) = [0.25, 0.75] and P(B) = [0, 1] whatever the evidence on C
  static void checkEvidenceOfALeafChangedAfterScaledProducts(bool with_schedules) {
    const auto mn
        = ShaferShenoyMRFInferenceTestSuite::messageAndFactorBelowTheSmallestDouble(with_schedules);

    // a vector with a single non-null value is a hard evidence
    // P(e): hard, P(C=0) = 0.25 and P(C=1) = 0.75 ; soft, 0.25 + 0.75 * 0.5 and 0.25 * 0.2 + 0.75
    struct Change {
      std::vector< double > before, after;
      double                pe_before, pe_after;
    };

    for (const auto& [before, after, pe_before, pe_after]:
         {Change{{1.0, 0.0}, {0.0, 1.0}, 0.25, 0.75}, Change{{1.0, 0.5}, {0.2, 1.0}, 0.625, 0.8}}) {
      gum::ShaferShenoyMRFInference< double > ie(&mn);
      ie.addEvidence("C", before);
      for (const auto* name: {"A", "B", "C"})   // the messages in both directions
        CHECK_NOTHROW(ie.posterior(name));
      CHECK_EQ(ie.evidenceLog2Probability(), doctest::Approx(std::log2(pe_before)));

      ie.chgEvidence("C", after);
      gum::ShaferShenoyMRFInference< double > fresh(&mn);
      fresh.addEvidence("C", after);

      CHECK_EQ(ie.evidenceLog2Probability(), doctest::Approx(std::log2(pe_after)).epsilon(1e-9));
      CHECK_EQ(ie.evidenceLog2Probability(),
               doctest::Approx(fresh.evidenceLog2Probability()).epsilon(1e-9));
      // compared value by value: the GUM_CHECK_TENSOR_* macros do not see NaN
      for (const auto* name: {"A", "B", "C"}) {
        gum::Tensor< double > posterior;
        CHECK_NOTHROW(posterior = ie.posterior(name));
        const auto& expected = fresh.posterior(name);
        CHECK_EQ(posterior.domainSize(), expected.domainSize());
        if (posterior.domainSize() != expected.domainSize()) continue;
        gum::Instantiation inst(expected);
        for (inst.setFirst(); !inst.end(); inst.inc())
          CHECK(posterior[inst] == doctest::Approx(expected[inst]).epsilon(1e-9));
      }
      const auto&        posterior_a = ie.posterior("A");
      gum::Instantiation inst(posterior_a);
      CHECK_EQ(posterior_a.get(inst), doctest::Approx(0.25));
      ++inst;
      CHECK_EQ(posterior_a.get(inst), doctest::Approx(0.75));
    }
  }

  GUM_TEST(EvidenceOfALeafChangedAfterScaledProducts) {
    checkEvidenceOfALeafChangedAfterScaledProducts(false);
  }

  GUM_TEST(EvidenceOfALeafChangedAfterScaledProductsWithSchedules) {
    checkEvidenceOfALeafChangedAfterScaledProducts(true);
  }

  // S linked to X1..X8 by factors of scale 1e-60 (resp. 1e60), X1..X8 linked by one factor, Y
  // linked to S: the clique {S, X1..X8} multiplies 8 factors (about 1e-480, resp. 1e480) and its
  // message to {S, Y} sums out 8 variables. References: brute force in the log domain
  static void checkManyVariablesSummedOutOfExtremeFactors(double scale) {
    constexpr int                               k = 8;
    gum::MarkovRandomField< double >            mn;
    std::vector< std::string >                  xs;
    std::vector< const gum::DiscreteVariable* > vars;
    for (int i = 1; i <= k; ++i) {
      xs.push_back("X" + std::to_string(i));
      vars.push_back(&mn.variable(mn.add(gum::RangeVariable(xs.back(), "", 0, 1))));
    }
    const auto& s = mn.variable(mn.add(gum::RangeVariable("S", "", 0, 1)));
    const auto& y = mn.variable(mn.add(gum::RangeVariable("Y", "", 0, 1)));

    std::vector< gum::Tensor< double > > factors;
    gum::Tensor< double >                psi;   // psi(X1..X8) in [1, 2]
    for (const auto* var: vars)
      psi << *var;
    for (gum::Instantiation inst(psi); !inst.end(); ++inst) {
      gum::Idx ones = 0;
      for (gum::Idx d = 0; d < inst.nbrDim(); ++d)
        ones += inst.val(d);
      psi.set(inst, 1.0 + 0.5 * static_cast< double >(ones % 3));
    }
    factors.push_back(psi);
    for (const auto* var: vars) {   // phi(S=0, Xi) = [1, 2] scale, phi(S=1, Xi) = [3, 1] scale
      gum::Tensor< double > phi;
      phi << s << *var;
      phi.fillWith({1 * scale, 3 * scale, 2 * scale, 1 * scale});
      factors.push_back(phi);
    }
    gum::Tensor< double > chi;
    chi << s << y;
    chi.fillWith({0.2, 0.6, 0.8, 0.4});
    factors.push_back(chi);
    for (const auto& f: factors)
      mn.addFactor(f);

    // log2 of the unnormalized weights of the 2^10 configurations
    gum::Instantiation all;
    for (const auto* var: vars)
      all.add(*var);
    all.add(s);
    all.add(y);
    std::vector< double > log2_weights;
    for (all.setFirst(); !all.end(); ++all) {
      double w = 0;
      for (const auto& f: factors)
        w += std::log2(f[all]);
      log2_weights.push_back(w);
    }
    const auto log2_sum = [&](const auto& keep) {
      double   top = -std::numeric_limits< double >::infinity();
      gum::Idx i   = 0;
      for (all.setFirst(); !all.end(); ++all, ++i)
        if (keep(all)) top = std::max(top, log2_weights[i]);
      double sum = 0;
      i          = 0;
      for (all.setFirst(); !all.end(); ++all, ++i)
        if (keep(all)) sum += std::exp2(log2_weights[i] - top);
      return top + std::log2(sum);
    };
    const double log2_z = log2_sum([](const gum::Instantiation&) { return true; });
    const auto   p0     = [&](const gum::DiscreteVariable& v) {
      return std::exp2(log2_sum([&](const gum::Instantiation& i) { return i.val(v) == 0; })
                       - log2_z);
    };

    gum::ShaferShenoyMRFInference< double > ie(&mn);
    GUM_CHECK_ASSERT_THROWS_NOTHING(ie.makeInference());
    for (const auto* var: {&s, &y, vars[0], vars[k - 1]}) {
      const auto&        posterior = ie.posterior(var->name());
      gum::Instantiation inst(posterior);
      CHECK_EQ(posterior.get(inst), doctest::Approx(p0(*var)).epsilon(1e-9));
    }

    // Y = 0 observed: log2 P(e) = log2 Z(Y = 0) - log2 Z
    gum::ShaferShenoyMRFInference< double > iee(&mn);
    iee.addEvidence("Y", 0);
    CHECK_EQ(iee.evidenceLog2Probability(),
             doctest::Approx(log2_sum([&](const gum::Instantiation& i) { return i.val(y) == 0; })
                             - log2_z)
                 .epsilon(1e-9));
  }

  GUM_TEST(ManyVariablesSummedOutOfTinyFactors) {
    checkManyVariablesSummedOutOfExtremeFactors(1e-60);
  }

  GUM_TEST(ManyVariablesSummedOutOfHugeFactors) {
    checkManyVariablesSummedOutOfExtremeFactors(1e60);
  }

  // a hard evidence [0, lambda] on X is a likelihood, as a soft evidence: P(e) = P(X = 1) lambda,
  // lambda counted once although X belongs to 3 factors, also in a constant (a factor whose
  // variables all received hard evidence); the posteriors do not depend on lambda, even when
  // lambda^3 is below the smallest double; the evidence is kept as given
  GUM_TEST(LikelihoodOfAHardEvidence) {
    const auto mn = gum::MarkovRandomField< double >::fastPrototype("A--X;X--B;X--C");
    const auto x  = mn.idFromName("X");

    gum::ShaferShenoyMRFInference< double > observed(&mn);
    observed.addEvidence("X", 1);
    const double log2_px1 = observed.evidenceLog2Probability();

    for (const double lambda: {0.5, 3.0, 1e-200}) {
      gum::ShaferShenoyMRFInference< double > ie(&mn);
      ie.addEvidence("X", std::vector< double >{0.0, lambda});
      CHECK(ie.hasHardEvidence("X"));
      gum::Instantiation inst(*ie.evidence()[x]);
      inst.chgVal(mn.variable(x), 1);
      CHECK_EQ((*ie.evidence()[x])[inst], lambda);
      for (const auto& name: {"A", "B", "C"}) {
        gum::Tensor< double > posterior;
        CHECK_NOTHROW(posterior = ie.posterior(name));
        if (posterior.domainSize() == 2)
          GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS(observed.posterior(name), posterior);
      }
      CHECK(ie.evidenceLog2Probability()
            == doctest::Approx(log2_px1 + std::log2(lambda)).epsilon(1e-9));

      // continuity with the soft evidence [1e-12 lambda, lambda]
      gum::ShaferShenoyMRFInference< double > soft(&mn);
      soft.addEvidence("X", std::vector< double >{1e-12 * lambda, lambda});
      CHECK(soft.hasSoftEvidence("X"));
      CHECK(soft.evidenceLog2Probability()
            == doctest::Approx(ie.evidenceLog2Probability()).epsilon(1e-9));
    }

    // a new lambda, then a new observed value
    gum::ShaferShenoyMRFInference< double > ie(&mn);
    ie.addEvidence("X", std::vector< double >{0.0, 0.5});
    CHECK(ie.evidenceLog2Probability() == doctest::Approx(log2_px1 - 1).epsilon(1e-9));
    ie.chgEvidence("X", std::vector< double >{0.0, 0.25});
    CHECK(ie.evidenceLog2Probability() == doctest::Approx(log2_px1 - 2).epsilon(1e-9));
    ie.chgEvidence("X", std::vector< double >{0.25, 0.0});
    observed.chgEvidence("X", 0);
    CHECK(ie.evidenceLog2Probability()
          == doctest::Approx(observed.evidenceLog2Probability() - 2).epsilon(1e-9));

    // A and X observed: the factor of A and X is a constant
    observed.chgEvidence("X", 1);
    observed.addEvidence("A", 0);
    ie.chgEvidence("X", std::vector< double >{0.0, 0.5});
    ie.addEvidence("A", 0);
    CHECK(ie.evidenceLog2Probability()
          == doctest::Approx(observed.evidenceLog2Probability() - 1).epsilon(1e-9));
  }

  // P(e) computes only the messages toward the roots: the posteriors asked afterwards, and P(e)
  // after a change of evidence, are the ones of a new engine (2 connected components)
  GUM_TEST(PosteriorsAfterEvidenceProbability) {
    const auto mn = gum::MarkovRandomField< double >::fastPrototype("A--B;B--C;B--D;E--F;F--G");

    const auto check = [&mn](gum::ShaferShenoyMRFInference< double >& ie,
                             const auto&                              add_evidence) {
      gum::ShaferShenoyMRFInference< double > reference(&mn);
      add_evidence(reference);
      for (const auto node: mn.nodes())
        GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS(reference.posterior(node), ie.posterior(node));
      gum::ShaferShenoyMRFInference< double > other(&mn);
      add_evidence(other);
      CHECK(ie.evidenceLog2Probability()
            == doctest::Approx(other.evidenceLog2Probability()).epsilon(1e-12));
    };

    gum::ShaferShenoyMRFInference< double > ie(&mn);
    const auto                              first = [](gum::ShaferShenoyMRFInference< double >& e) {
      e.addEvidence("C", std::vector< double >{0.3, 0.9});
      e.addEvidence("G", 1);
    };
    first(ie);
    const double log2_pe = ie.evidenceLog2Probability();
    CHECK(std::isfinite(log2_pe));
    check(ie, first);

    ie.chgEvidence("C", 0);
    ie.addEvidence("E", std::vector< double >{0.2, 0.7});
    CHECK(ie.evidenceLog2Probability() != doctest::Approx(log2_pe));
    check(ie, [](gum::ShaferShenoyMRFInference< double >& e) {
      e.addEvidence("C", 0);
      e.addEvidence("G", 1);
      e.addEvidence("E", std::vector< double >{0.2, 0.7});
    });
  }

  // a null partition function (every configuration has a null weight): P(e) = Z(e) / Z is not
  // defined, both methods raise IncompatibleEvidence when an evidence is entered
  GUM_TEST(NullPartitionFunction) {
    gum::MarkovRandomField< double > mn;
    for (const auto& name: {"A", "B", "C"})
      mn.add(gum::RangeVariable(name, "", 0, 1));
    mn.addFactor(std::vector< std::string >{"A", "B"}).fillWith(0.0);
    mn.addFactor(std::vector< std::string >{"B", "C"}).fillWith(1.0);

    gum::ShaferShenoyMRFInference< double > ie(&mn);
    ie.addEvidence("C", std::vector< double >{0.3, 0.9});
    CHECK_THROWS_AS(ie.evidenceProbability(), gum::IncompatibleEvidence);
    CHECK_THROWS_AS(ie.evidenceLog2Probability(), gum::IncompatibleEvidence);
  }

  // the summary of the engine: its name, the size of its model, its evidence, its targets, its
  // state
  GUM_TEST(Summary) {
    auto mn = gum::MarkovRandomField< double >::fastPrototype("A--B;B--C");

    gum::ShaferShenoyMRFInference< double > ie(&mn);
    CHECK_EQ(ie.engineName(), "ShaferShenoyMRFInference");
    CHECK_EQ(ie.toString(),
             "ShaferShenoyMRFInference{nodes: 3, evidence: 0, targets: 3, joint targets: 0, "
             "state: outdated structure}");

    ie.addTarget("A");
    ie.addEvidence("C", 0);
    ie.makeInference();
    CHECK_EQ(ie.toString(),
             "ShaferShenoyMRFInference{nodes: 3, evidence: 1, targets: 1, joint targets: 0, "
             "state: done}");
  }
}   // namespace gum_tests
