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

#include <gumtest/AgrumTestSuite.h>

#include <agrum/agrum.h>

#include <agrum/base/multidim/tensor.h>
#include <agrum/BN/BayesNet.h>
#include <agrum/CM/causalImpact.h>
#include <agrum/CM/causalModel.h>
#include <agrum/CM/tools/causalFormula.h>

#include <agrum/base/core/utils_string.h>

namespace gum_tests {

  struct CausalImpactTestSuite {
    using StrSet = gum::Set< std::string >;

    static StrSet names(std::initializer_list< const char* > il) {
      StrSet s;
      for (auto* p: il)
        s.insert(std::string(p));
      return s;
    }

    static gum::VariableSet vset(const gum::BayesNet< double >&       bn,
                                 std::initializer_list< const char* > il) {
      gum::VariableSet vs;
      for (auto* p: il)
        vs.insert(&bn.variableFromName(p));   // expects pointers
      return vs;
    }

    // Instantiation slaved to a tensor; set values by name/label.
    static gum::Instantiation
        instFor(const gum::Tensor< double >&                                   t,
                std::initializer_list< std::pair< const char*, const char* > > assigns) {
      gum::Instantiation I(
          const_cast< gum::Tensor< double >& >(t));   // register as slave (non-const API)
      for (const auto& kv: assigns)
        I.chgVal(std::string(kv.first), std::string(kv.second));
      return I;
    }

    // Build an Instantiation slaved to tensor `t`, and set values using var-name/label pairs.
    // Example use:
    //   auto inst = _inst(got, { {"Patient","Healed"}, {"Drug","With"} });
    //   double val = got.get_(inst);
    static gum::Instantiation
        _inst(const gum::Tensor< double >&                                   t,
              std::initializer_list< std::pair< const char*, const char* > > assigns) {
      gum::Instantiation I(t);   // slaved to t; has exactly t's vars in the right order
      for (const auto& p: assigns)
        I.chgVal(std::string(p.first), std::string(p.second));
      return I;
    }

    public:
    // A) Null effect via d-separation: X -> Z -> Y with knowing={Z}
    // Expected: P(Y | do(X), Z) == P(Y | Z) == bn.cpt("Y")


    // B) Backdoor with observed confounder:
    // BN: Gender -> Drug -> Patient ; Gender -> Patient
    // Expected: sum_G P(Patient | Drug, G) P(G) == (cpt(Patient) * cpt(Gender)).sumOut(Gender)


    // C) Frontdoor (canonical): X->Z->Y, with latent U between X and Y
    // Expected: sum_z P(z|x) P(y|z) == (cpt("Z") * cpt("Y")).sumOut(Z)


    // D) “Trivial” backdoor: X -> Y  (backdoor set is ∅)
    // Expected: P(Y|do(X)) == P(Y|X) == cpt("Y")


    // E) Hedge / unidentifiable:
    // BN: X->Y; U ; latent Z -> {X,Y,U}, assumeNonSpurious=true
    // Expected: evaluation throws (null AST / hedge)


    // F) Pairwise overlaps among on/doing/knowing must throw at construction


    // G) Accented variable names are fine


    // H) Complex “From R”-style model: should not raise during eval
    // TODO :Make active test when ID algorithm is implemented


    // I) Simpson's paradox: explicit CPTs, check interventional via backdoor
    // BN: Gender -> Drug -> Patient ; Gender -> Patient
    // With fixed CPTs (the classic Simpson example), we should have:
    // P(Healed | do(Drug=With)) = 0.45 and P(Healed | do(Drug=Without)) = 0.60
    // but observationally P(Healed | Drug=With) > P(Healed | Drug=Without).


    // J) Tobacco #1: Direct causality Smoking -> Cancer (trivial backdoor ∅)
    // Expected: P(Cancer | do(Smoking)) == P(Cancer | Smoking) == CPT(Cancer)


    // L) Tobacco #3: Frontdoor with mediator Tar and latent U between Smoking,Cancer
    // Graph: Smoking -> Tar -> Cancer, U -> {Smoking, Cancer} (latent)
    // Expected (frontdoor): P(Cancer | do(Smoking)) = sum_z P(z|Smoking) P(Cancer|z)


    // M) Tobacco #4: Unidentifiable hedge (latent confounder + direct edge kept)
    // Graph: Smoking -> Cancer and latent U -> {Smoking, Cancer}, assumeNonSpurious=true
    // Expected: Identification fails => eval() throws


    // N) Do-calculus chain: W->X->Z->Y and W->Z
    // Effect of X on Y (no observations) is identified by backdoor over W:
    // P(Y | do(X)) = sum_w P(Y | X,w) P(w), with P(Y|X,w) = sum_z P(Y|z) P(z|X,w).


    // Custom do-operator prefix/suffix test (must be last)


    // ---------------------------------------------------------------------------
    // Test 1: Compare free function vs class on a deterministic chain X->Y (Y=X)
    // do(X=a) => P(Y=a)=1 and the whole tensor equals the class' evaluation.
    // ---------------------------------------------------------------------------


    // ---------------------------------------------------------------------------
    // Test 2: No causal effect — independent roots X and Y.
    // do(X) must not change P(Y).
    // ---------------------------------------------------------------------------
  };

  GUM_TEST(NullEffect_DSeparation) {
    auto bn = gum::BayesNet< double >::fastPrototype("X->Z->Y");
    bn.generateCPTs();
    gum::CausalModel< double > cm(bn);

    gum::CausalImpact< double > ci(cm, names({"Y"}), names({"X"}), names({"Z"}));

    CHECK_NOTHROW({
      auto got = ci.eval();
      auto exp = bn.cpt("Y");
    });
    {
      auto got = ci.eval();
      auto exp = bn.cpt("Y");
      GUM_CHECK_TENSOR_ALMOST_EQUALS(got, exp);
    }

    // Repeat with directDoCalculus: force do-calculus path, should match above
    gum::CausalImpact< double > ci_dc(cm, names({"Y"}), names({"X"}), names({"Z"}), true);
    CHECK_NOTHROW({
      auto got = ci_dc.eval();
      auto exp = bn.cpt("Y");
    });
    {
      auto got = ci_dc.eval();
      auto exp = bn.cpt("Y");
      GUM_CHECK_TENSOR_ALMOST_EQUALS(got, exp);
    }
  }

  GUM_TEST(Backdoor_WithObservedConfounder) {
    // Repeat with directDoCalculus: force do-calculus path, should match above
    auto bn = gum::BayesNet< double >::fastPrototype(
        "Gender{M|F}->Drug{No|Yes}->Patient{No|Yes};Gender{M|F}->Patient{No|Yes}");
    bn.generateCPTs();
    gum::CausalModel< double > cm(bn);

    gum::CausalImpact< double > ci(cm, names({"Patient"}), names({"Drug"}), StrSet{});

    CHECK_NOTHROW({
      auto got = ci.eval();
      auto exp = (bn.cpt("Patient") * bn.cpt("Gender")).sumOut(vset(bn, {"Gender"}));
    });
    {
      auto got = ci.eval();
      auto exp = (bn.cpt("Patient") * bn.cpt("Gender")).sumOut(vset(bn, {"Gender"}));
      GUM_CHECK_TENSOR_ALMOST_EQUALS(got, exp);
    }

    gum::CausalImpact< double > ci_dc(cm, names({"Patient"}), names({"Drug"}), StrSet{}, true);
    CHECK_NOTHROW({
      auto got = ci_dc.eval();
      auto exp = (bn.cpt("Patient") * bn.cpt("Gender")).sumOut(vset(bn, {"Gender"}));
    });
    {
      auto got = ci_dc.eval();
      auto exp = (bn.cpt("Patient") * bn.cpt("Gender")).sumOut(vset(bn, {"Gender"}));
      GUM_CHECK_TENSOR_ALMOST_EQUALS(got, exp);
    }
  }

  GUM_TEST(Frontdoor_SimpleLatent) {
    // Repeat with directDoCalculus: force do-calculus path, should match above
    auto bn = gum::BayesNet< double >::fastPrototype("X->Z->Y");
    bn.generateCPTs();

    // Latent descriptor must use NodeIds
    gum::LatentDescriptorVector lat;
    lat.emplace_back("U", std::vector< gum::NodeId >{bn.idFromName("X"), bn.idFromName("Y")});

    gum::CausalModel< double > cm(bn, lat, /*assumeNonSpurious=*/false);

    gum::CausalImpact< double > ci(cm, names({"Y"}), names({"X"}), StrSet{});

    CHECK_NOTHROW({
      auto got = ci.eval();
      auto exp = (bn.cpt("Z") * bn.cpt("Y")).sumOut(vset(bn, {"Z"}));
    });
    {
      auto got = ci.eval();
      auto exp = (bn.cpt("Z") * bn.cpt("Y")).sumOut(vset(bn, {"Z"}));
      GUM_CHECK_TENSOR_ALMOST_EQUALS(got, exp);
    }

    gum::CausalImpact< double > ci_dc(cm, names({"Y"}), names({"X"}), StrSet{}, true);
    CHECK_NOTHROW({
      auto got = ci_dc.eval();
      auto exp = (bn.cpt("Z") * bn.cpt("Y")).sumOut(vset(bn, {"Z"}));
    });
    {
      auto got = ci_dc.eval();
      auto exp = (bn.cpt("Z") * bn.cpt("Y")).sumOut(vset(bn, {"Z"}));
      GUM_CHECK_TENSOR_ALMOST_EQUALS(got, exp);
    }
  }

  GUM_TEST(Backdoor_Trivial_XtoY) {
    // Repeat with directDoCalculus: force do-calculus path, should match above
    auto bn = gum::BayesNet< double >::fastPrototype("X->Y");
    bn.generateCPTs();
    gum::CausalModel< double > cm(bn);

    gum::CausalImpact< double > ci(cm, names({"Y"}), names({"X"}), StrSet{}, true);

    CHECK_NOTHROW({
      auto got = ci.eval();
      auto exp = bn.cpt("Y");
    });
    {
      auto got = ci.eval();
      auto exp = bn.cpt("Y");
      GUM_CHECK_TENSOR_ALMOST_EQUALS(got, exp);
    }

    gum::CausalImpact< double > ci_dc(cm, names({"Y"}), names({"X"}), StrSet{}, true);
    CHECK_NOTHROW({
      auto got = ci_dc.eval();
      auto exp = bn.cpt("Y");
    });
    {
      auto got = ci_dc.eval();
      auto exp = bn.cpt("Y");
      GUM_CHECK_TENSOR_ALMOST_EQUALS(got, exp);
    }
  }

  GUM_TEST(WHY19_Hedge_Unidentifiable) {
    // Repeat with directDoCalculus: force do-calculus path, should throw as above
    auto bn = gum::BayesNet< double >::fastPrototype("X->Y;U");
    bn.generateCPTs();

    gum::LatentDescriptorVector lat;
    lat.emplace_back(
        "Z",
        std::vector< gum::NodeId >{bn.idFromName("X"), bn.idFromName("Y"), bn.idFromName("U")});

    gum::CausalModel< double > cm(bn, lat, /*assumeNonSpurious=*/true);

    gum::CausalImpact< double > ci(cm, names({"Y"}), names({"X"}), StrSet{});

    CHECK_THROWS((void)ci.eval());

    gum::CausalImpact< double > ci_dc(cm, names({"Y"}), names({"X"}), StrSet{}, true);
    CHECK_THROWS((void)ci_dc.eval());
  }

  GUM_TEST(FormulaNames) {
    using Names = std::vector< std::string >;
    {   // backdoor: the adjustment set is in the formula
      auto bn = gum::BayesNet< double >::fastPrototype("Gender->Drug->Patient;Gender->Patient");
      gum::CausalModel< double >  cm(bn);
      gum::CausalImpact< double > ci(cm, names({"Patient"}), names({"Drug"}), StrSet{});
      CHECK_EQ(ci.formulaNames(), Names{"Drug", "Gender", "Patient"});
    }
    {   // frontdoor: the mediator is in the formula, the latent variable is not
      auto                        bn = gum::BayesNet< double >::fastPrototype("X->Z->Y");
      gum::LatentDescriptorVector lat;
      lat.emplace_back("U", std::vector< gum::NodeId >{bn.idFromName("X"), bn.idFromName("Y")});
      gum::CausalModel< double >  cm(bn, lat, /*assumeNonSpurious=*/false);
      gum::CausalImpact< double > ci(cm, names({"Y"}), names({"X"}), StrSet{});
      CHECK_EQ(ci.formulaNames(), Names{"X", "Y", "Z"});
    }
    {   // not identifiable: no formula
      auto                        bn = gum::BayesNet< double >::fastPrototype("X->Y");
      gum::LatentDescriptorVector lat;
      lat.emplace_back("U", std::vector< gum::NodeId >{bn.idFromName("X"), bn.idFromName("Y")});
      gum::CausalModel< double >  cm(bn, lat, /*assumeNonSpurious=*/true);
      gum::CausalImpact< double > ci(cm, names({"Y"}), names({"X"}), StrSet{});
      CHECK_FALSE(ci.isIdentified());
      CHECK(ci.formulaNames().empty());
    }
  }

  GUM_TEST(ValuesByLabelOrIndex) {
    auto                       bn = gum::BayesNet< double >::fastPrototype("W->X{a|b|c}->Y;W->Y");
    gum::CausalModel< double > cm(bn);
    const gum::Set< std::string > on{"Y"};
    const gum::Set< std::string > doing{"X"};
    const gum::Set< std::string > none;

    gum::HashTable< std::string, std::string > labels;
    labels.insert("X", "b");
    const auto [ci, byLabel, expl] = gum::causalImpact< double >(cm, on, doing, none, labels);
    CHECK_EQ(byLabel.nbrDim(), 1u);

    gum::Instantiation byIndex;   // X given by its index
    byIndex.add(bn.variableFromName("X"));
    byIndex.chgVal("X", 1);
    GUM_CHECK_TENSOR_ALMOST_EQUALS(
        std::get< 1 >(gum::causalImpact< double >(cm, on, doing, none, byIndex)),
        byLabel);

    // an unknown label is an error, a variable which is not a dimension of the result is skipped
    gum::HashTable< std::string, std::string > unknown;
    unknown.insert("X", "1");
    CHECK_THROWS_AS(gum::causalImpact< double >(cm, on, doing, none, unknown), gum::OutOfBounds);
    gum::HashTable< std::string, std::string > notInResult(labels);
    notInResult.insert("W", "0");
    GUM_CHECK_TENSOR_ALMOST_EQUALS(
        std::get< 1 >(gum::causalImpact< double >(cm, on, doing, none, notInResult)),
        byLabel);
  }

  GUM_TEST(PairwiseOverlapsThrow) {
    // Repeat with directDoCalculus: force do-calculus path, should throw as above
    auto bn = gum::BayesNet< double >::fastPrototype("A->B");
    bn.generateCPTs();
    gum::CausalModel< double > cm(bn);

    CHECK_THROWS((gum::CausalImpact< double >(cm, names({"B"}), names({"B"}), StrSet{})));
    CHECK_THROWS((gum::CausalImpact< double >(cm, names({"B"}), names({"A"}), names({"B"}))));
    CHECK_THROWS((gum::CausalImpact< double >(cm, names({"B"}), names({"A"}), names({"A"}))));

    // Repeat with directDoCalculus
    CHECK_THROWS((gum::CausalImpact< double >(cm, names({"B"}), names({"B"}), StrSet{}, true)));
    CHECK_THROWS((gum::CausalImpact< double >(cm, names({"B"}), names({"A"}), names({"B"}), true)));
    CHECK_THROWS((gum::CausalImpact< double >(cm, names({"B"}), names({"A"}), names({"A"}), true)));
  }

  GUM_TEST(AccentsInVariables) {
    // Repeat with directDoCalculus: force do-calculus path, should match above
    auto bn = gum::BayesNet< double >::fastPrototype("héhé->hoho");
    bn.generateCPTs();
    gum::CausalModel< double > cm(bn);

    gum::CausalImpact< double > ci(cm, names({"hoho"}), names({"héhé"}), StrSet{});

    CHECK_NOTHROW({ (void)ci.eval(); });

    gum::CausalImpact< double > ci_dc(cm, names({"hoho"}), names({"héhé"}), StrSet{}, true);
    CHECK_NOTHROW({ (void)ci_dc.eval(); });
  }

  GUM_TEST(FromR_NoRaise) {
    // Repeat with directDoCalculus: force do-calculus path, should not throw
    auto m = gum::BayesNet< double >::fastPrototype("z2->x->z1->y;z2->z1;z2->z3->y");
    m.generateCPTs();

    gum::CausalModel< double > cm(m,
                                  {{"X-Z2", {m.idFromName("x"), m.idFromName("z2")}},
                                   {"X-Z3", {m.idFromName("x"), m.idFromName("z3")}},
                                   {"X-Y", {m.idFromName("x"), m.idFromName("y")}},
                                   {"Y-Z2", {m.idFromName("y"), m.idFromName("z2")}}},
                                  /*assumeNonSpurious=*/true);

    CHECK_NOTHROW({
      gum::CausalImpact< double > ci(cm, names({"y", "z2", "z1", "z3"}), names({"x"}), StrSet{});
    });
    CHECK_NOTHROW({
      gum::CausalImpact< double > ci_dc(cm,
                                        names({"y", "z2", "z1", "z3"}),
                                        names({"x"}),
                                        StrSet{},
                                        true);
    });
  }

  GUM_TEST(SimpsonParadox_BackdoorAverage) {
    // Repeat with directDoCalculus: force do-calculus path, should match above
    auto bn = gum::BayesNet< double >::fastPrototype(
        "Gender{F|M}->Drug{Without|With}->Patient{Sick|Healed}<-Gender");

    // P(Gender)
    bn.cpt(bn.idFromName("Gender")).fillWith({0.5, 0.5});   // F, M

    // P(Drug | Gender)
    // Parent order is [Gender], child states {Without, With}
    // Gender=F: 0.25,0.75 ; Gender=M: 0.75,0.25
    bn.cpt(bn.idFromName("Drug"))
        .fillWith({
            0.25,
            0.75,   // Gender=F
            0.75,
            0.25    // Gender=M
        });

    // P(Patient | Drug, Gender)
    // Parent order is [Drug, Gender]; child states {Sick, Healed}
    // F: Without->0.4 Healed, With->0.2 Healed
    // M: Without->0.8 Healed, With->0.7 Healed
    bn.cpt(bn.idFromName("Patient"))
        .fillWith({
            // Gender=F
            0.6,
            0.4,   // Drug=Without , Gender=F
            0.8,
            0.2,   // Drug=With    , Gender=F
            // Gender=M
            0.2,
            0.8,   // Drug=Without , Gender=M
            0.3,
            0.7    // Drug=With    , Gender=M
        });

    gum::CausalModel< double > cm(bn);

    gum::CausalImpact< double > ci(cm, names({"Patient"}), names({"Drug"}), StrSet{});

    auto got = ci.eval();
    auto exp = (bn.cpt(bn.idFromName("Patient")) * bn.cpt(bn.idFromName("Gender")))
                   .sumOut(vset(bn, {"Gender"}));
    GUM_CHECK_TENSOR_ALMOST_EQUALS(got, exp);

    CHECK_EQ((got.get(_inst(got, {{"Patient", "Healed"}, {"Drug", "With"}}))),
             doctest::Approx(0.45).epsilon(1e-10));

    CHECK_EQ((got.get(_inst(got, {{"Patient", "Healed"}, {"Drug", "Without"}}))),
             doctest::Approx(0.60).epsilon(1e-10));

    gum::CausalImpact< double > ci_dc(cm, names({"Patient"}), names({"Drug"}), StrSet{}, true);
    auto                        got_dc = ci_dc.eval();
    GUM_CHECK_TENSOR_ALMOST_EQUALS(got_dc, exp);
    CHECK_EQ((got_dc.get(_inst(got_dc, {{"Patient", "Healed"}, {"Drug", "With"}}))),
             doctest::Approx(0.45).epsilon(1e-10));
    CHECK_EQ((got_dc.get(_inst(got_dc, {{"Patient", "Healed"}, {"Drug", "Without"}}))),
             doctest::Approx(0.60).epsilon(1e-10));
  }

  GUM_TEST(Tobacco_DirectCausality_TrivialBackdoor) {
    // Repeat with directDoCalculus: force do-calculus path, should match above
    auto bn = gum::BayesNet< double >::fastPrototype("Smoking->Cancer");
    bn.generateCPTs();
    gum::CausalModel< double > cm(bn);

    gum::CausalImpact< double > ci(cm, names({"Cancer"}), names({"Smoking"}), StrSet{});

    CHECK_NOTHROW({
      auto got = ci.eval();
      auto exp = bn.cpt(bn.idFromName("Cancer"));
    });
    {
      auto got = ci.eval();
      auto exp = bn.cpt(bn.idFromName("Cancer"));
      GUM_CHECK_TENSOR_ALMOST_EQUALS(got, exp);
    }

    gum::CausalImpact< double > ci_dc(cm, names({"Cancer"}), names({"Smoking"}), StrSet{}, true);
    CHECK_NOTHROW({
      auto got = ci_dc.eval();
      auto exp = bn.cpt(bn.idFromName("Cancer"));
    });
    {
      auto got = ci_dc.eval();
      auto exp = bn.cpt(bn.idFromName("Cancer"));
      GUM_CHECK_TENSOR_ALMOST_EQUALS(got, exp);
    }
  }

  GUM_TEST(Tobacco_Frontdoor_WithMediatorTar) {
    // Repeat with directDoCalculus: force do-calculus path, should match above
    auto bn = gum::BayesNet< double >::fastPrototype("Smoking->Tar->Cancer");
    bn.generateCPTs();

    gum::LatentDescriptorVector lat;
    lat.emplace_back("U",
                     std::vector< gum::NodeId >{bn.idFromName("Smoking"), bn.idFromName("Cancer")});

    gum::CausalModel< double >  cm(bn, lat, false);
    gum::CausalImpact< double > ci(cm, names({"Cancer"}), names({"Smoking"}), StrSet{});

    CHECK_NOTHROW({
      auto got = ci.eval();
      auto exp = (bn.cpt(bn.idFromName("Tar")) * bn.cpt(bn.idFromName("Cancer")))
                     .sumOut(vset(bn, {"Tar"}));
    });
    {
      auto got = ci.eval();
      auto exp = (bn.cpt(bn.idFromName("Tar")) * bn.cpt(bn.idFromName("Cancer")))
                     .sumOut(vset(bn, {"Tar"}));
      GUM_CHECK_TENSOR_ALMOST_EQUALS(got, exp);
    }

    gum::CausalImpact< double > ci_dc(cm, names({"Cancer"}), names({"Smoking"}), StrSet{}, true);
    CHECK_NOTHROW({
      auto got = ci_dc.eval();
      auto exp = (bn.cpt(bn.idFromName("Tar")) * bn.cpt(bn.idFromName("Cancer")))
                     .sumOut(vset(bn, {"Tar"}));
    });
    {
      auto got = ci_dc.eval();
      auto exp = (bn.cpt(bn.idFromName("Tar")) * bn.cpt(bn.idFromName("Cancer")))
                     .sumOut(vset(bn, {"Tar"}));
      GUM_CHECK_TENSOR_ALMOST_EQUALS(got, exp);
    }
  }

  GUM_TEST(Tobacco_Frontdoor_Latex_Primes_And_Parentheses) {
    auto bn = gum::BayesNet< double >::fastPrototype("Smoking->Tar->Cancer;Smoking->Cancer");

    gum::LatentDescriptorVector lat;
    lat.emplace_back("Genotype",
                     std::vector< gum::NodeId >{bn.idFromName("Smoking"), bn.idFromName("Cancer")});

    gum::CausalModel< double > cm(bn, lat, /*assumeNonSpurious=*/false);

    const auto [formula, tensor, explanation]
        = gum::causalImpact< double >(cm,
                                      gum::Set< std::string >{"Cancer"},
                                      gum::Set< std::string >{"Smoking"});

    const std::string latex = formula.toLatex();

    CHECK_EQ(tensor.variable(0).name(), "Cancer");
    CHECK_EQ(tensor.nbrDim(), 2u);

    CHECK(gum::contains(explanation, "frontdoor"));
    CHECK(gum::contains(explanation, "'Tar'"));

    CHECK(gum::contains(latex, "P\\left(Cancer \\mid do(Smoking)\\right) = "));
    CHECK(gum::contains(latex, "\\sum_{Tar}{"));
    CHECK(gum::contains(latex, "P\\left(Tar\\mid Smoking\\right)"));
    CHECK(gum::contains(latex, "\\left(\\sum_{Smoking'}{"));
    CHECK(gum::contains(latex, "P\\left(Cancer\\mid Smoking',Tar\\right)"));
    CHECK(gum::contains(latex, "P\\left(Smoking'\\right)"));
    CHECK(!gum::contains(latex, "\\sum_{Smoking}{"));
  }

  GUM_TEST(Tobacco_Unidentifiable_Hedge) {
    // Repeat with directDoCalculus: force do-calculus path, should throw as above
    auto bn = gum::BayesNet< double >::fastPrototype("Smoking->Cancer");
    bn.generateCPTs();

    gum::LatentDescriptorVector lat;
    lat.emplace_back("U",
                     std::vector< gum::NodeId >{bn.idFromName("Smoking"), bn.idFromName("Cancer")});

    gum::CausalModel< double > cm(bn, lat, /*assumeNonSpurious=*/true);

    gum::CausalImpact< double > ci(cm, names({"Cancer"}), names({"Smoking"}), StrSet{});

    CHECK_THROWS((void)ci.eval());

    gum::CausalImpact< double > ci_dc(cm, names({"Cancer"}), names({"Smoking"}), StrSet{}, true);
    CHECK_THROWS((void)ci_dc.eval());
  }

  GUM_TEST(DoCalculus_WXZYW_BackdoorW) {
    // Repeat with directDoCalculus: force do-calculus path, should match above
    auto bn = gum::BayesNet< double >::fastPrototype("w->x->z->y;w->z");
    bn.generateCPTs();
    gum::CausalModel< double > cm(bn);

    gum::CausalImpact< double > ci(cm, names({"y"}), names({"x"}), StrSet{});

    CHECK_NOTHROW({
      const auto got          = ci.eval();
      const auto p_y_given_z  = bn.cpt(bn.idFromName("y"));
      const auto p_z_given_xw = bn.cpt(bn.idFromName("z"));
      const auto p_w          = bn.cpt(bn.idFromName("w"));
      const auto p_y_given_xw = (p_y_given_z * p_z_given_xw).sumOut(vset(bn, {"z"}));
      const auto exp          = (p_y_given_xw * p_w).sumOut(vset(bn, {"w"}));
    });
    {
      const auto got          = ci.eval();
      const auto p_y_given_z  = bn.cpt(bn.idFromName("y"));
      const auto p_z_given_xw = bn.cpt(bn.idFromName("z"));
      const auto p_w          = bn.cpt(bn.idFromName("w"));
      const auto p_y_given_xw = (p_y_given_z * p_z_given_xw).sumOut(vset(bn, {"z"}));
      const auto exp          = (p_y_given_xw * p_w).sumOut(vset(bn, {"w"}));
      GUM_CHECK_TENSOR_ALMOST_EQUALS(got, exp);
    }

    gum::CausalImpact< double > ci_dc(cm, names({"y"}), names({"x"}), StrSet{}, true);
    CHECK_NOTHROW({
      const auto got          = ci_dc.eval();
      const auto p_y_given_z  = bn.cpt(bn.idFromName("y"));
      const auto p_z_given_xw = bn.cpt(bn.idFromName("z"));
      const auto p_w          = bn.cpt(bn.idFromName("w"));
      const auto p_y_given_xw = (p_y_given_z * p_z_given_xw).sumOut(vset(bn, {"z"}));
      const auto exp          = (p_y_given_xw * p_w).sumOut(vset(bn, {"w"}));
    });
    {
      const auto got          = ci_dc.eval();
      const auto p_y_given_z  = bn.cpt(bn.idFromName("y"));
      const auto p_z_given_xw = bn.cpt(bn.idFromName("z"));
      const auto p_w          = bn.cpt(bn.idFromName("w"));
      const auto p_y_given_xw = (p_y_given_z * p_z_given_xw).sumOut(vset(bn, {"z"}));
      const auto exp          = (p_y_given_xw * p_w).sumOut(vset(bn, {"w"}));
      GUM_CHECK_TENSOR_ALMOST_EQUALS(got, exp);
    }
  }

  GUM_TEST(CustomDoOperatorLatex) {
    auto bn = gum::BayesNet< double >::fastPrototype("X->Y");
    bn.generateCPTs();
    gum::CausalModel< double >  cm(bn);
    gum::CausalImpact< double > ci(cm, names({"Y"}), names({"X"}), StrSet{});
    std::string                 latex = ci.latexQuery("DO<", ">");
    CHECK_NE(latex.find("DO<"), std::string::npos);
    CHECK_NE(latex.find('>'), std::string::npos);
    std::string latex2 = ci.toLatex("DO<", ">");
    CHECK_NE(latex2.find("DO<"), std::string::npos);
    CHECK_NE(latex2.find('>'), std::string::npos);
  }

  GUM_TEST(causalImpact_FreeFn_matches_Class_on_deterministic_chain) {
    // BN: X{a|b} -> Y{a|b}
    auto bn = gum::BayesNet< double >::fastPrototype("X{a|b}->Y{a|b}");
    bn.cpt("X").fillWith({0.5, 0.5});   // prior on X

    // Make Y deterministically copy X (no helper; direct CPT fill)
    {
      auto&              cptY = bn.cpt(bn.idFromName("Y"));
      const auto&        Y    = bn.variableFromName("Y");
      const auto&        X    = bn.variableFromName("X");
      gum::Instantiation i(cptY);   // over (Y,X) in CPT order
      for (i.setFirst(); !i.end(); i.inc()) {
        // Current parent assignment:
        const gum::Idx x = i.val(X);
        // One-hot Y on the same index as X
        for (gum::Idx y = 0; y < Y.domainSize(); ++y) {
          i.chgVal(Y, y);
          cptY.set(i, (y == x) ? 1.0 : 0.0);
        }
      }
    }

    gum::CausalModel< double > cm(bn);

    // do(X=a)
    gum::HashTable< std::string, std::string > values;
    values.insert("X", "a");
    // values.insert("Y","a");  // FIXME if a complete instance is given, it would throw.
    const gum::Set< std::string > on{"Y"};
    const gum::Set< std::string > doing{"X"};
    const gum::Set< std::string > know;   // empty

    // Free function
    auto [ff_formula, ff_tensor, ff_expl]
        = gum::causalImpact< double >(cm, on, doing, know, values);


    // Class (for cross-check)
    gum::CausalImpact< double > cls(cm, on, doing, know);
    const auto&                 cls_formula = cls.getResult();
    const auto                  cls_tensor  = cls.eval();   // by value (small)


    // Both should be identifiable -> non-empty tensors
    CHECK_NE(ff_tensor.nbrDim(), 0u);
    CHECK_NE(cls_tensor.nbrDim(), 0u);

    // creatng partial cls_tensor
    gum::Instantiation J;                    // start empty → partial instantiation
    const auto&        Xv = cls_tensor.variable("X");
    const auto         xa = Xv.index("a");   // label -> index
    J.add(Xv);                               // add just X
    J.chgVal(Xv, xa);                        // set X = "a"
    // auto cls_tensor_partial = cls_tensor.extract(J);      // slice → dims now match free-fn
    // result


    // The numeric results should match
    GUM_CHECK_TENSOR_ALMOST_EQUALS(ff_tensor, cls_tensor.extract(J));

    // Spot check: P(Y=a | do X=a) = 1; P(Y=b | do X=a) = 0
    {
      auto Ia = instFor(ff_tensor, {{"Y", "a"}});
      auto Ib = instFor(ff_tensor, {{"Y", "b"}});
      CHECK_EQ((ff_tensor.get(Ia)), doctest::Approx(1.0).epsilon(1e-12));
      CHECK_LT(std::abs(ff_tensor.get(Ib)), 1e-12);
    }

    // Exercise explanation and result printing (should not throw and not be empty)
    CHECK(!ff_expl.empty());
    CHECK(!ff_formula.toString().empty());
    CHECK(!cls_formula.toString().empty());
  }

  GUM_TEST(causalImpact_FreeFn_no_effect_independent_roots) {
    // BN: X{a|b}; Y{u|v} (no edges)
    auto bn = gum::BayesNet< double >::fastPrototype("X{a|b};Y{u|v}");
    bn.cpt("X").fillWith({0.3, 0.7});
    bn.cpt("Y").fillWith({0.2, 0.8});

    gum::CausalModel< double > cm(bn);

    gum::HashTable< std::string, std::string > values;
    values.insert("X", "a");
    const gum::Set< std::string > on    = names({"Y"});
    const gum::Set< std::string > doing = names({"X"});
    const gum::Set< std::string > know;   // empty

    const auto [formula, tensor, expl] = gum::causalImpact< double >(cm, on, doing, know, values);

    // Identified => tensor not empty
    CHECK_NE(tensor.nbrDim(), 0u);

    // P(Y=u)=0.2, P(Y=v)=0.8 unchanged by do(X=a)
    auto Iu = instFor(tensor, {{"Y", "u"}});
    auto Iv = instFor(tensor, {{"Y", "v"}});
    CHECK_EQ((tensor.get(Iu)), doctest::Approx(0.2).epsilon(1e-12));
    CHECK_EQ((tensor.get(Iv)), doctest::Approx(0.8).epsilon(1e-12));
  }

  GUM_TEST(FromNotebook13) {
    auto bn           = gum::BayesNet< double >::fastPrototype("X1<-Ca->X2;X1->Y1;X2->Y2;Y2->Y1");
    auto causal_model = gum::CausalModel< double >(bn, {{"L1", bn.ids({"Y1", "Y2"})}});
    const auto [ci, tensor, explanation]
        = gum::causalImpact< double >(causal_model,
                                      gum::Set< std::string >{"Y1"},
                                      gum::Set< std::string >{"X2"});
    CHECK_EQ(tensor.variable(0).name(), "Y1");
    CHECK_EQ(tensor.nbrDim(), 1u);
    CHECK(gum::contains(explanation, "backdoor"));
    CHECK(gum::contains(explanation, "'X1'"));
  }

  GUM_TEST(FromNotebookFrontdoor) {
    auto bn           = gum::BayesNet< double >::fastPrototype("X->M->Y;X->Y");
    auto causal_model = gum::CausalModel< double >(bn, {{"L1", bn.ids({"X", "Y"})}});
    const auto [ci, tensor, explanation]
        = gum::causalImpact< double >(causal_model,
                                      gum::Set< std::string >{"Y"},
                                      gum::Set< std::string >{"X"});
    CHECK_EQ(tensor.variable(0).name(), "Y");
    CHECK_EQ(tensor.nbrDim(), 2u);
    CHECK(gum::contains(explanation, "frontdoor"));
    CHECK(gum::contains(explanation, "'M'"));
  }

  GUM_TEST(FromNotebookTobacco) {
    auto bn           = gum::BayesNet< double >::fastPrototype("A->B");
    auto causal_model = gum::CausalModel< double >(bn, {{"L1", bn.ids({"A", "B"})}});
    const auto [ci, tensor, explanation]
        = gum::causalImpact< double >(causal_model,
                                      gum::Set< std::string >{"A"},
                                      gum::Set< std::string >{"B"});
    CHECK(gum::contains(explanation, "No causal effect"));
    CHECK(gum::contains(explanation, "removing incoming edges into"));
    CHECK(gum::contains(explanation, "B"));
  }

  GUM_TEST(FromNotebook64) {
    const auto m = gum::BayesNet< double >::fastPrototype("z2->x->z1->y;z2->z1;z2->z3->y");
    auto       d = gum::CausalModel(m,
                                    {{"X-Z2", m.ids({"x", "z2"})},
                                     {"X-Z3", m.ids({"x", "z3"})},
                                     {"X-Y", m.ids({"x", "y"})},
                                     {"Y-Z2", m.ids({"y", "z2"})}});
    const auto [ci, tensor, explanation]
        = gum::causalImpact< double >(d, {"y", "z2", "z1", "z3"}, {"x"});

    // computation for this formula directly in aGrUM
    const auto f1       = m.cpt("x") * m.cpt("z2") * m.cpt("z3") * m.cpt("y");
    const auto f2       = f1.sumOut(vset(m, {"x"}));
    const auto f3       = f1.sumOut(vset(m, {"x", "y"}));
    const auto f4       = f2 / f3;
    const auto pyResult = m.cpt("z3") * m.cpt("z1") * m.cpt("z2") * f4;
    const auto tensor2  = gum::Tensor(tensor).fillWith(pyResult);
    const auto diff     = (tensor - tensor2).abs();
    CHECK_LT(diff.min(), GUM_SMALL_ERROR);
    CHECK_LT(diff.max(), GUM_SMALL_ERROR);

    // check if in the string there is only once subtring "frac"
    auto t = gum::split(ci.toLatex(), "frac");
    CHECK_EQ(t.size(), gum::Size(2));   // if there are 1 "frac" substring
  }

  GUM_TEST(Rule3_KeepsTheIncomingArcsOfTheAncestorsOfKnowing) {
    // Y->X->W: X is an ancestor of W, so that its incoming arcs are kept (G_{overline{X(W)}} = G)
    // and Y is not d-separated from X given W. P(Y | do(X), W) = P(Y) (do(X) cuts Y from X and W),
    // not P(Y | W).
    auto bn = gum::BayesNet< double >::fastPrototype("Y->X->W");
    bn.cpt("Y").fillWith({0.3, 0.7});
    bn.cpt("X").fillWith({0.9, 0.1, 0.2, 0.8});
    bn.cpt("W").fillWith({0.6, 0.4, 0.1, 0.9});
    gum::CausalModel< double > cm(bn);

    for (const bool direct: {false, true}) {
      gum::CausalImpact< double > ci(cm, names({"Y"}), names({"X"}), names({"W"}), direct);
      CHECK(ci.isIdentified());
      // every entry of the result (whatever its variables) is P(Y=y)
      const auto                   got = ci.eval();
      const gum::DiscreteVariable* vy  = nullptr;
      for (const auto v: got.variablesSequence())
        if (v->name() == "Y") vy = v;
      REQUIRE(vy != nullptr);
      for (gum::Instantiation I(got); !I.end(); I.inc()) {
        const auto y = I.val(*vy);
        CHECK(got.get(I) == doctest::Approx(y == 0 ? 0.3 : 0.7));
      }
    }
  }

  GUM_TEST(Rule3_AncestorsAreTakenInTheCausalDAG) {
    // U->X1->X2->W, U->Y: X1 is an ancestor of W in G (through X2), so its incoming arc U->X1 is
    // kept and rule 3 does not apply (Y-U-X1 is open given W). Taking the ancestors in the graph
    // without the arcs into X would remove U->X1 and wrongly give P(Y | W). P(Y | do(X1,X2), W) =
    // P(Y): do(X2) cuts W from U.
    auto bn = gum::BayesNet< double >::fastPrototype("U->X1->X2->W;U->Y");
    bn.cpt("U").fillWith({0.3, 0.7});
    bn.cpt("X1").fillWith({0.9, 0.1, 0.2, 0.8});
    bn.cpt("X2").fillWith({0.8, 0.2, 0.3, 0.7});
    bn.cpt("W").fillWith({0.6, 0.4, 0.1, 0.9});
    bn.cpt("Y").fillWith({0.25, 0.75, 0.85, 0.15});
    gum::CausalModel< double > cm(bn);
    const double               py0 = 0.3 * 0.25 + 0.7 * 0.85;

    for (const bool direct: {false, true}) {
      gum::CausalImpact< double > ci(cm, names({"Y"}), names({"X1", "X2"}), names({"W"}), direct);
      CHECK(ci.isIdentified());
      // every entry of the result (whatever its variables) is P(Y=y)
      const auto                   got = ci.eval();
      const gum::DiscreteVariable* vy  = nullptr;
      for (const auto v: got.variablesSequence())
        if (v->name() == "Y") vy = v;
      REQUIRE(vy != nullptr);
      for (gum::Instantiation I(got); !I.end(); I.inc()) {
        const auto y = I.val(*vy);
        CHECK(got.get(I) == doctest::Approx(y == 0 ? py0 : 1 - py0));
      }
    }
  }

}   // namespace gum_tests
