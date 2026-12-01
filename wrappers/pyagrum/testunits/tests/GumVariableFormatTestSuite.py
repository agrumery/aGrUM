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

"""The variables of a model saved in the GUM format (jgum, bgum, pickle, deepcopy): read back exactly.

Class, name, labels in their order, description, hence the same tables. The ambiguous variables (labels read as
numbers, labels with separators, description) were read back wrong or not at all by the format 1.1: they are JSON
objects in a document of version 2.0.
"""

import copy
import pickle
import unittest

import pyagrum as gum
import pyagrum.bnmixture as bnm
import pyagrum.ctbn as ct

from .pyAgrumTestSuite import addTests, pyAgrumTestCase


def _labelized(labels, description=""):
  return gum.LabelizedVariable("A", description, labels)


class VariableRoundTripTestCase(pyAgrumTestCase):
  """A variable A and a child, in a BN, an influence diagram, a Markov random field, a CTBN and a BN mixture."""

  def assertSameVariable(self, var, read):
    self.assertEqual(read.varType(), var.varType(), var.toStringWithDescription())
    self.assertEqual(read, var, f"{var} read back as {read}")
    self.assertEqual(read.description(), var.description(), var.toStringWithDescription())

  def _bnWith(self, var):
    bn = gum.BayesNet()
    a = bn.add(var)
    b = bn.add(gum.LabelizedVariable("child", "", ["u", "v"]))
    bn.addArc(a, b)
    for node in bn.nodes():
      cpt = bn.cpt(node)
      cpt.fillWith([float(1 + i) for i in range(cpt.domainSize())]).normalizeAsCPT()
    return bn

  def _bnCopies(self, bn):
    """The BN read back by every path of the GUM format."""
    copies = {"pickle": pickle.loads(pickle.dumps(bn)), "deepcopy": copy.deepcopy(bn)}
    fromString = gum.BayesNet()
    fromString.loadGUMstring(bn.saveGUMstring())
    copies["GUM string"] = fromString
    for ext in ("jgum", "bgum"):
      filename = self.agrumSrcDir(f"test_variableFormat.{ext}")
      bn.saveGUM(filename)
      copies[ext] = gum.loadBN(filename)
    return copies

  def checkBN(self, var):
    bn = self._bnWith(var)
    for path, bn2 in self._bnCopies(bn).items():
      with self.subTest(variable=str(var), path=path):
        read = bn2.variable(var.name())
        self.assertSameVariable(var, read)
        # the probabilities stay with their states (by index: two numerical values may share a label, VAR-1.4)
        name = var.name()
        for i in range(var.domainSize()):
          self.assertEqual(bn2.cpt(name)[{name: i}], bn.cpt(name)[{name: i}])

  def _copies(self, model):
    return {"pickle": pickle.loads(pickle.dumps(model)), "deepcopy": copy.deepcopy(model)}

  def checkID(self, var):
    diag = gum.InfluenceDiagram()
    diag.addChanceNode(var)
    diag.addDecisionNode(gum.LabelizedVariable("D", "", 2))
    diag.addUtilityNode(gum.LabelizedVariable("U", "", 1))
    diag.addArc("A", "D")
    diag.addArc("D", "U")
    diag.addArc("A", "U")
    for path, diag2 in self._copies(diag).items():
      with self.subTest(variable=str(var), path=path):
        self.assertSameVariable(var, diag2.variable("A"))

  def checkMRF(self, var):
    mrf = gum.MarkovRandomField()
    mrf.add(var)
    mrf.add(gum.LabelizedVariable("B", "", 2))
    mrf.addFactor(["A", "B"])
    for path, mrf2 in self._copies(mrf).items():
      with self.subTest(variable=str(var), path=path):
        self.assertSameVariable(var, mrf2.variable("A"))

  def checkCTBN(self, var):
    ctbn = ct.CTBN()
    ctbn.add(var)
    ctbn.add(gum.LabelizedVariable("B", "", ["b0", "b1"]))
    ctbn.addArc("A", "B")
    for name in ("A", "B"):
      pot = ctbn.CIM(name)._pot  # distinct values: a misplaced table would be seen
      pot.fillWith([float(i + 1) for i in range(pot.domainSize())])
    for path, ctbn2 in self._copies(ctbn).items():
      with self.subTest(variable=str(var), path=path):
        self.assertSameVariable(var, ctbn2.variable("A"))
        for name in ("A", "B"):
          self.assertEqual(ctbn2.CIM(name)._pot[:].tolist(), ctbn.CIM(name)._pot[:].tolist())

  def checkBNMixture(self, var):
    mixture = bnm.BNMixture()
    mixture.add("bn1", self._bnWith(var))
    for path, mixture2 in self._copies(mixture).items():
      with self.subTest(variable=str(var), path=path):
        self.assertSameVariable(var, mixture2.BN("bn1").variable("A"))


class TestVariablesAlreadyReadBackExactly(VariableRoundTripTestCase):
  def testNames(self):
    for name in ["a[b", "a|b", "a b", "a{b", " ab", "it's"]:
      self.checkBN(gum.LabelizedVariable(name, "", ["x", "y"]))

  def testLabels(self):
    for labels in [["a", "b"], ["nan", "z"], ["inf", "z"], ["x}", "z"], ["x,y", "z"], [" x", "z"], ["it's", "z"]]:
      self.checkBN(_labelized(labels))
    self.checkBN(_labelized(["été", "z"]))

  def testNumericalClasses(self):
    for var in [
      gum.RangeVariable("A", "", 3, 7),
      gum.RangeVariable("A", "", -3, 2),
      gum.IntegerVariable("A", "", [1, 5, 9]),
      gum.NumericalDiscreteVariable("A", "", [0.5, 1.25, 3.0]),
      gum.NumericalDiscreteVariable("A", "", [1.00000001, 1.00000002, 3.0]),
      gum.NumericalDiscreteVariable("A", "", [-1e300, 1e-300, 1e300]),
      gum.DiscretizedVariable("A", "", [1.5, 2.5, 5, 10.5]),
      gum.DiscretizedVariable("A", "", [1.5, 2.5, 5], True),
    ]:
      self.checkBN(var)

  def testOtherModels(self):
    var = _labelized(["a", "b"])
    self.checkID(var)
    self.checkMRF(var)
    self.checkCTBN(var)
    self.checkBNMixture(var)


class TestAmbiguousVariables(VariableRoundTripTestCase):
  def testLabelizedVariableWithIntegerLabelsKeepsItsClass(self):
    for labels in [["1", "2"], ["0", "1"], ["01", "2"]]:
      self.checkBN(_labelized(labels))

  def testLabelizedVariableWithNumericalLabelsKeepsItsClass(self):
    for labels in [["1.5", "2"], ["0.0", "1.0"], ["0.50", "1.5"], ["1e0", "2"]]:
      self.checkBN(_labelized(labels))

  def testUnsortedNumericalLabelsKeepTheirOrderAndTheirProbabilities(self):
    for labels in [["10", "9"], ["+1", "-1"]]:
      self.checkBN(_labelized(labels))

  def testLabelsWithSeparatorsAreReadBack(self):
    for labels in [["x|y", "z"], ["", "z"], ["a:b:c", "z"], ["1:2:3", "z"]]:
      self.checkBN(_labelized(labels))

  def testNonEmptyDescriptionIsReadBack(self):
    self.checkBN(_labelized(["x", "y"], "a description"))
    self.checkBN(_labelized(["x", "y"], "A"))

  def testInfluenceDiagram(self):
    self.checkID(_labelized(["10", "9"]))

  def testMarkovRandomField(self):
    self.checkMRF(_labelized(["10", "9"]))

  def testBNMixture(self):
    self.checkBNMixture(_labelized(["10", "9"]))

  def testCTBN(self):
    self.checkCTBN(_labelized(["10", "9"]))

  def testFormerPickleOfCTBN(self):
    # the pickles of a CTBN written before: the fast syntax of the variables
    ctbn = ct.CTBN()
    ctbn.add(gum.LabelizedVariable("A", "", ["a0", "a1"]))
    ctbn.add(gum.RangeVariable("B", "", 0, 2))
    ctbn.addArc("A", "B")
    state = ctbn.__getstate__()
    state["nodes"] = [ctbn.variable(i).toFast() for i in ctbn.nodes()]
    former = ct.CTBN.__new__(ct.CTBN)
    former.__setstate__(state)
    for name in ["A", "B"]:
      self.assertSameVariable(ctbn.variable(name), former.variable(name))


ts = unittest.TestSuite()
addTests(ts, TestVariablesAlreadyReadBackExactly)
addTests(ts, TestAmbiguousVariables)
