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

import numpy as np
import pandas as pd

import pyagrum as gum
from pyagrum.explain import MarginalShallValues

from .pyAgrumTestSuite import addTests, pyAgrumTestCase


class ShallMarginalTest(pyAgrumTestCase):
  def create_data():
    # Load the data
    data = pd.read_csv("tests/resources/iris.csv", index_col="Id").drop(columns=["Species"])

    data["PetalLengthCm"] = pd.cut(data["PetalLengthCm"], 5, right=True, labels=[0, 1, 2, 3, 4], include_lowest=False)
    data["PetalWidthCm"] = pd.cut(data["PetalWidthCm"], 5, right=True, labels=[0, 1, 2, 3, 4], include_lowest=False)
    data["SepalLengthCm"] = pd.cut(data["SepalLengthCm"], 5, right=True, labels=[0, 1, 2, 3, 4], include_lowest=False)
    data["SepalWidthCm"] = pd.cut(data["SepalWidthCm"], 5, right=True, labels=[0, 1, 2, 3, 4], include_lowest=False)

    learner = gum.BNLearner(data)
    bn = learner.learnBN()
    explainer = MarginalShallValues(bn, background=(data, True), log=True)

    inst = gum.Instantiation()
    for var in bn.ids(data.columns):
      inst.add(bn.variable(var))
    return bn, data, explainer, inst

  def test__shap_1dim(self):
    bn, data, explainer, inst = ShallMarginalTest.create_data()

    instance_0 = {"SepalLengthCm": 1, "SepalWidthCm": 3, "PetalLengthCm": 0, "PetalWidthCm": 0}
    instance_1 = {"SepalLengthCm": 0, "SepalWidthCm": 2, "PetalLengthCm": 0, "PetalWidthCm": 0}
    instance_2 = {"SepalLengthCm": 1, "SepalWidthCm": 3, "PetalLengthCm": 0, "PetalWidthCm": 0}
    instance_3 = {"SepalLengthCm": 1, "SepalWidthCm": 3, "PetalLengthCm": 0, "PetalWidthCm": 0}
    instance_4 = {"SepalLengthCm": 4, "SepalWidthCm": 3, "PetalLengthCm": 4, "PetalWidthCm": 3}

    joint0 = sum(list(explainer.compute((instance_0, False)).values())) + explainer.baseline
    joint1 = sum(list(explainer.compute((instance_1, False)).values())) + explainer.baseline
    joint2 = sum(list(explainer.compute((instance_2, False)).values())) + explainer.baseline
    joint3 = sum(list(explainer.compute((instance_3, False)).values())) + explainer.baseline
    joint4 = sum(list(explainer.compute((instance_4, False)).values())) + explainer.baseline

    inst.fromdict(instance_0)
    x = round(explainer.func(bn.jointProbability(inst)), 5)
    self.assertAlmostEqual(x, joint0, 5)

    inst.fromdict(instance_1)
    x = round(explainer.func(bn.jointProbability(inst)), 5)
    self.assertAlmostEqual(x, joint1, 5)

    inst.fromdict(instance_2)
    x = round(explainer.func(bn.jointProbability(inst)), 5)
    self.assertAlmostEqual(x, joint2, 5)

    inst.fromdict(instance_3)
    x = round(explainer.func(bn.jointProbability(inst)), 5)
    self.assertAlmostEqual(x, joint3, 5)

    inst.fromdict(instance_4)
    x = round(explainer.func(bn.jointProbability(inst)), 5)
    self.assertAlmostEqual(x, joint4, 5)

  def test_plain_dataframe_syntax(self):
    bn, data, explainer, inst = ShallMarginalTest.create_data()
    expl_plain = MarginalShallValues(bn, background=data, log=True)

    self.assertAlmostEqual(explainer.baseline, expl_plain.baseline, 5)

    df = data.iloc[[0]]
    imp_tuple = explainer.compute((df, True)).importances
    imp_plain = expl_plain.compute(df).importances
    for feat in imp_tuple:
      self.assertAlmostEqual(imp_tuple[feat], imp_plain[feat], 5)

  def test_rows_with_missing_values_are_dropped(self):
    # the rows of a dict or a DataFrame with a None or a NaN are left out, as for a Series
    bn, data, explainer, inst = ShallMarginalTest.create_data()
    rows = data.head(10)
    expected = explainer.compute((rows, True)).importances

    as_dict = {col: list(rows[col]) + [None, rows[col].iloc[0]] for col in rows.columns}
    as_dict["SepalWidthCm"][-1] = float("nan")  # a row with None, then a row with NaN
    got = explainer.compute((as_dict, True)).importances
    for feat in expected:
      self.assertAlmostEqual(got[feat], expected[feat], 5)

    with_nan = pd.concat([rows, rows.head(1).astype(object).assign(SepalWidthCm=None)])
    got = explainer.compute((with_nan, True)).importances
    for feat in expected:
      self.assertAlmostEqual(got[feat], expected[feat], 5)

  def test_missing_values_with_indices(self):
    # with_labels=False: same rules as with the labels
    gum.initRandom(3)
    bn = gum.fastBN("A[3]->B[3]->C[3]")
    data = gum.generateSample(bn, 100, with_labels=False, show_progress=False)[0].astype(int)
    explainer = MarginalShallValues(bn, (data, False))
    rows = data.head(6)
    expected = explainer.compute((rows, False)).importances
    lists = {col: rows[col].tolist() for col in rows.columns}
    first = rows.head(1).astype(object)

    for name, several in {
      "dict, None": {col: v + [None] for col, v in lists.items()},
      "dict, NaN in one column": {col: v + [float("nan") if col == "A" else 1] for col, v in lists.items()},
      "dict of arrays, NaN": {col: np.array(v + [np.nan]) for col, v in lists.items()},
      "DataFrame, None": pd.concat([rows, first.assign(A=None)]),
      "DataFrame, NaN": pd.concat([rows, rows.head(1).assign(A=np.nan)]),
      "DataFrame, NA": pd.concat([rows, rows.head(1).assign(A=np.nan)]).astype("Int64"),
    }.items():
      with self.subTest(name):
        got = explainer.compute((several, False)).importances
        for feat in expected:
          self.assertAlmostEqual(got[feat], expected[feat], 10)

    with self.subTest("background"):
      with_none = MarginalShallValues(bn, (pd.concat([data, first.assign(A=None)]), False))
      self.assertAlmostEqual(with_none.baseline, explainer.baseline, 10)

    # a single instance needs all its values
    one = {col: v[0] for col, v in lists.items()} | {"A": None}
    for instance in (one, pd.Series(one, dtype=object), pd.DataFrame([one])):
      for with_labels in (True, False):
        with self.subTest(type=type(instance).__name__, with_labels=with_labels):
          with self.assertRaises(ValueError):
            explainer.compute((instance, with_labels))


ts = unittest.TestSuite()
addTests(ts, ShallMarginalTest)
