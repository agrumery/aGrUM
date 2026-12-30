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

import gc
import unittest

import numpy

import pyagrum as gum

from .pyAgrumTestSuite import addTests, pyAgrumTestCase


class TestInstantiation(pyAgrumTestCase):
  def testInPlaceOperatorsKeepOwnership(self):
    a = gum.RangeVariable("a", "", 3)
    i = gum.Instantiation()
    i.add(a)
    i += 2
    self.assertTrue(i.thisown)
    i -= 1
    self.assertTrue(i.thisown)
    self.assertEqual(i.val(a), 1)

  def testAddKeepsTheVariablesAlive(self):
    def var(name):
      return gum.RangeVariable(name, name, 0, 1)

    def copied():
      return gum.Instantiation(gum.Instantiation().add(var("X")))

    def looped():
      return next(gum.Instantiation().add(var("X")).loopIn())

    def fromModel():
      return gum.Instantiation().addVarsFromModel(gum.fastBN("X->Y"), ["X"])

    def fromTensor():
      return gum.Instantiation().add(gum.Tensor().add(var("X")).variable(0))

    def erased():
      i = gum.Instantiation().add(var("X"))
      copy = gum.Instantiation(i)
      i.erase("X")
      return copy

    for build in (lambda: gum.Instantiation().add(var("X")), copied, looped, fromModel, fromTensor, erased):
      with self.subTest(build=build.__name__):
        inst = build()
        gc.collect()
        others = [var(f"Z{n}") for n in range(200)]  # reuse the memory of the variables destroyed too early
        self.assertEqual(str(inst), "<X:0>")
        self.assertEqual(len(others), 200)

    self.assertEqual(str(gum.Instantiation().add(var("X")).add(var("Y"))), "<X:0|Y:0>")

  def testSetterAndGetter(self):
    bn = gum.fastBN("a{chaud|tiede|froid}->b[5]<-c->d->e;c->e")
    i = bn.completeInstantiation()
    self.assertEqual(str(i), "<a:chaud|b:0|c:0|d:0|e:0>")
    i["c"] = 1
    self.assertEqual(str(i), "<a:chaud|b:0|c:1|d:0|e:0>")
    i["e"] = i["c"]
    self.assertEqual(str(i), "<a:chaud|b:0|c:1|d:0|e:1>")
    i["a"] = 1
    self.assertEqual(str(i), "<a:tiede|b:0|c:1|d:0|e:1>")
    i["a"] = "froid"
    self.assertEqual(str(i), "<a:froid|b:0|c:1|d:0|e:1>")

    with self.assertRaises(gum.OutOfBounds):
      i["e"] = 1000

    with self.assertRaises(gum.NotFound):
      i["z"] = 0

  def testFromDictAndToDict(self):
    bn = gum.fastBN("a{chaud|tiede|froid}->b[5]<-c->d->e;c->e")
    i = bn.completeInstantiation()
    self.assertEqual(i.todict(withLabels=False), {"a": 0, "b": 0, "c": 0, "d": 0, "e": 0})
    self.assertEqual(i.todict(withLabels=True), {"a": "chaud", "b": "0", "c": "0", "d": "0", "e": "0"})
    self.assertEqual(i.todict(), {"a": 0, "b": 0, "c": 0, "d": 0, "e": 0})
    i.fromdict({"a": "tiede", "bar": "foo"})
    self.assertEqual(i.todict(withLabels=False), {"a": 1, "b": 0, "c": 0, "d": 0, "e": 0})
    self.assertEqual(i.todict(withLabels=True), {"a": "tiede", "b": "0", "c": "0", "d": "0", "e": "0"})
    self.assertEqual(i.todict(), {"a": 1, "b": 0, "c": 0, "d": 0, "e": 0})

  def testFromDictWithIntegersOfNumpy(self):
    bn = gum.fastBN("a[3]->b")
    i = bn.completeInstantiation()
    for integer in (numpy.int64, numpy.int32, numpy.uint8):
      for value in range(3):
        self.assertEqual(i.fromdict({"a": integer(value)}).todict(), {"a": value, "b": 0})
    i.fromdict({"a": numpy.array([0, 2])[1]})
    self.assertEqual(i.todict(), {"a": 2, "b": 0})

    # nothing changed by a value refused
    for value in (-1, numpy.int64(-1), 3, numpy.int64(3)):
      with self.assertRaisesRegex(gum.InvalidArgument, f"The value {value} is not in the domain of a"):
        i.fromdict({"a": value})
    for value in (1.0, numpy.float64(1), None):
      with self.assertRaises(gum.InvalidArgument):
        i.fromdict({"a": value})
    self.assertEqual(i.todict(), {"a": 2, "b": 0})

  def testIntTooLargeRaisesOverflowError(self):
    # an int which does not fit in a C long raises the OverflowError of Python
    bn = gum.fastBN("a->b")
    i = bn.completeInstantiation()
    with self.assertRaises(OverflowError):
      i.fromdict({"a": 2**70})
    with self.assertRaises(OverflowError):
      gum.Instantiation(bn.cpt("b")).fromdict({"a": 2**70})
    # no Python error is left pending
    i.fromdict({"a": 1})
    self.assertEqual(i.todict()["a"], 1)

  def testOperatorEqual(self):
    bn = gum.fastBN("a{chaud|tiede|froid}->b[5]<-c->d->e;c->e")
    i = bn.completeInstantiation()
    j = bn.completeInstantiation()
    self.assertEqual(i, j)
    while not i.end():
      self.assertEqual(i, j)
      i.inc()
      self.assertNotEqual(i, j)
      j.inc()

    k = gum.Instantiation()
    self.assertNotEqual(i, k)  # not the same size
    k.inc()
    self.assertEqual(i, k)  # both are in overflow => equals

  def testChainingAdd(self):
    bn = gum.fastBN("A->B")
    i = bn.completeInstantiation()
    m1 = gum.Instantiation().add(bn.variable("A")).add(bn.variable("B"))
    m2 = gum.Instantiation().add(bn.variable("B")).add(bn.variable("A"))

    self.assertEqual(i, m1)
    self.assertEqual(i, m2)
    m1.inc()
    self.assertNotEqual(i, m1)

    i = gum.Instantiation().addVarsFromModel(bn, ["A", "B"])
    m1 = gum.Instantiation().add(bn.variable("A")).add(bn.variable("B"))
    m2 = gum.Instantiation().add(bn.variable("B")).add(bn.variable("A"))

    self.assertEqual(i, m1)
    self.assertEqual(i, m2)
    m1.inc()
    self.assertNotEqual(i, m1)

    i = gum.Instantiation().addVarsFromModel(bn, ["B", "A"])
    m1 = gum.Instantiation().add(bn.variable("A")).add(bn.variable("B"))
    m2 = gum.Instantiation().add(bn.variable("B")).add(bn.variable("A"))

    self.assertEqual(i, m1)
    self.assertEqual(i, m2)
    m1.inc()
    self.assertNotEqual(i, m1)

  def testLoopIn(self):
    bn = gum.fastBN("a{chaud|tiede|froid}->b[5]<-c->d->e;c->e")
    for p, i in enumerate(bn.completeInstantiation().loopIn()):
      if p == 0:
        self.assertEqual(str(i), "<a:chaud|b:0|c:0|d:0|e:0>")
        if p == 63:
          self.assertEqual(str(i), "<a:chaud|b:1|c:0|d:0|e:1>")
        if p == 104:
          self.assertEqual(str(i), "<a:froid|b:4|c:0|d:1|e:1>")
    self.assertEqual(p, 119)
    self.assertEqual(str(i), "<a:froid|b:4|c:1|d:1|e:1>")

  def testReorderWithAList(self):
    bn = gum.fastBN("A->B->C;D")
    inst = bn.completeInstantiation()

    def order(v):
      inst.reorder(v)
      return [x.name() for x in inst.variablesSequence()]

    self.assertEqual(order(["C", "unknown", "A"]), ["C", "A", "B", "D"])  # an unknown name is ignored
    self.assertEqual(order([bn.variable("D"), bn.variable("B")])[:2], ["D", "B"])
    self.assertEqual(order((bn.variable("B"), "C"))[:2], ["B", "C"])
    other = gum.fastBN("X->Y")
    self.assertEqual(order([other.variable("X"), "A"])[:1], ["A"])  # as a variable of another model
    with self.assertRaises(gum.DuplicateElement):
      inst.reorder(["A", "A"])
    with self.assertRaises(TypeError):
      inst.reorder([1])
    with self.assertRaises(TypeError):
      inst.reorder(3)

  def testIsSlave(self):
    bn = gum.fastBN("A->B")
    inst = gum.Instantiation(bn.cpt("B"))
    self.assertTrue(inst.isSlave())
    inst.setMutable()
    self.assertFalse(inst.isSlave())
    self.assertFalse(gum.Instantiation().isSlave())

  def testIsMutableIsDeprecated(self):
    # transitory: to be removed with the deprecated isMutable
    if not hasattr(gum.Instantiation, "isMutable"):
      self.skipTest("isMutable removed")
    bn = gum.fastBN("A->B")
    inst = gum.Instantiation(bn.cpt("B"))
    with self.assertWarns(DeprecationWarning):
      self.assertTrue(inst.isMutable())


ts = unittest.TestSuite()
addTests(ts, TestInstantiation)
