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

#pragma once


/**
 * @file
 * @brief  Interface-like class encapsulating basic functionalities for a
 *DAGModel.
 *
 * @author Lionel TORTI and Pierre-Henri WUILLEMIN(_at_LIP6)
 */

#include <agrum/base/graphicalModels/DAGmodel.h>

#include <agrum/base/core/math/math_utils.h>

namespace gum {
  INLINE
  const DAG& DAGmodel::internalDag() const { return dag_; }

  INLINE
  DAG DAGmodel::dag() const {
    DAG g = dag_;
    _nameNodes_(g);
    return g;
  }

  INLINE
  Size DAGmodel::size() const { return dag_.size(); }

  INLINE
  Size DAGmodel::sizeArcs() const { return dag_.sizeArcs(); }

  INLINE const ArcSet& DAGmodel::arcs() const { return dag_.arcs(); }

  INLINE bool DAGmodel::existsArc(const NodeId tail, const NodeId head) const {
    return dag_.existsArc(tail, head);
  }

  INLINE bool DAGmodel::existsArc(std::string_view nametail, std::string_view namehead) const {
    // the names of the model: in a fragment, idFromName only knows the installed nodes
    const auto& names = variableNodeMap();
    return existsArc(names.idFromName(nametail), names.idFromName(namehead));
  }

  INLINE void DAGmodel::_checkNodeExists_(NodeId id) const {
    if (!dag_.exists(id)) GUM_ERROR(NotFound, "No node with id " << id << " in the model")
  }

  // the arc part of the DAG stores no entry for a node without parents (or children): an empty
  // result is the only case where the node may not exist, hence the only one to check
  INLINE const NodeSet& DAGmodel::parents(const NodeId id) const {
    const NodeSet& res = dag_.parents(id);
    if (res.empty()) _checkNodeExists_(id);
    return res;
  }

  // idFromName already checks that the node exists
  INLINE const NodeSet& DAGmodel::parents(std::string_view name) const {
    return dag_.parents(idFromName(name));
  }

  INLINE NodeSet DAGmodel::family(const NodeId id) const {
    _checkNodeExists_(id);
    return dag_.family(id);
  }

  INLINE NodeSet DAGmodel::family(std::string_view name) const {
    return dag_.family(idFromName(name));
  }

  INLINE const NodeSet& DAGmodel::children(const NodeId id) const {
    const NodeSet& res = dag_.children(id);
    if (res.empty()) _checkNodeExists_(id);
    return res;
  }

  INLINE const NodeSet& DAGmodel::children(std::string_view name) const {
    return dag_.children(idFromName(name));
  }

  INLINE NodeSet DAGmodel::children(const NodeSet& ids) const {
    for (const auto id: ids)
      _checkNodeExists_(id);
    return dag_.children(ids);
  }

  // nodeset already checks that the nodes exist
  INLINE NodeSet DAGmodel::children(const std::vector< std::string >& names) const {
    return dag_.children(nodeset(names));
  }

  INLINE NodeSet DAGmodel::parents(const NodeSet& ids) const {
    for (const auto id: ids)
      _checkNodeExists_(id);
    return dag_.parents(ids);
  }

  // nodeset already checks that the nodes exist
  INLINE NodeSet DAGmodel::parents(const std::vector< std::string >& names) const {
    return dag_.parents(nodeset(names));
  }

  INLINE bool DAGmodel::exists(NodeId node) const { return dag_.exists(node); }

  INLINE bool DAGmodel::exists(std::string_view name) const {
    // in a fragment, the model has names of nodes which are not installed
    const auto& names = variableNodeMap();
    return names.exists(name) && exists(names.idFromName(name));
  }

  INLINE const NodeGraphPart& DAGmodel::nodes() const {
    return static_cast< const NodeGraphPart& >(dag_);
  }

  INLINE Sequence< NodeId > DAGmodel::topologicalOrder() const { return dag_.topologicalOrder(); }

  INLINE NodeProperty< NodeId > DAGmodel::connectedComponents() const {
    return dag_.connectedComponents();
  }

  INLINE NodeSet DAGmodel::descendants(const NodeId id) const {
    auto res = dag_.descendants(id);
    if (res.empty()) _checkNodeExists_(id);
    return res;
  }

  INLINE NodeSet DAGmodel::descendants(std::string_view name) const {
    return dag_.descendants(idFromName(name));
  }

  INLINE NodeSet DAGmodel::ancestors(const NodeId id) const {
    auto res = dag_.ancestors(id);
    if (res.empty()) _checkNodeExists_(id);
    return res;
  }

  INLINE NodeSet DAGmodel::ancestors(std::string_view name) const {
    return dag_.ancestors(idFromName(name));
  }

  INLINE UndiGraph
      DAGmodel::moralizedAncestralGraph(const std::vector< std::string >& nodenames) const {
    return moralizedAncestralGraph(nodeset(nodenames));
  }

  INLINE UndiGraph DAGmodel::moralizedAncestralGraph(const NodeSet& nodes) const {
    auto g = dag_.moralizedAncestralGraph(nodes);
    _nameNodes_(g);
    return g;
  }

  INLINE bool DAGmodel::isIndependent(NodeId X, NodeId Y, const NodeSet& Z) const {
    return dag_.dSeparation(X, Y, Z);
  }

  INLINE bool DAGmodel::isIndependent(const NodeSet& X, const NodeSet& Y, const NodeSet& Z) const {
    return dag_.dSeparation(X, Y, Z);
  }

  INLINE NodeSet DAGmodel::minimalCondSet(NodeId target, const NodeSet& soids) const {
    return dag_.minimalCondSet(target, soids);
  }

  INLINE NodeSet DAGmodel::minimalCondSet(const NodeSet& targets, const NodeSet& soids) const {
    return dag_.minimalCondSet(targets, soids);
  }

  INLINE NodeSet DAGmodel::minimalCondSet(std::string_view                  target,
                                          const std::vector< std::string >& soids) const {
    return dag_.minimalCondSet(idFromName(target), nodeset(soids));
  }

  INLINE NodeSet DAGmodel::minimalCondSet(const std::vector< std::string >& targets,
                                          const std::vector< std::string >& soids) const {
    return dag_.minimalCondSet(nodeset(targets), nodeset(soids));
  }

  INLINE bool DAGmodel::isIndependent(std::string_view                  Xname,
                                      std::string_view                  Yname,
                                      const std::vector< std::string >& Znames) const {
    return isIndependent(idFromName(Xname), idFromName(Yname), nodeset(Znames));
  }

  INLINE bool DAGmodel::isIndependent(const std::vector< std::string >& Xnames,
                                      const std::vector< std::string >& Ynames,
                                      const std::vector< std::string >& Znames) const {
    return isIndependent(nodeset(Xnames), nodeset(Ynames), nodeset(Znames));
  }

} /* namespace gum */
