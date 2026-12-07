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

import pyagrum.influence_diagram as gum

from .pyAgrumTestSuite import addTests, pyAgrumTestCase


class InfluenceDiagramTestCase(pyAgrumTestCase):
  def setUp(self):
    self.D1 = gum.RangeVariable("D1", "Décision 1", 2)
    self.D2 = gum.RangeVariable("D2", "Décision 2", 2)
    self.D3 = gum.RangeVariable("D3", "Décision 3", 2)
    self.D4 = gum.RangeVariable("D4", "Décision 4", 2)

    self.C1 = gum.RangeVariable("C1", "Chance 1", 2)
    self.C2 = gum.RangeVariable("C2", "Chance 2", 2)
    self.C3 = gum.RangeVariable("C3", "Chance 3", 2)
    self.C4 = gum.RangeVariable("C4", "Chance 4", 2)
    self.C5 = gum.RangeVariable("C5", "Chance 5", 2)

    self.U1 = gum.RangeVariable("U1", "Utility 1", 1)
    self.U2 = gum.RangeVariable("U2", "Utility 2", 1)

    self.diag = gum.InfluenceDiagram()

    self.diag.addChanceNode(self.C1)
    self.diag.addChanceNode(self.C2)
    self.diag.addChanceNode(self.C3)
    self.diag.addChanceNode(self.C4)
    self.diag.addChanceNode(self.C5)

    self.diag.addDecisionNode(self.D1)
    self.diag.addDecisionNode(self.D2)
    self.diag.addDecisionNode(self.D3)
    self.diag.addDecisionNode(self.D4)

    self.diag.addUtilityNode(self.U1)
    self.diag.addUtilityNode(self.U2)

    self.diag.addArc("D1", "C1")
    self.diag.addArc("C1", "C2")
    self.diag.addArc("C1", "U1")
    self.diag.addArc("C2", "D2")
    self.diag.addArc("C2", "D3")
    self.diag.addArc("D3", "C3")
    self.diag.addArc("D2", "C4")
    self.diag.addArc("C3", "C5")
    self.diag.addArc("C4", "C5")
    self.diag.addArc("C5", "U2")
    self.diag.addArc("D4", "U2")

  def testNodeType(self):
    self.assertTrue(self.diag.isDecisionNode("D1"))
    self.assertTrue(self.diag.isDecisionNode("D2"))
    self.assertTrue(self.diag.isDecisionNode("D3"))
    self.assertTrue(self.diag.isDecisionNode("D4"))

    self.assertTrue(self.diag.isChanceNode("C1"))
    self.assertTrue(self.diag.isChanceNode("C2"))
    self.assertTrue(self.diag.isChanceNode("C3"))
    self.assertTrue(self.diag.isChanceNode("C4"))
    self.assertTrue(self.diag.isChanceNode("C5"))

    self.assertTrue(self.diag.isUtilityNode("U2"))
    self.assertTrue(self.diag.isUtilityNode("U1"))

    self.assertFalse(self.diag.isChanceNode("D1"))
    self.assertFalse(self.diag.isChanceNode("U1"))
    self.assertFalse(self.diag.isDecisionNode("C1"))
    self.assertFalse(self.diag.isDecisionNode("U1"))
    self.assertFalse(self.diag.isUtilityNode("C1"))
    self.assertFalse(self.diag.isUtilityNode("D1"))

    self.assertEqual(self.diag.chanceNodeSize(), 5)
    self.assertEqual(self.diag.decisionNodeSize(), 4)
    self.assertEqual(self.diag.utilityNodeSize(), 2)

  def testCopyInfluenceDiagram(self):
    newone = gum.InfluenceDiagram(self.diag)

    self.assertEqual(newone.chanceNodeSize(), 5)
    self.assertEqual(newone.decisionNodeSize(), 4)
    self.assertEqual(newone.utilityNodeSize(), 2)

    for t, h in self.diag.arcs():
      self.assertTrue(newone.dag().existsArc(t, h))

    for i in self.diag.nodes():
      self.assertEqual(self.diag.variable(i).__str__(), newone.variable(i).__str__())

  def testBugInference(self):
    tst_id = gum.fastID("c1<-c->$u<-*d")

    tst_id.cpt("c").fillWith([0.5, 0.5])

    tst_id.cpt("c1")[{"c": 0}] = [1, 0]
    tst_id.cpt("c1")[{"c": 1}] = [0, 1]

    tst_id.utility("u")[{"c": 0, "d": 0}] = [10]
    tst_id.utility("u")[{"c": 0, "d": 1}] = [21]
    tst_id.utility("u")[{"c": 1, "d": 0}] = [100]
    tst_id.utility("u")[{"c": 1, "d": 1}] = [200]

    ie = gum.ShaferShenoyLIMIDInference(tst_id)
    ie.makeInference()
    self.assertEqual(ie.optimalDecision("d"), gum.Tensor().add(tst_id.variableFromName("d")).fillWith([0, 1]))
    self.assertEqual(ie.MEU()["mean"], 110.5)

  def testBugInferenceWithEvidence(self):
    tst_id = gum.fastID("c1<-c->$u<-*d")

    tst_id.cpt("c").fillWith([0.5, 0.5])

    tst_id.cpt("c1")[{"c": 0}] = [1, 0]
    tst_id.cpt("c1")[{"c": 1}] = [0, 1]

    tst_id.utility("u")[{"c": 0, "d": 0}] = [10]
    tst_id.utility("u")[{"c": 0, "d": 1}] = [21]
    tst_id.utility("u")[{"c": 1, "d": 0}] = [100]
    tst_id.utility("u")[{"c": 1, "d": 1}] = [200]

    ie = gum.ShaferShenoyLIMIDInference(tst_id)
    ie.setEvidence({"c": 0})
    ie.makeInference()
    self.assertEqual(ie.optimalDecision("d"), gum.Tensor().add(tst_id.variableFromName("d")).fillWith([0, 1]))
    self.assertEqual(ie.MEU()["mean"], 21)

    ie = gum.ShaferShenoyLIMIDInference(tst_id)
    ie.setEvidence({"c": 1})
    ie.makeInference()
    self.assertEqual(ie.optimalDecision("d"), gum.Tensor().add(tst_id.variableFromName("d")).fillWith([0, 1]))
    self.assertEqual(ie.MEU()["mean"], 200)

  def testBugInferenceWithEvidenceWithSemiFastSyntax(self):
    tst_id = gum.InfluenceDiagram()
    tst_id.addVariables(["c1", "c", "$u", "*d"])
    tst_id.addArcs([("c", "c1"), ("c", "u"), ("d", "u")])

    tst_id.cpt("c").fillWith([0.5, 0.5])

    tst_id.cpt("c1")[{"c": 0}] = [1, 0]
    tst_id.cpt("c1")[{"c": 1}] = [0, 1]

    tst_id.utility("u")[{"c": 0, "d": 0}] = [10]
    tst_id.utility("u")[{"c": 0, "d": 1}] = [21]
    tst_id.utility("u")[{"c": 1, "d": 0}] = [100]
    tst_id.utility("u")[{"c": 1, "d": 1}] = [200]

    ie = gum.ShaferShenoyLIMIDInference(tst_id)
    ie.setEvidence({"c": 0})
    ie.makeInference()
    self.assertEqual(ie.optimalDecision("d"), gum.Tensor().add(tst_id.variableFromName("d")).fillWith([0, 1]))
    self.assertEqual(ie.MEU()["mean"], 21)

    ie = gum.ShaferShenoyLIMIDInference(tst_id)
    ie.setEvidence({"c": 1})
    ie.makeInference()
    self.assertEqual(ie.optimalDecision("d"), gum.Tensor().add(tst_id.variableFromName("d")).fillWith([0, 1]))
    self.assertEqual(ie.MEU()["mean"], 200)

  def testToFast(self):
    model = gum.fastID("*A->B->$C<-*D->E;F[3]->$G;*H->I{a|b|c};X")
    model2 = gum.fastID(model.toFast())
    self.assertEqual(model.names(), model2.names())
    for _, n in model:
      self.assertEqual(model.isChanceNode(n), model2.isChanceNode(n))
      self.assertEqual(model.isUtilityNode(n), model2.isUtilityNode(n))
      self.assertEqual(model.isDecisionNode(n), model2.isDecisionNode(n))
      self.assertEqual(model.variable(n).toFast(), model2.variable(n).toFast())
      self.assertEqual(
        {model.variable(i).name() for i in model.parents(n)}, {model2.variable(i).name() for i in model2.parents(n)}
      )

  def testVariableKeepsTheModelAlive(self):
    import gc

    # on a temporary model, the variable, the CPT and the utility keep the model alive
    for obj in (
      gum.fastID("A[3]->*D").variable("A"),
      gum.fastID("A[3]->*D").cpt("A"),
      gum.fastID("A[3]->$U").utility("U"),
    ):
      gc.collect()
      self.assertEqual(obj.domainSize(), 3)

  def testQuotedNamesRoundTrip(self):
    model = gum.fastID("'my state'->*'my decision'->$'my utility'<-'X-ray';*'my decision'->'X-ray'")
    self.assertTrue(model.isDecisionNode(model.idFromName("my decision")))
    self.assertTrue(model.isUtilityNode(model.idFromName("my utility")))
    model2 = gum.fastID(model.toFast())
    self.assertEqual(set(model.names()), set(model2.names()))
    for name in model.names():
      n, n2 = model.idFromName(name), model2.idFromName(name)
      self.assertEqual(model.isDecisionNode(n), model2.isDecisionNode(n2))
      self.assertEqual(model.isUtilityNode(n), model2.isUtilityNode(n2))
      self.assertEqual(
        {model.variable(i).name() for i in model.parents(n)}, {model2.variable(i).name() for i in model2.parents(n2)}
      )

  def testGetDecisionGraph(self):
    # *D1->C1->*D2: D1 is decision-ancestor of D2 via chance node C1; *D3 isolated
    id_ = gum.fastID("*D1->C1->*D2->$U;*D3->$U2")
    dg = id_.getDecisionGraph()
    self.assertIsInstance(dg, gum.DAG)
    self.assertEqual(dg.size(), 3)
    self.assertEqual(dg.sizeArcs(), 1)
    d1, d2, d3 = id_.idFromName("D1"), id_.idFromName("D2"), id_.idFromName("D3")
    self.assertTrue(dg.existsNode(d1))
    self.assertTrue(dg.existsNode(d2))
    self.assertTrue(dg.existsNode(d3))
    self.assertTrue(dg.existsArc(d1, d2))

  def testConnectedComponents(self):
    # A->B connected, *C isolated decision, $D isolated utility: 3 components
    id_ = gum.fastID("A->B;*C;$D")
    self.assertEqual(id_.connectedComponentsCount(), 3)
    ccl = id_.connectedComponentsList()
    self.assertEqual(len(ccl), 3)
    sizes = sorted(len(s) for s in ccl.values())
    self.assertEqual(sizes, [1, 1, 2])

    cc = id_.connectedComponents()
    self.assertEqual(cc[id_.idFromName("A")], cc[id_.idFromName("B")])
    self.assertNotEqual(cc[id_.idFromName("A")], cc[id_.idFromName("C")])
    self.assertNotEqual(cc[id_.idFromName("A")], cc[id_.idFromName("D")])

    # Connect everything: 1 component
    id2 = gum.fastID("A->B->$C<-*D")
    self.assertEqual(id2.connectedComponentsCount(), 1)
    ccl2 = id2.connectedComponentsList()
    self.assertEqual(len(ccl2), 1)
    self.assertEqual(set(list(ccl2.values())[0]), set(id2.nodes()))

  def testReversePartialOrder(self):
    # two decisions with no order between them: same level
    id_ = gum.fastID("c1<-c->$u<-*d;*e->$u")
    ie = gum.ShaferShenoyLIMIDInference(id_)
    self.assertEqual(ie.reversePartialOrder(), [{id_.idFromName("d"), id_.idFromName("e")}])

    # d1 is observed before d2: d2 comes first in the reverse order
    id_ = gum.fastID("*d1->c->*d2->$u<-c")
    ie = gum.ShaferShenoyLIMIDInference(id_)
    self.assertEqual(ie.reversePartialOrder(), [{id_.idFromName("d2")}, {id_.idFromName("d1")}])

  def testNoForgettingAssumptionWithNamesOrIds(self):
    diag = gum.fastID("A->*D1->$U<-*D2<-B")
    d1, d2 = diag.idFromName("D1"), diag.idFromName("D2")
    for order in (["D1", "D2"], [d1, d2], [d1, "D2"], (d1, d2)):
      ie = gum.ShaferShenoyLIMIDInference(diag)
      self.assertFalse(ie.isSolvable())
      ie.addNoForgettingAssumption(order)
      self.assertTrue(ie.hasNoForgettingAssumption())
      self.assertTrue(ie.isSolvable())
      self.assertEqual(ie.reversePartialOrder(), [{d2}, {d1}])

    ie = gum.ShaferShenoyLIMIDInference(diag)
    ie.addNoForgettingAssumption([d2, "D1"])
    self.assertEqual(ie.reversePartialOrder(), [{d1}, {d2}])

    ie = gum.ShaferShenoyLIMIDInference(diag)
    with self.assertRaises(gum.GumTypeError):
      ie.addNoForgettingAssumption(["A", "D2"])
    with self.assertRaises(gum.SizeError):
      ie.addNoForgettingAssumption([d1])
    with self.assertRaises(gum.NotFound):
      ie.addNoForgettingAssumption([d1, 99])
    with self.assertRaises(gum.NotFound):
      ie.addNoForgettingAssumption(["D1", "Z"])
    self.assertFalse(ie.hasNoForgettingAssumption())

  def testNamesFromIds(self):
    id_ = gum.fastID("*D->$U<-C")
    self.assertEqual(id_.namesFromIds(id_.parents("U")), {"D", "C"})
    self.assertEqual(id_.idsFromNames(["U", "D"]), [1, 0])
    with self.assertRaises(gum.NotFound):
      id_.namesFromIds(9)
    with self.assertRaises(gum.NotFound):
      id_.idsFromNames("Z")

  def testUnknownExtension(self):
    with self.assertRaises(gum.InvalidArgument):
      gum.loadID("model.foo")
    with self.assertRaises(gum.InvalidArgument):
      gum.saveID(gum.fastID("A->*D->$U"), "model.foo")

  def testIndependenceByIdOrName(self):
    diag = gum.fastID("A->*D->$U;A->U")
    a, d, u = (diag.idFromName(n) for n in "ADU")
    self.assertFalse(diag.isIndependent("A", "U", "D"))
    self.assertFalse(diag.isIndependent(a, ["U"], [d]))
    self.assertFalse(diag.isIndependent("A", "D"))
    self.assertEqual(diag.minimalCondSet("U", [a, "D"]), {a, d})
    self.assertEqual(diag.minimalCondSet(u, ["A", "D"]), {a, d})
    with self.assertRaises(gum.NotFound):
      diag.isIndependent("A", "Z", "D")

  @staticmethod
  def _pigBreeding(n):
    """The pig breeding problem of Lauritzen and Nilsson (2001) over n months."""
    proto = "h1{ill|healthy}"
    for i in range(1, n):
      proto += (
        f";h{i}->t{i}{{positive|negative}}->*d{i}{{treat|pass}}->$c{i};d{i}->h{i + 1}{{ill|healthy}};h{i}->h{i + 1}"
      )
    proto += f";h{n}->$v"
    diag = gum.fastID(proto)
    diag.cpt("h1").fillWith([0.1, 0.9])
    for i in range(1, n):
      diag.cpt(f"t{i}")[{f"h{i}": "ill"}] = [0.8, 0.2]
      diag.cpt(f"t{i}")[{f"h{i}": "healthy"}] = [0.1, 0.9]
      h = diag.cpt(f"h{i + 1}")
      h[{f"h{i}": "ill", f"d{i}": "treat"}] = [0.5, 0.5]
      h[{f"h{i}": "ill", f"d{i}": "pass"}] = [0.9, 0.1]
      h[{f"h{i}": "healthy", f"d{i}": "treat"}] = [0.1, 0.9]
      h[{f"h{i}": "healthy", f"d{i}": "pass"}] = [0.2, 0.8]
      diag.utility(f"c{i}")[{f"d{i}": "treat"}] = -100
      diag.utility(f"c{i}")[{f"d{i}": "pass"}] = 0
    diag.utility("v")[{f"h{n}": "ill"}] = 300
    diag.utility("v")[{f"h{n}": "healthy"}] = 1000
    return diag

  def testPigBreedingAsInfluenceDiagramOrLIMID(self):
    diag = self._pigBreeding(4)

    ie = gum.ShaferShenoyLIMIDInference(diag)
    self.assertTrue(ie.implicitNoForgetting())
    self.assertTrue(ie.isSolvable())
    ie.makeInference()
    self.assertAlmostEqual(ie.MEU()["mean"], 729.225, places=6)

    # each decision only knows the current test: not soluble, local maximum (here the optimum)
    ie = gum.ShaferShenoyLIMIDInference(diag)
    ie.setImplicitNoForgetting(False)
    self.assertFalse(ie.implicitNoForgetting())
    self.assertFalse(ie.isSolvable())
    ie.makeInference()
    self.assertAlmostEqual(ie.MEU()["mean"], 726.8121, places=6)
    self.assertEqual(ie.optimalDecision("d1")[{"t1": "positive", "d1": "treat"}], 0)
    self.assertEqual(ie.optimalDecision("d2")[{"t2": "positive", "d2": "treat"}], 1)
    self.assertEqual(ie.optimalDecision("d2")[{"t2": "negative", "d2": "treat"}], 0)

    # an explicit order is applied even without the implicit no-forgetting
    ie.addNoForgettingAssumption(["d1", "d2", "d3"])
    self.assertTrue(ie.isSolvable())
    ie.makeInference()
    self.assertAlmostEqual(ie.MEU()["mean"], 729.225, places=6)

  def testNonSolubleLIMIDIsSolved(self):
    diag = gum.fastID("A->*D1->$U<-*D2<-B")
    ie = gum.ShaferShenoyLIMIDInference(diag)
    self.assertFalse(ie.isSolvable())
    ie.makeInference()
    for d in ("D1", "D2"):
      self.assertAlmostEqual(ie.posterior(d).sum(), 1.0)

  def testExactRoundTripOfEveryFormat(self):
    # values that 6 significant digits or a float do not keep
    diag = gum.fastID("*D->C{a|b|c}->$U<-D")
    diag.cpt("C").fillWith([1 / 3, 1 / 7, 1 - 1 / 3 - 1 / 7, 1e-12, 1e-300, 1 - 1e-12])
    diag.utility("U").fillWith([1 / 3, -2 / 7, 1e-12, 1e300, -1e-300, 123456.789012345])
    with tempfile.TemporaryDirectory() as tmp:
      for ext in ("bifxml", "jgum", "bgum", "pkl"):
        with self.subTest(ext=ext):
          filename = os.path.join(tmp, f"precision.{ext}")
          gum.saveID(diag, filename)
          read = gum.loadID(filename)
          self.assertEqual(read.cpt("C").tolist(), diag.cpt("C").tolist())
          self.assertEqual(read.utility("U").tolist(), diag.utility("U").tolist())


ts = unittest.TestSuite()
addTests(ts, InfluenceDiagramTestCase)
