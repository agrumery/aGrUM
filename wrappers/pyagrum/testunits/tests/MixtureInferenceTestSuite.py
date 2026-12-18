############################################################################
#   This file is part of the aGrUM/pyAgrum library.                        #
#                                                                          #
#   Copyright (c) 2005-2026 by                                             #
#       - Pierre-Henri WUILLEMIN(_at_LIP6)                                 #
#       - Christophe GONZALES(_at_AMU)                                     #
#                                                                          #
#   The aGrUM/pyAgrum library is free software; you can redistribute it    #
#   and/or modify it under the terms of either :                           #
#                                                                          #
#    - the GNU Lesser General Public License as published by               #
#      the Free Software Foundation, either version 3 of the License,      #
#      or (at your option) any later version,                              #
#    - the MIT license (MIT),                                              #
#    - or both in dual license, as here.                                   #
#                                                                          #
#   (see https://agrum.gitlab.io/articles/dual-licenses-lgplv3mit.html)    #
#                                                                          #
#   This aGrUM/pyAgrum library is distributed in the hope that it will be  #
#   useful, but WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,          #
#   INCLUDING BUT NOT LIMITED TO THE WARRANTIES MERCHANTABILITY or FITNESS #
#   FOR A PARTICULAR PURPOSE  AND NONINFRINGEMENT. IN NO EVENT SHALL THE   #
#   AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER #
#   LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE,        #
#   ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR  #
#   OTHER DEALINGS IN THE SOFTWARE.                                        #
#                                                                          #
#   See LICENCES for more details.                                         #
#                                                                          #
#   SPDX-FileCopyrightText: Copyright 2005-2026                            #
#       - Pierre-Henri WUILLEMIN(_at_LIP6)                                 #
#       - Christophe GONZALES(_at_AMU)                                     #
#   SPDX-License-Identifier: LGPL-3.0-or-later OR MIT                      #
#                                                                          #
#   Contact  : info_at_agrum_dot_org                                       #
#   homepage : http://agrum.gitlab.io                                      #
#   gitlab   : https://gitlab.com/agrumery/agrum                           #
#                                                                          #
############################################################################

import math
import unittest

import pyagrum as gum
import pyagrum.bnmixture as BNM

from .pyAgrumTestSuite import addTests, pyAgrumTestCase


class TestMixtureInference(pyAgrumTestCase):
  def testBNMixtureInference_posterior_noEvidence(self):
    bn0 = gum.fastBN("A->C<-B")
    bn1 = gum.BayesNet(bn0)
    bn1.addArc("A", "B")
    bnm = BNM.BNMixture()
    bnm.add("bn0", bn0, w=1.0)
    bnm.add("bn1", bn1, w=1.0)
    ie = BNM.BNMixtureInference(bnm)
    ie.makeInference()
    p = ie.posterior("A")
    self.assertAlmostEqual(sum(p.tolist()), 1.0, places=5)
    self.assertIn("A", p.names)

  def testBNMixtureInference_posterior_withEvidence(self):
    bn0 = gum.fastBN("A->C<-B")
    bn0.cpt("A").fillWith([0.3, 0.7])
    bn0.cpt("B").fillWith([0.6, 0.4])
    bn0.cpt("C")[{"A": 0, "B": 0}] = [0.9, 0.1]
    bn0.cpt("C")[{"A": 0, "B": 1}] = [0.4, 0.6]
    bn0.cpt("C")[{"A": 1, "B": 0}] = [0.2, 0.8]
    bn0.cpt("C")[{"A": 1, "B": 1}] = [0.7, 0.3]
    bn1 = gum.BayesNet(bn0)
    bn1.addArc("A", "B")
    bn1.cpt("B")[{"A": 0}] = [0.7, 0.3]
    bn1.cpt("B")[{"A": 1}] = [0.5, 0.5]
    bnm = BNM.BNMixture()
    bnm.add("bn0", bn0, w=1.0)
    bnm.add("bn1", bn1, w=2.0)
    ie = BNM.BNMixtureInference(bnm)
    ie.setEvidence({"A": 0})
    ie.makeInference()
    p_mix = ie.posterior("C")
    # A has the same prior in both BNs: P_BNᵢ(A=0) does not change the weights, posterior = normalize(Σ wᵢ · P_BNᵢ(C | evs))
    p0 = gum.getPosterior(bn0, target="C", evs={"A": 0})
    p1 = gum.getPosterior(bn1, target="C", evs={"A": 0})
    p_manual = (p0 + 2 * p1.toVarsIn(bn0)).normalize()
    for v, v_ref in zip(p_mix.tolist(), p_manual.tolist()):
      self.assertAlmostEqual(v, v_ref, places=5)

  def testBNMixtureInference_posteriorIsThePosteriorOfTheMixture(self):
    # P(A | B=1) in the mixture 0.5 b1 + 0.5 b2: (0.5*0.09 + 0.5*0.01, 0.5*0.09 + 0.5*0.81) normalized = (0.1, 0.9)
    b1 = gum.fastBN("A->B")
    b1.cpt("A").fillWith([0.9, 0.1])
    b1.cpt("B")[{"A": 0}] = [0.9, 0.1]
    b1.cpt("B")[{"A": 1}] = [0.1, 0.9]
    b2 = gum.BayesNet(b1)
    b2.cpt("A").fillWith([0.1, 0.9])
    bnm = BNM.BNMixture()
    bnm.add("b1", b1, w=0.5)
    bnm.add("b2", b2, w=0.5)
    ie = BNM.BNMixtureInference(bnm)
    ie.setEvidence({"B": 1})
    ie.makeInference()
    for v, v_ref in zip(ie.posterior("A").tolist(), [0.1, 0.9]):
      self.assertAlmostEqual(v, v_ref, places=10)

    # a BN in which the evidence is impossible does not count
    b3 = gum.BayesNet(b1)
    b3.cpt("B")[{"A": 0}] = [1.0, 0.0]
    b3.cpt("B")[{"A": 1}] = [1.0, 0.0]
    bnm.add("b3", b3, w=10.0)
    ie = BNM.BNMixtureInference(bnm)
    ie.setEvidence({"B": 1})
    for v, v_ref in zip(ie.posterior("A").tolist(), [0.1, 0.9]):
      self.assertAlmostEqual(v, v_ref, places=10)

    # a BN of weight 0 does not count either (its probability of the evidence is not computed)
    b4 = gum.BayesNet(b1)
    b4.cpt("A").fillWith([0.5, 0.5])
    bnm.add("b4", b4, w=1.0)
    bnm.setWeight("b4", 0)
    ie = BNM.BNMixtureInference(bnm)
    ie.setEvidence({"B": 1})
    for v, v_ref in zip(ie.posterior("A").tolist(), [0.1, 0.9]):
      self.assertAlmostEqual(v, v_ref, places=10)

    # without evidence, the weighted mean of the priors of A: (0.5 [0.9, 0.1] + 0.5 [0.1, 0.9] + 10 [0.9, 0.1]) / 11
    ie = BNM.BNMixtureInference(bnm)
    for v, v_ref in zip(ie.posterior("A").tolist(), [9.5 / 11, 1.5 / 11]):
      self.assertAlmostEqual(v, v_ref, places=10)

  def testBNMixtureInference_evidenceBelowTheSmallestFloat(self):
    # A -> O0..O999, all the Oi observed: P(e) ~ 0.3^1000 ~ 1e-523 in both BNs, below the smallest float. The
    # posterior of the mixture is [0.5 P1(A) + 0.5 P2(A)] L(A) normalized, with L(a) = P(O=0 | a)^1000
    n = 1000
    b1 = gum.fastBN("A;" + ";".join(f"A->O{i}" for i in range(n)))
    b1.cpt("A").fillWith([0.9, 0.1])
    for i in range(n):
      b1.cpt(f"O{i}")[{"A": 0}] = [0.3, 0.7]
      b1.cpt(f"O{i}")[{"A": 1}] = [0.3003, 0.6997]
    b2 = gum.BayesNet(b1)
    b2.cpt("A").fillWith([0.1, 0.9])
    bnm = BNM.BNMixture()
    bnm.add("b1", b1, w=0.5)
    bnm.add("b2", b2, w=0.5)
    ie = BNM.BNMixtureInference(bnm)
    ie.setEvidence({f"O{i}": 0 for i in range(n)})

    # the prior of A in the mixture is 0.5 [0.9, 0.1] + 0.5 [0.1, 0.9] = [0.5, 0.5]:
    # p(A=1) = 1 / (1 + (0.3 / 0.3003)^1000)
    p1 = 1.0 / (1.0 + math.exp(n * (math.log(0.3) - math.log(0.3003))))
    for v, v_ref in zip(ie.posterior("A").tolist(), [1 - p1, p1]):
      self.assertAlmostEqual(v, v_ref, places=9)

  def testBNMixtureInference_impossibleEvidenceInOneBNBelowTheSmallestFloatInTheOther(self):
    # the evidence is impossible in b1 (O0 = 0 has a null probability) and has a probability about 1e-523 in b2: the
    # posterior of the mixture is the one of b2, p(A=1) = 0.9 * 0.3003^1000 / (0.1 * 0.3^1000 + 0.9 * 0.3003^1000)
    n = 1000
    b2 = gum.fastBN("A;" + ";".join(f"A->O{i}" for i in range(n)))
    b2.cpt("A").fillWith([0.1, 0.9])
    for i in range(n):
      b2.cpt(f"O{i}")[{"A": 0}] = [0.3, 0.7]
      b2.cpt(f"O{i}")[{"A": 1}] = [0.3003, 0.6997]
    b1 = gum.BayesNet(b2)
    b1.cpt("O0").fillWith([0.0, 1.0, 0.0, 1.0])
    bnm = BNM.BNMixture()
    bnm.add("b1", b1, w=0.9)
    bnm.add("b2", b2, w=0.1)
    ie = BNM.BNMixtureInference(bnm)
    ie.setEvidence({f"O{i}": 0 for i in range(n)})

    p1 = 1.0 / (1.0 + math.exp(math.log(0.1 / 0.9) + n * (math.log(0.3) - math.log(0.3003))))
    for v, v_ref in zip(ie.posterior("A").tolist(), [1 - p1, p1]):
      self.assertAlmostEqual(v, v_ref, places=9)

  def testBNMixtureInference_impossibleEvidenceRaises(self):
    b1 = gum.fastBN("A->B")
    b1.cpt("B")[{"A": 0}] = [1.0, 0.0]
    b1.cpt("B")[{"A": 1}] = [1.0, 0.0]
    bnm = BNM.BNMixture()
    bnm.add("b1", b1, w=1.0)
    ie = BNM.BNMixtureInference(bnm)
    ie.setEvidence({"B": 1})
    with self.assertRaises(gum.IncompatibleEvidence):
      ie.posterior("A")

  def testBNMixtureInference_evidenceNeedsTheProbabilityOfTheEvidence(self):
    bnm = BNM.BNMixture()
    bnm.add("b1", gum.fastBN("A->B"), w=1.0)
    ie = BNM.BNMixtureInference(bnm, engine=gum.VariableElimination)
    self.assertEqual(len(ie.posterior("A").tolist()), 2)  # no evidence: any engine
    ie.setEvidence({"B": 1})
    with self.assertRaises(gum.InvalidArgument):
      ie.posterior("A")

  def testBootstrapMixtureInference_posterior(self):
    bn0 = gum.fastBN("A->C<-B")
    bn1 = gum.BayesNet(bn0)
    bn1.addArc("A", "B")
    bn2 = gum.BayesNet(bn0)
    bn2.addArc("B", "A")
    bnb = BNM.BootstrapMixture("ref", bn0)
    bnb.add("s1", bn1, w=1.0)
    bnb.add("s2", bn2, w=1.0)
    ie = BNM.BootstrapMixtureInference(bnb)
    ie.makeInference()
    p = ie.posterior("A")
    self.assertAlmostEqual(sum(p.tolist()), 1.0, places=5)
    self.assertIn("A", p.names)

  def testBootstrapMixtureInference_posterior_isRefBNOnly(self):
    bn0 = gum.fastBN("A->C<-B")
    bn0.cpt("A").fillWith([0.3, 0.7])
    bn0.cpt("C")[{"A": 0, "B": 0}] = [0.9, 0.1]
    bn0.cpt("C")[{"A": 0, "B": 1}] = [0.2, 0.8]
    bn0.cpt("C")[{"A": 1, "B": 0}] = [0.4, 0.6]
    bn0.cpt("C")[{"A": 1, "B": 1}] = [0.7, 0.3]
    bn1 = gum.BayesNet(bn0)
    bn1.addArc("A", "B")
    bn1.cpt("B")[{"A": 0}] = [0.99, 0.01]
    bn1.cpt("B")[{"A": 1}] = [0.01, 0.99]
    bnb = BNM.BootstrapMixture("ref", bn0)
    bnb.add("s1", bn1, w=1.0)
    ie = BNM.BootstrapMixtureInference(bnb)
    ie.makeInference()
    p_mix = ie.posterior("A")
    p_ref = gum.getPosterior(bn0, target="A")
    for v, v_ref in zip(p_mix.tolist(), p_ref.tolist()):
      self.assertAlmostEqual(v, v_ref, places=5)

  def testBootstrapMixtureInference_withEvidence(self):
    bn0 = gum.fastBN("A->C<-B")
    bn0.cpt("A").fillWith([0.3, 0.7])
    bn0.cpt("C")[{"A": 0, "B": 0}] = [0.9, 0.1]
    bn0.cpt("C")[{"A": 0, "B": 1}] = [0.2, 0.8]
    bn0.cpt("C")[{"A": 1, "B": 0}] = [0.4, 0.6]
    bn0.cpt("C")[{"A": 1, "B": 1}] = [0.7, 0.3]
    bn1 = gum.BayesNet(bn0)
    bn1.addArc("A", "B")
    bnb = BNM.BootstrapMixture("ref", bn0)
    bnb.add("s1", bn1, w=1.0)
    ie = BNM.BootstrapMixtureInference(bnb)
    ie.setEvidence({"A": 0})
    ie.makeInference()
    p = ie.posterior("C")
    self.assertAlmostEqual(sum(p.tolist()), 1.0, places=5)
    # l'évidence doit modifier le posterior par rapport au prior
    ie2 = BNM.BootstrapMixtureInference(bnb)
    ie2.makeInference()
    p_prior = ie2.posterior("C")
    self.assertFalse(all(abs(a - b) < 1e-6 for a, b in zip(p.tolist(), p_prior.tolist())))

  def testBootstrapMixtureInference_quantiles(self):
    bn0 = gum.fastBN("A->C<-B")
    bn1 = gum.BayesNet(bn0)
    bn1.addArc("A", "B")
    bn2 = gum.BayesNet(bn0)
    bn2.addArc("B", "A")
    bnb = BNM.BootstrapMixture("ref", bn0)
    bnb.add("s1", bn1, w=1.0)
    bnb.add("s2", bn2, w=1.0)
    ie = BNM.BootstrapMixtureInference(bnb)
    ie.makeInference()
    q1, q2 = ie.quantiles("A")
    self.assertIn("A", q1.names)
    self.assertIn("A", q2.names)
    for v1, v2 in zip(q1.tolist(), q2.tolist()):
      self.assertLessEqual(v1, v2)

  def testBootstrapMixtureInference_quantiles_emptyRaises(self):
    bn0 = gum.fastBN("A->C<-B")
    bnb = BNM.BootstrapMixture("ref", bn0)
    ie = BNM.BootstrapMixtureInference(bnb)
    ie.makeInference()
    with self.assertRaises(gum.SizeError):
      ie.quantiles("A")

  def _priorMixture(self, priors):
    bn = gum.fastBN("A->B")
    bn.cpt("A").fillWith([0.5, 0.5])
    mix = BNM.BootstrapMixture("ref", bn)
    for i, p in enumerate(priors):
      other = gum.BayesNet(bn)
      other.cpt("A").fillWith([p, 1 - p])
      mix.add(f"bn{i}", other)
    return mix

  def testBootstrapMixtureInference_quantilesUseTheWeights(self):
    # 0.4 drawn twice: merged into one BN of weight 2, values [0.4, 0.5, 0.6] with weights [2, 1, 1]
    mix = self._priorMixture([0.4, 0.4, 0.5, 0.6])
    self.assertEqual(mix.size(), 3)
    ie = BNM.BootstrapMixtureInference(mix)
    ie.makeInference()
    low, high = ie.quantiles("A")
    # Akinshin (2023): n* = 16/6 = 8/3, h = (n* - 1) q + 1, mass on [(h-1)/n*, h/n*] of the cumulated weights
    # P(A=0): t = [0, 1/2, 3/4, 1]; q=0.2: [0, 0.125] -> 0.4; q=0.8: [0.5, 0.875] -> (2 * 0.5 + 0.6) / 3
    # P(A=1): t = [0, 1/4, 1/2, 1] for [0.4, 0.5, 0.6]; q=0.2: [0.125, 0.5] -> (0.4 + 2 * 0.5) / 3; q=0.8: -> 0.6
    for got, expected in zip(low.tolist(), [0.4, 1.4 / 3]):
      self.assertAlmostEqual(got, expected)
    for got, expected in zip(high.tolist(), [1.6 / 3, 0.6]):
      self.assertAlmostEqual(got, expected)

  def testBootstrapMixtureInference_quantilesOfEqualWeightsAreTheUsualOnes(self):
    mix = self._priorMixture([0.4, 0.45, 0.55, 0.6])
    ie = BNM.BootstrapMixtureInference(mix)
    ie.makeInference()
    low, high = ie.quantiles("A")
    # definition 7 of Hyndman and Fan, h = (4 - 1) q + 1
    self.assertAlmostEqual(low.tolist()[0], 0.43)
    self.assertAlmostEqual(high.tolist()[0], 0.57)

  def testBootstrapMixtureInference_quantilesIgnoreZeroWeights(self):
    mix = self._priorMixture([0.4, 0.5, 0.6, 0.9])
    mix.setWeight("bn3", 0)
    ie = BNM.BootstrapMixtureInference(mix)
    ie.makeInference()
    low, high = ie.quantiles("A")
    self.assertAlmostEqual(low.tolist()[0], 0.44)
    self.assertAlmostEqual(high.tolist()[0], 0.56)

  def testBootstrapMixtureInference_quantilesDoNotDependOnTheScaleOfTheWeights(self):
    mix = self._priorMixture([0.4, 0.4, 0.5, 0.6])
    ie = BNM.BootstrapMixtureInference(mix)
    ie.makeInference()
    low, high = ie.quantiles("A")
    mix.normalize()
    low_n, high_n = ie.quantiles("A")
    for a, b in zip(low.tolist() + high.tolist(), low_n.tolist() + high_n.tolist()):
      self.assertAlmostEqual(a, b)
    for name in mix.names():
      mix.setWeight(name, 0)
    with self.assertRaises(gum.InvalidArgument):
      ie.quantiles("A")

  def testBug4_stats_diracVarianceIsZero(self):
    from pyagrum.bnmixture import notebook as bnm_nb

    bn = gum.BayesNet()
    v = gum.RangeVariable("X", "", 0, 4)
    bn.add(v)
    bn.cpt("X").fillWith([0.0, 0.0, 0.0, 1.0, 0.0])
    mu, std = bnm_nb._stats(bn.cpt("X"))
    self.assertAlmostEqual(mu, 3.0)
    self.assertAlmostEqual(std, 0.0)

  def testBNMixtureInference_emptyMixtureRaises(self):
    bnm = BNM.BNMixture()
    ie = BNM.BNMixtureInference(bnm)
    ie.makeInference()
    with self.assertRaises(gum.InvalidArgument):
      ie.posterior("A")

  def testBNMixtureInference_nonNormalizedWeights(self):
    bn0 = gum.fastBN("A->C<-B")
    bn1 = gum.BayesNet(bn0)
    bn1.addArc("A", "B")
    bnm = BNM.BNMixture()
    bnm.add("bn0", bn0, w=3.0)
    bnm.add("bn1", bn1, w=7.0)
    ie = BNM.BNMixtureInference(bnm)
    ie.makeInference()
    p = ie.posterior("A")
    self.assertAlmostEqual(sum(p.tolist()), 1.0, places=6)


ts = unittest.TestSuite()
addTests(ts, TestMixtureInference)
