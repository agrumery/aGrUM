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
import os
import tempfile
import unittest
import warnings

import numpy

import pyagrum.credal_net as gum

from .pyAgrumTestSuite import addTests, pyAgrumTestCase


class CredalNetTestCase(pyAgrumTestCase):
  def _manualCredalNet(self):
    cn = gum.CredalNet()
    a = cn.addVariable("A", 2)
    b = cn.addVariable("B", 2)
    cn.addArc(a, b)
    cn.setAllVertices(a, [[[0.2, 0.8], [0.6, 0.4]]])
    cn.setAllVertices(b, [[[0.1, 0.9]], [[0.3, 0.7], [0.5, 0.5]]])
    return cn, a, b

  def testSetAllVerticesAndSrcCredalSets(self):
    cn, a, b = self._manualCredalNet()
    src = cn.srcCredalSets()
    self.assertIsInstance(src, dict)
    self.assertEqual(set(src.keys()), {a, b})
    self.assertEqual(src[a], [[[0.2, 0.8], [0.6, 0.4]]])
    self.assertEqual(src[b], [[[0.1, 0.9]], [[0.3, 0.7], [0.5, 0.5]]])

  def testSetVertices(self):
    cn = gum.CredalNet()
    a = cn.addVariable("A", 2)
    b = cn.addVariable("B", 2)
    cn.addArc(a, b)
    # by index of the instantiation of the parents
    cn.setVertices(b, 1, [[0.3, 0.7], (0.5, 0.5)])
    # by instantiation (only the parents matter)
    inst = gum.Instantiation(cn.srcBN().cpt(b))
    inst.chgVal("A", 0)
    cn.setVertices(b, inst, ((0.1, 0.9),))
    self.assertEqual(cn.srcCredalSets()[b], [[[0.1, 0.9]], [[0.3, 0.7], [0.5, 0.5]]])

  def testSetVerticesInvalidArguments(self):
    cn = gum.CredalNet()
    a = cn.addVariable("A", 2)
    for bad in ([0.5, 0.5], [["x", "y"]], "ab"):
      with self.subTest(bad=bad), self.assertRaises(TypeError):
        cn.setVertices(a, 0, bad)
    with self.assertRaises(gum.SizeError):
      cn.setVertices(a, 0, [[0.2, 0.3, 0.5]])
    cn.setVertices(a, 0, [[0.5, 0.5]])
    cn.setVertices(a, 0, [[0.2, 0.8]])  # replaces the credal set
    self.assertEqual(cn.srcCredalSets()[a][0], [[0.2, 0.8]])
    self.assertEqual(cn.minBN().cpt(a).tolist(), [0.2, 0.8])

  def testSetAllVerticesAcceptsTuples(self):
    cn = gum.CredalNet()
    a = cn.addVariable("A", 2)
    cn.setAllVertices(a, (((0.25, 0.75),),))
    self.assertEqual(cn.srcCredalSets()[a], [[[0.25, 0.75]]])

  def testSetAllVerticesInvalidArguments(self):
    for bad in ("abc", 3, [[["x", "y"]]]):
      cn = gum.CredalNet()
      a = cn.addVariable("A", 2)
      with self.assertRaises(TypeError):
        cn.setAllVertices(a, bad)

    cn = gum.CredalNet()
    a = cn.addVariable("A", 2)
    with self.assertRaises(gum.CPTError):
      cn.setAllVertices(a, [[[0.5, 0.6]]])
    with self.assertRaises(gum.SizeError):
      cn.setAllVertices(a, [[[0.2, 0.3, 0.5]]])

  def testCredalSetsFromBNs(self):
    bn = gum.fastBN("A->B")
    cn = gum.CredalNet(bn, bn)
    a, b = bn.idFromName("A"), bn.idFromName("B")
    cur = cn.srcCredalSets()
    self.assertEqual(set(cur.keys()), {a, b})
    # bnmin == bnmax: each credal set is the single vertex given by the CPT
    for v, p in zip(cur[a][0][0], bn.cpt(a).tolist()):
      self.assertAlmostEqual(v, p)
    for parent_state in range(2):
      self.assertEqual(len(cur[b][parent_state]), 1)
      for v, p in zip(cur[b][parent_state][0], bn.cpt(b)[{"A": parent_state}].tolist()):
        self.assertAlmostEqual(v, p)

  def testBinaryCPTMinMax(self):
    bn = gum.fastBN("A->B")
    cn = gum.CredalNet(bn, bn)
    with warnings.catch_warnings():  # computeBinaryCPTMinMax, get_binaryCPT_min/max are deprecated after 3.5.1
      warnings.simplefilter("ignore", DeprecationWarning)
      cn.computeBinaryCPTMinMax()
      pmin, pmax = cn.get_binaryCPT_min(), cn.get_binaryCPT_max()
    self.assertEqual([len(x) for x in pmin], [1, 2])
    a, b = bn.idFromName("A"), bn.idFromName("B")
    # bnmin == bnmax: lower and upper probabilities of the "true" modality are the CPT values
    self.assertAlmostEqual(pmin[a][0], bn.cpt(a)[1])
    self.assertAlmostEqual(pmax[a][0], bn.cpt(a)[1])
    for parent_state in range(2):
      self.assertAlmostEqual(pmin[b][parent_state], bn.cpt(b)[{"A": parent_state, "B": 1}])
      self.assertAlmostEqual(pmax[b][parent_state], bn.cpt(b)[{"A": parent_state, "B": 1}])

  def testLoopyPropagationRaisesOnImpossibleEvidence(self):
    bn = gum.fastBN("A->B->C")
    bn.cpt("B")[:] = [[1.0, 0.0], [1.0, 0.0]]  # B never takes the value 1
    cn = gum.CredalNet(bn, gum.BayesNet(bn))
    ie = gum.CNLoopyPropagation(cn)
    ie.addEvidence("B", 1)
    with self.assertRaises(gum.IncompatibleEvidence):
      ie.makeInference()

  def testGL2UBinarizesTheCredalNet(self):
    # GL2U works on binarizedCN(): the same bounds as a loopy propagation on it for the binary variables; the credal
    # net given is not changed
    bn = gum.fastBN("A[3]->B->C")
    cn = gum.CredalNet.fromBNWithMargin(bn, 0.05)
    ie = gum.CNGL2U(cn)
    binarized = ie.binarizedCN()
    self.assertEqual(ie.controlledCN().names(), {"A", "B", "C", "A-c", "B-c", "C-c"})
    controls = {"A-c-b0", "A-c-b1", "A-c-b2", "B-c-b0", "B-c-b1", "B-c-b2", "C-c-b0", "C-c-b1"}
    self.assertEqual(binarized.names(), {"A-b0", "A-b1", "B", "C"} | controls)
    expected = gum.CNLoopyPropagation(binarized)
    for engine in (ie, expected):
      engine.addEvidence("C", 1)
      engine.makeInference()
    self.assertEqual(cn.size(), 3)
    self.assertEqual(ie.credalNet().names(), {"A", "B", "C"})
    for name in ("B", "C"):
      with self.subTest(name=name):
        self.assertEqual(ie.posteriorMin(name).tolist(), expected.posteriorMin(name).tolist())
        self.assertEqual(ie.posteriorMax(name).tolist(), expected.posteriorMax(name).tolist())
    for bit in range(2):
      with self.subTest(bit=bit):
        lo, hi = ie.bitPosterior("A", bit)
        self.assertEqual(lo.tolist(), expected.posteriorMin(f"A-b{bit}").tolist())
        self.assertEqual(hi.tolist(), expected.posteriorMax(f"A-b{bit}").tolist())

  def testMonteCarloSamplingKeepsTheUserCriteria(self):
    bn = gum.fastBN("A->B")
    bnmin, bnmax = gum.BayesNet(bn), gum.BayesNet(bn)
    bnmin.cpt("A").fillWith([0.2, 0.6])
    bnmax.cpt("A").fillWith([0.4, 0.8])
    bnmin.cpt("B")[:] = [[0.1, 0.7], [0.5, 0.3]]
    bnmax.cpt("B")[:] = [[0.3, 0.9], [0.7, 0.5]]
    cn = gum.CredalNet(bnmin, bnmax)
    ie = gum.CNMonteCarloSampling(cn)
    floor = ie.epsilon()
    self.assertTrue(ie.isEnabledEpsilon())
    self.assertFalse(ie.isEnabledMinEpsilonRate())
    self.assertFalse(ie.isEnabledMaxIter())
    # below the floor, the result would depend on the number of threads
    with self.assertRaises(gum.OutOfBounds):
      ie.setEpsilon(floor / 2)
    self.assertEqual(ie.epsilon(), floor)

    # only maxIter stops the inference
    ie.disableEpsilon()
    ie.setMaxIter(3000)
    ie.setMaxTime(60)
    ie.makeInference()
    self.assertEqual(ie.nbrIterations(), 3000)
    self.assertFalse(ie.isEnabledEpsilon())
    self.assertTrue(ie.isEnabledMaxIter())

  def testSetIntervalsByName(self):
    bn = gum.fastBN("A->B")
    byId, byName = gum.CredalNet(bn, bn), gum.CredalNet(bn, bn)
    a, b = bn.idFromName("A"), bn.idFromName("B")
    byId.setAllIntervals(a, [0.1, 0.6], [0.4, 0.9])
    byId.setInterval(b, 0, [0.2, 0.7], [0.3, 0.8])
    byName.setAllIntervals("A", [0.1, 0.6], [0.4, 0.9])
    byName.setInterval("B", 0, [0.2, 0.7], [0.3, 0.8])
    self.assertEqual(byName.srcCredalSets(), byId.srcCredalSets())
    self.assertEqual(self._sortedVertices(byName.srcCredalSets()[a][0]), [[0.1, 0.9], [0.4, 0.6]])
    self.assertEqual(self._sortedVertices(byName.srcCredalSets()[b][0]), [[0.2, 0.8], [0.3, 0.7]])
    with self.assertRaises(gum.NotFound):
      byName.setAllIntervals("Z", [0.1, 0.6], [0.4, 0.9])

  def _expectationEngines(self):
    # A (integer {0, 10}) -> my_var (range [0, 1]), L (labelized); P(A=10) in [0.6, 0.8]; the name my_var checks that
    # '_' does not cut the name of a static variable
    bn = gum.fastBN("A{0|10}->my_var;L{a|b}")
    bnmin, bnmax = gum.BayesNet(bn), gum.BayesNet(bn)
    bnmin.cpt("A").fillWith([0.2, 0.6])
    bnmax.cpt("A").fillWith([0.4, 0.8])
    bnmin.cpt("my_var")[:] = [[0.1, 0.7], [0.5, 0.3]]
    bnmax.cpt("my_var")[:] = [[0.3, 0.9], [0.7, 0.5]]
    bnmin.cpt("L").fillWith([0.4, 0.4])
    bnmax.cpt("L").fillWith([0.6, 0.6])
    cn = gum.CredalNet(bnmin, bnmax)
    return cn, [gum.CNMonteCarloSampling(cn), gum.CNLoopyPropagation(cn)]

  def testExpectations(self):
    cn, engines = self._expectationEngines()
    for ie in engines:
      with self.subTest(engine=type(ie).__name__):
        ie.makeInference()
        self.assertAlmostEqual(ie.expectationMin("A"), 10 * ie.posteriorMin("A")[1], places=6)
        self.assertAlmostEqual(ie.expectationMax("A"), 10 * ie.posteriorMax("A")[1], places=6)
        self.assertAlmostEqual(ie.expectationMin("my_var"), ie.posteriorMin("my_var")[1], places=6)
        self.assertAlmostEqual(ie.expectationMax("my_var"), ie.posteriorMax("my_var")[1], places=6)
        idA = cn.srcBN().idFromName("A")
        self.assertEqual(ie.expectationMin(idA), ie.expectationMin("A"))
        self.assertEqual(ie.expectationMax(idA), ie.expectationMax("A"))
        with self.assertRaises(gum.ArgumentError):  # a labelized variable has no expectation
          ie.expectationMin("L")
        with self.assertRaises(gum.ArgumentError):
          ie.expectationMax("L")

  def testInsertModalsFileIsDeprecated(self):
    _, engines = self._expectationEngines()
    for ie in engines:
      with self.subTest(engine=type(ie).__name__), tempfile.TemporaryDirectory() as tmp:
        good, bad = os.path.join(tmp, "good.modal"), os.path.join(tmp, "bad.modal")
        with open(good, "w", encoding="utf-8") as f:
          f.write("L 1 3\n")  # values of the states of the labelized L
        with open(bad, "w", encoding="utf-8") as f:
          f.write("Z 1 3\n")
        with self.assertWarnsRegex(DeprecationWarning, "deprecated after 3.5.1") as w:
          ie.insertModalsFile(good)
        self.assertEqual(w.filename, __file__)
        with self.assertWarns(DeprecationWarning), self.assertRaises(gum.NotFound):
          ie.insertModalsFile(bad)
        ie.makeInference()
        self.assertAlmostEqual(ie.expectationMin("L"), 1 + 2 * ie.posteriorMin("L")[1], places=6)
        self.assertAlmostEqual(ie.expectationMax("L"), 1 + 2 * ie.posteriorMax("L")[1], places=6)

  def testResultsOutOfDate(self):
    cn, engines = self._expectationEngines()
    for ie in engines:
      with self.subTest(engine=type(ie).__name__):
        for read in (ie.posteriorMin, ie.posteriorMax, ie.expectationMin, ie.expectationMax):
          with self.assertRaises(gum.OperationNotAllowed):
            read("A")
        ie.makeInference()
        ie.posteriorMin("A")
        ie.addEvidence("my_var", 0)
        with self.assertRaises(gum.OperationNotAllowed):
          ie.posteriorMin("A")
        ie.makeInference()
        ie.posteriorMin("A")

  def testInferenceAfterAChangeOfTheEvidence(self):
    # the second inference gives the results of a new engine with the same evidence (the bounds without evidence
    # were kept by CNMonteCarloSampling, the inference was not done again by CNLoopyPropagation)
    self.enterContext(gum.RandomGeneratorGuard())  # the seed of the run is given back at the end
    cn, engines = self._expectationEngines()
    _, fresh_engines = self._expectationEngines()
    for again, fresh in zip(engines, fresh_engines):
      with self.subTest(engine=type(again).__name__):
        again.makeInference()
        again.addEvidence("my_var", 0)
        gum.initRandom(42)
        again.makeInference()
        fresh.addEvidence("my_var", 0)
        gum.initRandom(42)
        fresh.makeInference()
        for name in ("A", "L"):
          for a, f in zip(again.posteriorMin(name).tolist(), fresh.posteriorMin(name).tolist()):
            self.assertAlmostEqual(a, f, places=9)
          for a, f in zip(again.posteriorMax(name).tolist(), fresh.posteriorMax(name).tolist()):
            self.assertAlmostEqual(a, f, places=9)

  def testNumberOfThreads(self):
    cn, engines = self._expectationEngines()
    for ie in engines:
      with self.subTest(engine=type(ie).__name__):
        self.assertFalse(ie.isGumNumberOfThreadsOverriden())
        ie.setNumberOfThreads(2)
        self.assertEqual(ie.getNumberOfThreads(), 2)
        self.assertTrue(ie.isGumNumberOfThreadsOverriden())
        ie.makeInference()
        for name in ("A", "my_var", "L"):
          for low, high in zip(ie.posteriorMin(name).tolist(), ie.posteriorMax(name).tolist()):
            self.assertLessEqual(low, high + 1e-9)
        ie.setNumberOfThreads(1)
        self.assertEqual(ie.getNumberOfThreads(), 1)
        ie.setNumberOfThreads(0)
        self.assertFalse(ie.isGumNumberOfThreadsOverriden())
        with self.assertRaises(OverflowError):
          ie.setNumberOfThreads(-1)
        self.assertFalse(ie.isGumNumberOfThreadsOverriden())

  def testPosteriorVerticesDoNotDependOnThreads(self):
    cn = gum.credalNetFromBN(gum.fastBN("A[3]->C[3]<-B[3]"), contamination=0.1)
    expected = None
    with gum.RandomGeneratorGuard():
      for nbThreads in (1, 1, 1, 4, 8):
        with self.subTest(nbThreads=nbThreads):
          ie = gum.CNMonteCarloSampling(cn)
          ie.setNumberOfThreads(nbThreads)
          ie.disableMaxTime()
          ie.setMaxIter(200)
          ie.storeVertices(True)
          gum.initRandom(20)
          ie.makeInference()
          vertices = [v.tolist() for v in ie.posteriorVertices("C")]
          if expected is None:
            expected = vertices
          self.assertEqual(len(vertices), len(expected))
          for v in vertices:  # the order may change
            self.assertLess(min(max(abs(p - q) for p, q in zip(v, w)) for w in expected), 2e-6)

  def testPosteriorVerticesWithManyStates(self):
    # lrs ended Python (exit) from 4 states
    for structure in ("A[4]->C[4]", "A[5]->C[5]<-B[5]"):
      with self.subTest(structure=structure):
        cn = gum.credalNetFromBN(gum.fastBN(structure), contamination=0.1)
        ie = gum.CNMonteCarloSampling(cn)
        ie.setMaxIter(200)
        ie.storeVertices(True)
        ie.makeInference()
        vertices = [v.tolist() for v in ie.posteriorVertices("C")]
        for i, (low, high) in enumerate(zip(ie.posteriorMin("C").tolist(), ie.posteriorMax("C").tolist())):
          self.assertAlmostEqual(min(v[i] for v in vertices), low, places=5)
          self.assertAlmostEqual(max(v[i] for v in vertices), high, places=5)

  def testPosteriorVertices(self):
    cn, engines = self._expectationEngines()
    idA = cn.srcBN().idFromName("A")
    for ie in engines:
      with self.subTest(engine=type(ie).__name__):
        self.assertFalse(ie.storeVertices())
        with self.assertRaises(gum.OperationNotAllowed):
          ie.posteriorVertices("A")
        ie.storeVertices(True)
        self.assertTrue(ie.storeVertices())
        ie.makeInference()
        for name in ("A", "my_var", "L"):
          vertices = ie.posteriorVertices(name)
          self.assertGreater(len(vertices), 0)
          pmin, pmax = ie.posteriorMin(name).tolist(), ie.posteriorMax(name).tolist()
          for v in vertices:
            self.assertIsInstance(v, gum.Tensor)
            self.assertEqual(v.variable(0).name(), name)
            self.assertAlmostEqual(v.sum(), 1.0, places=9)
            for p, low, high in zip(v.tolist(), pmin, pmax):
              self.assertGreaterEqual(p, low - 1e-9)
              self.assertLessEqual(p, high + 1e-9)
          for i in range(len(pmin)):
            self.assertAlmostEqual(min(v.tolist()[i] for v in vertices), pmin[i], places=9)
            self.assertAlmostEqual(max(v.tolist()[i] for v in vertices), pmax[i], places=9)
        self.assertEqual(
          [v.tolist() for v in ie.posteriorVertices(idA)], [v.tolist() for v in ie.posteriorVertices("A")]
        )
        with tempfile.TemporaryDirectory() as tmp:
          path = os.path.join(tmp, "vertices.txt")
          ie.saveVertices(path)
          with open(path) as f:
            self.assertIn("my_var", f.read().split())

  def testMarginalMinMaxAreDeprecated(self):
    cn, engines = self._expectationEngines()
    idA = cn.srcBN().idFromName("A")
    for ie in engines:
      with self.subTest(engine=type(ie).__name__):
        ie.makeInference()
        for old, new in ((ie.marginalMin, ie.posteriorMin), (ie.marginalMax, ie.posteriorMax)):
          for node in ("A", idA):
            with self.assertWarnsRegex(DeprecationWarning, "deprecated after 3.5.1") as w:
              value = old(node)
            self.assertEqual(w.filename, __file__)
            self.assertEqual(value.tolist(), new(node).tolist())

  def _sortedVertices(self, vertices):
    return sorted([round(p, 6) for p in vertex] for vertex in vertices)

  def testSetLinearConstraints(self):
    cn = gum.CredalNet()
    a = cn.addVariable("A", 2)
    c = cn.addVariable("C", 3)
    cn.addArc(a, c)
    cn.setAllVertices(a, [[[0.5, 0.5]]])

    # by the id and an index, with a numpy array: 2 x0 <= x1, x1 <= x0 + x2
    cn.setLinearConstraints(c, 0, numpy.array([[2, -1, 0], [-1, 1, -1]]), numpy.array([0, 0]))
    self.assertEqual(self._sortedVertices(cn.srcCredalSets()[c][0]), [[0, 0, 1], [0, 0.5, 0.5], [0.25, 0.5, 0.25]])

    # by the name and an instantiation, an equality: x0 + x1 = 2 x2
    inst = gum.Instantiation(cn.srcBN().cpt(c))
    inst.chgVal("A", 1)
    cn.setLinearConstraints("C", inst, Aeq=[[1, 1, -2]], beq=[0])
    self.assertEqual(self._sortedVertices(cn.srcCredalSets()[c][1]), [[0, 0.666667, 0.333333], [0.666667, 0, 0.333333]])

    # the credal net can be used by an inference
    ie = gum.CNMonteCarloSampling(cn)
    ie.makeInference()
    lo, hi = ie.posteriorBounds("C")
    self.assertTrue(all(0 <= low <= high <= 1 for low, high in zip(lo.tolist(), hi.tolist())))

    # replaces the credal set: x0 <= 1 is always true, the vacuous credal set
    cn.setLinearConstraints("C", 0, [[1, 0, 0]], [1])
    self.assertEqual(self._sortedVertices(cn.srcCredalSets()[c][0]), [[0, 0, 1], [0, 1, 0], [1, 0, 0]])
    self.assertEqual(cn.maxBN().cpt("C")[{"A": 0}].tolist(), [1, 1, 1])
    cn2 = gum.CredalNet()
    cn2.addVariable("X", 3)
    with self.assertRaises(gum.InvalidArgument):  # no b
      cn2.setLinearConstraints("X", 0, [[1, 0, 0]])
    with self.assertRaises(gum.InvalidArgument):  # 2 values for 3 states
      cn2.setLinearConstraints("X", 0, [[1, 0]], [0.5])
    with self.assertRaises(gum.InvalidArgument):  # x0 >= 0.6 and x1 >= 0.6
      cn2.setLinearConstraints("X", 0, [[-1, 0, 0], [0, -1, 0]], [-0.6, -0.6])
    with self.assertRaises(gum.NotFound):
      cn2.setLinearConstraints("Z", 0, [[1, 0, 0]], [1])

  def testSetLinearConstraintsAsText(self):
    cn = gum.CredalNet()
    a = cn.addVariable("A", 2)
    c = cn.addVariable("C", 3)  # labels "0", "1" and "2"
    cn.addArc(a, c)
    cn.setAllVertices(a, [[[0.5, 0.5]]])

    # the same credal sets as in testSetLinearConstraints; a label given as a number or as a string
    cn.setLinearConstraints("C", 0, ["2*P(0) <= P(1)", "P('1') <= P(0) + P(2)"])
    self.assertEqual(self._sortedVertices(cn.srcCredalSets()[c][0]), [[0, 0, 1], [0, 0.5, 0.5], [0.25, 0.5, 0.25]])
    cn.setLinearConstraints(c, 1, "P(0) + P(1) == 2 * P(2)")  # a single constraint
    self.assertEqual(self._sortedVertices(cn.srcCredalSets()[c][1]), [[0, 0.666667, 0.333333], [0.666667, 0, 0.333333]])

    # chained comparisons, parentheses, division, constants on both sides
    cn2 = gum.CredalNet()
    x = cn2.addVariable("X", 3)
    cn2.setLinearConstraints(x, 0, ["0.2 <= P(0) <= 0.5", "(P(1) - 0.1) / 2 >= 0.05 + 0", "-P(2) >= -1"])
    expected = gum.CredalNet()
    y = expected.addVariable("X", 3)
    expected.setLinearConstraints(y, 0, [[-1, 0, 0], [1, 0, 0], [0, -0.5, 0], [0, 0, 1]], [-0.2, 0.5, -0.1, 1])
    self.assertEqual(
      self._sortedVertices(cn2.srcCredalSets()[x][0]), self._sortedVertices(expected.srcCredalSets()[y][0])
    )
    # no -0.0 in the rows (given by the negation of the >= constraints)
    A, b, _, _ = cn2.linearConstraints(x, 0)
    zeros = [v for v in [*(v for row in A for v in row), *b] if v == 0]
    self.assertEqual(len(zeros), 8)
    self.assertTrue(all(math.copysign(1, v) > 0 for v in zeros))

    cn3 = gum.CredalNet()
    cn3.addVariable("X", 3)
    for text in ["P(0) * P(1) <= 0.5", "P(0) <= P(1) ** 2", "P(0) / P(1) <= 1", "P(0) + q <= 1"]:  # not linear
      with self.assertRaises(gum.ArgumentError):
        cn3.setLinearConstraints("X", 0, [text])
    for text in ["P(0) < 0.5", "P(0) != 0.5", "P(0)", "P(0) <=", "P(0, 1) <= 1", "P(P(0)) <= 1"]:  # not a constraint
      with self.assertRaises(gum.ArgumentError):
        cn3.setLinearConstraints("X", 0, [text])
    with self.assertRaises(gum.NotFound):  # not a label of X
      cn3.setLinearConstraints("X", 0, ["P(c0) <= 0.5"])
    with self.assertRaises(gum.ArgumentError):  # b with constraints written as text
      cn3.setLinearConstraints("X", 0, ["P(0) <= 0.5"], [0.5])
    with self.assertRaises(gum.InvalidArgument):  # no solution
      cn3.setLinearConstraints("X", 0, ["P(0) >= 0.6", "P(1) >= 0.6"])

  def testSetVerticesByName(self):
    cn = gum.CredalNet()
    a = cn.addVariable("A", 2)
    b = cn.addVariable("B", 2)
    cn.addArc(a, b)
    cn.setVertices("B", 1, [[0.3, 0.7], [0.5, 0.5]])
    self.assertEqual(self._sortedVertices(cn.srcCredalSets()[b][1]), [[0.3, 0.7], [0.5, 0.5]])
    with self.assertRaises(gum.NotFound):
      cn.setVertices("Z", 0, [[0.5, 0.5]])

  def testOldNamesOfCredalNetAreDeprecated(self):
    cn, _ = self._expectationEngines()
    pairs = (
      (cn.src_bn, cn.srcBN),
      (cn.current_bn, cn.srcBN),
      (cn.credalNet_srcCpt, cn.srcCredalSets),
      (cn.credalNet_currentCpt, cn.srcCredalSets),
    )
    for old, new in pairs:
      with self.subTest(old=old.__name__):
        with self.assertWarnsRegex(DeprecationWarning, f"{old.__name__} is deprecated after 3.5.1") as w:
          value = old()
        self.assertEqual(w.filename, __file__)
        if isinstance(value, gum.BayesNet):
          self.assertEqual(value.names(), new().names())
        else:
          self.assertEqual(value, new())

  def testBinaryBoundsOfCredalNetAreDeprecated(self):
    bn = gum.fastBN("A->B")
    cn = gum.CredalNet(bn, bn)
    for name in ("computeBinaryCPTMinMax", "hasComputedBinaryCPTMinMax", "get_binaryCPT_min", "get_binaryCPT_max"):
      with self.subTest(name=name):
        with self.assertWarnsRegex(
          DeprecationWarning, f"{name} is deprecated after 3.5.1, CNLoopyPropagation computes the bounds"
        ) as w:
          getattr(cn, name)()
        self.assertEqual(w.filename, __file__)

  def testOldMethodsOfCredalNetAreDeprecated(self):
    def build():
      cn = gum.CredalNet()
      a = cn.addVariable("A", 2)
      b = cn.addVariable("B", 2)
      cn.addArc(a, b)
      return cn, a, b

    _, a, b = build()
    scenarios = (
      (
        ("setCPTs", "setAllVertices", (a, [[[0.3, 0.7], [0.4, 0.6]]])),
        ("setCPT", "setVertices", (b, 0, [[0.2, 0.8]])),
        ("setCPT", "setVertices", (b, 1, [[0.6, 0.4], [0.5, 0.5]])),
      ),
      (
        ("fillConstraints", "setAllIntervals", (a, [0.2, 0.6], [0.4, 0.8])),
        ("fillConstraint", "setInterval", (b, 0, [0.1, 0.7], [0.3, 0.9])),
        ("fillConstraint", "setInterval", ("B", 1, [0.5, 0.3], [0.7, 0.5])),
      ),
    )
    # approximatedBinarization does nothing: CNLoopyPropagation binarizes the credal net itself
    old, _, _ = build()
    vertices = old.verticesToString()
    with self.assertWarnsRegex(
      DeprecationWarning, "approximatedBinarization is deprecated after 3.5.1 and does nothing"
    ) as w:
      old.approximatedBinarization()
    self.assertEqual(w.filename, __file__)
    self.assertEqual(old.verticesToString(), vertices)
    # NodeType_Indic is never given by nodeType
    with self.assertWarnsRegex(DeprecationWarning, "NodeType_Indic is deprecated after 3.5.1") as w:
      self.assertEqual(gum.CredalNet.NodeType_Indic, 3)
    self.assertEqual(w.filename, __file__)
    # intervalToCredal has no new name: the credal sets are checked by checkCredalSets
    old, _, _ = build()
    old.setAllIntervals(a, [0.2, 0.6], [0.4, 0.8])
    old.setAllIntervals(b, [0.1, 0.7, 0.5, 0.3], [0.3, 0.9, 0.7, 0.5])
    with self.assertWarnsRegex(
      DeprecationWarning, "intervalToCredal is deprecated after 3.5.1, the vertices are computed when they are needed"
    ) as w:
      old.intervalToCredal()
    self.assertEqual(w.filename, __file__)
    for calls in scenarios:
      old, _, _ = build()
      new, _, _ = build()
      for oldName, newName, args in calls:
        with self.subTest(old=oldName):
          with self.assertWarnsRegex(DeprecationWarning, f"{oldName} is deprecated after 3.5.1, use {newName}") as w:
            getattr(old, oldName)(*args)
          self.assertEqual(w.filename, __file__)
          getattr(new, newName)(*args)
          self.assertEqual(old.srcCredalSets(), new.srcCredalSets())
    # three different perturbations: they are all 0 without a contamination
    bn = gum.fastBN("A->B")
    bn.cpt("A").fillWith([0.3, 0.7])
    bn.cpt("B").fillWith([0.2, 0.8, 0.5, 0.5])
    counts = gum.BayesNet(bn)  # number of cases for each configuration of the parents
    counts.cpt("A").fillWith([20, 20])
    counts.cpt("B").fillWith([4, 4, 16, 16])
    contaminated = gum.CredalNet(bn, counts)
    contaminated.contaminate(0.1, False)
    self.assertLess(0, contaminated.perturbationMin())
    self.assertLess(contaminated.perturbationMin(), contaminated.perturbationMean())
    self.assertLess(contaminated.perturbationMean(), contaminated.perturbationMax())
    getters = (
      (old, new, "instantiation", "cptInstantiation", (b,)),
      (old, new, "currentNodeType", "nodeType", (b,)),
      (contaminated, contaminated, "epsilonMin", "perturbationMin", ()),
      (contaminated, contaminated, "epsilonMax", "perturbationMax", ()),
      (contaminated, contaminated, "epsilonMean", "perturbationMean", ()),
    )
    for old, new, oldName, newName, args in getters:
      with self.subTest(old=oldName):
        with self.assertWarnsRegex(DeprecationWarning, f"{oldName} is deprecated after 3.5.1, use {newName}") as w:
          value = getattr(old, oldName)(*args)
        self.assertEqual(w.filename, __file__)
        self.assertEqual(str(value), str(getattr(new, newName)(*args)))

  def testOldLearningMethodsOfCredalNetAreDeprecated(self):
    bn = gum.fastBN("A->B")
    counts = gum.BayesNet(bn)  # counts of events, for the imprecise Dirichlet model
    counts.cpt("A").fillWith([3, 7])
    counts.cpt("B").fillWith([2, 8, 5, 5])
    for oldName, newName, args, src in (
      ("bnToCredal", "contaminate", (0.1, False), bn),
      ("idmLearning", "learnImpreciseDirichletModel", (1,), counts),
    ):
      with self.subTest(old=oldName):
        old, new = gum.CredalNet(src, src), gum.CredalNet(src, src)
        with self.assertWarnsRegex(DeprecationWarning, f"{oldName} is deprecated after 3.5.1, use {newName}") as w:
          getattr(old, oldName)(*args)
        self.assertEqual(w.filename, __file__)
        getattr(new, newName)(*args)
        self.assertEqual(old.minBN().cpt("B").tolist(), new.minBN().cpt("B").tolist())
        self.assertEqual(old.srcCredalSets(), new.srcCredalSets())

  def testAlteredGUMStringsAreRefused(self):
    def text(row):
      return '{"type":"CN","GumJsonVersion":"2.0","nodes":["A[2]"],"parents":{"A":[]},"credalSets":{"A":[' + row + "]}}"

    interval, vertices = '"min":[0.1,0.6],"max":[0.4,0.9]', '"vertices":[[0.5,0.5]]'
    cn = gum.CredalNet()
    cn.loadGUMstring(text("{" + interval + "}"))
    before = cn.srcCredalSets()
    self.assertEqual(self._sortedVertices(before[0][0]), [[0.1, 0.9], [0.4, 0.6]])
    for row in (
      "{" + vertices + "," + interval + "}",  # two descriptions of the same credal set
      '{"min":[0.1,0.6]}',
      '{"vertices":[[-0.2,1.2]]}',
      "",
    ):
      with self.subTest(row=row):
        with self.assertRaises(gum.GumException):
          cn.loadGUMstring(text(row))
        self.assertEqual(cn.srcCredalSets(), before)

  def testCopiesOfAnIncompleteCredalNet(self):
    # no bounds, or counts: the intervals are checked when the credal sets are needed
    import pickle

    created = gum.CredalNet()
    created.addVariable("A", 3)
    counts = gum.fastBN("A")
    counts.cpt("A").fillWith([3, 7])
    for cn in (created, gum.CredalNet(counts, counts)):
      read = gum.CredalNet()
      read.loadGUMstring(cn.saveGUMstring())
      for other in (read, pickle.loads(pickle.dumps(cn))):
        self.assertEqual(other.minBN().cpt("A").tolist(), cn.minBN().cpt("A").tolist())
        with self.assertRaises(gum.InvalidArgument):
          other.checkCredalSets()

  def _assertVertices(self, cn, name, row, expected):
    vertices = self._sortedVertices(cn.srcCredalSets()[cn.idFromName(name)][row])
    self.assertEqual(vertices, self._sortedVertices(expected))

  def testVerticesOfContaminate(self):
    # p becomes (1 - epsilon) p + epsilon q, with epsilon = beta^ln(N + 1) for N cases
    bn = gum.fastBN("A[3]->B")
    bn.cpt("A").fillWith([0.3, 0, 0.7])
    bn.cpt("B").fillWith([0.2, 0.8, 0.5, 0.5, 0.9, 0.1])
    counts = gum.BayesNet(bn)  # number of cases for each configuration of the parents
    counts.cpt("A").fillWith([20, 20, 20])
    counts.cpt("B").fillWith([4, 4, 0, 0, 16, 16])

    def vertices(p, epsilon):
      return [[(1 - epsilon) * x + epsilon * (i == k) for i, x in enumerate(p)] for k in range(len(p))]

    cn = gum.CredalNet(bn, counts)
    cn.contaminate(0.1, False)
    eps20, eps4, eps0, eps16 = (0.1 ** math.log(n + 1) for n in (20, 4, 0, 16))
    self._assertVertices(cn, "A", 0, vertices([0.3, 0, 0.7], eps20))
    self._assertVertices(cn, "B", 0, vertices([0.2, 0.8], eps4))
    self._assertVertices(cn, "B", 1, [[1, 0], [0, 1]])  # no case: vacuous
    self._assertVertices(cn, "B", 2, vertices([0.9, 0.1], eps16))
    self.assertAlmostEqual(cn.perturbationMin(), eps20)
    self.assertAlmostEqual(cn.perturbationMax(), 1)
    self.assertAlmostEqual(cn.perturbationMean(), (eps20 + eps4 + eps0 + eps16) / 4)

    precise, vacuous = gum.CredalNet(bn, counts), gum.CredalNet(bn, counts)
    precise.contaminate(0, False)
    self._assertVertices(precise, "A", 0, [[0.3, 0, 0.7]])
    vacuous.contaminate(1, False)
    self._assertVertices(vacuous, "A", 0, [[1, 0, 0], [0, 1, 0], [0, 0, 1]])

  def testVerticesOfTheImpreciseDirichletModel(self):
    # counts n of sum N: the vertices are (n + s e_k) / (N + s)
    counts = gum.fastBN("A[3]->B")
    counts.cpt("A").fillWith([3, 0, 7])
    counts.cpt("B").fillWith([2, 8, 5, 5, 0, 4])
    cn = gum.CredalNet(counts, counts)
    cn.learnImpreciseDirichletModel(2)
    self._assertVertices(cn, "A", 0, [[5 / 12, 0, 7 / 12], [3 / 12, 2 / 12, 7 / 12], [3 / 12, 0, 9 / 12]])
    self._assertVertices(cn, "B", 0, [[4 / 12, 8 / 12], [2 / 12, 10 / 12]])
    self._assertVertices(cn, "B", 1, [[7 / 12, 5 / 12], [5 / 12, 7 / 12]])
    self._assertVertices(cn, "B", 2, [[2 / 6, 4 / 6], [0, 1]])

    # keepZeroes: a value never observed remains impossible
    zeroes = gum.CredalNet(counts, counts)
    zeroes.learnImpreciseDirichletModel(2, True)
    self._assertVertices(zeroes, "A", 0, [[5 / 12, 0, 7 / 12], [3 / 12, 0, 9 / 12]])
    self._assertVertices(zeroes, "B", 2, [[0, 1]])

    # s = 0: the frequencies
    precise = gum.CredalNet(counts, counts)
    precise.learnImpreciseDirichletModel(0)
    self._assertVertices(precise, "A", 0, [[0.3, 0, 0.7]])
    self._assertVertices(precise, "B", 0, [[0.2, 0.8]])

  def testMinAndMaxBN(self):
    cn = gum.CredalNet()
    a = cn.addVariable("A", 2)
    c = cn.addVariable("C", 3)
    d = cn.addVariable("D", 2)
    cn.addArc(a, c)
    cn.addArc(a, d)
    cn.setInterval(a, 0, [0.2, 0.6], [0.4, 0.8])
    cn.setInterval(d, 1, [0.3, 0.4], [0.6, 0.7])  # the row 1 (it was written over the row 0)
    cn.setVertices(c, 0, [[0.2, 0.3, 0.5], [0.4, 0.4, 0.2]])
    cn.setLinearConstraints(c, 1, ["P(0) <= 0.5"])

    self.assertEqual(cn.minBN().cpt("A").tolist(), [0.2, 0.6])
    self.assertEqual(cn.maxBN().cpt("D")[{"A": 1}].tolist(), [0.6, 0.7])
    self.assertEqual(cn.minBN().cpt("C")[{"A": 0}].tolist(), [0.2, 0.3, 0.2])  # the envelope of the vertices
    self.assertEqual(cn.maxBN().cpt("C")[{"A": 0}].tolist(), [0.4, 0.4, 0.5])
    self.assertEqual(cn.maxBN().cpt("C")[{"A": 1}].tolist(), [0.5, 1.0, 1.0])

    # saved as Bayes nets and read back by the constructor: the bounds are kept
    with tempfile.TemporaryDirectory() as tmp:
      fmin, fmax = os.path.join(tmp, "min.bif"), os.path.join(tmp, "max.bif")
      gum.saveBN(cn.minBN(), fmin)
      gum.saveBN(cn.maxBN(), fmax)
      cn2 = gum.CredalNet(fmin, fmax)
    self.assertEqual(cn2.minBN().cpt("C")[{"A": 0}].tolist(), [0.2, 0.3, 0.2])

  def testIntervalsToVerticesKeepsTheGivenVertices(self):
    cn = gum.CredalNet()
    a = cn.addVariable("A", 2)
    c = cn.addVariable("C", 3)
    cn.addArc(a, c)
    cn.setAllIntervals(a, [0.2, 0.6], [0.4, 0.8])
    given = [[0.2, 0.3, 0.5], [0.4, 0.4, 0.2]]
    cn.setVertices(c, 0, given)
    cn.setInterval(c, 1, [0.1, 0.2, 0.3], [0.5, 0.6, 0.7])
    cn.checkCredalSets()
    # the given vertices, not the 4 vertices of their envelope
    self.assertEqual(self._sortedVertices(cn.srcCredalSets()[c][0]), sorted(given))
    computed = [[0.1, 0.2, 0.7], [0.1, 0.6, 0.3], [0.5, 0.2, 0.3]]
    self.assertEqual(self._sortedVertices(cn.srcCredalSets()[c][1]), computed)

    # new bounds: the vertices are computed at once
    newVertices = [[0.2, 0.3, 0.5], [0.2, 0.4, 0.4], [0.4, 0.3, 0.3], [0.4, 0.4, 0.2]]
    cn.setInterval("C", 0, [0.2, 0.3, 0.2], [0.4, 0.4, 0.5])
    self.assertEqual(self._sortedVertices(cn.srcCredalSets()[c][0]), newVertices)
    gum.CNMonteCarloSampling(cn).makeInference()
    cn.checkCredalSets()
    self.assertEqual(
      self._sortedVertices(cn.srcCredalSets()[c][0]),
      [[0.2, 0.3, 0.5], [0.2, 0.4, 0.4], [0.4, 0.3, 0.3], [0.4, 0.4, 0.2]],
    )
    self.assertEqual(self._sortedVertices(cn.srcCredalSets()[c][1]), computed)

    # setVertices replaces the computed vertices, kept by a copy
    cn.setVertices(c, 1, given)
    copy = gum.CredalNet(cn)
    copy.checkCredalSets()
    self.assertEqual(self._sortedVertices(copy.srcCredalSets()[c][1]), sorted(given))

  def testSaveBNsMinMaxIsDeprecated(self):
    cn = gum.CredalNet(gum.fastBN("A->B"))
    cn.contaminate(0.8, False)
    with tempfile.TemporaryDirectory() as tmp:
      fmin, fmax = os.path.join(tmp, "min.bif"), os.path.join(tmp, "max.bif")
      with self.assertWarnsRegex(DeprecationWarning, "saveBNsMinMax is deprecated after 3.5.1") as w:
        cn.saveBNsMinMax(fmin, fmax)
      self.assertEqual(w.filename, __file__)
      self.assertEqual(gum.loadBN(fmin).cpt("A").tolist(), cn.minBN().cpt("A").tolist())
      self.assertEqual(gum.loadBN(fmax).cpt("A").tolist(), cn.maxBN().cpt("A").tolist())

  def testOldNamesOfCredalEnginesAreDeprecated(self):
    # an imprecise transition of X between the time steps 0 and 1
    bnmin = gum.fastBN("X_0{0|1}->X_1{0|1}")
    bnmin.cpt("X_0").fillWith([0.4, 0.4])
    bnmin.cpt("X_1")[:] = [[0.7, 0.1], [0.3, 0.5]]
    bnmax = gum.BayesNet(bnmin)
    bnmax.cpt("X_0").fillWith([0.6, 0.6])
    bnmax.cpt("X_1")[:] = [[0.9, 0.3], [0.5, 0.7]]
    cn = gum.CredalNet(bnmin, bnmax)
    for ie in (gum.CNMonteCarloSampling(cn), gum.CNLoopyPropagation(cn)):
      with self.subTest(engine=type(ie).__name__):
        with self.assertWarnsRegex(DeprecationWarning, "setRepetitiveInd is deprecated after 3.5.1") as w:
          ie.setRepetitiveInd(True)
        self.assertEqual(w.filename, __file__)
        if isinstance(ie, gum.CNMonteCarloSampling):
          self.assertTrue(ie.repetitiveIndependence())
          ie.setRepetitiveIndependence(False)
          self.assertFalse(ie.repetitiveIndependence())
        else:  # no effect: the option belongs to CNMonteCarloSampling only
          self.assertFalse(hasattr(ie, "setRepetitiveIndependence"))
          self.assertFalse(hasattr(ie, "repetitiveIndependence"))

        with self.assertWarnsRegex(DeprecationWarning, "CN is deprecated after 3.5.1") as w:
          old_cn = ie.CN()
        self.assertEqual(w.filename, __file__)
        self.assertEqual(old_cn.srcBN().names(), ie.credalNet().srcBN().names())

        ie.makeInference()
        for old, new in ((ie.dynamicExpMin, ie.dynamicExpectationMin), (ie.dynamicExpMax, ie.dynamicExpectationMax)):
          with self.assertWarnsRegex(DeprecationWarning, f"{old.__name__} is deprecated after 3.5.1") as w:
            value = old("X")
          self.assertEqual(w.filename, __file__)
          self.assertEqual(value, new("X"))

  def testRepetitiveIndependence(self):
    bn = gum.fastBN("X_0->X_1->X_2->X_3")
    bn.cpt("X_0").fillWith([0.5, 0.5])
    for name in ["X_1", "X_2", "X_3"]:
      bn.cpt(name)[:] = [[0.25, 0.75], [0.75, 0.25]]
    cn = gum.credalNetFromBN(bn, margin=0.15)

    def bounds(ie):
      ie.makeInference()
      return ie.posteriorMin("X_3").min(), ie.posteriorMax("X_3").max()

    ie = gum.CNMonteCarloSampling(cn)
    strong = bounds(ie)
    ie.setRepetitiveIndependence(True)
    with self.assertRaises(gum.OperationNotAllowed):  # the results are those of the former option
      ie.posteriorMin("X_3")
    repetitive = bounds(ie)
    self.assertLess(strong[0], repetitive[0] - 1e-3)
    self.assertGreater(strong[1], repetitive[1] + 1e-3)
    ie.setRepetitiveIndependence(False)
    for value, expected in zip(bounds(ie), strong):
      self.assertAlmostEqual(value, expected, places=7)

    ie = gum.CNMonteCarloSampling(gum.credalNetFromBN(gum.fastBN("A->B"), margin=0.1))
    with self.assertRaises(gum.InvalidArgument):
      ie.setRepetitiveIndependence(True)
    self.assertFalse(ie.repetitiveIndependence())
    self.assertFalse(hasattr(gum.CNGL2U, "setRepetitiveIndependence"))

  def testSyntaxErrorInFile(self):
    # the errors of the BIF reader used to be ignored (the parser recovers and the network seemed complete)
    broken = "network N {}\nvariable A {\n type discrete[2] {0, 1};\n}\nvariable B\n type discrete[2] {0, 1};\n}\n"
    with tempfile.TemporaryDirectory() as tmp:
      path = os.path.join(tmp, "broken.bif")
      with open(path, "w", encoding="utf-8") as f:
        f.write(broken)
      with self.assertRaises(gum.FatalError):
        gum.CredalNet(path, path)

  def testReadFormats(self):
    cn = gum.CredalNet(gum.fastBN("A->B[3]"))
    cn.contaminate(0.8, False)
    with tempfile.TemporaryDirectory() as tmp:
      for ext in ["bif", "jgum", "bgum"]:
        fmin, fmax = os.path.join(tmp, f"min.{ext}"), os.path.join(tmp, f"max.{ext}")
        gum.saveBN(cn.minBN(), fmin)
        gum.saveBN(cn.maxBN(), fmax)
        cn2 = gum.CredalNet(fmin, fmax)
        for name in ["A", "B"]:
          self.assertEqual(cn2.minBN().cpt(name).tolist(), cn.minBN().cpt(name).tolist())
          self.assertEqual(cn2.maxBN().cpt(name).tolist(), cn.maxBN().cpt(name).tolist())

      other = os.path.join(tmp, "min.net")
      gum.saveBN(cn.minBN(), other)
      with self.assertRaises(gum.InvalidArgument):
        gum.CredalNet(other, other)

  def testSaveInferenceIsDeprecated(self):
    bn = gum.fastBN("A->B")
    cn = gum.CredalNet(bn, gum.BayesNet(bn))
    ie = gum.CNLoopyPropagation(cn)
    ie.makeInference()
    with tempfile.TemporaryDirectory() as tmp:
      with self.assertWarnsRegex(DeprecationWarning, "deprecated after 3.5.0") as w:
        ie.saveInference(os.path.join(tmp, "marginals.txt"))
      self.assertEqual(w.filename, __file__)  # the warning designates the call of the user
      self.assertTrue(os.path.exists(os.path.join(tmp, "marginals.res")))

  def testSaveInferenceFiles(self):
    bn = gum.fastBN("A->B")
    ie = gum.CNLoopyPropagation(gum.CredalNet(bn, bn))
    with tempfile.TemporaryDirectory() as tmp, warnings.catch_warnings():
      warnings.simplefilter("ignore", DeprecationWarning)
      with self.assertRaises(gum.OperationNotAllowed):  # no result yet
        ie.saveInference(os.path.join(tmp, "x.txt"))
      self.assertEqual(os.listdir(tmp), [])

      ie.makeInference()
      for given, written in {"a.txt": "a.res", "b.json": "b.res", "c": "c.res", "d.e.txt": "d.e.res"}.items():
        ie.saveInference(os.path.join(tmp, given))
        self.assertEqual(os.listdir(tmp), [written])
        os.remove(os.path.join(tmp, written))

      with self.assertRaises(gum.NotFound):  # no evidence file
        ie.saveInference(os.path.join(tmp, "f.evi"))
      self.assertEqual(os.listdir(tmp), [])
      with open(os.path.join(tmp, "f.evi"), "w") as f:
        f.write("my evidence")
      ie.saveInference(os.path.join(tmp, "f.evi"))
      with open(os.path.join(tmp, "f.res")) as f:
        self.assertEqual(f.read().split("\n")[:2], ["my evidence", "[RESULTATS]"])

  def testSaveVerticesNotStored(self):
    _, engines = self._expectationEngines()
    for ie in engines:
      with self.subTest(engine=type(ie).__name__), tempfile.TemporaryDirectory() as tmp:
        path = os.path.join(tmp, "vertices.txt")
        ie.storeVertices(False)
        ie.makeInference()
        with self.assertRaisesRegex(gum.OperationNotAllowed, "The vertices are not stored"):
          ie.saveVertices(path)
        self.assertFalse(os.path.exists(path))
        ie.storeVertices(True)
        ie.makeInference()
        ie.saveVertices(path)
        self.assertGreater(os.path.getsize(path), 0)

  def testEvidenceNodeByNode(self):
    # hasEvidence, nbrEvidence, chgEvidence, eraseEvidence and updateEvidence, as for a Bayes net
    bn = gum.fastBN("A->B->C")
    cn = gum.CredalNet(bn, bn)
    for ie in [gum.CNMonteCarloSampling(cn), gum.CNLoopyPropagation(cn)]:
      self.assertFalse(ie.hasEvidence())
      ie.setEvidence({"A": 0, "B": 1})
      self.assertTrue(ie.hasEvidence())
      self.assertTrue(ie.hasEvidence("A"))
      self.assertTrue(ie.hasEvidence(bn.idFromName("B")))
      self.assertFalse(ie.hasEvidence("C"))
      self.assertEqual(ie.nbrEvidence(), 2)
      with self.assertRaises(gum.NotFound):
        ie.hasEvidence("Z")

      with self.assertRaises(gum.InvalidArgument):
        ie.chgEvidence("C", 0)  # no evidence to change
      ie.chgEvidence("A", "1")
      ie.chgEvidence("B", [1.0, 0.0])
      ie.makeInference()
      self.assertEqual(ie.posteriorMin("A").tolist(), [0.0, 1.0])
      self.assertEqual(ie.posteriorMin("B").tolist(), [1.0, 0.0])

      ie.updateEvidence({"A": 0, "C": 1})  # A is changed, B is kept, C is added
      self.assertEqual(ie.nbrEvidence(), 3)
      with self.assertRaises(gum.OperationNotAllowed):
        ie.posteriorMin("A")
      ie.updateEvidence([gum.Tensor().add(bn.variable("A")).fillWith([0, 1])])
      ie.makeInference()
      self.assertEqual(ie.posteriorMin("A").tolist(), [0.0, 1.0])
      with self.assertRaises(TypeError):
        ie.updateEvidence(("A", 0))

      ie.eraseEvidence("C")
      ie.eraseEvidence(bn.idFromName("B"))
      self.assertEqual(ie.nbrEvidence(), 1)
      with self.assertRaises(gum.NotFound):
        ie.eraseEvidence("Z")

  def testPosteriorBounds(self):
    bn = gum.fastBN("A->B")
    bnmin, bnmax = gum.BayesNet(bn), gum.BayesNet(bn)
    bnmin.cpt("A").fillWith([0.2, 0.6])
    bnmax.cpt("A").fillWith([0.4, 0.8])
    cn = gum.CredalNet(bnmin, bnmax)
    for engine in [gum.CNMonteCarloSampling, gum.CNLoopyPropagation]:
      ie = engine(cn)
      with self.assertRaises(gum.OperationNotAllowed):
        ie.posteriorBounds("A")
      ie.makeInference()
      for node in [bn.idFromName("A"), "A", "B"]:
        bounds = ie.posteriorBounds(node)
        self.assertIsInstance(bounds, tuple)
        lo, hi = bounds
        self.assertIsInstance(lo, gum.Tensor)
        self.assertEqual(lo.tolist(), ie.posteriorMin(node).tolist())
        self.assertEqual(hi.tolist(), ie.posteriorMax(node).tolist())
      del ie  # the tensors are copies: they outlive the engine
      self.assertEqual(lo.variable(0).name(), "B")

  def testBitsOfTheBinarizedVariables(self):
    # GL2U binarizes the credal net: a hard evidence is set on the bits of a variable, given by bitPosterior
    bn = gum.fastBN("X[3]->Y<-Z[3]")
    cn = gum.CredalNet(bn, bn)
    ie = gum.CNGL2U(cn)
    self.assertEqual(ie.controlledCN().size(), 3)  # precise: no control node
    self.assertEqual(ie.binarizedCN().size(), 5)  # 2 + 1 + 2 bits
    self.assertEqual(cn.size(), 3)
    with self.assertRaises(gum.OperationNotAllowed):
      ie.bitPosterior("X", 0)
    ie.setEvidence({"X": 2})
    ie.addEvidence("Z", [0.2, 0.3, 0.5])
    with self.assertRaises(gum.OperationNotAllowed):  # only hard evidence
      ie.makeInference()
    ie.eraseEvidence("Z")
    self.assertEqual(ie.nbrEvidence(), 1)
    ie.makeInference()
    self.assertEqual(ie.posteriorMin("X").tolist(), [0, 0, 1])
    for bit, value in ((0, 0.0), (1, 1.0)):  # X = 2: bit 0 is 0, bit 1 is 1
      lo, hi = ie.bitPosterior("X", bit)
      self.assertEqual(lo.variable(0).name(), f"X-b{bit}")
      self.assertAlmostEqual(lo.tolist()[1], value)
      self.assertAlmostEqual(hi.tolist()[1], value)
    lo, hi = ie.bitPosterior(bn.idFromName("Y"), 0)
    self.assertEqual(lo.tolist(), ie.posteriorMin("Y").tolist())
    self.assertEqual(hi.tolist(), ie.posteriorMax("Y").tolist())
    with self.assertRaises(gum.OutOfBounds):
      ie.bitPosterior("X", 2)
    with self.assertRaises(gum.NotFound):
      ie.bitPosterior("X-b0", 0)
    self.assertAlmostEqual(ie.expectationMin("X"), 2)  # the expectation is the one of X, not of its bits
    self.assertAlmostEqual(ie.expectationMax("X"), 2)

  def testCredalNetFromBN(self):
    bn = gum.fastBN("A[3]->B")
    bn.cpt("A").fillWith([0.2, 0.3, 0.5])
    exact = gum.LazyPropagation(bn)
    exact.makeInference()
    for cn, lower, upper in [
      (gum.credalNetFromBN(bn, margin=0.1), [0.1, 0.2, 0.4], [0.3, 0.4, 0.6]),
      (gum.credalNetFromBN(bn, contamination=0.1), [0.18, 0.27, 0.45], [0.28, 0.37, 0.55]),
      (gum.CredalNet.fromBNWithMargin(bn, 0.1), [0.1, 0.2, 0.4], [0.3, 0.4, 0.6]),
    ]:
      self.assertEqual(cn.names(), {"A", "B"})
      ie = gum.CNMonteCarloSampling(cn)
      ie.makeInference()
      lo, hi = ie.posteriorBounds("A")
      for p, q in zip(lo.tolist(), lower):
        self.assertAlmostEqual(p, q, delta=1e-9)
      for p, q in zip(hi.tolist(), upper):
        self.assertAlmostEqual(p, q, delta=1e-9)
      lo, hi = ie.posteriorBounds("B")
      for p, q, r in zip(lo.tolist(), exact.posterior("B").tolist(), hi.tolist()):
        self.assertLessEqual(p, q + 1e-9)
        self.assertLessEqual(q, r + 1e-9)

    with self.assertRaises(TypeError):
      gum.credalNetFromBN(bn)
    with self.assertRaises(TypeError):
      gum.credalNetFromBN(bn, margin=0.1, contamination=0.1)
    with self.assertRaises(TypeError):
      gum.credalNetFromBN(bn, 0.1)  # keyword-only
    with self.assertRaises(gum.InvalidArgument):
      gum.credalNetFromBN(bn, margin=1.5)
    with self.assertRaises(gum.InvalidArgument):
      gum.credalNetFromBN(bn, contamination=-0.1)

  def testCopyOfCredalNet(self):
    # the CredalNet returned by fromBNWithMargin is copied by SWIG: the copy must be deep
    bn = gum.fastBN("A[3]->B")
    cn = gum.credalNetFromBN(bn, margin=0.05)
    vertices = cn.verticesToString()
    cn2 = gum.CredalNet(cn)
    del cn
    self.assertEqual(cn2.srcBN().size(), 2)
    self.assertEqual(cn2.verticesToString(), vertices)

  def _gumCredalNet(self):
    cn = gum.CredalNet()
    a = cn.addVariable("A", 2)
    c = cn.addVariable("C", 3)
    cn.addArc(a, c)
    cn.setAllIntervals(a, [0.2, 0.6], [0.4, 0.8])
    cn.setVertices(c, 0, [[0.2, 0.3, 0.5], [0.4, 0.4, 0.2]])
    cn.setInterval(c, 1, [0.1, 0.2, 0.3], [0.5, 0.6, 0.7])
    return cn

  def _assertSameCredalNet(self, cn, other):
    self.assertEqual(sorted(other.names()), sorted(cn.names()))
    for name in cn.names():
      self.assertEqual(other.minBN().cpt(name).tolist(), cn.minBN().cpt(name).tolist())
      self.assertEqual(other.maxBN().cpt(name).tolist(), cn.maxBN().cpt(name).tolist())
      self.assertEqual(other.srcCredalSets().get(other.idFromName(name)), cn.srcCredalSets().get(cn.idFromName(name)))

  def testGumFormat(self):
    cn = self._gumCredalNet()
    read = gum.CredalNet()
    read.loadGUMstring(cn.saveGUMstring())
    self._assertSameCredalNet(cn, read)
    self.assertEqual(read.credalSetSpecification("C", 1), gum.CredalNet.CredalSetSpecification_Intervals)

    cn.checkCredalSets()  # every credal set has its vertices
    with tempfile.TemporaryDirectory() as tmp:
      for ext in ("jgum", "bgum", "pkl"):
        with self.subTest(ext=ext):
          filename = os.path.join(tmp, f"cn.{ext}")
          gum.saveCN(cn, filename)
          self._assertSameCredalNet(cn, gum.loadCN(filename))
      jgum = os.path.join(tmp, "cn.jgum")
      cn.saveGUM(jgum, indent=2)
      read = gum.CredalNet()
      read.loadGUM(jgum)
      self._assertSameCredalNet(cn, read)
      with self.assertRaises(gum.InvalidArgument):  # binary contradicts the extension
        cn.saveGUM(jgum, binary=True)
      with self.assertRaises(gum.InvalidArgument):
        gum.saveCN(cn, os.path.join(tmp, "cn.bif"))
      with self.assertRaises(gum.InvalidArgument):
        gum.loadCN(os.path.join(tmp, "cn.bif"))

    # pickle and copy
    import pickle

    self._assertSameCredalNet(cn, pickle.loads(pickle.dumps(cn)))

    # a wrong content: FatalError, the credal net is unchanged
    for content in ("{ not json", gum.fastBN("A->B").saveGUMstring()):
      with self.subTest(content=content[:10]):
        read = self._gumCredalNet()
        with self.assertRaises(gum.FatalError):
          read.loadGUMstring(content)
        self._assertSameCredalNet(self._gumCredalNet(), read)

  def testCopiesKeepTheSource(self):
    # the CPTs of srcBN() and the perturbations are kept by the files, pickle and copy
    import copy
    import pickle

    bn = gum.fastBN("A->B[3]")
    bn.cpt("A").fillWith([0.25, 0.75])
    counts = gum.BayesNet(bn)
    counts.cpt("A").fillWith(10)
    counts.cpt("B").fillWith(4)
    contaminated = gum.CredalNet(bn, counts)
    contaminated.contaminate(0.6, False)
    self.assertGreater(contaminated.perturbationMin(), 0)

    def fromString(cn):
      read = gum.CredalNet()
      read.loadGUMstring(cn.saveGUMstring())
      return read

    copies = {
      "copy": copy.copy,
      "deepcopy": copy.deepcopy,
      "nested": lambda cn: copy.deepcopy({"cn": [cn]})["cn"][0],
      "pickle": lambda cn: pickle.loads(pickle.dumps(cn)),
      "string": fromString,
      "constructor": gum.CredalNet,
    }
    for cn in (contaminated, gum.credalNetFromBN(bn, margin=0.1), gum.credalNetFromBN(bn, contamination=0.1)):
      for name, duplicate in copies.items():
        with self.subTest(copy=name):
          other = duplicate(cn)
          self.assertIsNot(other, cn)
          for node in bn.names():
            self.assertEqual(other.minBN().cpt(node).tolist(), cn.minBN().cpt(node).tolist())
            self.assertEqual(other.maxBN().cpt(node).tolist(), cn.maxBN().cpt(node).tolist())
            for row, otherRow in zip(
              cn.srcCredalSets()[cn.idFromName(node)], other.srcCredalSets()[other.idFromName(node)]
            ):
              self.assertEqual(self._sortedVertices(otherRow), self._sortedVertices(row))
            self.assertEqual(cn.srcBN().cpt(node).tolist(), bn.cpt(node).tolist())
            self.assertEqual(other.srcBN().cpt(node).tolist(), bn.cpt(node).tolist())
          for get in ("perturbationMin", "perturbationMax", "perturbationMean"):
            self.assertEqual(getattr(other, get)(), getattr(cn, get)())
          # an independent network
          before = cn.minBN().cpt("A").tolist()
          other.setInterval("A", 0, [0.4, 0.4], [0.6, 0.6])
          self.assertEqual(cn.minBN().cpt("A").tolist(), before)

  def testTwoNetworksInAnotherOrder(self):
    # matched by the names of the variables
    bnmin = gum.fastBN("A->C<-B")
    bnmin.cpt("A").fillWith([0.1, 0.6])
    bnmin.cpt("B").fillWith([0.3, 0.2])
    bnmin.cpt("C").fillWith(0.2)
    bnmax = gum.fastBN("B->C<-A")
    self.assertNotEqual(bnmax.cpt("C").names, bnmin.cpt("C").names)
    bnmax.cpt("A").fillWith([0.4, 0.9])
    bnmax.cpt("B").fillWith([0.7, 0.85])
    bnmax.cpt("C")[{"A": 0, "B": 0}] = [0.7, 0.7]
    bnmax.cpt("C")[{"A": 1, "B": 0}] = [0.75, 0.75]
    bnmax.cpt("C")[{"A": 0, "B": 1}] = [0.8, 0.8]
    bnmax.cpt("C")[{"A": 1, "B": 1}] = [0.85, 0.85]
    cn = gum.CredalNet(bnmin, bnmax)
    self.assertEqual(cn.maxBN().cpt("A").tolist(), [0.4, 0.9])
    self.assertEqual(cn.maxBN().cpt("B").tolist(), [0.7, 0.85])
    self.assertEqual(cn.maxBN().cpt("C")[{"A": 1, "B": 0}].tolist(), [0.75, 0.75])
    self.assertEqual(self._sortedVertices(cn.srcCredalSets()[cn.idFromName("A")][0]), [[0.1, 0.9], [0.4, 0.6]])

    # the message gives the cause
    bn = gum.fastBN("A{yes|no}->B")
    for wrong, message in (
      ("A{yes|no}", "'B' is in only one"),
      ("A{yes|no}->B->C", "'C' is in only one"),
      ("A{no|yes}->B", "the variable 'A' is not the same"),
      ("A{yes|no};B", "the parents of 'B'"),
    ):
      with self.subTest(wrong=wrong), self.assertRaisesRegex(gum.InvalidArgument, message):
        gum.CredalNet(bn, gum.fastBN(wrong))

  def testAvailableCNExts(self):
    self.assertEqual(gum.availableCNExts(), "jgum|bgum|pkl")

  def testVerticesComputedWhenNeeded(self):
    bnmin = gum.fastBN("A{0|1}->B{0|1}")
    bnmin.cpt("A").fillWith([0.2, 0.6])
    bnmin.cpt("B")[:] = [[0.1, 0.8], [0.6, 0.6]]  # given A=1: lower bounds summing to more than 1
    bnmax = gum.BayesNet(bnmin)
    bnmax.cpt("A").fillWith([0.4, 0.8])
    bnmax.cpt("B")[:] = [[0.2, 0.9], [0.7, 0.7]]
    cn = gum.CredalNet(bnmin, bnmax)
    self.assertEqual(self._sortedVertices(cn.srcCredalSets()[cn.idFromName("A")][0]), [[0.2, 0.8], [0.4, 0.6]])
    self.assertEqual(cn.srcCredalSets()[cn.idFromName("B")][1], [])  # no vertex
    cn.saveGUMstring()  # saved as given
    with self.assertRaises(gum.InvalidArgument):
      cn.checkCredalSets()
    with self.assertRaises(gum.InvalidArgument):
      gum.CNMonteCarloSampling(cn)
    cn.setInterval("B", 1, [0.3, 0.5], [0.5, 0.7])
    cn.checkCredalSets()
    gum.CNMonteCarloSampling(cn).makeInference()
    with self.assertRaises(gum.CPTError):
      cn.setInterval("B", 1, [0.5, 0.5], [0.4, 0.7])

  def testCredalSetSpecification(self):
    cn = gum.CredalNet()
    a = cn.addVariable("A", 2)
    c = cn.addVariable("C", 3)
    cn.addArc(a, c)
    cn.setInterval(a, 0, [0.2, 0.6], [0.4, 0.8])
    cn.setVertices(c, 0, [[0.2, 0.3, 0.5], [0.4, 0.4, 0.2]])
    cn.setLinearConstraints(c, 1, "2 * P(0) <= P(1)")
    self.assertEqual(cn.credalSetSpecification("A", 0), gum.CredalNet.CredalSetSpecification_Intervals)
    self.assertEqual(cn.credalSetSpecification(c, 0), gum.CredalNet.CredalSetSpecification_Vertices)
    self.assertEqual(cn.credalSetSpecification("C", 1), gum.CredalNet.CredalSetSpecification_LinearConstraints)
    self.assertEqual(cn.linearConstraints("C", 1), ([[2.0, -1.0, 0.0]], [0.0], [], []))
    with self.assertRaises(gum.OperationNotAllowed):
      cn.linearConstraints("C", 0)
    with self.assertRaises(gum.OutOfBounds):
      cn.credalSetSpecification("C", 3)
    read = gum.CredalNet()
    read.loadGUMstring(cn.saveGUMstring())
    self.assertEqual(read.credalSetSpecification("C", 1), gum.CredalNet.CredalSetSpecification_LinearConstraints)
    self.assertEqual(read.linearConstraints("C", 1), cn.linearConstraints("C", 1))

  def testEntryAsDictOfParents(self):
    # the row of a credal set given by the values of the parents (labels or indices)
    bn = gum.fastBN("A{no|yes}->C{low|mid|high}<-B{b0|b1|b2}")
    cn = gum.CredalNet(bn, bn)
    row = {"A": "yes", "B": "b2"}  # row 1 + 2 * 2 = 5 of the CPT of C (A varies first)
    ins = cn.cptInstantiation(cn.idFromName("C")).fromdict(row)

    cn.setVertices("C", row, [[0.2, 0.3, 0.5], [0.4, 0.4, 0.2]])
    self.assertEqual(cn.credalSetSpecification("C", 5), gum.CredalNet.CredalSetSpecification_Vertices)
    self.assertEqual(cn.credalSetSpecification("C", {"A": 1, "B": 2}), gum.CredalNet.CredalSetSpecification_Vertices)
    self.assertEqual(cn.credalSetSpecification("C", ins), gum.CredalNet.CredalSetSpecification_Vertices)
    self.assertEqual(cn.srcCredalSets()[cn.idFromName("C")][5], [[0.2, 0.3, 0.5], [0.4, 0.4, 0.2]])

    cn.setInterval("C", {"A": "no", "B": "b0"}, [0.1, 0.2, 0.3], [0.5, 0.6, 0.7])
    self.assertEqual(cn.credalSetSpecification("C", 0), gum.CredalNet.CredalSetSpecification_Intervals)
    self.assertEqual(cn.minBN().cpt("C")[{"A": "no", "B": "b0"}].tolist(), [0.1, 0.2, 0.3])

    cn.setLinearConstraints("C", {"A": "yes", "B": "b0"}, "2 * P(low) <= P(mid)")
    self.assertEqual(cn.credalSetSpecification("C", 1), gum.CredalNet.CredalSetSpecification_LinearConstraints)
    for entry in [1, {"A": "yes", "B": "b0"}, cn.cptInstantiation(cn.idFromName("C")).fromdict({"A": 1, "B": 0})]:
      self.assertEqual(cn.linearConstraints("C", entry), ([[2.0, -1.0, 0.0]], [0.0], [], []))
      self.assertEqual(cn.linearConstraintsToString("C", entry), ("2 * P(low) <= P(mid)",))

    # the deprecated setCPT and fillConstraint forward the dict
    with warnings.catch_warnings():
      warnings.simplefilter("ignore", DeprecationWarning)
      cn.setCPT("C", {"A": "no", "B": "b1"}, [[0.1, 0.1, 0.8]])
    self.assertEqual(cn.credalSetSpecification("C", 2), gum.CredalNet.CredalSetSpecification_Vertices)

    # every parent, and only the parents
    with self.assertRaises(gum.InvalidArgument):
      cn.setVertices("C", {"A": "yes"}, [[0.2, 0.3, 0.5]])
    with self.assertRaises(gum.InvalidArgument):
      cn.credalSetSpecification("C", {"A": "yes", "B": "b0", "C": "low"})
    with self.assertRaises(gum.NotFound):
      cn.credalSetSpecification("C", {"A": "yes", "Z": "b0"})
    with self.assertRaises(gum.InvalidArgument):
      cn.setInterval("A", {"B": "b0"}, [0.1, 0.2], [0.5, 0.6])
    # a root: the empty dict
    self.assertEqual(cn.credalSetSpecification("A", {}), gum.CredalNet.CredalSetSpecification_Intervals)

  def testNodesByName(self):
    byName, byId = gum.CredalNet(), gum.CredalNet()
    for cn in (byName, byId):
      cn.addVariable("A", 2)
      cn.addVariable("X", 3)
    a, x = byId.idFromName("A"), byId.idFromName("X")
    byName.addArc("A", "X")
    byId.addArc(a, x)
    self.assertEqual(byName.srcBN().arcs(), {(a, x)})

    sets = [[[0.2, 0.3, 0.5]], [[0.1, 0.1, 0.8], [0.4, 0.4, 0.2]]]
    byName.setAllVertices("X", sets)
    byId.setAllVertices(x, sets)
    self.assertEqual(byName.srcCredalSets(), byId.srcCredalSets())
    self.assertEqual(byName.minBN().cpt("X").tolist(), byId.minBN().cpt("X").tolist())
    self.assertEqual(byName.domainSize("X"), 3)
    self.assertEqual(byName.cptInstantiation("X").todict(), byId.cptInstantiation(x).todict())
    self.assertEqual(byName.nodeType("X"), byId.nodeType(x))

    for call in (
      lambda: byName.addArc("X", "Z"),
      lambda: byName.setAllVertices("Z", sets),
      lambda: byName.domainSize("Z"),
      lambda: byName.cptInstantiation("Z"),
      lambda: byName.nodeType("Z"),
    ):
      with self.assertRaisesRegex(gum.NotFound, "no variable 'Z' in this model"):
        call()

  def testRowsAndSizesOutOfBounds(self):
    bn = gum.fastBN("A->X[3]")
    cn = gum.CredalNet(bn, bn)
    x = cn.idFromName("X")
    before = cn.srcCredalSets()
    vertices = [[0.2, 0.3, 0.5]]
    for name, call in {
      "setVertices": lambda: cn.setVertices("X", 2, vertices),
      "setInterval": lambda: cn.setInterval("X", 2, [0, 0, 0], [1, 1, 1]),
      "setLinearConstraints": lambda: cn.setLinearConstraints("X", 2, "P(0) <= 0.5"),
      "credalSetSpecification": lambda: cn.credalSetSpecification("X", 2),
      "linearConstraints": lambda: cn.linearConstraints("X", 2),
      "linearConstraintsToString": lambda: cn.linearConstraintsToString("X", 2),
    }.items():
      with self.subTest(method=name):
        with self.assertRaisesRegex(gum.OutOfBounds, "the CPT of 'X' has 2 rows: no row 2"):
          call()
    for message, call in {
      "1 credal sets given for 'X', whose CPT has 2 rows": lambda: cn.setAllVertices(x, [vertices]),
      "1 lower bounds and 2 upper bounds given for 'X', whose CPT has 6 values": lambda: cn.setAllIntervals(
        "X", [0], [1, 1]
      ),
      "1 lower bounds and 2 upper bounds given for 'X', which has 3 states": lambda: cn.setInterval(
        "X", 0, [0], [1, 1]
      ),
    }.items():
      with self.subTest(message=message):
        with self.assertRaisesRegex(gum.SizeError, message):
          call()
    self.assertEqual(cn.srcCredalSets(), before)

  def testEntryAsIntegerOfNumpy(self):
    bn = gum.fastBN("A->C[3]<-B[3]")
    cn, expected = gum.CredalNet(bn, bn), gum.CredalNet(bn, bn)
    vertices = [[0.2, 0.3, 0.5], [0.4, 0.4, 0.2]]
    lower, upper = [0.1, 0.2, 0.3], [0.5, 0.6, 0.7]
    constraint = "2 * P(0) <= P(1)"
    one, two = numpy.int64(1), numpy.uint8(2)
    # the row a + 2 * b, given by its index or by the values of the parents
    cn.setVertices("C", {"A": one, "B": two}, vertices)
    expected.setVertices("C", 5, vertices)
    cn.setVertices("C", one, vertices)
    expected.setVertices("C", 1, vertices)
    cn.setInterval("C", two, lower, upper)
    expected.setInterval("C", 2, lower, upper)
    cn.setLinearConstraints("C", numpy.arange(4)[3], constraint)
    expected.setLinearConstraints("C", 3, constraint)
    self.assertEqual(cn.srcCredalSets(), expected.srcCredalSets())

    for row in numpy.arange(6):
      self.assertEqual(cn.credalSetSpecification("C", row), expected.credalSetSpecification("C", int(row)))
    self.assertEqual(cn.linearConstraints("C", numpy.int32(3)), expected.linearConstraints("C", 3))
    self.assertEqual(cn.linearConstraintsToString("C", numpy.int32(3)), (constraint,))

    with self.assertRaises(TypeError):
      cn.setInterval("C", numpy.float64(1), lower, upper)

  def _constrained(self, variable, constraint):
    """The indexes of the values of the variable whose probability is at most 0.5 with this constraint."""
    bn = gum.BayesNet()
    x = bn.add(variable)
    cn = gum.CredalNet(bn, bn)
    cn.setLinearConstraints(x, 0, constraint)
    A, b, Aeq, beq = cn.linearConstraints(x, 0)
    self.assertEqual((len(A), b, Aeq, beq), (1, [0.5], [], []))

    # the text of the constraint gives the same constraint again
    again = gum.CredalNet(bn, bn)
    again.setLinearConstraints(x, 0, cn.linearConstraintsToString(x, 0))
    self.assertEqual(again.linearConstraints(x, 0), (A, b, Aeq, beq))
    return [i for i, c in enumerate(A[0]) if c == 1]

  def testLabelsInConstraintsAsText(self):
    def labels(*names):
      return gum.LabelizedVariable("X", "", list(names))

    # a label is read as it is written, with or without quotes
    for names in (
      ["-1", "0", "+1"],
      ["True", "False", "None"],
      ["0.1", "0.10", "1000.0", "1e3", "10", "1_0"],
      ["x-1", "x", "é"],
    ):
      for i, name in enumerate(names):
        for text in (f"P({name}) <= 0.5", f"P( {name} )<=0.5", f"  P('{name}') <= 0.5"):
          with self.subTest(text=text):
            self.assertEqual(self._constrained(labels(*names), text), [i])

    # these ones need the quotes
    names = ["a b", "if", "]0;1]"]
    for i, name in enumerate(names):
      with self.subTest(label=name):
        self.assertEqual(self._constrained(labels(*names), f'P("{name}") <= 0.5'), [i])
        with self.assertRaises(gum.ArgumentError):
          self._constrained(labels(*names), f"P({name}) <= 0.5")

    # a number which is not written as the label
    self.assertEqual(self._constrained(gum.IntegerVariable("X", "", [-3, 0, 3]), "P(- 3) <= 0.5"), [0])
    self.assertEqual(self._constrained(gum.IntegerVariable("X", "", [-3, 0, 3]), "P(+3) <= 0.5"), [2])
    self.assertEqual(self._constrained(labels("0.5", "1.5"), "P(1.50) <= 0.5"), [1])

    with self.assertRaises(gum.NotFound):
      self._constrained(labels("0", "1"), "P(-1) <= 0.5")

  def testUnreadableConstraintsAsText(self):
    bn = gum.fastBN("X{a|b}")
    cn = gum.CredalNet(bn, bn)
    before = cn.srcCredalSets()
    for text in (
      "P(a) <= " + "9" * 400,
      "+".join(["P(a)"] * 20000) + " <= 1",
      "-" * 20000 + "P(a) <= 1",
      "(" * 1000 + "P(a)" + ")" * 1000 + " <= 1",
      "P(a) <= \0",
      "P(a, b) <= 1",
      "P(a + b) <= 1",
    ):
      with self.subTest(text=text[:20]):
        with self.assertRaises(gum.ArgumentError):
          cn.setLinearConstraints("X", 0, text)
    self.assertEqual(cn.srcCredalSets(), before)

  def testInferencesWithErasedNodes(self):
    # the ids of the nodes are not 0..n-1 any more
    self.enterContext(gum.RandomGeneratorGuard())  # the seed of the run is given back at the end
    bn = gum.fastBN("Z->A->B->C;D->C")
    bn.erase("Z")
    cn = gum.credalNetFromBN(bn, contamination=0.1)
    self.assertEqual(cn.nodes(), bn.nodes())
    contiguous = gum.CredalNet()
    contiguous.loadGUMstring(cn.saveGUMstring())
    self.assertNotEqual(contiguous.nodes(), cn.nodes())
    for engine in (gum.CNLoopyPropagation, gum.CNGL2U, gum.CNMonteCarloSampling):
      with self.subTest(engine=engine.__name__):
        ie, expected = engine(cn), engine(contiguous)
        for e in (ie, expected):
          e.setMaxIter(100)
          e.setEvidence({"C": 1})
          gum.initRandom(10)
          e.makeInference()
        for name in cn.names():
          for low, high in zip(ie.posteriorBounds(name), expected.posteriorBounds(name)):
            self.assertListsAlmostEqual(low.tolist(), high.tolist())

  def testInferenceOnAnEmptyCredalNet(self):
    for engine in (gum.CNLoopyPropagation, gum.CNGL2U, gum.CNMonteCarloSampling):
      with self.subTest(engine=engine.__name__):
        with self.assertRaises(gum.InvalidArgument):
          engine(gum.CredalNet())

  def testLinearConstraintsToStringRoundTrip(self):
    # the text, its rows, their rendering, the rows of the rendering: the same constraints
    labels = ["low", "très haut", "01", "if", "mid"]
    bn = gum.BayesNet()
    bn.add(gum.LabelizedVariable("V", "V", labels))
    bn.cpt("V").fillWith(0.2)
    texts = [
      "2 * P(low) <= P(mid)",
      "0.1 <= P(low) <= 0.5",
      'P("très haut") >= 0.05',
      'P("01") + P("if") <= P(mid) + 0.3',
      "P(mid) >= 0",
      "0 <= P(low) + P(mid) <= 0.9",
      'P(low) + P("très haut") == 2 * P(mid)',
    ]
    cn = gum.CredalNet(bn, bn)
    cn.setLinearConstraints("V", 0, texts)
    rendered = cn.linearConstraintsToString("V", 0)
    self.assertEqual(rendered, tuple(texts))
    again = gum.CredalNet(bn, bn)
    again.setLinearConstraints("V", 0, rendered)
    self.assertEqual(again.linearConstraints("V", 0), cn.linearConstraints("V", 0))
    self.assertEqual(
      self._sortedVertices(again.srcCredalSets()[again.idFromName("V")][0]),
      self._sortedVertices(cn.srcCredalSets()[cn.idFromName("V")][0]),
    )

  def testInvalidateTensors(self):
    # the inference is not notified of the changes of its credal net: it is told by invalidateTensors
    bn = gum.fastBN("A[3]->B")
    for engine in (gum.CNMonteCarloSampling, gum.CNLoopyPropagation):
      with self.subTest(engine=engine.__name__):
        cn = gum.credalNetFromBN(bn, margin=0.05)
        ie = engine(cn)
        ie.makeInference()
        cn.setVertices("A", 0, [[0, 1, 0]])
        ie.invalidateTensors()
        with self.assertRaises(gum.OperationNotAllowed):
          ie.posteriorMin("A")
        ie.makeInference()
        self.assertEqual(ie.posteriorMin("A").tolist(), [0, 1, 0])
        self.assertEqual(ie.posteriorMax("A").tolist(), [0, 1, 0])

  def testBinarizedCNOutlivesTheEngine(self):
    # binarizedCN is a new credal net: it outlives the engine and the changes of the credal net
    cn = gum.credalNetFromBN(gum.fastBN("A[3]->B"), margin=0.05)
    ie = gum.CNGL2U(cn)
    binarized = ie.binarizedCN()
    names = binarized.names()
    cn.setVertices("A", 0, [[1, 0, 0]])
    del ie
    others = [gum.fastBN("T->Z") for _ in range(20)]
    self.assertEqual(binarized.names(), names)
    self.assertIn("A-b0", names)
    self.assertEqual(cn.names(), {"A", "B"})
    self.assertEqual(len(others), 20)

  def testDynamicExpectationsSteps(self):
    # X_t form the dynamic variable X only if the steps are exactly 0..T, otherwise each variable keeps its name
    bn = gum.fastBN("X_1[0,1]->X_2[0,1];Y_5000000[0,1];W_0{10|20}->W_1{10|20};K_0[0,2]")
    cn = gum.credalNetFromBN(bn, margin=0.05)
    ie = gum.CNLoopyPropagation(cn)
    ie.makeInference()
    for name in ("X_1", "X_2", "Y_5000000"):
      self.assertEqual(len(ie.dynamicExpectationMin(name)), 1)
    self.assertEqual(ie.dynamicExpectationMin("K"), (ie.expectationMin("K_0"),))
    for name in ("X", "Y", "K_0"):
      with self.assertRaises(gum.NotFound):
        ie.dynamicExpectationMin(name)
    self.assertEqual(len(ie.dynamicExpectationMax("W")), 2)
    self.assertAlmostEqual(ie.dynamicExpectationMax("W")[1], ie.expectationMax("W_1"))
    self.assertTrue(10 <= ie.expectationMin("W_1") <= ie.expectationMax("W_1") <= 20)

  def testDefinitionChecks(self):
    # vertices are distributions, interval bounds are brought back into [0, 1], NaN is refused
    bn = gum.fastBN("A->B")
    cn = gum.CredalNet(bn, bn)
    with self.assertRaises(gum.CPTError):
      cn.setVertices("A", 0, [[-0.5, 1.5]])
    with self.assertRaises(gum.InvalidArgument):
      cn.setInterval("A", 0, [float("nan"), 0.2], [0.9, 0.8])
    cn.setInterval("A", 0, [-0.5, 0.2], [1.5, 0.8])
    self.assertEqual(cn.minBN().cpt("A").tolist(), [0.0, 0.2])
    self.assertEqual(cn.maxBN().cpt("A").tolist(), [1.0, 0.8])
    with self.assertRaises(gum.InvalidArgument):
      cn.contaminate(2, False)
    with self.assertRaises(gum.InvalidArgument):
      cn.setLinearConstraints("A", 0, [[1, 0]], [float("inf")])


ts = unittest.TestSuite()
addTests(ts, CredalNetTestCase)
