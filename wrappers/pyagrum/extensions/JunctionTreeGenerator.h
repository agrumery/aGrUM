/****************************************************************************
 *   This file is part of the aGrUM/pyAgrum library.                        *
 *                                                                          *
 *   Copyright (c) 2005-2026 by                                             *
 *       - Pierre-Henri WUILLEMIN(_at_LIP6)                                 *
 *       - Christophe GONZALES(_at_AMU)                                     *
 *                                                                          *
 *   The aGrUM/pyAgrum library is free software; you can redistribute it    *
 *   and/or modify it under the terms of either :                           *
 *                                                                          *
 *    - the GNU Lesser General Public License as published by               *
 *      the Free Software Foundation, either version 3 of the License,      *
 *      or (at your option) any later version,                              *
 *    - the MIT license (MIT),                                              *
 *    - or both in dual license, as here.                                   *
 *                                                                          *
 *   (see https://agrum.gitlab.io/articles/dual-licenses-lgplv3mit.html)    *
 *                                                                          *
 *   This aGrUM/pyAgrum library is distributed in the hope that it will be  *
 *   useful, but WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,          *
 *   INCLUDING BUT NOT LIMITED TO THE WARRANTIES MERCHANTABILITY or FITNESS *
 *   FOR A PARTICULAR PURPOSE  AND NONINFRINGEMENT. IN NO EVENT SHALL THE   *
 *   AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER *
 *   LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE,        *
 *   ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR  *
 *   OTHER DEALINGS IN THE SOFTWARE.                                        *
 *                                                                          *
 *   See LICENCES for more details.                                         *
 *                                                                          *
 *   SPDX-FileCopyrightText: Copyright 2005-2026                            *
 *       - Pierre-Henri WUILLEMIN(_at_LIP6)                                 *
 *       - Christophe GONZALES(_at_AMU)                                     *
 *   SPDX-License-Identifier: LGPL-3.0-or-later OR MIT                      *
 *                                                                          *
 *   Contact  : info_at_agrum_dot_org                                       *
 *   homepage : http://agrum.gitlab.io                                      *
 *   gitlab   : https://gitlab.com/agrumery/agrum                           *
 *                                                                          *
 ****************************************************************************/

/**
 * @file
 * @brief This file contains definition for a Junction Tree Generator
 *
 * @author Pierre-Henri WUILLEMIN
 */
#include <memory>
#include <vector>

#include <agrum/config.h>

#include <agrum/base/graphs/algorithms/binaryJoinTreeConverterDefault.h>
#include <agrum/base/graphs/algorithms/triangulations/defaultTriangulation.h>
#include <agrum/base/graphs/algorithms/triangulations/junctionTreeStrategies/defaultJunctionTreeStrategy.h>
#include <agrum/base/graphs/algorithms/triangulations/partialOrderedTriangulation.h>
#include <agrum/base/graphs/graphElements.h>
#include <agrum/base/graphs/undiGraph.h>
#include <agrum/BN/BayesNet.h>
#include <agrum/MRF/MarkovRandomField.h>

class JunctionTreeGenerator {
  public:
  gum::JunctionTree junctionTree(const gum::UndiGraph& g, PyObject* partial_order = nullptr) const {
    return junctionTree_(g, partialOrderOfIds_(partial_order));
  }

  gum::JunctionTree junctionTree(const gum::DAG& dag, PyObject* partial_order = nullptr) const {
    return junctionTree_(dag.moralGraph(), partialOrderOfIds_(partial_order));
  }

  gum::JunctionTree junctionTree(const gum::BayesNet< double >& bn,
                                 PyObject*                      partial_order = nullptr) const {
    return junctionTree_(bn.moralGraph(),
                         partialOrderOfModel_(partial_order, bn.variableNodeMap()),
                         domainSizes_(bn));
  }

  gum::JunctionTree junctionTree(const gum::MarkovRandomField< double >& mrf,
                                 PyObject* partial_order = nullptr) const {
    return junctionTree_(mrf.graph(),
                         partialOrderOfModel_(partial_order, mrf.variableNodeMap()),
                         domainSizes_(mrf));
  }

  std::vector< gum::NodeId > eliminationOrder(const gum::UndiGraph& g,
                                              PyObject*             partial_order = nullptr) const {
    return eliminationOrder_(g, partialOrderOfIds_(partial_order));
  }

  std::vector< gum::NodeId > eliminationOrder(const gum::DAG& dag,
                                              PyObject*       partial_order = nullptr) const {
    return eliminationOrder_(dag.moralGraph(), partialOrderOfIds_(partial_order));
  }

  std::vector< gum::NodeId > eliminationOrder(const gum::BayesNet< double >& bn,
                                              PyObject* partial_order = nullptr) const {
    return eliminationOrder_(bn.moralGraph(),
                             partialOrderOfModel_(partial_order, bn.variableNodeMap()),
                             domainSizes_(bn));
  }

  std::vector< gum::NodeId > eliminationOrder(const gum::MarkovRandomField< double >& mrf,
                                              PyObject* partial_order = nullptr) const {
    return eliminationOrder_(mrf.graph(),
                             partialOrderOfModel_(partial_order, mrf.variableNodeMap()),
                             domainSizes_(mrf));
  }

  gum::JunctionTree binaryJoinTree(const gum::UndiGraph& g,
                                   PyObject*             partial_order = nullptr) const {
    return binaryJoinTree_(g, partialOrderOfIds_(partial_order));
  }

  gum::JunctionTree binaryJoinTree(const gum::DAG& dag, PyObject* partial_order = nullptr) const {
    return binaryJoinTree_(dag.moralGraph(), partialOrderOfIds_(partial_order));
  }

  gum::JunctionTree binaryJoinTree(const gum::BayesNet< double >& bn,
                                   PyObject*                      partial_order = nullptr) const {
    return binaryJoinTree_(bn.moralGraph(),
                           partialOrderOfModel_(partial_order, bn.variableNodeMap()),
                           domainSizes_(bn));
  }

  gum::JunctionTree binaryJoinTree(const gum::MarkovRandomField< double >& mrf,
                                   PyObject* partial_order = nullptr) const {
    return binaryJoinTree_(mrf.graph(),
                           partialOrderOfModel_(partial_order, mrf.variableNodeMap()),
                           domainSizes_(mrf));
  }

  private:
  gum::JunctionTree junctionTree_(const gum::UndiGraph&            g,
                                  const gum::List< gum::NodeSet >& partial_order,
                                  gum::NodeProperty< gum::Size >   mods
                                  = gum::NodeProperty< gum::Size >()) const {
    if (mods.size() == 0) { mods = g.nodesPropertyFromVal(static_cast< gum::Size >(2)); }
    gum::StaticTriangulation* triangulation;
    if (partial_order.size() == 0) {
      triangulation = new gum::DefaultTriangulation(&g, &mods);
    } else {
      triangulation = new gum::PartialOrderedTriangulation(&g, &mods, &partial_order);
    }
    gum::DefaultJunctionTreeStrategy strategy;
    strategy.setTriangulation(triangulation);
    auto res = strategy.junctionTree();
    delete (triangulation);
    return res;
  }

  gum::JunctionTree binaryJoinTree_(const gum::UndiGraph&            g,
                                    const gum::List< gum::NodeSet >& partial_order,
                                    gum::NodeProperty< gum::Size >   mods
                                    = gum::NodeProperty< gum::Size >()) const {
    gum::BinaryJoinTreeConverterDefault bjtc;
    gum::NodeSet                        emptyset;
    if (mods.size() == 0) { mods = g.nodesPropertyFromVal(static_cast< gum::Size >(2)); }

    return bjtc.convert(junctionTree_(g, partial_order, mods), mods, emptyset);
  }

  // returned by value: the order is owned by the triangulation, destroyed on exit
  std::vector< gum::NodeId > eliminationOrder_(const gum::UndiGraph&            g,
                                               const gum::List< gum::NodeSet >& partial_order,
                                               gum::NodeProperty< gum::Size >   mods
                                               = gum::NodeProperty< gum::Size >()) const {
    if (mods.size() == 0) { mods = g.nodesPropertyFromVal(static_cast< gum::Size >(2)); }
    std::unique_ptr< gum::StaticTriangulation > triangulation;
    if (partial_order.size() == 0) {
      triangulation = std::make_unique< gum::DefaultTriangulation >(&g, &mods);
    } else {
      triangulation
          = std::make_unique< gum::PartialOrderedTriangulation >(&g, &mods, &partial_order);
    }
    return triangulation->eliminationOrder();
  }

  // the domain sizes of the variables of a model (BayesNet or MarkovRandomField)
  template < typename MODEL >
  static gum::NodeProperty< gum::Size > domainSizes_(const MODEL& model) {
    gum::NodeProperty< gum::Size > mods;
    for (const auto node: model.nodes())
      mods.insert(node, model.variable(node).domainSize());
    return mods;
  }

  // a partial order given as an iterable of sets of nodes; readSet fills a NodeSet from one of them
  template < typename READ_SET >
  static gum::List< gum::NodeSet > translatePartialOrder_(PyObject* p, READ_SET readSet) {
    gum::List< gum::NodeSet > res;
    if (p == nullptr) return res;

    PyAgrumHelper::PyOwnedRef iter(PyObject_GetIter(p));
    if (iter.get() == nullptr) {
      GUM_ERROR(gum::InvalidArgument, "The partial order is not a sequence of sets of nodes")
    }
    while (PyObject* next = PyIter_Next(iter.get())) {
      PyAgrumHelper::PyOwnedRef item(next);
      gum::NodeSet              set;
      readSet(set, item.get());
      res.insert(set);
    }
    if (PyErr_Occurred()) throw PythonErrorAlreadySet();   // the iteration raised
    return res;
  }

  // for a graph: the nodes are given by their ids
  static gum::List< gum::NodeSet > partialOrderOfIds_(PyObject* p) {
    return translatePartialOrder_(p, [](gum::NodeSet& set, PyObject* nodes) {
      PyAgrumHelper::populateNodeSetFromIntOrPySequenceOfInt(set, nodes);
    });
  }

  // for a model: the nodes are given by their ids or their names
  static gum::List< gum::NodeSet > partialOrderOfModel_(PyObject*                   p,
                                                        const gum::VariableNodeMap& names) {
    return translatePartialOrder_(p, [&names](gum::NodeSet& set, PyObject* nodes) {
      PyAgrumHelper::populateNodeSetFromPySequenceOfIntOrString(set, nodes, names);
    });
  }
};
