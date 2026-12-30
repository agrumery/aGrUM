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

import gc
import os
import sys
import tempfile
import unittest
import warnings
import weakref

import pyagrum as gum

from .pyAgrumTestSuite import addTests, pyAgrumTestCase


class PythonBNListenerTestCase(pyAgrumTestCase):
  def setUp(self):
    self.bn = gum.BayesNet()
    self.buffer0 = ""
    self.buffer1 = ""
    self.var1 = gum.RangeVariable("a", "le noeud a", 2)
    self.var2 = gum.RangeVariable("b", "le noeud b", 2)
    self.var3 = gum.RangeVariable("c", "le noeud c", 3)

  def bufferize(self, str):
    self.buffer0 = str
    self.buffer1 += str


class TestMessagesSetting(PythonBNListenerTestCase):
  def testMessagesInsertion(self):
    self.bn.addStructureListener(
      whenNodeAdded=lambda i, s: self.bufferize(f"ajout d'un noeud {s} ({i})\n"),
      whenArcAdded=lambda i, j: self.bufferize(f"ajout d'un arc ({i}->{j})\n"),
      whenNodeDeleted=lambda i: self.bufferize(f"suppression du noeud {i}\n"),
      whenArcDeleted=lambda i, j: self.bufferize(f"suppression de l'arc ({i}->{j})\n"),
    )

  def testMessagesChange(self):
    self.bn.addStructureListener(whenNodeAdded=lambda i, s: self.bufferize(f"ajout d'un noeud {s} ({i})\n"))
    self.bn.addStructureListener(whenNodeAdded=lambda i, s: self.bufferize(f"noeud++ {s} ({i}) ... OK\n"))


class TestListeners(PythonBNListenerTestCase):
  def test1Listener(self):
    self.bn.addStructureListener(
      whenNodeAdded=lambda i, s: self.bufferize(f"Noeud++ {s} ({i})\n"),
      whenArcAdded=lambda i, j: self.bufferize(f"Arc++ ({i}->{j})\n"),
      whenNodeDeleted=lambda i: self.bufferize(f"Noeud-- {i}\n"),
      whenArcDeleted=lambda i, j: self.bufferize(f"Arc-- ({i}->{j})\n"),
    )

    a = self.bn.add(self.var1)
    self.assertEqual(self.buffer0, f"Noeud++ a ({a})\n")
    b = self.bn.add(self.var2)
    self.assertEqual(self.buffer0, f"Noeud++ b ({b})\n")
    c = self.bn.add(self.var3)
    self.assertEqual(self.buffer0, f"Noeud++ c ({c})\n")

    self.bn.addArc(a, b)
    self.assertEqual(self.buffer0, f"Arc++ ({a}->{b})\n")
    self.bn.addArc(b, c)
    self.assertEqual(self.buffer0, f"Arc++ ({b}->{c})\n")

    self.assertRaises(gum.InvalidDirectedCycle, self.bn.addArc, c, a)

    self.buffer1 = ""
    self.bn.erase(b)
    self.assertEqual(self.buffer1, f"Arc-- ({a}->{b})\nArc-- ({b}->{c})\nNoeud-- {b}\n")

  def test2Listeners(self):
    self.bn.addStructureListener(whenNodeAdded=lambda i, s: self.bufferize(f"Node++ {s} ({i})\n"))
    self.bn.addStructureListener(whenNodeAdded=lambda i, s: self.bufferize(f"Noeud++ {s} ({i})\n"))

    self.buffer1 = ""
    a = self.bn.add(self.var1)
    self.assertTrue(f"Node++ a ({a})\n" in self.buffer1)
    self.assertTrue(f"Noeud++ a ({a})\n" in self.buffer1)


class TestOtherModelsListeners(pyAgrumTestCase):
  def setUp(self):
    self.events = []

  def testInfluenceDiagram(self):
    diag = gum.InfluenceDiagram()
    diag.addStructureListener(
      whenNodeAdded=lambda i, s: self.events.append(("node+", i, s)),
      whenNodeDeleted=lambda i: self.events.append(("node-", i)),
      whenArcAdded=lambda i, j: self.events.append(("arc+", i, j)),
      whenArcDeleted=lambda i, j: self.events.append(("arc-", i, j)),
    )
    c = diag.addChanceNode(gum.RangeVariable("c", "c", 2))
    d = diag.addDecisionNode(gum.RangeVariable("d", "d", 2))
    u = diag.addUtilityNode(gum.RangeVariable("u", "u", 1))
    diag.addArc(c, u)
    diag.addArc(d, u)
    diag.eraseArc(c, u)
    diag.erase(d)
    self.assertEqual(
      self.events,
      [
        ("node+", c, "c"),
        ("node+", d, "d"),
        ("node+", u, "u"),
        ("arc+", c, u),
        ("arc+", d, u),
        ("arc-", c, u),
        ("arc-", d, u),
        ("node-", d),
      ],
    )

  def testMarkovRandomField(self):
    mrf = gum.MarkovRandomField()
    mrf.addStructureListener(
      whenNodeAdded=lambda i, s: self.events.append(("node+", i, s)),
      whenNodeDeleted=lambda i: self.events.append(("node-", i)),
      whenEdgeAdded=lambda i, j: self.events.append(("edge+", min(i, j), max(i, j))),
      whenEdgeDeleted=lambda i, j: self.events.append(("edge-", min(i, j), max(i, j))),
    )
    a, b, c = (mrf.add(name, 2) for name in "abc")
    mrf.addFactor(["a", "b"])
    # the edge a-b is not signaled again when another factor is added
    mrf.addFactor(["b", "c"])
    mrf.eraseFactor(["a", "b"])
    mrf.erase("c")
    self.assertEqual(
      self.events,
      [
        ("node+", a, "a"),
        ("node+", b, "b"),
        ("node+", c, "c"),
        ("edge+", a, b),
        ("edge+", b, c),
        ("edge-", a, b),
        ("edge-", b, c),
        ("node-", c),
      ],
    )

  def testNoListenerIsANoOp(self):
    for model in (gum.BayesNet(), gum.InfluenceDiagram(), gum.MarkovRandomField()):
      with self.subTest(model=type(model).__name__):
        self.assertIsNone(model.addStructureListener())
        # nothing is connected: the model still works, and a listener added afterwards is notified
        events = []
        model.addStructureListener(whenNodeAdded=lambda i, name: events.append(name))
        model.add(gum.RangeVariable("a", "a", 2))
        self.assertEqual(events, ["a"])

  def testAddStructureListenerReturnsTheListener(self):
    for model, cls in (
      (gum.BayesNet(), gum.PythonBNListener),
      (gum.InfluenceDiagram(), gum.PythonBNListener),
      (gum.MarkovRandomField(), gum.PythonMRFListener),
    ):
      with self.subTest(model=type(model).__name__):
        events = []
        listener = model.addStructureListener(whenNodeAdded=lambda i, name: events.append(("added", name)))
        self.assertIsInstance(listener, cls)
        # the returned listener is the one kept by the model: a function set on it is called
        listener.setWhenNodeDeleted(lambda i: events.append(("deleted", i)))
        model.add(gum.RangeVariable("a", "a", 2))
        model.erase("a")
        self.assertEqual(events, [("added", "a"), ("deleted", 0)])

  def testDestructionOfTheModelIsNotNotified(self):
    for make, deleted in (
      (lambda: gum.fastBN("A->B->C"), "whenArcDeleted"),
      (lambda: gum.fastID("C->*D->$U"), "whenArcDeleted"),
      (lambda: gum.fastMRF("A--B--C"), "whenEdgeDeleted"),
    ):
      model = make()
      with self.subTest(model=type(model).__name__):
        events = []
        callbacks = {"whenNodeDeleted": lambda *ids: events.append(ids), deleted: lambda *ids: events.append(ids)}
        listener = model.addStructureListener(**callbacks)  # outlives the model
        ref = weakref.ref(model)
        del model
        gc.collect()
        self.assertIsNone(ref())
        self.assertEqual(events, [])
        del listener

  def testListenerReferringToTheModelIsCollected(self):
    class Observer:
      def __init__(self, model):
        self.model = model
        self.names = []
        model.addStructureListener(whenNodeAdded=self.added)

      def added(self, i, name):
        self.names.append(name)

    for cls in (gum.BayesNet, gum.InfluenceDiagram, gum.MarkovRandomField):
      with self.subTest(model=cls.__name__):
        model = cls()
        observer = Observer(model)
        model.add(gum.RangeVariable("a", "a", 2))
        self.assertEqual(observer.names, ["a"])
        # model -> listener -> callback (bound method) -> observer -> model: a cycle seen by the garbage collector
        ref = weakref.ref(model)
        del model, observer
        gc.collect()
        self.assertIsNone(ref())


class TestListenerCallbacks(pyAgrumTestCase):
  # an exception raised by a callback cannot go through the C++ code which notified the listener: it is
  # reported by sys.unraisablehook and must not leave a Python exception set (SystemError afterwards)
  def setUp(self):
    self.reported = []
    self._hook = sys.unraisablehook
    sys.unraisablehook = lambda unraisable: self.reported.append(unraisable.exc_type)

  def tearDown(self):
    sys.unraisablehook = self._hook

  @staticmethod
  def _raise(*args):
    raise ValueError("raised by the callback")

  def testPythonLoadListenerIsDeprecated(self):
    # deprecated after 3.4.0: only a creation from Python warns, not the listeners of the loading functions
    with self.assertWarns(DeprecationWarning):
      gum.PythonLoadListener()
    with warnings.catch_warnings():
      warnings.simplefilter("error", DeprecationWarning)
      gum.loadBN(self.agrumSrcDir("alarm.bif"), listeners=[lambda pct: None])

  def testRaisingStructureCallback(self):
    bn = gum.BayesNet()
    bn.addStructureListener(whenNodeAdded=self._raise)
    bn.add(gum.RangeVariable("a", "a", 2))
    bn.add(gum.RangeVariable("b", "b", 2))
    self.assertEqual(bn.size(), 2)
    self.assertEqual(self.reported, [ValueError, ValueError])

  def testRaisingApproximationCallback(self):
    ie = gum.GibbsSampling(gum.fastBN("A->B->C"))
    # no stop on epsilon: the progress is notified every 100 iterations
    ie.setMaxIter(1000)
    ie.setEpsilon(1e-9)
    ie.setMinEpsilonRate(1e-12)
    ie.setBurnIn(10)
    ie.setVerbosity(True)
    messages = []
    listener = gum.PythonApproximationListener(ie)
    listener.setWhenProgress(self._raise)
    listener.setWhenStop(messages.append)
    ie.listener = listener
    ie.makeInference()
    self.assertEqual(messages, [ie.messageApproximationScheme()])
    self.assertGreater(len(self.reported), 0)
    self.assertTrue(all(exc is ValueError for exc in self.reported))

  def testApproximationListenerTakesTheAlgorithm(self):
    for ie in (gum.GibbsSampling(gum.fastBN("A->B")), gum.LoopyBeliefPropagation(gum.fastBN("A->B"))):
      with self.subTest(algorithm=type(ie).__name__):
        messages = []
        listener = gum.PythonApproximationListener(ie)
        listener.setWhenStop(messages.append)
        ie.makeInference()
        self.assertEqual(messages, [ie.messageApproximationScheme()])

  def testNonCallableIsRefused(self):
    ie = gum.GibbsSampling(gum.fastBN("A->B"))
    listener = gum.PythonApproximationListener(ie)
    with self.assertRaises(gum.InvalidArgument):
      listener.setWhenStop(42)
    with self.assertRaises(gum.InvalidArgument):
      gum.BayesNet().addStructureListener(whenNodeAdded=42)

  def testLoadListenerKeepsNoReference(self):
    progress = []
    listener = progress.append
    before = sys.getrefcount(listener)
    bn = gum.loadBN(self.agrumSrcDir("alarm.bif"), listeners=[listener])
    self.assertEqual(bn.size(), 37)
    self.assertGreater(len(progress), 0)
    self.assertEqual(sys.getrefcount(listener), before)

    with tempfile.TemporaryDirectory() as tmp:
      mrfFile = os.path.join(tmp, "mrf.uai")
      gum.fastMRF("A--B;B--C").saveUAI(mrfFile)
      progress.clear()
      mrf = gum.loadMRF(mrfFile, listeners=[listener])
    self.assertEqual(mrf.size(), 3)
    self.assertGreater(len(progress), 0)
    self.assertEqual(sys.getrefcount(listener), before)

  def testNonCallableLoadListenerIsRefused(self):
    with self.assertRaises(gum.InvalidArgument):
      gum.loadBN(self.agrumSrcDir("alarm.bif"), listeners=[print, 42])
    with self.assertRaises(gum.InvalidArgument):
      gum.loadBN(self.agrumSrcDir("alarm.bif"), listeners=42)

  def testUnreadableSequenceOfLoadListenersIsRefused(self):
    class BadSequence:
      def __getitem__(self, i):
        return print

      def __len__(self):
        raise RuntimeError("no length")

    with self.assertRaises(gum.InvalidArgument):
      gum.loadBN(self.agrumSrcDir("alarm.bif"), listeners=BadSequence())
    # no Python error is left pending
    gum.loadBN(self.agrumSrcDir("alarm.bif"), listeners=[])


ts = unittest.TestSuite()
addTests(ts, TestMessagesSetting)
addTests(ts, TestListeners)
addTests(ts, TestOtherModelsListeners)
addTests(ts, TestListenerCallbacks)
