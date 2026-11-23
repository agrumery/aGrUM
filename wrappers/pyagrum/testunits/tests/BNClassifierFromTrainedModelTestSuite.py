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
import sklearn.datasets

import pyagrum as gum
from pyagrum import skbn

from .pyAgrumTestSuite import addTests, pyAgrumTestCase


def _make_binary(n_samples=80, n_features=4):
  X, y = sklearn.datasets.make_classification(
    n_samples=n_samples,
    n_features=n_features,
    n_informative=n_features,
    n_redundant=0,
    n_classes=2,
    n_clusters_per_class=1,
    random_state=42,
  )
  return X.astype(float), y.astype(int)


def _make_multiclass(n_classes=3, n_samples=100, n_features=4):
  X, y = sklearn.datasets.make_classification(
    n_samples=n_samples,
    n_features=n_features,
    n_informative=n_features,
    n_redundant=0,
    n_classes=n_classes,
    n_clusters_per_class=1,
    random_state=42,
  )
  return X.astype(float), y.astype(int)


class BNClassifierFromTrainedModelTestCase(pyAgrumTestCase):
  def testFromTrainedModelHasClasses(self):
    X, y = _make_binary()
    clf = skbn.createBNClassifier().fit(X, y)
    clf2 = skbn.createBNClassifier()
    clf2.fromTrainedModel(clf.bn_, clf.target_)
    self.assertTrue(hasattr(clf2, "classes_"))

  def testFromTrainedModelClassesAreStrings(self):
    X, y = _make_binary()
    clf = skbn.createBNClassifier().fit(X, y)
    clf2 = skbn.createBNClassifier()
    clf2.fromTrainedModel(clf.bn_, clf.target_)
    self.assertTrue(all(isinstance(c, str) for c in clf2.classes_))

  def testFromTrainedModelBinary(self):
    X, y = _make_binary()
    clf = skbn.createBNClassifier().fit(X, y)
    clf2 = skbn.createBNClassifier()
    clf2.fromTrainedModel(clf.bn_, clf.target_)
    self.assertEqual(len(clf2.classes_), 2)

  def testFromTrainedModelMulticlass(self):
    X, y = _make_multiclass(n_classes=3)
    clf = skbn.createBNClassifier().fit(X, y)
    clf2 = skbn.createBNClassifier()
    clf2.fromTrainedModel(clf.bn_, clf.target_)
    self.assertEqual(len(clf2.classes_), 3)

  def testFtmPredictShape(self):
    X, y = _make_binary()
    clf = skbn.createBNClassifier().fit(X, y)
    clf2 = skbn.createBNClassifier()
    clf2.fromTrainedModel(clf.bn_, clf.target_)
    self.assertEqual(clf2.predict(X).shape, (len(X),))

  def testFtmPredictValuesInClasses(self):
    X, y = _make_binary()
    clf = skbn.createBNClassifier().fit(X, y)
    clf2 = skbn.createBNClassifier()
    clf2.fromTrainedModel(clf.bn_, clf.target_)
    self.assertTrue(set(clf2.predict(X)).issubset(set(clf2.classes_)))

  def testFtmPredictProbaShape(self):
    X, y = _make_binary()
    clf = skbn.createBNClassifier().fit(X, y)
    clf2 = skbn.createBNClassifier()
    clf2.fromTrainedModel(clf.bn_, clf.target_)
    self.assertEqual(clf2.predict_proba(X).shape, (len(X), 2))

  def testFtmPredictProbaSumToOne(self):
    X, y = _make_binary()
    clf = skbn.createBNClassifier().fit(X, y)
    clf2 = skbn.createBNClassifier()
    clf2.fromTrainedModel(clf.bn_, clf.target_)
    self.assertTrue(np.allclose(clf2.predict_proba(X).sum(axis=1), 1.0))

  def testFtmPredictConsistentWithProba(self):
    X, y = _make_binary()
    clf = skbn.createBNClassifier().fit(X, y)
    clf2 = skbn.createBNClassifier()
    clf2.fromTrainedModel(clf.bn_, clf.target_)
    preds = clf2.predict(X)
    proba = clf2.predict_proba(X)
    argmax_preds = clf2.classes_[np.argmax(proba, axis=1)]
    self.assertTrue(np.array_equal(preds, argmax_preds))

  def testFtmPredictMulticlass(self):
    X, y = _make_multiclass(n_classes=3)
    clf = skbn.createBNClassifier().fit(X, y)
    clf2 = skbn.createBNClassifier()
    clf2.fromTrainedModel(clf.bn_, clf.target_)
    preds = clf2.predict(X)
    self.assertEqual(preds.shape, (len(X),))
    self.assertTrue(set(preds).issubset(set(clf2.classes_)))

  def testFtmDtypeStrDefault(self):
    X, y = _make_binary()
    clf = skbn.createBNClassifier().fit(X, y)
    clf2 = skbn.createBNClassifier()
    clf2.fromTrainedModel(clf.bn_, clf.target_)
    self.assertTrue(all(isinstance(c, str) for c in clf2.classes_))

  def testFtmDtypeInt(self):
    X, y = _make_binary()
    clf = skbn.createBNClassifier().fit(X, y)
    clf2 = skbn.createBNClassifier()
    clf2.fromTrainedModel(clf.bn_, clf.target_, dtype=int)
    self.assertTrue(all(isinstance(c, (int, np.integer)) for c in clf2.classes_))
    self.assertEqual(set(clf2.classes_), {0, 1})

  def testFtmDtypeNumpyInt32(self):
    X, y = _make_binary()
    clf = skbn.createBNClassifier().fit(X, y)
    clf2 = skbn.createBNClassifier()
    clf2.fromTrainedModel(clf.bn_, clf.target_, dtype=np.int32)
    self.assertEqual(clf2.classes_.dtype, np.int32)

  def testFtmDtypeNumpyInt64(self):
    X, y = _make_binary()
    clf = skbn.createBNClassifier().fit(X, y)
    clf2 = skbn.createBNClassifier()
    clf2.fromTrainedModel(clf.bn_, clf.target_, dtype=np.int64)
    self.assertEqual(clf2.classes_.dtype, np.int64)

  def testFtmDtypeBoolRaises(self):
    X, y = _make_binary()
    clf = skbn.createBNClassifier().fit(X, y)
    clf2 = skbn.createBNClassifier()
    with self.assertRaises(ValueError):
      clf2.fromTrainedModel(clf.bn_, clf.target_, dtype=bool)

  def testFtmDtypeFloatRaises(self):
    X, y = _make_binary()
    clf = skbn.createBNClassifier().fit(X, y)
    clf2 = skbn.createBNClassifier()
    with self.assertRaises(ValueError):
      clf2.fromTrainedModel(clf.bn_, clf.target_, dtype=float)

  def testFtmDtypeInvalidRaises(self):
    X, y = _make_binary()
    clf = skbn.createBNClassifier().fit(X, y)
    clf2 = skbn.createBNClassifier()
    with self.assertRaises(ValueError):
      clf2.fromTrainedModel(clf.bn_, clf.target_, dtype=list)

  def testFtmDefaultOrderOfTheColumns(self):
    # names chosen so that the order of a set of names almost never is the order of the variables
    names = [f"v{i}" for i in (7, 3, 11, 1, 9, 5, 2, 10, 4, 8, 6, 0)]
    bn = gum.BayesNet()
    for name in names[:5] + ["y"] + names[5:]:
      bn.add(gum.LabelizedVariable(name, name, 2))
    clf = skbn.createBNClassifier()
    clf.fromTrainedModel(bn, "y")
    self.assertEqual(clf.variableNameIndexDictionary_, {name: i for i, name in enumerate(names)})


ts = unittest.TestSuite()
addTests(ts, BNClassifierFromTrainedModelTestCase)
