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
from scipy.stats import logistic, norm
from sklearn.dummy import DummyRegressor

import pyagrum
import pyagrum.causal_model as gum
import pyagrum.causalEffectEstimation as gcee
from pyagrum.causalEffectEstimation._backdoorEstimators import PStratification
from pyagrum.causalEffectEstimation._causalBNEstimator import CausalBNEstimator
from pyagrum.causalEffectEstimation._learners import learnerFromString

from .pyAgrumTestSuite import addTests, pyAgrumTestCase


def _getDiscretizedVariable(name, tick_start, tick_end, num_intervals):
  variable = gum.DiscretizedVariable(name, name)
  ticks = np.linspace(tick_start, tick_end, num_intervals + 1)
  for i in ticks:
    variable.addTick(i)
  variable.setEmpirical(True)
  return variable


_n = int(1e6)
_delta = 1e-1


class TestCausalEffectEstimation(pyAgrumTestCase):
  # Adjustment + Estimation testing

  def test_trivial_case(self):
    T = np.random.binomial(1, 0.5, _n)
    Y = np.random.normal(2 * T, 1, _n)
    df = pd.DataFrame({"T": T, "Y": Y})

    bn = gum.BayesNet()
    bn.beginTopologyTransformation()
    bn.add(_getDiscretizedVariable("Y", -4, 6, 20))
    bn.add(gum.IntegerVariable("T", "T", [0, 1]))
    bn.addArc("T", "Y")
    bn.cpt("T").fillWith([0.5, 0.5])
    bn.cpt("Y").fillFromDistribution(norm, loc="2*T", scale=1)
    bn.endTopologyTransformation()
    cslbn = gum.CausalModel(bn)

    cee = gcee.CausalEffectEstimation(df, cslbn)

    adjustment = cee.identifyAdjustmentSet("T", "Y", verbose=False)
    self.assertEqual(adjustment, cee._RCT)

    cee.fitCausalBNEstimator()
    CBN_estimation = cee.estimateCausalEffect()
    self.assertAlmostEqual(CBN_estimation, 2.0, delta=_delta)

    cee.fitDM()
    DM_estimation = cee.estimateCausalEffect()
    self.assertAlmostEqual(DM_estimation, 2.0, delta=_delta)

    self.assertRaises(gcee.RCTError, cee.fitSLearner)
    self.assertRaises(gcee.RCTError, cee.fitTLearner)
    self.assertRaises(gcee.RCTError, cee.fitXLearner)
    self.assertRaises(gcee.RCTError, cee.fitPStratification)
    self.assertRaises(gcee.RCTError, cee.fitIPW)

    self.assertRaises(gcee.RCTError, cee.fitSimplePlugIn)
    self.assertRaises(gcee.RCTError, cee.fitGeneralizedPlugIn)

    self.assertRaises(gcee.RCTError, cee.fitWald)
    self.assertRaises(gcee.RCTError, cee.fitWaldIPW)
    self.assertRaises(gcee.RCTError, cee.fitNormalizedWaldIPW)
    self.assertRaises(gcee.RCTError, cee.fitTSLS)

  def test_RCT_case(self):
    X = np.random.normal(1, 1, _n)
    T = np.random.binomial(1, 0.3, _n)
    Y = np.random.normal(X + 2 * T, 1, _n)
    df = pd.DataFrame({"X": X, "T": T, "Y": Y})

    bn = gum.BayesNet()
    bn.beginTopologyTransformation()
    bn.add(_getDiscretizedVariable("X", -4, 6, 20))
    bn.add(_getDiscretizedVariable("Y", -4, 6, 20))
    bn.add(gum.IntegerVariable("T", "T", [0, 1]))
    bn.addArc("X", "Y")
    bn.addArc("T", "Y")
    bn.cpt("X").fillFromDistribution(norm, loc=1, scale=1)
    bn.cpt("T").fillWith([0.7, 0.3])
    bn.cpt("Y").fillFromDistribution(norm, loc="X + 2*T", scale=1)
    bn.endTopologyTransformation()
    cslbn = gum.CausalModel(bn)

    cee = gcee.CausalEffectEstimation(df, cslbn)

    adjustment = cee.identifyAdjustmentSet("T", "Y", verbose=False)
    self.assertEqual(adjustment, cee._RCT)

    cee.fitCausalBNEstimator()
    CBN_estimation = cee.estimateCausalEffect()
    self.assertAlmostEqual(CBN_estimation, 2.0, delta=_delta)

    cee.fitDM()
    DM_estimation = cee.estimateCausalEffect()
    self.assertAlmostEqual(DM_estimation, 2.0, delta=_delta)

    cee.fitSLearner()
    SL_estimation = cee.estimateCausalEffect()
    self.assertAlmostEqual(SL_estimation, 2.0, delta=_delta)

    cee.fitTLearner()
    TL_estimation = cee.estimateCausalEffect()
    self.assertAlmostEqual(TL_estimation, 2.0, delta=_delta)

    cee.fitXLearner()
    XL_estimation = cee.estimateCausalEffect()
    self.assertAlmostEqual(XL_estimation, 2.0, delta=_delta)

    cee.fitPStratification()
    PS_estimation = cee.estimateCausalEffect()
    self.assertAlmostEqual(PS_estimation, 2.0, delta=_delta)

    cee.fitIPW()
    IPW_estimation = cee.estimateCausalEffect()
    self.assertAlmostEqual(IPW_estimation, 2.0, delta=_delta)

    self.assertRaises(gcee.RCTError, cee.fitSimplePlugIn)
    self.assertRaises(gcee.RCTError, cee.fitGeneralizedPlugIn)

    self.assertRaises(gcee.RCTError, cee.fitWald)
    self.assertRaises(gcee.RCTError, cee.fitWaldIPW)
    self.assertRaises(gcee.RCTError, cee.fitNormalizedWaldIPW)
    self.assertRaises(gcee.RCTError, cee.fitTSLS)

  def test_backdoor_case(self):
    X = np.random.normal(1, 1, _n)
    T = np.random.binomial(1, np.power(1 + np.exp(-X), -1))
    Y = np.random.normal(X + 2 * T, 1, _n)
    df = pd.DataFrame({"X": X, "T": T, "Y": Y}, index=np.arange(0, _n))

    bn = gum.BayesNet()
    bn.beginTopologyTransformation()
    bn.add(_getDiscretizedVariable("X", -4, 6, 20))
    bn.add(_getDiscretizedVariable("Y", -4, 6, 20))
    bn.add(gum.IntegerVariable("T", "T", [0, 1]))
    bn.addArc("X", "T")
    bn.addArc("X", "Y")
    bn.addArc("T", "Y")
    bn.cpt("X").fillFromDistribution(norm, loc=1, scale=1)
    bn.cpt("T").fillFromDistribution(logistic, loc="X", scale=1)
    bn.cpt("Y").fillFromDistribution(norm, loc="X + 2*T", scale=1)
    bn.endTopologyTransformation()
    cslbn = gum.CausalModel(bn)

    cee = gcee.CausalEffectEstimation(df, cslbn)

    adjustment = cee.identifyAdjustmentSet("T", "Y", verbose=False)
    self.assertEqual(adjustment, cee._BACKDOOR)

    cee.fitCausalBNEstimator()
    CBN_estimation = cee.estimateCausalEffect()
    self.assertAlmostEqual(CBN_estimation, 2.0, delta=_delta)

    cee.fitSLearner()
    SL_estimation = cee.estimateCausalEffect()
    self.assertAlmostEqual(SL_estimation, 2.0, delta=_delta)

    cee.fitTLearner()
    TL_estimation = cee.estimateCausalEffect()
    self.assertAlmostEqual(TL_estimation, 2.0, delta=_delta)

    cee.fitXLearner()
    XL_estimation = cee.estimateCausalEffect()
    self.assertAlmostEqual(XL_estimation, 2.0, delta=_delta)

    cee.fitPStratification()
    PS_estimation = cee.estimateCausalEffect()
    self.assertAlmostEqual(PS_estimation, 2.0, delta=_delta)

    cee.fitIPW()
    IPW_estimation = cee.estimateCausalEffect()
    self.assertAlmostEqual(IPW_estimation, 2.0, delta=_delta)

    self.assertRaises(gcee.BackdoorError, cee.fitDM)

    self.assertRaises(gcee.BackdoorError, cee.fitSimplePlugIn)
    self.assertRaises(gcee.BackdoorError, cee.fitGeneralizedPlugIn)

    self.assertRaises(gcee.BackdoorError, cee.fitWald)
    self.assertRaises(gcee.BackdoorError, cee.fitWaldIPW)
    self.assertRaises(gcee.BackdoorError, cee.fitNormalizedWaldIPW)
    self.assertRaises(gcee.BackdoorError, cee.fitTSLS)

  def test_simple_frontdoor_case(self):
    U = np.random.normal(1, 1, _n)
    T = np.random.binomial(1, np.power(1 + np.exp(-U), -1))
    M = np.random.normal(T, 1, _n)
    Y = np.random.normal(U + 2 * M, 1, _n)
    df = pd.DataFrame({"M": M, "T": T, "Y": Y}, index=np.arange(0, _n))

    bn = gum.BayesNet()
    bn.beginTopologyTransformation()
    bn.add(_getDiscretizedVariable("M", -4, 6, 10))
    bn.add(_getDiscretizedVariable("Y", -4, 6, 100))
    bn.add(gum.IntegerVariable("T", "T", [0, 1]))
    bn.add(_getDiscretizedVariable("U", -4, 6, 3))
    bn.addArc("U", "T")
    bn.addArc("U", "Y")
    bn.addArc("T", "M")
    bn.addArc("M", "Y")
    bn.cpt("U").fillFromDistribution(norm, loc=1, scale=1)
    bn.cpt("T").fillFromDistribution(logistic, loc="U", scale=1)
    bn.cpt("M").fillFromDistribution(norm, loc="T", scale=1)
    bn.cpt("Y").fillFromDistribution(norm, loc="U + 2*M", scale=1)
    ie = gum.LazyPropagation(bn)
    cpt_T = ie.posterior("T")
    cpt_Y = ie.evidenceImpact("Y", ["T", "M"])
    ie = None
    bn.eraseArc("U", "T")
    bn.eraseArc("U", "Y")
    bn.addArc("T", "Y")
    bn.erase("U")
    bn.cpt("T").fillWith(cpt_T)
    bn.cpt("Y").fillWith(cpt_Y)
    bn.endTopologyTransformation()
    cslbn = gum.CausalModel(bn)
    cslbn.addLatentVariable("u", ("T", "Y"))

    cee = gcee.CausalEffectEstimation(df, cslbn)

    adjustment = cee.identifyAdjustmentSet("T", "Y", verbose=False)
    self.assertEqual(adjustment, cee._FRONTDOOR)

    cee.fitCausalBNEstimator()
    cee.estimateCausalEffect()

    cee.fitSimplePlugIn()
    SPI_estimation = cee.estimateCausalEffect()
    self.assertAlmostEqual(SPI_estimation, 2.0, delta=_delta)

    self.assertRaises(gcee.FrontdoorError, cee.fitDM)

    self.assertRaises(gcee.FrontdoorError, cee.fitSLearner)
    self.assertRaises(gcee.FrontdoorError, cee.fitTLearner)
    self.assertRaises(gcee.FrontdoorError, cee.fitXLearner)
    self.assertRaises(gcee.FrontdoorError, cee.fitPStratification)
    self.assertRaises(gcee.FrontdoorError, cee.fitIPW)

    self.assertRaises(ValueError, cee.fitGeneralizedPlugIn)

    self.assertRaises(gcee.FrontdoorError, cee.fitWald)
    self.assertRaises(gcee.FrontdoorError, cee.fitWaldIPW)
    self.assertRaises(gcee.FrontdoorError, cee.fitNormalizedWaldIPW)
    self.assertRaises(gcee.FrontdoorError, cee.fitTSLS)

  def test_conditional_frontdoor_case(self):
    U = np.random.normal(1, 1, _n)
    X1 = np.random.normal(1, 1, _n)
    X2 = np.random.normal(1, 1, _n)
    X3 = np.random.normal(1, 1, _n)
    T = np.random.binomial(1, np.power(1 + np.exp(-(U + X1 - 5 * X3)), -1))
    M = np.random.normal(T + 2 * X1 - X2, 1, _n)
    Y = np.random.normal(U + 2 * M + 3 * X2 + X3, 1, _n)
    df = pd.DataFrame({"U": U, "X1": X1, "X2": X2, "X3": X3, "M": M, "T": T, "Y": Y}, index=np.arange(0, _n))

    bn = gum.BayesNet()
    bn.beginTopologyTransformation()
    bn.add(_getDiscretizedVariable("X1", -4, 6, 3))
    bn.add(_getDiscretizedVariable("X2", -4, 6, 3))
    bn.add(_getDiscretizedVariable("X3", -4, 6, 3))
    bn.add(_getDiscretizedVariable("M", -4, 6, 10))
    bn.add(_getDiscretizedVariable("Y", -4, 6, 100))
    bn.add(gum.IntegerVariable("T", "T", [0, 1]))
    bn.add(_getDiscretizedVariable("U", -4, 6, 3))
    bn.addArc("U", "T")
    bn.addArc("U", "Y")
    bn.addArc("X1", "T")
    bn.addArc("X1", "M")
    bn.addArc("X2", "M")
    bn.addArc("X2", "Y")
    bn.addArc("X3", "T")
    bn.addArc("X3", "Y")
    bn.addArc("T", "M")
    bn.addArc("M", "Y")
    bn.cpt("U").fillFromDistribution(norm, loc=1, scale=1)
    bn.cpt("X1").fillFromDistribution(norm, loc=1, scale=1)
    bn.cpt("X2").fillFromDistribution(norm, loc=1, scale=1)
    bn.cpt("X3").fillFromDistribution(norm, loc=1, scale=1)
    bn.cpt("T").fillFromDistribution(logistic, loc="U + X1 - 5*X3", scale=1)
    bn.cpt("M").fillFromDistribution(norm, loc="T + 2*X1 - X2", scale=1)
    bn.cpt("Y").fillFromDistribution(norm, loc="U + 2*M + 3*X2 + X3", scale=1)
    ie = gum.LazyPropagation(bn)
    cpt_T = ie.evidenceImpact("T", ["X1", "X3"])
    cpt_Y = ie.evidenceImpact("Y", ["T", "M", "X2", "X3"])
    ie = None
    bn.eraseArc("U", "T")
    bn.eraseArc("U", "Y")
    bn.addArc("T", "Y")
    bn.erase("U")
    bn.cpt("T").fillWith(cpt_T)
    bn.cpt("Y").fillWith(cpt_Y)
    bn.endTopologyTransformation()
    cslbn = gum.CausalModel(bn)
    cslbn.addLatentVariable("u", ("T", "Y"))

    cee = gcee.CausalEffectEstimation(df, cslbn)

    adjustment = cee.identifyAdjustmentSet("T", "Y", verbose=False)
    self.assertEqual(adjustment, cee._FRONTDOOR)

    cee.fitCausalBNEstimator()
    cee.estimateCausalEffect()

    cee.fitGeneralizedPlugIn()
    GPI_estimation = cee.estimateCausalEffect()
    self.assertAlmostEqual(GPI_estimation, 2.0, delta=_delta)

    self.assertRaises(gcee.FrontdoorError, cee.fitDM)

    self.assertRaises(gcee.FrontdoorError, cee.fitSLearner)
    self.assertRaises(gcee.FrontdoorError, cee.fitTLearner)
    self.assertRaises(gcee.FrontdoorError, cee.fitXLearner)
    self.assertRaises(gcee.FrontdoorError, cee.fitPStratification)
    self.assertRaises(gcee.FrontdoorError, cee.fitIPW)

    self.assertRaises(gcee.FrontdoorError, cee.fitWald)
    self.assertRaises(gcee.FrontdoorError, cee.fitWaldIPW)
    self.assertRaises(gcee.FrontdoorError, cee.fitNormalizedWaldIPW)
    self.assertRaises(gcee.FrontdoorError, cee.fitTSLS)

  def test_simple_IV_case(self):
    U = np.random.normal(1, 1, _n)
    W = np.random.binomial(1, 0.3, _n)
    T = np.random.binomial(1, np.power(1 + np.exp(-(U - 2 * W)), -1))
    Y = np.random.normal(U + 2 * T, 1, _n)
    df = pd.DataFrame({"W": W, "T": T, "Y": Y}, index=np.arange(0, _n))

    bn = gum.BayesNet()
    bn.beginTopologyTransformation()
    bn.add(gum.IntegerVariable("W", "W", [0, 1]))
    bn.add(_getDiscretizedVariable("Y", -4, 6, 100))
    bn.add(gum.IntegerVariable("T", "T", [0, 1]))
    bn.add(_getDiscretizedVariable("U", -4, 6, 3))
    bn.addArc("U", "T")
    bn.addArc("U", "Y")
    bn.addArc("W", "T")
    bn.addArc("T", "Y")
    bn.cpt("U").fillFromDistribution(norm, loc=1, scale=1)
    bn.cpt("W")[:] = [0.7, 0.3]
    bn.cpt("T").fillFromDistribution(logistic, loc="U - 2*W", scale=1)
    bn.cpt("Y").fillFromDistribution(norm, loc="U + 2*T", scale=1)
    ie = gum.LazyPropagation(bn)
    cpt_T = ie.evidenceImpact("T", ["W"])
    cpt_Y = ie.evidenceImpact("Y", ["T"])
    ie = None
    bn.eraseArc("U", "T")
    bn.eraseArc("U", "Y")
    bn.erase("U")
    bn.cpt("T").fillWith(cpt_T)
    bn.cpt("Y").fillWith(cpt_Y)
    bn.endTopologyTransformation()
    cslbn = gum.CausalModel(bn)
    cslbn.addLatentVariable("u", ("T", "Y"), True)

    cee = gcee.CausalEffectEstimation(df, cslbn)

    adjustment = cee.identifyAdjustmentSet("T", "Y", verbose=False)
    self.assertEqual(adjustment, cee._IV)

    cee.fitCausalBNEstimator()
    cee.estimateCausalEffect()

    cee.fitWald()
    Wald_estimation = cee.estimateCausalEffect()
    self.assertAlmostEqual(Wald_estimation, 2.0, delta=_delta)

    cee.fitTSLS()
    TSLS_estimation = cee.estimateCausalEffect()
    self.assertAlmostEqual(TSLS_estimation, 2.0, delta=_delta)

    self.assertRaises(gcee.IVError, cee.fitDM)

    self.assertRaises(gcee.IVError, cee.fitSLearner)
    self.assertRaises(gcee.IVError, cee.fitTLearner)
    self.assertRaises(gcee.IVError, cee.fitXLearner)
    self.assertRaises(gcee.IVError, cee.fitPStratification)
    self.assertRaises(gcee.IVError, cee.fitIPW)

    self.assertRaises(gcee.IVError, cee.fitSimplePlugIn)
    self.assertRaises(gcee.IVError, cee.fitGeneralizedPlugIn)

    self.assertRaises(ValueError, cee.fitWaldIPW)
    self.assertRaises(ValueError, cee.fitNormalizedWaldIPW)

  def test_conditional_IV_case(self):
    U = np.random.normal(1, 1, _n)
    X1 = np.random.normal(1, 1, _n)
    X2 = np.random.normal(1, 1, _n)
    X3 = np.random.normal(1, 1, _n)
    W = np.random.binomial(1, np.power(1 + np.exp(-(5 - 4 * X1 + X3)), -1))
    T = np.random.binomial(1, np.power(1 + np.exp(-(U - 2 * W + 3 * X1 + X2)), -1))
    Y = np.random.normal(U + 2 * T - 4 * X3, 1, _n)
    df = pd.DataFrame({"W": W, "X1": X1, "X2": X2, "X3": X3, "T": T, "Y": Y}, index=np.arange(0, _n))

    bn = gum.BayesNet()
    bn.beginTopologyTransformation()
    bn.add(gum.IntegerVariable("W", "W", [0, 1]))
    bn.add(_getDiscretizedVariable("Y", -4, 6, 100))
    bn.add(gum.IntegerVariable("T", "T", [0, 1]))
    bn.add(_getDiscretizedVariable("X1", -4, 6, 3))
    bn.add(_getDiscretizedVariable("X2", -4, 6, 3))
    bn.add(_getDiscretizedVariable("X3", -4, 6, 3))
    bn.add(_getDiscretizedVariable("U", -4, 6, 3))
    bn.addArc("U", "T")
    bn.addArc("U", "Y")
    bn.addArc("W", "T")
    bn.addArc("T", "Y")
    bn.addArc("X1", "W")
    bn.addArc("X1", "T")
    bn.addArc("X2", "T")
    bn.addArc("X2", "Y")
    bn.addArc("X3", "W")
    bn.addArc("X3", "Y")
    bn.cpt("U").fillFromDistribution(norm, loc=1, scale=1)
    bn.cpt("X1").fillFromDistribution(norm, loc=1, scale=1)
    bn.cpt("X2").fillFromDistribution(norm, loc=1, scale=1)
    bn.cpt("X3").fillFromDistribution(norm, loc=1, scale=1)
    bn.cpt("W").fillFromDistribution(logistic, loc="5 - 4*X1 + X3", scale=1)
    bn.cpt("T").fillFromDistribution(logistic, loc="U - 2*W + 3*X1 + X2", scale=1)
    bn.cpt("Y").fillFromDistribution(norm, loc="U + 2*T - 4*X3 + X2", scale=1)
    ie = gum.LazyPropagation(bn)
    cpt_T = ie.evidenceImpact("T", ["W", "X1", "X2"])
    cpt_Y = ie.evidenceImpact("Y", ["T", "X3", "X2"])
    ie = None
    bn.eraseArc("U", "T")
    bn.eraseArc("U", "Y")
    bn.erase("U")
    bn.cpt("T").fillWith(cpt_T)
    bn.cpt("Y").fillWith(cpt_Y)
    bn.endTopologyTransformation()
    cslbn = gum.CausalModel(bn)
    cslbn.addLatentVariable("u", ("T", "Y"), True)

    cee = gcee.CausalEffectEstimation(df, cslbn)

    adjustment = cee.identifyAdjustmentSet("T", "Y", verbose=False)
    self.assertEqual(adjustment, cee._IV)

    cee.fitCausalBNEstimator()
    cee.estimateCausalEffect()

    cee.fitWaldIPW()
    WIPW_estimation = cee.estimateCausalEffect()
    self.assertAlmostEqual(WIPW_estimation, 2.0, delta=_delta)

    cee.fitNormalizedWaldIPW()
    NWIPW_estimation = cee.estimateCausalEffect()
    self.assertAlmostEqual(NWIPW_estimation, 2.0, delta=_delta)

    self.assertRaises(gcee.IVError, cee.fitDM)

    self.assertRaises(gcee.IVError, cee.fitSLearner)
    self.assertRaises(gcee.IVError, cee.fitTLearner)
    self.assertRaises(gcee.IVError, cee.fitXLearner)
    self.assertRaises(gcee.IVError, cee.fitPStratification)
    self.assertRaises(gcee.IVError, cee.fitIPW)

    self.assertRaises(gcee.IVError, cee.fitSimplePlugIn)
    self.assertRaises(gcee.IVError, cee.fitGeneralizedPlugIn)

    self.assertRaises(ValueError, cee.fitWald)

  def test_XLearner_weights_the_effects_by_the_propensity(self):
    # constant effect learners: tau0 = 0, tau1 = 1, hence ICE(x) = e(x) * tau0 + (1 - e(x)) * tau1 = 1 - e(x)
    rng = np.random.default_rng(31)
    n = 20000
    X = rng.binomial(1, 0.5, n)
    T = rng.binomial(1, np.where(X == 1, 0.9, 0.1))
    Y = rng.normal(X + T, 1, n)
    df = pd.DataFrame({"X": X, "T": T, "Y": Y})

    bn = gum.fastBN("X->T->Y;X->Y")
    cee = gcee.CausalEffectEstimation(df, gum.CausalModel(bn))
    self.assertEqual(cee.identifyAdjustmentSet("T", "Y", verbose=False), cee._BACKDOOR)

    cee.fitXLearner(
      control_effect_learner=DummyRegressor(strategy="constant", constant=0.0),
      treatment_effect_learner=DummyRegressor(strategy="constant", constant=1.0),
    )
    ice = cee.estimateCausalEffect(conditional=pd.DataFrame({"X": [0, 1], "T": [0, 0], "Y": [0.0, 0.0]}))
    self.assertAlmostEqual(ice[0], 0.9, delta=0.02)
    self.assertAlmostEqual(ice[1], 0.1, delta=0.02)

  def test_PStratification_ICE_follows_the_rows(self):
    # the effect is 1 in the stratum of the small propensities and 3 in the stratum of the large ones
    rng = np.random.default_rng(37)
    n = 20000
    X = rng.normal(0, 1, n)
    T = rng.binomial(1, 1 / (1 + np.exp(-X)))
    Y = rng.normal(T * (1 + 2 * (X > 0)), 0.1, n)
    df = pd.DataFrame({"X": X, "T": T, "Y": Y})

    bn = gum.BayesNet()
    bn.add(_getDiscretizedVariable("X", -4, 4, 8))
    bn.add(gum.IntegerVariable("T", "T", [0, 1]))
    bn.add(_getDiscretizedVariable("Y", -1, 4, 10))
    bn.addArc("X", "T")
    bn.addArc("X", "Y")
    bn.addArc("T", "Y")
    cee = gcee.CausalEffectEstimation(df, gum.CausalModel(bn))
    self.assertEqual(cee.identifyAdjustmentSet("T", "Y", verbose=False), cee._BACKDOOR)

    cee.fitPStratification()
    # rows given in a shuffled order, with an index which is not 0..n-1
    shuffled = df.sample(frac=1, random_state=3)
    shuffled.index = shuffled.index + n
    ice = cee.estimateCausalEffect(conditional=shuffled, num_strata=2)
    low = shuffled["X"].to_numpy() < -0.5
    high = shuffled["X"].to_numpy() > 0.5
    self.assertAlmostEqual(ice[low].mean(), 1.0, delta=0.1)
    self.assertAlmostEqual(ice[high].mean(), 3.0, delta=0.1)

  def test_PStratification_warns_when_a_stratum_lacks_treatment(self):
    # T = (X > 0): the strata of the small propensities have no treated row
    rng = np.random.default_rng(11)
    n = 1000
    X = rng.normal(0, 1, (n, 1))
    T = (X[:, 0] > 0).astype(int)
    Y = rng.normal(T, 0.1)
    ps = PStratification(num_strata=10)
    ps.fit(X, T, Y)
    with self.assertWarnsRegex(UserWarning, "Positivity"):
      ice = ps.predict(X, T, Y)
    self.assertTrue(np.isnan(ice).any())
    # estimate_ate goes through predict: both warnings are expected
    with self.assertWarns(UserWarning) as cm:
      ace = ps.estimate_ate(X, T, Y)
    warning_messages = [str(w.message) for w in cm.warnings]
    self.assertTrue(any("Positivity" in msg for msg in warning_messages))
    self.assertTrue(any("excluding the NaN values" in msg for msg in warning_messages))
    self.assertFalse(np.isnan(ace))

  def test_TSLS_with_covariates(self):
    # the ACE is the coefficient of the treatment, not a mean of all the coefficients
    rng = np.random.default_rng(41)
    n = 50000
    U = rng.normal(0, 1, n)
    X = rng.normal(0, 1, n)
    W = rng.binomial(1, 1 / (1 + np.exp(-2 * X)))
    T = rng.binomial(1, 1 / (1 + np.exp(-(U + 3 * W - 1.5 + X))))
    Y = rng.normal(U + 2 * T + X, 0.5, n)
    df = pd.DataFrame({"W": W, "X": X, "T": T, "Y": Y})

    bn = gum.BayesNet()
    bn.add(gum.IntegerVariable("W", "W", [0, 1]))
    bn.add(_getDiscretizedVariable("X", -4, 4, 8))
    bn.add(gum.IntegerVariable("T", "T", [0, 1]))
    bn.add(_getDiscretizedVariable("Y", -10, 10, 20))
    bn.addArc("X", "W")
    bn.addArc("W", "T")
    bn.addArc("X", "T")
    bn.addArc("X", "Y")
    bn.addArc("T", "Y")
    cslbn = gum.CausalModel(bn)
    cslbn.addLatentVariable("u", ("T", "Y"), True)
    cee = gcee.CausalEffectEstimation(df, cslbn)
    self.assertEqual(cee.identifyAdjustmentSet("T", "Y", verbose=False), cee._IV)

    cee.fitTSLS()
    self.assertAlmostEqual(cee.estimateCausalEffect(), 2.0, delta=_delta)
    # conditional estimate: the selected rows keep their index
    self.assertAlmostEqual(cee.estimateCausalEffect(conditional="X > 0"), 2.0, delta=2 * _delta)

  def test_CausalBNEstimator_keeps_the_latent_variables(self):
    # U confounds X and Y: the effect of X on Y is not identifiable, before and after fitting
    bn = gum.fastBN("Z->X->Y;Z->Y;W->X")
    cm = gum.CausalModel(bn, [("U", ["X", "Y"])], True)
    df = gum.generateSample(bn, 1000)[0]

    estimator = CausalBNEstimator(cm, "X", "Y")
    fitted = estimator.fit(df)
    self.assertEqual(fitted.latentVariablesNames(), {"U"})
    self.assertRaises(gum.HedgeException, estimator.estimate_ate)


class TestAdjustmentConstraints(pyAgrumTestCase):
  # which estimator can be fitted with which adjustment

  _BACKDOOR_LEARNERS = ("fitSLearner", "fitTLearner", "fitXLearner", "fitPStratification", "fitIPW")
  _OTHER_ESTIMATORS = (
    "fitDM",
    "fitSimplePlugIn",
    "fitGeneralizedPlugIn",
    "fitWald",
    "fitWaldIPW",
    "fitNormalizedWaldIPW",
    "fitTSLS",
  )

  def setUp(self):
    # T is not confounded with Y: its effect is 2; "instr" is an instrument of T
    rng = np.random.default_rng(1)
    n = 5000
    instr = rng.integers(0, 2, n)
    T = (rng.random(n) < 0.2 + 0.6 * instr).astype(int)
    X = rng.integers(0, 2, n)
    Y = 2.0 * T + X + rng.normal(0, 0.1, n)
    self.df = pd.DataFrame({"instr": instr, "T": T, "X": X, "Y": Y})
    self.model = gum.CausalModel(gum.fastBN("instr->T->Y<-X"))

  def _estimation(self):
    return gcee.CausalEffectEstimation(self.df, self.model)

  def test_fitting_without_adjustment_raises_MisspecifiedAdjustmentError(self):
    for fit in (*self._BACKDOOR_LEARNERS, *self._OTHER_ESTIMATORS, "fitCausalBNEstimator"):
      with self.subTest(fit=fit):
        self.assertRaises(gcee.MisspecifiedAdjustmentError, getattr(self._estimation(), fit))

  def test_unknown_adjustment_only_accepts_the_causal_BN_estimator(self):
    for fit in (*self._BACKDOOR_LEARNERS, *self._OTHER_ESTIMATORS):
      with self.subTest(fit=fit):
        cee = self._estimation()
        cee.useUnknownAdjustment("T", "Y")
        self.assertRaises(gcee.MisspecifiedAdjustmentError, getattr(cee, fit))

  def test_empty_RCT_adjustment_refuses_the_backdoor_learners(self):
    for fit in self._BACKDOOR_LEARNERS:
      with self.subTest(fit=fit):
        cee = self._estimation()
        cee.useRCTAdjustment("T", "Y", set())
        self.assertRaises(gcee.RCTError, getattr(cee, fit))

  def test_empty_backdoor_adjustment_uses_the_difference_in_means(self):
    cee = self._estimation()
    cee.useBackdoorAdjustment("T", "Y", set())
    cee.fitDM()
    self.assertAlmostEqual(cee.estimateCausalEffect(), 2.0, delta=_delta)
    for fit in self._BACKDOOR_LEARNERS:
      with self.subTest(fit=fit):
        cee = self._estimation()
        cee.useBackdoorAdjustment("T", "Y", set())
        with self.assertRaises(ValueError) as context:
          getattr(cee, fit)()
        self.assertNotIsInstance(context.exception, gcee.RCTError)
        self.assertIn("fitDM", str(context.exception))

  def test_backdoor_adjustment_with_covariates_refuses_the_difference_in_means(self):
    cee = self._estimation()
    cee.useBackdoorAdjustment("T", "Y", {"X"})
    self.assertRaises(gcee.BackdoorError, cee.fitDM)

  def test_estimators_needing_a_covariate_point_to_their_equivalent(self):
    cases = (
      (lambda cee: cee.useIVAdjustment("T", "Y", "instr"), "fitWaldIPW", "fitWald"),
      (lambda cee: cee.useIVAdjustment("T", "Y", "instr"), "fitNormalizedWaldIPW", "fitWald"),
      (lambda cee: cee.useFrontdoorAdjustment("T", "Y", {"X"}), "fitGeneralizedPlugIn", "fitSimplePlugIn"),
    )
    for adjust, fit, alternative in cases:
      with self.subTest(fit=fit):
        cee = self._estimation()
        adjust(cee)
        with self.assertRaises(ValueError) as context:
          getattr(cee, fit)()
        self.assertIn(alternative, str(context.exception))

    # with a covariate, the IPW estimators are accepted
    for fit in ("fitWaldIPW", "fitNormalizedWaldIPW"):
      with self.subTest(fit=fit, covariates={"X"}):
        cee = self._estimation()
        cee.useIVAdjustment("T", "Y", "instr", {"X"})
        getattr(cee, fit)()
        self.assertAlmostEqual(cee.estimateCausalEffect(), 2.0, delta=_delta)

  def test_instrument_name_of_several_letters(self):
    for fit in ("fitWald", "fitTSLS"):
      with self.subTest(fit=fit):
        cee = self._estimation()
        cee.useIVAdjustment("T", "Y", "instr")
        getattr(cee, fit)()
        self.assertAlmostEqual(cee.estimateCausalEffect(), 2.0, delta=_delta)

  def test_a_refused_estimator_keeps_the_fitted_one(self):
    # an estimator is kept only once it is fitted: a refused adjustment or a failing fit keeps the former one
    class FailingEstimator:
      def fit(self, **kwargs):
        raise RuntimeError("cannot fit")

    cee = self._estimation()
    cee.useRCTAdjustment("T", "Y", {"X"})
    cee.fitDM()
    effect = cee.estimateCausalEffect()

    self.assertRaises(RuntimeError, cee.fitCustomEstimator, FailingEstimator())
    self.assertEqual(cee.estimateCausalEffect(), effect)
    self.assertRaises(gcee.RCTError, cee.fitWald)  # not an instrumental adjustment
    self.assertEqual(cee.estimateCausalEffect(), effect)

    cee = self._estimation()
    cee.useUnknownAdjustment("T", "Y")
    self.assertRaises(gcee.MisspecifiedAdjustmentError, cee.fitCustomEstimator, FailingEstimator())
    self.assertNotIn("Estimator", str(cee))

  def test_instrument_argument_of_a_custom_estimator(self):
    # the instrument is passed as w, or as assignment when fit has no w: fit is called once and its errors are kept
    class FailingIVEstimator:
      calls = 0

      def fit(self, X, treatment, y, w):
        FailingIVEstimator.calls += 1
        raise TypeError("bad data")

    class AssignmentIVEstimator:
      def fit(self, X, assignment, treatment, y):
        self.instrument = assignment

    cee = self._estimation()
    cee.useIVAdjustment("T", "Y", "instr")
    with self.assertRaises(TypeError) as context:
      cee.fitCustomEstimator(FailingIVEstimator())
    self.assertEqual(str(context.exception), "bad data")
    self.assertEqual(FailingIVEstimator.calls, 1)

    estimator = AssignmentIVEstimator()
    cee.fitCustomEstimator(estimator)
    self.assertEqual(list(estimator.instrument.columns), ["instr"])

  def test_changing_the_adjustment_forgets_the_previous_one(self):
    cee = self._estimation()
    cee.useRCTAdjustment("T", "Y", {"X"})
    cee.fitDM()
    cee.useUnknownAdjustment("T", "Y")
    self.assertNotIn("Confounders", str(cee))
    self.assertNotIn("Estimator", str(cee))

    cee = self._estimation()
    cee.useFrontdoorAdjustment("T", "Y", {"X"})
    cee.useIVAdjustment("T", "Y", "instr")
    self.assertNotIn("Mediators", str(cee))


class TestLearners(pyAgrumTestCase):
  def test_random_learners_follow_the_seed_of_agrum(self):
    names = ["DecisionTreeRegressor", "RandomForestRegressor", "GradientBoostingRegressor", "AdaBoostRegressor"]
    with pyagrum.RandomGeneratorGuard():  # the seed of the run is given back at the end
      # the seed comes from the generator, so that the run stays driven by core.randomSeed (never 0, the clock)
      seed = pyagrum.randomValue(2**30) + 1
      pyagrum.initRandom(seed)
      first = [learnerFromString(name).random_state for name in names]
      pyagrum.initRandom(seed)
      self.assertEqual([learnerFromString(name).random_state for name in names], first)
    self.assertNotIn(None, first)


ts = unittest.TestSuite()
addTests(ts, TestCausalEffectEstimation)
addTests(ts, TestAdjustmentConstraints)
addTests(ts, TestLearners)
