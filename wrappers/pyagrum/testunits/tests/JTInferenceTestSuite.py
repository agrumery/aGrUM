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


class JTInferenceTestCase(pyAgrumTestCase):
  def _getInference(self, bn):
    raise (NotImplementedError("This class is a generic class for JT Inference"))

  def setUp(self):
    self.bn = gum.BayesNet()

    self.c, self.r = [self.bn.add(gum.RangeVariable(name, name, 2)) for name in ["c", "r"]]

    self.s, self.w = [
      self.bn.add(gum.LabelizedVariable(name, name, []).addLabel("no").addLabel("yes")) for name in ["s", "w"]
    ]

    for link in [(self.c, self.s), (self.c, self.r), (self.s, self.w), (self.r, self.w)]:
      self.bn.addArc(*link)

    self.bn.cpt(self.c)[:] = [0.5, 0.5]
    self.bn.cpt(self.s)[:] = [[0.5, 0.5], [0.9, 0.1]]
    self.bn.cpt(self.r)[:] = [[0.8, 0.2], [0.2, 0.8]]
    self.bn.cpt(self.w)[0, 0, :] = [1, 0]
    self.bn.cpt(self.w)[0, 1, :] = [0.1, 0.9]
    self.bn.cpt(self.w)[1, 0, :] = [0.1, 0.9]
    self.bn.cpt(self.w)[1, 1, :] = [0.01, 0.99]

    self.bni = gum.BayesNet()
    self.ci, self.si = [self.bni.add(gum.RangeVariable(name, name, 2)) for name in ["ci", "si"]]
    self.ri = self.bni.add(gum.RangeVariable("ri", "", 5, 6))

    vwi = gum.DiscretizedVariable("wi", "")
    vwi.addTick(0.2).addTick(0.4).addTick(0.6)
    self.wi = self.bni.add(vwi)

    for link in [(self.ci, self.si), (self.ci, self.ri), (self.si, self.wi), (self.ri, self.wi)]:
      self.bni.addArc(*link)

    self.bni.cpt(self.ci)[:] = [0.5, 0.5]
    self.bni.cpt(self.si)[:] = [[0.5, 0.5], [0.9, 0.1]]
    self.bni.cpt(self.ri)[:] = [[0.8, 0.2], [0.2, 0.8]]
    self.bni.cpt(self.wi)[0, 0, :] = [1, 0]
    self.bni.cpt(self.wi)[0, 1, :] = [0.1, 0.9]
    self.bni.cpt(self.wi)[1, 0, :] = [0.1, 0.9]
    self.bni.cpt(self.wi)[1, 1, :] = [0.01, 0.99]

    self.bn2 = gum.BayesNet()

    self.s2, self.r2, self.w2 = [self.bn2.add(gum.RangeVariable(name, name, 2)) for name in ["s2", "r2", "w2"]]

    for link in [(self.r2, self.s2), (self.s2, self.w2), (self.r2, self.w2)]:
      self.bn2.addArc(*link)

    self.bn2.cpt(self.s2)[:] = [[0.6, 0.4], [0.99, 0.01]]
    self.bn2.cpt(self.r2)[:] = [0.8, 0.2]
    self.bn2.cpt(self.w2)[0, 0, :] = [1, 0]
    self.bn2.cpt(self.w2)[0, 1, :] = [0.1, 0.9]
    self.bn2.cpt(self.w2)[1, 0, :] = [0.2, 0.8]
    self.bn2.cpt(self.w2)[1, 1, :] = [0.01, 0.99]

  def testSimpleInference(self):
    ie = self._getInference(self.bn)
    ie.makeInference()

    ie = self._getInference(self.bn)
    ie.setEvidence({self.s: [0, 1], self.w: (1, 0)})
    ie.makeInference()
    result = ie.posterior(self.r)

    self.assertListsAlmostEqual(result.tolist(), [0.95890411, 0.04109589])

  def testDictOfLabels(self):
    ie = self._getInference(self.bn)
    ie.setEvidence({"s": 0, "w": 1})
    ie.makeInference()
    result = ie.posterior(self.r)

    ie2 = self._getInference(self.bn)
    ie2.setEvidence({"s": "no", "w": "yes"})
    ie2.makeInference()
    result2 = ie2.posterior(self.r)

    self.assertListsAlmostEqual(result.tolist(), result2.tolist())

  def testDictOfLabelsWithId(self):
    ie = self._getInference(self.bn)
    ie.setEvidence({self.s: 0, self.w: 1})
    ie.makeInference()
    result = ie.posterior(self.r)

    ie2 = self._getInference(self.bn)
    ie2.setEvidence({self.s: "no", self.w: "yes"})
    ie2.makeInference()
    result2 = ie2.posterior(self.r)

    self.assertListsAlmostEqual(result.tolist(), result2.tolist())

  def testWithDifferentVariables(self):
    ie = self._getInference(self.bn)
    ie.setEvidence({"r": [0, 1], "w": (1, 0)})
    ie.makeInference()
    result = ie.posterior(self.s).tolist()
    ie = self._getInference(self.bni)
    ie.setEvidence({"ri": [0, 1], "wi": (1, 0)})
    ie.makeInference()
    result2 = ie.posterior(self.si).tolist()
    self.assertListsAlmostEqual(result, result2)

    ie = self._getInference(self.bn)
    ie.setEvidence({"r": 1, "w": 0})
    ie.makeInference()
    result = ie.posterior(self.s).tolist()
    self.assertListsAlmostEqual(result, result2)

    ie = self._getInference(self.bni)
    ie.setEvidence({"ri": "6", "wi": "0.33"})
    ie.makeInference()
    result = ie.posterior(self.si).tolist()
    self.assertListsAlmostEqual(result, result2)

  def testWithDifferentVariablesWithId(self):
    ie = self._getInference(self.bn)
    ie.setEvidence({self.r: [0, 1], self.w: (1, 0)})
    ie.makeInference()
    result = ie.posterior(self.s).tolist()
    ie = self._getInference(self.bni)
    ie.setEvidence({self.ri: [0, 1], self.wi: (1, 0)})
    ie.makeInference()
    result2 = ie.posterior(self.si).tolist()
    self.assertListsAlmostEqual(result, result2)

    ie = self._getInference(self.bn)
    ie.setEvidence({self.r: 1, self.w: 0})
    ie.makeInference()
    result = ie.posterior(self.s).tolist()
    self.assertListsAlmostEqual(result, result2)

    ie = self._getInference(self.bni)
    ie.setEvidence({self.ri: "6", self.wi: "0.33"})
    ie.makeInference()
    result2 = ie.posterior(self.si).tolist()
    self.assertListsAlmostEqual(result, result2)

  def testOpenBayesSiteExamples(self):
    ie = self._getInference(self.bn)
    ie.makeInference()
    result = ie.posterior(self.w)
    self.assertListsAlmostEqual(result.tolist(), [0.3529, 0.6471], places=4)

    ie = self._getInference(self.bn)
    ie.setEvidence({"s": 1, "c": 0})
    ie.makeInference()
    result = ie.posterior(self.w)
    self.assertListsAlmostEqual(result.tolist(), [0.082, 0.918], places=4)

  def testWikipediaExample(self):
    ie = self._getInference(self.bn2)
    ie.setEvidence({"w2": 1})
    ie.makeInference()
    result = ie.posterior(self.r2)
    expected = [1 - 0.3577, 0.3577]
    self.assertListsAlmostEqual(result.tolist(), expected, places=4)

  def testEvidenceNodes(self):
    ie = self._getInference(self.bn)
    self.assertEqual(ie.hardEvidenceNodes(), set())
    self.assertEqual(ie.softEvidenceNodes(), set())

    ie.addEvidence(self.s, 1)  # hard evidence
    ie.addEvidence(self.w, [0.2, 0.8])  # soft evidence
    self.assertEqual(ie.hardEvidenceNodes(), {self.s})
    self.assertEqual(ie.softEvidenceNodes(), {self.w})

    ie.eraseEvidence(self.s)
    self.assertEqual(ie.hardEvidenceNodes(), set())
    self.assertEqual(ie.softEvidenceNodes(), {self.w})

  def testTargets(self):
    ie = self._getInference(self.bn)
    # by default all nodes are targets
    self.assertEqual(ie.targets(), {self.c, self.r, self.s, self.w})

    ie.eraseAllTargets()
    ie.addTarget(self.r)
    self.assertEqual(ie.targets(), {self.r})

  def testEraseAllTargetsErasesTheJointTargets(self):
    ie = self._getInference(self.bn)
    ie.addJointTarget({self.c, self.r})
    ie.addTarget(self.s)
    ie.eraseAllTargets()
    self.assertEqual(ie.targets(), set())
    self.assertEqual(ie.jointTargets(), [])
    self.assertEqual(ie.nbrJointTargets(), 0)

  def testSetTargetsAcceptsAnyIterableOfIdsOrNames(self):
    ie = self._getInference(self.bn)
    for targets in ({self.c, "r"}, [self.c, "r"], (self.c, "r")):
      ie.setTargets(targets)
      self.assertEqual(ie.targets(), {self.c, self.r})
    with self.assertRaises(TypeError):
      ie.setTargets("r")

  def testRefusedSetTargetsKeepsTheTargets(self):
    # every target is checked before the former ones are erased
    ie = self._getInference(self.bn)
    ie.setTargets({self.c})
    with self.assertRaises(gum.NotFound):
      ie.setTargets(["r", "unknown"])
    with self.assertRaises(gum.UndefinedElement):
      ie.setTargets(["r", 99])
    self.assertEqual(ie.targets(), {self.c})

  def testMaxMemoryInMegabytes(self):
    # the limit is checked only when the cliques contain more than 10^6 values in all:
    # X(i-2) -> Xi <- X(i-1) with 10 values, cliques of 10^3 values (VariableElimination keeps only a part of them
    # for a query: 2200 nodes)
    n = 2200
    bn = gum.BayesNet()
    for i in range(n):
      bn.add(gum.RangeVariable(f"X{i}", "", 0, 9))
    for i in range(1, n):
      bn.addArc(i - 1, i)
      if i >= 2:
        bn.addArc(i - 2, i)
    bn.generateCPTs()
    evidence = {f"X{i}": 1 for i in range(0, n, 50)}

    ie = self._getInference(bn)
    self.assertEqual(ie.maxMemory(), 0.0)
    ie.setMaxMemory(0.001)  # a float, in megabytes
    self.assertEqual(ie.maxMemory(), 0.001)
    ie.setEvidence(evidence)
    with self.assertRaises(MemoryError):
      ie.makeInference()
      ie.posterior("X1")

    ie = self._getInference(bn)
    ie.setMaxMemory(64)
    ie.setEvidence(evidence)
    ie.makeInference()
    self.assertAlmostEqual(ie.posterior("X1").sum(), 1.0)

  def testNumberOfThreads(self):
    mrf = gum.fastMRF("A--B--C")
    for ie in (self._getInference(gum.fastBN("A->B->C")), gum.ShaferShenoyMRFInference(mrf)):
      with self.subTest(engine=type(ie).__name__):
        ie.setNumberOfThreads(3)
        self.assertEqual(ie.getNumberOfThreads(), 3)
        with self.assertRaises(OverflowError):
          ie.setNumberOfThreads(-1)
        self.assertEqual(ie.getNumberOfThreads(), 3)
        ie.setNumberOfThreads(0)
        self.assertFalse(ie.isGumNumberOfThreadsOverriden())
        self.assertEqual(ie.getNumberOfThreads(), gum.getNumberOfThreads())


class LazyPropagationTestCase(JTInferenceTestCase):
  def _getInference(self, bn):
    return gum.LazyPropagation(bn)


class ShaferShenoyTestCase(JTInferenceTestCase):
  def _getInference(self, bn):
    return gum.ShaferShenoyInference(bn)


class VariableEliminationTestCase(JTInferenceTestCase):
  def _getInference(self, bn):
    return gum.VariableElimination(bn)


ts = unittest.TestSuite()
addTests(ts, LazyPropagationTestCase)
addTests(ts, ShaferShenoyTestCase)
addTests(ts, VariableEliminationTestCase)
