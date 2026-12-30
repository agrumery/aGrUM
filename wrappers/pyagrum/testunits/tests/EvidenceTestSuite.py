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

import unittest

import pyagrum as gum

from .pyAgrumTestSuite import addTests, pyAgrumTestCase


class TestEvidence(pyAgrumTestCase):
  def testIsEvidence(self):
    bn = gum.fastBN("A[10]->B;C")
    p1 = gum.Tensor(bn.cpt("A"))

    self.assertTrue(bn.cpt("A").isEvidence())
    self.assertFalse(bn.cpt("B").isEvidence())

    p1.fillWith(0.0)
    self.assertFalse(p1.isEvidence())
    p1.fillWith(1.0)
    self.assertTrue(p1.isEvidence())

  def testCombine(self):
    bn = gum.fastBN("A[10]->B;C")
    p1 = gum.Tensor(bn.cpt("A"))
    p2 = gum.Tensor(bn.cpt("A"))
    p1.randomCPT()
    M1 = p1.max()
    M2 = p2.max()
    m1 = p1.min()
    m2 = p2.min()

    self.assertAlmostEqual(max(M1, M2), (p1 | p2).max(), delta=1e-10)
    self.assertAlmostEqual(min(m1, m2), (p1 & p2).min(), delta=1e-10)

    self.assertAlmostEqual(M1, 1.0 - (~p1).min(), delta=1e-10)
    self.assertAlmostEqual(m1, 1.0 - (~p1).max(), delta=1e-10)
    self.assertAlmostEqual(10.0 - 1.0, (~p1).sum(), delta=1e-10)

  def testLikelihood(self):
    bn = gum.fastBN("A[10];B[1,10];C{1.0:20.0:10};D{1:100:10};E[1.0:20.0:10];X{A1|A2|A3|A4|A5|A6|A7|A8|A9|A10}")
    for i in bn.nodes():
      self.assertEqual(bn.cpt(i).domainSize(), 10)

    vA, vB, vC, vD, vE = [bn.variable(i) for i in "ABCDE"]

    gpot = gum.Tensor
    self.assertEqual(gpot.evEq(vA, 4.0).tolist(), [0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 0.0])
    self.assertEqual(gpot.evEq(vB, 4.0).tolist(), [0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0])
    self.assertEqual(gpot.evEq(vC, 4.0).tolist(), [0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0])
    self.assertEqual(gpot.evEq(vD, 4.0).tolist(), [1.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0])
    self.assertEqual(gpot.evEq(vE, 4.0).tolist(), [0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0])

    self.assertEqual(gpot.evIn(vA, 4.0, 6.0).tolist(), [0.0, 0.0, 0.0, 0.0, 1.0, 1.0, 1.0, 0.0, 0.0, 0.0])
    self.assertEqual(
      (gpot.evEq(vA, 4.0) | gpot.evEq(vA, 6)).tolist(), [0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 1.0, 0.0, 0.0, 0.0]
    )
    self.assertEqual((~gpot.evIn(vA, 4.0, 6.0)).tolist(), [1.0, 1.0, 1.0, 1.0, 0.0, 0.0, 0.0, 1.0, 1.0, 1.0])

    self.assertEqual(gpot.evLt(vA, 4.0).tolist(), [1.0, 1.0, 1.0, 1.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0])
    self.assertEqual(gpot.evLt(vA, 0.0).tolist(), [1.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0])
    self.assertEqual(gpot.evGt(vA, 4.0).tolist(), [0.0, 0.0, 0.0, 0.0, 0.0, 1.0, 1.0, 1.0, 1.0, 1.0])
    self.assertEqual(gpot.evGt(vA, 8.0).tolist(), [0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 1.0])
    self.assertEqual(gpot.evLt(vC, 7.0).tolist(), [1.0, 1.0, 1.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0])
    self.assertEqual(gpot.evLt(vC, 1.0).tolist(), [1.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0])
    self.assertEqual(gpot.evGt(vC, 7.0).tolist(), [0.0, 0.0, 0.0, 0.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0])
    self.assertEqual(gpot.evGt(vC, 20.0).tolist(), [0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 1.0])

  def testEntropyOfAnObservedNode(self):
    bn = gum.fastBN("A->B->C")
    for engine in (gum.LazyPropagation, gum.ShaferShenoyInference, gum.VariableElimination, gum.GibbsSampling):
      ie = engine(bn)
      ie.setEvidence({"A": 1})
      self.assertEqual(str(ie.H("A")), "0.0")  # not -0.0

  def testEvidencePredicatesByIdAndByName(self):
    bn = gum.fastBN("A->B->C")
    mrf = gum.fastMRF("A--B;B--C")
    diag = gum.fastID("A->*D->$U;A->$U;B")
    for model, ie in (
      (bn, gum.LazyPropagation(bn)),
      (bn, gum.LoopyBeliefPropagation(bn)),  # sampling inferences accept only hard evidence
      (mrf, gum.ShaferShenoyMRFInference(mrf)),
      (diag, gum.ShaferShenoyLIMIDInference(diag)),
    ):
      with self.subTest(inference=type(ie).__name__):
        idA, idB = model.idFromName("A"), model.idFromName("B")
        self.assertFalse(ie.hasEvidence())
        ie.addEvidence("A", 0)
        self.assertTrue(ie.hasEvidence())
        ie.addEvidence("B", [0.3, 0.7])
        for node, hard, soft in ((idA, True, False), ("A", True, False), (idB, False, True), ("B", False, True)):
          self.assertTrue(ie.hasEvidence(node))
          self.assertEqual(ie.hasHardEvidence(node), hard)
          self.assertEqual(ie.hasSoftEvidence(node), soft)
        with self.assertRaises(gum.NotFound):
          ie.hasHardEvidence("Z")
        ie.eraseAllEvidence()
        self.assertFalse(ie.hasEvidence())

  def testEvidenceGivenByAListOfTensors(self):
    bn = gum.fastBN("A->B->C->D")
    mrf = gum.fastMRF("A--B--C--D")
    diag = gum.fastID("A->B->C->D->*E->$U<-A")
    engines = [
      (bn, lambda: gum.LazyPropagation(bn)),
      (bn, lambda: gum.VariableElimination(bn)),
      (bn, lambda: gum.LoopyBeliefPropagation(bn)),
      (mrf, lambda: gum.ShaferShenoyMRFInference(mrf)),
      (diag, lambda: gum.ShaferShenoyLIMIDInference(diag)),
    ]
    for model, engine in engines:

      def likelihood(name, values):
        return gum.Tensor().add(model.variable(model.idFromName(name))).fillWith(values)

      with self.subTest(engine=type(engine()).__name__):
        byTensors, byDict = engine(), engine()
        byTensors.setEvidence([likelihood("A", [0.2, 0.8]), likelihood("B", [0.5, 0.1])])
        byDict.setEvidence({"A": [0.2, 0.8], "B": [0.5, 0.1]})
        self._sameInference(model, byTensors, byDict, 2)

        # A is changed, B is kept, C is added
        byTensors.updateEvidence([likelihood("A", [0.9, 0.3]), likelihood("C", [0.4, 0.7])])
        byDict.updateEvidence({"A": [0.9, 0.3], "C": [0.4, 0.7]})
        self._sameInference(model, byTensors, byDict, 3)

        # the previous evidence is erased
        byTensors.setEvidence([likelihood("D", [0.3, 0.6])])
        byDict.setEvidence({"D": [0.3, 0.6]})
        self._sameInference(model, byTensors, byDict, 1)

        for method in (byTensors.setEvidence, byTensors.updateEvidence):
          with self.assertRaises(TypeError):
            method(("A", 0))

    # hard evidence in an approximate inference
    ie = gum.GibbsSampling(bn)
    ie.updateEvidence([gum.Tensor().add(bn.variable("A")).fillWith([0, 1])])
    self.assertEqual(ie.hardEvidenceNodes(), {bn.idFromName("A")})

  def testEvidenceOnAVariableOfAnotherModel(self):
    bn, other = gum.fastBN("A->B"), gum.fastBN("A->Z")
    ie = gum.LazyPropagation(bn)
    onA = gum.Tensor().add(other.variable("A")).fillWith([0.2, 0.8])
    onZ = gum.Tensor().add(other.variable("Z")).fillWith([0.2, 0.8])
    for method in (ie.addEvidence, ie.chgEvidence):
      with self.assertRaisesRegex(gum.NotFound, "another variable with the same name"):
        method(onA)
      with self.assertRaisesRegex(gum.NotFound, "no variable 'Z' in this model"):
        method(onZ)
      with self.assertRaisesRegex(gum.NotFound, "no variable 'Z' in this model"):
        method("Z", 0)
    self.assertEqual(ie.nbrEvidence(), 0)

  def _sameInference(self, model, ie1, ie2, nbrEvidence):
    self.assertEqual(ie1.nbrEvidence(), nbrEvidence)
    self.assertEqual(ie2.nbrEvidence(), nbrEvidence)
    ie1.makeInference()
    ie2.makeInference()
    for name in "ABCD":
      node = model.idFromName(name)
      self.assertListsAlmostEqual(ie1.posterior(node).tolist(), ie2.posterior(node).tolist(), places=10)

  def testEvsArgument(self):
    # setEvidence/updateEvidence take evs; the former keyword evidces is deprecated after 3.5.1
    bn = gum.fastBN("A->B")
    engines = [
      gum.LazyPropagation(bn),
      gum.GibbsSampling(bn),
      gum.ShaferShenoyMRFInference(gum.MarkovRandomField.fromBN(bn)),
      gum.ShaferShenoyLIMIDInference(gum.fastID("B<-A->*D->$U<-A")),
    ]
    cn = gum.CredalNet(bn, bn)
    credalEngines = [gum.CNMonteCarloSampling(cn), gum.CNLoopyPropagation(cn)]
    methods = [method for ie in engines for method in (ie.setEvidence, ie.updateEvidence)]
    methods += [ie.setEvidence for ie in credalEngines]
    for method in methods:
      ie = method.__self__
      with self.subTest(engine=type(ie).__name__, method=method.__name__):
        ie.eraseAllEvidence()
        method(evs={"A": 1})
        self.assertTrue(ie.hasEvidence("A"))

        ie.eraseAllEvidence()
        with self.assertWarns(DeprecationWarning) as cm:
          method(evidces={"A": 1})
        self.assertTrue(ie.hasEvidence("A"))
        self.assertEqual(cm.filename, __file__)  # the warning designates the call of the user

        # both given: evidces is ignored
        ie.eraseAllEvidence()
        with self.assertWarns(DeprecationWarning):
          method(evs={"A": 1}, evidces={"B": 0})
        self.assertTrue(ie.hasEvidence("A"))
        self.assertFalse(ie.hasEvidence("B"))

    # updateEvidence of the credal engines never had the keyword evidces
    for ie in credalEngines:
      with self.subTest(engine=type(ie).__name__, method="updateEvidence"):
        ie.eraseAllEvidence()
        ie.updateEvidence(evs={"A": 1})
        self.assertTrue(ie.hasEvidence("A"))
        with self.assertRaises(TypeError):
          ie.updateEvidence(evidces={"A": 1})


ts = unittest.TestSuite()
addTests(ts, TestEvidence)
