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


class JunctionTreeTestCase(pyAgrumTestCase):
  def setUp(self):
    self.bn = gum.BayesNet()

    self.c, self.r = [self.bn.add(gum.LabelizedVariable(name, name, 2)) for name in ["c", "r"]]
    self.s, self.w = [
      self.bn.add(gum.LabelizedVariable(name, name, 0).addLabel("no").addLabel("yes")) for name in ["s", "w"]
    ]

    for link in [(self.c, self.s), (self.c, self.r), (self.s, self.w), (self.r, self.w)]:
      self.bn.addArc(*link)

    self.bn.cpt(self.c)[:] = [0.5, 0.5]
    self.bn.cpt(self.s)[:] = [[0.5, 0.5], [0.9, 0.1]]
    self.bn.cpt(self.r)[:] = [[0.8, 0.2], [0.2, 0.8]]
    self.bn.cpt(self.w)[0, 0, :] = [1, 0]
    self.bn.cpt(self.w)[0, 1, :] = [0.1, 0.9]
    self.bn.cpt(self.w)[1, 0, :] = [0.1, 0.9]
    self.bn.cpt(self.w)[1, 1, :] = [0.01, 0.99]

    self.ie = gum.LazyPropagation(self.bn)
    self.jt = self.ie.junctionTree()


class TopologyFeatureTestCase(JunctionTreeTestCase):
  def testSimple(self):
    self.assertEqual(len(self.jt.nodes()), 2)
    self.assertEqual(len(self.jt.edges()), 1)
    self.assertEqual(self.jt.clique(0).union(self.jt.clique(1)), set([0, 1, 2, 3]))
    self.assertTrue(
      self.jt.clique(0).intersection(self.jt.clique(1)) == set([1, 2])
      or self.jt.clique(0).intersection(self.jt.clique(1)) == set([0, 3])
    )
    self.assertTrue(self.jt.separator(0, 1) == set([1, 2]) or self.jt.separator(0, 1) == set([0, 3]))

  def testUnorientedGraph(self):
    self.assertEqual(self.jt.neighbours(0), {1})
    self.assertEqual(self.jt.neighbours(1), {0})


class JunctionTreeGeneratorTestCase(pyAgrumTestCase):
  def testSimpleGraph(self):
    g = gum.UndiGraph()
    g.addNode()
    g.addNode()
    g.addEdge(0, 1)

    jtg = gum.JunctionTreeGenerator()
    jt = jtg.junctionTree(g)

    self.assertEqual(jt.size(), 1)
    self.assertEqual(jt.clique(0), {0, 1})

    jtg = gum.JunctionTreeGenerator()
    bjt = jtg.binaryJoinTree(g)

    self.assertEqual(bjt.size(), 1)
    self.assertEqual(bjt.clique(0), {0, 1})

  def testSimpleBN(self):
    bn = gum.BayesNet()
    c, r = [bn.add(gum.LabelizedVariable(name, name, 2)) for name in ["c", "r"]]
    bn.addArc(c, r)

    jtg = gum.JunctionTreeGenerator()
    jt = jtg.junctionTree(bn)

    self.assertEqual(jt.size(), 1)
    self.assertEqual(jt.clique(0), {0, 1})

    jtg = gum.JunctionTreeGenerator()
    bjt = jtg.binaryJoinTree(bn)

    self.assertEqual(bjt.size(), 1)
    self.assertEqual(bjt.clique(0), {0, 1})

  def testGetJT(self):
    # a junction tree does not know its model: its nodes are labelled by the names of the variables of the model
    # given to getJT, by their ids without model
    import pyagrum.lib.notebook as gnb

    bn = gum.fastBN("A->B->C;A->C")  # a single clique {A, B, C}
    for jt in (gum.LazyPropagation(bn).junctionTree(), gum.JunctionTreeGenerator().junctionTree(bn)):
      self.assertIn(":A,B,C", gnb.getJT(jt, model=bn).to_string())  # no rendering: graphviz is not needed
      self.assertIn(":0,1,2", gnb.getJT(jt).to_string())

  def testMarkovRandomField(self):
    mrf = gum.fastMRF("A--B--C;C--D;D--E--A")
    jtg = gum.JunctionTreeGenerator()
    graph = mrf.graph()

    self.assertEqual(sorted(jtg.eliminationOrder(mrf)), sorted(mrf.nodes()))
    self.assertEqual(jtg.eliminationOrder(mrf), jtg.eliminationOrder(graph))  # all the domain sizes are 2
    bjt = jtg.binaryJoinTree(mrf)
    self.assertEqual(set().union(*(bjt.clique(c) for c in bjt.nodes())), mrf.nodes())
    self.assertTrue(all(len(bjt.neighbours(c)) <= 3 for c in bjt.nodes()))

  def testPartialOrderByNamesOrIds(self):
    bn = gum.fastBN("A->B->C;C->D;D->E;A->E")
    mrf = gum.fastMRF("A--B--C;C--D;D--E--A")
    jtg = gum.JunctionTreeGenerator()
    for model in (bn, mrf):
      with self.subTest(model=type(model).__name__):
        first = {model.idFromName("D"), model.idFromName("E")}
        for po in ([["D", "E"], ["A", "B", "C"]], [{"D", model.idFromName("E")}, {"A", "B", "C"}]):
          order = jtg.eliminationOrder(model, po)
          self.assertEqual(set(order[:2]), first)
          jt = jtg.junctionTree(model, po)
          self.assertEqual(set().union(*(jt.clique(c) for c in jt.nodes())), model.nodes())
          jtg.binaryJoinTree(model, po)

        self.assertRaises(gum.NotFound, jtg.eliminationOrder, model, [["D", "E"], ["A", "B", "Z"]])
        self.assertRaises(gum.NotFound, jtg.eliminationOrder, model, [["D", "E"]])

    # a graph has no names: ids only
    self.assertRaises(gum.InvalidArgument, jtg.eliminationOrder, mrf.graph(), [["D", "E"], ["A", "B", "C"]])
    self.assertRaises(gum.InvalidArgument, jtg.eliminationOrder, mrf.graph(), 3)

  def testEraseEdgeOfACliqueGraph(self):
    for byEdge in (False, True):
      cg = gum.CliqueGraph()
      c1, c2 = cg.addNode({0, 1}), cg.addNode({1, 2})
      cg.addEdge(c1, c2)
      if byEdge:
        cg.eraseEdge(gum.Edge(c1, c2))
      else:
        cg.eraseEdge(c1, c2)
      self.assertEqual(cg.sizeEdges(), 0)


class VariableEliminationJunctionTreeTestCase(pyAgrumTestCase):
  def testJunctionTreeByIdOrName(self):
    bn = gum.fastBN("A->B->C;D->C;E")
    ie = gum.VariableElimination(bn)

    def cliques(jt):
      return sorted(sorted(bn.variable(n).name() for n in jt.clique(c)) for c in jt.nodes())

    byId = cliques(ie.junctionTree(bn.idFromName("C")))
    byName = cliques(ie.junctionTree("C"))
    self.assertEqual(byId, byName)
    self.assertEqual(byName, [["A", "B"], ["B", "C", "D"]])

    self.assertRaises(gum.NotFound, ie.junctionTree, "absent")
    self.assertRaises(gum.NotFound, ie.junctionTree, 99)

  def testJunctionTreeIsACopy(self):
    # the engines delete and rebuild their tree: the returned tree must not follow (nor dangle)
    bn = gum.fastBN("A->B->C;D->C;E->F->G;C->G")

    def cliques(jt):
      return sorted(sorted(jt.clique(c)) for c in jt.nodes())

    ve = gum.VariableElimination(bn)
    jt = ve.junctionTree("C")
    before = cliques(jt)
    ve.posterior("G")
    self.assertEqual(cliques(jt), before)

    for engine in (gum.LazyPropagation(bn), gum.ShaferShenoyInference(bn)):
      for method in ("junctionTree", "joinTree"):
        jt = getattr(engine, method)()
        before = cliques(jt)
        engine.setEvidence({"A": 1})
        engine.addTarget("G")
        engine.makeInference()
        self.assertEqual(cliques(jt), before)
        engine.eraseAllEvidence()
        engine.eraseAllTargets()

    mrf = gum.fastMRF("A--B--C;C--D;D--E--F")
    engine = gum.ShaferShenoyMRFInference(mrf)
    jt = engine.junctionTree()
    before = cliques(jt)
    engine.setEvidence({"A": 1})
    engine.addTarget("F")
    engine.makeInference()
    self.assertEqual(cliques(jt), before)


ts = unittest.TestSuite()
addTests(ts, TopologyFeatureTestCase)
addTests(ts, JunctionTreeGeneratorTestCase)
addTests(ts, VariableEliminationJunctionTreeTestCase)
