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

import os
import tempfile
import unittest

import pyagrum.credal_net as gum

from .pyAgrumTestSuite import addTests, pyAgrumTestCase


class CredalNetTestCase(pyAgrumTestCase):
  def _manualCredalNet(self):
    cn = gum.CredalNet()
    a = cn.addVariable("A", 2)
    b = cn.addVariable("B", 2)
    cn.addArc(a, b)
    cn.setCPTs(a, [[[0.2, 0.8], [0.6, 0.4]]])
    cn.setCPTs(b, [[[0.1, 0.9]], [[0.3, 0.7], [0.5, 0.5]]])
    return cn, a, b

  def testSetCPTsAndSrcCpt(self):
    cn, a, b = self._manualCredalNet()
    src = cn.credalNet_srcCpt()
    self.assertIsInstance(src, dict)
    self.assertEqual(set(src.keys()), {a, b})
    self.assertEqual(src[a], [[[0.2, 0.8], [0.6, 0.4]]])
    self.assertEqual(src[b], [[[0.1, 0.9]], [[0.3, 0.7], [0.5, 0.5]]])

  def testSetCPT(self):
    cn = gum.CredalNet()
    a = cn.addVariable("A", 2)
    b = cn.addVariable("B", 2)
    cn.addArc(a, b)
    # by index of the instantiation of the parents
    cn.setCPT(b, 1, [[0.3, 0.7], (0.5, 0.5)])
    # by instantiation (only the parents matter)
    inst = gum.Instantiation(cn.src_bn().cpt(b))
    inst.chgVal("A", 0)
    cn.setCPT(b, inst, ((0.1, 0.9),))
    self.assertEqual(cn.credalNet_srcCpt()[b], [[[0.1, 0.9]], [[0.3, 0.7], [0.5, 0.5]]])

  def testSetCPTInvalidArguments(self):
    cn = gum.CredalNet()
    a = cn.addVariable("A", 2)
    for bad in ([0.5, 0.5], [["x", "y"]], "ab"):
      with self.subTest(bad=bad), self.assertRaises(TypeError):
        cn.setCPT(a, 0, bad)
    with self.assertRaises(gum.SizeError):
      cn.setCPT(a, 0, [[0.2, 0.3, 0.5]])
    cn.setCPT(a, 0, [[0.5, 0.5]])
    with self.assertRaises(gum.DuplicateElement):
      cn.setCPT(a, 0, [[0.2, 0.8]])

  def testSetCPTsAcceptsTuples(self):
    cn = gum.CredalNet()
    a = cn.addVariable("A", 2)
    cn.setCPTs(a, (((0.25, 0.75),),))
    self.assertEqual(cn.credalNet_srcCpt()[a], [[[0.25, 0.75]]])

  def testSetCPTsInvalidArguments(self):
    for bad in ("abc", 3, [[["x", "y"]]]):
      cn = gum.CredalNet()
      a = cn.addVariable("A", 2)
      with self.assertRaises(TypeError):
        cn.setCPTs(a, bad)

    cn = gum.CredalNet()
    a = cn.addVariable("A", 2)
    with self.assertRaises(gum.CPTError):
      cn.setCPTs(a, [[[0.5, 0.6]]])
    with self.assertRaises(gum.SizeError):
      cn.setCPTs(a, [[[0.2, 0.3, 0.5]]])

  def testCurrentCptFromBNs(self):
    bn = gum.fastBN("A->B")
    cn = gum.CredalNet(bn, bn)
    cn.intervalToCredal()
    a, b = bn.idFromName("A"), bn.idFromName("B")
    cur = cn.credalNet_currentCpt()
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
    cn.intervalToCredal()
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
    cn.intervalToCredal()
    cn.computeBinaryCPTMinMax()
    ie = gum.CNLoopyPropagation(cn)
    ie.addEvidence("B", 1)
    with self.assertRaises(gum.IncompatibleEvidence):
      ie.makeInference()

  def testMonteCarloSamplingKeepsTheUserCriteria(self):
    bn = gum.fastBN("A->B")
    bnmin, bnmax = gum.BayesNet(bn), gum.BayesNet(bn)
    bnmin.cpt("A").fillWith([0.2, 0.6])
    bnmax.cpt("A").fillWith([0.4, 0.8])
    bnmin.cpt("B")[:] = [[0.1, 0.7], [0.5, 0.3]]
    bnmax.cpt("B")[:] = [[0.3, 0.9], [0.7, 0.5]]
    cn = gum.CredalNet(bnmin, bnmax)
    cn.intervalToCredal()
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

  def testFillConstraintsByName(self):
    bn = gum.fastBN("A->B")
    byId, byName = gum.CredalNet(bn, bn), gum.CredalNet(bn, bn)
    a, b = bn.idFromName("A"), bn.idFromName("B")
    byId.fillConstraints(a, [0.1, 0.6], [0.4, 0.9])
    byId.fillConstraint(b, 0, [0.2, 0.7], [0.3, 0.8])
    byName.fillConstraints("A", [0.1, 0.6], [0.4, 0.9])
    byName.fillConstraint("B", 0, [0.2, 0.7], [0.3, 0.8])
    byId.intervalToCredal()
    byName.intervalToCredal()
    self.assertEqual(str(byName), str(byId))
    with self.assertRaises(gum.NotFound):
      byName.fillConstraints("Z", [0.1, 0.6], [0.4, 0.9])

  def testSyntaxErrorInFile(self):
    # the errors of the BIF reader used to be ignored (the parser recovers and the network seemed complete)
    broken = "network N {}\nvariable A {\n type discrete[2] {0, 1};\n}\nvariable B\n type discrete[2] {0, 1};\n}\n"
    with tempfile.TemporaryDirectory() as tmp:
      path = os.path.join(tmp, "broken.bif")
      with open(path, "w", encoding="utf-8") as f:
        f.write(broken)
      with self.assertRaises(gum.FatalError):
        gum.CredalNet(path, path)

  def testSaveInferenceIsDeprecated(self):
    bn = gum.fastBN("A->B")
    cn = gum.CredalNet(bn, gum.BayesNet(bn))
    cn.intervalToCredal()
    cn.computeBinaryCPTMinMax()
    ie = gum.CNLoopyPropagation(cn)
    ie.makeInference()
    with tempfile.TemporaryDirectory() as tmp:
      with self.assertWarnsRegex(DeprecationWarning, "deprecated after 3.5.0") as w:
        ie.saveInference(os.path.join(tmp, "marginals.txt"))
      self.assertEqual(w.filename, __file__)  # the warning designates the call of the user
      self.assertTrue(os.path.exists(os.path.join(tmp, "marginals.res")))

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


ts = unittest.TestSuite()
addTests(ts, CredalNetTestCase)
