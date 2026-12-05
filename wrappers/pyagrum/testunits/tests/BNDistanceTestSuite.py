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

from .pyAgrumTestSuite import addTests, pyAgrumTestCase


class BNDistanceTestCase(pyAgrumTestCase):
  distances = ("ExactBNdistance", "GibbsBNdistance", "MCBNDistance")

  @staticmethod
  def quick(distance):
    # only the lifetime of the BNs is checked here: a few draws are enough for the approximate distances
    if hasattr(distance, "setMaxIter"):
      distance.setMaxIter(1000)
    return distance

  def testKeepsTheBNsAlive(self):
    # a distance only references its two BNs: without references kept by the Python distance, the
    # temporary BNs were freed and compute() crashed
    for name in self.distances:
      with self.subTest(distance=name):
        distance = self.quick(getattr(gum, name)(gum.fastBN("A->B->C"), gum.fastBN("A->B<-C")))
        self.assertGreaterEqual(distance.compute()["hellinger"], 0.0)

  def testKeepsTheBNsAliveFromAnotherDistance(self):
    for name in self.distances:
      with self.subTest(distance=name):
        other = gum.ExactBNdistance(gum.fastBN("A->B->C"), gum.fastBN("A->B<-C"))
        distance = self.quick(getattr(gum, name)(other))
        del other
        self.assertGreaterEqual(distance.compute()["hellinger"], 0.0)

  def testDistanceToItself(self):
    bn = gum.fastBN("A->B->C")
    result = gum.ExactBNdistance(bn, bn).compute()
    self.assertAlmostEqual(result["klPQ"], 0.0)
    self.assertAlmostEqual(result["hellinger"], 0.0)

  def testEachComputeIsANewComputation(self):
    # compute() used to return the results of its first call, whatever the changes made since
    for name in ("GibbsBNdistance", "MCBNDistance"):
      with self.subTest(distance=name):
        distance = getattr(gum, name)(gum.fastBN("A->B->C"), gum.fastBN("A->B<-C"))
        if hasattr(distance, "setBurnIn"):
          distance.setBurnIn(200)  # a multiple of periodSize: maxIter is checked at the end of the periods
        distance.disableEpsilon()  # only maxIter stops the scheme
        distance.disableMinEpsilonRate()
        distance.setMaxIter(400)
        distance.compute()
        self.assertEqual(distance.nbrIterations(), 400)
        distance.setMaxIter(1000)
        distance.compute()
        self.assertEqual(distance.nbrIterations(), 1000)
        self.assertEqual(distance.messageApproximationScheme(), "stopped with max iteration=1000")

  def testNotLazyComputeTakesChangedBNsIntoAccount(self):
    p = gum.fastBN("A->B")
    q = gum.BayesNet(p)
    distance = gum.ExactBNdistance(p, q)
    self.assertAlmostEqual(distance.compute()["hellinger"], 0.0)
    q.cpt("A").fillWith([0.5, 0.5])
    p.cpt("A").fillWith([0.9, 0.1])
    # the Bayesian networks are only referenced: a change in place is not detected...
    self.assertAlmostEqual(distance.compute()["hellinger"], 0.0)
    # ... unless the computation is forced
    self.assertGreater(distance.compute(lazy=False)["hellinger"], 0.1)

  def testLazyComputeDoesNotComputeAgain(self):
    distance = gum.MCBNDistance(gum.fastBN("A->B->C"), gum.fastBN("A->B<-C"))
    distance.setMaxIter(1000)
    first = distance.compute()
    self.assertEqual(distance.compute(), first)  # a new sampling would give other values


ts = unittest.TestSuite()
addTests(ts, BNDistanceTestCase)
