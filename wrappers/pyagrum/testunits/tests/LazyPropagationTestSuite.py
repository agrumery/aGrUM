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
import warnings

import pyagrum as gum

from .pyAgrumTestSuite import addTests, pyAgrumTestCase


class LazyPropagationTestCase(pyAgrumTestCase):
  def testEvidenceImpactWithNodeId(self):
    bn = gum.loadBN(self.agrumSrcDir("asia.bgum"), [], verbose=False)  # verbose=False : don't want to see the warnings

    ie = gum.LazyPropagation(bn)

    self.assertEqual(len(ie.BN().arcs()), 8)

    with self.assertRaises(gum.InvalidArgument):
      res = ie.evidenceImpact(0, [0, 1, 2])

    res = ie.evidenceImpact(0, [1, 2])

    self.assertEqual(res.nbrDim(), 2)  # 2 indep 0 given 1

    self.assertEqual(res.extract({"tuberculosis?": 0}), gum.getPosterior(bn, target=0, evs={1: 0}))
    self.assertEqual(res.extract({"tuberculosis?": 1}), gum.getPosterior(bn, target=0, evs={1: 1}))

  def testEvidenceImpactWithName(self):
    bn = gum.loadBN(self.agrumSrcDir("asia.bgum"), [], verbose=False)  # verbose=False : don't want to see the warnings

    ie = gum.LazyPropagation(bn)
    with self.assertRaises(gum.InvalidArgument):
      res = ie.evidenceImpact("visit_to_Asia?", ["visit_to_Asia?", "tuberculosis?", "tuberculos_or_cancer?"])

    with self.assertRaises(gum.NotFound):
      res = ie.evidenceImpact("visit_to_Asia?", ["toto", "tuberculosis?", "tuberculos_or_cancer?"])

    res = ie.evidenceImpact("visit_to_Asia?", ["tuberculosis?", "tuberculos_or_cancer?"])

    self.assertEqual(res.nbrDim(), 2)  # 2 indep 0 given 1

    self.assertEqual(
      res.extract({"tuberculosis?": 0}), gum.getPosterior(bn, target="visit_to_Asia?", evs={"tuberculosis?": 0})
    )
    self.assertEqual(
      res.extract({"tuberculosis?": 1}), gum.getPosterior(bn, target="visit_to_Asia?", evs={"tuberculosis?": 1})
    )

  def testEvidenceJointImpact(self):
    bn = gum.fastBN("A->B->C->D;A->E->D;F->B;C->H;")
    ie = gum.LazyPropagation(bn)

    res = ie.evidenceJointImpact(["D", "E"], ["A", "B", "C", "F"])

    joint = bn.cpt("A") * bn.cpt("B") * bn.cpt("C") * bn.cpt("D") * bn.cpt("E") * bn.cpt("F") * bn.cpt("H")
    pADCE = joint.sumIn(["A", "C", "D", "E"])
    pAC = pADCE.sumOut(["D", "E"])

    self.assertEqual(res, pADCE / pAC)

  def testJointMutualInformation(self):
    bn = gum.fastBN("A->B->C->D;A->E->D;F->B;C->H;")
    ie = gum.LazyPropagation(bn)
    ie.makeInference()

    with self.assertRaises(gum.InvalidArgument):
      ie.jointMutualInformation([0])
    jmi01 = -ie.jointPosterior({0, 1}).entropy() + ie.posterior(0).entropy() + ie.posterior(1).entropy()
    jmiAB = -ie.jointPosterior({"A", "B"}).entropy() + ie.posterior("A").entropy() + ie.posterior("B").entropy()

    ie = gum.LazyPropagation(bn)
    self.assertAlmostEqual(jmi01, ie.jointMutualInformation([0, 1]))
    self.assertAlmostEqual(jmiAB, ie.jointMutualInformation(["A", "B"]))

    ie = gum.LazyPropagation(bn)
    ie.addJointTarget({1, 4, 3})
    ie.addAllTargets()
    ie.makeInference()

    byHandJMI = 0
    byHandJMI -= ie.jointPosterior({1, 3, 4}).entropy()
    byHandJMI += (
      ie.jointPosterior({1, 4}).entropy() + ie.jointPosterior({1, 3}).entropy() + ie.jointPosterior({4, 3}).entropy()
    )
    byHandJMI -= ie.posterior(1).entropy() + ie.posterior(4).entropy() + ie.posterior(3).entropy()

    ie2 = gum.LazyPropagation(bn)
    JMI = ie2.jointMutualInformation({1, 3, 4})
    self.assertAlmostEqual(JMI, byHandJMI)

    ie = gum.LazyPropagation(bn)
    ie.addJointTarget({0, 1, 2, 3})
    ie.addAllTargets()
    ie.makeInference()

    byHandJMI = 0
    byHandJMI -= ie.jointPosterior({0, 1, 2, 3}).entropy()
    byHandJMI += (
      ie.jointPosterior({0, 1, 2}).entropy()
      + ie.jointPosterior({0, 1, 3}).entropy()
      + ie.jointPosterior({0, 2, 3}).entropy()
      + ie.jointPosterior({1, 2, 3}).entropy()
    )
    byHandJMI -= (
      ie.jointPosterior({0, 1}).entropy()
      + ie.jointPosterior({0, 2}).entropy()
      + ie.jointPosterior({0, 3}).entropy()
      + ie.jointPosterior({1, 2}).entropy()
      + ie.jointPosterior({1, 3}).entropy()
      + ie.jointPosterior({2, 3}).entropy()
    )
    byHandJMI += (
      ie.posterior(0).entropy() + ie.posterior(1).entropy() + ie.posterior(2).entropy() + ie.posterior(3).entropy()
    )

    ie2 = gum.LazyPropagation(bn)
    JMI = ie2.jointMutualInformation({0, 1, 2, 3})
    self.assertAlmostEqual(JMI, byHandJMI)

  def testInvalidEvidenceIsRefused(self):
    # the values of an evidence must be finite and non-negative, and not all null
    bn = gum.fastBN("A->B->C")
    nan, inf = float("nan"), float("inf")
    for engine in (gum.LazyPropagation, gum.ShaferShenoyInference, gum.VariableElimination, gum.GibbsSampling):
      for values in ([nan, 1], [inf, 0], [-0.5, 1.5], [0, 0]):
        with self.subTest(engine=engine.__name__, values=values):
          ie = engine(bn)
          with self.assertRaises(gum.InvalidArgument):
            ie.setEvidence({"A": values})
          self.assertFalse(ie.hasEvidence("A"))

  def testRelevantTensorsFinderTypeIsDeprecated(self):
    # deprecated after 3.4.0: the type is ignored, the d-separation analysis is always Bayes-Ball
    bn = gum.fastBN("A->B->C;D->E")
    for engine in (gum.LazyPropagation, gum.ShaferShenoyInference, gum.VariableElimination):
      reference = engine(bn)
      reference.addEvidence("B", 1)

      with self.assertWarns(DeprecationWarning):
        ie = engine(bn, 0, 0)  # finder type FIND_ALL (ignored), FIND_NO_BARREN_NODES
      with self.assertWarns(DeprecationWarning):
        ie.setRelevantTensorsFinderType(3)
      ie.addEvidence("B", 1)
      self.assertEqual(ie.posterior("C").tolist(), reference.posterior("C").tolist())

  def testBarrenNodesTypeIsNotTakenForAFinderType(self):
    # barren nodes type: 0 = FIND_NO_BARREN_NODES, 1 = FIND_BARREN_NODES
    bn = gum.fastBN("A->B->C;D->E")
    for engine in (gum.LazyPropagation, gum.ShaferShenoyInference):
      with warnings.catch_warnings():
        warnings.simplefilter("error")
        engine(bn, 1, False)
      with self.assertWarns(DeprecationWarning):
        engine(bn, 2, 1, True)  # old call

    for engine in (gum.LazyPropagation, gum.ShaferShenoyInference, gum.VariableElimination):
      # ambiguous: read as the barren nodes type, with a warning
      with self.assertWarnsRegex(DeprecationWarning, "read as the barren nodes type"):
        engine(bn, 0)
      with self.assertWarnsRegex(DeprecationWarning, "the type is ignored"):
        engine(bn, 3)  # only a finder type
      with warnings.catch_warnings():
        warnings.simplefilter("error")
        engine(bn).setFindBarrenNodesType(0)

  def testEvidenceLog2ProbabilityIsTheLog2OfEvidenceProbability(self):
    bn = gum.fastBN("A->B->C<-D;A->D", 3)
    probabilities = []
    for engine in (gum.LazyPropagation, gum.ShaferShenoyInference):
      ie = engine(bn)
      ie.setEvidence({"C": 1, "A": [0.2, 0.5, 1.0]})
      self.assertAlmostEqual(ie.evidenceLog2Probability(), math.log2(ie.evidenceProbability()), places=10)
      probabilities.append(ie.evidenceLog2Probability())
    self.assertAlmostEqual(probabilities[0], probabilities[1], places=10)

  def testEvidenceLog2ProbabilityBelowTheSmallestFloat(self):
    # A -> O0..O999, all the Oi observed to 0: P(e) = 0.9 * 0.3^1000 + 0.1 * 0.3003^1000, about 1e-523
    n = 1000
    bn = gum.fastBN("A;" + ";".join(f"A->O{i}" for i in range(n)))
    bn.cpt("A").fillWith([0.9, 0.1])
    for i in range(n):
      bn.cpt(f"O{i}")[{"A": 0}] = [0.3, 0.7]
      bn.cpt(f"O{i}")[{"A": 1}] = [0.3003, 0.6997]
    log2_terms = [math.log2(0.9) + n * math.log2(0.3), math.log2(0.1) + n * math.log2(0.3003)]
    top = max(log2_terms)
    expected = top + math.log2(sum(2.0 ** (t - top) for t in log2_terms))

    for engine in (gum.LazyPropagation, gum.ShaferShenoyInference):
      ie = engine(bn)
      ie.setEvidence({f"O{i}": 0 for i in range(n)})
      self.assertAlmostEqual(ie.evidenceLog2Probability() / expected, 1.0, places=12)
      self.assertEqual(ie.evidenceProbability(), 0.0)

  def testEvidenceLog2ProbabilityOfAnImpossibleEvidence(self):
    bn = gum.fastBN("A->B")
    bn.cpt("B")[{"A": 0}] = [1.0, 0.0]
    bn.cpt("B")[{"A": 1}] = [1.0, 0.0]
    for engine in (gum.LazyPropagation, gum.ShaferShenoyInference):
      ie = engine(bn)
      ie.setEvidence({"B": 1})
      self.assertEqual(ie.evidenceLog2Probability(), -math.inf)
      self.assertEqual(ie.evidenceProbability(), 0.0)
      with self.assertRaises(gum.IncompatibleEvidence):
        ie.posterior("A")


ts = unittest.TestSuite()
addTests(ts, LazyPropagationTestCase)
