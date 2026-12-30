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

import numpy as np

import pyagrum as gum

from .pyAgrumTestSuite import addTests, pyAgrumTestCase


class GenerateCSVTestCase(pyAgrumTestCase):
  def testSimpleUse(self):
    bn = gum.fastBN("A->B->C;A->D->C;D->E;")
    gum.generateSample(bn, 30, self.agrumSrcDir("genere.csv"))


class BNDatabaseGeneratorTestCase(pyAgrumTestCase):
  def testConstructor(self):
    bn = gum.fastBN("A->B->C;A->D->C;D->E;")
    _ = gum.BNDatabaseGenerator(bn)

  def testKeepsTheBNAlive(self):
    # the generator only references its BN: without a reference kept by the Python generator, the
    # temporary BN was freed and drawSamples crashed
    generator = gum.BNDatabaseGenerator(gum.fastBN("A->B->C;A->D->C;D->E;"))
    generator.drawSamples(100)
    self.assertEqual(generator.samplesNbRows(), 100)

  def testSetVarOrder(self):
    bn = gum.loadBN(self.agrumSrcDir("survey.bgum"))
    dbgen = gum.BNDatabaseGenerator(bn)

    dbgen.setVarOrderFromCSV(self.agrumSrcDir("survey1.csv"))
    self.assertEqual(dbgen.varOrderNames(), ("E", "A", "O", "T", "R", "S"))

    dbgen.setVarOrder(["A", "E", "O", "R", "S", "T"])
    self.assertEqual(dbgen.varOrderNames(), ("A", "E", "O", "R", "S", "T"))

    with self.assertRaises(gum.FatalError):
      dbgen.setVarOrder(["A", "E", "O", "R", "A", "S", "T"])

    with self.assertRaises(gum.FatalError):
      dbgen.setVarOrder(["A", "O", "R", "S", "T"])

    with self.assertRaises(gum.NotFound):
      dbgen.setVarOrder(["A", "O", "R", "S", "T", "X"])

  def testSetVarOrderByIds(self):
    bn = gum.fastBN("A->B->C;A->D")
    dbgen = gum.BNDatabaseGenerator(bn)

    dbgen.setVarOrder(["D", "B", "A", "C"])
    order = dbgen.varOrder()
    self.assertEqual(order, tuple(bn.idFromName(n) for n in "DBAC"))

    dbgen.setTopologicalVarOrder()
    dbgen.setVarOrder(order)  # what varOrder returns is accepted
    self.assertEqual(dbgen.varOrder(), order)
    self.assertEqual(dbgen.varOrderNames(), ("D", "B", "A", "C"))

    dbgen.setVarOrder([bn.idFromName("C"), "A", bn.idFromName("D"), "B"])  # ids and names
    self.assertEqual(dbgen.varOrderNames(), ("C", "A", "D", "B"))
    dbgen.setVarOrder(n for n in "ABCD")  # any iterable
    self.assertEqual(dbgen.varOrderNames(), ("A", "B", "C", "D"))

    for wrong in ([0, 1, 2], [0, 1, 2, 2], [0, 1, 2, 4], [0, 1, 2, -1]):
      with self.assertRaises(gum.FatalError):
        dbgen.setVarOrder(wrong)
    with self.assertRaises(gum.NotFound):
      dbgen.setVarOrder([0, 1, 2, "X"])
    for wrong in ("ABCD", 3, None, [0, 1, 2, 1.5]):
      with self.assertRaises(TypeError):
        dbgen.setVarOrder(wrong)
    self.assertEqual(dbgen.varOrderNames(), ("A", "B", "C", "D"))  # unchanged by a refused order

  def testCSVWithOneVariable(self):
    # the header of a csv file with one column has no separator: it used to give no variable
    dbgen = gum.BNDatabaseGenerator(gum.fastBN("A"))
    dbgen.drawSamples(5)
    with tempfile.TemporaryDirectory() as tmp:
      csv = os.path.join(tmp, "onevar.csv")
      dbgen.toCSV(csv)
      dbgen.setVarOrderFromCSV(csv)
      dbgen.toCSV(csv, True, True, ",", True)  # append, order checked
      with open(csv, encoding="utf-8") as f:
        lines = f.read().splitlines()
    self.assertEqual(lines[0], "A")
    self.assertEqual(len(lines), 11)

  def testEmptyCSVSeparator(self):
    dbgen = gum.BNDatabaseGenerator(gum.fastBN("A->B"))
    dbgen.drawSamples(5)
    with tempfile.TemporaryDirectory() as tmp:
      csv = os.path.join(tmp, "emptysep.csv")
      with self.assertRaises(gum.InvalidArgument):
        dbgen.toCSV(csv, True, False, "")
      dbgen.toCSV(csv)
      with self.assertRaises(gum.InvalidArgument):
        dbgen.setVarOrderFromCSV(csv, "")

  def testVarOrderWithLargeIds(self):
    # ids above 256 are not cached by Python: an over-released element would corrupt memory
    bn = gum.randomBN(n=300)
    dbgen = gum.BNDatabaseGenerator(bn)
    for _ in range(50):
      order = dbgen.varOrder()
      self.assertEqual(sorted(order), sorted(bn.nodes()))
      del order

  def testDrawSamples(self):
    bn = gum.fastBN("A->B[4]->C;A->D->C;D->E[3];")
    dbgen = gum.BNDatabaseGenerator(bn)

    jointe = gum.Tensor().fillWith(1)
    for i in bn.nodes():
      jointe *= bn.cpt(i)
    entropy = jointe.entropy()

    # drawSamples(n) returns the log2-likelihood of the n samples: -ll/n estimates the entropy, with a standard
    # error sigma/sqrt(n), sigma being the standard deviation of log2 p under the joint distribution
    p = jointe.toarray().flatten()
    p = p[p > 0]
    sigma = np.sqrt((p * np.log2(p) ** 2).sum() - entropy**2)
    for n in (100, 10000, 100000):
      self.assertAlmostEqual(entropy, -dbgen.drawSamples(n) / n, delta=5 * sigma / np.sqrt(n))


ts = unittest.TestSuite()
addTests(ts, GenerateCSVTestCase)
addTests(ts, BNDatabaseGeneratorTestCase)
