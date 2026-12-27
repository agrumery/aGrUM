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


class VariablesTestCase(pyAgrumTestCase):
  def setUp(self):
    self.varL1 = gum.LabelizedVariable("var1", "1", ["0", "1"])
    self.varL2 = gum.LabelizedVariable("var2", "2", ["0", "1", "2", "3", "4"])

  def tearDown(self):
    self.varL1 = self.varL2 = None


class DiscreteVariableTestCase(VariablesTestCase):
  def testLabelizedVarCopy(self):
    self.varL1.addLabel("coucou")
    self.varL1.addLabel("super")
    self.varD = self.varL1.clone()
    self.assertFalse(self.varD.empty())
    self.assertEqual(self.varD.label(3), "super")
    self.varD = None

  def testCloneIsOwned(self):
    for v in [
      gum.LabelizedVariable("l", "", ["0", "1"]),
      gum.RangeVariable("r", "", 0, 2),
      gum.IntegerVariable("i", "", [1, 3]),
      gum.DiscretizedVariable("d", "", [0, 1, 2]),
      gum.NumericalDiscreteVariable("n", "", [0.5, 1.5]),
    ]:
      c = v.clone()
      self.assertTrue(c.thisown, type(v).__name__)
      self.assertEqual(c.name(), v.name())

  def testLabelsOfVars(self):
    v = gum.LabelizedVariable("a", "a", ["0", "1"])
    self.assertEqual(v.labels(), ("0", "1"))
    self.assertNotEqual(v.labels(), ("1", "0"))

    v = gum.LabelizedVariable("b", "b", []).addLabel("toto").addLabel("titi").addLabel("yes")
    self.assertEqual(v.labels(), ("toto", "titi", "yes"))

    v = gum.RangeVariable("c", "c", 0, 5)
    self.assertEqual(v.labels(), ("0", "1", "2", "3", "4", "5"))

    v = gum.RangeVariable("d", "d", 3, 5)
    self.assertEqual(v.labels(), ("3", "4", "5"))

    v = gum.DiscretizedVariable("e", "e").addTick(1).addTick(2).addTick(3).addTick(4)
    self.assertEqual(v.labels(), ("[1;2[", "[2;3[", "[3;4]"))

    v = gum.DiscretizedVariable("e", "e").addTick(1).addTick(2).addTick(3).addTick(4)
    v.setEmpirical(True)
    self.assertEqual(v.labels(), ("(1;2[", "[2;3[", "[3;4)"))

    v = gum.DiscretizedVariable("f", "f", [1, 5, 2, 4])
    self.assertEqual(v.labels(), ("[1;2[", "[2;4[", "[4;5]"))

    v = gum.DiscretizedVariable("f", "f", [1, 5, 2, 4])
    v.setEmpirical(True)
    self.assertEqual(v.labels(), ("(1;2[", "[2;4[", "[4;5)"))

    v = gum.DiscretizedVariable("f", "f", [1, 5, 2, 4], True)
    self.assertEqual(v.labels(), ("(1;2[", "[2;4[", "[4;5)"))

    v = gum.DiscretizedVariable("f", "f", [1, 5, 2, 4], True)
    v.setEmpirical(False)
    self.assertEqual(v.labels(), ("[1;2[", "[2;4[", "[4;5]"))

  def testHashableDiscreteVariable(self):
    va = gum.LabelizedVariable("a", "a", ["0", "1"])
    vb = gum.LabelizedVariable("b", "b", ["toto", "titi", "yes"])
    vc = gum.RangeVariable("c", "c", 0, 5)
    vd = gum.RangeVariable("d", "d", 3, 5)
    ve = gum.DiscretizedVariable("e", "e").addTick(1).addTick(2).addTick(3).addTick(4)

    s = set([va, vb, vc] + [vc, vd, ve] + [va, ve])
    self.assertEqual(len(s), 5)

  def testAccessorsWithIntervallForGaspard(self):
    x = gum.DiscretizedVariable("X", "X", [0, 1, 2, 3, 4, 5], True)
    self.assertEqual(x["[0,1["], 0)
    self.assertEqual(x["[4,5["], 4)
    self.assertEqual(x["[0,1["], 0)
    self.assertEqual(x["[4,5["], 4)

  def testExportDerivedReadOnlyAPIforDiscreteVariable(self):
    bn = gum.fastBN("A{yes|no}->B{3.14|5|10|9.2}->C->D{1|3|9|5}->E[1,3.15,9.23,4.5]")
    self.assertEqual(bn.variable("A").isLabel("no"), True)
    self.assertEqual(bn.variable("A").posLabel("no"), 1)
    self.assertEqual(bn.variable("C").belongs(1), True)
    self.assertEqual(bn.variable("C").minVal(), 0)
    self.assertEqual(bn.variable("C").maxVal(), 1)
    self.assertEqual(bn.variable("B").numericalDomain(), (3.14, 5.0, 9.2, 10.0))
    self.assertEqual(bn.variable("B").closestLabel(3), "3.14")
    self.assertEqual(bn.variable("B").closestIndex(3), 0)
    self.assertEqual(bn.variable("B").isValue(3), False)
    self.assertEqual(bn.variable("D").integerDomain(), (1, 3, 5, 9))
    self.assertEqual(bn.variable("D").isValue(3), True)
    self.assertEqual(bn.variable("E").isTick(3.14), False)
    self.assertEqual(bn.variable("E").ticks(), (1.0, 3.15, 4.5, 9.23))
    self.assertEqual(bn.variable("E").isEmpirical(), False)
    self.assertEqual(bn.variable("E").tick(1), 3.15)

  def testEquality(self):
    bn = gum.fastBN("A{yes|no}->B{3.14|5|10|9.2}->C->D{1|3|9|5}->E[1,3.15,9.23,4.5]")
    bn2 = gum.fastBN("A{yes|no}->B{3.14|5|10|9.2}->C->D{1|3|9|5}->E[1,3.15,9.23,4.5]")
    for name in bn2.names():
      self.assertEqual(bn2.variable(name), bn.variable(name))
      self.assertTrue(bn2.variable(name) == bn.variable(name))
      self.assertFalse(bn2.variable(name) != bn.variable(name))

    self.assertTrue(bn2.variable("A") != bn.variable("C"))

  def testCheckDerivedReadOnlyAPIforDiscreteVariable(self):
    def not_imported_api(typ: str):
      bn = gum.fastBN("X")
      y = bn.variable("X")
      x = eval(f'gum.{typ}("X","X"{",[]" if typ == "LabelizedVariable" else ""})')
      return set(x.__dir__()) - set(y.__dir__())

    # these methods are not down-exported in variables.i
    self.assertEqual(not_imported_api("LabelizedVariable"), {"addLabel", "eraseLabels", "changeLabel"})
    self.assertEqual(not_imported_api("RangeVariable"), {"setMinVal", "setMaxVal"})
    self.assertEqual(
      not_imported_api("NumericalDiscreteVariable"), {"eraseValue", "eraseValues", "addValue", "changeValue"}
    )
    self.assertEqual(not_imported_api("DiscretizedVariable"), {"eraseTicks", "setEmpirical", "addTick"})
    self.assertEqual(not_imported_api("IntegerVariable"), {"eraseValue", "eraseValues", "addValue", "changeValue"})

  def testIsNumerical(self):
    self.assertFalse(gum.LabelizedVariable("v", "v", ["0", "1", "2"]).isNumerical())
    self.assertTrue(gum.RangeVariable("v", "v", 0, 5).isNumerical())
    self.assertTrue(gum.IntegerVariable("v", "v", [0, 1, 2]).isNumerical())
    self.assertTrue(gum.NumericalDiscreteVariable("v", "v", [0.0, 1.5, 3.0]).isNumerical())
    self.assertTrue(gum.DiscretizedVariable("v", "v", [0.0, 1.0, 2.0]).isNumerical())


class LabelizedVariableTestCase(VariablesTestCase):
  def testCopyConstructor(self):
    _ = gum.LabelizedVariable(self.varL1)

  def testPythonListComprehension(self):
    c, s, r, w = [gum.LabelizedVariable(name, name, ["0", "1"]) for name in ["c", "s", "r", "w"]]
    for var, name in zip([c, s, r, w], ["c", "s", "r", "w"]):
      self.assertEqual(var.name(), name)
      self.assertEqual(var.description(), name)
      self.assertEqual(var.domainSize(), 2)
    self.assertEqual(var.varType(), gum.VarType_LABELIZED)

    c.setDescription("this is a test")
    self.assertEqual(c.description(), "this is a test")

  def testLabels(self):
    gum.LabelizedVariable("a", "", []).addLabel("a1").addLabel("a2").addLabel("a3").addLabel("a4").addLabel(
      "a5"
    ).addLabel("a6")
    self.assertEqual(self.varL2.domainSize(), 5)
    self.varL1.addLabel("coucou")
    self.varL1.addLabel("super")
    self.assertEqual(self.varL1.domainSize(), 4)
    self.varL1.isLabel("coucou")
    self.assertEqual(self.varL1["super"], 3)
    self.assertEqual(self.varL1.label(3), "super")

  def testEraseLabels(self):
    self.varL2.eraseLabels()
    self.assertEqual(self.varL2.domainSize(), 0)

  def testEmptyVariable(self):
    with warnings.catch_warnings():
      warnings.simplefilter("error", DeprecationWarning)
      empty = gum.LabelizedVariable("a", "d", [])
    # (name, desc, 0) is deprecated after 3.5.0, but still gives an empty LabelizedVariable
    with self.assertWarns(DeprecationWarning) as cm:
      deprecated = gum.LabelizedVariable("a", "d", 0)
    self.assertIn("LabelizedVariable(name, desc, [])", str(cm.warning))
    for var in (empty, deprecated):
      self.assertIsInstance(var, gum.LabelizedVariable)
      self.assertTrue(var.empty())
      var.addLabel("x")
      self.assertEqual(var.labels(), ("x",))
    with self.assertRaises(TypeError):  # a bool is not a number of labels
      gum.LabelizedVariable("a", "d", False)

  def testDeprecatedNumberOfLabels(self):
    # transitory: to be removed with the deprecated LabelizedVariable(name, desc, nbrLabel)
    for args, labels in (
      (("a",), ("0", "1")),
      (("a", "d"), ("0", "1")),
      (("a", "d", 3), ("0", "1", "2")),
    ):
      with self.assertWarns(DeprecationWarning) as cm:
        var = gum.LabelizedVariable(*args)
      self.assertEqual(cm.filename, __file__)  # attributed to the call of the user
      self.assertIsInstance(var, gum.RangeVariable)
      self.assertEqual(var.name(), "a")
      self.assertEqual(var.description(), args[1] if len(args) > 1 else "")
      self.assertEqual(var.labels(), labels)

  def testOnlyLabelsByKeyword(self):
    # the labels by keyword: a LabelizedVariable (it was a binary RangeVariable, the labels being lost)
    var = gum.LabelizedVariable("a", "d", labels=["x", "y", "z"])
    self.assertNotIsInstance(var, gum.RangeVariable)
    self.assertEqual(var.labels(), ("x", "y", "z"))
    self.assertTrue(gum.LabelizedVariable("a", "d", labels=[]).empty())
    # any other keyword: TypeError, never a RangeVariable
    for args, kwargs in (
      (("a", "d"), {"nbrLabel": 4}),
      (("a",), {"aDesc": "d"}),
      (("a",), {"aDesc": "d", "labels": ["x", "y"]}),
      (("a", "d"), {"labels": ["x", "y"], "foo": 1}),
    ):
      with self.assertRaises(TypeError):
        gum.LabelizedVariable(*args, **kwargs)


class RangeVariableTestCase(VariablesTestCase):
  def testCopyConstructor(self):
    var1 = gum.RangeVariable("var 1", "this is var 1")
    self.assertEqual(var1.varType(), gum.VarType_RANGE)

    var2 = gum.RangeVariable("var 2", "this is var 2", 1, 4)

    var3 = gum.RangeVariable(var1)
    self.assertEqual(var3.minVal(), var1.minVal())
    self.assertEqual(var3.maxVal(), var1.maxVal())
    self.assertNotEqual(var1.maxVal(), var2.maxVal())

  def testNumberOfValues(self):
    var = gum.RangeVariable("var", "var", 4)
    self.assertEqual((var.minVal(), var.maxVal()), (0, 3))
    self.assertEqual(var.labels(), ("0", "1", "2", "3"))
    self.assertTrue(gum.RangeVariable("empty", "empty", 0).empty())
    with self.assertRaises(OverflowError):  # no silent conversion of a negative number of values
      gum.RangeVariable("neg", "neg", -1)

  def testLabels(self):
    var1 = gum.RangeVariable("var 1", "this is var 1")
    self.assertEqual(var1.domainSize(), 2)
    self.assertFalse(var1.empty())

    var1.setMinVal(1)
    var1.setMaxVal(0)
    self.assertTrue(var1.empty())

    var1.setMaxVal(9)
    self.assertFalse(var1.empty())
    self.assertEqual(var1.domainSize(), 9)
    self.assertTrue(var1.belongs(3))
    self.assertFalse(var1.belongs(0))
    self.assertFalse(var1.belongs(10))

    self.assertEqual(var1.label(1), "2")
    self.assertEqual(var1["2"], 1)

  def testEraseLabels(self):
    self.varL2.eraseLabels()
    self.assertEqual(self.varL2.domainSize(), 0)


class DiscretizedVariableTestCase(VariablesTestCase):
  def testIndexes(self):
    ticks = [-2, 0, 0.1, 4]
    inside = [-2, -1.5, -0.0, 0.0, 0.05, 0.1, math.nextafter(0.1, 0), math.nextafter(0.1, 1), 3.9, 4]
    var = gum.DiscretizedVariable("v", "v", ticks)
    empirical = gum.DiscretizedVariable("v", "v", ticks, True)
    bn = gum.BayesNet()
    bn.add(empirical)

    self.assertEqual(var.indexes(inside).tolist(), [var.index(repr(x)) for x in inside])
    values = [*inside, -3, 5, 1e300]
    for v in (empirical, bn.variable("v")):
      self.assertEqual(v.indexes(values).tolist(), [v.index(repr(x)) for x in values])
    self.assertEqual(var.indexes([]).tolist(), [])

    for x in (-3, 5):
      with self.assertRaises(gum.OutOfBounds):
        var.indexes([1, x])
    for x in (math.nan, math.inf):
      with self.assertRaises(gum.NotFound):
        empirical.indexes([1, x])
    with self.assertRaises(TypeError):
      var.indexes([[1, 2], [0, 1]])
    with self.assertRaises(ValueError):
      var.indexes(["a"])
    with self.assertRaises(NotImplementedError):
      gum.RangeVariable("r", "r", 0, 3).indexes([1])

  def testAddTicks(self):
    v = gum.DiscretizedVariable("a", "").addTick(0.5).addTick(5.9).addTick(5.99).addTick(0.1).addTick(0.23).addTick(12)
    self.assertEqual(v.varType(), gum.VarType_DISCRETIZED)

    var = gum.DiscretizedVariable("var", "test var")

    self.assertTrue(var.empty())
    self.assertEqual(var.domainSize(), 0)
    var.addTick(0.2)
    self.assertTrue(var.empty())
    self.assertEqual(var.domainSize(), 0)
    var.addTick(3)
    self.assertTrue(var.empty())
    self.assertEqual(var.domainSize(), 1)
    var.addTick(2)
    self.assertFalse(var.empty())
    self.assertEqual(var.domainSize(), 2)

    self.assertRaises(gum.DuplicateElement, var.addTick, 2)
    self.assertEqual(str(var), "var:Discretized(<[0.2;2[,[2;3]>)")

  def testNormalLimits(self):
    var = gum.DiscretizedVariable("var", "test var")

    var.addTick(2.1).addTick(2.5).addTick(2.3).addTick(2.7)
    self.assertEqual(str(var), "var:Discretized(<[2.1;2.3[,[2.3;2.5[,[2.5;2.7]>)")

    with self.assertRaises(gum.OutOfBounds):
      _ = var.index("0")
    self.assertEqual(var.index("2.1"), 0)
    self.assertEqual(var.index("2.2"), 0)
    self.assertEqual(var.index("2.3"), 1)
    self.assertEqual(var.index("2.4"), 1)
    self.assertEqual(var.index("2.5"), 2)
    self.assertEqual(var.index("2.6"), 2)
    self.assertEqual(var.index("2.7"), 2)
    with self.assertRaises(gum.OutOfBounds):
      _ = var.index("8")

  def testOrderTicks(self):
    def _testOrderTicks(i, j, k, l, m, n):
      var = gum.DiscretizedVariable("var", "test var")
      var.addTick(i).addTick(j).addTick(k).addTick(l).addTick(m).addTick(n)
      self.assertEqual(var.domainSize(), 5)
      self.assertEqual(str(var), "var:Discretized(<[1;2[,[2;3[,[3;4[,[4;5[,[5;6]>)")

    for i in range(1, 7):
      for j in range(1, 7):
        for k in range(1, 7):
          for l in range(1, 7):
            for m in range(1, 7):
              for n in range(1, 7):
                if (i + j + k + l + m + n == 21) & (i * j * k * l * m * n == 720):
                  _testOrderTicks(i, j, k, l, m, n)

  def testFastSyntax(self):
    var = gum.fastVariable("A[1,2,3,4,5,6]", 4)
    self.assertEqual(str(var), "A:Discretized(<[1;2[,[2;3[,[3;4[,[4;5[,[5;6]>)")

    var = gum.fastVariable("A[1:6:5]", 4)
    self.assertEqual(str(var), "A:Discretized(<[1;2[,[2;3[,[3;4[,[4;5[,[5;6]>)")


class NumericalDiscreteVariableTestCase(VariablesTestCase):
  def testAddValue(self):
    v = (
      gum.NumericalDiscreteVariable("a", "")
      .addValue(0.5)
      .addValue(5.9)
      .addValue(5.99)
      .addValue(0.1)
      .addValue(0.23)
      .addValue(12)
    )
    self.assertEqual(v.varType(), gum.VarType_NUMERICAL)

    var = gum.NumericalDiscreteVariable("var", "test var")

    self.assertTrue(var.empty())
    self.assertEqual(var.domainSize(), 0)
    var.addValue(0.2)
    self.assertTrue(var.empty())
    self.assertEqual(var.domainSize(), 1)
    var.addValue(3.0)
    self.assertFalse(var.empty())
    self.assertEqual(var.domainSize(), 2)
    var.addValue(2.25)
    self.assertFalse(var.empty())
    self.assertEqual(var.domainSize(), 3)

    self.assertRaises(gum.DuplicateElement, var.addValue, 2.25)
    self.assertEqual(str(var), "var:NumericalDiscrete({0.2|2.25|3})")

  def testConstructor1(self):
    var = gum.NumericalDiscreteVariable("var", "test var", [1, 3.15, 2])
    self.assertFalse(var.empty())
    self.assertEqual(var.domainSize(), 3)
    self.assertEqual(str(var), "var:NumericalDiscrete({1|2|3.15})")

  def testConstructor2(self):
    var = gum.NumericalDiscreteVariable("var", "test var", 1.2, 5.2, 5)
    self.assertFalse(var.empty())
    self.assertEqual(var.domainSize(), 5)
    self.assertEqual(str(var), "var:NumericalDiscrete({1.2|2.2|3.2|4.2|5.2})")

  def testFastSyntax(self):
    var = gum.fastVariable("A{1|1.5|6|2.9|3.14}", 4)
    self.assertEqual(str(var), "A:NumericalDiscrete({1|1.5|2.9|3.14|6})")
    with self.assertRaises(gum.InvalidArgument):
      var = gum.fastVariable("A{3.14}", 4)

    var = gum.fastVariable("A{3.14}", 1)
    self.assertEqual(str(var), "A:NumericalDiscrete({3.14})")

    var = gum.fastVariable("A{1.2:5.2:5}", 5)
    self.assertEqual(str(var), "A:NumericalDiscrete({1.2|2.2|3.2|4.2|5.2})")

    var = gum.fastVariable("A{1.2:5.2:2}", 2)
    self.assertEqual(str(var), "A:NumericalDiscrete({1.2|5.2})")

    var = gum.fastVariable("A{1.2|5.2}", 2)
    self.assertEqual(str(var), "A:NumericalDiscrete({1.2|5.2})")

    var = gum.fastVariable("A{1.2:5.2:2.8}", 2)
    self.assertEqual(str(var), "A:NumericalDiscrete({1.2|5.2})")


class DuplicateValuesTestCase(VariablesTestCase):
  def testConstructorsRefuseDuplicates(self):
    with self.assertRaises(gum.DuplicateElement):
      gum.IntegerVariable("A", "", [5, 1, 9, 1])
    with self.assertRaises(gum.DuplicateElement):
      gum.NumericalDiscreteVariable("A", "", [5.0, 1.0, 9.0, 1.0])
    with self.assertRaises(gum.DuplicateElement):
      gum.DiscretizedVariable("A", "", [5.0, 1.0, 9.0, 1.0])
    with self.assertRaises(gum.DuplicateElement):
      gum.LabelizedVariable("A", "", ["x", "y", "x"])

  def testFastSyntaxRefusesDuplicates(self):
    for fast in ["A{5|1|9|1}", "A{1.5|0.5|1.5}", "A{x|y|x}", "A[5,1,9,1]"]:
      with self.subTest(fast=fast), self.assertRaises(gum.DuplicateElement):
        gum.fastVariable(fast)


class RefusedNamesTestCase(VariablesTestCase):
  """An empty name, an ASCII control character in a name or a label: refused (InvalidArgument)."""

  def testEmptyName(self):
    for create in (
      lambda: gum.LabelizedVariable("", "", ["0", "1"]),
      lambda: gum.RangeVariable("", "", 0, 1),
      lambda: gum.IntegerVariable("", "", [1, 5]),
      lambda: gum.NumericalDiscreteVariable("", "", [0.5, 1.5]),
      lambda: gum.DiscretizedVariable("", "", [0.5, 1.5, 2.5]),
    ):
      with self.assertRaises(gum.InvalidArgument):
        create()
    var = gum.LabelizedVariable("A", "", ["0", "1"])
    with self.assertRaises(gum.InvalidArgument):
      var.setName("")
    self.assertEqual(var.name(), "A")

  def testControlCharacters(self):
    for name in ["a\nb", "a\tb", "\ra", "a\x01b", "a\x7f"]:
      with self.subTest(name=name), self.assertRaises(gum.InvalidArgument):
        gum.LabelizedVariable(name, "", ["0", "1"])
    with self.assertRaises(gum.InvalidArgument):
      gum.fastVariable("'a\nb'{x|y}")
    with self.assertRaises(gum.InvalidArgument):
      gum.fastBN("'a\nb'->c")
    with self.assertRaises(gum.InvalidArgument):
      gum.LabelizedVariable("A", "", ["x\ny", "z"])
    var = gum.LabelizedVariable("A", "", ["x", "z"])
    with self.assertRaises(gum.InvalidArgument):
      var.addLabel("t\tu")
    with self.assertRaises(gum.InvalidArgument):
      var.changeLabel(1, "z\x7f")
    self.assertEqual(var.labels(), ("x", "z"))

  def testOtherCharactersAreAccepted(self):
    var = gum.LabelizedVariable(" a b ", "", ["", " x", "it's", "a|b:c", "été"])
    self.assertEqual(var.domainSize(), 5)


ts = unittest.TestSuite()
addTests(ts, DiscreteVariableTestCase)
addTests(ts, LabelizedVariableTestCase)
addTests(ts, RangeVariableTestCase)
addTests(ts, DiscretizedVariableTestCase)
addTests(ts, NumericalDiscreteVariableTestCase)
addTests(ts, DuplicateValuesTestCase)
addTests(ts, RefusedNamesTestCase)
