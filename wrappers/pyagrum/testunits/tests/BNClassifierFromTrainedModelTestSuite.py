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

import importlib.util
import itertools
import os
import pickle
import tempfile
import unittest
import warnings

import matplotlib.pyplot
import numpy as np
import pandas as pd
import sklearn.datasets
import sklearn.exceptions
import sklearn.metrics

import pyagrum as gum
from pyagrum import skbn
from pyagrum.lib import bn2roc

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
      bn.add(gum.LabelizedVariable(name, name, ["0", "1"]))
    clf = skbn.createBNClassifier()
    clf.fromTrainedModel(bn, "y")
    self.assertEqual(clf.variableNameIndexDictionary_, {name: i for i, name in enumerate(names)})

  def _checkModality(self, struct):
    bn = gum.fastBN(struct)
    features = [bn.variable(i).name() for i in sorted(bn.nodes()) if bn.variable(i).name() != "Y"]
    rows = list(itertools.product(*[bn.variable(n).labels() for n in features]))
    X = pd.DataFrame(rows, columns=features)

    ie = gum.LazyPropagation(bn)
    posteriors = []
    for row in rows:
      ie.setEvidence(dict(zip(features, row)))
      ie.makeInference()
      posteriors.append(ie.posterior("Y").tolist())

    for i, label in enumerate(bn.variable("Y").labels()):
      exact = np.array([p[i] for p in posteriors])
      clf = skbn.createBNClassifier()
      clf.fromTrainedModel(bn, "Y", targetModality=label)
      self.assertEqual(len(clf.classes_), 2)
      self.assertTrue(np.allclose(clf.predict_proba(X)[:, 1], exact))
      self.assertEqual(clf.predict(X).tolist(), (np.round(exact, 10) >= 0.5).tolist())

      for clf2 in (clf, pickle.loads(pickle.dumps(clf))):
        self.assertTrue(np.allclose(clf2.predict_proba(X)[:, 1], exact))

      # the threshold is used
      for threshold in (0.1, 0.9):
        clf.fromTrainedModel(bn, "Y", targetModality=label, threshold=threshold)
        self.assertEqual(clf.predict(X).tolist(), (np.round(exact, 10) >= threshold).tolist())

  def testFtmModalityOfABinaryTarget(self):
    self._checkModality("A[3]->Y[2]->B[3];Y->C;A->C")

  def testFtmModalityOfAMulticlassTarget(self):
    self._checkModality("Y[3]->A;Y->B;Y->C")
    self._checkModality("A[3]->Y[4]->B[3];Y->C;A->C")

  def testFtmModalityOfAMulticlassTargetClasses(self):
    bn = gum.fastBN("A->Y[3]->B")
    for dtype in (str, int):
      clf = skbn.createBNClassifier()
      clf.fromTrainedModel(bn, "Y", targetModality="2", dtype=dtype)
      self.assertEqual(clf.classes_.tolist(), [False, True])

  def testRocOfAMulticlassTarget(self):
    bn = gum.fastBN("Y[3]->A[4];Y->B[4];Y->C[4]")
    bn.cpt("Y").fillWith(1).normalize()
    with tempfile.TemporaryDirectory() as folder:
      csvfile = os.path.join(folder, "roc.csv")
      gum.generateSample(bn, 1000, csvfile, show_progress=False)
      df = pd.read_csv(csvfile, dtype=str)
      # one posterior for each distinct evidence: the posterior of the same evidence may differ in the last digits
      # with the previous evidence of the inference, and roc_auc_score would no longer see these rows as ties
      ie = gum.LazyPropagation(bn)
      posteriors, cache = [], {}
      for row in df.drop(columns="Y").to_dict("records"):
        key = tuple(row.values())
        if key not in cache:
          ie.setEvidence(row)
          ie.makeInference()
          cache[key] = ie.posterior("Y").tolist()
        posteriors.append(cache[key])
      for i, label in enumerate(bn.variable("Y").labels()):
        points = np.array(bn2roc.getROCpoints(bn, csvfile, target="Y", label=label))
        auc = sklearn.metrics.auc(points[:, 0], points[:, 1])
        exact = sklearn.metrics.roc_auc_score(df["Y"] == label, np.array(posteriors)[:, i])
        self.assertAlmostEqual(auc, exact, delta=1e-9)

  def testThresholdsDoNotOverlap(self):
    # the two thresholds are often close to each other: one is written above the curve, the other one below
    with matplotlib.pyplot.ioff():
      for seed in range(10):
        gum.initRandom(seed + 1)
        bn = gum.fastBN("Y->A[4]->B[4];Y->C[4];Y->D[5]")
        bn.cpt("Y").fillWith([0.5, 0.5])
        df = gum.generateSample(bn, 300, None, show_progress=False)[0]
        _, thresholdROC, _, thresholdPR = bn2roc.showROC_PR(bn, df, "Y", "1", show_fig=False)
        fig = matplotlib.pyplot.gcf()
        fig.canvas.draw()
        shown = {f"{thresholdROC:.4f}", f"{thresholdPR:.4f}"}
        for ax in fig.axes:
          boxes = [t.get_window_extent() for t in ax.texts if t.get_text() in shown]
          self.assertEqual(len(boxes), 2)
          self.assertFalse(boxes[0].overlaps(boxes[1]), f"seed {seed}, {ax.get_title()}")
        matplotlib.pyplot.close("all")

  def testShowProgressIsDeprecated(self):
    bn = gum.fastBN("Y->A[3];Y->B[3]")
    bn.cpt("Y").fillWith([0.5, 0.5])
    df = gum.generateSample(bn, 200, None, show_progress=False)[0].astype(str)
    clf = skbn.createBNClassifier()
    clf.fromTrainedModel(bn, "Y", targetModality="1")
    calls = [
      lambda f=f, **args: f(bn, df, "Y", "1", show_fig=False, **args)
      for f in (bn2roc.showROC_PR, bn2roc.showROC, bn2roc.showPR)
    ]
    calls.append(lambda **args: clf.showROC_PR(df, **args))
    with matplotlib.pyplot.ioff():
      for call in calls:
        for value in (True, False):
          with self.assertWarnsRegex(DeprecationWarning, "deprecated after 3.5.1") as caught:
            call(show_progress=value)
          self.assertEqual(caught.filename, __file__)
        with warnings.catch_warnings():
          warnings.simplefilter("error", DeprecationWarning)
          call()
    matplotlib.pyplot.close("all")

  def testRocOfADataFrameLeavesNoTemporaryFile(self):
    bn = gum.fastBN("Y{no|yes}->A[3];Y->B[3]")
    bn.cpt("Y").fillWith([0.5, 0.5])  # both classes in the sample: no NaN in the curves
    with tempfile.TemporaryDirectory() as folder:
      csvfile = os.path.join(folder, "roc.csv")
      gum.generateSample(bn, 200, csvfile, show_progress=False)
      expectedROC = bn2roc.getROCpoints(bn, csvfile, target="Y", label="yes")
      expectedPR = bn2roc.getPRpoints(bn, csvfile, target="Y", label="yes")
      frames = [pd.read_csv(csvfile, dtype=str)]
      if importlib.util.find_spec("polars") is not None:
        import polars

        frames.append(polars.read_csv(csvfile, infer_schema=False))
    for df in frames:
      with self.subTest(type=type(df).__module__), self.assertLeavesNoTemporaryFile():
        self.assertEqual(bn2roc.getROCpoints(bn, df, target="Y", label="yes"), expectedROC)
        self.assertEqual(bn2roc.getPRpoints(bn, df, target="Y", label="yes"), expectedPR)

  def testRocOfASingleClassIsRefused(self):
    bn = gum.fastBN("Y{no|yes}->A[3];Y->B[3]")
    for cpt, missing in (([0.0, 1.0], "negative"), ([1.0, 0.0], "positive")):
      bn.cpt("Y").fillWith(cpt)
      with tempfile.TemporaryDirectory() as folder:
        csvfile = os.path.join(folder, "roc.csv")
        gum.generateSample(bn, 50, csvfile, show_progress=False)
        for f in (bn2roc.getROCpoints, bn2roc.getPRpoints):
          with self.subTest(missing=missing, f=f.__name__), self.assertRaisesRegex(ValueError, f"no {missing} example"):
            f(bn, csvfile, target="Y", label="yes")

  @staticmethod
  def _labelsAndIndicesCSV(bn, folder, size):
    """the same sample of bn written twice: with the labels, and with their indices"""
    labelsfile = os.path.join(folder, "labels.csv")
    indicesfile = os.path.join(folder, "indices.csv")
    gum.generateSample(bn, size, labelsfile, show_progress=False)
    df = pd.read_csv(labelsfile, dtype=str)
    for name in df.columns:
      df[name] = df[name].map(bn.variable(name).index)
    df.to_csv(indicesfile, index=False)
    return labelsfile, indicesfile

  def testXYfromCSVWithIndices(self):
    bn = gum.fastBN("Y{no|maybe|yes}->A{a0|a1|a2};Y->B{b0|b1}")
    bn.cpt("Y").fillWith([0.3, 0.3, 0.4])
    with tempfile.TemporaryDirectory() as folder:
      labelsfile, indicesfile = self._labelsAndIndicesCSV(bn, folder, 100)
      for targetModality in ("", "yes"):
        with self.subTest(targetModality=targetModality):
          clf = skbn.createBNClassifier()
          clf.fromTrainedModel(bn, "Y", targetModality=targetModality)
          X, y = clf.XYfromCSV(labelsfile, with_labels=True)
          Xi, yi = clf.XYfromCSV(indicesfile, with_labels=False)
          pd.testing.assert_frame_equal(Xi, X)
          pd.testing.assert_series_equal(yi, y)

  def testXYfromCSVWithIndicesAfterFit(self):
    # with numerical labels too: pandas reads the CSV of labels 0 and 1 as integers, the translated indices also
    for structure in ("Y{no|yes}->A{a0|a1|a2};Y->B{b0|b1};C{c0|c1}", "Y{0|1}->A{0|1|2};Y->B{b0|b1};C{c0|c1}"):
      with self.subTest(structure=structure):
        bn = gum.fastBN(structure)
        bn.cpt("Y").fillWith([0.5, 0.5])
        bn.cpt("C").fillWith([1, 0])  # constant column: left out by fit, not a variable of the classifier
        with tempfile.TemporaryDirectory() as folder:
          labelsfile, indicesfile = self._labelsAndIndicesCSV(bn, folder, 200)
          clf = skbn.createBNClassifier()
          with self.assertWarnsRegex(UserWarning, "constant columns C"):
            clf.fitFromTabular(labelsfile, "Y")
          X, y = clf.XYfromCSV(labelsfile, with_labels=True)
          Xi, yi = clf.XYfromCSV(indicesfile, with_labels=False)
          pd.testing.assert_frame_equal(Xi.drop(columns="C"), X.drop(columns="C"))
          pd.testing.assert_series_equal(yi, y)
          self.assertEqual(clf.score(Xi, yi), clf.score(X, y))

  def testColumnsNamedByIntegers(self):
    # fit renames the columns "1" -> "X1" (and the target "Y" for a DataFrame): the data keep their own names
    bn = gum.fastBN("Y{no|yes}->A{a|b|c};Y->B{u|v};A->C{r|s}")
    bn.cpt("Y").fillWith([0.5, 0.5])
    with tempfile.TemporaryDirectory() as folder:
      labels, indices = [pd.read_csv(f) for f in self._labelsAndIndicesCSV(bn, folder, 300)]
      for target in ("Y", "0"):
        names = {"A": "1", "B": "2", "C": "c", "Y": target}
        data = labels.rename(columns=names)
        labelsfile, indicesfile = os.path.join(folder, "l.csv"), os.path.join(folder, "i.csv")
        data.to_csv(labelsfile, index=False)
        indices.rename(columns=names).to_csv(indicesfile, index=False)
        X, y = data.drop(columns=target), data[target]
        for how, fit in {
          "Series": lambda clf: clf.fit(X, y),
          "DataFrame": lambda clf: clf.fit(X, data[[target]]),
          "csv": lambda clf: clf.fitFromTabular(labelsfile, target),
          "pickle": lambda clf: pickle.loads(pickle.dumps(clf.fit(X, data[[target]]))),
        }.items():
          with self.subTest(target=target, how=how), warnings.catch_warnings():
            warnings.simplefilter("ignore", sklearn.exceptions.DataConversionWarning)
            clf = fit(skbn.createBNClassifier(learningMethod="NaiveBayes"))
            self.assertEqual(clf.bn_.names() - {clf.target_}, {"X1", "X2", "c"})
            expected = clf.predict(X.to_numpy()).tolist()
            self.assertEqual(clf.predict(X).tolist(), expected)
            self.assertEqual(clf.predict(labelsfile).tolist(), expected)
            for file, with_labels in ((labelsfile, True), (indicesfile, False)):
              Xf, yf = clf.XYfromCSV(file, with_labels=with_labels)
              pd.testing.assert_frame_equal(Xf[X.columns], X)
              pd.testing.assert_series_equal(yf, y)
            prepared = clf.preparedData(data=data)
            self.assertEqual(sorted(prepared.columns), sorted(clf.bn_.names()))
            pd.testing.assert_frame_equal(clf.preparedData(data=labelsfile), prepared)

  def testColumnsNamedByNumbers(self):
    # a DataFrame without header: its columns are 0, 1, 2, 3
    bn = gum.fastBN("Y{no|yes}->A{a|b|c};Y->B{u|v};A->C{r|s}")
    bn.cpt("Y").fillWith([0.5, 0.5])
    data = gum.generateSample(bn, 300, show_progress=False)[0][["A", "B", "C", "Y"]]
    data.columns = range(4)
    clf = skbn.createBNClassifier(learningMethod="NaiveBayes").fit(data[[0, 1, 2]], data[3])
    self.assertEqual(clf.bn_.names(), {"X0", "X1", "X2", "Y"})
    self.assertEqual(clf.predict(data[[2, 0, 1]]).tolist(), clf.predict(data[[0, 1, 2]].to_numpy()).tolist())
    self.assertEqual(sorted(clf.preparedData(data=data).columns), ["X0", "X1", "X2", "Y"])

  def testRenamedColumnAlreadyExists(self):
    # "1" is renamed "X1", the target "0" (of a DataFrame) is renamed "Y"
    a, b, y = [0, 1, 0, 1] * 10, [0, 0, 1, 1] * 10, ["no", "yes", "yes", "no"] * 10
    for X, target, message in (
      (pd.DataFrame({"1": a, "X1": b}), "T", "The column '1' is renamed 'X1'"),
      (pd.DataFrame({"X1": b, "1": a}), "T", "The column '1' is renamed 'X1'"),
      (pd.DataFrame({"Y": a, "c": b}), "0", "The column '0' is renamed 'Y'"),
    ):
      with self.subTest(columns=list(X.columns), target=target):
        with self.assertRaisesRegex(ValueError, message):
          skbn.createBNClassifier(learningMethod="NaiveBayes").fit(X, pd.DataFrame({target: y}))

  def testRocWithIndices(self):
    bn = gum.fastBN("Y{no|yes}->A[3];Y->B[3]")
    bn.cpt("Y").fillWith([0.5, 0.5])
    with tempfile.TemporaryDirectory() as folder:
      labelsfile, indicesfile = self._labelsAndIndicesCSV(bn, folder, 200)
      for f in (bn2roc.getROCpoints, bn2roc.getPRpoints):
        with self.subTest(f=f.__name__):
          self.assertEqual(
            f(bn, indicesfile, target="Y", label="yes", with_labels=False), f(bn, labelsfile, target="Y", label="yes")
          )

  def testFtmUnknownTargetModalityIsRefused(self):
    bn = gum.fastBN("A->Y{no|yes}")
    with self.assertRaisesRegex(ValueError, "maybe"):
      skbn.createBNClassifier().fromTrainedModel(bn, "Y", targetModality="maybe")

  def testManyChildrenDoNotGiveANullProbability(self):
    # the likelihood of the first row is about 1e-800, far below the smallest float
    nbChildren = 400
    names = [f"v{i}" for i in range(nbChildren)]
    bn = gum.BayesNet()
    bn.add(gum.LabelizedVariable("y", "", ["a", "b"]))
    bn.cpt("y").fillWith([0.5, 0.5])
    for name in names:
      bn.add(gum.LabelizedVariable(name, "", ["0", "1"]))
      bn.addArc("y", name)
      bn.cpt(name)[:] = [[0.01, 0.99], [0.0101, 0.9899]]
    X = pd.DataFrame([[0] * nbChildren, [1] * nbChildren], columns=names)
    expected = [1 / (1 + (0.01 / 0.0101) ** nbChildren), 1 / (1 + (0.99 / 0.9899) ** nbChildren)]

    clf = skbn.createBNClassifier()
    clf.fromTrainedModel(bn, "y", "b")
    self.assertTrue(np.allclose(clf.predict_proba(X)[:, 1], expected, rtol=0, atol=1e-9))

    # a value that is really impossible is still reported
    bn.cpt("v0")[:] = [[0, 1], [0, 1]]
    clf = skbn.createBNClassifier()
    clf.fromTrainedModel(bn, "y", "b")
    with self.assertRaisesRegex(gum.IncompatibleEvidence, r"1 row\(s\).*rows 0"):
      clf.predict_proba(X)

  def testRowsOfNullProbabilityAreReported(self):
    # X=x1 is impossible whatever Y: the posterior of Y is not defined for the rows 1 and 3, the other rows are computed
    X = pd.DataFrame({"X": ["x0", "x1", "x0", "x1"]})
    for labels, targetModality in (("{no|yes}", ""), ("{no|yes}", "yes"), ("{a|b|c}", ""), ("{a|b|c}", "b")):
      bn = gum.fastBN(f"Y{labels}->X{{x0|x1}}")
      bn.cpt("X").fillWith(0)
      bn.cpt("X")[:, 0] = 1
      clf = skbn.createBNClassifier()
      clf.fromTrainedModel(bn, "Y", targetModality=targetModality, variableList=["X"])
      for method in ("predict", "predict_proba"):
        with self.subTest(labels=labels, targetModality=targetModality, method=method):
          with self.assertRaisesRegex(gum.IncompatibleEvidence, r"2 row\(s\).*rows 1, 3"):
            getattr(clf, method)(X)
          self.assertEqual(len(getattr(clf, method)(X.iloc[[0, 2]])), 2)  # the possible rows only


ts = unittest.TestSuite()
addTests(ts, BNClassifierFromTrainedModelTestCase)
