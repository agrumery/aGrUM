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

import contextlib
import gc
import io
import unittest

import pyagrum as gum
import pyagrum.ctbn as ct

from .pyAgrumTestSuite import addTests, pyAgrumTestCase


class TestCtbnModel(pyAgrumTestCase):
  def testCimTensorsOutliveTheCtbn(self):
    # the variables of the CIMs are clones owned by the CTBN: what the CIMs give keeps them alive
    def tensors():
      ctbn = ct.CTBN()
      ctbn.add(gum.LabelizedVariable("A", "", ["0", "1"]))
      ctbn.add(gum.LabelizedVariable("B", "", ["0", "1", "2"]))
      ctbn.addArc("A", "B")
      cim = ctbn.CIM("B")
      res = {
        "asTensor": cim.asTensor(),
        "getTensor": cim.getTensor(),
        "extract": cim.extract({ct.CIM.varI("B"): 0}).asTensor(),
        "amalgamate": (ctbn.CIM("A") * cim).asTensor(),
      }
      return res, {name: t.names for name, t in res.items()}

    computed, expected = tensors()
    gc.collect()
    labels = [str(j) for j in range(7)]
    _ = [gum.LabelizedVariable(f"other{i}", "", labels) for i in range(1000)]  # reuses the memory of freed variables
    self.assertEqual({name: t.names for name, t in computed.items()}, expected)
    self.assertEqual(len(expected["extract"]), len(expected["asTensor"]) - 1)

  def testCimFromStatsOfATemporaryTrajectory(self):
    data = {0: [(0.0, "A", "a0"), (1.0, "A", "a1"), (3.0, "A", "a0")]}
    T, M = ct.Trajectory(data).computeStats("A", [])
    gc.collect()
    cim = ct.computeCIMFromStats("A", M, T)
    self.assertEqual(set(cim.names), {ct.CIM.varI("A"), ct.CIM.varJ("A")})

  def testCtbn1(self):
    ctbn1 = ct.CTBN()
    A = gum.LabelizedVariable("A", "A", ["a0", "a1", "a2"])
    B = gum.LabelizedVariable("B", "B", ["b0", "b1", "b2"])
    C = gum.LabelizedVariable("C", "C", ["c0", "c1", "c2"])
    ctbn1.add(A)
    ctbn1.add(B)
    ctbn1.add(C)
    self.assertSetEqual(set(["A", "B", "C"]), set(ctbn1.names()))
    self.assertSetEqual(set([A, B, C]), set(ctbn1.variables()))

    ctbn1.addArc("A", "B")
    ctbn1.addArc("B", "C")
    self.assertSetEqual(set([(0, 1), (1, 2)]), ctbn1.arcs())
    self.assertIn("B", ctbn1.CIM("C").varNames)  # is B in C's cim ?

    ctbn1.eraseArc("B", "C")
    self.assertNotIn((1, 2), ctbn1.arcs())
    self.assertNotIn("B", ctbn1.CIM(2).varNames)  # was B removed from C's cim?

    self.assertEqual(0, ctbn1.node("A"))
    self.assertEqual(1, ctbn1.node("B"))
    self.assertEqual(2, ctbn1.node("C"))

    self.assertTupleEqual(ctbn1.labels("A"), ("a0", "a1", "a2"))

    self.assertTrue(A == ctbn1.variable("A"))
    self.assertTrue(B == ctbn1.variable("B"))
    self.assertTrue(C == ctbn1.variable("C"))
    self.assertSetEqual(set([A, B, C]), set(ctbn1.variables()))
    self.assertListEqual([0, 1, 2], ctbn1.nodes())
    self.assertListEqual(["A", "B", "C"], ctbn1.names())
    self.assertSetEqual(set([0]), ctbn1.parents("B"))
    self.assertSetEqual(set(), ctbn1.parents("C"))
    self.assertListEqual(["A"], ctbn1.parentNames("B"))
    self.assertListEqual([], ctbn1.parentNames("C"))
    self.assertSetEqual(set([1]), ctbn1.children("A"))
    self.assertListEqual(["B"], ctbn1.childrenNames("A"))
    self.assertTrue(ctbn1.equals(ctbn1))

    with self.assertRaises(ValueError):
      ctbn1.add(None)
    with self.assertRaises(gum.InvalidArgument):
      ctbn1.add(gum.LabelizedVariable("", "", ["0", "1"]))
    with self.assertRaises(NameError):
      ctbn1.add(gum.LabelizedVariable("A", "A", ["0", "1"]))
    with self.assertRaises(gum.NotFound):
      ctbn1.addArc("A", "D")
    with self.assertRaises(gum.NotFound):
      ctbn1.eraseArc("E", "F")
    with self.assertRaises(gum.NotFound):
      ctbn1.name(5)
    with self.assertRaises(gum.NotFound):
      ctbn1.node("E")
    with self.assertRaises(gum.NotFound):
      ctbn1.labels(7)
    with self.assertRaises(gum.NotFound):
      ctbn1.variable(7)
    with self.assertRaises(gum.NotFound):
      ctbn1.parents(7)
    with self.assertRaises(gum.NotFound):
      ctbn1.parentNames(7)

  def testCtbn2(self):
    n = 10
    parMax = 3
    modal = 3
    valueRange = (0.5, 1.5)

    ctbn2 = ct.randomCTBN(valueRange, n, parMax, modal)
    v = ctbn2.variable(0)
    v_i = ctbn2.CIM(0).findVar(ct.CIM.varI(v.name()))
    v_j = ctbn2.CIM(0).findVar(ct.CIM.varJ(v.name()))
    P1 = ctbn2.CIM(0)._pot
    I1 = gum.Instantiation(P1)
    I2 = gum.Instantiation()
    I2.add(v_j)

    # Number of nodes check
    self.assertEqual(len(ctbn2.nodes()), n)
    # number of labels check
    self.assertEqual(len(v.labels()), modal)

    # value range check
    I1.setFirst()
    while not I1.end():
      if I1.val(v_i) != I1.val(v_j):
        self.assertTrue(valueRange[0] <= P1.get(I1) <= valueRange[1])
      I1.inc()

    # diagonal coefficient equals sum of line coefficients check
    I1.setFirst()
    while not I1.end():
      I2.setFirst()
      sumCim = 0.0
      while not I2.end():
        I1.setVals(I2)
        sumCim += P1.get(I1)
        I2.inc()
      self.assertAlmostEqual(sumCim, 0.0)
      I1.incOut(I2)

    # number of parents check
    for v in ctbn2.variables():
      self.assertTrue(len(ctbn2.parents(v.name())) <= modal)

  def testToDotResolvesAdaptiveFontColor(self):
    ctbn = ct.randomCTBN((0.5, 1.5), 3, 2, 2)
    gum.config.push()
    try:
      gum.config["ctbn", "nodeFgColor"] = "adaptive"
      self.assertNotIn("adaptive", ctbn.toDot())
    finally:
      gum.config.pop()

  def testRandomCTBNIsReproducible(self):
    # randomCTBN draws with the generator of pyAgrum; the seed comes from the generator, so that the run stays
    # driven by core.randomSeed (never 0, the clock)
    with gum.RandomGeneratorGuard():  # the seed of the run is given back at the end
      seed = gum.randomValue(2**31 - 1) + 1
      models = []
      for _ in range(2):
        gum.initRandom(seed)
        models.append(ct.randomCTBN((0.5, 1.5), n=5, parMax=2, modal=3))
    first, second = models
    self.assertEqual(sorted(first.arcs()), sorted(second.arcs()))
    for name in first.names():
      self.assertEqual(first.CIM(name).asTensor().tolist(), second.CIM(name).asTensor().tolist())

  def testRandomCTBNWithOneVariable(self):
    ctbn = ct.randomCTBN((0.5, 1.5))
    self.assertEqual(ctbn.names(), ["V1"])
    self.assertEqual(len(ctbn.arcs()), 0)

  def testEqualsIsSilent(self):
    def model(names, arcs):
      ctbn = ct.CTBN()
      for name in names:
        ctbn.add(gum.LabelizedVariable(name, name, ["0", "1"]))
      for tail, head in arcs:
        ctbn.addArc(tail, head)
      return ctbn

    ref = model("AB", [("A", "B")])
    out = io.StringIO()
    with contextlib.redirect_stdout(out):
      self.assertTrue(ref.equals(model("AB", [("A", "B")])))
      self.assertFalse(ref.equals(model("ABC", [("A", "B")])))  # other nodes
      self.assertFalse(ref.equals(model("AB", [])))  # other arcs
      self.assertFalse(ref.equals(model("AC", [("A", "C")])))  # other names
      self.assertFalse(ref.equals(model("AB", [("B", "A")])))  # other orientation
    self.assertEqual(out.getvalue(), "")


ts = unittest.TestSuite()
addTests(ts, TestCtbnModel)
