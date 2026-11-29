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
import subprocess
import sys
import tempfile
import textwrap
import unittest

import pyagrum as gum

from .pyAgrumTestSuite import addTests, pyAgrumTestCase

# writes the trajectories ktbn1.csv .. ktbn3.csv used by the KTBN learners in a fresh interpreter
_KTBN_DATA = """
import os
for i in range(3):
  with open(os.path.join(d, f"ktbn{i + 1}.csv"), "w") as f:
    f.write("X,Y\\n")
    for t in range(20):
      f.write(f"{(t + i) % 2},{(t // 2 + i) % 2}\\n")
"""


class ChainingTestCase(pyAgrumTestCase):
  """
  Lifetime of the objects returned by reference.

  A method whose C++ counterpart returns ``*this`` (a chainable method) returns the calling Python object itself: the
  chain can then start from a temporary object (``gum.BNLearner(file).useScoreBIC().learnBN()`` used to crash with a
  segmentation fault).

  An object returned by reference and owned by the caller (a variable, a CPT, the model of an inference...) keeps the
  caller alive: ``gum.fastBN("A->B").cpt("B").variable(1)`` used to crash with a segmentation fault.
  """

  def _runChain(self, code: str) -> str:
    """Runs code in a fresh interpreter (a crash must not kill the test runner) and returns its stdout."""
    with tempfile.TemporaryDirectory() as d:
      prelude = f"import pyagrum as gum\nd = {d!r}\n"
      env = dict(os.environ, PYTHONPATH=os.pathsep.join(p for p in sys.path if p))
      try:
        res = subprocess.run(
          [sys.executable, "-c", prelude + textwrap.dedent(code)],
          capture_output=True,
          text=True,
          env=env,
          timeout=120,
        )
      except subprocess.TimeoutExpired:
        self.fail("the chained calls did not terminate")
    self.assertEqual(res.returncode, 0, f"return code {res.returncode}\n{res.stderr}")
    return res.stdout.strip()

  def testBNLearnerChainOnTemporary(self):
    out = self._runChain(f"""
      bn = gum.BNLearner({self.agrumSrcDir("asia.csv")!r}).useScoreBIC().useSmoothingPrior().useGreedyHillClimbing().setMaxIndegree(2).learnBN()
      print(bn.size())
    """)
    self.assertEqual(out, "8")

  def testBNLearnerReturnsSelf(self):
    learner = gum.BNLearner(self.agrumSrcDir("asia.csv"))
    self.assertIs(learner.useScoreBD(), learner)
    self.assertIs(learner.useGreedyHillClimbing(), learner)
    self.assertIs(learner.setMaxIndegree(2), learner)
    self.assertIs(learner.useK2([0, 1, 2, 3, 4, 5, 6, 7]), learner)
    self.assertIs(learner.useSmoothingPrior(), learner)
    self.assertIs(learner.EMsetEpsilon(1e-3), learner)

  def testKTBNGeneratorChainOnTemporary(self):
    out = self._runChain("""
      m = gum.KTBNGenerator(3, 2).setGuaranteeOrder(True).setMaxParents(2).generate()
      print(m.k())
    """)
    self.assertEqual(out, "3")

  def testKTBNGeneratorReturnsSelf(self):
    gen = gum.KTBNGenerator(3, 2)
    self.assertIs(gen.setGuaranteeOrder(True), gen)
    self.assertIs(gen.setMaxParents(2), gen)

  def testKTBNLearnersChainOnTemporary(self):
    out = self._runChain(
      _KTBN_DATA
      + """
for cls in (gum.KTBNLearner, gum.KTBNAdaptiveLearner):
  m = cls(d, "ktbn", 3, 2).useScoreBIC().setMaxIndegree(2).useGreedyHillClimbing().learnKTBN()
  print(sorted(m.temporalVarNames()))
"""
    )
    self.assertEqual(out.splitlines(), ["['X', 'Y']", "['X', 'Y']"])

  def testTensorChainOnTemporary(self):
    out = self._runChain("""
      a = gum.LabelizedVariable("a", "", 2)
      t = gum.Tensor().add(a).fillWith([1, 3]).normalize().scale(2.0)
      print(t.tolist())
    """)
    self.assertEqual(out, "[0.5, 1.5]")

  def testTensorReturnsSelf(self):
    t = gum.Tensor().add(gum.LabelizedVariable("a", "", 2))
    self.assertIs(t.fillWith([1, 3]), t)
    self.assertIs(t.normalize(), t)
    self.assertIs(t.translate(1.0), t)
    before = t
    t += 1.0
    self.assertIs(t, before)

  def testInstantiationReturnsSelf(self):
    a = gum.LabelizedVariable("a", "", 3)
    inst = gum.Instantiation()
    inst.add(a)
    self.assertIs(inst.chgVal(a, 1), inst)
    before = inst
    inst += 1
    self.assertIs(inst, before)
    self.assertEqual(inst.val(a), 2)

  def testVariablesReturnSelf(self):
    v = gum.LabelizedVariable("v", "", 0)
    self.assertIs(v.addLabel("x"), v)
    d = gum.DiscretizedVariable("d", "")
    self.assertIs(d.addTick(0.0), d)

  def testVariableOfTheCPTOfATemporaryBN(self):
    out = self._runChain("""
      v = gum.fastBN("A[5]->B").cpt("B").variable(1)
      junk = [gum.fastBN("X[3]->Y->Z") for _ in range(100)]
      print(v.name(), v.domainSize())
    """)
    self.assertEqual(out, "A 5")

  def testModelOfATemporaryInference(self):
    out = self._runChain("""
      b = gum.LazyPropagation(gum.fastBN("A->B->C")).BN()
      junk = [gum.fastBN("X[3]->Y->Z") for _ in range(100)]
      print(b.size(), sorted(b.names()))
    """)
    self.assertEqual(out, "3 ['A', 'B', 'C']")

  def testModelOfATemporaryDatabaseGenerator(self):
    out = self._runChain("""
      b = gum.BNDatabaseGenerator(gum.fastBN("A->B->C")).bn()
      junk = [gum.fastBN("X[3]->Y->Z") for _ in range(100)]
      print(b.size(), sorted(b.names()))
    """)
    self.assertEqual(out, "3 ['A', 'B', 'C']")

  def testJunctionTreeOfATemporaryInference(self):
    out = self._runChain("""
      jt = gum.LazyPropagation(gum.fastBN("A->B->C;A->C;C->D")).junctionTree()
      junk = [gum.fastBN("X[3]->Y->Z") for _ in range(100)]
      print(jt.size())
    """)
    self.assertEqual(out, "2")

  def testVariableOfATemporaryModel(self):
    # was already protected (attribute _model): kept as non-regression
    out = self._runChain("""
      v = gum.fastBN("A[5]->B").variable("A")
      p = gum.fastBN("A->B[4]").cpt("B")
      junk = [gum.fastBN("X[3]->Y->Z") for _ in range(100)]
      print(v.domainSize(), p.domainSize())
    """)
    self.assertEqual(out, "5 8")

  def testInstantiationOfATemporaryTensor(self):
    out = self._runChain("""
      bn = gum.fastBN("A[5]->B")
      inst = gum.Instantiation(bn.cpt("B"))
      del bn
      junk = [gum.fastBN("X[3]->Y->Z") for _ in range(100)]
      v = inst.variable(1)
      print(v.name(), v.domainSize(), inst.domainSize())
    """)
    self.assertEqual(out, "A 5 10")

  def testFirstMemberIsNotTheCaller(self):
    # the observational BN is the first member of a CausalModel: same address, but another object, which keeps the
    # model alive
    cm = gum.CausalModel(gum.fastBN("Z->X->Y;Z->Y"))
    obn = cm.observationalBN()
    self.assertIsInstance(obn, gum.BayesNet)
    self.assertIsNot(obn, cm)
    out = self._runChain("""
      obn = gum.CausalModel(gum.fastBN("Z->X->Y;Z->Y")).observationalBN()
      junk = [gum.fastBN("X[3]->Y->Z") for _ in range(100)]
      print(type(obn).__name__, sorted(obn.names()))
    """)
    self.assertEqual(out, "BayesNet ['X', 'Y', 'Z']")

  def testBaseClassReferenceIsNotTheCaller(self):
    # a reference to a base class has the address of the caller, but is a proxy of the base class, which keeps the
    # caller alive
    for ie in (gum.GibbsSampling(gum.fastBN("A->B")), self._credalInference()):
      with self.subTest(engine=type(ie).__name__):
        self.assertIsNot(ie._asIApproximationSchemeConfiguration(), ie)
    out = self._runChain("""
      bn = gum.fastBN("A->B")
      cn = gum.CredalNet(bn, gum.BayesNet(bn))
      cn.intervalToCredal()
      cn.computeBinaryCPTMinMax()
      for conf in (
        gum.GibbsSampling(gum.fastBN("A->B"))._asIApproximationSchemeConfiguration(),
        gum.CNLoopyPropagation(cn)._asIApproximationSchemeConfiguration(),
      ):
        junk = [gum.fastBN("X[3]->Y->Z") for _ in range(100)]
        gum.PythonApproximationListener(conf)  # the configuration is opaque: only a listener uses it
        print("ok", end=" ")
    """)
    self.assertEqual(out, "ok ok")

  @staticmethod
  def _credalInference():
    bn = gum.fastBN("A->B")
    cn = gum.CredalNet(bn, gum.BayesNet(bn))
    cn.intervalToCredal()
    cn.computeBinaryCPTMinMax()
    return gum.CNLoopyPropagation(cn)


ts = unittest.TestSuite()
addTests(ts, ChainingTestCase)
