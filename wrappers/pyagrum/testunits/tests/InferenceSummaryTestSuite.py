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

import pyagrum as gum
import pyagrum.ktbn as ktbn

from .pyAgrumTestSuite import addTests, pyAgrumTestCase


class InferenceSummaryTestCase(pyAgrumTestCase):
  """str of an inference engine is its summary; repr adds its name and its address."""

  def _checkReprStr(self, ie, name, summary):
    self.assertEqual(ie.engineName(), name)
    self.assertEqual(str(ie), summary)
    self.assertTrue(repr(ie).startswith(f"(pyagrum.{name}@"))
    self.assertTrue(repr(ie).endswith(f") {summary}"))

  def testBayesNetEngines(self):
    bn = gum.fastBN("A->B->C")
    exact = ", targets: 3, joint targets: 0, state: outdated structure}"
    approx = ", targets: 3, state: outdated structure}"
    for engine, summary in [
      (gum.LazyPropagation, exact),
      (gum.ShaferShenoyInference, exact),
      (gum.VariableElimination, exact),
      (gum.LoopyBeliefPropagation, approx),
      (gum.GibbsSampling, approx),
      (gum.ImportanceSampling, approx),
      (gum.WeightedSampling, approx),
      (gum.MonteCarloSampling, approx),
      (gum.LoopyGibbsSampling, approx),
      (gum.LoopyImportanceSampling, approx),
      (gum.LoopyWeightedSampling, approx),
      (gum.LoopyMonteCarloSampling, approx),
    ]:
      name = engine.__name__
      self._checkReprStr(engine(bn), name, f"{name}{{nodes: 3, evidence: 0{summary}")

    ie = gum.LazyPropagation(bn)
    ie.setTargets({"A"})
    ie.setEvidence({"B": 1})
    ie.makeInference()
    self.assertEqual(str(ie), "LazyPropagation{nodes: 3, evidence: 1, targets: 1, joint targets: 0, state: done}")

  def testMarkovRandomFieldEngine(self):
    mrf = gum.fastMRF("A--B;B--C")
    ie = gum.ShaferShenoyMRFInference(mrf)
    self._checkReprStr(
      ie,
      "ShaferShenoyMRFInference",
      "ShaferShenoyMRFInference{nodes: 3, evidence: 0, targets: 3, joint targets: 0, state: outdated structure}",
    )

  def testInfluenceDiagramEngine(self):
    diag = gum.fastID("X->*D->$U<-X")
    ie = gum.ShaferShenoyLIMIDInference(diag)
    self._checkReprStr(
      ie, "ShaferShenoyLIMIDInference", "ShaferShenoyLIMIDInference{nodes: 3, evidence: 0, state: outdated structure}"
    )
    ie.setEvidence({"X": 0})
    ie.makeInference()
    self.assertEqual(str(ie), "ShaferShenoyLIMIDInference{nodes: 3, evidence: 1, state: done}")

  def testKTBNEngine(self):
    m = ktbn.KTBN(2)
    m.addTemporal("X", 2)
    m.addArc("X", 0, "X", 1)
    m.generateCPTs()
    ie = ktbn.KTBNInference(m)
    summary = "KTBNInference{k: 2, interface: 1, observations: 0, interventions: 0, targets: 1, state: not computed}"
    self._checkReprStr(ie, "KTBNInference", summary)

    ie.addObservation("X", 0, 1)
    ie.addIntervention("X", 2, 0)
    ie.makeInference(4)
    summary = "KTBNInference{k: 2, interface: 1, observations: 1, interventions: 1, targets: 1, state: done}"
    self._checkReprStr(ie, "KTBNInference", summary)

  def testCredalEngines(self):
    bn = gum.fastBN("A->B")
    bn.cpt("A").fillWith([0.25, 0.75])
    bn.cpt("B").fillWith([0.5, 0.5, 0.5, 0.5])
    cn = gum.CredalNet(bn, gum.BayesNet(bn))

    for engine in [gum.CNMonteCarloSampling, gum.CNLoopyPropagation]:
      name = engine.__name__
      ie = engine(cn)
      self._checkReprStr(ie, name, f"{name}{{nodes: 2, evidence: 0, queries: 0, results: out of date}}")
      with self.assertRaises(gum.OperationNotAllowed):
        ie.posteriorsToString()

      ie.makeInference()
      self.assertEqual(str(ie), f"{name}{{nodes: 2, evidence: 0, queries: 0, results: up to date}}")
      self.assertEqual(
        ie.posteriorsToString(),
        "P(A=0|e) = [0.25, 0.25]\nP(A=1|e) = [0.75, 0.75]\nP(B=0|e) = [0.5, 0.5]\nP(B=1|e) = [0.5, 0.5]\n",
      )

  def testCredalNet(self):
    bmin = gum.fastBN("A->B")
    bmin.cpt("A").fillWith([0.2, 0.6])
    bmin.cpt("B").fillWith([0.5, 0.5, 0.1, 0.9])
    bmax = gum.BayesNet(bmin)
    bmax.cpt("A").fillWith([0.4, 0.8])
    cn = gum.CredalNet(bmin, bmax)

    self.assertEqual(str(cn), "CredalNet{nodes: 2, arcs: 1, domainSize: 4, vertices: 4 (max 2 per row)}")
    self.assertTrue(repr(cn).endswith(") " + str(cn)))
    self.assertIn("<A:1> : [[0.1 , 0.9]]", cn.verticesToString())


ts = unittest.TestSuite()
addTests(ts, InferenceSummaryTestCase)
