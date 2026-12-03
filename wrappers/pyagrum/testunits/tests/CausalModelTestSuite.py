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

import pyagrum.causal_model as gum

from .pyAgrumTestSuite import addTests, pyAgrumTestCase


class TestCausalModel(pyAgrumTestCase):
  def test_tobacco1(self):
    obs1 = gum.fastBN("Smoking->Cancer")
    obs1.cpt("Smoking")[:] = [0.6, 0.4]
    obs1.cpt("Cancer")[{"Smoking": 0}] = [0.9, 0.1]
    obs1.cpt("Cancer")[{"Smoking": 1}] = [0.7, 0.3]

    modele1 = gum.CausalModel(obs1)
    _, pot, _ = gum.causalImpact(modele1, on="Cancer", doing="Smoking")  # when doing is 1
    p = gum.Tensor(obs1.cpt("Cancer")).fillWith(pot)  # pot potential with the variables of obs1.cpt("Cancer")
    self.assertEqual(p, obs1.cpt("Cancer"))

    modele2 = gum.CausalModel(obs1, [("Genotype", ["Smoking", "Cancer"])])
    _, pot, _ = gum.causalImpact(modele2, on="Cancer", doing={"Smoking"}, values={"Smoking": 1})
    margCancer = (obs1.cpt("Smoking") * obs1.cpt("Cancer")).sumOut(["Smoking"])
    p = gum.Tensor(margCancer).fillWith(pot)  # pot potential with the variables of margCancer
    self.assertEqual(p, margCancer)

    modele3 = gum.CausalModel(obs1, [("Genotype", ["Smoking", "Cancer"])], True)
    _, pot, _ = gum.causalImpact(modele3, on="Cancer", doing={"Smoking"}, values={"Smoking": 1})
    self.assertIsNone(pot)

  def test_tobacco2(self):
    obs2 = gum.fastBN("Smoking->Tar->Cancer;Smoking->Cancer")
    obs2.cpt("Smoking")[:] = [0.6, 0.4]
    obs2.cpt("Tar")[{"Smoking": 0}] = [0.9, 0.1]
    obs2.cpt("Tar")[{"Smoking": 1}] = [0.7, 0.3]
    obs2.cpt("Cancer")[{"Tar": 0, "Smoking": 0}] = [0.9, 0.1]
    obs2.cpt("Cancer")[{"Tar": 1, "Smoking": 0}] = [0.8, 0.2]
    obs2.cpt("Cancer")[{"Tar": 0, "Smoking": 1}] = [0.7, 0.3]
    obs2.cpt("Cancer")[{"Tar": 1, "Smoking": 1}] = [0.6, 0.4]

    modele4 = gum.CausalModel(obs2, [("Genotype", ["Smoking", "Cancer"])])

    # from formula : \sum_{ Tar  }{ P(Tar\mid Smoking) \cdot
    #                               \sum_{ Smoking'  }{ P(Cancer\mid Smoking',Tar) \cdot P(Smoking') }
    #                             }
    margCancer = (obs2.cpt("Cancer") * obs2.cpt("Smoking")).sumOut(["Smoking"])
    margCancer = (margCancer * obs2.cpt("Tar")).sumOut(["Tar"])

    _, pot, _ = gum.causalImpact(modele4, on="Cancer", doing="Smoking")  # when smoking=1
    p = gum.Tensor(margCancer).fillWith(pot)  # pot potential with the variables of margCancer
    self.assertEqual(p, margCancer)

  def test_simpson(self):
    m1 = gum.fastBN("Gender->Drug->Patient;Gender->Patient")

    # Gender = 0 == male
    # Gender = 1 == female

    # Drug == 0 - not taking the Drug
    # Drug == 1 - taking the Drug

    # Patient = 0 -- not healed
    # Patient = 1 - healed

    m1.cpt("Gender")[:] = [0.5, 0.5]
    m1.cpt("Drug")[:] = [
      [0.25, 0.75],  # Gender=0
      [0.75, 0.25],
    ]  # Gender=1

    m1.cpt("Patient")[{"Drug": 0, "Gender": 0}] = [0.2, 0.8]  # No Drug, Male -> healed in 0.8 of cases
    # No Drug, Female -> healed in 0.4 of cases
    m1.cpt("Patient")[{"Drug": 0, "Gender": 1}] = [0.6, 0.4]
    m1.cpt("Patient")[{"Drug": 1, "Gender": 0}] = [0.3, 0.7]  # Drug, Male -> healed 0.7 of cases
    m1.cpt("Patient")[{"Drug": 1, "Gender": 1}] = [0.8, 0.2]  # Drug, Female -> healed in 0.2 of cases

    d1 = gum.CausalModel(m1)

    # from formula : \sum_{ Gender  }{ P(Patient\mid Drug,Gender) \cdot P(Gender) }
    margPatient = (m1.cpt("Patient") * m1.cpt("Gender")).sumOut(["Gender"])

    lat, pot, expl = gum.causalImpact(d1, on="Patient", doing={"Drug"})  # when drug=1
    p = gum.Tensor(margPatient).fillWith(pot)  # pot potential with the variables of margPatient
    self.assertEqual(p, margPatient)

  def test_CRAN1(self):
    bn = gum.fastBN("w->x->z->y;w->z")

    bn.cpt("w")[:] = [0.5, 0.5]

    bn.cpt("x")[:] = [[0.4, 0.6], [0.3, 0.7]]

    bn.cpt("z")[{"w": 0, "x": 0}] = [0.2, 0.8]
    bn.cpt("z")[{"w": 0, "x": 1}] = [0.1, 0.9]
    bn.cpt("z")[{"w": 1, "x": 0}] = [0.4, 0.6]
    bn.cpt("z")[{"w": 1, "x": 1}] = [0.5, 0.5]

    bn.cpt("y")[:] = [[0.1, 0.9], [0.2, 0.8]]

    d = gum.CausalModel(bn, [("lat1", ["x", "y"])])
    # a name which is not a str is refused (it was read as "")
    with self.assertRaises(TypeError):
      gum.CausalModel(bn, [("lat2", ["x", 1])])
    with self.assertRaises(TypeError):
      gum.CausalModel(bn, [(2, ["x", "y"])])

    # from the formula \sum_{ z ,w  }{ P(z\mid w,x) \cdot P(w) \cdot
    #                                 \sum_{ x'  }{ P(y\mid w,x',z) \cdot P(x'\mid w) }
    #                               }
    marg = (bn.cpt("x") * bn.cpt("y")).sumOut(["x"])
    marg = (marg * bn.cpt("w") * bn.cpt("z")).sumOut(["z", "w"])

    _, pot, _ = gum.causalImpact(d, on={"y"}, doing={"x"})  # when x=1
    p = gum.Tensor(marg).fillWith(pot)  # pot potential with the variables of marg
    self.assertEqual(p, marg)
    _, pot, _ = gum.causalImpact(d, on="y", doing="x")  # when x=1
    p = gum.Tensor(marg).fillWith(pot)  # pot potential with the variables of marg
    self.assertEqual(p, marg)

  def test_CRAN2(self):
    bn = gum.fastBN("Z1->X->Z2->Y")

    d = gum.CausalModel(bn, [("L1", ["Z1", "X"]), ("L2", ["Z1", "Z2"]), ("L3", ["Z1", "Y"]), ("L4", ["Y", "X"])], True)

    _, pot, _ = gum.causalImpact(d, on="Y", doing={"X"})

    self.assertIsNone(pot)

  def testFromNotebooks(self):
    bn = gum.fastBN("w->x->z->y;w->z")

    bn.cpt("w")[:] = [0.7, 0.3]

    bn.cpt("x")[:] = [[0.4, 0.6], [0.3, 0.7]]

    bn.cpt("z")[{"w": 0, "x": 0}] = [0.2, 0.8]
    bn.cpt("z")[{"w": 0, "x": 1}] = [0.1, 0.9]
    bn.cpt("z")[{"w": 1, "x": 0}] = [0.9, 0.1]
    bn.cpt("z")[{"w": 1, "x": 1}] = [0.5, 0.5]

    bn.cpt("y")[:] = [[0.1, 0.9], [0.8, 0.2]]

    d = gum.CausalModel(bn, [("lat1", ["x", "y"])])

    _, pot, _ = gum.causalImpact(d, on="y", doing="x")
    self.assertIsNotNone(pot)

  def testFromWHY19(self):
    bn = gum.fastBN("X->Y;U")
    d = gum.CausalModel(bn, [("Z", ["X", "Y", "U"])], True)
    _, pot, _ = gum.causalImpact(d, on="Y", doing="X")
    self.assertIsNone(pot)  # HedgeException

    # Causality, Pearl, 2009, p66
    bn = gum.fastBN("Z1->Z2->Z3->Y<-X->Z2;Z2->Y;Z1->X->Z3<-Z1")
    c = gum.CausalModel(bn, [("Z0", ("X", "Z1", "Z3"))], False)
    _, pot, explanation = gum.causalImpact(c, on="Y", doing="X")
    self.assertIsNotNone(pot)
    self.assertEqual(explanation, "Identified via do-calculus (ID/IDC).")

  def testCounterfactual(self):
    # experience=10-4*education+Ux
    # salaire=65+2.5*experience+5*education+Us
    #
    # Ux : [-2,10], sans a priori
    # Us : [0,25], sans a priori
    # education : 0,1,2 (low, medium, high), a prior[0.4,0.40.2]
    # experience : [0,20]
    # salaire : [65,150]

    edex = gum.fastBN(
      "Ux[-2,10]->experience[0,20]<-education{low|medium|high}->salary[65,150]<-Us[0,25];experience->salary"
    )
    edex.cpt("Us").fillWith(1).normalize()
    edex.cpt("Ux").fillWith(1).normalize()
    edex.cpt("education")[:] = [0.4, 0.4, 0.2]

    # just check math function inside formula
    with self.assertRaises(NameError):
      edex.cpt("experience").fillFromFunction("10-4*education+cos(Ux)")
    edex.cpt("experience").fillFromFunction("10-4*education+math.cos(Ux)")

    # back to the original function
    edex.cpt("experience").fillFromFunction("10-4*education+Ux")
    edex.cpt("salary").fillFromFunction("round(65+2.5*experience+5*education+Us)")

    cm = gum.CausalModel(edex)
    pot = gum.counterfactual(
      cm=cm,
      profile={"experience": 8, "education": "low", "salary": "86"},
      whatif={"education"},
      on={"salary"},
      values={"education": "medium"},
    )

    self.assertEqual(pot[81 - 65], 1.0)

  @staticmethod
  def _xorModel():
    # X = U1 xor U2, Y = U1 xor U2 xor T
    bn = gum.fastBN("U1->X<-U2;U1->Y<-U2;T->Y")
    for n in ("U1", "U2", "T"):
      bn.cpt(n).fillWith([0.5, 0.5])
    bn.cpt("X").fillFromFunction("(U1 + U2) % 2")
    bn.cpt("Y").fillFromFunction("(U1 + U2 + T) % 2")
    return gum.CausalModel(bn)

  def testCounterfactualAbductionIsJoint(self):
    # observing X=1, T=0 (hence Y=1): had T been 1, Y would have been 0 (U1 and U2 have uniform posteriors,
    # only their joint posterior gives the answer)
    cm = self._xorModel()
    pot = gum.counterfactual(cm=cm, on={"Y"}, whatif={"T"}, profile={"X": "1", "T": "0", "Y": "1"}, values={"T": "1"})
    self.assertAlmostEqual(pot[0], 1.0)
    self.assertAlmostEqual(pot[1], 0.0)

  def testStructureWithNewParameters(self):
    bn = gum.fastBN("Z->X->Y;Z->Y;W->X")
    structure = gum.CausalModel(bn, [("U", ["X", "Y"])], True)
    structure.assumeSpurious("Z", "X")

    bn2 = gum.BayesNet(bn)
    bn2.generateCPTs()
    cm = gum.CausalModel(structure, bn2)
    self.assertEqual(cm.latentVariablesNames(), {"U"})
    self.assertTrue(cm.isAssumedSpurious("Z", "X"))
    self.assertEqual(cm.observationalBN().cpt("Y").tolist(), bn2.cpt("Y").tolist())

    self.assertRaises(gum.InvalidArgument, gum.CausalModel, structure, gum.fastBN("Z->X->Y;W->X"))

  def testTwinNetwork(self):
    cm = self._xorModel()
    twin = gum.counterfactualModel(cm, whatif="T")
    self.assertEqual(set(twin.observationalBN().names()), {"U1", "U2", "T", "X", "Y", "T*", "Y*"})
    self.assertEqual(set(twin.observationalBN().parents("Y*")), set(twin.observationalBN().ids(["U1", "U2", "T*"])))

    with self.assertWarns(DeprecationWarning):
      old = gum.counterfactualModel(cm, {"X": "1"}, {"T"})
    self.assertEqual(set(old.observationalBN().names()), set(twin.observationalBN().names()))
    with self.assertWarns(DeprecationWarning):
      gum.Counterfactual.counterFactualModel(cm, {"X": "1"}, {"T"})
    twin2 = gum.Counterfactual.counterFactualModel(cm, {"T"})
    self.assertEqual(set(twin2.observationalBN().names()), set(twin.observationalBN().names()))

    cf = gum.Counterfactual(cm, {"Y"}, {"T"}, {"X": "1", "T": "0", "Y": "1"}, {"T": "1"})
    with self.assertWarns(DeprecationWarning):
      cf.impact()

  def testCounterfactualRefusesLatentVariables(self):
    cm = gum.CausalModel(gum.fastBN("X->Y"), [("U", ["X", "Y"])])
    with self.assertRaises(gum.InvalidArgument):
      gum.counterfactual(cm=cm, on={"Y"}, whatif={"X"}, profile={"X": "0", "Y": "1"})

  def test_dagOnly_noObservationalBN(self):
    dag = gum.fastDAG("A->B->C")
    cm = gum.CausalModel(dag)

    self.assertFalse(cm.hasObservationalBN())
    self.assertTrue(cm.existsArc("A", "B"))
    self.assertTrue(cm.existsArc("B", "C"))

    with self.assertRaises(gum.OperationNotAllowed):
      cm.observationalBN()
    with self.assertRaises(gum.OperationNotAllowed):
      cm.variable("A")

  def test_dagOnly_withLatents(self):
    dag = gum.fastDAG("Z->X;Z->Y;X->Y")
    cm = gum.CausalModel(dag, [("U", ["X", "Y"])], False)

    self.assertIn("U", cm.latentVariablesNames())
    self.assertTrue(cm.existsArc("U", "X"))
    self.assertTrue(cm.existsArc("U", "Y"))

  def test_unreadableLatentsAreRefused(self):
    class BadSequence:
      def __getitem__(self, i):
        return ("U", ["X", "Y"])

      def __len__(self):
        raise RuntimeError("no length")

    with self.assertRaisesRegex(RuntimeError, "no length"):
      gum.CausalModel(gum.fastDAG("X->Y"), BadSequence(), False)
    with self.assertRaises(TypeError):
      gum.CausalModel(gum.fastDAG("X->Y"), [("U",)], False)

  def test_dagOnly_roundTripViaCausalDAG(self):
    dag = gum.fastDAG("A->B->C")
    cm = gum.CausalModel(dag)
    cm2 = gum.CausalModel(cm.causalDAG())

    self.assertTrue(cm2.existsArc("A", "B"))
    self.assertTrue(cm2.existsArc("B", "C"))
    self.assertFalse(cm2.hasObservationalBN())

  def _reuseFreedMemory(self):
    # allocates other models so that the memory of a freed temporary is reused
    return [gum.fastBN("X{a|b|c|d}->Y{a|b|c}->Z") for _ in range(20)]

  def test_returnedObjectsKeepTheTemporaryModelAlive(self):
    bn = gum.fastBN("A->B->C")

    obs = gum.CausalModel(bn).observationalBN()
    var = gum.CausalModel(bn).variable("A")
    self._reuseFreedMemory()
    self.assertEqual(obs.names(), {"A", "B", "C"})
    self.assertEqual(var.name(), "A")

    cm = gum.CausalImpact(gum.CausalModel(bn), on="C", doing="A").cm()
    self._reuseFreedMemory()
    self.assertEqual(cm.observationalBN().names(), {"A", "B", "C"})

    original = gum.Counterfactual(gum.CausalModel(bn), {"C"}, {"A"}).originalModel()
    twin = gum.Counterfactual(gum.CausalModel(bn), {"C"}, {"A"}).twinModel()
    self._reuseFreedMemory()
    self.assertEqual(original.observationalBN().names(), {"A", "B", "C"})
    self.assertEqual(twin.observationalBN().names(), {"A", "B", "C", "A*", "B*", "C*"})

  def test_objectsKeepTheTemporaryModelOfTheirConstructorAlive(self):
    bn = gum.fastBN("A->B->C")
    cm = gum.CausalModel(bn)
    expectedImpact = gum.CausalImpact(cm, on="C", doing="A").eval()
    expectedCounterfactual = gum.Counterfactual(cm, {"C"}, {"A"}).value()

    impact = gum.CausalImpact(gum.CausalModel(bn), on="C", doing="A")
    counterfactual = gum.Counterfactual(gum.CausalModel(bn), {"C"}, {"A"})
    lat, _, _ = gum.causalImpact(gum.CausalModel(bn), on="C", doing="A")
    self._reuseFreedMemory()

    self.assertEqual(impact.eval().names, expectedImpact.names)
    self.assertEqual(impact.eval().tolist(), expectedImpact.tolist())
    self.assertEqual(counterfactual.value().names, expectedCounterfactual.names)
    self.assertEqual(counterfactual.value().tolist(), expectedCounterfactual.tolist())
    self.assertEqual(lat.cm().observationalBN().names(), {"A", "B", "C"})

  def testNamesFromIds(self):
    cm = gum.CausalModel(gum.fastBN("Smoking->Cancer"), [("Genotype", ["Smoking", "Cancer"])])
    latent = cm.idFromName("Genotype")
    self.assertEqual(cm.namesFromIds(cm.children("Genotype")), {"Smoking", "Cancer"})
    self.assertEqual(cm.namesFromIds(cm.parents("Cancer")), {"Genotype"})  # the latent variable has a name
    self.assertEqual(cm.idsFromNames(["Genotype", "Smoking"]), [latent, cm.idFromName("Smoking")])
    with self.assertRaises(gum.NotFound):
      cm.namesFromIds(99)
    with self.assertRaises(gum.NotFound):
      cm.idsFromNames("Z")

  def testWrongArgumentTypesRaise(self):
    # a C++ exception in the conversion of the arguments must raise, not terminate Python
    cm = gum.CausalModel(gum.fastBN("A->B->C"))
    for call in (
      lambda: gum.causalImpact(cm, on=[1], doing="A"),
      lambda: gum.CausalImpact(cm, on=[1], doing=["A"]),
      lambda: gum.causalImpact(cm, on="C", doing="A", values={"A": 1.5}),
      lambda: gum.causalImpact(cm, on="C", doing="A", values={1: "a"}),
      lambda: gum.counterfactual(cm, profile={"B": 1.5}, on="C", whatif="A"),
      lambda: gum.counterfactual(cm, profile={}, on=[1], whatif="A"),
      lambda: gum.counterfactualModel(cm, whatif=[0]),
      lambda: gum.Counterfactual(cm, ["C"], ["A"], {"B": 1.5}),
    ):
      with self.assertRaises(gum.InvalidArgument):
        call()

  def testCounterfactualWithNamedArguments(self):
    bn = gum.fastBN("A->B->C")
    cm = gum.CausalModel(bn)
    expected = gum.Counterfactual(cm, {"C"}, {"A"}, {"B": "1"}, {"A": "0"}).value()
    a, c = bn.idFromName("A"), bn.idFromName("C")
    for cf in (
      gum.Counterfactual(cm, on={"C"}, whatif={"A"}, profile={"B": "1"}, values={"A": "0"}),
      gum.Counterfactual(cm=cm, on="C", whatif="A", profile={"B": "1"}, values={"A": "0"}),
      gum.Counterfactual(cm, {c}, {a}, {"B": "1"}, {"A": "0"}),
      gum.Counterfactual(cm, c, a, {"B": "1"}, {"A": "0"}),
      gum.Counterfactual(cm, [c], ["A"], profile={"B": "1"}, values={"A": "0"}),
    ):
      self.assertEqual(cf.value(), expected)
    self.assertEqual(gum.Counterfactual(cm, {c}, {a}).value(), gum.Counterfactual(cm, {"C"}, {"A"}, None, None).value())
    with self.assertRaises(gum.NotFound):
      gum.Counterfactual(cm, {99}, {"A"})

  def testValuesByLabelOrIndex(self):
    # as for the evidence: a str is a label, an int is the index of a label
    cm = gum.CausalModel(gum.fastBN("W->X{a|b|c}->Y{y0|y1};W->Y"))
    _, byLabel, _ = gum.causalImpact(cm, on="Y", doing="X", values={"X": "b"})
    _, byIndex, _ = gum.causalImpact(cm, on="Y", doing="X", values={"X": 1})
    self.assertEqual(byLabel.names, ("Y",))
    self.assertEqual(byIndex, byLabel)
    with self.assertRaises(gum.OutOfBounds):  # "1" is not a label of X
      gum.causalImpact(cm, on="Y", doing="X", values={"X": "1"})
    with self.assertRaises(gum.OutOfBounds):
      gum.causalImpact(cm, on="Y", doing="X", values={"X": 5})
    with self.assertRaises(gum.NotFound):
      gum.causalImpact(cm, on="Y", doing="X", values={"Z": 0})

    cm = gum.CausalModel(gum.fastBN("A{a0|a1}->B{b0|b1}->C{c0|c1}"))
    expected = gum.counterfactual(cm, on="C", whatif="A", profile={"B": "b1"}, values={"A": "a0"})
    self.assertEqual(gum.counterfactual(cm, on="C", whatif="A", profile={"B": 1}, values={"A": 0}), expected)
    self.assertEqual(gum.Counterfactual(cm, {"C"}, {"A"}, {"B": 1}, {"A": 0}).value(), expected)


ts = unittest.TestSuite()
addTests(ts, TestCausalModel)
