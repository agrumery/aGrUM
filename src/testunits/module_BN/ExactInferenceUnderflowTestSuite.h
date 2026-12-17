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


#include <algorithm>
#include <cmath>
#include <concepts>
#include <limits>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include <agrum/base/variables/rangeVariable.h>
#include <agrum/BN/BayesNet.h>
#include <agrum/BN/inference/lazyPropagation.h>
#include <agrum/BN/inference/ShaferShenoyInference.h>
#include <agrum/BN/inference/variableElimination.h>

#include <testunits/gumtest/AgrumTestSuite.h>

// Exact inferences on models whose evidence has a probability smaller than the smallest double
// (about 1e-308): the messages must not underflow, the evidence is compatible.

namespace gum_tests {
  struct ExactInferenceUnderflowTestSuite {
    // a hidden Markov model H0 -> H1 -> ... -> H(n-1), Hi -> Oi, nb_hidden values for each Hi,
    // nb_obs values for each Oi, random CPTs
    [[nodiscard]] static gum::BayesNet< double > hmm(int n, int nb_hidden, int nb_obs) {
      gum::BayesNet< double > bn;
      for (int i = 0; i < n; ++i) {
        bn.add(gum::RangeVariable("H" + std::to_string(i), "", 0, nb_hidden - 1));
        bn.add(gum::RangeVariable("O" + std::to_string(i), "", 0, nb_obs - 1));
      }
      for (int i = 0; i < n; ++i) {
        bn.addArc("H" + std::to_string(i), "O" + std::to_string(i));
        if (i > 0) bn.addArc("H" + std::to_string(i - 1), "H" + std::to_string(i));
      }
      bn.generateCPTs();
      return bn;
    }

    // the observed value of Oi
    [[nodiscard]] static gum::Idx observation(int i, int nb_obs) {
      return static_cast< gum::Idx >(i % nb_obs);
    }

    // the CPTs of the HMM, read once: prior[h] = P(H0 = h), likelihoods[i][h] = P(Oi = observation
    // of Oi | Hi = h), transitions[i][h][next] = P(H(i+1) = next | Hi = h)
    struct HMMTables {
      std::vector< double >                               prior;
      std::vector< std::vector< double > >                likelihoods;
      std::vector< std::vector< std::vector< double > > > transitions;
    };

    [[nodiscard]] static HMMTables
        hmmTables(const gum::BayesNet< double >& bn, int n, int nb_hidden, int nb_obs) {
      const auto d = static_cast< std::size_t >(nb_hidden);
      HMMTables  tables{std::vector< double >(d),
                        std::vector< std::vector< double > >(n, std::vector< double >(d)),
                        std::vector< std::vector< std::vector< double > > >(
                            n - 1,
                            std::vector< std::vector< double > >(d, std::vector< double >(d)))};

      const auto&        prior = bn.cpt("H0");
      gum::Instantiation ip(prior);
      for (ip.setFirst(); !ip.end(); ++ip)
        tables.prior[ip.val(0)] = prior[ip];

      for (int i = 0; i < n; ++i) {
        const auto&        h   = bn.variableFromName("H" + std::to_string(i));
        const auto&        o   = bn.variableFromName("O" + std::to_string(i));
        const auto&        cpt = bn.cpt("O" + std::to_string(i));
        gum::Instantiation io(cpt);
        for (io.setFirst(); !io.end(); ++io)
          if (io.val(o) == observation(i, nb_obs)) tables.likelihoods[i][io.val(h)] = cpt[io];

        if (i == n - 1) break;
        const auto&        next  = bn.variableFromName("H" + std::to_string(i + 1));
        const auto&        trans = bn.cpt("H" + std::to_string(i + 1));
        gum::Instantiation it(trans);
        for (it.setFirst(); !it.end(); ++it)
          tables.transitions[i][it.val(h)][it.val(next)] = trans[it];
      }
      return tables;
    }

    // P(H0 | O0..O(n-1)) by a backward recursion normalized at each step (no underflow), and
    // log2 P(O0..O(n-1)) as the sum of the logarithms of the normalizations
    [[nodiscard]] static std::pair< std::vector< double >, double >
        referencePosteriorOfH0(const HMMTables& tables) {
      const auto            n       = tables.likelihoods.size();
      const auto            d       = tables.prior.size();
      double                log2_pe = 0.0;
      std::vector< double > beta    = tables.likelihoods[n - 1], previous(d);
      for (auto i = n - 1; i-- > 0;) {
        previous     = beta;
        double total = 0.0;
        for (std::size_t h = 0; h < d; ++h) {
          double sum = 0.0;
          for (std::size_t next = 0; next < d; ++next)
            sum += tables.transitions[i][h][next] * previous[next];
          beta[h] = tables.likelihoods[i][h] * sum;
          total += beta[h];
        }
        for (auto& b: beta)
          b /= total;
        log2_pe += std::log2(total);
      }

      double total = 0.0;
      for (std::size_t h = 0; h < d; ++h) {
        beta[h] *= tables.prior[h];
        total += beta[h];
      }
      for (auto& b: beta)
        b /= total;
      log2_pe += std::log2(total);
      return {beta, log2_pe};
    }

    // the most probable values of H0..H(n-1) given O0..O(n-1) (Viterbi, in the log domain) and
    // log2 of their joint probability with the observations
    [[nodiscard]] static std::pair< std::vector< std::size_t >, double >
        referenceMPE(const HMMTables& tables) {
      const auto                                n = tables.likelihoods.size();
      const auto                                d = tables.prior.size();
      std::vector< double >                     delta(d), previous(d);
      std::vector< std::vector< std::size_t > > argmax(n, std::vector< std::size_t >(d));
      for (std::size_t h = 0; h < d; ++h)
        delta[h] = std::log2(tables.prior[h]) + std::log2(tables.likelihoods[0][h]);
      for (std::size_t i = 1; i < n; ++i) {
        previous = delta;
        for (std::size_t next = 0; next < d; ++next) {
          double best = -std::numeric_limits< double >::infinity();
          for (std::size_t h = 0; h < d; ++h) {
            const double value = previous[h] + std::log2(tables.transitions[i - 1][h][next]);
            if (value > best) {
              best            = value;
              argmax[i][next] = h;
            }
          }
          delta[next] = best + std::log2(tables.likelihoods[i][next]);
        }
      }

      std::vector< std::size_t > values(n);
      values[n - 1] = static_cast< std::size_t >(std::ranges::max_element(delta) - delta.begin());
      const double log2_joint = delta[values[n - 1]];
      for (auto i = n - 1; i > 0; --i)
        values[i - 1] = argmax[i][values[i]];
      return {values, log2_joint};
    }

    // whether ENGINE computes the probability of evidence (VariableElimination does not)
    template < template < typename > class ENGINE >
    static constexpr bool hasEvidenceProbability
        = std::derived_from< ENGINE< double >, gum::EvidenceInference< double > >;

    // with every Oi observed, P(evidence) is far below the smallest double: the posterior of H0
    // must still be the reference one, without IncompatibleEvidence
    template < template < typename > class ENGINE >
    static void checkLongObservedHMM(int n, int nb_hidden, int nb_obs) {
      const auto bn                   = hmm(n, nb_hidden, nb_obs);
      const auto [reference, log2_pe] = referencePosteriorOfH0(hmmTables(bn, n, nb_hidden, nb_obs));

      ENGINE< double > ie(&bn);
      for (int i = 0; i < n; ++i)
        ie.addEvidence("O" + std::to_string(i), observation(i, nb_obs));
      ie.addTarget("H0");

      gum::Tensor< double > posterior;
      CHECK_NOTHROW(posterior = ie.posterior("H0"));
      if (posterior.domainSize() != static_cast< gum::Size >(nb_hidden)) return;
      gum::Instantiation inst(posterior);
      for (gum::Idx h = 0; h < static_cast< gum::Idx >(nb_hidden); ++h) {
        inst.chgVal(bn.variableFromName("H0"), h);
        CHECK(posterior[inst] == doctest::Approx(reference[h]).epsilon(1e-9));
      }

      // P(e) itself is below the smallest double, not its logarithm
      if constexpr (hasEvidenceProbability< ENGINE >) {
        CHECK(ie.evidenceLog2Probability() == doctest::Approx(log2_pe).epsilon(1e-9));
        CHECK_EQ(ie.evidenceProbability(), 0.0);

        // also through the interface of the engines computing P(e)
        gum::EvidenceInference< double >& evidence_inference = ie;
        CHECK(evidence_inference.evidenceLog2Probability()
              == doctest::Approx(log2_pe).epsilon(1e-9));
      }

      // a change of the last observation: the messages that it does not invalidate keep their
      // scale, whose exponents are read again by P(e) (with schedules, written by the operations
      // of the previous schedule). Compared to a new engine
      const auto last    = "O" + std::to_string(n - 1);
      const auto new_obs = (observation(n - 1, nb_obs) + 1) % static_cast< gum::Idx >(nb_obs);
      ie.chgEvidence(last, new_obs);
      ENGINE< double > fresh(&bn);
      for (int i = 0; i < n - 1; ++i)
        fresh.addEvidence("O" + std::to_string(i), observation(i, nb_obs));
      fresh.addEvidence(last, new_obs);
      fresh.addTarget("H0");
      if constexpr (hasEvidenceProbability< ENGINE >) {
        CHECK(ie.evidenceLog2Probability()
              == doctest::Approx(fresh.evidenceLog2Probability()).epsilon(1e-9));
      }
      CHECK_NOTHROW(posterior = ie.posterior("H0"));
      const auto& expected = fresh.posterior("H0");
      for (gum::Idx h = 0; h < static_cast< gum::Idx >(nb_hidden); ++h) {
        inst.chgVal(bn.variableFromName("H0"), h);
        CHECK(posterior[inst] == doctest::Approx(expected[inst]).epsilon(1e-9));
      }
    }

    // the MPE of the long observed HMM: the max-products underflow along the chain as the sums do
    static void checkMPEOnALongObservedHMM(int n, int nb_hidden, int nb_obs) {
      const auto   bn                 = hmm(n, nb_hidden, nb_obs);
      const auto   tables             = hmmTables(bn, n, nb_hidden, nb_obs);
      const double log2_pe            = referencePosteriorOfH0(tables).second;
      const auto [values, log2_joint] = referenceMPE(tables);

      gum::LazyPropagation< double > ie(&bn);
      for (int i = 0; i < n; ++i)
        ie.addEvidence("O" + std::to_string(i), observation(i, nb_obs));

      std::pair< gum::Instantiation, double > mpe;
      CHECK_NOTHROW(mpe = ie.mpeLog2Posterior());
      if (mpe.first.nbrDim() != bn.size()) return;
      for (int i = 0; i < n; ++i)
        CHECK_EQ(mpe.first.val(bn.variableFromName("H" + std::to_string(i))), values[i]);
      CHECK(mpe.second == doctest::Approx(log2_joint - log2_pe).epsilon(1e-9));
    }

    // C -> Oi (n observed children, all the evidence tensors in the clique of C), C -> D -> E: the
    // product of the tensors of the clique of C underflows, not a long chain of messages. The
    // references are computed in the log domain. with_schedules: C -> Pad, Pad with 600001 values
    // and a uniform CPT, targeted so that it is not pruned: the clique {C, Pad} (1.2e6 values) is
    // beyond the threshold (1e6) of the schedules, the products are then scaled with schedules (the
    // exponents of the messages are unknown). Pad changes neither the posteriors nor P(e)
    // the names of the variables are prefixed by prefix (several copies in one Bayes net)
    static void addManyObservedChildren(gum::BayesNet< double >& bn,
                                        int                      n,
                                        bool                     with_schedules,
                                        const std::string&       prefix = "") {
      const auto c = prefix + "C";
      const auto d = prefix + "D";
      const auto e = prefix + "E";
      bn.add(gum::RangeVariable(c, "", 0, 1));
      bn.add(gum::RangeVariable(d, "", 0, 1));
      bn.add(gum::RangeVariable(e, "", 0, 1));
      bn.addArc(c, d);
      bn.addArc(d, e);
      for (int i = 0; i < n; ++i) {
        bn.add(gum::RangeVariable(prefix + "O" + std::to_string(i), "", 0, 1));
        bn.addArc(c, prefix + "O" + std::to_string(i));
      }
      bn.cpt(c).fillWith({0.4, 0.6});
      bn.cpt(d).fillWith({0.9, 0.1, 0.2, 0.8});
      bn.cpt(e).fillWith({0.7, 0.3, 0.1, 0.9});
      for (int i = 0; i < n; ++i)
        bn.cpt(prefix + "O" + std::to_string(i)).fillWith({0.3, 0.7, 0.3003, 0.6997});
      if (with_schedules) {
        bn.add(gum::RangeVariable(prefix + "Pad", "", 0, 600000));
        bn.addArc(c, prefix + "Pad");
        bn.cpt(prefix + "Pad").fillWith(1.0 / 600001.0);
      }
    }

    [[nodiscard]] static gum::BayesNet< double > manyObservedChildren(int n, bool with_schedules) {
      gum::BayesNet< double > bn;
      addManyObservedChildren(bn, n, with_schedules);
      return bn;
    }

    // all the Oi observed to 0: log P(C=c, o) = log P(c) + n log P(O=0 | c). Both terms are far
    // below the smallest double (0.3^1000 ~ 1e-523), their ratio is about e. Returns P(C=0 | o)
    [[nodiscard]] static double posteriorOfC0InManyObservedChildren(int n) {
      const double log0 = std::log(0.4) + n * std::log(0.3);
      const double log1 = std::log(0.6) + n * std::log(0.3003);
      return 1.0 - 1.0 / (1.0 + std::exp(log0 - log1));
    }

    // log2 P(o) = log2 sum_c P(C=c, o), computed in the log domain
    [[nodiscard]] static double log2EvidenceProbabilityOfManyObservedChildren(int n) {
      const double log0 = std::log(0.4) + n * std::log(0.3);
      const double log1 = std::log(0.6) + n * std::log(0.3003);
      return (std::max(log0, log1) + std::log1p(std::exp(-std::abs(log0 - log1)))) / std::log(2.0);
    }

    template < template < typename > class ENGINE >
    static void checkManyObservedChildren(int n, bool with_schedules = false) {
      const auto bn = manyObservedChildren(n, with_schedules);

      const double p_c0    = posteriorOfC0InManyObservedChildren(n);
      const double p_c1    = 1.0 - p_c0;
      const double p_d0    = p_c0 * 0.9 + p_c1 * 0.2;
      const double p_e0    = p_d0 * 0.7 + (1.0 - p_d0) * 0.1;
      const double log2_pe = log2EvidenceProbabilityOfManyObservedChildren(n);

      // C and D: the clique {C, D} holds all the evidence. E: its posterior needs the message sent
      // by this clique, which must not underflow
      for (const auto& [target, expected]: {std::pair< std::string, double >{"C", p_c0},
                                            std::pair< std::string, double >{"D", p_d0},
                                            std::pair< std::string, double >{"E", p_e0}}) {
        ENGINE< double > ie(&bn);
        for (int i = 0; i < n; ++i)
          ie.addEvidence("O" + std::to_string(i), 0);
        ie.addTarget(target);
        if (with_schedules) ie.addTarget("Pad");

        gum::Tensor< double > posterior;
        CHECK_NOTHROW(posterior = ie.posterior(target));
        if (posterior.domainSize() != 2) continue;
        gum::Instantiation inst(posterior);
        CHECK(posterior[inst] == doctest::Approx(expected).epsilon(1e-9));

        if constexpr (hasEvidenceProbability< ENGINE >) {
          CHECK(ie.evidenceLog2Probability() == doctest::Approx(log2_pe).epsilon(1e-9));
        }
      }
    }

    // the model of checkManyObservedChildren, joint targets: {C, D} is in the clique of C, whose
    // product underflows; {C, E} is in no clique of the model; {C} is a subset of the joint target
    // {C, D}. References: p(c, d) = p(c) P(d|c), p(c, e) = sum_d p(c) P(d|c) P(e|d)
    template < template < typename > class ENGINE >
    static void checkJointPosteriorsOfManyObservedChildren(int n, bool with_schedules = false) {
      const auto bn = manyObservedChildren(n, with_schedules);
      const auto c  = bn.idFromName("C");
      const auto d  = bn.idFromName("D");
      const auto e  = bn.idFromName("E");

      gum::Tensor< double > p_c;
      p_c << bn.variable(c);
      const double p_c0 = posteriorOfC0InManyObservedChildren(n);
      p_c.fillWith({p_c0, 1.0 - p_c0});
      const auto expected_cd = p_c * bn.cpt(d);
      const auto expected_ce = (expected_cd * bn.cpt(e)).sumOut(gum::VariableSet{&bn.variable(d)});

      const auto check_equal
          = [](const gum::Tensor< double >& joint, const gum::Tensor< double >& expected) {
              CHECK_EQ(joint.domainSize(), expected.domainSize());
              if (joint.domainSize() != expected.domainSize()) return;
              gum::Instantiation inst(expected);
              for (inst.setFirst(); !inst.end(); inst.inc())
                CHECK(joint[inst] == doctest::Approx(expected[inst]).epsilon(1e-9));
            };

      for (const auto& [target, expected]:
           {std::pair< gum::NodeSet, const gum::Tensor< double >* >{{c, d}, &expected_cd},
            std::pair< gum::NodeSet, const gum::Tensor< double >* >{{c, e}, &expected_ce}}) {
        ENGINE< double > ie(&bn);
        for (int i = 0; i < n; ++i)
          ie.addEvidence("O" + std::to_string(i), 0);
        ie.addJointTarget(target);
        if (with_schedules) ie.addTarget("Pad");

        gum::Tensor< double > joint;
        CHECK_NOTHROW(joint = ie.jointPosterior(target));
        check_equal(joint, *expected);

        // a subset of the declared joint target
        CHECK_NOTHROW(joint = ie.jointPosterior(gum::NodeSet{c}));
        check_equal(joint, p_c);
      }
    }

    // three connected components: two copies of the model of checkManyObservedChildren (n = 1000
    // and 700, prefixes "a" and "b"), both underflowing, and A -> B without evidence (mass 1).
    // log2 P(e) is the sum of the masses of the components: a component counted twice or missed
    // changes P(e) but not the posteriors
    template < template < typename > class ENGINE >
    static void checkEvidenceProbabilityOfSeveralComponents(bool with_schedules = false) {
      gum::BayesNet< double > bn;
      addManyObservedChildren(bn, 1000, with_schedules, "a");
      addManyObservedChildren(bn, 700, false, "b");
      bn.add(gum::RangeVariable("A", "", 0, 1));
      bn.add(gum::RangeVariable("B", "", 0, 1));
      bn.addArc("A", "B");
      bn.cpt("A").fillWith({0.2, 0.8});
      bn.cpt("B").fillWith({0.5, 0.5, 0.1, 0.9});

      ENGINE< double > ie(&bn);
      for (int i = 0; i < 1000; ++i)
        ie.addEvidence("aO" + std::to_string(i), 0);
      for (int i = 0; i < 700; ++i)
        ie.addEvidence("bO" + std::to_string(i), 0);

      CHECK(ie.evidenceLog2Probability()
            == doctest::Approx(log2EvidenceProbabilityOfManyObservedChildren(1000)
                               + log2EvidenceProbabilityOfManyObservedChildren(700))
                   .epsilon(1e-9));
      for (const auto& [name, n]:
           {std::pair< std::string, int >{"aC", 1000}, std::pair< std::string, int >{"bC", 700}}) {
        gum::Tensor< double > posterior;
        CHECK_NOTHROW(posterior = ie.posterior(name));
        if (posterior.domainSize() != 2) continue;
        gum::Instantiation inst(posterior);
        CHECK(posterior[inst]
              == doctest::Approx(posteriorOfC0InManyObservedChildren(n)).epsilon(1e-9));
      }
    }

    // the model of checkManyObservedChildren: after an inference with scaled products, the values
    // of two hard evidence change (O0 and O1: 0 -> 1). The junction tree is kept, the CPTs are
    // projected again and the products are plain again, then scaled again (they still underflow).
    // The posteriors and P(e) are the ones of a new engine
    template < template < typename > class ENGINE >
    static void checkHardEvidenceChangedAfterScaledProducts(int n, bool with_schedules = false) {
      const auto bn = manyObservedChildren(n, with_schedules);

      ENGINE< double > ie(&bn);
      for (int i = 0; i < n; ++i)
        ie.addEvidence("O" + std::to_string(i), 0);
      CHECK_NOTHROW(ie.posterior("C"));
      CHECK_NOTHROW(ie.posterior("E"));

      ie.chgEvidence("O0", 1);
      ie.chgEvidence("O1", 1);
      ENGINE< double > fresh(&bn);
      for (int i = 0; i < n; ++i)
        fresh.addEvidence("O" + std::to_string(i), (i < 2) ? 1 : 0);

      if constexpr (hasEvidenceProbability< ENGINE >) {
        CHECK(ie.evidenceLog2Probability()
              == doctest::Approx(fresh.evidenceLog2Probability()).epsilon(1e-9));
      }
      // compared value by value: the GUM_CHECK_TENSOR_* macros do not see NaN
      for (const auto* name: {"C", "D", "E"}) {
        gum::Tensor< double > posterior;
        CHECK_NOTHROW(posterior = ie.posterior(name));
        const auto& expected = fresh.posterior(name);
        CHECK_EQ(posterior.domainSize(), expected.domainSize());
        if (posterior.domainSize() != expected.domainSize()) continue;
        gum::Instantiation inst(expected);
        for (inst.setFirst(); !inst.end(); inst.inc())
          CHECK(posterior[inst] == doctest::Approx(expected[inst]).epsilon(1e-9));
      }
    }

    // a null joint posterior is computed again with scaled products: an evidence really
    // incompatible must still raise IncompatibleEvidence, and the engine must still work after
    template < template < typename > class ENGINE >
    static void checkIncompatibleEvidenceIsStillDetected() {
      auto bn = gum::BayesNet< double >::fastPrototype("A->B<-C");
      bn.cpt("B").fillWith({1, 0, 1, 0, 1, 0, 1, 0});   // B = 0 whatever A and C

      ENGINE< double > ie(&bn);
      ie.addEvidence("B", 1);
      CHECK_THROWS_AS(ie.posterior("A"), const gum::IncompatibleEvidence&);

      ie.chgEvidence("B", 0);
      gum::Tensor< double > posterior;
      CHECK_NOTHROW(posterior = ie.posterior("A"));
      GUM_CHECK_TENSOR_ALMOST_EQUALS(posterior, bn.cpt("A"));
    }

    // the posteriors do not depend on the scale of the likelihoods: n likelihoods multiplied by
    // factor give an evidence mass factor^n times larger, far beyond the range of the doubles
    // (below the smallest one for factor = 1e-3, above the largest one for factor = 1e3)
    template < template < typename > class ENGINE >
    static void checkScaleOfTheLikelihoods(int n, double factor) {
      const auto bn = hmm(n, 2, 2);

      ENGINE< double > unscaled(&bn);
      ENGINE< double > scaled(&bn);
      for (int i = 0; i < n; ++i) {
        const std::string           name = "H" + std::to_string(i);
        const std::vector< double > lik  = {(i % 3 == 0) ? 0.3 : 1.0, (i % 3 == 0) ? 1.0 : 0.6};
        unscaled.addEvidence(name, lik);
        scaled.addEvidence(name, std::vector< double >{lik[0] * factor, lik[1] * factor});
      }
      unscaled.addTarget("H0");
      scaled.addTarget("H0");

      gum::Tensor< double > posterior;
      CHECK_NOTHROW(posterior = scaled.posterior("H0"));
      if (posterior.domainSize() != 2) return;
      GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS(unscaled.posterior("H0"), posterior);

      // log2 of the evidence mass: shifted by n log2(factor)
      if constexpr (hasEvidenceProbability< ENGINE >) {
        const double expected = unscaled.evidenceLog2Probability() + n * std::log2(factor);
        CHECK(scaled.evidenceLog2Probability() == doctest::Approx(expected).epsilon(1e-9));
      }
    }

    // C -> Oi (n children observed to 0: the product of the clique of C underflows, the products
    // are scaled), C -> D -> E -> F -> G, soft evidence on E and G. The posterior of G is computed
    // first (messages toward G only), then the evidence on G changes: the cliques far from G keep
    // their scaled products, the messages they send afterwards toward the root (the clique {C, D},
    // the smallest one) must not be taken as unscaled. with_schedules: C -> Pad as in
    // checkManyObservedChildren (every node is a target), the inference uses schedules
    template < template < typename > class ENGINE >
    static void checkSoftEvidenceChangedAfterScaledProducts(int n, bool with_schedules = false) {
      gum::BayesNet< double > bn;
      bn.add(gum::RangeVariable("C", "", 0, 1));
      bn.add(gum::RangeVariable("D", "", 0, 1));
      for (const auto* name: {"E", "F", "G"})
        bn.add(gum::RangeVariable(name, "", 0, 2));
      bn.addArc("C", "D");
      bn.addArc("D", "E");
      bn.addArc("E", "F");
      bn.addArc("F", "G");
      for (int i = 0; i < n; ++i) {
        bn.add(gum::RangeVariable("O" + std::to_string(i), "", 0, 1));
        bn.addArc("C", "O" + std::to_string(i));
      }
      bn.cpt("C").fillWith({0.4, 0.6});
      bn.cpt("D").fillWith({0.9, 0.1, 0.2, 0.8});
      bn.cpt("E").fillWith({0.5, 0.3, 0.2, 0.1, 0.6, 0.3});
      bn.cpt("F").fillWith({0.7, 0.2, 0.1, 0.2, 0.5, 0.3, 0.1, 0.1, 0.8});
      bn.cpt("G").fillWith({0.6, 0.3, 0.1, 0.3, 0.3, 0.4, 0.2, 0.2, 0.6});
      for (int i = 0; i < n; ++i)
        bn.cpt("O" + std::to_string(i)).fillWith({0.3, 0.7, 0.3003, 0.6997});
      if (with_schedules) {
        bn.add(gum::RangeVariable("Pad", "", 0, 600000));
        bn.addArc("C", "Pad");
        bn.cpt("Pad").fillWith(1.0 / 600001.0);
      }

      // the product of the clique {D, E} is far from [0.5, 1): scaled by an unknown power of 2
      const std::vector< double > lik_e       = {0.1, 0.2, 0.15};
      const std::vector< double > lik_g       = {0.3, 0.5, 0.9};
      const std::vector< double > lik_g_after = {0.8, 0.1, 0.4};

      // reference: log2 P(e) = log2 sum_c P(c) P(O=0|c)^n inner(c), inner(c) summing out D..G
      gum::Tensor< double > le, lg;
      le << bn.variableFromName("E");
      le.fillWith(lik_e);
      lg << bn.variableFromName("G");
      lg.fillWith(lik_g_after);
      const auto         inner = (bn.cpt("D") * bn.cpt("E") * le * bn.cpt("F") * bn.cpt("G") * lg)
                                     .sumOut(gum::VariableSet{&bn.variableFromName("D"),
                                                              &bn.variableFromName("E"),
                                                              &bn.variableFromName("F"),
                                                              &bn.variableFromName("G")});
      gum::Instantiation inst(inner);
      double             log2_terms[2];
      for (gum::Idx c = 0; c < 2; ++c) {
        inst.chgVal(bn.variableFromName("C"), c);
        log2_terms[c]
            = std::log2((c == 0 ? 0.4 : 0.6) * inner[inst]) + n * std::log2(c == 0 ? 0.3 : 0.3003);
      }
      const double top = std::max(log2_terms[0], log2_terms[1]);
      const double log2_pe
          = top + std::log2(std::exp2(log2_terms[0] - top) + std::exp2(log2_terms[1] - top));

      ENGINE< double > ie(&bn);
      for (int i = 0; i < n; ++i)
        ie.addEvidence("O" + std::to_string(i), 0);
      ie.addEvidence("E", lik_e);
      ie.addEvidence("G", lik_g);
      CHECK_NOTHROW(ie.posterior("G"));

      ie.chgEvidence("G", lik_g_after);
      CHECK(ie.evidenceLog2Probability() == doctest::Approx(log2_pe).epsilon(1e-9));
    }

    // an impossible evidence: P(e) = 0 and log2 P(e) = -infinity, without exception (unlike the
    // posteriors), whether the null mass is in a clique or in a constant (a CPT whose variables
    // all received hard evidence)
    template < template < typename > class ENGINE >
    static void checkImpossibleEvidenceProbability() {
      auto bn = gum::BayesNet< double >::fastPrototype("A->B<-C");
      bn.cpt("B").fillWith({1, 0, 1, 0, 1, 0, 1, 0});   // B = 0 whatever A and C
      constexpr double minus_infinity = -std::numeric_limits< double >::infinity();

      // B = 1: a null mass in the clique of B
      ENGINE< double > ie(&bn);
      ie.addEvidence("B", 1);
      CHECK_EQ(ie.evidenceLog2Probability(), minus_infinity);
      CHECK_EQ(ie.evidenceProbability(), 0.0);
      CHECK_THROWS_AS(ie.posterior("A"), const gum::IncompatibleEvidence&);

      // A, B and C observed: the CPT of B is a null constant
      ie.addEvidence("A", 0);
      ie.addEvidence("C", 1);
      CHECK_EQ(ie.evidenceLog2Probability(), minus_infinity);
      CHECK_EQ(ie.evidenceProbability(), 0.0);

      // a possible evidence again: P(A = 0) P(C = 1)
      ie.chgEvidence("B", 0);
      gum::Instantiation ia(bn.cpt("A"));
      gum::Instantiation ic(bn.cpt("C"));
      ia.chgVal(bn.variableFromName("A"), 0);
      ic.chgVal(bn.variableFromName("C"), 1);
      CHECK(ie.evidenceProbability()
            == doctest::Approx(bn.cpt("A")[ia] * bn.cpt("C")[ic]).epsilon(1e-12));
    }

    // P(e) computes only the messages toward the roots: the posteriors asked afterwards, and P(e)
    // after a change of evidence, are the ones of a new engine (2 connected components)
    template < template < typename > class ENGINE >
    static void checkPosteriorsAfterEvidenceProbability() {
      const auto bn = gum::BayesNet< double >::fastPrototype("A->B->C;B->D;E->F->G");

      const auto check = [&bn](ENGINE< double >& ie, const auto& add_evidence) {
        ENGINE< double > reference(&bn);
        add_evidence(reference);
        for (const auto node: bn.nodes())
          GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS(reference.posterior(node), ie.posterior(node));
        ENGINE< double > other(&bn);
        add_evidence(other);
        CHECK(ie.evidenceLog2Probability()
              == doctest::Approx(other.evidenceLog2Probability()).epsilon(1e-12));
      };

      ENGINE< double > ie(&bn);
      const auto       first = [](ENGINE< double >& e) {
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
      check(ie, [](ENGINE< double >& e) {
        e.addEvidence("C", 0);
        e.addEvidence("G", 1);
        e.addEvidence("E", std::vector< double >{0.2, 0.7});
      });
    }

    // A -> B -> C, likelihoods close to 1e200 on A and B, in the same clique: their product (1e400)
    // overflows. The posteriors are the ones of the likelihoods divided by 1e200 (no NaN)
    template < template < typename > class ENGINE >
    static void checkProductOfLargeLikelihoodsOverflows() {
      const auto       bn = gum::BayesNet< double >::fastPrototype("A->B->C");
      ENGINE< double > reference(&bn);
      ENGINE< double > large(&bn);
      for (const auto& name: {"A", "B"}) {
        reference.addEvidence(name, std::vector< double >{1.0, 0.5});
        large.addEvidence(name, std::vector< double >{1e200, 0.5e200});
      }
      for (const auto& name: {"A", "B", "C"}) {
        gum::Tensor< double > posterior;
        CHECK_NOTHROW(posterior = large.posterior(name));
        if (posterior.domainSize() != 2) continue;
        // the sum detects a NaN, which max() of the comparison below may skip
        CHECK_EQ(posterior.sum(), doctest::Approx(1.0));
        GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS(reference.posterior(name), posterior);
      }
    }

    // the value of a tensor of one variable
    [[nodiscard]] static double valueOf(const gum::Tensor< double >& t, gum::Idx val) {
      gum::Instantiation inst(t);
      inst.chgVal(t.variable(0), val);
      return t[inst];
    }

    // a hard evidence [0, lambda] on X is a likelihood, as a soft evidence: P(e) = P(X = 1) lambda,
    // lambda counted once although X belongs to 4 CPTs, also in a constant (a CPT whose variables
    // all received hard evidence); the posteriors do not depend on lambda, even when lambda^4 is
    // below the smallest double; the evidence is kept as given
    template < template < typename > class ENGINE >
    static void checkLikelihoodOfAHardEvidence() {
      const auto bn = gum::BayesNet< double >::fastPrototype("A->X->B;X->C;X->D");
      const auto x  = bn.idFromName("X");

      ENGINE< double > observed(&bn);
      observed.addEvidence("X", 1);
      double log2_px1 = 0;
      if constexpr (hasEvidenceProbability< ENGINE >) log2_px1 = observed.evidenceLog2Probability();

      for (const double lambda: {0.5, 3.0, 1e-200}) {
        ENGINE< double > ie(&bn);
        ie.addEvidence("X", std::vector< double >{0.0, lambda});
        CHECK(ie.hasHardEvidence("X"));
        CHECK_EQ(valueOf(*ie.evidence()[x], 1), lambda);
        for (const auto& name: {"A", "B", "C", "D"}) {
          gum::Tensor< double > posterior;
          CHECK_NOTHROW(posterior = ie.posterior(name));
          if (posterior.domainSize() == 2)
            GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS(observed.posterior(name), posterior);
        }
        if constexpr (hasEvidenceProbability< ENGINE >) {
          CHECK(ie.evidenceLog2Probability()
                == doctest::Approx(log2_px1 + std::log2(lambda)).epsilon(1e-9));

          // continuity with the soft evidence [1e-12 lambda, lambda]
          ENGINE< double > soft(&bn);
          soft.addEvidence("X", std::vector< double >{1e-12 * lambda, lambda});
          CHECK(soft.hasSoftEvidence("X"));
          CHECK(soft.evidenceLog2Probability()
                == doctest::Approx(ie.evidenceLog2Probability()).epsilon(1e-9));
        }
      }

      if constexpr (hasEvidenceProbability< ENGINE >) {
        // a new lambda, then a new observed value
        ENGINE< double > ie(&bn);
        ie.addEvidence("X", std::vector< double >{0.0, 0.5});
        CHECK(ie.evidenceLog2Probability() == doctest::Approx(log2_px1 - 1).epsilon(1e-9));
        ie.chgEvidence("X", std::vector< double >{0.0, 0.25});
        CHECK(ie.evidenceLog2Probability() == doctest::Approx(log2_px1 - 2).epsilon(1e-9));
        ie.chgEvidence("X", std::vector< double >{0.25, 0.0});
        observed.chgEvidence("X", 0);
        CHECK(ie.evidenceLog2Probability()
              == doctest::Approx(observed.evidenceLog2Probability() - 2).epsilon(1e-9));

        // every variable observed: the CPTs are constants
        gum::Instantiation inst;
        for (const auto node: bn.nodes())
          inst.add(bn.variable(node));
        inst.setFirst();
        inst.chgVal(bn.variable(x), 1);
        ENGINE< double > all(&bn);
        for (const auto node: bn.nodes())
          if (node != x) all.addEvidence(node, 0);
        all.addEvidence("X", std::vector< double >{0.0, 0.5});
        CHECK(all.evidenceLog2Probability()
              == doctest::Approx(bn.log2JointProbability(inst) - 1).epsilon(1e-9));
      }
    }
  };

  // 2 hidden values: small cliques, the inference does not use schedules
  GUM_TEST(LongObservedHMMWithoutSchedulesLazyPropagation) {
    checkLongObservedHMM< gum::LazyPropagation >(1000, 2, 10);
  }

  GUM_TEST(LongObservedHMMWithoutSchedulesShaferShenoy) {
    checkLongObservedHMM< gum::ShaferShenoyInference >(1000, 2, 10);
  }

  GUM_TEST(LongObservedHMMWithoutSchedulesVariableElimination) {
    checkLongObservedHMM< gum::VariableElimination >(1000, 2, 10);
  }

  // 40 hidden values: the cliques {Hi, H(i+1)} sum to about 1.6e6 values, above the threshold
  // (1e6) beyond which the inference uses schedules
  GUM_TEST(LongObservedHMMWithSchedulesLazyPropagation) {
    checkLongObservedHMM< gum::LazyPropagation >(1000, 40, 10);
  }

  GUM_TEST(LongObservedHMMWithSchedulesShaferShenoy) {
    checkLongObservedHMM< gum::ShaferShenoyInference >(1000, 40, 10);
  }

  GUM_TEST(LongObservedHMMWithSchedulesVariableElimination) {
    checkLongObservedHMM< gum::VariableElimination >(1000, 40, 10);
  }

  GUM_TEST(MPEOnALongObservedHMMWithoutSchedules) { checkMPEOnALongObservedHMM(1000, 2, 10); }

  GUM_TEST(MPEOnALongObservedHMMWithSchedules) { checkMPEOnALongObservedHMM(1000, 40, 10); }

  GUM_TEST(ManyObservedChildrenLazyPropagation) {
    checkManyObservedChildren< gum::LazyPropagation >(1000);
  }

  GUM_TEST(ManyObservedChildrenShaferShenoy) {
    checkManyObservedChildren< gum::ShaferShenoyInference >(1000);
  }

  GUM_TEST(ManyObservedChildrenVariableElimination) {
    checkManyObservedChildren< gum::VariableElimination >(1000);
  }

  GUM_TEST(ManyObservedChildrenWithSchedulesLazyPropagation) {
    checkManyObservedChildren< gum::LazyPropagation >(1000, true);
  }

  GUM_TEST(ManyObservedChildrenWithSchedulesShaferShenoy) {
    checkManyObservedChildren< gum::ShaferShenoyInference >(1000, true);
  }

  GUM_TEST(JointPosteriorsOfManyObservedChildrenLazyPropagation) {
    checkJointPosteriorsOfManyObservedChildren< gum::LazyPropagation >(1000);
  }

  GUM_TEST(JointPosteriorsOfManyObservedChildrenShaferShenoy) {
    checkJointPosteriorsOfManyObservedChildren< gum::ShaferShenoyInference >(1000);
  }

  GUM_TEST(JointPosteriorsOfManyObservedChildrenVariableElimination) {
    checkJointPosteriorsOfManyObservedChildren< gum::VariableElimination >(1000);
  }

  GUM_TEST(JointPosteriorsOfManyObservedChildrenWithSchedulesLazyPropagation) {
    checkJointPosteriorsOfManyObservedChildren< gum::LazyPropagation >(1000, true);
  }

  GUM_TEST(JointPosteriorsOfManyObservedChildrenWithSchedulesShaferShenoy) {
    checkJointPosteriorsOfManyObservedChildren< gum::ShaferShenoyInference >(1000, true);
  }

  GUM_TEST(EvidenceProbabilityOfSeveralComponentsLazyPropagation) {
    checkEvidenceProbabilityOfSeveralComponents< gum::LazyPropagation >();
  }

  GUM_TEST(EvidenceProbabilityOfSeveralComponentsShaferShenoy) {
    checkEvidenceProbabilityOfSeveralComponents< gum::ShaferShenoyInference >();
  }

  GUM_TEST(EvidenceProbabilityOfSeveralComponentsWithSchedulesLazyPropagation) {
    checkEvidenceProbabilityOfSeveralComponents< gum::LazyPropagation >(true);
  }

  GUM_TEST(EvidenceProbabilityOfSeveralComponentsWithSchedulesShaferShenoy) {
    checkEvidenceProbabilityOfSeveralComponents< gum::ShaferShenoyInference >(true);
  }

  GUM_TEST(HardEvidenceChangedAfterScaledProductsLazyPropagation) {
    checkHardEvidenceChangedAfterScaledProducts< gum::LazyPropagation >(1000);
  }

  GUM_TEST(HardEvidenceChangedAfterScaledProductsShaferShenoy) {
    checkHardEvidenceChangedAfterScaledProducts< gum::ShaferShenoyInference >(1000);
  }

  GUM_TEST(HardEvidenceChangedAfterScaledProductsVariableElimination) {
    checkHardEvidenceChangedAfterScaledProducts< gum::VariableElimination >(1000);
  }

  GUM_TEST(HardEvidenceChangedAfterScaledProductsWithSchedulesLazyPropagation) {
    checkHardEvidenceChangedAfterScaledProducts< gum::LazyPropagation >(1000, true);
  }

  GUM_TEST(HardEvidenceChangedAfterScaledProductsWithSchedulesShaferShenoy) {
    checkHardEvidenceChangedAfterScaledProducts< gum::ShaferShenoyInference >(1000, true);
  }

  GUM_TEST(IncompatibleEvidenceIsStillDetectedLazyPropagation) {
    checkIncompatibleEvidenceIsStillDetected< gum::LazyPropagation >();
  }

  GUM_TEST(IncompatibleEvidenceIsStillDetectedShaferShenoy) {
    checkIncompatibleEvidenceIsStillDetected< gum::ShaferShenoyInference >();
  }

  GUM_TEST(IncompatibleEvidenceIsStillDetectedVariableElimination) {
    checkIncompatibleEvidenceIsStillDetected< gum::VariableElimination >();
  }

  GUM_TEST(ScaleOfTheLikelihoodsLazyPropagation) {
    checkScaleOfTheLikelihoods< gum::LazyPropagation >(400, 1e-3);
  }

  GUM_TEST(ScaleOfTheLikelihoodsShaferShenoy) {
    checkScaleOfTheLikelihoods< gum::ShaferShenoyInference >(400, 1e-3);
  }

  GUM_TEST(ScaleOfTheLikelihoodsVariableElimination) {
    checkScaleOfTheLikelihoods< gum::VariableElimination >(400, 1e-3);
  }

  // likelihoods above 1: the messages grow beyond the largest double without rescaling
  GUM_TEST(LargeLikelihoodsLazyPropagation) {
    checkScaleOfTheLikelihoods< gum::LazyPropagation >(400, 1e3);
  }

  GUM_TEST(LargeLikelihoodsShaferShenoy) {
    checkScaleOfTheLikelihoods< gum::ShaferShenoyInference >(400, 1e3);
  }

  GUM_TEST(LargeLikelihoodsVariableElimination) {
    checkScaleOfTheLikelihoods< gum::VariableElimination >(400, 1e3);
  }

  GUM_TEST(SoftEvidenceChangedAfterScaledProductsLazyPropagation) {
    checkSoftEvidenceChangedAfterScaledProducts< gum::LazyPropagation >(1000);
  }

  GUM_TEST(SoftEvidenceChangedAfterScaledProductsShaferShenoy) {
    checkSoftEvidenceChangedAfterScaledProducts< gum::ShaferShenoyInference >(1000);
  }

  GUM_TEST(SoftEvidenceChangedAfterScaledProductsWithSchedulesLazyPropagation) {
    checkSoftEvidenceChangedAfterScaledProducts< gum::LazyPropagation >(1000, true);
  }

  GUM_TEST(SoftEvidenceChangedAfterScaledProductsWithSchedulesShaferShenoy) {
    checkSoftEvidenceChangedAfterScaledProducts< gum::ShaferShenoyInference >(1000, true);
  }

  // the model of checkManyObservedChildren: the max-product of the clique of C underflows during
  // the diffusion of the MPE, the products are then scaled. MPE: C = 1 (P(O=0|C=1)^n / P(O=0|C=0)^n
  // is about e), then D = 1 and E = 1
  GUM_TEST(MPEWhenTheMaxProductUnderflows) {
    const int               n = 1000;
    gum::BayesNet< double > bn;
    bn.add(gum::RangeVariable("C", "", 0, 1));
    bn.add(gum::RangeVariable("D", "", 0, 1));
    bn.add(gum::RangeVariable("E", "", 0, 1));
    bn.addArc("C", "D");
    bn.addArc("D", "E");
    for (int i = 0; i < n; ++i) {
      bn.add(gum::RangeVariable("O" + std::to_string(i), "", 0, 1));
      bn.addArc("C", "O" + std::to_string(i));
    }
    bn.cpt("C").fillWith({0.4, 0.6});
    bn.cpt("D").fillWith({0.9, 0.1, 0.2, 0.8});
    bn.cpt("E").fillWith({0.7, 0.3, 0.1, 0.9});
    for (int i = 0; i < n; ++i)
      bn.cpt("O" + std::to_string(i)).fillWith({0.3, 0.7, 0.3003, 0.6997});

    // log2 P(e) as in checkManyObservedChildren, log2 P(C=1, D=1, E=1, e) = log2(0.6 0.8 0.9) +
    // n log2(0.3003)
    const double log0     = std::log2(0.4) + n * std::log2(0.3);
    const double log1     = std::log2(0.6) + n * std::log2(0.3003);
    const double top      = std::max(log0, log1);
    const double log2_pe  = top + std::log2(std::exp2(log0 - top) + std::exp2(log1 - top));
    const double log2_mpe = std::log2(0.6 * 0.8 * 0.9) + n * std::log2(0.3003);

    gum::LazyPropagation< double > ie(&bn);
    for (int i = 0; i < n; ++i)
      ie.addEvidence("O" + std::to_string(i), 0);

    std::pair< gum::Instantiation, double > mpe;
    CHECK_NOTHROW(mpe = ie.mpeLog2Posterior());
    if (mpe.first.nbrDim() != bn.size()) return;
    for (const auto* name: {"C", "D", "E"})
      CHECK_EQ(mpe.first.val(bn.variableFromName(name)), 1u);
    CHECK(mpe.second == doctest::Approx(log2_mpe - log2_pe).epsilon(1e-9));

    // the engine still works after
    CHECK(ie.posterior("C").max() > 0.5);
  }

  GUM_TEST(ImpossibleEvidenceProbabilityLazyPropagation) {
    checkImpossibleEvidenceProbability< gum::LazyPropagation >();
  }

  GUM_TEST(ImpossibleEvidenceProbabilityShaferShenoy) {
    checkImpossibleEvidenceProbability< gum::ShaferShenoyInference >();
  }

  GUM_TEST(PosteriorsAfterEvidenceProbabilityLazyPropagation) {
    checkPosteriorsAfterEvidenceProbability< gum::LazyPropagation >();
  }

  GUM_TEST(PosteriorsAfterEvidenceProbabilityShaferShenoy) {
    checkPosteriorsAfterEvidenceProbability< gum::ShaferShenoyInference >();
  }

  GUM_TEST(ProductOfLargeLikelihoodsOverflowsLazyPropagation) {
    checkProductOfLargeLikelihoodsOverflows< gum::LazyPropagation >();
  }

  GUM_TEST(ProductOfLargeLikelihoodsOverflowsShaferShenoy) {
    checkProductOfLargeLikelihoodsOverflows< gum::ShaferShenoyInference >();
  }

  GUM_TEST(ProductOfLargeLikelihoodsOverflowsVariableElimination) {
    checkProductOfLargeLikelihoodsOverflows< gum::VariableElimination >();
  }

  GUM_TEST(LikelihoodOfAHardEvidenceLazyPropagation) {
    checkLikelihoodOfAHardEvidence< gum::LazyPropagation >();
  }

  GUM_TEST(LikelihoodOfAHardEvidenceShaferShenoy) {
    checkLikelihoodOfAHardEvidence< gum::ShaferShenoyInference >();
  }

  GUM_TEST(LikelihoodOfAHardEvidenceVariableElimination) {
    checkLikelihoodOfAHardEvidence< gum::VariableElimination >();
  }
}   // namespace gum_tests
