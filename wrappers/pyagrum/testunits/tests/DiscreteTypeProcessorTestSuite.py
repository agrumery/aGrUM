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

import copy
import itertools
import math
import pickle
import unittest
import warnings

import numpy as np
import pandas as pd

import pyagrum as gum
from pyagrum import skbn
from pyagrum.lib.discreteTypeProcessor import DiscreteTypeProcessor, check_canonical_int, check_int

from .pyAgrumTestSuite import addTests, pyAgrumTestCase


class DiscreteTypeProcessorTestCase(pyAgrumTestCase):
  def testCheckInt(self):
    # the strings read by int(); canonical: written as Python writes the int
    for v, isInt, isCanonical in (
      ("3", True, True),
      ("-3", True, True),
      ("+3", True, False),
      ("03", True, False),
      ("\u0663", True, False),  # an Arabic-Indic 3, read by int()
      ("", False, False),
      ("-", False, False),
      ("+", False, False),
      ("\u00b2", False, False),  # a superscript 2: a digit, not read by int()
      ("1.0", False, False),
      (3, True, True),
      (True, False, False),
    ):
      with self.subTest(v=v):
        self.assertEqual(check_int(v), isInt)
        self.assertEqual(check_canonical_int(v), isCanonical)

  def testCreateVariableFromDf(self):
    X = pd.DataFrame.from_dict(
      {
        "var1": [1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 1, 2, 3],
        "var2": [
          "a",
          "b",
          "c",
          "d",
          "e",
          "f",
          "g",
          "h",
          "i",
          "j",
          "k",
          "l",
          "m",
          "n",
        ],
        "var3": [1, 2, 5, 1, 2, 5, 1, 2, 5, 1, 2, 5, 1, 2],
        "var4": [
          1.11,
          2.213,
          3.33,
          4.23,
          5.42,
          6.6,
          7.5,
          8.9,
          9.19,
          10.11,
          11.12,
          12.21,
          13.3,
          14.5,
        ],
        "var5": [1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 1],
      }
    )

    discretizer = DiscreteTypeProcessor()
    self.assertEqual(str(discretizer._createVariable("var1", X["var1"])), "var1:Range([1,11])")
    self.assertEqual(
      str(discretizer._createVariable("var2", X["var2"])),
      "var2:Labelized({a|b|c|d|e|f|g|h|i|j|k|l|m|n})",
    )
    self.assertEqual(str(discretizer._createVariable("var3", X["var3"])), "var3:Integer({1|2|5})")
    self.assertEqual(
      str(discretizer._createVariable("var4", X["var4"])),
      "var4:NumericalDiscrete({1.11|2.213|3.33|4.23|5.42|6.6|7.5|8.9|9.19|10.11|11.12|12.21|13.3|14.5})",
    )
    self.assertEqual(str(discretizer._createVariable("var5", X["var5"])), "var5:Range([1,13])")

    discretizer = DiscreteTypeProcessor(discretizationThreshold=13)
    self.assertEqual(str(discretizer._createVariable("var1", X["var1"])), "var1:Range([1,11])")
    self.assertEqual(
      str(discretizer._createVariable("var2", X["var2"])),
      "var2:Labelized({a|b|c|d|e|f|g|h|i|j|k|l|m|n})",
    )
    self.assertEqual(str(discretizer._createVariable("var3", X["var3"])), "var3:Integer({1|2|5})")
    self.assertEqual(
      str(discretizer._createVariable("var4", X["var4"])),
      "var4:Discretized(<(1.11;2.213[,[2.213;3.33[,[3.33;5.42[,[5.42;6.6[,[6.6;8.2[,[8.2;9.19[,[9.19;10.11[,[10.11;12.21[,[12.21;13.3[,[13.3;14.5)>)",
    )
    self.assertEqual(str(discretizer._createVariable("var5", X["var5"])), "var5:Range([1,13])")

    discretizer = DiscreteTypeProcessor(discretizationThreshold=11)
    self.assertEqual(str(discretizer._createVariable("var1", X["var1"])), "var1:Range([1,11])")
    self.assertEqual(
      str(discretizer._createVariable("var2", X["var2"])),
      "var2:Labelized({a|b|c|d|e|f|g|h|i|j|k|l|m|n})",
    )
    self.assertEqual(str(discretizer._createVariable("var3", X["var3"])), "var3:Integer({1|2|5})")
    self.assertEqual(
      str(discretizer._createVariable("var4", X["var4"])),
      "var4:Discretized(<(1.11;2.213[,[2.213;3.33[,[3.33;5.42[,[5.42;6.6[,[6.6;8.2[,[8.2;9.19[,[9.19;10.11[,[10.11;12.21[,[12.21;13.3[,[13.3;14.5)>)",
    )
    # var5 holds a duplicated value (1): the quantile strategy yields a zero-width bin that sklearn removes
    # (hence fewer bins than requested, as expected below) and warns about. The warning is expected here.
    with warnings.catch_warnings():
      warnings.filterwarnings("ignore", message="Bins whose width are too small", category=UserWarning)
      self.assertEqual(
        str(discretizer._createVariable("var5", X["var5"])),
        "var5:Discretized(<(1;2[,[2;4[,[4;5[,[5;6.5[,[6.5;8[,[8;9[,[9;11[,[11;12[,[12;13)>)",
      )

  def testIntegerStringsAsIntegers(self):
    # the integers are compared as integers, not as strings ("10" < "9"): same variable as for ints
    discretizer = DiscreteTypeProcessor()
    for values, expected in (
      (["8", "9", "10"], "X:Range([8,10])"),
      ([8, 9, 10], "X:Range([8,10])"),
      (["9", "10", "12"], "X:Integer({9|10|12})"),
    ):
      with self.subTest(values=values):
        self.assertEqual(str(discretizer._createVariable("X", np.array(values))), expected)

  def testBooleanCSVLeBiannic(self):
    X = pd.DataFrame.from_dict(
      {
        "var1": [
          True,
          False,
          True,
          False,
          True,
          False,
          True,
          False,
          True,
          False,
          True,
          False,
          True,
          False,
        ],
        "var2": [
          True,
          True,
          True,
          True,
          True,
          True,
          True,
          True,
          True,
          True,
          True,
          True,
          True,
          True,
        ],
        "var3": [
          False,
          False,
          False,
          False,
          False,
          False,
          False,
          False,
          False,
          False,
          False,
          False,
          False,
          False,
        ],
        "var4": [
          True,
          False,
          True,
          False,
          True,
          False,
          True,
          False,
          True,
          False,
          True,
          False,
          True,
          False,
        ],
        "var5": [
          True,
          True,
          True,
          True,
          True,
          True,
          True,
          True,
          True,
          True,
          True,
          True,
          True,
          True,
        ],
      }
    )

    tmpfilename = self.agrumSrcDir("testBooleanCSVLeBiannic.csv")
    X.to_csv(tmpfilename, index=False)
    discretizer = DiscreteTypeProcessor(
      defaultDiscretizationMethod="quantile",
      defaultNumberOfBins=7,
      discretizationThreshold=10,
    )
    # var2, var3 and var5 are constant: a variable needs at least 2 states
    audit = discretizer.audit(tmpfilename)
    self.assertEqual({name for name in audit if audit[name]["type"] == "Constant"}, {"var2", "var3", "var5"})
    self.assertEqual(audit["var1"]["type"], "Discrete")

    with self.assertWarnsRegex(UserWarning, "var2, var3, var5"):
      template = discretizer.discretizedTemplate(tmpfilename)
    self.assertEqual(template.toFast(), "var1{False|True};var4{False|True}")

  def testConstantColumnWithAMethodIsRemoved(self):
    # a method asked for a constant column cannot discretize it: the column is removed, as without parameters
    X = pd.DataFrame({"x": [0.1 * i for i in range(20)], "c": [3.14] * 20})
    y = np.array([0, 1] * 10)
    for method, param in (("quantile", 5), ("uniform", 5), ("kmeans", 5), ("NML", 5), ("CAIM", None), ("MDLP", None)):
      with self.subTest(method=method):
        discretizer = DiscreteTypeProcessor()
        discretizer.setDiscretizationParameters("c", method, param)
        self.assertEqual(discretizer.audit(X, y)["c"]["type"], "Constant")
        with self.assertWarnsRegex(UserWarning, "constant columns c"):
          template = discretizer.discretizedTemplate(X, y)
        self.assertEqual(template.names(), {"x"})

  def testConstantColumnWithAGivenDomainIsKept(self):
    X = pd.DataFrame({"x1": ["a", "b", "a", "b"], "x2": ["a", "a", "a", "a"], "x3": [1.5, 1.5, 1.5, 1.5]})
    discretizer = DiscreteTypeProcessor()
    discretizer.setDiscretizationParameters("x2", "NoDiscretization", "{a|b}")
    discretizer.setDiscretizationParameters("x3", "expert", [1, 2, 3])
    audit = discretizer.audit(X)
    self.assertEqual([audit[name]["type"] for name in ("x1", "x2", "x3")], ["Discrete", "Discrete", "Continuous"])

    with warnings.catch_warnings():
      warnings.simplefilter("error")
      template = discretizer.discretizedTemplate(X)
    self.assertEqual(template.names(), {"x1", "x2", "x3"})
    self.assertEqual(template.variable("x2").labels(), ("a", "b"))

  def testAuditKeysAndCopy(self):
    rng = np.random.default_rng(42)
    X = pd.DataFrame({"x1": rng.normal(size=200), "x2": rng.normal(size=200), "x3": rng.integers(0, 3, size=200)})
    discretizer = DiscreteTypeProcessor(defaultDiscretizationMethod="uniform", defaultNumberOfBins=3)
    discretizer.setDiscretizationParameters("x2", "quantile", 5)

    audit = discretizer.audit(X)
    self.assertEqual(set(audit["x1"]), {"method", "param", "type", "minInData", "maxInData"})
    self.assertEqual(set(audit["x2"]), {"method", "param", "type", "minInData", "maxInData"})
    self.assertEqual(set(audit["x3"]), {"method", "values", "type"})
    self.assertEqual(audit["x1"]["param"], 3)
    self.assertEqual(audit["x2"]["param"], 5)

    # the audit is a copy: the settings of the processor are not changed
    audit["x2"]["param"] = 7
    self.assertEqual(discretizer.discretizationParametersDictionary["x2"], {"method": "quantile", "param": 5})
    self.assertEqual(discretizer.audit(X)["x2"]["param"], 5)

    with self.assertWarns(DeprecationWarning):
      self.assertEqual(audit["x1"]["nbBins"], 3)
    with self.assertWarns(DeprecationWarning):
      self.assertEqual(audit["x1"].get("nbBins"), 3)
    with self.assertWarns(DeprecationWarning):
      found = "nbBins" in audit["x3"]  # here, not in assertNotIn: the warning designates the line of the test
    self.assertFalse(found)

  def testCreateVariableFromExpert(self):
    X = pd.DataFrame.from_dict(
      {
        "var1": [1, 3, 5, 6, 1, 3, 5, 6, 1, 3, 5, 6, 1, 3],
        "var2": [
          1.11,
          2.213,
          3.33,
          4.23,
          5.42,
          6.6,
          7.5,
          8.9,
          9.19,
          10.11,
          11.12,
          12.21,
          13.3,
          14.5,
        ],
      }
    )
    discretizer = DiscreteTypeProcessor()
    template = discretizer.discretizedTemplate(X)
    self.assertEqual(
      template.toFast(),
      "var1{1|3|5|6};var2{1.11|2.213|3.33|4.23|5.42|6.6|7.5|8.9|9.19|10.11|11.12|12.21|13.3|14.5}",
    )

    discretizer = DiscreteTypeProcessor()
    discretizer.setDiscretizationParameters("var2", "expert", [0, 5, 10, 15])
    template = discretizer.discretizedTemplate(X)
    self.assertEqual(template.toFast(), "var1{1|3|5|6};var2+[0,5,10,15]")

    discretizer = DiscreteTypeProcessor()
    discretizer.setDiscretizationParameters("var1", "NoDiscretization", "{1|2|3|5|6|7}")
    discretizer.setDiscretizationParameters("var2", "expert", [0, 5, 10, 15])
    template = discretizer.discretizedTemplate(X)
    self.assertEqual(template.toFast(), "var1{1|2|3|5|6|7};var2+[0,5,10,15]")

    with self.assertRaises(ValueError):
      discretizer = DiscreteTypeProcessor()
      discretizer.setDiscretizationParameters("var1", "NoDiscretization", "{1|3|5|7}")
      discretizer.setDiscretizationParameters("var2", "expert", [0, 5, 10, 15])
      template = discretizer.discretizedTemplate(X)
      self.assertEqual(template.toFast(), "var1{1|2|3|5|6|7};var2+[0,5,10,15]")

    with self.assertRaises(ValueError):
      discretizer = DiscreteTypeProcessor()
      discretizer.setDiscretizationParameters("var1", "NoDiscretization", None)
      discretizer.setDiscretizationParameters("var2", "expert", [0, 5, 10, 15])
      template = discretizer.discretizedTemplate(X)
      self.assertEqual(template.toFast(), "var1{1|2|3|5|6|7};var2+[0,5,10,15]")

  def testCreateVariableFromExpert2(self):
    X = pd.DataFrame.from_dict(
      {
        "var1": [1, 3, 5, 6, 1, 2, 5, 6, 1, 3, 4, 6, 1, 3],
        "var2": [
          "A",
          "B",
          "C",
          "D",
          "E",
          "B",
          "G",
          "B",
          "B",
          "B",
          "B",
          "B",
          "A",
          "A",
        ],
      }
    )
    discretizer = DiscreteTypeProcessor()
    template = discretizer.discretizedTemplate(X)
    self.assertEqual(template.toFast(), "var1[1,6];var2{A|B|C|D|E|G}")

    discretizer = DiscreteTypeProcessor()
    discretizer.setDiscretizationParameters("var1", "NoDiscretization", "[0,6]")
    template = discretizer.discretizedTemplate(X)
    self.assertEqual(template.toFast(), "var1[7];var2{A|B|C|D|E|G}")

    with self.assertRaises(ValueError):
      discretizer = DiscreteTypeProcessor()
      discretizer.setDiscretizationParameters("var1", "NoDiscretization", "[3,5]")
      template = discretizer.discretizedTemplate(X)
      self.assertEqual(template.toFast(), "var1{1|2|3|5|6|7};var2+[0,5,10,15]")

    with self.assertRaises(ValueError):
      discretizer = DiscreteTypeProcessor()
      discretizer.setDiscretizationParameters("var2", "expert", [0, 5, 10, 15])
      template = discretizer.discretizedTemplate(X)
      self.assertEqual(template.toFast(), "var1{1|2|3|5|6|7};var2+[0,5,10,15]")

  def testDeepCopyPreservesRulesAndIsIndependent(self):
    discretizer = DiscreteTypeProcessor(
      defaultDiscretizationMethod="uniform",
      defaultNumberOfBins=5,
      discretizationThreshold=10,
    )
    discretizer.setDiscretizationParameters("var1", "kmeans", 4)
    discretizer.setDiscretizationParameters("var2", "quantile", 3)
    discretizer.setDiscretizationParameters("var3", "NoDiscretization", "[1,5]")

    discretizerCopy = copy.deepcopy(discretizer)

    # same content right after the copy
    self.assertIsNot(discretizerCopy, discretizer)
    self.assertEqual(discretizerCopy.discretizationParametersDictionary, discretizer.discretizationParametersDictionary)
    self.assertEqual(discretizerCopy.defaultMethod, discretizer.defaultMethod)
    self.assertEqual(discretizerCopy.defaultParamDiscretizationMethod, discretizer.defaultParamDiscretizationMethod)
    self.assertEqual(discretizerCopy.discretizationThreshold, discretizer.discretizationThreshold)

    # mutating the copy (as BNClassifier.fit does) must not affect the original: this is exactly
    # the property that lets fit() work on a deepcopy of type_processor without mutating the
    # constructor parameter (see check_estimators_overwrite_params compliance)
    discretizerCopy.setDiscretizationParameters("var4", "MDLP")
    discretizerCopy.numberOfContinuous += 3
    discretizerCopy.totalNumberOfBins += 12
    discretizerCopy.clear()

    self.assertNotIn("var4", discretizer.discretizationParametersDictionary)
    self.assertIn("var4", discretizerCopy.discretizationParametersDictionary)
    self.assertEqual(discretizer.numberOfContinuous, 0)
    self.assertEqual(discretizer.totalNumberOfBins, 0)
    self.assertEqual(
      discretizer.discretizationParametersDictionary,
      {
        "var1": {"method": "kmeans", "param": 4},
        "var2": {"method": "quantile", "param": 3},
        "var3": {"method": "NoDiscretization", "param": "[1,5]"},
      },
    )

  def testMDLPWithoutInformativeCutRaises(self):
    # x carries no information about y: MDLP accepts no cut point, and a variable with a single state is refused
    rng = np.random.default_rng(0)
    X = pd.DataFrame({"x": rng.normal(size=300)})
    y = pd.Series((rng.random(300) < 0.5).astype(int))
    discretizer = DiscreteTypeProcessor(defaultDiscretizationMethod="MDLP")
    with self.assertRaisesRegex(ValueError, "MDLP"):
      discretizer.discretizedTemplate(X, y)

  def testMDLPFindsTheThreshold(self):
    rng = np.random.default_rng(1)
    x = rng.uniform(0, 10, size=300)
    X = pd.DataFrame({"x": x})
    y = pd.Series((x > 6).astype(int))
    discretizer = DiscreteTypeProcessor(defaultDiscretizationMethod="MDLP")
    var = discretizer.discretizedTemplate(X, y).variable("x")
    self.assertEqual(var.domainSize(), 2)
    self.assertAlmostEqual(var.ticks()[1], 6, delta=0.2)

  def testMDLPWithThreeClasses(self):
    rng = np.random.default_rng(3)
    x = rng.uniform(0, 9, size=300)
    X = pd.DataFrame({"x": x})
    y = pd.Series(np.where(x < 3, "a", np.where(x < 6, "b", "c")))
    discretizer = DiscreteTypeProcessor(defaultDiscretizationMethod="MDLP")
    var = discretizer.discretizedTemplate(X, y).variable("x")
    self.assertEqual(var.domainSize(), 3)
    self.assertAlmostEqual(var.ticks()[1], 3, delta=0.2)
    self.assertAlmostEqual(var.ticks()[2], 6, delta=0.2)

  def testCAIMWithThreeClasses(self):
    rng = np.random.default_rng(4)
    x = rng.uniform(0, 9, size=300)
    X = pd.DataFrame({"x": x})
    y = pd.Series(np.where(x < 3, 0, np.where(x < 6, 1, 2)))
    discretizer = DiscreteTypeProcessor(defaultDiscretizationMethod="CAIM")
    var = discretizer.discretizedTemplate(X, y).variable("x")
    # at least as many intervals as classes, and the two class boundaries are found
    self.assertGreaterEqual(var.domainSize(), 3)
    for boundary in (3, 6):
      self.assertTrue(any(abs(t - boundary) < 0.2 for t in var.ticks()[1:-1]))

  def testCutBetweenConsecutiveFloatsIsDropped(self):
    # the middle of two consecutive floats is rounded onto one of them, here onto the first edge: this cut cannot be
    # represented and is dropped (the variable is still created, with distinct ticks)
    v = 1.0
    w = np.nextafter(v, 2.0)
    X = pd.DataFrame({"x": [v] * 30 + [w] * 30 + list(np.linspace(3, 4, 60))})
    y = pd.Series([0] * 30 + [1] * 30 + [2] * 30 + [0] * 30)
    for method in ("MDLP", "CAIM"):
      with self.subTest(method=method):
        var = DiscreteTypeProcessor(defaultDiscretizationMethod=method).discretizedTemplate(X, y).variable("x")
        ticks = var.ticks()
        self.assertEqual(len(ticks), len(set(ticks)))
        self.assertGreaterEqual(var.domainSize(), 2)

  def testQuantileIsolatesADominantValue(self):
    # 0 holds more than 90% of the samples and is the minimum (or the maximum): all the quantiles fall on it, hence a
    # single bin (refused); instead, 0 gets its own bin and the other values another one, with a warning
    others = list(np.random.default_rng(5).uniform(1, 5, size=40))
    for sign in (1, -1):
      with self.subTest(sign=sign), warnings.catch_warnings():
        # sklearn also warns about the bins it removes
        warnings.filterwarnings("ignore", message="Bins whose width are too small", category=UserWarning)
        X = pd.DataFrame({"x": [0.0] * 500 + [sign * v for v in others]})
        with self.assertWarnsRegex(UserWarning, "own bin"):
          var = DiscreteTypeProcessor(defaultDiscretizationMethod="quantile").discretizedTemplate(X).variable("x")
        self.assertEqual(var.domainSize(), 2)
        self.assertNotEqual(var.index("0"), var.index(str(sign * min(others))))

  def testExpertDuplicateTicksRaise(self):
    # the ticks given by the user are not modified: a tick given twice is refused
    X = pd.DataFrame({"x": [0.5, 1.5, 2.5, 3.5]})
    discretizer = DiscreteTypeProcessor()
    discretizer.setDiscretizationParameters("x", "expert", [0, 1, 1, 4])
    with self.assertRaises(gum.DuplicateElement):
      discretizer.discretizedTemplate(X)

  @staticmethod
  def _nmlCriterion(cuts, candidates, counts, epsilon, E):
    # criterion (24) of Kontkanen and Myllymaki (2007) for the histogram whose bins end at candidates[cuts]
    n = int(counts[-1])

    def regret(K, h):
      if h == 0 or K == 1:
        return 1.0
      c1 = 1.0
      c2 = sum(math.comb(h, k) * (k / h) ** k * ((h - k) / h) ** (h - k) for k in range(h + 1))
      for j in range(3, K + 1):
        c1, c2 = c2, c2 + h * c1 / (j - 2)
      return c2

    value, previous = 0.0, 0
    for e in cuts:
      h = counts[e] - counts[previous]
      if h > 0:
        value -= h * (math.log(epsilon * h) - math.log((candidates[e] - candidates[previous]) * n))
      previous = e
    K = len(cuts)
    # E counts both end points, hence E - 2 inner candidate cut points
    return value + math.log(regret(K, n)) + math.log(math.comb(E - 2, K - 1))

  def testNMLIsOptimal(self):
    # exhaustive search over all the cut point sets: NML must return the one with the smallest criterion
    rng = np.random.default_rng(5)
    values = np.array([0.0, 1.0, 2.0, 3.0, 5.0, 6.0, 7.0, 9.0])
    kMax = 4
    for _ in range(10):
      x = rng.choice(values, size=40, p=rng.dirichlet(np.ones(len(values))))
      possible = np.unique(x)
      # candidate cut points: midpoints of consecutive values, range extended by half the smallest gap on both sides
      epsilon = np.amin(possible[1:] - possible[:-1])
      candidates = np.concatenate(
        [[possible[0] - epsilon / 2], (possible[1:] + possible[:-1]) / 2, [possible[-1] + epsilon / 2]]
      )
      counts = np.array([np.sum(x <= c) for c in candidates])
      E = len(candidates)
      best = min(
        (self._nmlCriterion(list(inner) + [E - 1], candidates, counts, epsilon, E), list(inner) + [E - 1])
        for K in range(2, kMax + 1)
        for inner in itertools.combinations(range(1, E - 1), K - 1)
      )
      expected = [candidates[0]] + [candidates[e] for e in best[1]]
      discretizer = DiscreteTypeProcessor(discretizationThreshold=1)
      discretizer.setDiscretizationParameters("x", "NML", kMax)
      found = discretizer.discretizedTemplate(pd.DataFrame({"x": x})).variable("x").ticks()
      np.testing.assert_allclose(found, expected)

  def testNMLWithManySamples(self):
    # more than a thousand samples in a bin: the regret must stay finite
    rng = np.random.default_rng(6)
    x = np.round(np.concatenate([rng.normal(0, 1, size=1000), rng.normal(10, 1, size=1000)]), 1)
    X = pd.DataFrame({"x": x})
    discretizer = DiscreteTypeProcessor(defaultDiscretizationMethod="NML", discretizationThreshold=10)
    ticks = discretizer.discretizedTemplate(X).variable("x").ticks()
    self.assertTrue(np.all(np.isfinite(ticks)))
    # the bin that contains the gap between the two clusters contains few samples
    counts, _ = np.histogram(x, bins=ticks)
    self.assertLess(counts[np.searchsorted(ticks, 5) - 1], 0.05 * len(x))

  def testElbowMethod(self):
    rng = np.random.default_rng(2)
    X = pd.DataFrame({"z": rng.uniform(0, 1, size=300)})
    discretizer = DiscreteTypeProcessor(defaultDiscretizationMethod="uniform", defaultNumberOfBins="elbowMethod")
    var = discretizer.discretizedTemplate(X).variable("z")
    self.assertTrue(2 <= var.domainSize() <= 15)

    # three well separated clusters: the elbow is at three bins
    X = pd.DataFrame({"z": np.concatenate([rng.normal(m, 0.1, size=100) for m in (0, 5, 10)])})
    discretizer = DiscreteTypeProcessor(defaultDiscretizationMethod="kmeans", defaultNumberOfBins="elbowMethod")
    self.assertEqual(discretizer.discretizedTemplate(X).variable("z").domainSize(), 3)

  def testThresholdFromTheConfiguration(self):
    self.assertEqual(DiscreteTypeProcessor().discretizationThreshold, 25)
    X = pd.DataFrame({"x": [i + 0.5 for i in range(30)] * 2})
    gum.config.push()
    try:
      gum.config["learning", "discretizationThreshold"] = 30
      discretizer = DiscreteTypeProcessor()
      classifier = skbn.createBNClassifier()
    finally:
      gum.config.pop()
    # read when the processor is created
    self.assertEqual(discretizer.discretizationThreshold, 30)
    self.assertEqual(classifier.type_processor.discretizationThreshold, 30)
    self.assertEqual(discretizer.discretizedTemplate(X).variable("x").varType(), gum.VarType_NUMERICAL)
    self.assertEqual(DiscreteTypeProcessor().discretizedTemplate(X).variable("x").varType(), gum.VarType_DISCRETIZED)
    # an explicit value is kept
    self.assertEqual(DiscreteTypeProcessor(discretizationThreshold=3).discretizationThreshold, 3)

  def testDiscretizationRatio(self):
    X = pd.DataFrame(
      {
        "many": [i + 0.5 for i in range(100)],
        "half": [i // 2 + 0.5 for i in range(100)],
        "text": [f"t{i}" for i in range(100)],
      }
    )
    for discretizer in (
      DiscreteTypeProcessor(discretizationRatio=0.8),
      skbn.createBNClassifier(discretizationRatio=0.8).type_processor,
    ):
      audit = discretizer.audit(X)
      self.assertEqual([audit[name]["type"] for name in X.columns], ["Continuous", "Discrete", "Discrete"])
      template = discretizer.discretizedTemplate(X)
      self.assertEqual(
        [template.variable(name).varType() for name in X.columns],
        [gum.VarType_DISCRETIZED, gum.VarType_NUMERICAL, gum.VarType_LABELIZED],
      )

  def testPickle(self):
    X = pd.DataFrame({"many": [i + 0.5 for i in range(100)], "half": [i // 2 + 0.5 for i in range(100)]})

    def types(processor):
      audit = processor.audit(X)
      return [audit[name]["type"] for name in X.columns]

    for arguments, expected in (
      ({}, ["Continuous", "Continuous"]),
      ({"discretizationThreshold": 60}, ["Continuous", "Discrete"]),
      ({"discretizationRatio": 0.8}, ["Continuous", "Discrete"]),
    ):
      with self.subTest(arguments=arguments):
        processor = DiscreteTypeProcessor(**arguments)
        restored = pickle.loads(pickle.dumps(processor))
        self.assertEqual(restored.__dict__, processor.__dict__)
        self.assertEqual(types(restored), expected)

    # pyAgrum <= 3.5.1: no discretizationRatio, a threshold less than 1 was a proportion
    for threshold, expected in ((25, (25, None)), (60, (60, None)), (0.8, (None, 0.8))):
      with self.subTest(formerThreshold=threshold):
        state = {**DiscreteTypeProcessor().__dict__, "discretizationThreshold": threshold}
        del state["discretizationRatio"]
        former = DiscreteTypeProcessor.__new__(DiscreteTypeProcessor)
        former.__setstate__(state)
        self.assertEqual((former.discretizationThreshold, former.discretizationRatio), expected)
        self.assertEqual(types(former), ["Continuous", "Continuous" if threshold == 25 else "Discrete"])

  def testInvalidThresholdAndRatio(self):
    for create in (DiscreteTypeProcessor, skbn.createBNClassifier):
      for arguments in (
        {"discretizationThreshold": 10, "discretizationRatio": 0.5},
        {"discretizationThreshold": -1},
        {"discretizationThreshold": float("nan")},
        {"discretizationRatio": 0},
        {"discretizationRatio": 1.5},
        {"discretizationRatio": float("nan")},
      ):
        with self.subTest(create=create, arguments=arguments), self.assertRaises(ValueError):
          create(**arguments)

  def testThresholdAndRatioSetAfterTheConstruction(self):
    X = pd.DataFrame({"x": [i % 30 for i in range(300)]})  # 30 distinct values: 10 %
    processor = DiscreteTypeProcessor()

    def check(threshold, ratio, expected):
      self.assertEqual((processor.discretizationThreshold, processor.discretizationRatio), (threshold, ratio))
      self.assertEqual(processor.audit(X)["x"]["type"], expected)

    check(25, None, "Continuous")
    processor.discretizationThreshold = 40
    check(40, None, "Discrete")
    processor.discretizationRatio = 0.05
    check(None, 0.05, "Continuous")
    with self.assertWarnsRegex(DeprecationWarning, "deprecated after 3.5.1, use discretizationRatio") as context:
      processor.discretizationThreshold = 0.95
    self.assertEqual(context.filename, __file__)
    check(None, 0.95, "Discrete")

    # an invalid value changes nothing
    for name, value in (("discretizationThreshold", -1), ("discretizationRatio", 1.5), ("discretizationRatio", 0)):
      with self.subTest(name=name, value=value), self.assertRaises(ValueError):
        setattr(processor, name, value)
      check(None, 0.95, "Discrete")

    # None: the threshold of the configuration
    processor.discretizationRatio = None
    check(25, None, "Continuous")
    processor.discretizationThreshold = 40
    processor.discretizationRatio = None
    check(40, None, "Discrete")
    processor.discretizationThreshold = None
    check(25, None, "Continuous")

  def testThresholdLessThanOneIsDeprecated(self):
    for create in (DiscreteTypeProcessor, skbn.createBNClassifier):
      with self.assertWarnsRegex(DeprecationWarning, "deprecated after 3.5.1, use discretizationRatio") as context:
        created = create(discretizationThreshold=0.8)
      self.assertEqual(context.filename, __file__)
      processor = getattr(created, "type_processor", created)
      self.assertEqual(processor.discretizationRatio, 0.8)
      self.assertIsNone(processor.discretizationThreshold)


ts = unittest.TestSuite()
addTests(ts, DiscreteTypeProcessorTestCase)
