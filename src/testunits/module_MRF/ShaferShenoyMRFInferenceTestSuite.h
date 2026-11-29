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
#include <agrum/base/variables/labelizedVariable.h>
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

      CHECK_LT((postbn - postmn).abs().max(), 1e-7);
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

      CHECK_LT((postbn - postmn).abs().max(), 1e-7);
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

      CHECK_LT((postbn - postmn).abs().max(), 1e-7);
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

      CHECK_LT((postbn - postmn).abs().max(), 1e-8);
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

      CHECK_LT((postbn - postmn).abs().max(), 1e-8);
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

    CHECK_LT(-(Cwithout_evB - Cwith_evB0).abs().max(), -1e-8);
    CHECK_LT(-(Cwithout_evB - Cwith_evB1).abs().max(), -1e-8);
    CHECK_LT(-(Cwith_evB1 - Cwith_evB0).abs().max(), -1e-8);

    CHECK_LT((Ewithout_evB - Ewith_evB0).abs().max(), 1e-8);
    CHECK_LT((Ewithout_evB - Ewith_evB1).abs().max(), 1e-8);
    CHECK_LT((Ewith_evB1 - Ewith_evB0).abs().max(), 1e-8);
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
        CHECK_LT((ie2.posterior(n) - ie.posterior(n)).abs().max(), 1e-8);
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
        CHECK_LT((ie2.posterior(n) - ie.posterior(n)).abs().max(), 1e-8);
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
        CHECK_LT((ie2.posterior(n) - ie.posterior(n)).abs().max(), 1e-8);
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
      mn.add(gum::LabelizedVariable(name, "", 2));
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
}   // namespace gum_tests
