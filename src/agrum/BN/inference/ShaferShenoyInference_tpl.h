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
 * @brief Implementation of Shafer-Shenoy's propagation for inference in
 * Bayesian networks.
 *
 * @author Christophe GONZALES(_at_AMU) and Pierre-Henri WUILLEMIN(_at_LIP6)
 */

#include <limits>

#include <agrum/base/graphicalModels/inference/junctionTreeRoots.h>
#include <agrum/BN/inference/ShaferShenoyInference.h>   // to ease IDE parser
#ifndef DOXYGEN_SHOULD_SKIP_THIS
#  include <algorithm>

#  include <agrum/base/graphs/algorithms/binaryJoinTreeConverterDefault.h>
#  include <agrum/base/multidim/instantiation.h>
#  include <agrum/base/multidim/utils/operators/multiDimCombineAndProjectDefault.h>
#  include <agrum/base/multidim/utils/operators/multiDimProjection.h>
#  include <agrum/BN/algorithms/barrenNodesFinder.h>
#  include <agrum/BN/algorithms/BayesBall.h>

namespace gum {
  // default constructor
  template < GUM_Numeric GUM_SCALAR >
  ShaferShenoyInference< GUM_SCALAR >::ShaferShenoyInference(const IBayesNet< GUM_SCALAR >* BN,
                                                             FindBarrenNodesType barren_type,
                                                             bool use_binary_join_tree) :
      JointTargetedInference< GUM_SCALAR >(BN), EvidenceInference< GUM_SCALAR >(BN),
      _use_binary_join_tree_(use_binary_join_tree) {
    // sets the barren nodes finding algorithm
    setFindBarrenNodesType(barren_type);

    // create a default triangulation (the user can change it afterwards)
    _triangulation_ = new DefaultTriangulation;

    // for debugging purposes
    GUM_CONSTRUCTOR(ShaferShenoyInference);
  }

  // deprecated constructor: the relevant tensors finder type is ignored
  template < GUM_Numeric GUM_SCALAR >
  ShaferShenoyInference< GUM_SCALAR >::ShaferShenoyInference(const IBayesNet< GUM_SCALAR >* BN,
                                                             RelevantTensorsFinderType,
                                                             FindBarrenNodesType barren_type,
                                                             bool use_binary_join_tree) :
      ShaferShenoyInference(BN, barren_type, use_binary_join_tree) {}

  // destructor
  template < GUM_Numeric GUM_SCALAR >
  ShaferShenoyInference< GUM_SCALAR >::~ShaferShenoyInference() {
    // remove all the tensors created during the last message passing
    for (const auto& pot: _arc_to_created_tensors_)
      delete pot.second;

    // remove all the tensors in _clique_ss_tensor_ that do not belong
    // to _clique_tensors_ : in this case, those tensors have been
    // created by combination of the corresponding list of tensors in
    // _clique_tensors_. In other words, the size of this list is strictly
    // greater than 1.
    for (auto pot: _clique_ss_tensor_) {
      if (_clique_tensors_[pot.first].size() > 1) delete pot.second;
    }

    for (auto potset: _clique_tensors_) {
      for (auto pot: potset.second)
        delete pot;
    }

    // remove all the posteriors computed
    for (const auto& pot: _target_posteriors_)
      delete pot.second;
    for (const auto& pot: _joint_target_posteriors_)
      delete pot.second;

    // remove the junction tree and the triangulation algorithm
    if (_JT_ != nullptr) delete _JT_;
    if (_junctionTree_ != nullptr) delete _junctionTree_;
    delete _triangulation_;

    // for debugging purposes
    GUM_DESTRUCTOR(ShaferShenoyInference);
  }

  /// set a new triangulation algorithm
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyInference< GUM_SCALAR >::setTriangulation(
      const Triangulation& new_triangulation) {
    delete _triangulation_;
    _triangulation_    = new_triangulation.newFactory();
    _is_new_jt_needed_ = true;
    this->setOutdatedStructureState_();
  }

  /// returns the current join tree used
  template < GUM_Numeric GUM_SCALAR >
  const JoinTree* ShaferShenoyInference< GUM_SCALAR >::joinTree() {
    if (_is_new_jt_needed_) _createNewJT_();

    return _JT_;
  }

  /// returns the current junction tree
  template < GUM_Numeric GUM_SCALAR >
  const JunctionTree* ShaferShenoyInference< GUM_SCALAR >::junctionTree() {
    if (_is_new_jt_needed_) _createNewJT_();

    return _junctionTree_;
  }

  /// does nothing: the d-separation analysis is always Bayes-Ball (deprecated)
  template < GUM_Numeric GUM_SCALAR >
  void
      ShaferShenoyInference< GUM_SCALAR >::setRelevantTensorsFinderType(RelevantTensorsFinderType) {
  }

  /// sets the operator for performing the projections
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyInference< GUM_SCALAR >::_setProjectionFunction_(
      Tensor< GUM_SCALAR > (*proj)(const Tensor< GUM_SCALAR >&, const gum::VariableSet&)) {
    _projection_op_ = proj;

    // indicate that all messages need be reconstructed to take into account
    // the change in of the projection operator
    _invalidateAllMessages_();
  }

  /// sets the operator for performing the combinations
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyInference< GUM_SCALAR >::_setCombinationFunction_(
      Tensor< GUM_SCALAR > (*comb)(const Tensor< GUM_SCALAR >&, const Tensor< GUM_SCALAR >&)) {
    _combination_op_ = comb;

    // indicate that all messages need be reconstructed to take into account
    // the change of the combination operator
    _invalidateAllMessages_();
  }

  /// remove all the messages and the tensors they created (the posteriors are kept)
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyInference< GUM_SCALAR >::_clearAllMessages_() {
    // remove all the messages computed
    for (auto& pot: _separator_tensors_)
      pot.second = nullptr;

    for (auto& mess_state: _message_states_)
      mess_state.second.computed = false;

    // remove all the created tensors kept on the arcs
    for (const auto& pot: _arc_to_created_tensors_)
      if (pot.second != nullptr) delete pot.second;
    _arc_to_created_tensors_.clear();
  }

  /// invalidate all messages, posteriors and created tensors
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyInference< GUM_SCALAR >::_invalidateAllMessages_() {
    _clearAllMessages_();

    // remove all the posteriors
    for (const auto& pot: _target_posteriors_)
      delete pot.second;
    _target_posteriors_.clear();
    for (const auto& pot: _joint_target_posteriors_)
      delete pot.second;
    _joint_target_posteriors_.clear();

    // indicate that new messages need be computed
    if (this->isInferenceReady() || this->isInferenceDone()) this->setOutdatedTensorsState_();
  }

  /// sets how we determine barren nodes
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyInference< GUM_SCALAR >::setFindBarrenNodesType(FindBarrenNodesType type) {
    if (type != _barren_nodes_type_) {
      // WARNING: if a new type is added here, method  _createJT_ should certainly
      // be updated as well, in particular its step 2.
      switch (type) {
        case FindBarrenNodesType::FIND_BARREN_NODES :
        case FindBarrenNodesType::FIND_NO_BARREN_NODES : break;

        default :
          GUM_ERROR(InvalidArgument,
                    "setFindBarrenNodesType for type " << (unsigned int)type
                                                       << " is not implemented yet");
      }

      _barren_nodes_type_ = type;

      // tensorly, we may need to reconstruct a junction tree
      this->setOutdatedStructureState_();
    }
  }

  /// fired when a new evidence is inserted
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyInference< GUM_SCALAR >::onEvidenceAdded_(const NodeId id, bool isHardEvidence) {
    _resetTheCombinations_();
    // if we have a new hard evidence, this modifies the undigraph over which
    // the join tree is created. This is also the case if id is not a node of
    // of the undigraph
    if (isHardEvidence || !_graph_.exists(id)) _is_new_jt_needed_ = true;
    else {
      try {
        _evidence_changes_.insert(id, EvidenceChangeType::EVIDENCE_ADDED);
      } catch (DuplicateElement const&) {
        // here, the evidence change already existed. This necessarily means
        // that the current saved change is an EVIDENCE_ERASED. So if we
        // erased the evidence and added some again, this corresponds to an
        // EVIDENCE_MODIFIED
        _evidence_changes_[id] = EvidenceChangeType::EVIDENCE_MODIFIED;
      }
    }
  }

  /// fired when an evidence is removed
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyInference< GUM_SCALAR >::onEvidenceErased_(const NodeId id,
                                                              bool         isHardEvidence) {
    _resetTheCombinations_();
    // if we delete a hard evidence, this modifies the undigraph over which
    // the join tree is created.
    if (isHardEvidence) _is_new_jt_needed_ = true;
    else {
      try {
        _evidence_changes_.insert(id, EvidenceChangeType::EVIDENCE_ERASED);
      } catch (DuplicateElement const&) {
        // here, the evidence change already existed and it is necessarily an
        // EVIDENCE_ADDED or an EVIDENCE_MODIFIED. So, if the evidence has
        // been added and is now erased, this is similar to not having created
        // it. If the evidence was only modified, it already existed in the
        // last inference and we should now indicate that it has been removed.
        if (_evidence_changes_[id] == EvidenceChangeType::EVIDENCE_ADDED)
          _evidence_changes_.erase(id);
        else _evidence_changes_[id] = EvidenceChangeType::EVIDENCE_ERASED;
      }
    }
  }

  /// fired when all the evidence are erased
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyInference< GUM_SCALAR >::onAllEvidenceErased_(bool has_hard_evidence) {
    _resetTheCombinations_();
    if (has_hard_evidence || !this->hardEvidenceNodes().empty()) _is_new_jt_needed_ = true;
    else {
      for (const auto node: this->softEvidenceNodes()) {
        try {
          _evidence_changes_.insert(node, EvidenceChangeType::EVIDENCE_ERASED);
        } catch (DuplicateElement const&) {
          // here, the evidence change already existed and it is necessarily an
          // EVIDENCE_ADDED or an EVIDENCE_MODIFIED. So, if the evidence has
          // been added and is now erased, this is similar to not having created
          // it. If the evidence was only modified, it already existed in the
          // last inference and we should now indicate that it has been removed.
          if (_evidence_changes_[node] == EvidenceChangeType::EVIDENCE_ADDED)
            _evidence_changes_.erase(node);
          else _evidence_changes_[node] = EvidenceChangeType::EVIDENCE_ERASED;
        }
      }
    }
  }

  /// fired when an evidence is changed
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyInference< GUM_SCALAR >::onEvidenceChanged_(const NodeId id,
                                                               bool         hasChangedSoftHard) {
    _resetTheCombinations_();
    if (hasChangedSoftHard) _is_new_jt_needed_ = true;
    else {
      try {
        _evidence_changes_.insert(id, EvidenceChangeType::EVIDENCE_MODIFIED);
      } catch (DuplicateElement const&) {
        // here, the evidence change already existed and it is necessarily an
        // EVIDENCE_ADDED. So we should keep this state to indicate that this
        // evidence is new w.r.t. the last inference
      }
    }
  }

  /// fired after a new Bayes net has been assigned to the engine
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyInference< GUM_SCALAR >::onModelChanged_(const GraphicalModel* bn) {
    _resetTheCombinations_();
  }

  /// fired by invalidateTensors()
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyInference< GUM_SCALAR >::onTensorsChanged_() {
    _resetTheCombinations_();
    // the products of the clique tensors, the CPTs projected on hard evidence, the messages and
    // the constants are computed from the former values of the CPTs
    _are_tensors_outdated_ = true;
    this->setOutdatedStructureState_();
  }

  /// fired after a new target is inserted
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyInference< GUM_SCALAR >::onMarginalTargetAdded_(const NodeId id) {
    // if the graph does not contain the node, either this is due to the fact that
    // the node has received a hard evidence or because it was d-separated from the
    // target nodes during the last inference. In the latter case, we should change
    // the graph, hence we should recompute the JT
    if (!_graph_.exists(id) && !_hard_ev_nodes_.contains(id)) { _is_new_jt_needed_ = true; }
  }

  /// fired before a target is removed
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyInference< GUM_SCALAR >::onMarginalTargetErased_(const NodeId id) {}

  /// fired after a new set target is inserted
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyInference< GUM_SCALAR >::onJointTargetAdded_(const NodeSet& set) {
    // if there is no current joint tree, obviously, we need one.
    if (_JT_ == nullptr) {
      _is_new_jt_needed_ = true;
      return;
    }

    // here, we will remove from set the nodes that received hard evidence and try
    // to find a clique in the current _JT_ that can contain the resulting set. If
    // we cannot find one, we must recompute the _JT_
    NodeId                       first_eliminated_node = std::numeric_limits< NodeId >::max();
    int                          elim_number           = std::numeric_limits< int >::max();
    const std::vector< NodeId >& JT_elim_order         = _triangulation_->eliminationOrder();
    NodeProperty< int >          elim_order(Size(JT_elim_order.size()));
    for (std::size_t i = std::size_t(0), size = JT_elim_order.size(); i < size; ++i)
      elim_order.insert(JT_elim_order[i], (int)i);
    NodeSet unobserved_set(set.size());
    for (const auto node: set) {
      if (!_graph_.exists(node)) {
        if (!_hard_ev_nodes_.contains(node)) {
          _is_new_jt_needed_ = true;
          return;
        }
      } else {
        unobserved_set.insert(node);
        if (elim_order[node] < elim_number) {
          elim_number           = elim_order[node];
          first_eliminated_node = node;
        }
      }
    }

    if (!unobserved_set.empty()) {
      // here, first_eliminated_node contains the first var (node or one of its
      // parents) eliminated => the clique created during its elimination
      // should contain all the nodes in unobserved_set
      const auto  clique_id = _node_to_clique_[first_eliminated_node];
      const auto& clique    = _JT_->clique(clique_id);
      for (const auto node: unobserved_set) {
        if (!clique.contains(node)) {
          _is_new_jt_needed_ = true;
          return;
        }
      }
    }
  }

  /// fired before a set target is removed
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyInference< GUM_SCALAR >::onJointTargetErased_(const NodeSet& set) {}

  /// fired after all the nodes of the BN are added as single targets
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyInference< GUM_SCALAR >::onAllMarginalTargetsAdded_() {
    for (const auto node: this->BN().internalDag()) {
      // if the graph does not contain the node, either this is due to the fact
      // that the node has received a hard evidence or because it was d-separated
      // from the target nodes during the last inference. In the latter case, we
      // should change the graph, hence we should recompute the JT
      if (!_graph_.exists(node) && !_hard_ev_nodes_.contains(node)) {
        _is_new_jt_needed_ = true;
        return;
      }
    }
  }

  /// fired before a all the single_targets are removed
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyInference< GUM_SCALAR >::onAllMarginalTargetsErased_() {}

  /// fired before a all the joint_targets are removed
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyInference< GUM_SCALAR >::onAllJointTargetsErased_() {}

  /// fired before a all the single and joint_targets are removed
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyInference< GUM_SCALAR >::onAllTargetsErased_() {}

  // check whether a new junction tree is really needed for the next inference
  template < GUM_Numeric GUM_SCALAR >
  bool ShaferShenoyInference< GUM_SCALAR >::_isNewJTNeeded_() const {
    // if we do not have a JT or if _new_jt_needed_ is set to true, then
    // we know that we need to create a new join tree
    if ((_JT_ == nullptr) || _is_new_jt_needed_) return true;

    // if some targets do not belong to the join tree and, consequently, to the
    // undirected graph that was used to construct the join tree, then we need
    // to create a new JT. This situation may occur if we constructed the
    // join tree after pruning irrelevant/barren nodes from the BN.
    // However, note that the nodes that received hard evidence do not belong to
    // the graph and, therefore, should not be taken into account
    const auto& hard_ev_nodes = this->hardEvidenceNodes();
    for (const auto node: this->targets()) {
      if (!_graph_.exists(node) && !hard_ev_nodes.exists(node)) return true;
    }

    // now, do the same for the joint targets
    const std::vector< NodeId >& JT_elim_order = _triangulation_->eliminationOrder();
    NodeProperty< int >          elim_order(Size(JT_elim_order.size()));
    for (std::size_t i = std::size_t(0), size = JT_elim_order.size(); i < size; ++i)
      elim_order.insert(JT_elim_order[i], (int)i);
    NodeSet unobserved_set;

    for (const auto& joint_target: this->jointTargets()) {
      // here, we need to check that at least one clique contains all the
      // nodes of the joint target.
      NodeId first_eliminated_node = std::numeric_limits< NodeId >::max();
      int    elim_number           = std::numeric_limits< int >::max();
      unobserved_set.clear();
      for (const auto node: joint_target) {
        if (!_graph_.exists(node)) {
          if (!hard_ev_nodes.exists(node)) return true;
        } else {
          unobserved_set.insert(node);
          if (elim_order[node] < elim_number) {
            elim_number           = elim_order[node];
            first_eliminated_node = node;
          }
        }
      }
      if (!unobserved_set.empty()) {
        // here, first_eliminated_node contains the first var (node or one of its
        // parents) eliminated => the clique created during its elimination
        // should contain all the nodes in unobserved_set
        const auto  clique_id = _node_to_clique_[first_eliminated_node];
        const auto& clique    = _JT_->clique(clique_id);
        for (const auto node: unobserved_set) {
          if (!clique.contains(node)) return true;
        }
      }
    }

    // if some new evidence have been added on nodes that do not belong
    // to _graph_, then we tensorly have to reconstruct the join tree
    for (const auto& change: _evidence_changes_) {
      if ((change.second == EvidenceChangeType::EVIDENCE_ADDED) && !_graph_.exists(change.first))
        return true;
    }

    // here, the current JT is exactly what we need for the next inference
    return false;
  }

  /// create a new junction tree as well as its related data structures
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyInference< GUM_SCALAR >::_createNewJT_() {
    // to create the JT, we first create the moral graph of the BN in the
    // following way in order to take into account the barren nodes and the
    // nodes that received evidence:
    // 1/ we create an undirected graph containing only the nodes and no edge
    // 2/ if we take into account barren nodes, remove them from the graph
    // 3/ if we take d-separation into account, remove the d-separated nodes
    // 4/ add edges so that each node and its parents in the BN form a clique
    // 5/ add edges so that joint targets form a clique of the moral graph
    // 6/ remove the nodes that received hard evidence (by step 4/, their
    //    parents are linked by edges, which is necessary for inference)
    //
    // At the end of step 6/, we have our moral graph and we can triangulate it
    // to get the new junction tree

    // 1/ create an undirected graph containing only the nodes and no edge
    const auto& bn = this->BN();
    _graph_.clear();
    for (const auto node: bn.internalDag())
      _graph_.addNodeWithId(node);

    // identify the target nodes
    NodeSet target_nodes = this->targets();
    for (const auto& nodeset: this->jointTargets()) {
      target_nodes += nodeset;
    }

    // 2/ if we wish to exploit barren nodes, we shall remove them from the
    // BN. To do so: we identify all the nodes that are not targets and have
    // received no evidence and such that their descendants are neither
    // targets nor evidence nodes. Such nodes can be safely discarded from
    // the BN without altering the inference output. With d-separation pruning (step 3/), this
    // step is useless: a requisite node is a target, an evidence node or one of their ancestors
    if (!_dsep_pruning_ && (this->nbrTargets() != bn.internalDag().size())
        && (_barren_nodes_type_ == FindBarrenNodesType::FIND_BARREN_NODES)) {
      // check that all the nodes are not targets, otherwise, there is no
      // barren node
      if (target_nodes.size() != bn.size()) {
        BarrenNodesFinder finder(&bn.internalDag());
        finder.setTargets(&target_nodes);

        NodeSet evidence_nodes(this->evidence().size());
        for (const auto& pair: this->evidence()) {
          evidence_nodes.insert(pair.first);
        }
        finder.setEvidence(&evidence_nodes);

        NodeSet barren_nodes = finder.barrenNodes();

        // remove the barren nodes from the moral graph
        for (const auto node: barren_nodes) {
          _graph_.eraseNode(node);
        }
      }
    }

    // 3/ if we wish to exploit d-separation, remove all the nodes that are
    // d-separated from our targets. Of course, if all the nodes are targets,
    // no need to perform a d-separation analysis
    _is_jt_pruned_ = _dsep_pruning_ && (this->nbrTargets() != bn.internalDag().size())
                  && BayesBall::eraseNonRequisiteNodes(bn.internalDag(),
                                                       target_nodes,
                                                       this->hardEvidenceNodes(),
                                                       this->softEvidenceNodes(),
                                                       _graph_);

    // 4/ add edges so that each node and its parents in the BN form a clique
    for (const auto node: _graph_) {
      const NodeSet& parents = bn.parents(node);
      for (auto iter1 = parents.cbegin(); iter1 != parents.cend(); ++iter1) {
        // before adding an edge between node and its parent, check that the
        // parent belongs to the graph. Actually, when d-separated nodes are
        // removed, it may be the case that the parents of hard evidence nodes
        // are removed. But the latter still exist in the graph.
        if (_graph_.existsNode(*iter1)) {
          _graph_.addEdge(*iter1, node);

          auto iter2 = iter1;
          for (++iter2; iter2 != parents.cend(); ++iter2) {
            // before adding an edge, check that both extremities belong to
            // the graph. Actually, when d-separated nodes are removed, it may
            // be the case that the parents of hard evidence nodes are removed.
            // But the latter still exist in the graph.
            if (_graph_.existsNode(*iter2)) _graph_.addEdge(*iter1, *iter2);
          }
        }
      }
    }

    // 5/ if there exist some joint targets, we shall add new edges
    // into the moral graph in order to ensure that there exists a clique
    // containing each joint
    for (const auto& nodeset: this->jointTargets()) {
      for (auto iter1 = nodeset.cbegin(); iter1 != nodeset.cend(); ++iter1) {
        auto iter2 = iter1;
        for (++iter2; iter2 != nodeset.cend(); ++iter2) {
          _graph_.addEdge(*iter1, *iter2);
        }
      }
    }

    // 6/ remove all the nodes that received hard evidence
    _hard_ev_nodes_ = this->hardEvidenceNodes();
    for (const auto node: _hard_ev_nodes_) {
      _graph_.eraseNode(node);
    }


    // now, we can compute the new junction tree. To speed-up computations
    // (essentially, those of a distribution phase), we construct from this
    // junction tree a binary join tree
    if (_JT_ != nullptr) delete _JT_;
    if (_junctionTree_ != nullptr) delete _junctionTree_;

    _triangulation_->setGraph(&_graph_, &(this->domainSizes()));
    const JunctionTree& triang_jt = _triangulation_->junctionTree();
    if (_use_binary_join_tree_) {
      BinaryJoinTreeConverterDefault bjt_converter;
      NodeSet                        emptyset;
      _JT_ = new CliqueGraph(bjt_converter.convert(triang_jt, this->domainSizes(), emptyset));
    } else {
      _JT_ = new CliqueGraph(triang_jt);
    }
    _junctionTree_ = new CliqueGraph(triang_jt);


    // indicate, for each node of the moral graph, a clique in _JT_ that can
    // contain its conditional probability table
    _node_to_clique_.clear();
    const std::vector< NodeId >& JT_elim_order = _triangulation_->eliminationOrder();
    NodeProperty< int >          elim_order(Size(JT_elim_order.size()));
    for (std::size_t i = std::size_t(0), size = JT_elim_order.size(); i < size; ++i)
      elim_order.insert(JT_elim_order[i], (int)i);
    const DAG& dag = bn.internalDag();
    for (const auto node: _graph_) {
      // get the variables in the tensor of node (and its parents)
      NodeId first_eliminated_node = node;
      int    elim_number           = elim_order[first_eliminated_node];

      for (const auto parent: dag.parents(node)) {
        if (_graph_.existsNode(parent) && (elim_order[parent] < elim_number)) {
          elim_number           = elim_order[parent];
          first_eliminated_node = parent;
        }
      }

      // first_eliminated_node contains the first var (node or one of its
      // parents) eliminated => the clique created during its elimination
      // contains node and all of its parents => it can contain the tensor
      // assigned to the node in the BN
      _node_to_clique_.insert(node,
                              _triangulation_->createdJunctionTreeClique(first_eliminated_node));
    }

    // do the same for the nodes that received hard evidence. Here, we only store
    // the nodes for which at least one parent belongs to _graph_ (otherwise
    // their CPT is just a constant real number).
    for (const auto node: _hard_ev_nodes_) {
      NodeId first_eliminated_node = std::numeric_limits< NodeId >::max();
      int    elim_number           = std::numeric_limits< int >::max();

      for (const auto parent: dag.parents(node)) {
        if (_graph_.exists(parent) && (elim_order[parent] < elim_number)) {
          elim_number           = elim_order[parent];
          first_eliminated_node = parent;
        }
      }

      // first_eliminated_node contains the first var (node or one of its
      // parents) eliminated => the clique created during its elimination
      // contains node and all of its parents => it can contain the tensor
      // assigned to the node in the BN
      if (elim_number != std::numeric_limits< int >::max()) {
        _node_to_clique_.insert(node,
                                _triangulation_->createdJunctionTreeClique(first_eliminated_node));
      }
    }

    // indicate for each joint_target a clique that contains it
    _joint_target_to_clique_.clear();
    for (const auto& set: this->jointTargets()) {
      NodeId first_eliminated_node = std::numeric_limits< NodeId >::max();
      int    elim_number           = std::numeric_limits< int >::max();

      // do not take into account the nodes that received hard evidence
      // (since they do not belong to the join tree)
      for (const auto node: set) {
        if (!_hard_ev_nodes_.contains(node)) {
          // the clique we are looking for is the one that was created when
          // the first element of nodeset was eliminated
          if (elim_order[node] < elim_number) {
            elim_number           = elim_order[node];
            first_eliminated_node = node;
          }
        }
      }

      if (elim_number != std::numeric_limits< int >::max()) {
        _joint_target_to_clique_.insert(
            set,
            _triangulation_->createdJunctionTreeClique(first_eliminated_node));
      }
    }

    // compute the roots of  _JT_'s connected components
    _computeJoinTreeRoots_();

    // compute all the tensors of the new junction tree
    _initializeJTTensors_();
    _is_new_jt_needed_ = false;
  }

  /// (re)compute all the tensors of the junction tree from the current CPTs and evidence
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyInference< GUM_SCALAR >::_initializeJTTensors_() {
    // remove all the tensors stored into the cliques. Note that these include
    // the CPTs resulting from the projections of hard evidence as well as the
    // CPTs of the soft evidence
    for (const auto& pot: _clique_ss_tensor_) {
      if (_clique_tensors_[pot.first].size() > 1) delete pot.second;
    }
    _clique_ss_tensor_.clear();
    for (const auto& potlist: _clique_tensors_)
      for (const auto pot: potlist.second)
        delete pot;
    _clique_tensors_.clear();

    // remove all the tensors created during the last inference
    for (const auto& pot: _arc_to_created_tensors_)
      delete pot.second;
    _arc_to_created_tensors_.clear();

    // remove all the tensors created to take into account hard evidence
    // during the last inference (they have already been deleted from memory
    // by the clearing of _clique_tensors_).
    _node_to_hard_ev_projected_CPTs_.clear();

    // remove all the soft evidence.
    _node_to_soft_evidence_.clear();

    // create empty tensor lists into the cliques of the joint tree as well
    // as empty lists of evidence
    _ScheduleMultiDimSet_ empty_set;
    for (const auto node: *_JT_) {
      _clique_tensors_.insert(node, empty_set);
      _clique_ss_tensor_.insert(node, nullptr);
    }

    // remove all the constants created due to projections of CPTs that were
    // defined over only hard evidence nodes
    _constants_.clear();
    _scaled_ss_cliques_.clear();

    // create empty messages and indicate that no message has been computed yet
    _separator_tensors_.clear();
    _message_states_.clear();
    for (const auto& edge: _JT_->edges()) {
      const Arc arc1(edge.first(), edge.second());
      _separator_tensors_.insert(arc1, nullptr);
      _message_states_.insert(arc1, _MessageState_());
      const Arc arc2(edge.second(), edge.first());
      _separator_tensors_.insert(arc2, nullptr);
      _message_states_.insert(arc2, _MessageState_());
    }

    // remove all the posteriors computed so far
    for (const auto& pot: _target_posteriors_)
      delete pot.second;
    _target_posteriors_.clear();
    for (const auto& pot: _joint_target_posteriors_)
      delete pot.second;
    _joint_target_posteriors_.clear();

    // here, we determine whether we should use schedules during the inference.
    // the rule is: if the sum of the domain sizes of the cliques is greater
    // than a threshold, use schedules
    double overall_size = 0;
    for (const auto clique: *_JT_) {
      double clique_size = 1.0;
      for (const auto node: _JT_->clique(clique))
        clique_size *= this->domainSizes()[node];
      overall_size += clique_size;
    }
    _use_schedules_ = (overall_size > _schedule_threshold_);

    // we shall now add all the tensors of the soft evidence to the cliques
    const NodeProperty< const Tensor< GUM_SCALAR >* >& evidence = this->evidence();
    for (const auto node: this->softEvidenceNodes()) {
      if (auto ptr_clique = _node_to_clique_.tryGet(node)) {
        auto ev_pot = new ScheduleMultiDim< Tensor< GUM_SCALAR > >(*evidence[node], false);
        _node_to_soft_evidence_.insert(node, ev_pot);
        _clique_tensors_[*ptr_clique].insert(ev_pot);
      }
    }

    // put all the CPTs of the Bayes net nodes into the cliques
    // here, beware: all the tensors that are defined over some nodes
    // including hard evidence must be projected so that these nodes are
    // removed from the tensor
    if (_use_schedules_) {
      Schedule schedule;
      _initializeJTCliques_(schedule);
    } else {
      _initializeJTCliques_();
    }


    // indicate that the data structures are up to date.
    _evidence_changes_.clear();
    _are_tensors_outdated_ = false;
  }

  /// put all the CPTs into the cliques when creating the JT without using a schedule
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyInference< GUM_SCALAR >::_initializeJTCliques_() {
    const auto& bn  = this->BN();
    const DAG&  dag = bn.internalDag();

    // put all the CPTs of the Bayes net nodes into the cliques
    // here, beware: all the tensors that are defined over some nodes
    // including hard evidence must be projected so that these nodes are
    // removed from the tensor
    const NodeProperty< const Tensor< GUM_SCALAR >* >& evidence      = this->evidence();
    const NodeProperty< Idx >&                         hard_evidence = this->hardEvidence();

    for (const auto node: dag) {
      if (_graph_.exists(node) || _hard_ev_nodes_.contains(node)) {
        const Tensor< GUM_SCALAR >& cpt = bn.cpt(node);

        // get the list of nodes with hard evidence in cpt
        NodeSet     hard_nodes;
        const auto& variables            = cpt.variablesSequence();
        bool        graph_contains_nodes = false;
        for (const auto var: variables) {
          NodeId xnode = bn.nodeId(*var);
          if (_hard_ev_nodes_.contains(xnode)) hard_nodes.insert(xnode);
          else if (_graph_.exists(xnode)) graph_contains_nodes = true;
        }

        // if hard_nodes contains hard evidence nodes, perform a projection
        // and insert the result into the appropriate clique, else insert
        // directly cpt into the clique
        if (hard_nodes.empty()) {
          auto sched_cpt = new ScheduleMultiDim< Tensor< GUM_SCALAR > >(cpt, false);
          _clique_tensors_[_node_to_clique_[node]].insert(sched_cpt);
        } else {
          // marginalize out the hard evidence nodes: if the cpt is defined
          // only over nodes that received hard evidence, do not consider it
          // as a tensor anymore but as a constant
          // TODO substitute constants by 0-dimensional tensors
          if (hard_nodes.size() == variables.size()) {
            Instantiation inst(cpt);
            for (Size i = 0; i < hard_nodes.size(); ++i) {
              inst.chgVal(*variables[i], hard_evidence[bn.nodeId(*(variables[i]))]);
            }
            _constants_.insert(node, cpt.get(inst));
          } else {
            // here, we have a CPT defined over some nodes that received hard
            // evidence and other nodes that did not receive it. If none of the
            // latter belong to the graph, then the CPT is useless for inference
            if (!graph_contains_nodes) continue;

            // prepare the projection with a combine and project instance
            gum::VariableSet hard_variables;
            _TensorSet_      marg_cpt_set(1 + hard_nodes.size());
            marg_cpt_set.insert(&cpt);
            for (const auto xnode: hard_nodes) {
              marg_cpt_set.insert(evidence[xnode]);
              hard_variables.insert(&(bn.variable(xnode)));
            }

            // perform the combination of those tensors and their projection
            MultiDimCombineAndProjectDefault< Tensor< GUM_SCALAR > > combine_and_project(
                SSNewmultiTensor< GUM_SCALAR >,   // never scaled: the clique tensors stay raw
                _projection_op_);

            _TensorSet_ new_cpt_list = combine_and_project.execute(marg_cpt_set, hard_variables);

            // there should be only one tensor in new_cpt_list
            if (new_cpt_list.size() != 1) {
              for (const auto pot: new_cpt_list)
                if (!marg_cpt_set.contains(pot)) delete pot;

              GUM_ERROR(FatalError,
                        "the projection of a tensor containing " << "hard evidence is empty!");
            }
            auto new_pot       = const_cast< Tensor< GUM_SCALAR >* >(*(new_cpt_list.begin()));
            auto projected_pot = new ScheduleMultiDim< Tensor< GUM_SCALAR > >(std::move(*new_pot));
            delete new_pot;

            _clique_tensors_[_node_to_clique_[node]].insert(projected_pot);
            _node_to_hard_ev_projected_CPTs_.insert(node, projected_pot);
          }
        }
      }
    }

    // now, in _clique_tensors_, for each clique, we have the list of
    // tensors that must be combined in order to produce the Shafer-Shenoy's
    // tensor stored into the clique
    _combineCliqueTensors_();
  }

  /// combines the tensors of each clique into its Shafer-Shenoy tensor (without schedule)
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyInference< GUM_SCALAR >::_combineCliqueTensors_() {
    MultiDimCombinationDefault< Tensor< GUM_SCALAR > > fast_combination(_combination_op_);
    for (const auto& xpotset: _clique_tensors_) {
      const auto& potset = xpotset.second;
      if (potset.size() > 0) {
        // here, there will be an entry in _clique_ss_tensor_
        // If there is only one element in potset, this element shall be
        // stored into _clique_ss_tensor_, else all the elements of potset
        // shall be combined and their result shall be stored
        if (potset.size() == 1) {
          _clique_ss_tensor_[xpotset.first] = *(potset.cbegin());
        } else {
          _TensorSet_ p_potset(potset.size());
          for (const auto pot: potset)
            p_potset.insert(
                &(static_cast< const ScheduleMultiDim< Tensor< GUM_SCALAR > >* >(pot)->multiDim()));

          Tensor< GUM_SCALAR >* joint
              = const_cast< Tensor< GUM_SCALAR >* >(fast_combination.execute(p_potset));
          _clique_ss_tensor_[xpotset.first]
              = new ScheduleMultiDim< Tensor< GUM_SCALAR > >(std::move(*joint));
          delete joint;
        }
      }
    }
  }

  /// put all the CPTs into the cliques when creating the JT using a schedule
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyInference< GUM_SCALAR >::_initializeJTCliques_(Schedule& schedule) {
    const auto& bn  = this->BN();
    const DAG&  dag = bn.internalDag();

    // put all the CPTs of the Bayes net nodes into the cliques
    // here, beware: all the tensors that are defined over some nodes
    // including hard evidence must be projected so that these nodes are
    // removed from the tensor
    const NodeProperty< const Tensor< GUM_SCALAR >* >& evidence      = this->evidence();
    const NodeProperty< Idx >&                         hard_evidence = this->hardEvidence();

    for (const auto node: dag) {
      if (_graph_.exists(node) || _hard_ev_nodes_.contains(node)) {
        const Tensor< GUM_SCALAR >& cpt = bn.cpt(node);

        // get the list of nodes with hard evidence in cpt
        NodeSet     hard_nodes;
        const auto& variables            = cpt.variablesSequence();
        bool        graph_contains_nodes = false;
        for (const auto var: variables) {
          NodeId xnode = bn.nodeId(*var);
          if (_hard_ev_nodes_.contains(xnode)) hard_nodes.insert(xnode);
          else if (_graph_.exists(xnode)) graph_contains_nodes = true;
        }

        // if hard_nodes contains hard evidence nodes, perform a projection
        // and insert the result into the appropriate clique, else insert
        // directly cpt into the clique
        if (hard_nodes.empty()) {
          auto sched_cpt = new ScheduleMultiDim< Tensor< GUM_SCALAR > >(cpt, false);
          _clique_tensors_[_node_to_clique_[node]].insert(sched_cpt);
        } else {
          // marginalize out the hard evidence nodes: if the cpt is defined
          // only over nodes that received hard evidence, do not consider it
          // as a tensor anymore but as a constant
          // TODO substitute constants by 0-dimensional tensors
          if (hard_nodes.size() == variables.size()) {
            Instantiation inst(cpt);
            for (Size i = 0; i < hard_nodes.size(); ++i) {
              inst.chgVal(*variables[i], hard_evidence[bn.nodeId(*(variables[i]))]);
            }
            _constants_.insert(node, cpt.get(inst));
          } else {
            // here, we have a CPT defined over some nodes that received hard
            // evidence and other nodes that did not receive it. If none of the
            // latter belong to the graph, then the CPT is useless for inference
            if (!graph_contains_nodes) continue;

            // prepare the projection with a combine and project instance
            gum::VariableSet         hard_variables;
            _ScheduleMultiDimSet_    marg_cpt_set(1 + hard_nodes.size());
            const IScheduleMultiDim* sched_cpt
                = schedule.insertTable< Tensor< GUM_SCALAR > >(cpt, false);
            marg_cpt_set.insert(sched_cpt);

            for (const auto xnode: hard_nodes) {
              const IScheduleMultiDim* pot
                  = schedule.insertTable< Tensor< GUM_SCALAR > >(*evidence[xnode], false);
              marg_cpt_set.insert(pot);
              hard_variables.insert(&(bn.variable(xnode)));
            }

            // perform the combination of those tensors and their projection
            MultiDimCombineAndProjectDefault< Tensor< GUM_SCALAR > > combine_and_project(
                SSNewmultiTensor< GUM_SCALAR >,   // never scaled: the clique tensors stay raw
                _projection_op_);

            _ScheduleMultiDimSet_ new_cpt_list
                = combine_and_project.schedule(schedule, marg_cpt_set, hard_variables);

            // there should be only one tensor in new_cpt_list
            if (new_cpt_list.size() != 1) {
              GUM_ERROR(FatalError,
                        "the projection of a tensor containing " << "hard evidence is empty!");
            }
            auto projected_pot = const_cast< ScheduleMultiDim< Tensor< GUM_SCALAR > >* >(
                static_cast< const ScheduleMultiDim< Tensor< GUM_SCALAR > >* >(
                    *new_cpt_list.begin()));
            const_cast< ScheduleOperator* >(schedule.scheduleMultiDimCreator(projected_pot))
                ->makeResultsPersistent(true);
            _clique_tensors_[_node_to_clique_[node]].insert(projected_pot);
            _node_to_hard_ev_projected_CPTs_.insert(node, projected_pot);
          }
        }
      }
    }
    this->scheduler().execute(schedule);

    // now, in _clique_tensors_, for each clique, we have the list of
    // tensors that must be combined in order to produce the Shafer-Shenoy's
    // tensor stored into the clique. So, perform this combination and
    // store the result in _clique_ss_tensor_
    schedule.clear();
    MultiDimCombinationDefault< Tensor< GUM_SCALAR > > fast_combination(_combination_op_);
    for (const auto& xpotset: _clique_tensors_) {
      const auto& potset = xpotset.second;
      if (potset.size() > 0) {
        // here, there will be an entry in _clique_ss_tensor_
        // If there is only one element in potset, this element shall be
        // stored into _clique_ss_tensor_, else all the elements of potset
        // shall be combined and their result shall be stored
        if (potset.size() == 1) {
          _clique_ss_tensor_[xpotset.first] = *(potset.cbegin());
        } else {
          // add the tables to combine into the schedule
          for (const auto pot: potset) {
            schedule.emplaceScheduleMultiDim(*pot);
          }

          auto joint = const_cast< ScheduleMultiDim< Tensor< GUM_SCALAR > >* >(
              static_cast< const ScheduleMultiDim< Tensor< GUM_SCALAR > >* >(
                  fast_combination.schedule(schedule, potset)));
          const_cast< ScheduleOperator* >(schedule.scheduleMultiDimCreator(joint))
              ->makeResultsPersistent(true);
          _clique_ss_tensor_[xpotset.first] = joint;
        }
      }
    }
    this->scheduler().execute(schedule);
  }

  /// prepare the inference structures w.r.t. new targets, soft/hard evidence
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyInference< GUM_SCALAR >::updateOutdatedStructure_() {
    // check if a new JT is really needed. If so, create it
    if (_isNewJTNeeded_()) {
      _createNewJT_();
    } else if (_are_tensors_outdated_) {
      // the junction tree is still appropriate but the values of the CPTs changed: all
      // its tensors, messages and posteriors are computed again
      _initializeJTTensors_();
    } else {
      // here, we can answer the next queries without reconstructing all the
      // junction tree. All we need to do is to indicate that we should
      // update the tensors and messages for these queries
      updateOutdatedTensors_();
    }
  }

  /// invalidate all the messages sent from a given clique
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyInference< GUM_SCALAR >::_diffuseMessageInvalidations_(
      NodeId   from_id,
      NodeId   to_id,
      NodeSet& invalidated_cliques) {
    // invalidate the current clique
    invalidated_cliques.insert(to_id);

    // invalidate the current arc
    const Arc arc(from_id, to_id);
    bool&     message_computed = _message_states_[arc].computed;
    if (message_computed) {
      message_computed         = false;
      _separator_tensors_[arc] = nullptr;
      if (_arc_to_created_tensors_.exists(arc)) {
        delete _arc_to_created_tensors_[arc];
        _arc_to_created_tensors_.erase(arc);
      }

      // go on with the diffusion
      for (const auto node_id: _JT_->neighbours(to_id)) {
        if (node_id != from_id) _diffuseMessageInvalidations_(to_id, node_id, invalidated_cliques);
      }
    }
  }

  /// update the tensors stored in the cliques and invalidate outdated
  /// messages
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyInference< GUM_SCALAR >::updateOutdatedTensors_() {
    // for each clique, indicate whether the tensor stored into
    // _clique_ss_tensor_[clique] is the result of a combination. In this
    // case, it has been allocated by the combination and will need to be
    // deallocated if its clique has been invalidated
    NodeProperty< bool > ss_tensor_to_deallocate(_clique_tensors_.size());
    for (const auto& potset: _clique_tensors_) {
      ss_tensor_to_deallocate.insert(potset.first, (potset.second.size() > 1));
    }

    // compute the set of CPTs that were projected due to hard evidence and
    // whose hard evidence have changed, so that they need a new projection.
    // By the way, remove these CPTs since they are no more needed
    // Here only the values of the hard evidence can have changed (else a
    // fully new join tree would have been computed).
    // Note also that we know that the CPTs still contain some variable(s) after
    // the projection (else they should be constants)
    NodeSet hard_nodes_changed(_hard_ev_nodes_.size());
    for (const auto node: _hard_ev_nodes_)
      if (_evidence_changes_.exists(node)) hard_nodes_changed.insert(node);

    NodeSet     nodes_with_projected_CPTs_changed;
    const auto& bn = this->BN();
    for (auto pot_iter = _node_to_hard_ev_projected_CPTs_.beginSafe();
         pot_iter != _node_to_hard_ev_projected_CPTs_.endSafe();
         ++pot_iter) {
      for (const auto var: bn.cpt(pot_iter.key()).variablesSequence()) {
        if (hard_nodes_changed.contains(bn.nodeId(*var))) {
          nodes_with_projected_CPTs_changed.insert(pot_iter.key());
          delete pot_iter.val();
          _clique_tensors_[_node_to_clique_[pot_iter.key()]].erase(pot_iter.val());
          _node_to_hard_ev_projected_CPTs_.erase(pot_iter);
          break;
        }
      }
    }


    // invalidate all the messages that are no more correct: start from each of
    // the nodes whose soft evidence has changed and perform a diffusion from
    // the clique into which the soft evidence has been entered, indicating that
    // the messages spreading from this clique are now invalid. At the same time,
    // if there were tensors created on the arcs over which the messages were
    // sent, remove them from memory. For all the cliques that received some
    // projected CPT that should now be changed, do the same.
    NodeSet invalidated_cliques(_JT_->size());
    for (const auto& pair: _evidence_changes_) {
      if (auto ptr_clique = _node_to_clique_.tryGet(pair.first)) {
        const auto clique = *ptr_clique;
        invalidated_cliques.insert(clique);
        for (const auto neighbor: _JT_->neighbours(clique)) {
          _diffuseMessageInvalidations_(clique, neighbor, invalidated_cliques);
        }
      }
    }

    // now, add to the set of invalidated cliques those that contain projected
    // CPTs that were changed.
    for (const auto node: nodes_with_projected_CPTs_changed) {
      const auto clique = _node_to_clique_[node];
      invalidated_cliques.insert(clique);
      for (const auto neighbor: _JT_->neighbours(clique)) {
        _diffuseMessageInvalidations_(clique, neighbor, invalidated_cliques);
      }
    }

    // now that we know the cliques whose set of tensors have been changed,
    // we can discard their corresponding Shafer-Shenoy tensor
    for (const auto clique: invalidated_cliques) {
      _scaled_ss_cliques_.erase(clique);
      if (ss_tensor_to_deallocate[clique]) delete _clique_ss_tensor_[clique];
      _clique_ss_tensor_[clique] = nullptr;   // recombined below, unless the clique is now empty
    }


    // now we shall remove all the posteriors that belong to the
    // invalidated cliques. First, cope only with the nodes that did not
    // receive hard evidence since the other nodes do not belong to the
    // join tree
    for (auto iter = _target_posteriors_.beginSafe(); iter != _target_posteriors_.endSafe();
         ++iter) {
      if (_graph_.exists(iter.key())
          && (invalidated_cliques.exists(_node_to_clique_[iter.key()]))) {
        delete iter.val();
        _target_posteriors_.erase(iter);
      }
    }

    // now cope with the nodes that received hard evidence
    for (auto iter = _target_posteriors_.beginSafe(); iter != _target_posteriors_.endSafe();
         ++iter) {
      if (hard_nodes_changed.contains(iter.key())) {
        delete iter.val();
        _target_posteriors_.erase(iter);
      }
    }

    // finally, cope with joint targets. Notably, remove the joint posteriors whose
    // nodes have all received changed evidence
    for (auto iter = _joint_target_posteriors_.beginSafe();
         iter != _joint_target_posteriors_.endSafe();
         ++iter) {
      // a posterior without clique (e.g. its declared target has no clique) is computed again on
      // demand
      const auto clique = _joint_target_to_clique_.tryGet(iter.key());
      if (!clique || invalidated_cliques.exists(*clique)) {
        delete iter.val();
        _joint_target_posteriors_.erase(iter);
      } else {
        // check for sets in which all nodes have received evidence
        bool has_unevidenced_node = false;
        for (const auto node: iter.key()) {
          if (!hard_nodes_changed.exists(node)) {
            has_unevidenced_node = true;
            break;
          }
        }
        if (!has_unevidenced_node) {
          delete iter.val();
          _joint_target_posteriors_.erase(iter);
        }
      }
    }

    // replace only the soft evidence that changed: the cliques that were not invalidated
    // still use the tensors of the others
    for (const auto& change: _evidence_changes_) {
      if (_node_to_soft_evidence_.exists(change.first)) {
        const auto ev_pot = _node_to_soft_evidence_[change.first];
        _clique_tensors_[_node_to_clique_[change.first]].erase(ev_pot);
        delete ev_pot;
        _node_to_soft_evidence_.erase(change.first);
      }
    }

    const auto& evidence = this->evidence();
    for (const auto node: this->softEvidenceNodes()) {
      if (_node_to_soft_evidence_.exists(node)) continue;
      auto ev_pot = new ScheduleMultiDim< Tensor< GUM_SCALAR > >(*evidence[node], false);
      _node_to_soft_evidence_.insert(node, ev_pot);
      _clique_tensors_[_node_to_clique_[node]].insert(ev_pot);
    }


    // Now add the projections of the CPTs due to newly changed hard evidence:
    // if we are performing updateOutdatedTensors_, this means that the
    // set of nodes that received hard evidence has not changed, only
    // their instantiations can have changed. So, if there is an entry
    // for node in _constants_, there will still be such an entry after
    // performing the new projections. Idem for _node_to_hard_ev_projected_CPTs_
    if (_use_schedules_) {
      Schedule schedule;
      for (const auto node: nodes_with_projected_CPTs_changed) {
        // perform the projection with a combine and project instance
        const Tensor< GUM_SCALAR >& cpt       = bn.cpt(node);
        const auto&                 variables = cpt.variablesSequence();
        _ScheduleMultiDimSet_       marg_cpt_set;
        const auto sched_cpt = schedule.insertTable< Tensor< GUM_SCALAR > >(cpt, false);
        marg_cpt_set.insert(sched_cpt);

        gum::VariableSet hard_variables;
        for (const auto var: variables) {
          NodeId xnode = bn.nodeId(*var);
          if (_hard_ev_nodes_.exists(xnode)) {
            const auto pot = schedule.insertTable< Tensor< GUM_SCALAR > >(*evidence[xnode], false);
            marg_cpt_set.insert(pot);
            hard_variables.insert(var);
          }
        }

        // perform the combination of those tensors and their projection
        MultiDimCombineAndProjectDefault< Tensor< GUM_SCALAR > > combine_and_project(
            SSNewmultiTensor< GUM_SCALAR >,   // never scaled: the clique tensors stay raw
            _projection_op_);

        _ScheduleMultiDimSet_ new_cpt_list
            = combine_and_project.schedule(schedule, marg_cpt_set, hard_variables);

        // there should be only one tensor in new_cpt_list
        if (new_cpt_list.size() != 1) {
          GUM_ERROR(FatalError,
                    "the projection of a tensor containing " << "hard evidence is empty!");
        }
        auto projected_pot = const_cast< ScheduleMultiDim< Tensor< GUM_SCALAR > >* >(
            static_cast< const ScheduleMultiDim< Tensor< GUM_SCALAR > >* >(*new_cpt_list.begin()));
        const_cast< ScheduleOperator* >(schedule.scheduleMultiDimCreator(projected_pot))
            ->makeResultsPersistent(true);
        _clique_tensors_[_node_to_clique_[node]].insert(projected_pot);
        _node_to_hard_ev_projected_CPTs_.insert(node, projected_pot);
      }

      // here, the list of tensors stored in the invalidated cliques have
      // been updated. So, now, we can combine them to produce the Shafer-Shenoy
      // tensor stored into the clique
      MultiDimCombinationDefault< Tensor< GUM_SCALAR > > fast_combination(_combination_op_);
      for (const auto clique: invalidated_cliques) {
        const auto& potset = _clique_tensors_[clique];

        if (potset.size() > 0) {
          // here, there will be an entry in _clique_ss_tensor_
          // If there is only one element in potset, this element shall be
          // stored into _clique_ss_tensor_, else all the elements of potset
          // shall be combined and their result shall be stored
          if (potset.size() == 1) {
            _clique_ss_tensor_[clique] = *(potset.cbegin());
          } else {
            for (const auto pot: potset)
              if (!schedule.existsScheduleMultiDim(pot->id()))
                schedule.emplaceScheduleMultiDim(*pot);
            auto joint = const_cast< ScheduleMultiDim< Tensor< GUM_SCALAR > >* >(
                static_cast< const ScheduleMultiDim< Tensor< GUM_SCALAR > >* >(
                    fast_combination.schedule(schedule, potset)));
            const_cast< ScheduleOperator* >(schedule.scheduleMultiDimCreator(joint))
                ->makeResultsPersistent(true);
            _clique_ss_tensor_[clique] = joint;
          }
        }
      }
      this->scheduler().execute(schedule);
    } else {
      for (const auto node: nodes_with_projected_CPTs_changed) {
        // perform the projection with a combine and project instance
        const Tensor< GUM_SCALAR >& cpt       = bn.cpt(node);
        const auto&                 variables = cpt.variablesSequence();
        _TensorSet_                 marg_cpt_set(1 + variables.size());
        marg_cpt_set.insert(&cpt);

        gum::VariableSet hard_variables;
        for (const auto var: variables) {
          NodeId xnode = bn.nodeId(*var);
          if (_hard_ev_nodes_.exists(xnode)) {
            marg_cpt_set.insert(evidence[xnode]);
            hard_variables.insert(var);
          }
        }

        // perform the combination of those tensors and their projection
        MultiDimCombineAndProjectDefault< Tensor< GUM_SCALAR > > combine_and_project(
            SSNewmultiTensor< GUM_SCALAR >,   // never scaled: the clique tensors stay raw
            _projection_op_);

        _TensorSet_ new_cpt_list = combine_and_project.execute(marg_cpt_set, hard_variables);

        // there should be only one tensor in new_cpt_list
        if (new_cpt_list.size() != 1) {
          for (const auto pot: new_cpt_list)
            if (!marg_cpt_set.contains(pot)) delete pot;

          GUM_ERROR(FatalError,
                    "the projection of a tensor containing " << "hard evidence is empty!");
        }
        Tensor< GUM_SCALAR >* xprojected_pot
            = const_cast< Tensor< GUM_SCALAR >* >(*new_cpt_list.begin());
        auto projected_pot
            = new ScheduleMultiDim< Tensor< GUM_SCALAR > >(std::move(*xprojected_pot));
        delete xprojected_pot;
        _clique_tensors_[_node_to_clique_[node]].insert(projected_pot);
        _node_to_hard_ev_projected_CPTs_.insert(node, projected_pot);
      }

      // here, the list of tensors stored in the invalidated cliques have
      // been updated. So, now, we can combine them to produce the Shafer-Shenoy
      // tensor stored into the clique
      MultiDimCombinationDefault< Tensor< GUM_SCALAR > > fast_combination(_combination_op_);
      for (const auto clique: invalidated_cliques) {
        const auto& potset = _clique_tensors_[clique];

        if (potset.size() > 0) {
          // here, there will be an entry in _clique_ss_tensor_
          // If there is only one element in potset, this element shall be
          // stored into _clique_ss_tensor_, else all the elements of potset
          // shall be combined and their result shall be stored
          if (potset.size() == 1) {
            _clique_ss_tensor_[clique] = *(potset.cbegin());
          } else {
            _TensorSet_ p_potset(potset.size());
            for (const auto pot: potset)
              p_potset.insert(&(
                  static_cast< const ScheduleMultiDim< Tensor< GUM_SCALAR > >* >(pot)->multiDim()));

            Tensor< GUM_SCALAR >* joint
                = const_cast< Tensor< GUM_SCALAR >* >(fast_combination.execute(p_potset));
            _clique_ss_tensor_[clique]
                = new ScheduleMultiDim< Tensor< GUM_SCALAR > >(std::move(*joint));
            delete joint;
          }
        }
      }
    }

    // update the constants
    const auto& hard_evidence = this->hardEvidence();
    for (auto& node_cst: _constants_) {
      const Tensor< GUM_SCALAR >& cpt       = bn.cpt(node_cst.first);
      const auto&                 variables = cpt.variablesSequence();
      Instantiation               inst;
      for (const auto var: variables)
        inst << *var;
      for (const auto var: variables) {
        inst.chgVal(*var, hard_evidence[bn.nodeId(*var)]);
      }
      node_cst.second = cpt.get(inst);
    }

    // indicate that all changes have been performed
    _evidence_changes_.clear();
  }

  /// compute a root for each connected component of  _JT_
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyInference< GUM_SCALAR >::_computeJoinTreeRoots_() {
    // get the set of cliques in which we can find the targets and joint_targets.
    // Due to hard evidence, the cliques related to a given target node
    // might not exist, hence the if checks
    NodeSet clique_targets;
    for (const auto node: this->targets()) {
      if (auto ptr_clique = _node_to_clique_.tryGet(node)) { clique_targets.insert(*ptr_clique); }
    }
    for (const auto& set: this->jointTargets()) {
      if (auto ptr_clique = _joint_target_to_clique_.tryGet(set)) {
        clique_targets.insert(*ptr_clique);
      }
    }

    // one root per connected component (every component needs one: its mass is required by
    // evidenceProbability), the cliques containing targets being preferred
    _roots_ = junctionTreeRoots(*_JT_, this->BN(), clique_targets);
  }

  // remove barren variables using schedules
  template < GUM_Numeric GUM_SCALAR >
  Set< const IScheduleMultiDim* >
      ShaferShenoyInference< GUM_SCALAR >::_removeBarrenVariables_(Schedule&              schedule,
                                                                   _ScheduleMultiDimSet_& pot_list,
                                                                   gum::VariableSet& del_vars) {
    // remove from del_vars the variables that received some evidence:
    // only those that did not receive evidence can be barren variables
    gum::VariableSet the_del_vars = del_vars;
    for (auto iter = the_del_vars.beginSafe(); iter != the_del_vars.endSafe(); ++iter) {
      NodeId id = this->BN().nodeId(**iter);
      if (this->hardEvidenceNodes().exists(id) || this->softEvidenceNodes().exists(id)) {
        the_del_vars.erase(iter);
      }
    }

    // assign to each random variable the set of tensors that contain it
    HashTable< const DiscreteVariable*, _ScheduleMultiDimSet_ > var2pots(the_del_vars.size());
    _ScheduleMultiDimSet_                                       empty_pot_set;
    for (const auto pot: pot_list) {
      const auto& vars = pot->variablesSequence();
      for (const auto var: vars) {
        if (the_del_vars.exists(var)) {
          if (!var2pots.exists(var)) { var2pots.insert(var, empty_pot_set); }
          var2pots[var].insert(pot);
        }
      }
    }

    // each variable with only one tensor is necessarily a barren variable
    // assign to each tensor with barren nodes its set of barren variables
    HashTable< const IScheduleMultiDim*, gum::VariableSet > pot2barren_var;
    gum::VariableSet                                        empty_var_set;
    for (const auto& elt: var2pots) {
      if (elt.second.size() == 1) {              // here we have a barren variable
        const IScheduleMultiDim* pot = *(elt.second.begin());
        if (!pot2barren_var.exists(pot)) { pot2barren_var.insert(pot, empty_var_set); }
        pot2barren_var[pot].insert(elt.first);   // insert the barren variable
      }
    }

    // for each tensor with barren variables, marginalize them.
    // if the tensor has only barren variables, simply remove them from the
    // set of tensors, else just project the tensor
    MultiDimProjection< Tensor< GUM_SCALAR > > projector(_projection_op_);
    _ScheduleMultiDimSet_                      projected_pots;
    for (const auto& elt: pot2barren_var) {
      // remove the current tensor from pot_list as, anyway, we will change it
      const IScheduleMultiDim* pot = elt.first;
      pot_list.erase(pot);

      // check whether we need to add a projected new tensor or not (i.e.,
      // whether there exist non-barren variables or not)
      if (pot->variablesSequence().size() != elt.second.size()) {
        const IScheduleMultiDim* new_pot = projector.schedule(schedule, pot, elt.second);
        // here, there is no need to enforce that new_pot is persistent since,
        // if this is needed, the function that called _removeBarrenVariables_ will
        // do it
        pot_list.insert(new_pot);
        projected_pots.insert(new_pot);
      }
    }

    return projected_pots;
  }

  // remove barren variables directly without schedules
  template < GUM_Numeric GUM_SCALAR >
  Set< const Tensor< GUM_SCALAR >* >
      ShaferShenoyInference< GUM_SCALAR >::_removeBarrenVariables_(_TensorSet_&      pot_list,
                                                                   gum::VariableSet& del_vars) {
    // remove from del_vars the variables that received some evidence:
    // only those that did not receive evidence can be barren variables
    gum::VariableSet the_del_vars = del_vars;
    for (auto iter = the_del_vars.beginSafe(); iter != the_del_vars.endSafe(); ++iter) {
      NodeId id = this->BN().nodeId(**iter);
      if (this->hardEvidenceNodes().exists(id) || this->softEvidenceNodes().exists(id)) {
        the_del_vars.erase(iter);
      }
    }

    // assign to each random variable the set of tensors that contain it
    HashTable< const DiscreteVariable*, _TensorSet_ > var2pots(the_del_vars.size());
    _TensorSet_                                       empty_pot_set;
    for (const auto pot: pot_list) {
      const Sequence< const DiscreteVariable* >& vars = pot->variablesSequence();
      for (const auto var: vars) {
        if (the_del_vars.exists(var)) {
          if (!var2pots.exists(var)) { var2pots.insert(var, empty_pot_set); }
          var2pots[var].insert(pot);
        }
      }
    }

    // each variable with only one tensor is a barren variable
    // assign to each tensor with barren nodes its set of barren variables
    HashTable< const Tensor< GUM_SCALAR >*, gum::VariableSet > pot2barren_var;
    gum::VariableSet                                           empty_var_set;
    for (const auto& elt: var2pots) {
      if (elt.second.size() == 1) {              // here we have a barren variable
        const Tensor< GUM_SCALAR >* pot = *(elt.second.begin());
        if (!pot2barren_var.exists(pot)) { pot2barren_var.insert(pot, empty_var_set); }
        pot2barren_var[pot].insert(elt.first);   // insert the barren variable
      }
    }

    // for each tensor with barren variables, marginalize them.
    // if the tensor has only barren variables, simply remove them from the
    // set of tensors, else just project the tensor
    MultiDimProjection< Tensor< GUM_SCALAR > > projector(_projection_op_);
    _TensorSet_                                projected_pots;
    for (const auto& elt: pot2barren_var) {
      // remove the current tensor from pot_list as, anyway, we will change it
      const Tensor< GUM_SCALAR >* pot = elt.first;
      pot_list.erase(pot);

      // check whether we need to add a projected new tensor or not (i.e.,
      // whether there exist non-barren variables or not)
      if (pot->variablesSequence().size() != elt.second.size()) {
        const Tensor< GUM_SCALAR >* new_pot = projector.execute(*pot, elt.second);
        pot_list.insert(new_pot);
        projected_pots.insert(new_pot);
      }
    }

    return projected_pots;
  }

  // performs the collect phase of Shafer-Shenoy using schedules
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyInference< GUM_SCALAR >::_collectMessage_(Schedule& schedule,
                                                             NodeId    id,
                                                             NodeId    from) {
    for (const auto other: _JT_->neighbours(id)) {
      if ((other != from) && !_message_states_[Arc(other, id)].computed)
        _collectMessage_(schedule, other, id);
    }

    if ((id != from) && !_message_states_[Arc(id, from)].computed) {
      _produceMessage_(schedule, id, from);
    }
  }

  // performs the collect phase of Shafer-Shenoy without schedules
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyInference< GUM_SCALAR >::_collectMessage_(NodeId id, NodeId from) {
    for (const auto other: _JT_->neighbours(id)) {
      if ((other != from) && !_message_states_[Arc(other, id)].computed)
        _collectMessage_(other, id);
    }

    if ((id != from) && !_message_states_[Arc(id, from)].computed) { _produceMessage_(id, from); }
  }

  // remove variables del_vars from the list of tensors pot_list
  template < GUM_Numeric GUM_SCALAR >
  const IScheduleMultiDim* ShaferShenoyInference< GUM_SCALAR >::_marginalizeOut_(
      Schedule&                       schedule,
      Set< const IScheduleMultiDim* > pot_list,
      gum::VariableSet&               del_vars,
      gum::VariableSet&               kept_vars) {
    // if pot list is empty, do nothing. This may happen when there are only barren variables
    if (pot_list.empty()) {
      return new ScheduleMultiDim< Tensor< GUM_SCALAR > >(Tensor< GUM_SCALAR >());
    }

    // now, let's guarantee that all the tensors to be combined and projected
    // belong to the schedule
    for (const auto pot: pot_list) {
      if (!schedule.existsScheduleMultiDim(pot->id())) schedule.emplaceScheduleMultiDim(*pot);
    }

    // remove the tensors corresponding to barren variables if we want
    // to exploit barren nodes
    _ScheduleMultiDimSet_ barren_projected_tensors;
    if (_barren_nodes_type_ == FindBarrenNodesType::FIND_BARREN_NODES) {
      barren_projected_tensors = _removeBarrenVariables_(schedule, pot_list, del_vars);
    }

    // Combine and project the tensors
    _ScheduleMultiDimSet_ new_pot_list;
    if (pot_list.size() == 1) {   // only one tensor, so just project it
      MultiDimProjection< Tensor< GUM_SCALAR > > projector(_projection_op_);
      auto xpot = projector.schedule(schedule, *(pot_list.begin()), del_vars);
      new_pot_list.insert(xpot);
    } else if (pot_list.size() > 1) {
      // create a combine and project operator that will perform the
      // marginalization
      MultiDimCombineAndProjectDefault< Tensor< GUM_SCALAR > > combine_and_project(_combination_op_,
                                                                                   _projection_op_);
      new_pot_list = combine_and_project.schedule(schedule, pot_list, del_vars);
    }

    // remove all the tensors that were created due to projections of
    // barren nodes and that are not part of the new_pot_list: these
    // tensors were just temporary tensors
    for (auto barren_pot: barren_projected_tensors) {
      if (!new_pot_list.exists(barren_pot))
        schedule.emplaceDeletion(
            static_cast< const ScheduleMultiDim< Tensor< GUM_SCALAR > >& >(*barren_pot));
    }

    // combine all the remaining tensors in order to create only one resulting tensor
    if (new_pot_list.empty())
      return new ScheduleMultiDim< Tensor< GUM_SCALAR > >(Tensor< GUM_SCALAR >());
    if (new_pot_list.size() == 1) return *(new_pot_list.begin());
    MultiDimCombinationDefault< Tensor< GUM_SCALAR > > fast_combination(_combination_op_);
    return fast_combination.schedule(schedule, new_pot_list);
  }

  // remove variables del_vars from the list of tensors pot_list
  template < GUM_Numeric GUM_SCALAR >
  const IScheduleMultiDim* ShaferShenoyInference< GUM_SCALAR >::_marginalizeOut_(
      Set< const IScheduleMultiDim* >& pot_list,
      gum::VariableSet&                del_vars,
      gum::VariableSet&                kept_vars) {
    // if pot list is empty, do nothing. This may happen when there are only barren variables
    if (pot_list.empty()) {
      return new ScheduleMultiDim< Tensor< GUM_SCALAR > >(Tensor< GUM_SCALAR >());
    }

    _TensorSet_ xpot_list(pot_list.size());
    for (auto pot: pot_list)
      xpot_list.insert(
          &(static_cast< const ScheduleMultiDim< Tensor< GUM_SCALAR > >* >(pot)->multiDim()));

    // remove the tensors corresponding to barren variables if we want
    // to exploit barren nodes
    _TensorSet_ barren_projected_tensors;
    if (_barren_nodes_type_ == FindBarrenNodesType::FIND_BARREN_NODES) {
      barren_projected_tensors = _removeBarrenVariables_(xpot_list, del_vars);
    }

    // Combine and project the remaining tensors
    _TensorSet_ xnew_pot_list;
    if (xpot_list.size() == 1) {
      MultiDimProjection< Tensor< GUM_SCALAR > > projector(_projection_op_);
      auto xpot = projector.execute(**(xpot_list.begin()), del_vars);
      xnew_pot_list.insert(xpot);
    } else if (xpot_list.size() > 1) {
      // create a combine and project operator that will perform the
      // marginalization
      MultiDimCombineAndProjectDefault< Tensor< GUM_SCALAR > > combine_and_project(_combination_op_,
                                                                                   _projection_op_);
      xnew_pot_list = combine_and_project.execute(xpot_list, del_vars);
    }

    // combine all the remaining tensors in order to create only one resulting tensor
    const Tensor< GUM_SCALAR >*               xres_pot;
    ScheduleMultiDim< Tensor< GUM_SCALAR > >* res_pot;
    if (xnew_pot_list.size() == 1) {
      xres_pot = *(xnew_pot_list.begin());
    } else if (xnew_pot_list.size() > 1) {
      // combine all the tensors that resulted from the above combine and
      // projet execution
      MultiDimCombinationDefault< Tensor< GUM_SCALAR > > fast_combination(_combination_op_);
      xres_pot = fast_combination.execute(xnew_pot_list);
      for (const auto pot: xnew_pot_list) {
        if (!xpot_list.contains(pot) && (pot != xres_pot)) delete pot;
      }
    } else {
      xres_pot = new Tensor< GUM_SCALAR >();
    }

    // transform xres_pot into a ScheduleMultiDim
    if (xpot_list.contains(xres_pot))
      res_pot = new ScheduleMultiDim< Tensor< GUM_SCALAR > >(*xres_pot, false);
    else {
      res_pot = new ScheduleMultiDim< Tensor< GUM_SCALAR > >(
          std::move(const_cast< Tensor< GUM_SCALAR >& >(*xres_pot)));
      delete xres_pot;
    }

    // remove all the tensors that were created due to projections of
    // barren nodes and that are not part of the new_pot_list: these
    // tensors were just temporary tensors
    for (const auto barren_pot: barren_projected_tensors) {
      if (!xnew_pot_list.exists(barren_pot)) delete barren_pot;
    }

    return res_pot;
  }

  // creates the message sent by clique from_id to clique to_id
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyInference< GUM_SCALAR >::_produceMessage_(Schedule& schedule,
                                                             NodeId    from_id,
                                                             NodeId    to_id) {
    // get the tensors of the clique.
    _ScheduleMultiDimSet_ pot_list;
    if (_clique_ss_tensor_[from_id] != nullptr) pot_list.insert(_clique_ss_tensor_[from_id]);

    // add the messages sent by adjacent nodes to from_id.
    for (const auto other_id: _JT_->neighbours(from_id)) {
      if (other_id != to_id) {
        const auto separator_pot = _separator_tensors_[Arc(other_id, from_id)];
        if (separator_pot != nullptr) pot_list.insert(separator_pot);
      }
    }

    // get the set of variables that need be removed from the tensors
    const NodeSet&   from_clique = _JT_->clique(from_id);
    const NodeSet&   separator   = _JT_->separator(from_id, to_id);
    gum::VariableSet del_vars(from_clique.size());
    gum::VariableSet kept_vars(separator.size());
    const auto&      bn = this->BN();

    for (const auto node: from_clique) {
      if (!separator.contains(node)) {
        del_vars.insert(&(bn.variable(node)));
      } else {
        kept_vars.insert(&(bn.variable(node)));
      }
    }

    // pot_list now contains all the tensors to multiply and marginalize
    // => combine the messages
    const IScheduleMultiDim* new_pot = _marginalizeOut_(schedule, pot_list, del_vars, kept_vars);

    // the operation computing a message scales it if needed and writes its exponent into the state
    // of the message; with scaled combinations (unknown exponent), nullptr: the message is still
    // scaled, its exponent is not kept
    const Arc arc(from_id, to_id);
    auto&     state      = _message_states_[arc];
    state.exponent       = 0;
    state.exponent_known = !_scaled_combinations_ && !_scaled_ss_cliques_.contains(from_id);
    if (!pot_list.exists(new_pot) && (schedule.scheduleMultiDimCreator(new_pot) != nullptr)) {
      schedule.setResultPostProcessing(*new_pot,
                                       _scaleMessage_,
                                       state.exponent_known ? &state.exponent : nullptr);
    }

    // keep track of the newly created tensor
    if (!pot_list.exists(new_pot)) {
      if (!_arc_to_created_tensors_.exists(arc)) {
        _arc_to_created_tensors_.insert(arc, new_pot);

        // do not forget to make the ScheduleMultiDim persistent
        auto op = schedule.scheduleMultiDimCreator(new_pot);
        if (op != nullptr) const_cast< ScheduleOperator* >(op)->makeResultsPersistent(true);
      }
    }

    _separator_tensors_[arc] = new_pot;
    state.computed           = true;
  }

  // creates the message sent by clique from_id to clique to_id
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyInference< GUM_SCALAR >::_produceMessage_(NodeId from_id, NodeId to_id) {
    // get the tensors of the clique.
    _ScheduleMultiDimSet_ pot_list;
    if (_clique_ss_tensor_[from_id] != nullptr) pot_list.insert(_clique_ss_tensor_[from_id]);

    // add the messages sent by adjacent nodes to from_id.
    for (const auto other_id: _JT_->neighbours(from_id)) {
      if (other_id != to_id) {
        const auto separator_pot = _separator_tensors_[Arc(other_id, from_id)];
        if (separator_pot != nullptr) pot_list.insert(separator_pot);
      }
    }

    // get the set of variables that need be removed from the tensors
    const NodeSet&   from_clique = _JT_->clique(from_id);
    const NodeSet&   separator   = _JT_->separator(from_id, to_id);
    gum::VariableSet del_vars(from_clique.size());
    gum::VariableSet kept_vars(separator.size());
    const auto&      bn = this->BN();

    for (const auto node: from_clique) {
      if (!separator.contains(node)) {
        del_vars.insert(&(bn.variable(node)));
      } else {
        kept_vars.insert(&(bn.variable(node)));
      }
    }

    // pot_list now contains all the tensors to multiply and marginalize
    // => combine the messages
    const IScheduleMultiDim* new_pot = _marginalizeOut_(pot_list, del_vars, kept_vars);

    // keep track of the newly created tensor, scaled if needed (it underflows when P(e) is below
    // the smallest double). A tensor of pot_list passed through belongs to the clique or to another
    // message
    const Arc arc(from_id, to_id);
    int       exponent = 0;
    if (!pot_list.exists(new_pot)) {
      if (!_arc_to_created_tensors_.exists(arc)) { _arc_to_created_tensors_.insert(arc, new_pot); }
      const auto sched_pot
          = static_cast< const ScheduleMultiDim< Tensor< GUM_SCALAR > >* >(new_pot);
      if (sched_pot->containsMultiDim())
        exponent = _scaleMessage_(const_cast< Tensor< GUM_SCALAR >& >(sched_pot->multiDim()));
    }

    _separator_tensors_[arc] = new_pot;
    auto& state              = _message_states_[arc];
    state.computed           = true;
    state.exponent           = exponent;
    // scaled by the combinations too otherwise
    state.exponent_known = !_scaled_combinations_ && !_scaled_ss_cliques_.contains(from_id);
  }

  // performs a whole inference
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyInference< GUM_SCALAR >::makeInference_() {
    if (_use_schedules_) {
      Schedule schedule;

      // collect messages for all single targets
      for (const auto node: this->targets()) {
        // perform only collects in the join tree for nodes that have
        // not received hard evidence (those that received hard evidence were
        // not included into the join tree for speed-up reasons)
        if (_graph_.exists(node)) {
          _collectMessage_(schedule, _node_to_clique_[node], _node_to_clique_[node]);
        }
      }

      // collect messages for all set targets
      // by parsing _joint_target_to_clique_, we ensure that the cliques that
      // are referenced belong to the join tree (even if some of the nodes in
      // their associated joint_target do not belong to _graph_)
      for (const auto& set: _joint_target_to_clique_)
        _collectMessage_(schedule, set.second, set.second);

      // really perform the computations
      this->scheduler().execute(schedule);
    } else {
      // collect messages for all single targets
      for (const auto node: this->targets()) {
        // perform only collects in the join tree for nodes that have
        // not received hard evidence (those that received hard evidence were
        // not included into the join tree for speed-up reasons)
        if (_graph_.exists(node)) {
          _collectMessage_(_node_to_clique_[node], _node_to_clique_[node]);
        }
      }

      // collect messages for all set targets
      // by parsing _joint_target_to_clique_, we ensure that the cliques that
      // are referenced belong to the join tree (even if some of the nodes in
      // their associated joint_target do not belong to _graph_)
      for (const auto& set: _joint_target_to_clique_)
        _collectMessage_(set.second, set.second);
    }
  }

  /// returns a fresh tensor proportional to P(1st arg,evidence)
  template < GUM_Numeric GUM_SCALAR >
  Tensor< GUM_SCALAR >*
      ShaferShenoyInference< GUM_SCALAR >::unnormalizedJointPosterior_(NodeId id) {
    const auto compute = [this, id]() {
      if (_use_schedules_) {
        Schedule schedule;
        return _unnormalizedJointPosterior_(schedule, id);
      }
      return _unnormalizedJointPosterior_(id);
    };

    return computeWithScalingRetry(compute, [this]() { return _scaleTheCombinations_(); });
  }

  /// puts back the plain combination. The cliques not invalidated keep their scaled products: their
  /// messages have an unknown exponent until they are combined again
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyInference< GUM_SCALAR >::_resetTheCombinations_() {
    if (!_scaled_combinations_) return;
    _scaled_combinations_ = false;
    for (const auto& [clique, tensors]: _clique_tensors_)
      if (tensors.size() > 1) _scaled_ss_cliques_.insert(clique);
    _combination_op_ = SSNewmultiTensor< GUM_SCALAR >;
  }

  /// scales all the products from now on (the messages are computed again on demand)
  template < GUM_Numeric GUM_SCALAR >
  bool ShaferShenoyInference< GUM_SCALAR >::_scaleTheCombinations_() {
    if (_scaled_combinations_) return false;
    _scaled_combinations_ = true;
    _combination_op_      = multiplyAndScale< GUM_SCALAR >;

    // the products of the cliques are combined again by the new operator, the tree is kept
    for (auto& [clique, pot]: _clique_ss_tensor_)
      if (_clique_tensors_[clique].size() > 1) {
        delete pot;
        pot = nullptr;
      }
    _combineCliqueTensors_();
    _clearAllMessages_();
    return true;
  }

  /// returns a fresh tensor proportional to P(1st arg,evidence)
  template < GUM_Numeric GUM_SCALAR >
  Tensor< GUM_SCALAR >*
      ShaferShenoyInference< GUM_SCALAR >::_unnormalizedJointPosterior_(Schedule& schedule,
                                                                        NodeId    id) {
    const auto& bn = this->BN();

    // hard evidence do not belong to the join tree
    // # TODO: check for sets of inconsistent hard evidence
    if (this->hardEvidenceNodes().contains(id)) {
      return new Tensor< GUM_SCALAR >(*(this->evidence()[id]));
    }

    auto& scheduler = this->scheduler();

    // if we still need to perform some inference task, do it (this should
    // already have been done by makeInference_)
    const NodeId clique_of_id = _node_to_clique_[id];
    _collectMessage_(schedule, clique_of_id, clique_of_id);

    // now we just need to create the product of the tensors of the clique
    // containing id with the messages received by this clique and
    // marginalize out all variables except id
    _ScheduleMultiDimSet_ pot_list;
    if (_clique_ss_tensor_[clique_of_id] != nullptr)
      pot_list.insert(_clique_ss_tensor_[clique_of_id]);

    // add the messages sent by adjacent nodes to targetClique
    for (const auto other: _JT_->neighbours(clique_of_id))
      pot_list.insert(_separator_tensors_[Arc(other, clique_of_id)]);

    // get the set of variables that need be removed from the tensors
    const NodeSet&   nodes = _JT_->clique(clique_of_id);
    gum::VariableSet kept_vars{&(bn.variable(id))};
    gum::VariableSet del_vars(nodes.size());
    for (const auto node: nodes) {
      if (node != id) del_vars.insert(&(bn.variable(node)));
    }

    // pot_list now contains all the tensors to multiply and marginalize
    // => combine the messages
    auto resulting_pot = const_cast< ScheduleMultiDim< Tensor< GUM_SCALAR > >* >(
        static_cast< const ScheduleMultiDim< Tensor< GUM_SCALAR > >* >(
            _marginalizeOut_(schedule, pot_list, del_vars, kept_vars)));
    Tensor< GUM_SCALAR >* joint = nullptr;

    scheduler.execute(schedule);

    // if pot already existed, create a copy, so that we can put it into
    // the _target_posteriors_ property
    if (pot_list.exists(resulting_pot)) {
      joint = new Tensor< GUM_SCALAR >(resulting_pot->multiDim());
    } else {
      joint = resulting_pot->exportMultiDim();
    }

    // check that the joint posterior is different from a 0 vector: this would
    // indicate that some hard evidence are not compatible (their joint
    // probability is equal to 0)
    bool nonzero_found = false;
    for (Instantiation inst(*joint); !inst.end(); ++inst) {
      if (joint->get(inst)) {
        nonzero_found = true;
        break;
      }
    }
    if (!nonzero_found) {
      // remove joint from memory to avoid memory leaks
      delete joint;
      GUM_ERROR(IncompatibleEvidence,
                "some evidence entered into the Bayes "
                "net are incompatible (their joint proba = 0)");
    }
    return joint;
  }

  /// returns a fresh tensor proportional to P(1st arg,evidence)
  template < GUM_Numeric GUM_SCALAR >
  Tensor< GUM_SCALAR >*
      ShaferShenoyInference< GUM_SCALAR >::_unnormalizedJointPosterior_(NodeId id) {
    const auto& bn = this->BN();

    // hard evidence do not belong to the join tree
    // # TODO: check for sets of inconsistent hard evidence
    if (this->hardEvidenceNodes().contains(id)) {
      return new Tensor< GUM_SCALAR >(*(this->evidence()[id]));
    }

    // if we still need to perform some inference task, do it (this should
    // already have been done by makeInference_)
    NodeId clique_of_id = _node_to_clique_[id];
    _collectMessage_(clique_of_id, clique_of_id);

    // now we just need to create the product of the tensors of the clique
    // containing id with the messages received by this clique and
    // marginalize out all variables except id
    _ScheduleMultiDimSet_ pot_list;
    if (_clique_ss_tensor_[clique_of_id] != nullptr)
      pot_list.insert(_clique_ss_tensor_[clique_of_id]);

    // add the messages sent by adjacent nodes to targetClique
    for (const auto other: _JT_->neighbours(clique_of_id))
      pot_list.insert(_separator_tensors_[Arc(other, clique_of_id)]);

    // get the set of variables that need be removed from the tensors
    const NodeSet&   nodes = _JT_->clique(clique_of_id);
    gum::VariableSet kept_vars{&(bn.variable(id))};
    gum::VariableSet del_vars(nodes.size());
    for (const auto node: nodes) {
      if (node != id) del_vars.insert(&(bn.variable(node)));
    }

    // pot_list now contains all the tensors to multiply and marginalize
    // => combine the messages
    auto resulting_pot = const_cast< ScheduleMultiDim< Tensor< GUM_SCALAR > >* >(
        static_cast< const ScheduleMultiDim< Tensor< GUM_SCALAR > >* >(
            _marginalizeOut_(pot_list, del_vars, kept_vars)));
    Tensor< GUM_SCALAR >* joint = nullptr;

    // if pot already existed, create a copy, so that we can put it into
    // the _target_posteriors_ property
    if (pot_list.exists(resulting_pot)) {
      joint = new Tensor< GUM_SCALAR >(resulting_pot->multiDim());
    } else {
      joint = resulting_pot->exportMultiDim();
      delete resulting_pot;
    }

    // check that the joint posterior is different from a 0 vector: this would
    // indicate that some hard evidence are not compatible (their joint
    // probability is equal to 0)
    bool nonzero_found = false;
    for (Instantiation inst(*joint); !inst.end(); ++inst) {
      if (joint->get(inst)) {
        nonzero_found = true;
        break;
      }
    }
    if (!nonzero_found) {
      // remove joint from memory to avoid memory leaks
      delete joint;
      GUM_ERROR(IncompatibleEvidence,
                "some evidence entered into the Bayes "
                "net are incompatible (their joint proba = 0)");
    }
    return joint;
  }

  /// returns the posterior of a given variable
  template < GUM_Numeric GUM_SCALAR >
  const Tensor< GUM_SCALAR >& ShaferShenoyInference< GUM_SCALAR >::posterior_(NodeId id) {
    // check if we have already computed the posterior
    if (_target_posteriors_.exists(id)) { return *(_target_posteriors_[id]); }

    // compute the joint posterior and normalize
    auto joint = unnormalizedJointPosterior_(id);
    if (joint->sum() != 1)   // hard test for ReadOnly CPT (as aggregator)
      joint->normalize();
    _target_posteriors_.insert(id, joint);

    return *joint;
  }

  /// returns the marginal a posteriori proba of a given node
  template < GUM_Numeric GUM_SCALAR >
  Tensor< GUM_SCALAR >*
      ShaferShenoyInference< GUM_SCALAR >::unnormalizedJointPosterior_(const NodeSet& set) {
    const auto compute = [this, &set]() {
      if (_use_schedules_) {
        Schedule schedule;
        return _unnormalizedJointPosterior_(schedule, set);
      }
      return _unnormalizedJointPosterior_(set);
    };

    return computeWithScalingRetry(compute, [this]() { return _scaleTheCombinations_(); });
  }

  /// returns the marginal a posteriori proba of a given node
  template < GUM_Numeric GUM_SCALAR >
  Tensor< GUM_SCALAR >*
      ShaferShenoyInference< GUM_SCALAR >::_unnormalizedJointPosterior_(Schedule&      schedule,
                                                                        const NodeSet& set) {
    // hard evidence do not belong to the join tree, so extract the nodes
    // from targets that are not hard evidence
    NodeSet targets = set, hard_ev_nodes;
    for (const auto node: this->hardEvidenceNodes()) {
      if (targets.contains(node)) {
        targets.erase(node);
        hard_ev_nodes.insert(node);
      }
    }

    auto& scheduler = this->scheduler();

    // if all the nodes have received hard evidence, then compute the
    // joint posterior directly by multiplying the hard evidence tensors
    const auto& evidence = this->evidence();
    if (targets.empty()) {
      if (set.size() == 1) {
        return new Tensor< GUM_SCALAR >(*evidence[*set.begin()]);
      } else {
        _ScheduleMultiDimSet_ pot_list;
        for (const auto node: set) {
          auto new_pot_ev = schedule.insertTable< Tensor< GUM_SCALAR > >(*evidence[node], false);
          pot_list.insert(new_pot_ev);
        }

        // combine all the tensors of the nodes in set
        MultiDimCombinationDefault< Tensor< GUM_SCALAR > > fast_combination(_combination_op_);
        const IScheduleMultiDim* pot = fast_combination.schedule(schedule, pot_list);
        auto schedule_pot            = const_cast< ScheduleMultiDim< Tensor< GUM_SCALAR > >* >(
            static_cast< const ScheduleMultiDim< Tensor< GUM_SCALAR > >* >(pot));
        scheduler.execute(schedule);
        auto result = schedule_pot->exportMultiDim();

        return result;
      }
    }


    // if we still need to perform some inference task, do it: so, first,
    // determine the clique on which we should perform collect to compute
    // the unnormalized joint posterior of a set of nodes containing "targets"
    NodeId clique_of_set;
    if (auto ptr_clique = _joint_target_to_clique_.tryGet(set)) {
      clique_of_set = *ptr_clique;
    } else {
      // here, the precise set of targets does not belong to the set of targets
      // defined by the user. So we will try to find a clique in the junction
      // tree that contains "targets":

      // 1/ we should check that all the nodes belong to the join tree
      for (const auto node: targets) {
        if (!_graph_.exists(node)) {
          GUM_ERROR(UndefinedElement,
                    "The variable " << this->BN().variable(node).name() << "(" << node
                                    << ") does not belong to this optimized inference.")
        }
      }

      // 2/ the clique created by the first eliminated node among target is the
      // one we are looking for
      const std::vector< NodeId >& JT_elim_order = _triangulation_->eliminationOrder();

      NodeProperty< int > elim_order(Size(JT_elim_order.size()));
      for (std::size_t i = std::size_t(0), size = JT_elim_order.size(); i < size; ++i)
        elim_order.insert(JT_elim_order[i], (int)i);
      NodeId first_eliminated_node = *(targets.begin());
      int    elim_number           = elim_order[first_eliminated_node];
      for (const auto node: targets) {
        if (elim_order[node] < elim_number) {
          elim_number           = elim_order[node];
          first_eliminated_node = node;
        }
      }

      clique_of_set = _triangulation_->createdJunctionTreeClique(first_eliminated_node);


      // 3/ check that clique_of_set contains the all the nodes in the target
      const NodeSet& clique_nodes = _JT_->clique(clique_of_set);
      for (const auto node: targets) {
        if (!clique_nodes.contains(node)) {
          GUM_ERROR(UndefinedElement,
                    this->BN().names(set) << "(" << set << ")"
                                          << " is not addressable in this optimized inference.")
        }
      }

      // add the discovered clique to  _joint_target_to_clique_
      _joint_target_to_clique_.insert(set, clique_of_set);
    }

    // now perform a collect on the clique
    _collectMessage_(schedule, clique_of_set, clique_of_set);

    // now we just need to create the product of the tensors of the clique
    // containing set with the messages received by this clique and
    // marginalize out all variables except set
    _ScheduleMultiDimSet_ pot_list;
    if (_clique_ss_tensor_[clique_of_set] != nullptr) {
      auto pot = _clique_ss_tensor_[clique_of_set];
      if (!schedule.existsScheduleMultiDim(pot->id())) schedule.emplaceScheduleMultiDim(*pot);
      pot_list.insert(_clique_ss_tensor_[clique_of_set]);
    }

    // add the messages sent by adjacent nodes to targetClique
    for (const auto other: _JT_->neighbours(clique_of_set)) {
      const auto pot = _separator_tensors_[Arc(other, clique_of_set)];
      if (pot != nullptr) pot_list.insert(pot);
    }


    // get the set of variables that need be removed from the tensors
    const NodeSet&   nodes = _JT_->clique(clique_of_set);
    gum::VariableSet del_vars(nodes.size());
    gum::VariableSet kept_vars(targets.size());
    const auto&      bn = this->BN();
    for (const auto node: nodes) {
      if (!targets.contains(node)) {
        del_vars.insert(&(bn.variable(node)));
      } else {
        kept_vars.insert(&(bn.variable(node)));
      }
    }

    // pot_list now contains all the tensors to multiply and marginalize
    // => combine the messages
    const IScheduleMultiDim* new_pot = _marginalizeOut_(schedule, pot_list, del_vars, kept_vars);
    scheduler.execute(schedule);
    ScheduleMultiDim< Tensor< GUM_SCALAR > >* resulting_pot
        = const_cast< ScheduleMultiDim< Tensor< GUM_SCALAR > >* >(
            static_cast< const ScheduleMultiDim< Tensor< GUM_SCALAR > >* >(new_pot));

    // if pot already existed, create a copy, so that we can put it into
    // the _target_posteriors_ property
    Tensor< GUM_SCALAR >* joint = nullptr;
    if (pot_list.exists(resulting_pot)) {
      joint = new Tensor< GUM_SCALAR >(resulting_pot->multiDim());
    } else {
      joint = resulting_pot->exportMultiDim();
    }

    // check that the joint posterior is different from a 0 vector: this would
    // indicate that some hard evidence are not compatible
    bool nonzero_found = false;
    for (Instantiation inst(*joint); !inst.end(); ++inst) {
      if ((*joint)[inst]) {
        nonzero_found = true;
        break;
      }
    }
    if (!nonzero_found) {
      // remove joint from memory to avoid memory leaks
      delete joint;
      GUM_ERROR(IncompatibleEvidence,
                "some evidence entered into the Bayes "
                "net are incompatible (their joint proba = 0)");
    }

    // if there exists some nodes in the set of targets that received hard evidence,
    // then the joint Tensor needs be multiplied by the evidence tensors of
    // these nodes
    if (!hard_ev_nodes.empty()) {
      _TensorSet_ pot_list;
      pot_list.insert(joint);
      const auto& hard_evidence = this->evidence();
      for (const auto node: hard_ev_nodes)
        pot_list.insert(hard_evidence[node]);
      MultiDimCombinationDefault< Tensor< GUM_SCALAR > > combine(_combination_op_);
      Tensor< GUM_SCALAR >*                              new_joint = combine.execute(pot_list);
      delete joint;
      joint = new_joint;
    }

    return joint;
  }

  /// returns the marginal a posteriori proba of a given node
  template < GUM_Numeric GUM_SCALAR >
  Tensor< GUM_SCALAR >*
      ShaferShenoyInference< GUM_SCALAR >::_unnormalizedJointPosterior_(const NodeSet& set) {
    // hard evidence do not belong to the join tree, so extract the nodes
    // from targets that are not hard evidence
    NodeSet targets = set, hard_ev_nodes;
    for (const auto node: this->hardEvidenceNodes()) {
      if (targets.contains(node)) {
        targets.erase(node);
        hard_ev_nodes.insert(node);
      }
    }

    // if all the nodes have received hard evidence, then compute the
    // joint posterior directly by multiplying the hard evidence tensors
    const auto& evidence = this->evidence();
    if (targets.empty()) {
      if (set.size() == 1) {
        return new Tensor< GUM_SCALAR >(*evidence[*set.begin()]);
      } else {
        _TensorSet_ pot_list;
        for (const auto node: set) {
          pot_list.insert(evidence[node]);
        }

        // combine all the tensors of the nodes in set
        MultiDimCombinationDefault< Tensor< GUM_SCALAR > > fast_combination(_combination_op_);
        const Tensor< GUM_SCALAR >*                        pot = fast_combination.execute(pot_list);

        return const_cast< Tensor< GUM_SCALAR >* >(pot);
      }
    }


    // if we still need to perform some inference task, do it: so, first,
    // determine the clique on which we should perform collect to compute
    // the unnormalized joint posterior of a set of nodes containing "targets"
    NodeId clique_of_set;
    if (auto ptr_clique = _joint_target_to_clique_.tryGet(set)) {
      clique_of_set = *ptr_clique;
    } else {
      // here, the precise set of targets does not belong to the set of targets
      // defined by the user. So we will try to find a clique in the junction
      // tree that contains "targets":

      // 1/ we should check that all the nodes belong to the join tree
      for (const auto node: targets) {
        if (!_graph_.exists(node)) {
          GUM_ERROR(UndefinedElement,
                    node << " cannot be a query in the optimized inference (w.r.t the declared "
                            "targets/evidence)")
        }
      }

      // 2/ the clique created by the first eliminated node among target is the
      // one we are looking for
      const std::vector< NodeId >& JT_elim_order = _triangulation_->eliminationOrder();

      NodeProperty< int > elim_order(Size(JT_elim_order.size()));
      for (std::size_t i = std::size_t(0), size = JT_elim_order.size(); i < size; ++i)
        elim_order.insert(JT_elim_order[i], (int)i);
      NodeId first_eliminated_node = *(targets.begin());
      int    elim_number           = elim_order[first_eliminated_node];
      for (const auto node: targets) {
        if (elim_order[node] < elim_number) {
          elim_number           = elim_order[node];
          first_eliminated_node = node;
        }
      }

      clique_of_set = _triangulation_->createdJunctionTreeClique(first_eliminated_node);

      // 3/ check that clique_of_set contains the all the nodes in the target
      const NodeSet& clique_nodes = _JT_->clique(clique_of_set);
      for (const auto node: targets) {
        if (!clique_nodes.contains(node)) {
          GUM_ERROR(UndefinedElement,
                    this->BN().names(set) << "(" << set << ")"
                                          << " is not addressable in this optimized inference.")
        }
      }

      // add the discovered clique to  _joint_target_to_clique_
      _joint_target_to_clique_.insert(set, clique_of_set);
    }

    // now perform a collect on the clique
    _collectMessage_(clique_of_set, clique_of_set);

    // now we just need to create the product of the tensors of the clique
    // containing set with the messages received by this clique and
    // marginalize out all variables except set
    _ScheduleMultiDimSet_ pot_list;
    if (_clique_ss_tensor_[clique_of_set] != nullptr) {
      auto pot = _clique_ss_tensor_[clique_of_set];
      if (pot != nullptr) pot_list.insert(_clique_ss_tensor_[clique_of_set]);
    }

    // add the messages sent by adjacent nodes to targetClique
    for (const auto other: _JT_->neighbours(clique_of_set)) {
      const auto pot = _separator_tensors_[Arc(other, clique_of_set)];
      if (pot != nullptr) pot_list.insert(pot);
    }

    // get the set of variables that need be removed from the tensors
    const NodeSet&   nodes = _JT_->clique(clique_of_set);
    gum::VariableSet del_vars(nodes.size());
    gum::VariableSet kept_vars(targets.size());
    const auto&      bn = this->BN();
    for (const auto node: nodes) {
      if (!targets.contains(node)) {
        del_vars.insert(&(bn.variable(node)));
      } else {
        kept_vars.insert(&(bn.variable(node)));
      }
    }

    // pot_list now contains all the tensors to multiply and marginalize
    // => combine the messages
    const IScheduleMultiDim* new_pot = _marginalizeOut_(pot_list, del_vars, kept_vars);
    ScheduleMultiDim< Tensor< GUM_SCALAR > >* resulting_pot
        = const_cast< ScheduleMultiDim< Tensor< GUM_SCALAR > >* >(
            static_cast< const ScheduleMultiDim< Tensor< GUM_SCALAR > >* >(new_pot));

    // if pot already existed, create a copy, so that we can put it into
    // the  _target_posteriors_ property
    Tensor< GUM_SCALAR >* joint = nullptr;
    if (pot_list.exists(resulting_pot)) {
      joint = new Tensor< GUM_SCALAR >(resulting_pot->multiDim());
    } else {
      joint = resulting_pot->exportMultiDim();
      delete new_pot;
    }

    // check that the joint posterior is different from a 0 vector: this would
    // indicate that some hard evidence are not compatible
    bool nonzero_found = false;
    for (Instantiation inst(*joint); !inst.end(); ++inst) {
      if ((*joint)[inst]) {
        nonzero_found = true;
        break;
      }
    }
    if (!nonzero_found) {
      // remove joint from memory to avoid memory leaks
      delete joint;
      GUM_ERROR(IncompatibleEvidence,
                "some evidence entered into the Bayes "
                "net are incompatible (their joint proba = 0)");
    }

    // if there exists some nodes in the set of targets that received hard evidence,
    // then the joint Tensor needs be multiplied by the evidence tensors of
    // these nodes
    if (!hard_ev_nodes.empty()) {
      _TensorSet_ pot_list;
      pot_list.insert(joint);
      const auto& hard_evidence = this->evidence();
      for (const auto node: hard_ev_nodes)
        pot_list.insert(hard_evidence[node]);
      MultiDimCombinationDefault< Tensor< GUM_SCALAR > > combine(_combination_op_);
      Tensor< GUM_SCALAR >*                              new_joint = combine.execute(pot_list);
      delete joint;
      joint = new_joint;
    }

    return joint;
  }

  /// returns the posterior of a given set of variables
  template < GUM_Numeric GUM_SCALAR >
  const Tensor< GUM_SCALAR >&
      ShaferShenoyInference< GUM_SCALAR >::jointPosterior_(const NodeSet& set) {
    // check if we have already computed the posterior
    if (_joint_target_posteriors_.exists(set)) { return *(_joint_target_posteriors_[set]); }

    // compute the joint posterior and normalize
    auto joint = unnormalizedJointPosterior_(set);
    joint->normalize();
    _joint_target_posteriors_.insert(set, joint);

    return *joint;
  }

  /// returns the posterior of a given set of variables
  template < GUM_Numeric GUM_SCALAR >
  const Tensor< GUM_SCALAR >&
      ShaferShenoyInference< GUM_SCALAR >::jointPosterior_(const NodeSet& wanted_target,
                                                           const NodeSet& declared_target) {
    // check if we have already computed the posterior of wanted_target
    if (_joint_target_posteriors_.exists(wanted_target))
      return *(_joint_target_posteriors_[wanted_target]);

    // here, we will have to compute the posterior of declared_target and
    // marginalize out all the variables that do not belong to wanted_target

    // check if we have already computed the posterior of declared_target
    if (!_joint_target_posteriors_.exists(declared_target)) { jointPosterior_(declared_target); }

    // marginalize out all the variables that do not belong to wanted_target
    const auto&      bn = this->BN();
    gum::VariableSet del_vars;
    for (const auto node: declared_target)
      if (!wanted_target.contains(node)) del_vars.insert(&(bn.variable(node)));
    auto pot
        = new Tensor< GUM_SCALAR >(_joint_target_posteriors_[declared_target]->sumOut(del_vars));

    // save the result into the cache. wanted_target is a subset of declared_target: it belongs to
    // the same clique, which tells when the cached posterior is outdated
    _joint_target_posteriors_.insert(wanted_target, pot);
    if (auto clique = _joint_target_to_clique_.tryGet(declared_target)) {
      const NodeId clique_id = *clique;   // copied: the insertion may resize the table
      if (!_joint_target_to_clique_.exists(wanted_target))
        _joint_target_to_clique_.insert(wanted_target, clique_id);
    }

    return *pot;
  }

  template < GUM_Numeric GUM_SCALAR >
  GUM_SCALAR ShaferShenoyInference< GUM_SCALAR >::evidenceProbability() {
    return std::exp2(evidenceLog2Probability());
  }

  template < GUM_Numeric GUM_SCALAR >
  GUM_SCALAR ShaferShenoyInference< GUM_SCALAR >::evidenceLog2Probability() {
    // all the nodes are needed: no d-separation pruning, and a pruned junction tree is discarded
    _dsep_pruning_ = false;
    if (_is_jt_pruned_) {
      _is_new_jt_needed_ = true;
      this->setOutdatedStructureState_();
    }

    // put back the pruning, also if an exception is raised
    struct Restorer_ {
      ShaferShenoyInference< GUM_SCALAR >& ss;

      ~Restorer_() { ss._dsep_pruning_ = true; }
    } const restorer{*this};

    // log2 P(e) is the sum of the masses of the connected components (computed from the messages
    // sent toward their roots) and of the constants (CPTs whose variables all received hard
    // evidence)
    const auto compute = [this]() {
      this->makeInference();
      if (_use_schedules_) {
        Schedule schedule;
        for (const auto root: _roots_)
          _collectMessage_(schedule, root, root);
        this->scheduler().execute(schedule);
      } else {
        for (const auto root: _roots_)
          _collectMessage_(root, root);
      }

      GUM_SCALAR log2_mass = 0;
      for (const auto root: _roots_)
        log2_mass += _log2ComponentMass_(root);
      for (const auto& projected_cpt: _constants_)
        log2_mass += std::log2(projected_cpt.second);
      return log2_mass;
    };

    // a null clique mass may come from an underflow of the products (see _scaleTheCombinations_):
    // only a null mass with scaled products is an impossible evidence, P(e) = 0
    try {
      return computeWithScalingRetry(compute, [this]() { return _scaleTheCombinations_(); });
    } catch (const IncompatibleEvidence&) { return -std::numeric_limits< GUM_SCALAR >::infinity(); }
  }

  // scales a new tensor of a message if needed
  template < GUM_Numeric GUM_SCALAR >
  int ShaferShenoyInference< GUM_SCALAR >::_scaleMessage_(Tensor< GUM_SCALAR >& t) {
    return scaleIfBeyond(t, _message_exponent_limit_);
  }

  // the binary logarithm of the mass of the connected component of the junction tree containing
  // root, from the messages sent toward root
  template < GUM_Numeric GUM_SCALAR >
  GUM_SCALAR ShaferShenoyInference< GUM_SCALAR >::_log2ComponentMass_(NodeId root) {
    const auto& bn     = this->BN();
    const auto  tensor = [](const IScheduleMultiDim* pot) {
      return &(static_cast< const ScheduleMultiDim< Tensor< GUM_SCALAR > >* >(pot)->multiDim());
    };

    // a depth-first traversal from root: (clique, its parent), root being its own parent
    GUM_SCALAR                                 log2_mass = 0;
    std::vector< std::pair< NodeId, NodeId > > stack{{root, root}};
    while (!stack.empty()) {
      const auto [clique, parent] = stack.back();
      stack.pop_back();
      for (const auto child: _JT_->neighbours(clique))
        if (child != parent) stack.emplace_back(child, clique);

      // the exponent of the message sent to the parent; if unknown, log2 B_c - log2 M_(c->p)
      if (clique != parent) {
        if (const auto& state = _message_states_[Arc(clique, parent)]; state.exponent_known) {
          log2_mass += GUM_SCALAR(state.exponent);
          continue;
        }
        std::vector< const Tensor< GUM_SCALAR >* > message;
        if (const auto pot = _separator_tensors_[Arc(clique, parent)]; pot != nullptr)
          message.push_back(tensor(pot));
        log2_mass -= log2MassOfProduct(message, bn.variables(_JT_->separator(clique, parent)));
      }

      // B_c: the tensors of the clique (not their product, whose scale may be unknown, see
      // _scaleTheCombinations_) and the messages sent by its children. A null mass of root is
      // propagated from any null message of the component
      std::vector< const Tensor< GUM_SCALAR >* > pots;
      for (const auto pot: _clique_tensors_[clique])
        pots.push_back(tensor(pot));
      for (const auto child: _JT_->neighbours(clique)) {
        if (child == parent) continue;
        if (const auto message = _separator_tensors_[Arc(child, clique)]; message != nullptr)
          pots.push_back(tensor(message));
      }
      const GUM_SCALAR log2_clique_mass
          = log2MassOfProduct(pots, bn.variables(_JT_->clique(clique)));
      if (!std::isfinite(log2_clique_mass)) {
        GUM_ERROR(IncompatibleEvidence,
                  "some evidence entered into the Bayes "
                  "net are incompatible (their joint proba = 0)");
      }
      log2_mass += log2_clique_mass;
    }
    return log2_mass;
  }

  template < GUM_Numeric GUM_SCALAR >
  Tensor< GUM_SCALAR > SSNewmultiTensor(const Tensor< GUM_SCALAR >& t1,
                                        const Tensor< GUM_SCALAR >& t2) {
    return t1 * t2;
  }

  template < GUM_Numeric GUM_SCALAR >
  Tensor< GUM_SCALAR > SSNewprojTensor(const Tensor< GUM_SCALAR >& t1,
                                       const gum::VariableSet&     del_vars) {
    return t1.sumOut(del_vars);
  }

  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyInference< GUM_SCALAR >::onStateChanged_() {}

} /* namespace gum */

#endif   // DOXYGEN_SHOULD_SKIP_THIS
