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
import inspect
import locale
import math
import os
import subprocess
import sys
import tempfile
import unittest
import unittest.mock
import warnings

import numpy as np
import pandas as pd

import pyagrum as gum

from .pyAgrumTestSuite import addTests, pyAgrumTestCase

SMOKING = "smoking?"
LUNG = "lung_cancer?"
BRONCHITIS = "bronchitis?"
VISIT_ASIA = "visit_to_Asia?"
TUBERCULOSIS = "tuberculosis?"
T_OR_C = "tuberculos_or_cancer?"
DYSPNOEA = "dyspnoea?"
POSITIVE_XRAY = "positive_XraY?"


class BNLearnerCSVTestCase(pyAgrumTestCase):
  def testHillClimbing(self):
    learner = gum.BNLearner(self.agrumSrcDir("asia.csv"))
    learner.useGreedyHillClimbing()
    bn = learner.learnBN()
    self.assertEqual(bn.size(), 8)

    with self.assertRaises(gum.GumIOError):
      gum.BNLearner("shouldNotExist.csv")

  def testHillClimbingAccurate(self):
    reference = gum.loadBN(self.agrumSrcDir("asia2.bgum"), verbose=False)

    learner = gum.BNLearner(self.agrumSrcDir("asia.csv"), reference)

    witness = [
      SMOKING,
      LUNG,
      BRONCHITIS,
      VISIT_ASIA,
      TUBERCULOSIS,
      T_OR_C,
      DYSPNOEA,
      POSITIVE_XRAY,
    ]
    for n in witness:
      self.assertIn(n, learner.names())
    for n in learner.names():
      self.assertIn(n, witness)

    learner.useGreedyHillClimbing()
    bn = learner.learnBN()

    f = gum.ExactBNdistance(bn, reference)
    res = f.compute()
    # KL(learned || reference) is infinite: the reference excludes configurations (deterministic CPT of the OR)
    # that the learned BN allows. KL(reference || learned) measures how well the learned BN covers the reference.
    self.assertEqual(res["errorQP"], 0)
    self.assertLess(res["klQP"], 0.05)

  def testExtendedHillClimbingAccurate(self):
    reference = gum.loadBN(self.agrumSrcDir("asia2.bif"), verbose=False)

    learner = gum.BNLearner(self.agrumSrcDir("asia.csv"), reference)

    witness = [
      SMOKING,
      LUNG,
      BRONCHITIS,
      VISIT_ASIA,
      TUBERCULOSIS,
      T_OR_C,
      DYSPNOEA,
      POSITIVE_XRAY,
    ]
    for n in witness:
      self.assertIn(n, learner.names())
    for n in learner.names():
      self.assertIn(n, witness)

    learner.useExtendedGreedyHillClimbing()
    learner.allowArcAdditions(True)
    learner.allowArcDeletions(True)
    learner.allowArcReversals(True)
    learner.allowArcTriangleDeletions(True)
    bn = learner.learnBN()

    f = gum.ExactBNdistance(bn, reference)
    res = f.compute()
    # KL(learned || reference) is infinite: the reference excludes configurations (deterministic CPT of the OR)
    # that the learned BN allows. KL(reference || learned) measures how well the learned BN covers the reference.
    self.assertEqual(res["errorQP"], 0)
    self.assertLess(res["klQP"], 0.05)

  def testLocalSearchWithTabu(self):
    with self.assertRaises(gum.GumIOError):
      gum.BNLearner("shouldNotExist.csv")

  def testLocalSearchWithTabuAccurate(self):
    reference = gum.loadBN(self.agrumSrcDir("asia2.bgum"), verbose=False)
    learner = gum.BNLearner(self.agrumSrcDir("asia.csv"), reference)
    learner.useLocalSearchWithTabuList()
    # print(learner.state())

    bn = learner.learnBN()
    f = gum.ExactBNdistance(bn, reference)
    res = f.compute()
    # KL(learned || reference) is infinite: the reference excludes configurations (deterministic CPT of the OR)
    # that the learned BN allows. KL(reference || learned) measures how well the learned BN covers the reference.
    self.assertEqual(res["errorQP"], 0)
    self.assertLess(res["klQP"], 0.05)

  def testParameterLearning(self):
    bn = gum.loadBN(self.agrumSrcDir("asia_bool.bgum"), verbose=False)

    learner = gum.BNLearner(self.agrumSrcDir("asia3.csv"), bn)
    learner.useScoreLog2Likelihood()
    learner.useSmoothingPrior(1.0)

    bn2 = learner.learnParameters(bn)
    for i in range(bn.size()):
      # self.assertEqual(str(bn2.variable(i)), str(bn.variable(bn.idFromName(bn2.variable(i).name()))))
      self.assertEqual(
        set(bn2.variable(i).labels()),
        set(bn.variable(bn.idFromName(bn2.variable(i).name())).labels()),
      )

    bn3 = learner.learnParameters(bn.dag())
    for i in range(bn.size()):
      self.assertListsAlmostEqual(bn3.cpt(i).tolist(), bn2.cpt(i).tolist(), delta=0.01)

    bn = gum.loadBN(self.agrumSrcDir("asia_bool.bgum"), verbose=False)
    # there is a beurk modality in asia3-faulty.csv
    with self.assertRaises(gum.UnknownLabelInDatabase):
      gum.BNLearner(self.agrumSrcDir("asia3-faulty.csv"), bn)

  def testDBNTonda(self):
    dbn = gum.BayesNet()
    for name, nbr in [
      ("bf_0", 4),
      ("bf_t", 4),
      ("c_0", 5),
      ("c_t", 5),
      ("h_0", 5),
      ("h_t", 5),
      ("tf_0", 5),
      ("tf_t", 5),
      ("wl_0", 4),
      ("wl_t", 4),
    ]:
      dbn.add(gum.LabelizedVariable(name, name, [str(i) for i in range(nbr)]))

    for node in ["c_t", "h_t", "wl_t"]:
      dbn.addArc(dbn.idFromName("tf_0"), dbn.idFromName(node))
      dbn.addArc(dbn.idFromName("bf_0"), dbn.idFromName(node))
    dbn.addArc(dbn.idFromName("c_0"), dbn.idFromName("c_t"))
    dbn.addArc(dbn.idFromName("h_0"), dbn.idFromName("h_t"))
    dbn.addArc(dbn.idFromName("wl_0"), dbn.idFromName("wl_t"))

    csvfile = self.agrumSrcDir("DBN_Tonda.csv")
    l1 = gum.BNLearner(csvfile, dbn)
    l1.useScoreLog2Likelihood()
    l1.useSmoothingPrior()
    bn1 = l1.learnParameters(dbn)

    l2 = gum.BNLearner(csvfile, dbn)
    l2.setInitialDAG(dbn.dag())
    l2.useScoreLog2Likelihood()
    l2.useSmoothingPrior()
    bn2 = l2.learnParameters(dbn)

    p1 = bn1.cpt(bn1.idFromName("c_0"))
    I1 = gum.Instantiation(p1)
    p2 = bn2.cpt(bn2.idFromName("c_0"))
    I2 = gum.Instantiation(p2)
    I1.setFirst()
    I2.setFirst()
    while not I1.end():
      self.assertEqual(p1.get(I1), p2.get(I2))
      I1.inc()
      I2.inc()

  def testMiic(self):
    learner = gum.BNLearner(self.agrumSrcDir("asia.csv"))
    learner.useMIIC()
    learner.useNMLCorrection()
    learner.addForbiddenArc(4, 1)
    learner.addMandatoryArc(7, 5)

    d = gum.DAG()
    for i in range(8):
      d.addNodeWithId(i)
    learner.setInitialDAG(d)

    self.assertNotEqual(len(learner.names()), 0)

    learner.learnPDAG()

    bn = learner.learnBN()
    self.assertFalse(bn.dag().existsArc(4, 1))
    self.assertTrue(bn.dag().existsArc(7, 5))

    self.assertFalse(bn.dag().existsArc(4, 1))
    self.assertTrue(bn.dag().existsArc(7, 5))
    self.assertEqual(len(learner.latentVariables()), 2)

  def test_setSliceOrder_with_names(self):
    learner = gum.BNLearner(self.agrumSrcDir("asia3.csv"))
    learner.setSliceOrder([[SMOKING, LUNG], [BRONCHITIS, VISIT_ASIA], [TUBERCULOSIS]])

    learner = gum.BNLearner(self.agrumSrcDir("asia3.csv"))
    learner.setSliceOrder([[0, LUNG], [2, VISIT_ASIA], [TUBERCULOSIS]])

    learner = gum.BNLearner(self.agrumSrcDir("asia3.csv"))

    with self.assertRaises(gum.DuplicateElement):
      learner.setSliceOrder([[SMOKING, LUNG], [0, VISIT_ASIA], [TUBERCULOSIS]])

    with self.assertRaises(gum.MissingVariableInDatabase):
      learner.setSliceOrder([[SMOKING, LUNG], [BRONCHITIS, "CRUCRU?"], [TUBERCULOSIS]])

  def test_wrong_argument_types_for_orders(self):
    learner = gum.BNLearner(self.agrumSrcDir("asia3.csv"))
    with self.assertRaises(TypeError):
      learner.setSliceOrder(3)
    with self.assertRaises(TypeError):
      learner.setSliceOrder([SMOKING, LUNG])
    with self.assertRaises(TypeError):
      learner.setSliceOrder([[1.5]])
    with self.assertRaises(TypeError):
      learner.useK2("AB")
    with self.assertRaises(TypeError):
      learner.useK2([1.5])
    with self.assertRaises(gum.MissingVariableInDatabase):
      learner.useK2([SMOKING, "unknown"])

  def test_orders_accept_any_iterable(self):
    def learned(setter, arg):
      learner = gum.BNLearner(self.agrumSrcDir("asia3.csv"))
      getattr(learner, setter)(arg)
      return learner.learnDAG().arcs()

    order = [VISIT_ASIA, TUBERCULOSIS, SMOKING, BRONCHITIS, LUNG, T_OR_C, POSITIVE_XRAY, DYSPNOEA]
    self.assertEqual(learned("useK2", order), learned("useK2", tuple(order)))
    self.assertEqual(learned("useK2", order), learned("useK2", iter(order)))
    slices = [[SMOKING, LUNG], [BRONCHITIS, VISIT_ASIA], [TUBERCULOSIS]]
    self.assertEqual(learned("setSliceOrder", slices), learned("setSliceOrder", tuple(tuple(s) for s in slices)))

  def test_setTotalOrder_with_ids_or_names(self):
    names = gum.BNLearner(self.agrumSrcDir("asia3.csv")).names()
    byName = gum.BNLearner(self.agrumSrcDir("asia3.csv")).setTotalOrder(list(names)).learnDAG()
    learner = gum.BNLearner(self.agrumSrcDir("asia3.csv"))
    ids = [learner.idFromName(name) for name in names]
    byId = learner.setTotalOrder(ids).learnDAG()
    self.assertEqual(byName.arcs(), byId.arcs())
    learner = gum.BNLearner(self.agrumSrcDir("asia3.csv"))
    mixed = learner.setTotalOrder((ids[0], *names[1:])).learnDAG()
    self.assertEqual(byName.arcs(), mixed.arcs())

    learner = gum.BNLearner(self.agrumSrcDir("asia3.csv"))
    with self.assertRaises(TypeError):
      learner.setTotalOrder(SMOKING)
    with self.assertRaises(TypeError):
      learner.setTotalOrder([1.5])
    with self.assertRaises(gum.MissingVariableInDatabase):
      learner.setTotalOrder([SMOKING, "unknown"])

  def test_setPossibleEdges_with_ids_or_names(self):
    def learned(edges):
      learner = gum.BNLearner(self.agrumSrcDir("asia3.csv"))
      learner.setPossibleEdges(edges)
      return learner.learnDAG().arcs()

    edges = [(SMOKING, LUNG), (SMOKING, BRONCHITIS), (LUNG, TUBERCULOSIS), (VISIT_ASIA, TUBERCULOSIS)]
    names = gum.BNLearner(self.agrumSrcDir("asia3.csv"))
    ids = [(names.idFromName(x), names.idFromName(y)) for x, y in edges]
    byId = learned(set(ids))
    self.assertEqual(learned(edges), byId)
    self.assertEqual(learned([(ids[0][0], LUNG), *edges[1:]]), byId)
    with self.assertRaises(gum.MissingVariableInDatabase):
      gum.BNLearner(self.agrumSrcDir("asia3.csv")).setPossibleEdges([(SMOKING, "unknown")])

  def test_useK2_with_names(self):
    names = gum.BNLearner(self.agrumSrcDir("asia3.csv")).names()
    byName = gum.BNLearner(self.agrumSrcDir("asia3.csv")).useK2(list(names)).learnDAG()
    learner = gum.BNLearner(self.agrumSrcDir("asia3.csv"))
    byId = learner.useK2([learner.idFromName(names[0]), *names[1:]]).learnDAG()
    self.assertEqual(byName.arcs(), byId.arcs())
    self.assertEqual(byName.arcs(), learner.useK2([learner.idFromName(n) for n in names]).learnDAG().arcs())

  def test_mutualInformation_arguments(self):
    learner = gum.BNLearner(self.agrumSrcDir("asia3.csv"))
    a, b, c = learner.names()[:3]
    for f in (learner.mutualInformation, learner.correctedMutualInformation):
      expected = f(a, b, [c])
      self.assertEqual(f(a, b, knowing=[c]), expected)
      self.assertEqual(f(a, b, [c, c]), expected)
      self.assertEqual(f(learner.idFromName(a), b, knowing=[learner.idFromName(c)]), expected)
      self.assertEqual(f(a, b), f(a, b, knowing=[]))
      with self.assertRaises(gum.MissingVariableInDatabase):
        f(a, "unknown")
    for f in (learner.mutualInformation, learner.correctedMutualInformation, learner.chi2, learner.G2):
      self.assertEqual(f(a, b, [c, c]), f(a, b, [c]))
      self.assertEqual(f(a, b, knowing=[c]), f(a, b, [c]))
      self.assertEqual(f(col1=a, col2=b, knowing=[c]), f(a, b, [c]))
      self.assertEqual(f(learner.idFromName(a), b, [learner.idFromName(c)]), f(a, b, [c]))
      for args in ((a, a), (a, a, [b]), (a, b, [a]), (a, b, [c, b])):
        with self.assertRaisesRegex(gum.DuplicateElement, "column '"):
          f(*args)
    expected = learner.logLikelihood([a], [b])
    self.assertEqual(learner.logLikelihood([a], [b, b]), expected)
    self.assertEqual(learner.logLikelihood(cols=[a], knowing=[b]), expected)
    self.assertEqual(learner.logLikelihood([learner.idFromName(a)], [learner.idFromName(b)]), expected)
    for args in (([a, a],), ([a], [a])):
      with self.assertRaisesRegex(gum.DuplicateElement, "column '"):
        learner.logLikelihood(*args)
    self.assertEqual(learner.score(a, [c, c]), learner.score(a, [c]))
    with self.assertRaisesRegex(gum.DuplicateElement, "column '"):
      learner.score(a, [c, a])
    for f in (learner.rawPseudoCount, learner.pseudoCount):
      with self.assertRaisesRegex(gum.DuplicateElement, "column '"):
        f([a, b, a])

  def test_dirichletPriorFromBNIsReadByNames(self):
    with tempfile.TemporaryDirectory() as tmp:
      csv = os.path.join(tmp, "data.csv")
      with open(csv, "w") as f:
        f.write("A,B,C\n" + "0,0,0\n0,1,1\n1,0,1\n1,1,1\n" * 40 + "0,0,1\n0,1,0\n1,0,0\n1,1,0\n" * 5)
      prior = gum.fastBN("A->C<-B")  # ids A=0, C=1, B=2 while the columns are A, B, C
      same = gum.fastBN("A;B;C;A->C<-B")  # ids A=0, B=1, C=2
      for name in "ABC":
        same.cpt(name).fillWith(prior.cpt(name))
      first, second = (gum.BNLearner(csv).useDirichletPrior(p, 100).learnParameters(same.dag()) for p in (prior, same))
      for name in "ABC":
        other = gum.Tensor(first.cpt(name)).fillWith(second.cpt(name))
        self.assertLess(float((first.cpt(name) - other).abs().max()), 1e-10)

      learner = gum.BNLearner(csv)
      with self.assertRaises(gum.NotFound):
        learner.useDirichletPrior(gum.fastBN("A->C"))
      with self.assertRaises(gum.InvalidArgument):
        learner.useDirichletPrior(gum.fastBN("A->C<-B{yes|no}"))

  def test_totalOrder_with_names(self):
    learner = gum.BNLearner(self.agrumSrcDir("asia3.csv"))
    learner.setTotalOrder(
      [
        VISIT_ASIA,
        TUBERCULOSIS,
        SMOKING,
        BRONCHITIS,
        LUNG,
        T_OR_C,
        POSITIVE_XRAY,
        DYSPNOEA,
      ]
    )
    bn = learner.learnBN()
    for tail, head in bn.dag().arcs():
      self.assertTrue(tail < head)

    learner.setTotalOrder([SMOKING, LUNG, BRONCHITIS, VISIT_ASIA])
    bn = learner.learnBN()
    for tail, head in bn.dag().arcs():
      if tail <= 3 and head <= 3:
        self.assertTrue(tail < head)

  def test_dirichlet(self):
    bn = gum.fastBN("A->B<-C->D->E<-B")
    gum.generateSample(bn, 2000, self.agrumSrcDir("dirichlet.csv"), with_labels=True)

    bn2 = gum.fastBN("A->B->C->D->E")
    gum.generateSample(bn2, 2000, self.agrumSrcDir("database.csv"), with_labels=True)

    # bn is used to give the variables and their domains
    learner = gum.BNLearner(self.agrumSrcDir("database.csv"), bn)
    learner.useDirichletPrior(self.agrumSrcDir("dirichlet.csv"), 10)
    learner.useScoreAIC()  # or another score with no included prior such as BDeu

    bn3 = learner.learnBN()

    self.assertEqual(bn3.size(), 5)

  # todo: reactivate as soon as a correct database is available
  def skipped_EM(self):
    learner = gum.BNLearner(self.agrumSrcDir("EM.csv"), ["#"])
    self.assertFalse(learner.hasMissingValues())

    learner = gum.BNLearner(self.agrumSrcDir("EM.csv"), ["?"])
    self.assertTrue(learner.hasMissingValues())

    dag = gum.DAG()
    for i in range(len(learner.names())):
      dag.addNodeWithId(i)

    dag.addArc(1, 0)
    dag.addArc(2, 1)
    dag.addArc(3, 2)

    with self.assertRaises(gum.MissingValueInDatabase):
      learner.learnParameters(dag)

    # EM with log-likelihood's evolution rate stopping criterion
    learner.useEM(1e-3, 0.15).EMsetMaxIter(10).EMsetMaxTime(200).EMdisableMaxIter().EMdisableMaxTime()
    learner.useSmoothingPrior()

    self.assertEqual(learner.EMMinEpsilonRate(), 1e-3)
    self.assertTrue(learner.EMisEnabledMinEpsilonRate())
    self.assertFalse(learner.EMisEnabledEpsilon())
    self.assertFalse(learner.EMisEnabledMaxIter())
    self.assertFalse(learner.EMisEnabledMaxTime())
    self.assertEqual(learner.EMMaxIter(), 10)
    self.assertEqual(learner.EMMaxTime(), 200)

    bn1 = learner.learnParameters(dag, False)

    # relaunch EM with the output of the previous EM to initialize the CPTs
    learner.useEM(1e-3, 0.002)
    bn2 = learner.learnParameters(bn1, False)

    # check that bn1 and bn2 are more or less the same
    for i in range(bn1.size()):
      if bn1.cpt(i).nbrDim() > 1:
        cpt1 = np.array(bn1.cpt(i).tolist())
        cpt1.shape = (bn1.cpt(i).domainSize(),)
        cpt2 = np.array(bn2.cpt(i).tolist())
        cpt2.shape = (bn2.cpt(i).domainSize(),)
      else:
        cpt1 = bn1.cpt(i)
        cpt2 = bn2.cpt(i)

      self.assertListsAlmostEqual(cpt1.tolist(), cpt2.tolist(), delta=0.1)

    # relaunch EM with diff stopping criterion
    learner.useEMWithDiffCriterion(0.05, 0.0)
    learner.learnParameters(bn2, False)

    learner.fitParameters(bn1, False)
    for i in range(bn1.size()):
      if bn1.cpt(i).nbrDim() > 1:
        cpt1 = np.array(bn1.cpt(i).tolist())
        cpt1.shape = (bn1.cpt(i).domainSize(),)
        cpt2 = np.array(bn2.cpt(i).tolist())
        cpt2.shape = (bn2.cpt(i).domainSize(),)
      else:
        cpt1 = bn1.cpt(i)
        cpt2 = bn2.cpt(i)

      self.assertListsAlmostEqual(cpt1.tolist(), cpt2.tolist(), delta=0.1)

    learner.useEMWithRateCriterion(1e-4, 0.35).EMsetMaxIter(2)
    learner.learnParameters(dag, False)
    self.assertEqual(learner.EMStateMessage(), "stopped with max iteration=2")

    learner.forbidEM()
    self.assertEqual(
      learner.EMStateMessage(),
      "EM is currently forbidden. Please enable it with useEM()",
    )

  # todo: reactivate as soon as a correct database is available
  def skipped_EM2(self):
    learner = gum.BNLearner(self.agrumSrcDir("EM2.csv"), ["?"])
    self.assertTrue(learner.hasMissingValues())
    learner.useSmoothingPrior()

    dag = gum.DAG()
    dag.addNodeWithId(0)
    dag.addNodeWithId(1)
    dag.addArc(0, 1)

    for i in range(10):
      learner.useEM(1e-3, 0.9).EMsetVerbosity(True)
      learner.EMsetMinEpsilonRate(1e-2)
      bn1 = learner.learnParameters(dag)
      delta = learner.EMHistory()[-1]

      learner.useEM(1e-3, 0)
      bn2 = learner.learnParameters(bn1)
      for i in range(bn1.size()):
        if bn1.cpt(i).nbrDim() > 1:
          cpt1 = np.array(bn1.cpt(i).tolist())
          cpt1.shape = (bn1.cpt(i).domainSize(),)
          cpt2 = np.array(bn2.cpt(i).tolist())
          cpt2.shape = (bn2.cpt(i).domainSize(),)
        else:
          cpt1 = bn1.cpt(i)
          cpt2 = bn2.cpt(i)

        self.assertListsAlmostEqual(cpt1.tolist(), cpt2.tolist(), delta=delta * 1.3)

  def testEMStoppingCriteriaAreIndependent(self):
    learner = gum.BNLearner(self.agrumSrcDir("asia3.csv"))
    self.assertTrue(learner.EMisEnabledMinEpsilonRate())
    self.assertFalse(learner.EMisEnabledEpsilon())

    learner.EMenableEpsilon()
    self.assertTrue(learner.EMisEnabledEpsilon())
    self.assertTrue(learner.EMisEnabledMinEpsilonRate())

    learner.EMdisableMinEpsilonRate()
    self.assertTrue(learner.EMisEnabledEpsilon())
    self.assertFalse(learner.EMisEnabledMinEpsilonRate())

    # useEMWith...Criterion: this criterion only
    learner.useEMWithRateCriterion(1e-3)
    self.assertTrue(learner.EMisEnabledMinEpsilonRate())
    self.assertFalse(learner.EMisEnabledEpsilon())
    learner.useEMWithDiffCriterion(1e-3)
    self.assertTrue(learner.EMisEnabledEpsilon())
    self.assertFalse(learner.EMisEnabledMinEpsilonRate())

  def test_chi2(self):
    learner = gum.BNLearner(self.agrumSrcDir("asia3.csv"))

    stat, pvalue = learner.chi2(SMOKING, LUNG)
    self.assertAlmostEqual(stat, 36.2256, delta=1e-4)
    self.assertAlmostEqual(pvalue, 0, delta=1e-4)

    stat, pvalue = learner.chi2(SMOKING, VISIT_ASIA)
    self.assertAlmostEqual(stat, 1.1257, delta=1e-4)
    self.assertAlmostEqual(pvalue, 0.2886, delta=1e-4)

    stat, pvalue = learner.chi2(LUNG, TUBERCULOSIS)
    self.assertAlmostEqual(stat, 0.6297, delta=1e-4)
    self.assertAlmostEqual(pvalue, 0.4274, delta=1e-4)

    stat, pvalue = learner.chi2(LUNG, TUBERCULOSIS, [T_OR_C])
    self.assertAlmostEqual(stat, 58.0, delta=1e-4)
    self.assertAlmostEqual(pvalue, 0.0, delta=1e-4)

    learner2 = gum.BNLearner(self.agrumSrcDir("chi2.csv"))

    stat, pvalue = learner2.chi2("A", "C")
    self.assertAlmostEqual(stat, 0.0007, delta=1e-3)
    self.assertAlmostEqual(pvalue, 0.978, delta=1e-3)

    stat, pvalue = learner2.chi2("A", "B")
    self.assertAlmostEqual(stat, 21.4348, delta=1e-3)
    self.assertAlmostEqual(pvalue, 3.6e-6, delta=1e-5)

    stat, pvalue = learner2.chi2("B", "A")
    self.assertAlmostEqual(stat, 21.4348, delta=1e-3)
    self.assertAlmostEqual(pvalue, 3.6e-6, delta=1e-5)

    stat, pvalue = learner2.chi2("B", "D")
    self.assertAlmostEqual(stat, 0.903, delta=1e-3)
    self.assertAlmostEqual(pvalue, 0.341, delta=1e-3)

    stat, pvalue = learner2.chi2("A", "C", ["B"])
    self.assertAlmostEqual(stat, 15.2205, delta=1e-3)
    self.assertAlmostEqual(pvalue, 0.0005, delta=1e-4)

  def test_knowingIsAColumnOrAListOfColumns(self):
    learner = gum.BNLearner(self.agrumSrcDir("chi2.csv"))  # columns A, B, C, D
    B = learner.idFromName("B")

    # a string is one column, not a list of single-letter columns
    with self.assertRaises(gum.MissingVariableInDatabase):
      learner.chi2("A", "C", knowing="BD")
    with self.assertRaises(gum.MissingVariableInDatabase):
      learner.logLikelihood("AC")

    expected = learner.chi2("A", "C", ["B"])
    for knowing in ("B", B, [B], ("B",)):
      self.assertEqual(learner.chi2("A", "C", knowing=knowing), expected)

    # the column 0 is a conditioning column, not an empty list
    self.assertEqual(learner.mutualInformation(1, 2, knowing=0), learner.mutualInformation(1, 2, [0]))
    self.assertNotEqual(learner.mutualInformation(1, 2, knowing=0), learner.mutualInformation(1, 2))

  def test_loglikelihood(self):
    learner = gum.BNLearner(self.agrumSrcDir("chi2.csv"))
    self.assertEqual(learner.nbRows(), 500)
    self.assertEqual(learner.nbCols(), 4)

    siz = -1.0 * learner.nbRows()

    stat = learner.logLikelihood(["A"]) / siz
    self.assertAlmostEqual(stat, 0.99943499, delta=1e-5)
    stat = learner.logLikelihood(["B"]) / siz
    self.assertAlmostEqual(stat, 0.9986032, delta=1e-5)
    stat = learner.logLikelihood(["A", "B"]) / siz
    self.assertAlmostEqual(stat, 1.9668973, delta=1e-5)
    stat = learner.logLikelihood(["A"], ["B"]) / siz
    self.assertAlmostEqual(stat, 1.9668973 - 0.9986032, delta=1e-5)

    stat = learner.logLikelihood(["C"]) / siz
    self.assertAlmostEqual(stat, 0.99860302, delta=1e-5)
    stat = learner.logLikelihood(["D"]) / siz
    self.assertAlmostEqual(stat, 0.40217919, delta=1e-5)
    stat = learner.logLikelihood(["C", "D"]) / siz
    self.assertAlmostEqual(stat, 1.40077995, delta=1e-5)
    stat = learner.logLikelihood(["C"], ["D"]) / siz
    self.assertAlmostEqual(stat, 1.40077995 - 0.40217919, delta=1e-5)

  def testPossibleEdge(self):
    # possible edges are not relevant
    learner = gum.BNLearner(self.agrumSrcDir("asia3.csv"))
    learner.addPossibleEdge(VISIT_ASIA, LUNG)
    learner.addPossibleEdge(VISIT_ASIA, SMOKING)
    bn = learner.learnBN()
    self.assertEqual(bn.sizeArcs(), 0)

    # possible edges are relevant
    learner = gum.BNLearner(self.agrumSrcDir("asia3.csv"))
    learner.addPossibleEdge(SMOKING, BRONCHITIS)
    learner.addPossibleEdge(T_OR_C, POSITIVE_XRAY)
    possiblearcs = {
      (bn.idFromName(BRONCHITIS), bn.idFromName(SMOKING)),
      (bn.idFromName(SMOKING), bn.idFromName(BRONCHITIS)),
      (bn.idFromName(T_OR_C), bn.idFromName(POSITIVE_XRAY)),
      (bn.idFromName(POSITIVE_XRAY), bn.idFromName(T_OR_C)),
    }
    bn = learner.learnBN()
    self.assertEqual(bn.sizeArcs(), 2)
    self.assertTrue(possiblearcs.issuperset(bn.arcs()))

    # mixed with a forbidden arc
    learner = gum.BNLearner(self.agrumSrcDir("asia3.csv"))
    learner.addPossibleEdge(SMOKING, LUNG)
    learner.addPossibleEdge(T_OR_C, POSITIVE_XRAY)
    learner.addForbiddenArc(SMOKING, BRONCHITIS)

    possiblearcs = {
      (bn.idFromName(LUNG), bn.idFromName(SMOKING)),
      (bn.idFromName(SMOKING), bn.idFromName(LUNG)),
      (bn.idFromName(T_OR_C), bn.idFromName(POSITIVE_XRAY)),
      (bn.idFromName(POSITIVE_XRAY), bn.idFromName(T_OR_C)),
      (bn.idFromName(BRONCHITIS), bn.idFromName(SMOKING)),
      (bn.idFromName(SMOKING), bn.idFromName(BRONCHITIS)),
    }

    forbiddenarcs = {(bn.idFromName(SMOKING), bn.idFromName(BRONCHITIS))}

    bn = learner.learnBN()
    self.assertLessEqual(bn.sizeArcs(), 4)
    self.assertTrue(possiblearcs.issuperset(bn.arcs()))
    self.assertTrue(forbiddenarcs.isdisjoint(bn.arcs()))

    # mixed with a mandatory arc
    learner = gum.BNLearner(self.agrumSrcDir("asia3.csv"))
    learner.addPossibleEdge(SMOKING, LUNG)
    learner.addPossibleEdge(BRONCHITIS, SMOKING)
    learner.addMandatoryArc(VISIT_ASIA, BRONCHITIS)

    testedarcs = {
      (bn.idFromName(LUNG), bn.idFromName(SMOKING)),
      (bn.idFromName(SMOKING), bn.idFromName(LUNG)),
      (bn.idFromName(BRONCHITIS), bn.idFromName(SMOKING)),
      (bn.idFromName(SMOKING), bn.idFromName(BRONCHITIS)),
      (bn.idFromName(VISIT_ASIA), bn.idFromName(BRONCHITIS)),
    }

    forcedarcs = {(bn.idFromName(VISIT_ASIA), bn.idFromName(BRONCHITIS))}

    learner.useGreedyHillClimbing()
    bn = learner.learnBN()
    self.assertLessEqual(bn.sizeArcs(), 3)
    self.assertGreaterEqual(bn.sizeArcs(), 1)
    self.assertTrue(testedarcs.issuperset(bn.arcs()))
    self.assertTrue(set(bn.arcs()).issuperset(forcedarcs))

  def testPossibleEdgeWithTabuList(self):
    # possible edges are not relevant
    learner = gum.BNLearner(self.agrumSrcDir("asia3.csv"))
    learner.useLocalSearchWithTabuList()
    learner.allowArcTriangleDeletions(True)
    learner.addPossibleEdge(VISIT_ASIA, LUNG)
    learner.addPossibleEdge(VISIT_ASIA, SMOKING)

    bn = learner.learnBN()
    self.assertEqual(bn.sizeArcs(), 0)

    # possible edges are relevant
    learner = gum.BNLearner(self.agrumSrcDir("asia3.csv"))
    learner.useLocalSearchWithTabuList()
    learner.addPossibleEdge(SMOKING, LUNG)
    learner.addPossibleEdge(BRONCHITIS, SMOKING)
    possiblearcs = {
      (bn.idFromName(LUNG), bn.idFromName(SMOKING)),
      (bn.idFromName(SMOKING), bn.idFromName(LUNG)),
      (bn.idFromName(BRONCHITIS), bn.idFromName(SMOKING)),
      (bn.idFromName(SMOKING), bn.idFromName(BRONCHITIS)),
    }

    bn = learner.learnBN()
    self.assertEqual(bn.sizeArcs(), 2)
    self.assertTrue(possiblearcs.issuperset(bn.arcs()))

    # mixed with a forbidden arc
    learner = gum.BNLearner(self.agrumSrcDir("asia3.csv"))
    learner.useLocalSearchWithTabuList()
    learner.addPossibleEdge(SMOKING, LUNG)
    learner.addPossibleEdge(BRONCHITIS, SMOKING)
    learner.addForbiddenArc(SMOKING, BRONCHITIS)

    possiblearcs = {
      (bn.idFromName(LUNG), bn.idFromName(SMOKING)),
      (bn.idFromName(SMOKING), bn.idFromName(LUNG)),
      (bn.idFromName(BRONCHITIS), bn.idFromName(SMOKING)),
      (bn.idFromName(SMOKING), bn.idFromName(BRONCHITIS)),
    }

    forbiddenarcs = {(bn.idFromName(SMOKING), bn.idFromName(BRONCHITIS))}
    bn = learner.learnBN()
    self.assertEqual(bn.sizeArcs(), 2)
    self.assertTrue(possiblearcs.issuperset(bn.arcs()))
    self.assertTrue(forbiddenarcs.isdisjoint(bn.arcs()))

    # mixed with a mandatory arc
    learner = gum.BNLearner(self.agrumSrcDir("asia3.csv"))
    learner.useLocalSearchWithTabuList()
    learner.addPossibleEdge(SMOKING, LUNG)
    learner.addPossibleEdge(BRONCHITIS, SMOKING)
    learner.addMandatoryArc(VISIT_ASIA, BRONCHITIS)

    testedarcs = {
      (bn.idFromName(LUNG), bn.idFromName(SMOKING)),
      (bn.idFromName(SMOKING), bn.idFromName(LUNG)),
      (bn.idFromName(BRONCHITIS), bn.idFromName(SMOKING)),
      (bn.idFromName(SMOKING), bn.idFromName(BRONCHITIS)),
      (bn.idFromName(VISIT_ASIA), bn.idFromName(BRONCHITIS)),
    }

    bn = learner.learnBN()
    self.assertEqual(bn.sizeArcs(), 3)
    self.assertTrue(testedarcs.issuperset(bn.arcs()))

  def testPossibleEdgeWithGHC(self):
    # possible edges are not relevant
    learner = gum.BNLearner(self.agrumSrcDir("asia3.csv"))
    learner.useGreedyHillClimbing()
    learner.addPossibleEdge(VISIT_ASIA, LUNG)
    learner.addPossibleEdge(VISIT_ASIA, SMOKING)

    bn = learner.learnBN()
    self.assertEqual(bn.sizeArcs(), 0)

    # possible edges are relevant
    learner = gum.BNLearner(self.agrumSrcDir("asia3.csv"))
    learner.useGreedyHillClimbing()
    learner.addPossibleEdge(SMOKING, LUNG)
    learner.addPossibleEdge(BRONCHITIS, SMOKING)
    possiblearcs = {
      (bn.idFromName(LUNG), bn.idFromName(SMOKING)),
      (bn.idFromName(SMOKING), bn.idFromName(LUNG)),
      (bn.idFromName(BRONCHITIS), bn.idFromName(SMOKING)),
      (bn.idFromName(SMOKING), bn.idFromName(BRONCHITIS)),
    }

    bn = learner.learnBN()
    self.assertEqual(bn.sizeArcs(), 2)
    self.assertTrue(possiblearcs.issuperset(bn.arcs()))

    # mixed with a forbidden arc
    learner = gum.BNLearner(self.agrumSrcDir("asia3.csv"))
    learner.useGreedyHillClimbing()
    learner.addPossibleEdge(SMOKING, LUNG)
    learner.addPossibleEdge(BRONCHITIS, SMOKING)
    learner.addForbiddenArc(SMOKING, BRONCHITIS)

    possiblearcs = {
      (bn.idFromName(LUNG), bn.idFromName(SMOKING)),
      (bn.idFromName(SMOKING), bn.idFromName(LUNG)),
      (bn.idFromName(BRONCHITIS), bn.idFromName(SMOKING)),
      (bn.idFromName(SMOKING), bn.idFromName(BRONCHITIS)),
    }

    forbiddenarcs = {(bn.idFromName(SMOKING), bn.idFromName(BRONCHITIS))}
    bn = learner.learnBN()
    self.assertEqual(bn.sizeArcs(), 2)
    self.assertTrue(possiblearcs.issuperset(bn.arcs()))
    self.assertTrue(forbiddenarcs.isdisjoint(bn.arcs()))

    # mixed with a mandatory arc
    learner = gum.BNLearner(self.agrumSrcDir("asia3.csv"))
    learner.useGreedyHillClimbing()
    learner.addPossibleEdge(SMOKING, LUNG)
    learner.addPossibleEdge(BRONCHITIS, SMOKING)
    learner.addMandatoryArc(VISIT_ASIA, BRONCHITIS)

    testedarcs = {
      (bn.idFromName(LUNG), bn.idFromName(SMOKING)),
      (bn.idFromName(SMOKING), bn.idFromName(LUNG)),
      (bn.idFromName(BRONCHITIS), bn.idFromName(SMOKING)),
      (bn.idFromName(SMOKING), bn.idFromName(BRONCHITIS)),
      (bn.idFromName(VISIT_ASIA), bn.idFromName(BRONCHITIS)),
    }

    bn = learner.learnBN()
    self.assertEqual(bn.sizeArcs(), 3)
    self.assertTrue(testedarcs.issuperset(bn.arcs()))

  def testLearnEssentialGraph(self):
    learner = gum.BNLearner(self.agrumSrcDir("asia.csv"))
    learner.useMIIC()
    eg = learner.learnEssentialGraph()  # the CPDAG of the learned DAG, not the learned PDAG
    cpdag = gum.CPDAG.fromDAG(learner.learnDAG())
    self.assertEqual(eg.arcs(), cpdag.arcs())
    self.assertEqual(eg.edges(), cpdag.edges())
    self.assertEqual(eg.nameFromId(learner.idFromName("smoking?")), "smoking?")

    learner = gum.BNLearner(self.agrumSrcDir("asia.csv"))
    learner.useGreedyHillClimbing()
    eg = learner.learnEssentialGraph()
    self.assertTrue(eg.cpdag().contains(learner.learnDAG()))

    # the errors are not hidden any more
    learner = gum.BNLearner(self.agrumSrcDir("EM.csv"), ["?"])
    learner.useMIIC()
    with self.assertRaises(gum.MissingValueInDatabase):
      learner.learnEssentialGraph()

  def testHybridLearning(self):
    learner = gum.BNLearner(self.agrumSrcDir("data1.csv"))
    learner.useMIIC()
    eg = learner.learnEssentialGraph()
    skel = eg.skeleton()

    learner = gum.BNLearner(self.agrumSrcDir("data1.csv"))
    learner.setPossibleSkeleton(skel)
    bn = learner.learnBN()

    # A--V is reversible: V->A gives the smaller CPTs (V has 3 values, A has 4)
    self.assertEqual(bn.sizeArcs(), 4)
    self.assertEqual(bn.parents(bn.idFromName("A")), {bn.idFromName("V")})
    self.assertEqual(bn.parents(bn.idFromName("Y")), {bn.idFromName("X"), bn.idFromName("V")})
    self.assertEqual(bn.parents(bn.idFromName("Z")), {bn.idFromName("Y")})

  def testHybridLearning2(self):
    learner = gum.BNLearner(self.agrumSrcDir("data1.csv"))
    learner.useGreedyHillClimbing()
    eg = learner.learnEssentialGraph()
    skel = eg.skeleton()

    learner = gum.BNLearner(self.agrumSrcDir("data1.csv"))
    learner.setPossibleSkeleton(skel)
    bn = learner.learnBN()

    # A--V is reversible: V->A gives the smaller CPTs (V has 3 values, A has 4)
    self.assertEqual(bn.sizeArcs(), 4)
    self.assertEqual(bn.parents(bn.idFromName("A")), {bn.idFromName("V")})
    self.assertEqual(bn.parents(bn.idFromName("Y")), {bn.idFromName("X"), bn.idFromName("V")})
    self.assertEqual(bn.parents(bn.idFromName("Z")), {bn.idFromName("Y")})

    learner = gum.BNLearner(self.agrumSrcDir("data1.csv"))
    learner.setPossibleEdges(skel.edges())
    bn = learner.learnBN()

    # A--V is reversible: V->A gives the smaller CPTs (V has 3 values, A has 4)
    self.assertEqual(bn.sizeArcs(), 4)
    self.assertEqual(bn.parents(bn.idFromName("A")), {bn.idFromName("V")})
    self.assertEqual(bn.parents(bn.idFromName("Y")), {bn.idFromName("X"), bn.idFromName("V")})
    self.assertEqual(bn.parents(bn.idFromName("Z")), {bn.idFromName("Y")})

  def test_RecordWeight(self):
    filename = self.agrumSrcDir("dataW.csv")
    bn = gum.fastBN("X->Y")
    with open(filename, "w") as src:
      src.write("""X,Y
  1,0
  0,1
  0,1
  0,0
  1,0
  0,1
  1,1
  0,1
  """)
    learner = gum.BNLearner(filename)
    bn1 = learner.learnParameters(bn.dag())

    with open(filename, "w") as src:
      src.write("""X,Y
  0,0
  1,0
  0,1
  1,1
  """)
    learner = gum.BNLearner(filename)

    learner.setRecordWeight(1, 2.0)
    learner.setRecordWeight(2, 4.0)

    self.assertEqual(learner.recordWeight(0), 1.0)
    self.assertEqual(learner.recordWeight(1), 2.0)
    self.assertEqual(learner.recordWeight(2), 4.0)
    self.assertEqual(learner.recordWeight(3), 1.0)

    self.assertEqual(learner.databaseWeight(), 8)

    learner.setDatabaseWeight(3.0 * learner.nbRows())

    self.assertEqual(learner.recordWeight(0), 3.0)
    self.assertEqual(learner.recordWeight(1), 3.0)
    self.assertEqual(learner.recordWeight(2), 3.0)
    self.assertEqual(learner.recordWeight(3), 3.0)

    self.assertEqual(learner.databaseWeight(), 3.0 * learner.nbRows())

    learner.setRecordWeight(1, 1.0)
    learner.setRecordWeight(2, 1.0)

    self.assertEqual(learner.recordWeight(0), 3.0)
    self.assertEqual(learner.recordWeight(1), 1.0)
    self.assertEqual(learner.recordWeight(2), 1.0)
    self.assertEqual(learner.recordWeight(3), 3.0)

    self.assertEqual(learner.databaseWeight(), 8)

    learner = gum.BNLearner(filename)

    learner.setRecordWeight(1, 2.0)
    learner.setRecordWeight(2, 4.0)

    bn2 = learner.learnParameters(bn.dag())
    self.assertTrue(np.array_equal(bn1.cpt("X").toarray(), bn2.cpt("X").toarray()))
    self.assertTrue(np.array_equal(bn1.cpt("Y").toarray(), bn2.cpt("Y").toarray()))

  def testPseudoCount(self):
    filename = self.agrumSrcDir("dataW.csv")
    with open(filename, "w") as src:
      src.write("""X,Y,Z
0,1,2
0,1,0
0,0,2
1,0,2
0,1,1
1,1,1
0,1,1
""")
    learner = gum.BNLearner(filename)
    self.assertEqual(learner.nbRows(), 7)
    self.assertEqual(learner.nbCols(), 3)

    self.assertEqual(learner.rawPseudoCount(["X"]), (5, 2))
    self.assertEqual(learner.rawPseudoCount(["X", "Z"]), (1, 0, 2, 1, 2, 1))
    self.assertEqual(learner.rawPseudoCount(["Y", "Z"]), (0, 1, 0, 3, 2, 1))

    learner.useSmoothingPrior(0.1)

    self.assertEqual(learner.rawPseudoCount(["X"]), (5.1, 2.1))
    self.assertEqual(learner.rawPseudoCount(["X", "Z"]), (1.1, 0.1, 2.1, 1.1, 2.1, 1.1))
    self.assertEqual(learner.rawPseudoCount(["Y", "Z"]), (0.1, 1.1, 0.1, 3.1, 2.1, 1.1))

    learner = gum.BNLearner(filename)
    self.assertEqual(learner.pseudoCount(["X"]).tolist(), [5, 2])
    self.assertEqual(learner.pseudoCount(["X", "Z"]).tolist(), [[1, 0], [2, 1], [2, 1]])
    self.assertEqual(learner.pseudoCount(["Y", "Z"]).tolist(), [[0, 1], [0, 3], [2, 1]])
    self.assertEqual(learner.pseudoCount(["Z", "Y"]).tolist(), [[0, 0, 2], [1, 3, 1]])

    learner.useSmoothingPrior(0.1)

    self.assertEqual(learner.pseudoCount(["X"]).tolist(), [5.1, 2.1])
    self.assertEqual(
      learner.pseudoCount(["X", "Z"]).tolist(),
      [[1.1, 0.1], [2.1, 1.1], [2.1, 1.1]],
    )
    self.assertEqual(
      learner.pseudoCount(["Y", "Z"]).tolist(),
      [[0.1, 1.1], [0.1, 3.1], [2.1, 1.1]],
    )
    self.assertEqual(learner.pseudoCount(["Z", "Y"]).tolist(), [[0.1, 0.1, 2.1], [1.1, 3.1, 1.1]])

  def test_dbWithGuil(self):
    filename = self.agrumSrcDir("csv_quoted.csv")
    with open(filename, "w") as src:
      src.write("""X,Y,Z
0,1,2
0,1",0
0,0,2
1,"0,2
0,"1",1
1,1,1
0,1,1
""")

    with self.assertRaises(SyntaxError):
      learner = gum.BNLearner(filename)
      learner.useScoreBIC()
      learner.useGreedyHillClimbing()
      learner.learnBN()

  def test_useScorefNML(self):
    learner = gum.BNLearner(self.agrumSrcDir("asia3.csv"))
    learner.useGreedyHillClimbing()
    self.assertEqual(learner.useScorefNML().state()["Score"][0], "fNML")  # chainable

    # fNML = log2-likelihood - log2 C(2, n): normalizing sum of the NML distribution of a binary variable
    n = learner.nbRows()

    def lterm(h):
      res = math.lgamma(n + 1) - math.lgamma(h + 1) - math.lgamma(n - h + 1)
      if h > 0:
        res += h * math.log(h / n)
      if h < n:
        res += (n - h) * math.log((n - h) / n)
      return res

    log2C = math.log2(sum(math.exp(lterm(h)) for h in range(n + 1)))
    # asia3.csv has 934 records: the regret is read from a precomputed table (n < 1000), whose entries are within
    # 1e-6 bit of the exact values
    self.assertAlmostEqual(learner.score(LUNG), learner.logLikelihood([LUNG]) - log2C, delta=1e-5)
    self.assertIsInstance(learner.learnDAG(), gum.DAG)  # structure learned with the fNML score

  def test_mutualInfo(self):
    learner = gum.BNLearner(self.agrumSrcDir("asia3.csv"))

    self.assertAlmostEqual(learner.mutualInformation(LUNG, SMOKING), 0.0332346154587978, delta=1e-6)

    learner.useNoCorrection()
    self.assertAlmostEqual(learner.mutualInformation(LUNG, SMOKING), 0.0332346154587978, delta=1e-6)

    learner.useMDLCorrection()
    self.assertAlmostEqual(learner.mutualInformation(LUNG, SMOKING), 0.0332346154587978, delta=1e-6)

    learner.useNMLCorrection()
    self.assertAlmostEqual(learner.mutualInformation(LUNG, SMOKING), 0.0332346154587978, delta=1e-6)

    learner.useNoCorrection()
    self.assertAlmostEqual(
      learner.correctedMutualInformation(LUNG, SMOKING),
      0.0332346154587978,
      delta=1e-6,
    )

    learner.useMDLCorrection()
    self.assertAlmostEqual(learner.correctedMutualInformation(LUNG, SMOKING), 0.0279523, delta=1e-6)

    learner.useNMLCorrection()
    self.assertAlmostEqual(learner.correctedMutualInformation(LUNG, SMOKING), 0.0292368, delta=1e-6)

  def test_conditionalMutualInfo(self):
    learner = gum.BNLearner(self.agrumSrcDir("asia3.csv"))

    self.assertAlmostEqual(
      learner.mutualInformation(BRONCHITIS, LUNG, [SMOKING]),
      0.00159046091867418,
      delta=1e-6,
    )

    learner.useNoCorrection()
    self.assertAlmostEqual(
      learner.mutualInformation(BRONCHITIS, LUNG, [SMOKING]),
      0.00159046091867418,
      delta=1e-6,
    )

    learner.useMDLCorrection()
    self.assertAlmostEqual(
      learner.mutualInformation(BRONCHITIS, LUNG, [SMOKING]),
      0.00159046091867418,
      delta=1e-6,
    )

    learner.useNMLCorrection()
    self.assertAlmostEqual(
      learner.mutualInformation(BRONCHITIS, LUNG, [SMOKING]),
      0.00159046091867418,
      delta=1e-6,
    )

    learner.useNoCorrection()
    self.assertAlmostEqual(
      learner.correctedMutualInformation(BRONCHITIS, LUNG, [SMOKING]),
      0.00159046091867418,
      delta=1e-6,
    )

    learner.useMDLCorrection()
    self.assertAlmostEqual(
      learner.correctedMutualInformation(BRONCHITIS, LUNG, [SMOKING]),
      -0.00897408,
      delta=1e-6,
    )

    learner.useNMLCorrection()
    self.assertAlmostEqual(
      learner.correctedMutualInformation(BRONCHITIS, LUNG, [SMOKING]),
      -0.00486096,
      delta=1e-6,
    )

  def testFCILearnPAG(self):
    learner = gum.BNLearner(self.agrumSrcDir("asia.csv"))
    learner.useFCI().setFCIAlpha(0.05)
    pag = learner.learnPAG()

    self.assertEqual(pag.size(), 8)
    self.assertGreater(pag.sizeEdges(), 0)
    for n in pag.nodes():
      self.assertTrue(pag.existsNode(n))
    for e in pag.edges():
      self.assertIn(
        pag.markAt(e[0], e[1]),
        (gum.EdgeMark_Circle, gum.EdgeMark_Tail, gum.EdgeMark_Arrowhead),
      )
      self.assertIn(
        pag.markAt(e[1], e[0]),
        (gum.EdgeMark_Circle, gum.EdgeMark_Tail, gum.EdgeMark_Arrowhead),
      )

  def testFCILearnPAGvsLearnPDAG(self):
    learner = gum.BNLearner(self.agrumSrcDir("asia.csv"))
    learner.useFCI().setFCIAlpha(0.05)
    pag = learner.learnPAG()
    pdag = learner.learnPDAG()

    self.assertEqual(pag.size(), pdag.size())
    # the PDAG of the representative MAG of the PAG (Zhang 2008, Theorem 2)
    self.assertEqual(pdag.sizeArcs() + pdag.sizeEdges(), pag.sizeEdges())
    for x, y in pag.edges():
      if pag.isArrowhead(x, y) and not pag.isArrowhead(y, x):
        self.assertIn((x, y), pdag.arcs())
      elif pag.isArrowhead(y, x) and not pag.isArrowhead(x, y):
        self.assertIn((y, x), pdag.arcs())

    # the DAG orients it, the latent couples are its edges <->
    dag = learner.learnDAG()
    self.assertEqual(dag.sizeArcs(), pag.sizeEdges())

  def testFCILearnPAGDeprecatedToMixedGraph(self):
    # transitory: to be removed with PAG.toMixedGraph (deprecated after 3.3.2)
    if not hasattr(gum.PAG, "toMixedGraph"):
      self.skipTest("the deprecated PAG.toMixedGraph has been removed")
    learner = gum.BNLearner(self.agrumSrcDir("asia.csv"))
    learner.useFCI().setFCIAlpha(0.05)
    pag = learner.learnPAG()
    with warnings.catch_warnings():
      warnings.simplefilter("ignore", DeprecationWarning)
      self.assertEqual(pag.toMixedGraph().size(), pag.size())
    with self.assertWarns(DeprecationWarning):
      pag.toMixedGraph()

  def testFCILearnPAGManualPAG(self):
    p = gum.PAG()
    for i in range(4):
      p.addNodeWithId(i)
    p.addEdge(0, 1, gum.EdgeMark_Tail, gum.EdgeMark_Arrowhead)
    p.addEdge(1, 2, gum.EdgeMark_Circle, gum.EdgeMark_Circle)
    p.addEdge(2, 3, gum.EdgeMark_Arrowhead, gum.EdgeMark_Arrowhead)

    self.assertTrue(p.isDefinitelyDirected(0, 1))
    self.assertTrue(p.isCircle(1, 2))
    self.assertTrue(p.isCircle(2, 1))
    self.assertTrue(p.isBidirected(2, 3))
    self.assertFalse(p.isDefinitelyDirected(1, 2))

    dot = p.toDot()
    self.assertIn("digraph", dot)

  def testFCIErrorOnInvalidPAG(self):
    learner = gum.BNLearner(self.agrumSrcDir("asia.csv"))
    with self.assertRaises(gum.OperationNotAllowed):
      learner.fciErrorOnInvalidPAG()
    learner.useFCI()
    self.assertFalse(learner.fciErrorOnInvalidPAG())
    self.assertIs(learner.setFCIErrorOnInvalidPAG(True), learner)
    self.assertTrue(learner.fciErrorOnInvalidPAG())
    learner.learnDAG()  # a valid PAG: no error

    gum.config.push()
    try:
      gum.config["learning", "fciErrorOnInvalidPAG"] = True
      other = gum.BNLearner(self.agrumSrcDir("asia.csv"))
      self.assertTrue(other.useFCI().fciErrorOnInvalidPAG())
    finally:
      gum.config.pop()

  def testFCIExhaustiveSepSetDefaultFalse(self):
    learner = gum.BNLearner(self.agrumSrcDir("asia.csv"))
    learner.useFCI()
    self.assertFalse(learner.fciExhaustiveSepSet())

  def testFCIExhaustiveSepSetRoundtrip(self):
    learner = gum.BNLearner(self.agrumSrcDir("asia.csv"))
    learner.useFCI()
    learner.setFCIExhaustiveSepSet(True)
    self.assertTrue(learner.fciExhaustiveSepSet())
    learner.setFCIExhaustiveSepSet(False)
    self.assertFalse(learner.fciExhaustiveSepSet())

  def testFCIExhaustiveSepSetChaining(self):
    learner = gum.BNLearner(self.agrumSrcDir("asia.csv"))
    # method must return self for chaining
    result = learner.useFCI().setFCIExhaustiveSepSet(True)
    self.assertIs(result, learner)

  def testFCIExhaustiveSepSetProducesValidPAG(self):
    learner = gum.BNLearner(self.agrumSrcDir("asia.csv"))
    learner.useFCI().setFCIExhaustiveSepSet(True)
    pag = learner.learnPAG()
    self.assertEqual(pag.size(), 8)
    for e in pag.edges():
      self.assertIn(
        pag.markAt(e[0], e[1]),
        (gum.EdgeMark_Circle, gum.EdgeMark_Tail, gum.EdgeMark_Arrowhead),
      )

  def testFCIExhaustiveSepSetSameSkeleton(self):
    learner_std = gum.BNLearner(self.agrumSrcDir("asia.csv"))
    learner_std.useFCI().setFCIExhaustiveSepSet(False)
    pag_std = learner_std.learnPAG()

    learner_exh = gum.BNLearner(self.agrumSrcDir("asia.csv"))
    learner_exh.useFCI().setFCIExhaustiveSepSet(True)
    pag_exh = learner_exh.learnPAG()

    # skeleton invariant: exhaustive mode must not add or remove edges
    self.assertEqual(pag_std.sizeEdges(), pag_exh.sizeEdges())
    for e in pag_std.edges():
      self.assertTrue(pag_exh.existsEdge(e[0], e[1]))

  def testFCIExhaustiveSepSetRaisesWithoutFCI(self):
    learner = gum.BNLearner(self.agrumSrcDir("asia.csv"))
    with self.assertRaises(gum.OperationNotAllowed):
      learner.setFCIExhaustiveSepSet(True)
    with self.assertRaises(gum.OperationNotAllowed):
      learner.fciExhaustiveSepSet()

  def testFCIOnlyValidWithFCIAlgo(self):
    learner = gum.BNLearner(self.agrumSrcDir("asia.csv"))
    with self.assertRaises(gum.OperationNotAllowed):
      learner.learnPAG()

  def testFCIEdgeMarkConstants(self):
    self.assertEqual(gum.EdgeMark_Circle, 0)
    self.assertEqual(gum.EdgeMark_Tail, 1)
    self.assertEqual(gum.EdgeMark_Arrowhead, 2)

  def testNonRegression_GHCWithInitialDAG(self):
    # Regression: GHC raised DuplicateElement when setInitialDAG was called
    # with a initial DAG learned
    bn_ref = gum.loadBN(self.agrumSrcDir("alarm.bif"), verbose=False)
    with tempfile.NamedTemporaryFile(suffix=".csv", delete=False) as f:
      csv_path = f.name
    try:
      gum.generateSample(bn_ref, 2000, csv_path, with_labels=True)
      learner = gum.BNLearner(csv_path, bn_ref)
      bn2 = gum.fastBN(
        "VENTTUBE{ZERO|LOW|NORMAL|HIGH}->MINVOL{ZERO|LOW|NORMAL|HIGH};HYPOVOLEMIA{TRUE|FALSE}->LVEDVOLUME{LOW|NORMAL|HIGH};CO{LOW|NORMAL|HIGH}->BP{LOW|NORMAL|HIGH};LVFAILURE{TRUE|FALSE}->LVEDVOLUME;PAP{LOW|NORMAL|HIGH}->PULMEMBOLUS{TRUE|FALSE};VENTALV{ZERO|LOW|NORMAL|HIGH}->ARTCO2{LOW|NORMAL|HIGH};PULMEMBOLUS->SHUNT{NORMAL|HIGH};HISTORY{TRUE|FALSE}->LVFAILURE;ERRCAUTER{TRUE|FALSE}->HREKG{LOW|NORMAL|HIGH};VENTLUNG{ZERO|LOW|NORMAL|HIGH}->EXPCO2{ZERO|LOW|NORMAL|HIGH};MINVOL->VENTLUNG;MINVOLSET{LOW|NORMAL|HIGH}->VENTMACH{ZERO|LOW|NORMAL|HIGH};PRESS{ZERO|LOW|NORMAL|HIGH}->KINKEDTUBE{TRUE|FALSE};ARTCO2->EXPCO2;ANAPHYLAXIS{TRUE|FALSE}->TPR{LOW|NORMAL|HIGH};INTUBATION{NORMAL|ESOPHAGEAL|ONESIDED}->SHUNT;ARTCO2->CATECHOL{NORMAL|HIGH};LVEDVOLUME->PCWP{LOW|NORMAL|HIGH};FIO2{LOW|NORMAL}->PVSAT{LOW|NORMAL|HIGH};HR{LOW|NORMAL|HIGH}->HREKG;VENTTUBE->PRESS;DISCONNECT{TRUE|FALSE}->VENTTUBE;VENTALV->PVSAT;LVFAILURE->STROKEVOLUME{LOW|NORMAL|HIGH};HYPOVOLEMIA->STROKEVOLUME;STROKEVOLUME->CO;ERRCAUTER->HRSAT{LOW|NORMAL|HIGH};TPR->CATECHOL;VENTMACH->VENTTUBE;PVSAT->SAO2{LOW|NORMAL|HIGH};TPR->BP;STROKEVOLUME->LVEDVOLUME;CATECHOL->HR;HR->HRSAT;LVEDVOLUME->CVP{LOW|NORMAL|HIGH};HR->HRBP{LOW|NORMAL|HIGH};VENTALV->INTUBATION;SHUNT->SAO2;HRSAT->HREKG;HR->CO;MINVOL->VENTALV;VENTLUNG->VENTALV;ERRLOWOUTPUT{TRUE|FALSE}->HRBP;INSUFFANESTH{TRUE|FALSE}"
      )
      bn4 = learner.useGreedyHillClimbing().useNMLCorrection().useScoreBDeu().setInitialDAG(bn2.dag()).learnBN()
      self.assertEqual(bn4.size(), bn_ref.size())
    finally:
      os.unlink(csv_path)

  def testDefaultParametersCanBeOmittedOrNamed(self):
    # the optional parameters default to the keys of the section "learning" of the configuration;
    # all the useXXX() chain, with or without the optional parameters, positional or named
    learner = gum.BNLearner(self.agrumSrcDir("asia.csv"))
    self.assertIs(learner.useBDeuPrior(), learner)
    self.assertIs(learner.useBDeuPrior(weight=2), learner)
    self.assertIs(learner.useSmoothingPrior(), learner)
    self.assertIs(learner.useSmoothingPrior(weight=0.5), learner)
    self.assertIs(learner.useDirichletPrior(self.agrumSrcDir("asia.csv")), learner)
    self.assertIs(learner.useDirichletPrior(self.agrumSrcDir("asia.csv"), weight=3), learner)
    self.assertIs(learner.useEM(1e-3), learner)
    self.assertIs(learner.useEM(1e-3, noise=0.2), learner)
    self.assertIs(learner.useEM(epsilon=1e-3, noise=0.2), learner)
    self.assertIs(learner.useEMWithRateCriterion(1e-3), learner)
    self.assertIs(learner.useEMWithRateCriterion(1e-3, 0.2), learner)
    self.assertIs(learner.useEMWithDiffCriterion(epsilon=1e-3), learner)
    self.assertIs(learner.useEMWithDiffCriterion(1e-3, noise=0.2), learner)
    self.assertIs(learner.useLocalSearchWithTabuList(), learner)
    self.assertIs(learner.useLocalSearchWithTabuList(tabu_size=50), learner)
    self.assertIs(learner.useLocalSearchWithTabuList(50, 3), learner)
    self.assertIs(learner.useLocalSearchWithTabuList(tabu_size=50, nb_decrease=3), learner)
    self.assertIs(learner.useLocalSearchWithTabuList(nb_decrease=3), learner)

    with self.assertRaises(gum.OutOfBounds):
      learner.useBDeuPrior(weight=-1)

  def testConstraintBasedMaxIndegreeIsChecked(self):
    template = gum.fastBN("smoking?{false|true};lung_cancer?{false|true}")
    for algo in ("usePC", "useFCI", "useMIIC"):
      learner = gum.BNLearner(self.agrumSrcDir("asia3.csv"), template)
      getattr(learner, algo)()
      self.assertEqual(learner.learnDAG().sizeArcs(), 1)
      self.assertFalse(learner.maxIndegreeExceeded())
      learner.setMaxIndegree(0)
      self.assertTrue(learner.errorOnExceededMaxIndegree())  # the default value
      with self.assertRaises(gum.OperationNotAllowed):
        learner.learnDAG()
      with self.assertRaises(gum.OperationNotAllowed):
        learner.learnBN()
      self.assertEqual(learner.learnPDAG().sizeEdges() + learner.learnPDAG().sizeArcs(), 1)

      self.assertIs(learner.setErrorOnExceededMaxIndegree(False), learner)
      with self.assertWarns(UserWarning) as cm:
        self.assertEqual(learner.learnDAG().sizeArcs(), 1)
      self.assertEqual(cm.filename, __file__)  # the warning points at the caller
      self.assertTrue(learner.maxIndegreeExceeded())
      with self.assertWarns(UserWarning) as cm:
        learner.learnBN()
      self.assertEqual(cm.filename, __file__)

    gum.config.push()
    try:
      gum.config["learning", "errorOnExceededMaxIndegree"] = False
      self.assertFalse(gum.BNLearner(self.agrumSrcDir("asia3.csv"), template).errorOnExceededMaxIndegree())
    finally:
      gum.config.pop()

  def testConstraintCompatibleWithAColliderKeepsIt(self):
    # non-regression (#206)
    L, T, E = "lung_cancer?", "tuberculosis?", "tuberculos_or_cancer?"

    def mandatory(learner):
      learner.addMandatoryArc(T, E)

    def forbidden(learner):
      learner.addForbiddenArc(L, T)
      learner.addForbiddenArc(T, L)

    for algo in ("usePC", "useFCI", "useMIIC"):
      for constrain in (lambda learner: None, mandatory, forbidden):
        learner = gum.BNLearner(self.agrumSrcDir("asia3.csv"))
        getattr(learner, algo)()
        constrain(learner)
        pdag = learner.learnPDAG()
        self.assertTrue(pdag.existsArc(learner.idFromName(L), learner.idFromName(E)))
        self.assertTrue(pdag.existsArc(learner.idFromName(T), learner.idFromName(E)))

  def testInvalidAlphaIsRefused(self):
    pc = gum.BNLearner(self.agrumSrcDir("asia.csv"))
    pc.usePC()
    fci = gum.BNLearner(self.agrumSrcDir("asia.csv"))
    fci.useFCI()
    for alpha in (-0.1, 0.0, 1.0, 1.1, float("inf"), float("-inf"), float("nan")):
      with self.assertRaises(gum.OutOfBounds):
        pc.setPCAlpha(alpha)
      with self.assertRaises(gum.OutOfBounds):
        fci.setFCIAlpha(alpha)
    pc.setPCAlpha(0.01)
    fci.setFCIAlpha(0.99)

  def testApproximationParametersBeforeLearning(self):
    learner = gum.BNLearner(self.agrumSrcDir("asia.csv"))
    learner.useGreedyHillClimbing()
    self.assertEqual(learner.epsilon(), 0.0)
    learner.setEpsilon(0.1)
    learner.setMaxIter(5)
    self.assertEqual(learner.epsilon(), 0.1)
    self.assertEqual(learner.maxIter(), 5)
    self.assertTrue(learner.isEnabledMaxIter())
    # the parameters follow the selected algorithm
    learner.useMIIC()
    self.assertEqual(learner.maxIter(), 5)
    # no learning yet: no result to read
    with self.assertRaises(gum.OperationNotAllowed):
      learner.nbrIterations()

  def testApproximationSettersReachEveryScoreBasedAlgorithm(self):
    for algo in [
      "useGreedyHillClimbing",
      "useExtendedGreedyHillClimbing",
      "useGreedyThickThinning",
      "useLocalSearchWithTabuList",
    ]:
      with self.subTest(algo=algo):
        learner = gum.BNLearner(self.agrumSrcDir("asia.csv"))
        learner.setMaxIter(1)
        getattr(learner, algo)()
        learner.learnDAG()
        self.assertEqual(learner.nbrIterations(), 1)
        self.assertEqual(learner.messageApproximationScheme(), "stopped with max iteration=1")

  def testGenericApproximationSettersDoNotChangeEM(self):
    learner = gum.BNLearner(self.agrumSrcDir("asia.csv"))
    learner.useEMWithRateCriterion(1e-3)
    before = (
      learner.EMEpsilon(),
      learner.EMMinEpsilonRate(),
      learner.EMMaxIter(),
      learner.EMMaxTime(),
      learner.EMisEnabledEpsilon(),
      learner.EMisEnabledMinEpsilonRate(),
      learner.EMisEnabledMaxTime(),
    )
    learner.setEpsilon(0)  # valid for the structure learning, refused by EM
    learner.setMaxIter(1)
    learner.setMaxTime(0.5)
    after = (
      learner.EMEpsilon(),
      learner.EMMinEpsilonRate(),
      learner.EMMaxIter(),
      learner.EMMaxTime(),
      learner.EMisEnabledEpsilon(),
      learner.EMisEnabledMinEpsilonRate(),
      learner.EMisEnabledMaxTime(),
    )
    self.assertEqual(before, after)

  def testDefaultParametersComeFromTheConfiguration(self):
    learner = gum.BNLearner(self.agrumSrcDir("asia.csv"))

    gum.config.push()
    try:
      # a value out of the domain of its key is refused by the configuration itself
      with self.assertRaises(ValueError):
        gum.config["learning", "emNoise"] = 2.0
      with self.assertRaises(ValueError):
        gum.config["learning", "priorWeight"] = -1.0
      with self.assertRaises(ValueError):
        gum.config["learning", "tabuListSize"] = 0
      with self.assertRaises(ValueError):
        gum.config["learning", "alpha"] = 1.0

      # ... as an explicit value is refused by the learner
      with self.assertRaises(gum.OutOfBounds):
        learner.useEM(1e-3, noise=2.0)
      with self.assertRaises(gum.OutOfBounds):
        learner.useBDeuPrior(weight=-1.0)
      learner.useEM(1e-3, noise=0.3)
      learner.useBDeuPrior(weight=1)
    finally:
      gum.config.pop()

    learner.useEM(1e-3)
    learner.useBDeuPrior()
    learner.useLocalSearchWithTabuList()

  def testPreferredAlgoComesFromTheConfiguration(self):
    def algo(learner):
      return learner.state()["Algorithm"][0]

    learner = gum.BNLearner(self.agrumSrcDir("asia.csv"))
    self.assertEqual(algo(learner), "MIIC")

    gum.config.push()
    try:
      gum.config["learning", "BNLearnerPreferredAlgo"] = "PC"
      # a learner built before the change of the configuration keeps its algorithm
      self.assertEqual(algo(learner), "MIIC")

      # a learner built after the change takes the new one
      other = gum.BNLearner(self.agrumSrcDir("asia.csv"))
      self.assertEqual(algo(other), "PC")

      # an algorithm selected explicitly wins over the configuration
      other.useMIIC()
      self.assertEqual(algo(other), "MIIC")

      # K2 needs an order: it cannot be the preferred algorithm
      with self.assertRaises(ValueError):
        gum.config["learning", "BNLearnerPreferredAlgo"] = "K2"
    finally:
      gum.config.pop()

    self.assertEqual(algo(gum.BNLearner(self.agrumSrcDir("asia.csv"))), "MIIC")

  def testDefaultParametersAreDocumented(self):
    # the docstring of a method says which key of the configuration gives its default values
    for name, keys in {
      "useEM": ["emNoise"],
      "useEMWithRateCriterion": ["emNoise"],
      "useEMWithDiffCriterion": ["emNoise"],
      "useBDeuPrior": ["priorWeight"],
      "useSmoothingPrior": ["priorWeight"],
      "useDirichletPrior": ["priorWeight"],
      "useLocalSearchWithTabuList": ["tabuListSize", "tabuNbDecrease"],
      "setPCAlpha": ["alpha"],
      "setFCIAlpha": ["alpha"],
    }.items():
      doc = getattr(gum.BNLearner, name).__doc__
      for key in keys:
        self.assertIn(key, doc, f"{name} does not document {key}")

  def testIntTooLargeRaisesOverflowError(self):
    learner = gum.BNLearner(self.agrumSrcDir("asia.csv"))
    for f in (
      lambda: learner.setPossibleEdges({(0, 2**70)}),
      lambda: learner.setTotalOrder([0, 2**70]),
      lambda: learner.setSliceOrder([[0], [2**70]]),
      lambda: learner.mutualInformation(0, 2**70),
    ):
      with self.assertRaises(OverflowError):
        f()
    self.assertEqual(learner.idFromName(learner.nameFromId(1)), 1)  # no Python error left pending

  def testLabelNotInUTF8RaisesUnicodeDecodeError(self):
    # the labels are read from the CSV file by aGrUM, as bytes: in latin-1, "café" is not valid UTF-8
    with tempfile.TemporaryDirectory() as tmp:
      csv_path = os.path.join(tmp, "latin1.csv")
      with open(csv_path, "wb") as f:
        f.write("A,B\ncafé,x\nthé,y\ncafé,y\n".encode("latin-1"))
      bn = gum.BNLearner(csv_path).learnBN()
    self.assertEqual(bn.names(), {"A", "B"})
    with self.assertRaises(UnicodeDecodeError):
      bn.variable("A").labels()
    # no Python error is left pending
    self.assertEqual(bn.variable("B").labels(), ("x", "y"))


class BNLearnerDataFrameTestCase(pyAgrumTestCase):
  def _checkDataFrame(self, df):
    with self.assertLeavesNoTemporaryFile():
      learner = gum.BNLearner(df)
      with self.assertRaises(TypeError):
        gum.BNLearner(df, 3.5)  # the temporary file is removed when the constructor raises too
    # the database was read by the constructor: the learner works without the file
    self.assertEqual(learner.learnBN().size(), 8)
    self.assertEqual(learner.state()["Filename"][0], "<DataFrame>")

  def testPandasDataFrameLeavesNoTemporaryFile(self):
    self._checkDataFrame(pd.read_csv(self.agrumSrcDir("asia.csv")))

  @unittest.skipUnless(importlib.util.find_spec("polars"), "polars is not installed")
  def testPolarsDataFrameLeavesNoTemporaryFile(self):
    import polars

    self._checkDataFrame(polars.read_csv(self.agrumSrcDir("asia.csv")))

  def _marginals(self, source, *args):
    # the BN without arc: variables, labels and frequencies of the columns
    learner = gum.BNLearner(source, *args)
    dag = gum.DAG()
    dag.addNodes(len(learner.names()))
    bn = learner.learnParameters(dag)
    return learner, [(str(bn.variable(i)), bn.cpt(i).tolist()) for i in sorted(bn.nodes())]

  def _checkSameAsCSV(self, df, *args):
    with tempfile.TemporaryDirectory() as tmp:
      filename = os.path.join(tmp, "data.csv")
      if hasattr(df, "to_csv"):
        df.to_csv(filename, na_rep="?", index=False)
      else:
        df.write_csv(filename, null_value="?")
      expected, expectedMarginals = self._marginals(filename, *args)
    learner, marginals = self._marginals(df, *args)
    self.assertEqual(learner.names(), expected.names())
    self.assertEqual(learner.nbRows(), expected.nbRows())
    self.assertEqual(learner.hasMissingValues(), expected.hasMissingValues())
    self.assertEqual(marginals, expectedMarginals)

  def testNoFileWrittenForPandas(self):
    df = pd.read_csv(self.agrumSrcDir("asia.csv"))
    with unittest.mock.patch("tempfile.NamedTemporaryFile", side_effect=AssertionError("a file is created")):
      gum.BNLearner(df)

  def testSameAsCSVFile(self):
    df = pd.read_csv(self.agrumSrcDir("asia.csv"))
    self._checkSameAsCSV(df)
    self._checkSameAsCSV(df, ["?"], False)
    self._checkSameAsCSV(df[::-1])  # an index which is not 0, 1, 2...
    self._checkSameAsCSV(df, gum.BNLearner(df).learnBN())

  def testColumnsOfRealNumbers(self):
    def learn(values):
      df = pd.DataFrame({"x": values * 4, "y": ["a", "b"] * (2 * len(values))})
      self._checkSameAsCSV(df)
      learner = gum.BNLearner(df)
      dag = gum.DAG()
      dag.addNodes(2)
      return learner.learnParameters(dag).variable("x")

    x = learn([0.5, 1.0, 2.5])
    self.assertEqual(x.varType(), gum.VarType_NUMERICAL)
    self.assertEqual(x.labels(), ("0.5", "1", "2.5"))
    missing = gum.BNLearner(pd.DataFrame({"x": [1.0, 2.0, None] * 4, "y": ["a", "b"] * 6}))
    self.assertEqual(missing.domainSize("x"), 2)
    self.assertTrue(missing.hasMissingValues())
    self.assertEqual(learn([-0.0, 0.0, 2.5]).domainSize(), 2)
    self.assertEqual(learn([i + 0.5 for i in range(25)]).domainSize(), 25)
    with self.assertRaisesRegex(gum.GumTypeError, r"continuous variables \(x\)"):
      learn([i + 0.5 for i in range(26)])

    gum.config.push()
    try:
      gum.config["learning", "discretizationThreshold"] = 30
      self.assertEqual(learn([i + 0.5 for i in range(26)]).domainSize(), 26)
    finally:
      gum.config.pop()

  def testNumbersToDiscretize(self):
    from pyagrum.lib import _dataframe

    def bn(empirical=False, ticks=(-10, -1, 0, 0.1, 1, 10)):
      res = gum.BayesNet()
      res.add(gum.DiscretizedVariable("x", "", list(ticks), empirical))
      return res

    def isRead(df, asNumbers, model):
      self.assertEqual(_dataframe._encode(df, model)[1][0] == [], asNumbers)
      self._checkSameAsCSV(df, model)

    rng = np.random.default_rng(20261227)
    values = np.concatenate([rng.normal(0, 2, 2000).clip(-10, 10), [-10, -1, 0, 0.1, 1, 10, 0.1 + 1e-12, 1 - 1e-12]])
    for name, column in {
      "float64": values,
      "float32": values.astype("float32"),
      "object": pd.Series(values, dtype=object),
      "int": rng.permutation(np.arange(-10, 11)),
      "mixed": pd.Series([1, 2.5, -3], dtype=object),
    }.items():
      for empirical in (False, True):
        with self.subTest(column=name, empirical=empirical):
          isRead(pd.DataFrame({"x": column}), True, bn(empirical))
    # outside the domain: the first or the last interval of an empirical variable, refused by the others
    outside = pd.DataFrame({"x": values * 5})
    isRead(outside, True, bn(True))
    with self.assertRaises(gum.UnknownLabelInDatabase):
      gum.BNLearner(outside, bn())
    # repeated values, texts, booleans and large integers are not read as numbers
    isRead(pd.DataFrame({"x": [1, 2.5, -3] * 5}), False, bn())
    isRead(pd.DataFrame({"x": ["1", "2.5", "-3"]}), False, bn())
    isRead(pd.DataFrame({"x": [2**60, 2**61, 5]}), False, bn(ticks=(0, 10, 1e30)))
    self.assertIsNone(_dataframe._pandasNumbers(pd.Series([True, False])))

    # missing values
    for column in ([0.5, float("nan"), 5.0], pd.Series([0.5, None, 5.0], dtype=object), pd.array([0.5, None, 5.0])):
      learner = gum.BNLearner(pd.DataFrame({"x": column}), bn())
      self.assertEqual((learner.nbRows(), learner.hasMissingValues()), (3, True))
    learner = gum.BNLearner(pd.DataFrame({"x": [0.5, -999.0, 5.0]}), bn(), ["-999.0"])
    self.assertTrue(learner.hasMissingValues())

    # the learnt variable is the one of the model, and the other columns are read as before
    model = bn()
    model.add(gum.LabelizedVariable("y", "", ["a", "b"]))
    df = pd.DataFrame({"y": ["a", "b"] * 1004, "x": values})
    self._checkSameAsCSV(df, model)
    learnt = gum.BNLearner(df, model).learnBN().variable("x")
    self.assertEqual(learnt.varType(), gum.VarType_DISCRETIZED)
    self.assertEqual(learnt, model.variable("x"))

  def testLargeNumbersToDiscretize(self):
    def probabilities(df, ticks):
      model = gum.BayesNet()
      model.add(gum.DiscretizedVariable("x", "", ticks))
      self._checkSameAsCSV(df, model)
      learner = gum.BNLearner(df, model)
      learner.useNoPrior()
      learnt = learner.learnParameters(model.dag()).cpt("x").tolist()
      # the learner and the variable agree on the interval of each number
      indexes = [model.variable("x").index(str(x)) for x in df["x"].tolist()]
      self.assertEqual(learnt, [indexes.count(i) / len(indexes) for i in range(len(ticks) - 1)])
      return learnt

    # dates in seconds: more digits than a float has
    base = 1700000000.0
    df = pd.DataFrame({"x": [base + 150, base + 190, base + 210, base + 390]})
    self.assertEqual(probabilities(df, [base, base + 200, base + 400, base + 600]), [0.5, 0.5, 0.0])
    df = pd.DataFrame({"x": [base, base + 5, base + 15, base + 40]})
    self.assertEqual(probabilities(df, [base, base + 10, base + 20, base + 40]), [0.5, 0.25, 0.25])
    self.assertEqual(probabilities(pd.DataFrame({"x": [0.09999999999, 0.1]}), [0, 0.1, 1]), [0.5, 0.5])

  def testFloat32ToDiscretize(self):
    model = gum.BayesNet()
    model.add(gum.DiscretizedVariable("x", "", [0, 0.7, 1]))
    for dtype in ("float32", "float16"):
      df = pd.DataFrame({"x": np.array([0.7, 0.1, 0.9], dtype=dtype)})
      with self.subTest(dtype=dtype):
        self._checkSameAsCSV(df, model)
        learner = gum.BNLearner(df, model)
        learner.useNoPrior()
        np.testing.assert_allclose(learner.learnParameters(model.dag()).cpt("x").tolist(), [1 / 3, 2 / 3])

  def testIntegersWithMissingValues(self):
    # pandas stores [1, 2, None, 3] as real numbers
    df = pd.DataFrame({"x": [1, 2, None, 3, 1]})
    with tempfile.TemporaryDirectory() as directory:
      name = os.path.join(directory, "x.csv")
      df.to_csv(name, index=False, na_rep="?")
      for variable in (gum.RangeVariable("x", "", 1, 3), gum.IntegerVariable("x", "", [1, 2, 3])):
        model = gum.BayesNet()
        model.add(variable)
        for source in (df, name):
          with self.subTest(variable=str(variable), csv=source is name):
            learner = gum.BNLearner(source, model)
            self.assertEqual(learner.nbRows(), 5)
            self.assertTrue(learner.hasMissingValues())
            self.assertEqual(learner.domainSize("x"), 3)
        with self.assertRaises(gum.GumException):
          gum.BNLearner(pd.DataFrame({"x": [1, 1.5, 2]}), model)

  def testDecimalCommaLocale(self):
    model = gum.BayesNet()
    model.add(gum.NumericalDiscreteVariable("x", "", [0.5, 1.5, 2.5]))
    df = pd.DataFrame({"x": [0.5, 1.5, 2.5, 1.5]})
    previous = locale.setlocale(locale.LC_ALL)
    try:
      try:
        locale.setlocale(locale.LC_ALL, "fr_FR.UTF-8")
      except locale.Error:
        self.skipTest("fr_FR.UTF-8 is not installed")
      with tempfile.TemporaryDirectory() as directory:
        name = os.path.join(directory, "x.csv")
        df.to_csv(name, index=False)
        for source in (name, df):
          self.assertEqual(str(gum.BNLearner(source).learnBN().variable("x")), "x:NumericalDiscrete({0.5|1.5|2.5})")
          learner = gum.BNLearner(source, model)
          learner.useNoPrior()
          self.assertEqual(learner.learnParameters(model.dag()).cpt("x").tolist(), [0.25, 0.5, 0.25])
    finally:
      locale.setlocale(locale.LC_ALL, previous)

  @unittest.skipUnless(importlib.util.find_spec("polars"), "polars is not installed")
  def testPolarsNumbersToDiscretize(self):
    import polars

    from pyagrum.lib import _dataframe

    model = gum.BayesNet()
    model.add(gum.DiscretizedVariable("x", "", [-10, -1, 0, 1, 10]))
    values = np.random.default_rng(1).normal(0, 2, 500).clip(-10, 10)
    for column in (polars.Series(values), polars.Series(values, dtype=polars.Float32), polars.Series([1, 2, -3])):
      df = polars.DataFrame({"x": column})
      self.assertEqual(_dataframe._encode(df, model)[1], [[]])
      self._checkSameAsCSV(df, model)
    learner = gum.BNLearner(polars.DataFrame({"x": [0.5, None, 5.0]}), model)
    self.assertEqual((learner.nbRows(), learner.hasMissingValues()), (3, True))
    with self.assertRaises(gum.GumException):  # not a missing value for polars
      gum.BNLearner(polars.DataFrame({"x": [0.5, float("nan")]}), model)

  def testTypesOfColumns(self):
    n = 12
    df = pd.DataFrame(
      {
        "int": [3, 1, 2] * 4,
        "int8": np.array([3, 1, 2] * 4, dtype="int8"),
        "gaps": [30, -1, 2] * 4,
        "bool": [True, False, False] * 4,
        "str": ["b", "a", "é"] * 4,
        "empty": ["b", "", "c"] * 4,
        "category": pd.Categorical(["b", "a", "c"] * 4, categories=["unused", "c", "b", "a"]),
        "ordered": pd.Categorical([2, 1, 2] * 4, categories=[2, 1], ordered=True),
        "interval": pd.cut([0.5, 1.5, 2.5] * 4, [0, 1, 2, 3]),
        "date": pd.to_datetime(["2020-01-01", "2020-01-02", "2020-01-03"] * 4),
        "time": pd.to_datetime(["2020-01-01 10:00", "2020-01-02 00:00", "2020-01-03 00:00"] * 4),
        "Int64": pd.array([1, 2, 3] * 4, dtype="Int64"),
        "objects": pd.Series([1, 2, 3] * 4, dtype=object),
        "mixed": pd.Series([1, 1.0, True, "1", "a", 0, False, 2, 2.5, "b", "a", 1], dtype=object),
        "zeros": pd.Series(["1", "01", "a"] * 4),
      }
    )
    self.assertEqual(len(df), n)
    # column by column: a date column is written according to the content of its block
    for name in df.columns:
      with self.subTest(column=name):
        self._checkSameAsCSV(df[[name]])
        self._checkSameAsCSV(df[[name]], ["?"], False)
    floats = pd.DataFrame(
      {
        "f64": [0.1, 1.0, 1e-20, 1e16, 123456789.125, -2.5e300],
        "f32": np.array([0.1, 1, 3, 1e-20, 1e16, 7], dtype="float32"),
        "f16": np.array([0.1, 1, 3, 4, 5, 6], dtype="float16"),
        "object": pd.Series([0.1, 1.0, 1e-20, 1e16, 5.0, 6.0], dtype=object),
        "Float64": pd.array([0.1, 1.0, 1e-20, 1e16, 5.0, 6.0], dtype="Float64"),
      }
    )
    for name in floats.columns:
      self._checkSameAsCSV(floats[[name]], ["?"], False)

  def testCodesStayLabels(self):
    for codes in (["01", "02", "03"], ["01", "1", "2"], ["007", "1"], ["-0", "1"]):
      df = pd.DataFrame({"x": codes * 4, "y": (["a", "b"] * 6)[: len(codes) * 4]})
      with self.subTest(codes=codes):
        self._checkSameAsCSV(df)
        bn = gum.BNLearner(df).learnParameters(gum.fastBN("x->y").dag())
        self.assertEqual(bn.variable("x").varType(), gum.VarType_LABELIZED)
        # labels that are all numbers are in increasing order
        self.assertEqual(bn.variable("x").labels(), tuple(sorted(codes, key=int)))

  def testDiscretizedColumns(self):
    df = pd.DataFrame({"x": [0.1, 1.0, 2.5, 0.7], "y": ["a", "b", "a", "a"], "other": [1.5, 2.5, 3.5, None]})
    bn = gum.fastBN("x[0,1,3]->y{a|b}")
    self._checkSameAsCSVWithBN(df, bn)
    with self.assertRaises(gum.UnknownLabelInDatabase):
      gum.BNLearner(df, gum.fastBN("y{a|c}"))
    with self.assertRaises(gum.MissingVariableInDatabase):
      gum.BNLearner(df, gum.fastBN("absent{a|c}"))

  def testColumnsNotInTheBN(self):
    from pyagrum.lib import _dataframe

    class NoText:
      def __str__(self):
        raise ValueError("this column must not be read")

    bn = gum.fastBN("x[0,1,3]->y{a|b}")
    df = pd.DataFrame({"other": [1.5, 2.5, 3.5, None], "y": ["a", "b", "a", "a"], "x": [0.1, 1.0, 2.5, 0.7]})
    self._checkSameAsCSVWithBN(df, bn)
    self.assertEqual(_dataframe._encode(df, bn)[0], ["y", "x"])
    self.assertEqual(_dataframe._encode(df)[0], ["other", "y", "x"])
    learner = gum.BNLearner(df, bn)
    self.assertEqual(learner.names(), ("x", "y"))
    self.assertEqual(learner.nbRows(), 4)
    self.assertFalse(learner.hasMissingValues())

    # the same name twice: an error only for a variable of the BN
    df.columns = ["y", "y", "x"]
    with self.assertRaises(gum.DuplicateElement):
      gum.BNLearner(df, bn)
    self.assertEqual(gum.BNLearner(df, gum.fastBN("x[0,1,3]")).nbRows(), 4)

    df.columns = ["other", "y", "x"]
    df["other"] = [NoText()] * 4
    self.assertEqual(gum.BNLearner(df, bn).nbRows(), 4)

  def _checkSameAsCSVWithBN(self, df, bn):
    with tempfile.TemporaryDirectory() as tmp:
      filename = os.path.join(tmp, "data.csv")
      df.to_csv(filename, na_rep="?", index=False)
      expected = gum.BNLearner(filename, bn).learnParameters(bn.dag())
    self.assertEqual(gum.BNLearner(df, bn).learnParameters(bn.dag()), expected)

  def testTextsThatAreNotNumbers(self):
    bn = gum.fastBN("x[0,1,2,3]->y{a|b}")
    for text, isNumber in [("2.5", True), ("1e-40", True), ("2,5", False), ("2-3", False), ("2.5kg", False)]:
      with self.subTest(text=text):
        df = pd.DataFrame({"x": ["0.5", "1.5", "2.5", text], "y": ["a", "b"] * 2})
        if isNumber:
          self._checkSameAsCSVWithBN(df, bn)
          continue
        with tempfile.TemporaryDirectory() as tmp:
          filename = os.path.join(tmp, "data.csv")
          df.to_csv(filename, index=False)
          for data in (filename, df):
            with self.assertRaises(gum.GumTypeError):
              gum.BNLearner(data, bn)

  def testMissingSymbolsOutOfBounds(self):
    huge = "99999999999999999999999"
    for var, values, symbols in [
      ("x[0,1,2,3]", ["0.5", "1.5", "2.5"], ["1e300", "-1e300", "?"]),
      ("x{1|3|7}", ["1", "3", "7"], ["4294967297", huge, "?"]),
      ("x[1,3]", ["1", "2", "3"], [huge, "-" + huge, "?"]),
      (None, [f"{i}.5" for i in range(59)], ["1e300", "-1e300", "1e-60", "?"]),
    ]:
      for symbol in symbols:
        with self.subTest(var=var, symbol=symbol):
          column = values + [symbol]
          df = pd.DataFrame({"x": column, "y": ["a", "b"] * (len(column) // 2)})
          args = [] if var is None else [gum.fastBN(var + "->y{a|b}")]
          learner = gum.BNLearner(df, *args, [symbol])
          self.assertTrue(learner.hasMissingValues())
          self.assertEqual(learner.nbRows(), len(column))

  def testMissingValues(self):
    df = pd.DataFrame(
      {
        "none": ["a", None, "b", "a"],
        "nan": [1, float("nan"), 2, 1],
        "symbol": ["?", "u", "v", "u"],
        "category": pd.Categorical(["a", None, "b", "a"]),
        "Int64": pd.array([1, None, 2, 1], dtype="Int64"),
        "mixed": pd.Series([1, None, "b", 1.0], dtype=object),
      }
    )
    for name, states in (("none", 2), ("symbol", 2), ("category", 2), ("Int64", 2), ("mixed", 3)):
      with self.subTest(column=name):
        learner = gum.BNLearner(df[[name]])
        self.assertTrue(learner.hasMissingValues())
        self.assertEqual(learner.nbRows(), 4)
        self.assertEqual(learner.domainSize(0), states)
    self.assertTrue(gum.BNLearner(df[["nan"]]).hasMissingValues())
    # None is a missing value whatever the missing symbols, "?" is one only if asked
    learner = gum.BNLearner(df[["none", "symbol"]], ["N/A"])
    self.assertEqual((learner.domainSize("none"), learner.domainSize("symbol")), (2, 3))
    self.assertTrue(learner.hasMissingValues())
    self.assertFalse(gum.BNLearner(df[["symbol"]], ["N/A"]).hasMissingValues())

  def testLabelsKeptAsGiven(self):
    # these characters have a meaning in a CSV file (comment, spaces trimmed, quote, separator)
    values = ["#a", " a", "a", 'x"y', "u,v"]
    for column in (values, pd.Categorical(values)):
      learner, marginals = self._marginals(pd.DataFrame({"x": column}))
      self.assertEqual(learner.nbRows(), len(values))
      self.assertEqual(learner.domainSize("x"), len(values))
      self.assertEqual(marginals[0][1], [1 / 5] * 5)
    # labels with spaces are not numbers
    learner, marginals = self._marginals(pd.DataFrame({"x": [" 1", "1", " ", "2"]}))
    self.assertEqual(marginals[0][1], [1 / 4] * 4)
    bn = gum.BayesNet()
    bn.add(gum.LabelizedVariable("x", "", values))
    self.assertEqual(gum.BNLearner(pd.DataFrame({"x": values}), bn).nbRows(), len(values))

  def testUnknownDataFrameReadThroughCSV(self):
    df = pd.read_csv(self.agrumSrcDir("asia.csv"))

    class OtherDataFrame:
      def to_csv(self, *args, **kwargs):
        return df.to_csv(*args, **kwargs)

    self._checkDataFrame(OtherDataFrame())
    self.assertEqual(self._marginals(OtherDataFrame())[1], self._marginals(df)[1])
    for wrong in (3, None, [1, 2], {"a": [1]}):
      with self.assertRaises(TypeError):
        gum.BNLearner(wrong)

  @unittest.skipUnless(importlib.util.find_spec("polars"), "polars is not installed")
  def testPolarsSameAsCSVFile(self):
    import polars

    self._checkSameAsCSV(polars.read_csv(self.agrumSrcDir("asia.csv")))
    df = polars.DataFrame(
      {
        "int": [3, 1, 2, 3],
        "bool": [True, False, False, True],
        "str": ["b", "a", "é", "a"],
        "float": [0.5, 1.0, 1e-20, 0.5],
        "category": polars.Series(["b", "a", "c", "a"], dtype=polars.Categorical),
        "date": polars.Series(["2020-01-01", "2020-01-02", "2020-01-01", "2020-01-03"]).str.to_date(),
      }
    )
    for name in df.columns:
      with self.subTest(column=name):
        self._checkSameAsCSV(df.select(name), ["?"], False)
    learner = gum.BNLearner(polars.DataFrame({"x": ["#a", " a", "a", 'x"y', None]}))
    self.assertEqual((learner.nbRows(), learner.domainSize("x")), (5, 4))
    self.assertTrue(learner.hasMissingValues())

  def testStateGivesTheFilename(self):
    filename = self.agrumSrcDir("asia.csv")
    self.assertEqual(gum.BNLearner(filename).state()["Filename"][0], filename)


# learns in the main process, then in 2 forked processes
FORK_SCRIPT = """
import multiprocessing, sys
import pyagrum as gum

def learn(_):
  learner = gum.BNLearner(sys.argv[1])
  learner.setNumberOfThreads(4)
  learner.useGreedyHillClimbing()
  return learner.learnBN().sizeArcs()

if __name__ == "__main__":
  expected = learn(0)
  with multiprocessing.get_context("fork").Pool(2) as pool:
    assert pool.map(learn, range(4)) == [expected] * 4
"""


class BNLearnerForkTestCase(pyAgrumTestCase):
  @unittest.skipUnless(hasattr(os, "fork"), "no fork() on this platform")
  def testLearningInForkedProcesses(self):
    with tempfile.TemporaryDirectory() as folder:
      csv = os.path.join(folder, "sample.csv")
      gum.generateSample(gum.fastBN("A->B->C->D;A->E->F", 3), 20000, csv, show_progress=False)
      # a child process blocked by the threads of its parent: TimeoutExpired. Python also warns
      # (DeprecationWarning) when a process which has several threads is forked
      run = subprocess.run(
        [sys.executable, "-W", "error::DeprecationWarning", "-c", FORK_SCRIPT, csv],
        env={**os.environ, "PYTHONPATH": os.pathsep.join(filter(None, sys.path))},
        capture_output=True,
        text=True,
        timeout=60,
      )
    self.assertEqual(run.returncode, 0, run.stderr)


class BNLearnerDocumentationTestCase(pyAgrumTestCase):
  def testEveryPublicMethodIsDocumented(self):
    undocumented = sorted(
      name
      for name, member in inspect.getmembers(gum.BNLearner)
      if not name.startswith("_") and callable(member) and not (member.__doc__ or "").strip()
    )
    self.assertEqual(undocumented, [])


ts = unittest.TestSuite()
addTests(ts, BNLearnerCSVTestCase)
addTests(ts, BNLearnerDataFrameTestCase)
addTests(ts, BNLearnerDocumentationTestCase)
addTests(ts, BNLearnerForkTestCase)
