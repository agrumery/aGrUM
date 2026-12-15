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
import warnings

import pyagrum.markov_random_field as gum

from .pyAgrumTestSuite import addTests, pyAgrumTestCase


class MarkovRandomFieldTestCase(pyAgrumTestCase):
  def _fill(self, mrf):
    for i in [11, 21, 31, 41]:
      mrf.add(str(i), 3)
    mrf.add(str(51), 7)
    mrf.addFactor({"11", "31"}).fillWith([0.0, 0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8])
    mrf.addFactor({"11", "41"}).fillWith([0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8, 0.9, 1.0])
    mrf.addFactor({"31", "51"}).fillWith(0.97)
    mrf.addFactor({"21", "41", "51"}).fillWith(0.03)

  def testConstructor(self):
    mrf = gum.MarkovRandomField()
    self._fill(mrf)

    self.assertEqual(mrf.size(), 5)
    self.assertEqual(mrf.sizeEdges(), 6)
    self.assertEqual(mrf.dim(), (3 * 3 + 3 * 3 + 3 * 7 + 3 * 3 * 7))
    self.assertEqual(mrf.__str__(), "MRF{nodes: 5, edges: 6, domainSize: 567, dim: 102}")
    self.assertEqual(mrf.neighbours("41"), {0, 1, 4})
    self.assertEqual(mrf.neighbours(3), {0, 1, 4})

    self.assertEqual(mrf.variable(1).name(), "21")
    self.assertEqual(mrf.nodeId(mrf.variable(2)), 2)
    self.assertEqual(mrf.idFromName("31"), 2)
    self.assertEqual(mrf.variableFromName("41").name(), "41")

    self.assertEqual(mrf.maxVarDomainSize(), 7)
    self.assertEqual(mrf.minParam(), 0.0)
    self.assertEqual(mrf.minNonZeroParam(), 0.03)
    self.assertEqual(mrf.maxParam(), 1.0)
    self.assertEqual(mrf.maxNonOneParam(), 0.97)

  def testMaxNonOneParamIgnoresFactorsOfOnes(self):
    # a factor of ones gives no parameter different from one
    mrf = gum.fastMRF("A--B;C--D")
    mrf.factor(["A", "B"]).fillWith([0.6, 0.1, 0.2, 0.3])
    mrf.factor(["C", "D"]).fillWith(1.0)
    self.assertEqual(mrf.maxNonOneParam(), 0.6)

    # the factors are not normalized: values greater than one are kept
    mrf.factor(["A", "B"]).fillWith([1.0, 2.0, 3.0, 4.0])
    self.assertEqual(mrf.maxNonOneParam(), 4.0)

    # only factors of ones: no parameter different from one, the result is 1
    mrf.factor(["A", "B"]).fillWith(1.0)
    self.assertEqual(mrf.maxNonOneParam(), 1.0)

  def testCopyConstructor(self):
    mrf = gum.MarkovRandomField()
    self._fill(mrf)
    mn2 = gum.MarkovRandomField(mrf)
    self.assertEqual(mn2.__str__(), "MRF{nodes: 5, edges: 6, domainSize: 567, dim: 102}")

    for n in mrf.nodes():
      self.assertEqual(mrf.variable(n).name(), mn2.variable(n).name())
      self.assertEqual(mrf.neighbours(n), mn2.neighbours(n))

  def testCopyOperator(self):
    mrf = gum.MarkovRandomField()
    mn2 = gum.MarkovRandomField()
    self._fill(mrf)
    mn2 = mrf
    self.assertEqual(mn2.__str__(), "MRF{nodes: 5, edges: 6, domainSize: 567, dim: 102}")
    for n in mrf.nodes():
      self.assertEqual(mrf.variable(n).name(), mn2.variable(n).name())
      self.assertEqual(mrf.neighbours(n), mn2.neighbours(n))

  def testEqualityOperators(self):
    mn1 = gum.MarkovRandomField()
    self._fill(mn1)
    mn2 = gum.MarkovRandomField()
    self.assertNotEqual(mn1, mn2)
    self._fill(mn2)
    self.assertEqual(mn1, mn2)
    mn2.generateFactors()
    self.assertNotEqual(mn1, mn2)

  def testInsertion(self):
    mrf = gum.MarkovRandomField()
    self._fill(mrf)

    with self.assertRaises(gum.InvalidArgument):
      mrf.addFactor(gum.Tensor())  # no empty factor

    with self.assertRaises(gum.InvalidArgument):
      mrf.addFactor({"11", "31"})  # already exist

    mn1 = gum.MarkovRandomField()
    self._fill(mn1)
    pot = gum.Tensor().add(mn1.variable("11")).add(mn1.variable("21"))
    pot.randomDistribution()
    mn1.addFactor(pot)
    self.assertEqual(pot.__str__(), mn1.factor({"11", "21"}).__str__())

    mn1 = gum.MarkovRandomField()
    self._fill(mn1)
    pot = gum.Tensor().add(mn1.variable("21")).add(mn1.variable("11"))
    pot.randomDistribution()
    mn1.addFactor(pot)

    # should be equal : does not depend of the order of vars in the MarkonNet
    self.assertEqual(pot.__str__(), mn1.factor({"11", "21"}).__str__())

    # but the data should be the same
    I = gum.Instantiation(pot)
    factor = mn1.factor({"21", "11"})
    I.setFirst()
    while not I.end():
      self.assertAlmostEqual(pot.get(I), factor.get(I), places=7)
      I.inc()

  def testIterations(self):
    mrf = gum.MarkovRandomField()
    self._fill(mrf)

    cpt = 0
    for node in mrf.nodes():
      cpt += 1
    self.assertEqual(cpt, mrf.size())

    cpt = 0
    for edg in mrf.edges():
      cpt += 1
    self.assertEqual(cpt, mrf.sizeEdges())

  def testEraseFactor(self):
    mrf = gum.MarkovRandomField()
    self._fill(mrf)
    with self.assertRaises(gum.InvalidArgument):
      mrf.eraseFactor({12, 14})
    mrf.eraseFactor({2, 4})

    self.assertEqual(mrf.size(), 5)
    self.assertEqual(mrf.sizeEdges(), 5)
    self.assertEqual(mrf.dim(), (3 * 3 + 3 * 3 + 3 * 3 * 7))
    self.assertEqual(mrf.__str__(), "MRF{nodes: 5, edges: 5, domainSize: 567, dim: 81}")

  def testEraseFactorWithNames(self):
    mrf = gum.MarkovRandomField()
    self._fill(mrf)
    with self.assertRaises(gum.InvalidArgument):
      mrf.eraseFactor({"31", "21"})
    mrf.eraseFactor({"31", "51"})

    self.assertEqual(mrf.size(), 5)
    self.assertEqual(mrf.sizeEdges(), 5)
    self.assertEqual(mrf.dim(), (3 * 3 + 3 * 3 + 3 * 3 * 7))
    self.assertEqual(mrf.__str__(), "MRF{nodes: 5, edges: 5, domainSize: 567, dim: 81}")

  def testErase(self):
    mrf = gum.MarkovRandomField()
    self._fill(mrf)
    with self.assertRaises(gum.InvalidArgument):
      mrf.erase(36)
    mrf.erase(3)
    self.assertEqual(mrf.size(), 4)
    self.assertEqual(mrf.sizeEdges(), 3)
    self.assertEqual(mrf.dim(), (3 * 3 + 3 * 7 + 3 * 7))
    self.assertEqual(mrf.__str__(), "MRF{nodes: 4, edges: 3, domainSize: 189, dim: 51}")

  def testEraseWithNames(self):
    mrf = gum.MarkovRandomField()
    self._fill(mrf)
    with self.assertRaises(gum.NotFound):
      mrf.erase("36")
    mrf.erase("41")
    self.assertEqual(mrf.size(), 4)
    self.assertEqual(mrf.sizeEdges(), 3)
    self.assertEqual(mrf.dim(), (3 * 3 + 3 * 7 + 3 * 7))
    self.assertEqual(mrf.__str__(), "MRF{nodes: 4, edges: 3, domainSize: 189, dim: 51}")

  def testToDot(self):
    mrf = gum.fastMRF("A--B--C;B--D;C--E;D--E--F")
    _ = mrf.toDot()
    _ = mrf.toDotAsFactorGraph()

  def testFromBN(self):
    bn = gum.fastBN("A->B->C<-D;C<-E->F<-G;F<-A")
    mrf = gum.MarkovRandomField.fromBN(bn)

    pbn = gum.Tensor()
    pbn.fillWith(1)
    for nod in bn.nodes():
      self.assertEqual(bn.variable(nod).__str__(), mrf.variable(nod).__str__())
      pbn *= bn.cpt(nod)

    pmn = gum.Tensor()
    pmn.fillWith(1)
    for f in mrf.factors():
      pmn *= mrf.factor(f)
    pmn.normalize()

    ppmn = gum.Tensor(pbn)
    ppmn.fillWith(pmn)  # copy of pmn using pbn's variables
    diff = (pbn - ppmn).abs()
    self.assertEqual(pbn.domainSize(), diff.domainSize())
    self.assertLessEqual(diff.max(), 1e-10)
    self.assertEqual(mrf.graph(), bn.moralGraph())

  def testChangeVariableLabelCrossModule(self):
    # gum.LabelizedVariable is constructed by the core "pyagrum" extension
    # module, but MarkovRandomField.changeVariableLabel (compiled into the
    # separate "_mrf" extension) does an internal dynamic_cast<LabelizedVariable*>
    # (MarkovRandomField_tpl.h) on it -- a real, already-existing code path that
    # exercises C++ RTTI identity across the _pyagrum/_mrf module boundary.
    # Without proper symbol visibility (GUM_SHARED_PUBLIC/PYGUM_SHARED_PUBLIC on
    # LabelizedVariable), this cast can silently fail (wrongly raising TypeError)
    # even though the object really is a LabelizedVariable, because each
    # extension module may hold its own unlinked copy of the class's vtable/RTTI.
    mrf = gum.MarkovRandomField()
    mrf.add(gum.LabelizedVariable("A", "", ["0", "1"]))
    mrf.changeVariableLabel("A", "0", "foo")
    self.assertEqual(mrf.variable("A").label(0), "foo")

  def testExistsEdge(self):
    mrf = gum.fastMRF("A--B--C;C--D;E--F--G")

    self.assertTrue(mrf.existsEdge(0, 1))
    self.assertTrue(mrf.existsEdge("A", "B"))
    self.assertTrue(mrf.existsEdge(1, 0))
    self.assertTrue(mrf.existsEdge("B", "A"))
    self.assertTrue(mrf.existsEdge(0, 2))
    self.assertTrue(mrf.existsEdge("A", "C"))
    self.assertFalse(mrf.existsEdge(3, 7))
    self.assertFalse(mrf.existsEdge("C", "G"))

  def testMinimalCondSet(self):
    mrf = gum.fastMRF("A--B--C;C--D;E--F--G;B--E")

    self.assertEqual(mrf.minimalCondSet(0, {1, 2, 3, 4, 5, 6}), {1, 2})
    self.assertEqual(mrf.minimalCondSet({0, 6}, {1, 2, 3, 4, 5}), {1, 2, 4, 5})
    self.assertEqual(mrf.minimalCondSet(3, {0, 4, 5, 6}), {0, 4})

    self.assertEqual(mrf.minimalCondSet("A", {"B", "C", "D", "E", "F", "G"}), {1, 2})
    self.assertEqual(mrf.minimalCondSet({"A", "G"}, {"B", "C", "D", "E", "F"}), {1, 2, 4, 5})
    self.assertEqual(mrf.minimalCondSet("D", {"A", "E", "F", "G"}), {0, 4})

  def testIndependence(self):
    mrf = gum.fastMRF("A--B--C;C--D;E--F--G;B--E;D--G;X")

    self.assertTrue(mrf.isIndependent("D", "X", {}))
    self.assertFalse(mrf.isIndependent("D", "A", {"C"}))
    self.assertTrue(mrf.isIndependent("D", "A", {"C", "G"}))
    self.assertFalse(mrf.isIndependent("G", "A", {"C", "F"}))
    self.assertTrue(mrf.isIndependent("G", "A", {"D", "E"}))

  def testOrderInsertion(self):
    mrf = gum.fastMRF("V0;V1;V2;V3")

    # V0 should be the first
    mrf.addFactor(["V0", "V1"])
    self.assertEqual(mrf.factor({"V0", "V1"}).variable(0).name(), "V0")
    self.assertEqual(mrf.factor({"V1", "V0"}).variable(0).name(), "V0")

    # V2 should be the first
    mrf.addFactor(["V2", "V1"])
    self.assertEqual(mrf.factor({"V2", "V1"}).variable(0).name(), "V2")
    self.assertEqual(mrf.factor({"V1", "V2"}).variable(0).name(), "V2")

    # V2 could not be the first
    mrf.addFactor({"V2", "V3"})
    self.assertEqual(
      {mrf.factor({"V3", "V2"}).variable(0).name(), mrf.factor({"V2", "V3"}).variable(1).name()}, {"V2", "V3"}
    )

    # V2 could not be the first
    mrf.addFactor({"V2", "V0"})
    self.assertEqual(
      {mrf.factor({"V2", "V0"}).variable(0).name(), mrf.factor({"V0", "V2"}).variable(1).name()}, {"V2", "V0"}
    )

  def testOrderInsertionWithId(self):
    mrf = gum.fastMRF("V0;V1;V2;V3")

    # V0 should be the first
    mrf.addFactor([0, 1])
    self.assertEqual(mrf.factor({0, 1}).variable(0).name(), "V0")
    self.assertEqual(mrf.factor({1, 0}).variable(0).name(), "V0")

    # V2 should be the first
    mrf.addFactor([2, 1])
    self.assertEqual(mrf.factor({2, 1}).variable(0).name(), "V2")
    self.assertEqual(mrf.factor({1, 2}).variable(0).name(), "V2")

    # 2 should be the first
    mrf.addFactor({2, 3})
    self.assertEqual(mrf.factor({2, 3}).variable(0).name(), mrf.variable(2).name())

    # 1 should be the first
    mrf.addFactor({2, 0})
    self.assertEqual(mrf.factor({2, 0}).variable(0).name(), mrf.variable(0).name())

  def testToFast(self):
    model = gum.fastMRF("A--B--C--D--E;F--G[3];H--I{a|b|c}--A--B;X")
    model2 = gum.fastMRF(model.toFast())
    self.assertEqual(model.names(), model2.names())
    for _, n in model:
      self.assertEqual(model.variable(n).toFast(), model2.variable(n).toFast())
      self.assertEqual(
        {model.variable(i).name() for i in model.neighbours(n)},
        {model2.variable(i).name() for i in model2.neighbours(n)},
      )

  def testVariableKeepsTheModelAlive(self):
    import gc

    # on a temporary model, the variable and the factor keep the model alive
    for obj in (gum.fastMRF("A[3]--B").variableFromName("A"), gum.fastMRF("A[3]--B[2]").factor({0, 1})):
      gc.collect()
      self.assertGreaterEqual(obj.domainSize(), 3)

  def testQuotedNamesRoundTrip(self):
    model = gum.fastMRF("'a--b'--'X-ray'--C;'A->B'--C;'l''eau'")
    model2 = gum.fastMRF(model.toFast())
    self.assertEqual(set(model.names()), set(model2.names()))
    for name in model.names():
      self.assertEqual(
        {model.variable(i).name() for i in model.neighbours(model.idFromName(name))},
        {model2.variable(i).name() for i in model2.neighbours(model2.idFromName(name))},
      )
    # an unquoted arc is refused in a Markov random field
    with self.assertRaises(gum.InvalidArgument):
      gum.fastMRF("A->B--C")

  def testToFastInAFile(self):
    import runpy

    model = gum.fastMRF("'a--b'--B;C")
    with tempfile.TemporaryDirectory() as tmp:
      filename = os.path.join(tmp, "model.py")
      model.toFast(filename)
      copy = runpy.run_path(filename)["model"]  # the file builds the model
    self.assertEqual(set(copy.names()), set(model.names()))
    self.assertEqual(copy.toFast(), model.toFast())

  def testConnectedComponents(self):
    # A--B connected, C--D connected, E isolated: 3 components
    mrf = gum.fastMRF("A--B;C--D;E")
    self.assertEqual(mrf.connectedComponentsCount(), 3)
    ccl = mrf.connectedComponentsList()
    self.assertEqual(len(ccl), 3)
    sizes = sorted(len(s) for s in ccl.values())
    self.assertEqual(sizes, [1, 2, 2])

    cc = mrf.connectedComponents()
    self.assertEqual(cc[mrf.idFromName("A")], cc[mrf.idFromName("B")])
    self.assertEqual(cc[mrf.idFromName("C")], cc[mrf.idFromName("D")])
    self.assertNotEqual(cc[mrf.idFromName("A")], cc[mrf.idFromName("C")])
    self.assertNotEqual(cc[mrf.idFromName("A")], cc[mrf.idFromName("E")])

    # Connect the two groups: 1 component
    mrf2 = gum.fastMRF("A--B--C--D;E--B")
    self.assertEqual(mrf2.connectedComponentsCount(), 1)
    ccl2 = mrf2.connectedComponentsList()
    self.assertEqual(len(ccl2), 1)
    self.assertEqual(set(list(ccl2.values())[0]), set(mrf2.nodes()))

  def testNamesFromIds(self):
    mrf = gum.fastMRF("A--B--C;C--D")
    self.assertEqual(mrf.namesFromIds(mrf.neighbours("C")), {"A", "B", "D"})  # A--B--C is a clique
    self.assertEqual(mrf.namesFromIds([0, 3]), ["A", "D"])
    self.assertEqual(mrf.idsFromNames({"A": ("B",)}), {0: (1,)})
    with self.assertRaises(gum.NotFound):
      mrf.namesFromIds(9)
    with self.assertRaises(gum.NotFound):
      mrf.idsFromNames("Z")

  def testUnknownExtension(self):
    with self.assertRaises(gum.InvalidArgument):
      gum.loadMRF("model.foo")
    with self.assertRaises(gum.InvalidArgument):
      gum.saveMRF(gum.fastMRF("A--B"), "model.foo")

  def testLoadVerboseWithoutWarning(self):
    mrf = gum.fastMRF("A--B;B--C")
    with tempfile.TemporaryDirectory() as tmp:
      for ext in ("uai", "jgum"):
        filename = os.path.join(tmp, f"model.{ext}")
        gum.saveMRF(mrf, filename)
        with warnings.catch_warnings(record=True) as w:
          warnings.simplefilter("always")
          gum.loadMRF(filename, verbose=True)
        self.assertEqual([str(x.message) for x in w], [])

  def testInferenceMaxMemoryInMegabytes(self):
    # the limit is checked only when the cliques contain more than 10^6 values in all:
    # factors {X(i-2), X(i-1), Xi} with 10 values, 1100 cliques of 10^3 values
    n = 1100
    mrf = gum.MarkovRandomField()
    for i in range(n):
      mrf.add(gum.RangeVariable(f"X{i}", "", 0, 9))
    for i in range(2, n):
      mrf.addFactor([i - 2, i - 1, i]).fillWith(0.1)  # the partition function stays finite
    evidence = {f"X{i}": 1 for i in range(0, n, 50)}

    ie = gum.ShaferShenoyMRFInference(mrf)
    self.assertEqual(ie.maxMemory(), 0.0)
    ie.setMaxMemory(0.001)  # a float, in megabytes
    self.assertEqual(ie.maxMemory(), 0.001)
    ie.setEvidence(evidence)
    with self.assertRaises(MemoryError):
      ie.makeInference()
      ie.posterior("X1")

    ie = gum.ShaferShenoyMRFInference(mrf)
    ie.setMaxMemory(64)
    ie.setEvidence(evidence)
    ie.makeInference()
    self.assertAlmostEqual(ie.posterior("X1").sum(), 1.0)

  def testInferenceWithoutOverflowNorUnderflow(self):
    # the partition function is 10^n * c^(n-2): out of the range of floats for n=400, c=1 or c=0.01
    n = 400
    for c in [1.0, 0.01]:
      mrf = gum.MarkovRandomField()
      for i in range(n):
        mrf.add(gum.RangeVariable(f"X{i}", "", 0, 9))
      for i in range(2, n):
        mrf.addFactor([i - 2, i - 1, i]).fillWith(c)
      ie = gum.ShaferShenoyMRFInference(mrf)
      ie.setEvidence({"X0": 1, "X399": 3})
      ie.makeInference()
      for name in ["X1", "X200"]:
        for p in ie.posterior(name).tolist():
          self.assertAlmostEqual(p, 0.1)
      self.assertAlmostEqual(ie.evidenceProbability(), 0.01)  # every configuration has the same probability

  def testNullPartitionFunction(self):
    # every configuration has a null weight: the probability of an evidence is not defined
    mrf = gum.MarkovRandomField()
    for name in "ABC":
      mrf.add(gum.RangeVariable(name, "", 0, 1))
    mrf.addFactor(["A", "B"]).fillWith(0.0)
    mrf.addFactor(["B", "C"]).fillWith(1.0)
    ie = gum.ShaferShenoyMRFInference(mrf)
    ie.addEvidence("C", [0.3, 0.9])
    with self.assertRaises(gum.IncompatibleEvidence):
      ie.evidenceProbability()
    with self.assertRaises(gum.IncompatibleEvidence):
      ie.evidenceLog2Probability()

  def testSetTargetsAcceptsAnyIterableOfIdsOrNames(self):
    mrf = gum.fastMRF("A--B;B--C")
    ie = gum.ShaferShenoyMRFInference(mrf)
    for targets in ({mrf.idFromName("A"), "B"}, [mrf.idFromName("A"), "B"], (mrf.idFromName("A"), "B")):
      ie.setTargets(targets)
      self.assertEqual(ie.targets(), {mrf.idFromName("A"), mrf.idFromName("B")})
    with self.assertRaises(TypeError):
      ie.setTargets("B")

  def testRefusedSetTargetsKeepsTheTargets(self):
    # every target is checked before the former ones are erased
    mrf = gum.fastMRF("A--B;B--C")
    ie = gum.ShaferShenoyMRFInference(mrf)
    ie.setTargets({"A"})
    with self.assertRaises(gum.NotFound):
      ie.setTargets(["B", "unknown"])
    with self.assertRaises(gum.UndefinedElement):
      ie.setTargets(["B", 99])
    self.assertEqual(ie.targets(), {mrf.idFromName("A")})

  def testExactRoundTripOfEveryFormat(self):
    # values that 6 significant digits or a float do not keep
    mrf = gum.fastMRF("A[3]--B[2]")
    mrf.factor(["A", "B"]).fillWith([1 / 3, 1 / 7, 1e-12, 1e-300, 1e300, 123456.789012345])
    with tempfile.TemporaryDirectory() as tmp:
      for ext in ("uai", "jgum", "bgum", "pkl"):
        with self.subTest(ext=ext):
          filename = os.path.join(tmp, f"precision.{ext}")
          gum.saveMRF(mrf, filename)
          read = gum.loadMRF(filename)
          # the UAI format names the variables by their ids
          scope = ["0", "1"] if ext == "uai" else ["A", "B"]
          self.assertEqual(read.factor(scope).tolist(), mrf.factor(["A", "B"]).tolist())


ts = unittest.TestSuite()
addTests(ts, MarkovRandomFieldTestCase)
