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

import pickle
import unittest
import warnings

import numpy as np
import pandas as pd
from sklearn.exceptions import SkipTestWarning
from sklearn.utils.estimator_checks import check_estimator

import pyagrum as gum
from pyagrum import skbn

from .pyAgrumTestSuite import addTests, pyAgrumTestCase


def _normalizeDiscretizerAudit(discretizer_audit):
  return {
    k: {kk: (vv.tolist() if isinstance(vv, np.ndarray) else vv) for kk, vv in v.items()}
    for k, v in discretizer_audit.items()
  }


class BNCLassifierTestCase(pyAgrumTestCase):
  def testFitFromCsv(self):
    csvfile = self.agrumSrcDir("miniasia.csv")
    asia_target_column = "lung_cancer"
    classif1 = skbn.createBNClassifier()
    classif1.fitFromTabular(csvfile, asia_target_column)
    self.assertEqual(classif1.bn_.size(), 8)
    self.assertEqual(classif1.target_, asia_target_column)
    self.assertTrue(classif1.threshold_ <= 1)
    self.assertGreater(classif1.MarkovBlanket_.size(), 0)

  def testClassifierFromDf(self):
    csvfile = self.agrumSrcDir("miniasia.csv")
    df_asia = pd.read_csv(csvfile)
    asia_target_column = "lung_cancer"

    x_train_asia = df_asia[:9000].drop(asia_target_column, axis=1)
    y_train_asia = df_asia[:9000][asia_target_column]
    x_test_asia = df_asia[-1000:].drop(asia_target_column, axis=1)

    classif2 = skbn.createBNClassifier()
    classif2.fit(x_train_asia, y_train_asia)
    self.assertEqual(classif2.bn_.size(), 8)
    self.assertEqual(classif2.target_, asia_target_column)
    self.assertTrue(classif2.threshold_ <= 1)

    yproba = classif2.predict_proba(x_test_asia)
    self.assertEqual(yproba.shape, (299, 2))
    self.assertEqual(yproba[0].sum(), 1)

    ypred = classif2.predict(x_test_asia)
    self.assertEqual(ypred.shape, (299,))
    self.assertIn(ypred[0], [0, 1])
    self.assertGreater(classif2.MarkovBlanket_.size(), 0)

    classif3 = skbn.createBNClassifier()
    classif3.fitFromTabular(csvfile, "lung_cancer")
    self.assertEqual(classif3.bn_.size(), 8)
    self.assertEqual(classif3.target_, asia_target_column)
    self.assertTrue(classif3.threshold_ <= 1)

    df = pd.read_csv(csvfile)
    classif4 = skbn.createBNClassifier()
    classif4.fitFromTabular(df, "lung_cancer")
    self.assertEqual(classif4.bn_.size(), 8)
    self.assertEqual(classif4.target_, asia_target_column)
    self.assertTrue(classif4.threshold_ <= 1)

    classif3 = skbn.createBNClassifier(prior="NoPrior")
    with self.assertRaises(gum.DatabaseError):
      classif3.fit(x_train_asia, y_train_asia)

  def testConstantColumnIsRemoved(self):
    # issue #213: a variable with a single state used to be accepted, then could not be read back (pickle)
    bn = gum.BayesNet()
    with self.assertRaises(gum.OperationNotAllowed):
      bn.add(gum.LabelizedVariable("X4", "X4", ["B"]))

    bn0 = gum.fastBN("X1{A|B}->Y{y0|y1}<-X4{A|B};X2{a|b}->Y")
    # X1 and X2 must not be constant by chance in the sample (a random CPT may be almost deterministic)
    bn0.cpt("X1").fillWith([0.5, 0.5])
    bn0.cpt("X2").fillWith([0.5, 0.5])
    bn0.cpt("Y").fillWith([0.9, 0.1, 0.2, 0.8] * (bn0.cpt("Y").domainSize() // 4))
    dftrain, _ = gum.generateSample(bn0, 200)
    dftrain["X4"] = "B"
    dftrain = dftrain[["X1", "X4", "X2", "Y"]]
    for method in ("MIIC", "NaiveBayes", "TAN", "Chow-Liu"):
      with self.subTest(method=method):
        bnc = skbn.createBNClassifier(learningMethod=method)
        with self.assertWarnsRegex(UserWarning, "X4"):
          bnc.fitFromTabular(dftrain, "Y")
        self.assertEqual(bnc.bn_.names(), {"X1", "X2", "Y"})

        # the classifier still takes every column (by name or by position): X4 is ignored
        X = dftrain.drop(columns="Y")
        expected = bnc.predict(X)
        self.assertEqual(len(expected), len(X))
        self.assertEqual(list(bnc.predict(X.to_numpy())), list(expected))
        self.assertEqual(list(bnc.preparedData(data=dftrain).columns), ["X1", "X2", "Y"])

        bnc2 = pickle.loads(pickle.dumps(bnc))
        self.assertEqual(list(bnc2.predict(X)), list(expected))

  def testOnlyConstantColumnsAreRefused(self):
    # no feature left: the classifier would predict the prior in silence
    X = pd.DataFrame({"c1": [0] * 20, "c2": [1] * 20})
    y = [0, 1] * 10
    bnc = skbn.createBNClassifier()
    with warnings.catch_warnings():
      warnings.simplefilter("ignore", UserWarning)  # the constant columns are removed
      with self.assertRaisesRegex(ValueError, "constant"):
        bnc.fit(X, y)

  def testIdsAreThePositionsOfTheColumns(self):
    bn0 = gum.fastBN("X1{A|B}->Y{y0|y1}<-X2{a|b}")
    bn0.cpt("X1").fillWith([0.5, 0.5])
    bn0.cpt("X2").fillWith([0.5, 0.5])
    df, _ = gum.generateSample(bn0, 200)
    df["C"] = "B"  # a constant column: its id is unused, the other ids do not move
    df = df[["X1", "C", "Y", "X2"]]

    with warnings.catch_warnings():
      warnings.simplefilter("ignore", UserWarning)
      bnc = skbn.createBNClassifier(learningMethod="NaiveBayes")
      bnc.fitFromTabular(df, "Y")  # the positions in df, the target included
      self.assertEqual({bnc.bn_.idFromName(n): n for n in bnc.bn_.names()}, {0: "X1", 2: "Y", 3: "X2"})

      bnc.fit(df.drop(columns="Y"), df["Y"])  # the positions in X, the target after them
      self.assertEqual({bnc.bn_.idFromName(n): n for n in bnc.bn_.names()}, {0: "X1", 2: "X2", 3: "Y"})

      # the skeleton is read with these ids: only X1-Y is possible
      sk = gum.UndiGraph()
      for i in range(4):
        sk.addNodeWithId(i)
      sk.addEdge(0, 2)
      bnc = skbn.createBNClassifier(learningMethod="GHC", possibleSkeleton=sk)
      bnc.fitFromTabular(df, "Y")
      self.assertLessEqual(set(bnc.bn_.arcs()), {(0, 2), (2, 0)})

  def testPickling(self):
    bn = gum.fastBN("X1{A|B}->X2{a|b|c}->Y{y0|y1}<-X1;X3[3]->Y<-X4{A|B}")
    # a random CPT may be almost deterministic, and then give a constant column in the sample, which a
    # classifier refuses (a variable needs at least 2 states): every CPT keeps each label probable
    bn.cpt("X1").fillWith([0.5, 0.5])
    bn.cpt("X3").fillWith([1 / 3] * 3)
    bn.cpt("X4").fillWith([0.5, 0.5])
    bn.cpt("X2").fillWith([0.6, 0.3, 0.1, 0.2, 0.3, 0.5])
    bn.cpt("Y").fillWith(
      [v for i in range(bn.cpt("Y").domainSize() // 2) for v in ([0.8, 0.2] if i % 2 else [0.3, 0.7])]
    )
    dftrain, _ = gum.generateSample(bn, 500)
    dftest, _ = gum.generateSample(bn, 300)
    bnc = skbn.createBNClassifier()
    bnc.fitFromTabular(dftrain, "Y")
    smodel = pickle.dumps(bnc)
    bnc2 = pickle.loads(smodel)
    bnc2.fitFromTabular(dftrain, "Y")
    self.assertDictEqual(
      _normalizeDiscretizerAudit(bnc.type_processor.audit(dftrain)),
      _normalizeDiscretizerAudit(bnc2.type_processor.audit(dftrain)),
    )
    params1 = {k: v for k, v in bnc.get_params().items() if k != "type_processor"}
    params2 = {k: v for k, v in bnc2.get_params().items() if k != "type_processor"}
    self.assertDictEqual(params1, params2)
    self.assertEqual(bnc.threshold_, bnc2.threshold_)
    feature_cols = [c for c in dftrain.columns if c != "Y"]
    dftest_X = dftest[feature_cols]
    self.assertEqual((bnc.predict_proba(dftest_X) - bnc2.predict_proba(dftest_X)).max(), 0)
    self.assertEqual((bnc.predict_proba(dftest_X) - bnc2.predict_proba(dftest_X)).min(), 0)
    self.assertTrue(all(bnc.predict(dftest_X) == bnc2.predict(dftest_X)))

  def testSklearnCompliance(self):
    # check_array_api_input skips itself when SCIPY_ARRAY_API is not set. BNClassifier does not
    # target the array API (GPU/torch/cupy inputs): learning runs in the C++ core on discrete
    # data, so there is no array computation to offload. The skip is expected, hence silenced.
    with warnings.catch_warnings():
      warnings.filterwarnings("ignore", message="Skipping check check_array_api_input", category=SkipTestWarning)
      check_estimator(
        skbn.createBNClassifier(),
      )


ts = unittest.TestSuite()
addTests(ts, BNCLassifierTestCase)
