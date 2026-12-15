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
 * Markov random fields.
 *
 * @author Christophe GONZALES(_at_AMU) and Pierre-Henri WUILLEMIN(_at_LIP6)
 */

#include <vector>

#include <agrum/MRF/inference/ShaferShenoyMRFInference.h>   // to ease IDE parser
#ifndef DOXYGEN_SHOULD_SKIP_THIS
#  include <algorithm>
#  include <cmath>
#  include <vector>

#  include <agrum/base/graphs/algorithms/binaryJoinTreeConverterDefault.h>
#  include <agrum/base/multidim/instantiation.h>
#  include <agrum/base/multidim/utils/operators/multiDimCombineAndProjectDefault.h>
#  include <agrum/base/multidim/utils/operators/multiDimProjection.h>
#  include <agrum/MRF/inference/ShaferShenoyMRFInference.h>

namespace gum {
  // default constructor
  template < GUM_Numeric GUM_SCALAR >
  ShaferShenoyMRFInference< GUM_SCALAR >::ShaferShenoyMRFInference(
      const IMarkovRandomField< GUM_SCALAR >* MN,
      bool                                    use_binary_join_tree) :
      JointTargetedMRFInference< GUM_SCALAR >(MN), EvidenceMRFInference< GUM_SCALAR >(MN),
      _use_binary_join_tree_(use_binary_join_tree) {
    // create a default triangulation (the user can change it afterwards)
    _triangulation_ = new DefaultTriangulation;

    // for each node in the MRF, assign the set of factors that contain it
    const auto& graph = this->MRF().internalGraph();
    _node_to_factors_.resize(graph.size());
    _TensorSet_ empty;
    for (const auto node: graph)
      _node_to_factors_.insert(node, empty);
    for (const auto& factor: this->MRF().factors()) {
      for (const auto node: factor.first) {
        _node_to_factors_[node].insert(factor.second);
      }
    }

    // for debugging purposes
    GUM_CONSTRUCTOR(ShaferShenoyMRFInference);
  }

  // destructor
  template < GUM_Numeric GUM_SCALAR >
  ShaferShenoyMRFInference< GUM_SCALAR >::~ShaferShenoyMRFInference() {
    // remove all the tensors created during the last message passing
    for (const auto& pot: _arc_to_created_tensors_)
      delete pot.second;

    // remove all the tensors in _clique_ss_tensor_ that do not belong
    // to _clique_tensors_: in this case, those tensors have been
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
    GUM_DESTRUCTOR(ShaferShenoyMRFInference);
  }

  /// set a new triangulation algorithm
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyMRFInference< GUM_SCALAR >::setTriangulation(
      const Triangulation& new_triangulation) {
    delete _triangulation_;
    _triangulation_    = new_triangulation.newFactory();
    _is_new_jt_needed_ = true;
    this->setOutdatedStructureState_();
  }

  /// returns the current join tree used
  template < GUM_Numeric GUM_SCALAR >
  const JoinTree* ShaferShenoyMRFInference< GUM_SCALAR >::joinTree() {
    if (_is_new_jt_needed_) _createNewJT_();

    return _JT_;
  }

  /// returns the current junction tree
  template < GUM_Numeric GUM_SCALAR >
  const JunctionTree* ShaferShenoyMRFInference< GUM_SCALAR >::junctionTree() {
    if (_is_new_jt_needed_) _createNewJT_();

    return _junctionTree_;
  }

  /// sets the operator for performing the projections
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyMRFInference< GUM_SCALAR >::_setProjectionFunction_(
      Tensor< GUM_SCALAR > (*proj)(const Tensor< GUM_SCALAR >&, const gum::VariableSet&)) {
    _projection_op_ = proj;

    // indicate that all messages need be reconstructed to take into account
    // the change in of the projection operator
    _invalidateAllMessages_();
  }

  /// sets the operator for performing the combinations
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyMRFInference< GUM_SCALAR >::_setCombinationFunction_(
      Tensor< GUM_SCALAR > (*comb)(const Tensor< GUM_SCALAR >&, const Tensor< GUM_SCALAR >&)) {
    _combination_op_ = comb;

    // indicate that all messages need be reconstructed to take into account
    // the change of the combination operator
    _invalidateAllMessages_();
  }

  /// remove all the messages and the tensors they created (the posteriors are kept)
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyMRFInference< GUM_SCALAR >::_clearAllMessages_() {
    // remove all the messages computed
    for (auto& pot: _separator_tensors_)
      pot.second = nullptr;

    for (auto& mess_computed: _messages_computed_)
      mess_computed.second = false;

    // remove all the created tensors kept on the arcs
    for (const auto& pot: _arc_to_created_tensors_)
      if (pot.second != nullptr) delete pot.second;
    _arc_to_created_tensors_.clear();
  }

  /// invalidate all messages, posteriors and created tensors
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyMRFInference< GUM_SCALAR >::_invalidateAllMessages_() {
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

  /// fired when a new evidence is inserted
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyMRFInference< GUM_SCALAR >::onEvidenceAdded_(const NodeId id,
                                                                bool         isHardEvidence) {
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
  void ShaferShenoyMRFInference< GUM_SCALAR >::onEvidenceErased_(const NodeId id,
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
  void ShaferShenoyMRFInference< GUM_SCALAR >::onAllEvidenceErased_(bool has_hard_evidence) {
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
  void ShaferShenoyMRFInference< GUM_SCALAR >::onEvidenceChanged_(const NodeId id,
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

  /// fired after a new target is inserted
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyMRFInference< GUM_SCALAR >::onMarginalTargetAdded_(const NodeId id) {}

  /// fired before a target is removed
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyMRFInference< GUM_SCALAR >::onMarginalTargetErased_(const NodeId id) {}

  /// fired after a new set target is inserted
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyMRFInference< GUM_SCALAR >::onJointTargetAdded_(const NodeSet& set) {}

  /// fired before a set target is removed
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyMRFInference< GUM_SCALAR >::onJointTargetErased_(const NodeSet& set) {}

  /// fired after all the nodes of the MRF are added as single targets
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyMRFInference< GUM_SCALAR >::onAllMarginalTargetsAdded_() {}

  /// fired before a all the single_targets are removed
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyMRFInference< GUM_SCALAR >::onAllMarginalTargetsErased_() {}

  /// fired after a new Markov net has been assigned to the engine
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyMRFInference< GUM_SCALAR >::onMRFChanged_(
      const IMarkovRandomField< GUM_SCALAR >* mn) {}

  /// fired before a all the joint_targets are removed
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyMRFInference< GUM_SCALAR >::onAllJointTargetsErased_() {}

  /// fired before a all the single and joint_targets are removed
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyMRFInference< GUM_SCALAR >::onAllTargetsErased_() {}

  // check whether a new junction tree is really needed for the next inference
  template < GUM_Numeric GUM_SCALAR >
  bool ShaferShenoyMRFInference< GUM_SCALAR >::_isNewJTNeeded_() const {
    // if we do not have a JT or if _new_jt_needed_ is set to true, then
    // we know that we need to create a new join tree
    if ((_JT_ == nullptr) || _is_new_jt_needed_) return true;

    // if some targets do not belong to the join tree and, consequently, to the
    // undirected graph that was used to construct the join tree, then we need
    // to create a new JT: this may happen due to the nodes that received hard
    // evidence (which do not belong to the graph).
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
  void ShaferShenoyMRFInference< GUM_SCALAR >::_createNewJT_() {
    // to create the JT, we first create the required subgraph of the MRF in the
    // following way, in order to take into account the nodes that received
    // evidence:
    // 1/ we copy the graph of the MRF
    // 2/ add edges so that joint targets form a clique of the graph
    // 3/ remove the nodes that received hard evidence
    //
    // At the end of step 3/, we have our required graph and we can triangulate
    // it to get the new junction tree

    // 1/ copy the undirected graph of the MRF
    const auto& mn = this->MRF();
    _graph_        = mn.internalGraph();

    // 2/ if there exist some joint targets, we shall add new edges into the
    // undirected graph in order to ensure that there exists a clique containing
    // each joint target
    for (const auto& nodeset: this->jointTargets()) {
      for (auto iter1 = nodeset.cbegin(); iter1 != nodeset.cend(); ++iter1) {
        auto iter2 = iter1;
        for (++iter2; iter2 != nodeset.cend(); ++iter2) {
          _graph_.addEdge(*iter1, *iter2);
        }
      }
    }

    // 3/ remove all the nodes that received hard evidence
    _hard_ev_nodes_ = this->hardEvidenceNodes();
    for (const auto node: _hard_ev_nodes_) {
      _graph_.eraseNode(node);
    }


    // now, we can compute the new junction tree. To speed-up computations
    // (essentially, those of a distribution phase), we construct from this
    // junction tree a binary join tree
    if (_JT_ != nullptr) delete _JT_;
    if (_junctionTree_ != nullptr) delete _junctionTree_;

    const auto& domain_sizes = this->domainSizes();
    _triangulation_->setGraph(&_graph_, &domain_sizes);
    const JunctionTree& triang_jt = _triangulation_->junctionTree();
    if (_use_binary_join_tree_) {
      BinaryJoinTreeConverterDefault bjt_converter;
      NodeSet                        emptyset;
      _JT_ = new CliqueGraph(bjt_converter.convert(triang_jt, domain_sizes, emptyset));
    } else {
      _JT_ = new CliqueGraph(triang_jt);
    }
    _junctionTree_ = new CliqueGraph(triang_jt);


    // assign to each node the order in which it was eliminated by the triangulation
    const std::vector< NodeId >& JT_elim_order   = _triangulation_->eliminationOrder();
    Size                         size_elim_order = JT_elim_order.size();
    NodeProperty< int >          elim_order(size_elim_order);
    for (Idx i = Idx(0); i < size_elim_order; ++i)
      elim_order.insert(JT_elim_order[i], (int)i);

    // assign to each factor of the Markov random field a clique in _JT_
    // that can contain its conditional probability table
    _factor_to_clique_.clear();
    _factor_to_clique_.resize(mn.factors().size());
    for (const auto& factor: mn.factors()) {
      const auto& nodes                 = factor.first;   // factor.second is the Tensor()
      NodeId      first_eliminated_node = std::numeric_limits< NodeId >::max();
      int         elim_number           = std::numeric_limits< int >::max();
      for (const auto node: nodes) {
        if (_graph_.exists(node) && (elim_order[node] < elim_number)) {
          elim_number           = elim_order[node];
          first_eliminated_node = node;
        }
      }

      if (elim_number != std::numeric_limits< int >::max()) {
        // first_eliminated_node contains the first var/node eliminated => the
        // clique created during its elimination must contain node and all of its
        // neighbors => it necessarily contains all the nodes of factor
        _factor_to_clique_.insert(
            factor.second,
            _triangulation_->createdJunctionTreeClique(first_eliminated_node));
      }
    }

    // assign to each node that did not receive some hard evidence the smallest
    // clique that contains it
    _node_to_clique_.clear();
    _node_to_clique_.resize(_graph_.size());
    NodeProperty< double > node_to_clique_size(_graph_.size());
    for (const auto node: _graph_) {
      _node_to_clique_.insert(node, std::numeric_limits< NodeId >::max());
      node_to_clique_size.insert(node, std::numeric_limits< double >::max());
    }
    double overall_size = 0;
    for (const auto clique_id: *_JT_) {
      // determine the size of clique_id
      const auto& clique_nodes = _JT_->clique(clique_id);
      double      clique_size  = 1.0;
      for (const auto node: clique_nodes)
        clique_size *= double(domain_sizes[node]);
      overall_size += clique_size;

      // assign the clique to the nodes if its size is smaller than that of the
      // current cliques assigned to them
      for (const auto node: clique_nodes) {
        if (clique_size < node_to_clique_size[node]) {
          _node_to_clique_[node]    = clique_id;
          node_to_clique_size[node] = clique_size;
        }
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

    // here, we determine whether we should use schedules during the inference.
    // the rule is: if the sum of the domain sizes of the cliques is greater
    // than a threshold, use schedules
    _use_schedules_ = (overall_size > _schedule_threshold_);

    // compute all the tensors of the new junction tree
    _initializeJTTensors_();
    _is_new_jt_needed_ = false;
  }

  /// (re)compute all the tensors of the junction tree from the current factors and evidence
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyMRFInference< GUM_SCALAR >::_initializeJTTensors_() {
    // remove all the tensors stored into the cliques. Note that these include
    // the factors resulting from the projections of hard evidence as well as the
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
    _hard_ev_projected_factors_.clear();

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

    // create empty messages and indicate that no message has been computed yet
    _separator_tensors_.clear();
    _messages_computed_.clear();
    _message_exponents_.clear();
    for (const auto& edge: _JT_->edges()) {
      const Arc arc1(edge.first(), edge.second());
      _separator_tensors_.insert(arc1, nullptr);
      _messages_computed_.insert(arc1, false);
      _message_exponents_.insert(arc1, 0);
      const Arc arc2(edge.second(), edge.first());
      _separator_tensors_.insert(arc2, nullptr);
      _messages_computed_.insert(arc2, false);
      _message_exponents_.insert(arc2, 0);
    }

    // a root for each connected component of the junction tree
    _roots_.clear();
    NodeSet visited(_JT_->size());
    for (const auto clique: *_JT_) {
      if (visited.contains(clique)) continue;
      _roots_.push_back(clique);
      visited.insert(clique);
      std::vector< NodeId > stack{clique};
      while (!stack.empty()) {
        const auto current = stack.back();
        stack.pop_back();
        for (const auto other: _JT_->neighbours(current)) {
          if (!visited.contains(other)) {
            visited.insert(other);
            stack.push_back(other);
          }
        }
      }
    }

    // remove all the posteriors computed so far
    for (const auto& pot: _target_posteriors_)
      delete pot.second;
    _target_posteriors_.clear();
    for (const auto& pot: _joint_target_posteriors_)
      delete pot.second;
    _joint_target_posteriors_.clear();

    // we shall now add all the tensors of the soft evidence to the cliques
    const NodeProperty< const Tensor< GUM_SCALAR >* >& evidence = this->evidence();
    for (const auto node: this->softEvidenceNodes()) {
      if (auto p = _node_to_clique_.tryGet(node)) {
        auto ev_pot = new ScheduleMultiDim< Tensor< GUM_SCALAR > >(*evidence[node], false);
        _node_to_soft_evidence_.insert(node, ev_pot);
        _clique_tensors_[*p].insert(ev_pot);
      }
    }

    // put all the factors of the MRF into the cliques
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
  void ShaferShenoyMRFInference< GUM_SCALAR >::_initializeJTCliques_() {
    const auto& mn = this->MRF();

    // put all the factors of the MRF into the cliques
    // here, beware: all the tensors that are defined over some nodes
    // including hard evidence must be projected so that these nodes are
    // removed from the tensor
    const NodeProperty< Idx >& hard_evidence = this->hardEvidence();

    for (const auto& factor: mn.factors()) {
      const auto& factor_nodes = factor.first;
      const auto& pot          = *(factor.second);
      const auto& variables    = pot.variablesSequence();

      // get the list of nodes with hard evidence in the factor
      NodeSet hard_nodes(factor_nodes.size());
      bool    graph_contains_nodes = false;
      for (const auto node: factor_nodes) {
        if (_hard_ev_nodes_.contains(node)) hard_nodes.insert(node);
        else if (_graph_.exists(node)) graph_contains_nodes = true;
      }

      // if hard_nodes contains hard evidence nodes, perform a projection
      // and insert the result into the appropriate clique, else insert
      // directly pot into the clique
      if (hard_nodes.empty()) {
        auto sched_cpt = new ScheduleMultiDim< Tensor< GUM_SCALAR > >(pot, false);
        _clique_tensors_[_factor_to_clique_[&pot]].insert(sched_cpt);
      } else {
        // marginalize out the hard evidence nodes: if factor_nodes is defined
        // only over nodes that received hard evidence, do not consider it
        // as a tensor anymore but as a constant
        // TODO substitute constants by 0-dimensional tensors
        if (hard_nodes.size() == factor_nodes.size()) {
          Instantiation inst(pot);
          for (Size i = 0; i < hard_nodes.size(); ++i) {
            inst.chgVal(*variables[i], hard_evidence[mn.nodeId(*(variables[i]))]);
          }
          _constants_.insert(&pot, pot.get(inst));
        } else {
          // here, we have a factor defined over some nodes that received hard
          // evidence and other nodes that did not receive it. If none of the
          // latter belong to the graph, then the factor is useless for inference
          if (!graph_contains_nodes) continue;

          // prepare the projection with a combine and project instance
          gum::VariableSet hard_variables;
          _TensorSet_      marg_factor_set(1 + hard_nodes.size());
          marg_factor_set.insert(&pot);
          for (const auto node: hard_nodes) {
            marg_factor_set.insert(this->hardEvidenceIndicators_()[node]);
            hard_variables.insert(&(mn.variable(node)));
          }

          // perform the combination of those tensors and their projection
          MultiDimCombineAndProjectDefault< Tensor< GUM_SCALAR > > combine_and_project(
              SSNewMNmultiTensor< GUM_SCALAR >,
              _projection_op_);

          _TensorSet_ new_factor_list
              = combine_and_project.execute(marg_factor_set, hard_variables);

          // there should be only one tensor in new_factor_list
          if (new_factor_list.size() != 1) {
            for (const auto pot: new_factor_list) {
              if (!marg_factor_set.contains(pot)) delete pot;
            }
            GUM_ERROR(FatalError,
                      "the projection of a tensor containing " << "hard evidence is empty!");
          }
          auto new_factor = const_cast< Tensor< GUM_SCALAR >* >(*(new_factor_list.begin()));
          auto projected_factor
              = new ScheduleMultiDim< Tensor< GUM_SCALAR > >(std::move(*new_factor));
          delete new_factor;

          _clique_tensors_[_factor_to_clique_[&pot]].insert(projected_factor);
          _hard_ev_projected_factors_.insert(&pot, projected_factor);
        }
      }
    }

    // now, in _clique_tensors_, for each clique, we have the list of
    // tensors that must be combined in order to produce the Shafer-Shenoy's
    // tensor stored into the clique. So, perform this combination and
    // store the result in _clique_ss_tensor_
    MultiDimCombinationDefault< Tensor< GUM_SCALAR > > fast_combination(
        SSNewMNmultiTensor< GUM_SCALAR >);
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
          _fitCliqueTensorRange_(xpotset.first);
        }
      }
    }
  }

  /// put all the CPTs into the cliques when creating the JT using a schedule
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyMRFInference< GUM_SCALAR >::_initializeJTCliques_(Schedule& schedule) {
    const auto& mn = this->MRF();

    // put all the factors of the MRF into the cliques
    // here, beware: all the tensors that are defined over some nodes
    // including hard evidence must be projected so that these nodes are
    // removed from the tensor
    const NodeProperty< Idx >& hard_evidence = this->hardEvidence();

    for (const auto& factor: mn.factors()) {
      const auto& factor_nodes = factor.first;
      const auto& pot          = *(factor.second);
      const auto& variables    = pot.variablesSequence();

      // get the list of nodes with hard evidence in the factor
      NodeSet hard_nodes;
      bool    graph_contains_nodes = false;
      for (const auto node: factor_nodes) {
        if (_hard_ev_nodes_.contains(node)) hard_nodes.insert(node);
        else if (_graph_.exists(node)) graph_contains_nodes = true;
      }

      // if hard_nodes contains hard evidence nodes, perform a projection
      // and insert the result into the appropriate clique, else insert
      // directly pot into the clique
      if (hard_nodes.empty()) {
        auto sched_cpt = new ScheduleMultiDim< Tensor< GUM_SCALAR > >(pot, false);
        _clique_tensors_[_factor_to_clique_[&pot]].insert(sched_cpt);
      } else {
        // marginalize out the hard evidence nodes: if factor_nodes is defined
        // only over nodes that received hard evidence, do not consider it
        // as a tensor anymore but as a constant
        // TODO substitute constants by 0-dimensional tensors
        if (hard_nodes.size() == factor_nodes.size()) {
          Instantiation inst(pot);
          for (Size i = 0; i < hard_nodes.size(); ++i) {
            inst.chgVal(*variables[i], hard_evidence[mn.nodeId(*(variables[i]))]);
          }
          _constants_.insert(&pot, pot.get(inst));
        } else {
          // here, we have a factor defined over some nodes that received hard
          // evidence and other nodes that did not receive it. If none of the
          // latter belong to the graph, then the factor is useless for inference
          if (!graph_contains_nodes) continue;

          // prepare the projection with a combine and project instance
          gum::VariableSet         hard_variables;
          _ScheduleMultiDimSet_    marg_factor_set(1 + hard_nodes.size());
          const IScheduleMultiDim* sched_pot
              = schedule.insertTable< Tensor< GUM_SCALAR > >(pot, false);
          marg_factor_set.insert(sched_pot);

          for (const auto node: hard_nodes) {
            const IScheduleMultiDim* pot = schedule.insertTable< Tensor< GUM_SCALAR > >(
                *this->hardEvidenceIndicators_()[node],
                false);
            marg_factor_set.insert(pot);
            hard_variables.insert(&(mn.variable(node)));
          }

          // perform the combination of those tensors and their projection
          MultiDimCombineAndProjectDefault< Tensor< GUM_SCALAR > > combine_and_project(
              SSNewMNmultiTensor< GUM_SCALAR >,
              _projection_op_);

          _ScheduleMultiDimSet_ new_factor_list
              = combine_and_project.schedule(schedule, marg_factor_set, hard_variables);

          // there should be only one tensor in new_factor_list
          if (new_factor_list.size() != 1) {
            GUM_ERROR(FatalError,
                      "the projection of a tensor containing " << "hard evidence is empty!");
          }
          auto projected_factor = const_cast< ScheduleMultiDim< Tensor< GUM_SCALAR > >* >(
              static_cast< const ScheduleMultiDim< Tensor< GUM_SCALAR > >* >(
                  *new_factor_list.begin()));
          const_cast< ScheduleOperator* >(schedule.scheduleMultiDimCreator(projected_factor))
              ->makeResultsPersistent(true);

          _clique_tensors_[_factor_to_clique_[&pot]].insert(projected_factor);
          _hard_ev_projected_factors_.insert(&pot, projected_factor);
        }
      }
    }
    this->scheduler().execute(schedule);

    // now, in _clique_tensors_, for each clique, we have the list of
    // tensors that must be combined in order to produce the Shafer-Shenoy's
    // tensor stored into the clique. So, perform this combination and
    // store the result in _clique_ss_tensor_
    schedule.clear();
    MultiDimCombinationDefault< Tensor< GUM_SCALAR > > fast_combination(
        SSNewMNmultiTensor< GUM_SCALAR >);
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
    for (const auto& xpotset: _clique_tensors_)
      if (xpotset.second.size() > 1) _fitCliqueTensorRange_(xpotset.first);
  }

  /// prepare the inference structures w.r.t. new targets, soft/hard evidence
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyMRFInference< GUM_SCALAR >::updateOutdatedStructure_() {
    // check if a new JT is really needed. If so, create it
    if (_isNewJTNeeded_()) {
      _createNewJT_();
    } else if (_are_tensors_outdated_) {
      // the junction tree is still appropriate but the values of the factors changed: all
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
  void ShaferShenoyMRFInference< GUM_SCALAR >::_diffuseMessageInvalidations_(
      NodeId   from_id,
      NodeId   to_id,
      NodeSet& invalidated_cliques) {
    // invalidate the current clique
    invalidated_cliques.insert(to_id);

    // invalidate the current arc
    const Arc arc(from_id, to_id);
    bool&     message_computed = _messages_computed_[arc];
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
  void ShaferShenoyMRFInference< GUM_SCALAR >::updateOutdatedTensors_() {
    // for each clique, indicate whether the tensor stored into
    // _clique_ss_tensor_[clique] is the result of a combination. In this
    // case, it has been allocated by the combination and will need to be
    // deallocated if its clique has been invalidated
    NodeProperty< bool > ss_tensor_to_deallocate(_clique_tensors_.size());
    for (const auto& potset: _clique_tensors_) {
      ss_tensor_to_deallocate.insert(potset.first, (potset.second.size() > 1));
    }

    // compute the set of factors that were projected due to hard evidence and
    // whose hard evidence have changed, so that they need a new projection.
    // By the way, remove these factors since they are no more needed
    // Here only the values of the hard evidence can have changed (else a
    // fully new join tree would have been computed).
    // Note also that we know that the factors still contain some variable(s) after
    // the projection (else they should be constants)
    const auto&                        mn = this->MRF();
    NodeSet                            hard_nodes_changed(_hard_ev_nodes_.size());
    Set< const Tensor< GUM_SCALAR >* > hard_projected_factors_changed(mn.factors().size());
    for (const auto node: _hard_ev_nodes_) {
      if (_evidence_changes_.exists(node)) {
        hard_nodes_changed.insert(node);
        for (const auto pot: _node_to_factors_[node]) {
          if (_hard_ev_projected_factors_.exists(pot)
              && !hard_projected_factors_changed.exists(pot)) {
            hard_projected_factors_changed.insert(pot);
          }
        }
      }
    }

    NodeSet hard_cliques_changed(hard_projected_factors_changed.size());
    for (const auto pot: hard_projected_factors_changed) {
      const auto   chgPot    = _hard_ev_projected_factors_[pot];
      const NodeId chgClique = _factor_to_clique_[pot];
      _clique_tensors_[chgClique].erase(chgPot);
      _hard_ev_projected_factors_.erase(pot);
      if (!hard_cliques_changed.contains(chgClique)) hard_cliques_changed.insert(chgClique);
      delete chgPot;
    }


    // invalidate all the messages that are no more correct: start from each of
    // the nodes whose soft evidence has changed and perform a diffusion from
    // the clique into which the soft evidence has been entered, indicating that
    // the messages spreading from this clique are now invalid. At the same time,
    // if there were tensors created on the arcs over which the messages were
    // sent, remove them from memory. For all the cliques that received some
    // projected factors that should now be changed, do the same.
    NodeSet invalidated_cliques(_JT_->size());
    for (const auto& pair: _evidence_changes_) {
      if (auto p = _node_to_clique_.tryGet(pair.first)) {
        const auto clique = *p;
        invalidated_cliques.insert(clique);
        for (const auto neighbor: _JT_->neighbours(clique)) {
          _diffuseMessageInvalidations_(clique, neighbor, invalidated_cliques);
        }
      }
    }

    // now, add to the set of invalidated cliques those that contain projected
    // factors that were changed.
    for (const auto clique: hard_cliques_changed) {
      invalidated_cliques.insert(clique);
      for (const auto neighbor: _JT_->neighbours(clique)) {
        _diffuseMessageInvalidations_(clique, neighbor, invalidated_cliques);
      }
    }

    // now that we know the cliques whose set of tensors have been changed,
    // we can discard their corresponding Shafer-Shenoy tensor
    for (const auto clique: invalidated_cliques) {
      if (ss_tensor_to_deallocate[clique]) delete _clique_ss_tensor_[clique];
      _clique_ss_tensor_[clique] = nullptr;   // recombined below, unless the clique is now empty
    }


    // now we shall remove all the posteriors that belong to the
    // invalidated cliques.
    if (!_target_posteriors_.empty()) {
      for (auto iter = _target_posteriors_.beginSafe(); iter != _target_posteriors_.endSafe();
           ++iter) {
        // first, cope only with the nodes that did not receive hard evidence
        // since the other nodes do not belong to the join tree
        if (_graph_.exists(iter.key())
            && (invalidated_cliques.exists(_node_to_clique_[iter.key()]))) {
          delete iter.val();
          _target_posteriors_.erase(iter);
        }
        // now cope with the nodes that received hard evidence
        else if (hard_nodes_changed.contains(iter.key())) {
          delete iter.val();
          _target_posteriors_.erase(iter);
        }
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


    // Now add the projections of the factors due to newly changed hard evidence:
    // if we are performing updateOutdatedTensors_, this means that the
    // set of nodes that received hard evidence has not changed, only
    // their instantiations can have changed. So, if there is an entry
    // for node in _constants_, there will still be such an entry after
    // performing the new projections. Idem for _hard_ev_projected_factors_
    if (_use_schedules_) {
      Schedule schedule;
      for (const auto pot: hard_projected_factors_changed) {
        _ScheduleMultiDimSet_ marg_pot_set;
        const auto            sched_pot = schedule.insertTable< Tensor< GUM_SCALAR > >(*pot, false);
        marg_pot_set.insert(sched_pot);
        const auto&      variables = pot->variablesSequence();
        gum::VariableSet hard_variables(variables.size());
        for (const auto var: variables) {
          NodeId xnode = mn.nodeId(*var);
          if (_hard_ev_nodes_.exists(xnode)) {
            const auto ev_pot = schedule.insertTable< Tensor< GUM_SCALAR > >(
                *this->hardEvidenceIndicators_()[xnode],
                false);
            marg_pot_set.insert(ev_pot);
            hard_variables.insert(var);
          }
        }

        // perform the combination of those tensors and their projection
        MultiDimCombineAndProjectDefault< Tensor< GUM_SCALAR > > combine_and_project(
            SSNewMNmultiTensor< GUM_SCALAR >,
            _projection_op_);

        _ScheduleMultiDimSet_ new_pot_list
            = combine_and_project.schedule(schedule, marg_pot_set, hard_variables);

        // there should be only one tensor in new_cpt_list
        if (new_pot_list.size() != 1) {
          GUM_ERROR(FatalError,
                    "the projection of a tensor containing " << "hard evidence is empty!");
        }
        auto projected_pot = const_cast< ScheduleMultiDim< Tensor< GUM_SCALAR > >* >(
            static_cast< const ScheduleMultiDim< Tensor< GUM_SCALAR > >* >(*new_pot_list.begin()));
        const_cast< ScheduleOperator* >(schedule.scheduleMultiDimCreator(projected_pot))
            ->makeResultsPersistent(true);
        _clique_tensors_[_factor_to_clique_[pot]].insert(projected_pot);
        _hard_ev_projected_factors_.insert(pot, projected_pot);
      }

      // here, the list of tensors stored in the invalidated cliques have
      // been updated. So, now, we can combine them to produce the Shafer-Shenoy
      // tensor stored into the clique
      MultiDimCombinationDefault< Tensor< GUM_SCALAR > > fast_combination(
          SSNewMNmultiTensor< GUM_SCALAR >);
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
      for (const auto clique: invalidated_cliques)
        if (_clique_tensors_[clique].size() > 1) _fitCliqueTensorRange_(clique);
    } else {
      for (const auto pot: hard_projected_factors_changed) {
        _TensorSet_ marg_pot_set;
        marg_pot_set.insert(pot);
        const auto& variables = pot->variablesSequence();

        gum::VariableSet hard_variables(variables.size());
        for (const auto var: variables) {
          NodeId xnode = mn.nodeId(*var);
          if (_hard_ev_nodes_.exists(xnode)) {
            marg_pot_set.insert(this->hardEvidenceIndicators_()[xnode]);
            hard_variables.insert(var);
          }
        }

        // perform the combination of those tensors and their projection
        MultiDimCombineAndProjectDefault< Tensor< GUM_SCALAR > > combine_and_project(
            SSNewMNmultiTensor< GUM_SCALAR >,
            _projection_op_);

        _TensorSet_ new_pot_list = combine_and_project.execute(marg_pot_set, hard_variables);

        // there should be only one tensor in new_cpt_list
        if (new_pot_list.size() != 1) {
          GUM_ERROR(FatalError,
                    "the projection of a tensor containing " << "hard evidence is empty!");
        }
        Tensor< GUM_SCALAR >* xprojected_pot
            = const_cast< Tensor< GUM_SCALAR >* >(*new_pot_list.begin());
        auto projected_pot
            = new ScheduleMultiDim< Tensor< GUM_SCALAR > >(std::move(*xprojected_pot));
        delete xprojected_pot;
        _clique_tensors_[_factor_to_clique_[pot]].insert(projected_pot);
        _hard_ev_projected_factors_.insert(pot, projected_pot);
      }

      // here, the list of tensors stored in the invalidated cliques have
      // been updated. So, now, we can combine them to produce the Shafer-Shenoy
      // tensor stored into the clique
      MultiDimCombinationDefault< Tensor< GUM_SCALAR > > fast_combination(
          SSNewMNmultiTensor< GUM_SCALAR >);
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
            _fitCliqueTensorRange_(clique);
          }
        }
      }
    }

    // update the constants
    const auto& hard_evidence = this->hardEvidence();
    for (auto& node_cst: _constants_) {
      const Tensor< GUM_SCALAR >& pot = *(node_cst.first);
      Instantiation               inst(pot);
      for (const auto var: pot.variablesSequence()) {
        inst.chgVal(*var, hard_evidence[mn.nodeId(*var)]);
      }
      node_cst.second = pot.get(inst);
    }

    // indicate that all changes have been performed
    _evidence_changes_.clear();
  }

  // performs the collect phase of Shafer-Shenoy using schedules
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyMRFInference< GUM_SCALAR >::_collectMessage_(Schedule& schedule,
                                                                NodeId    id,
                                                                NodeId    from) {
    for (const auto other: _JT_->neighbours(id)) {
      if ((other != from) && !_messages_computed_[Arc(other, id)])
        _collectMessage_(schedule, other, id);
    }

    if ((id != from) && !_messages_computed_[Arc(id, from)]) {
      _produceMessage_(schedule, id, from);
    }
  }

  // performs the collect phase of Shafer-Shenoy without schedules
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyMRFInference< GUM_SCALAR >::_collectMessage_(NodeId id, NodeId from) {
    for (const auto other: _JT_->neighbours(id)) {
      if ((other != from) && !_messages_computed_[Arc(other, id)]) _collectMessage_(other, id);
    }

    if ((id != from) && !_messages_computed_[Arc(id, from)]) { _produceMessage_(id, from); }
  }

  template < GUM_Numeric GUM_SCALAR >
  Tensor< GUM_SCALAR >*
      ShaferShenoyMRFInference< GUM_SCALAR >::_constantTensor_(const gum::VariableSet& vars) {
    auto tensor = new Tensor< GUM_SCALAR >();
    for (const auto var: vars)
      tensor->add(*var);
    tensor->fill(GUM_SCALAR(1));
    return tensor;
  }

  // remove variables del_vars from the list of tensors pot_list
  template < GUM_Numeric GUM_SCALAR >
  const IScheduleMultiDim* ShaferShenoyMRFInference< GUM_SCALAR >::_marginalizeOut_(
      Schedule&                       schedule,
      Set< const IScheduleMultiDim* > pot_list,
      gum::VariableSet&               del_vars,
      gum::VariableSet&               kept_vars) {
    // let's guarantee that all the tensors to be combined and projected
    // belong to the schedule
    for (const auto pot: pot_list) {
      if (!schedule.existsScheduleMultiDim(pot->id())) schedule.emplaceScheduleMultiDim(*pot);
    }

    // create a combine and project operator that will perform the
    // marginalization
    MultiDimCombineAndProjectDefault< Tensor< GUM_SCALAR > > combine_and_project(_combination_op_,
                                                                                 _projection_op_);
    _ScheduleMultiDimSet_ new_pot_list = combine_and_project.schedule(schedule, pot_list, del_vars);

    // combine all the remaining tensors in order to create only one resulting tensor
    if (new_pot_list.size() == 1) return *(new_pot_list.begin());
    MultiDimCombinationDefault< Tensor< GUM_SCALAR > > fast_combination(_combination_op_);
    return fast_combination.schedule(schedule, new_pot_list);
  }

  // remove variables del_vars from the list of tensors pot_list
  template < GUM_Numeric GUM_SCALAR >
  const IScheduleMultiDim* ShaferShenoyMRFInference< GUM_SCALAR >::_marginalizeOut_(
      Set< const IScheduleMultiDim* >& pot_list,
      gum::VariableSet&                del_vars,
      gum::VariableSet&                kept_vars) {
    _TensorSet_ xpot_list(pot_list.size());
    for (auto pot: pot_list)
      xpot_list.insert(
          &(static_cast< const ScheduleMultiDim< Tensor< GUM_SCALAR > >* >(pot)->multiDim()));

    // create a combine and project operator that will perform the
    // marginalization
    MultiDimCombineAndProjectDefault< Tensor< GUM_SCALAR > > combine_and_project(_combination_op_,
                                                                                 _projection_op_);
    _TensorSet_ xnew_pot_list = combine_and_project.execute(xpot_list, del_vars);

    // combine all the remaining tensors in order to create only one resulting tensor
    const Tensor< GUM_SCALAR >* xres_pot;
    if (xnew_pot_list.size() == 1) {
      xres_pot = *(xnew_pot_list.begin());
    } else {
      // combine all the tensors that resulted from the above combine and
      // projet execution
      MultiDimCombinationDefault< Tensor< GUM_SCALAR > > fast_combination(_combination_op_);
      xres_pot = fast_combination.execute(xnew_pot_list);
      for (const auto pot: xnew_pot_list) {
        if (!xpot_list.contains(pot) && (pot != xres_pot)) delete pot;
      }
    }

    // transform xres_pot into a ScheduleMultiDim
    ScheduleMultiDim< Tensor< GUM_SCALAR > >* res_pot;
    if (xpot_list.contains(xres_pot))
      res_pot = new ScheduleMultiDim< Tensor< GUM_SCALAR > >(*xres_pot, false);
    else {
      res_pot = new ScheduleMultiDim< Tensor< GUM_SCALAR > >(
          std::move(const_cast< Tensor< GUM_SCALAR >& >(*xres_pot)));
      delete xres_pot;
    }

    return res_pot;
  }

  // creates the message sent by clique from_id to clique to_id
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyMRFInference< GUM_SCALAR >::_produceMessage_(Schedule& schedule,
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
    const auto&      mn = this->MRF();

    for (const auto node: from_clique) {
      if (!separator.contains(node)) {
        del_vars.insert(&(mn.variable(node)));
      } else {
        kept_vars.insert(&(mn.variable(node)));
      }
    }

    // pot_list now contains all the tensors to multiply and marginalize
    // => combine the messages
    const IScheduleMultiDim* new_pot = _marginalizeOut_(schedule, pot_list, del_vars, kept_vars);

    // a message computed by the schedule is scaled (its mass grows or decreases exponentially with
    // the number of factors, it would overflow or underflow otherwise) by the operation computing
    // it, which writes its exponent into _message_exponents_ when the schedule is executed
    const Arc arc(from_id, to_id);
    _message_exponents_[arc] = 0;
    if (_scaled_combinations_) _unknown_exponent_messages_.insert(arc);
    else _unknown_exponent_messages_.erase(arc);
    if (!pot_list.exists(new_pot) && (schedule.scheduleMultiDimCreator(new_pot) != nullptr))
      schedule.setResultPostProcessing(*new_pot, _scaleMessage_, &(_message_exponents_[arc]));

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
    _messages_computed_[arc] = true;
  }

  // creates the message sent by clique from_id to clique to_id
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyMRFInference< GUM_SCALAR >::_produceMessage_(NodeId from_id, NodeId to_id) {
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
    const auto&      mn = this->MRF();

    for (const auto node: from_clique) {
      if (!separator.contains(node)) {
        del_vars.insert(&(mn.variable(node)));
      } else {
        kept_vars.insert(&(mn.variable(node)));
      }
    }

    // pot_list now contains all the tensors to multiply and marginalize
    // => combine the messages
    const IScheduleMultiDim* new_pot = _marginalizeOut_(pot_list, del_vars, kept_vars);

    // keep track of the newly created tensor, scaled (its mass varies exponentially with the
    // number of factors). A tensor of pot_list passed through belongs to the clique or to another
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
    _message_exponents_[arc] = exponent;
    if (_scaled_combinations_) _unknown_exponent_messages_.insert(arc);
    else _unknown_exponent_messages_.erase(arc);

    _separator_tensors_[arc] = new_pot;
    _messages_computed_[arc] = true;
  }

  // fired after a new Markov net has been assigned to the inference engine
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyMRFInference< GUM_SCALAR >::onModelChanged_(const GraphicalModel* mn) {
    _resetTheCombinations_();
    JointTargetedMRFInference< GUM_SCALAR >::onModelChanged_(mn);
    _log2_partition_function_.reset();
  }

  /// fired by invalidateTensors()
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyMRFInference< GUM_SCALAR >::onTensorsChanged_() {
    _resetTheCombinations_();
    // the products of the clique tensors, the factors projected on hard evidence, the messages,
    // the constants and the partition function are computed from the former values of the factors
    _log2_partition_function_.reset();
    _are_tensors_outdated_ = true;
    this->setOutdatedStructureState_();
  }

  // performs a whole inference
  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyMRFInference< GUM_SCALAR >::makeInference_() {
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
      ShaferShenoyMRFInference< GUM_SCALAR >::unnormalizedJointPosterior_(NodeId id) {
    const auto compute = [this, &id]() {
      if (_use_schedules_) {
        Schedule schedule;
        return _unnormalizedJointPosterior_(schedule, id);
      }
      return _unnormalizedJointPosterior_(id);
    };

    // a null joint may come from an underflow of the products (see _scaleTheCombinations_)
    return computeWithScalingRetry(compute, [this]() { return _scaleTheCombinations_(); });
  }

  /// returns a fresh tensor proportional to P(1st arg,evidence)
  template < GUM_Numeric GUM_SCALAR >
  Tensor< GUM_SCALAR >*
      ShaferShenoyMRFInference< GUM_SCALAR >::_unnormalizedJointPosterior_(Schedule& schedule,
                                                                           NodeId    id) {
    const auto& mn = this->MRF();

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
    gum::VariableSet kept_vars{&(mn.variable(id))};
    gum::VariableSet del_vars(nodes.size());
    for (const auto node: nodes) {
      if (node != id) del_vars.insert(&(mn.variable(node)));
    }

    if (pot_list.empty()) return _constantTensor_(kept_vars);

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
                "some evidence entered into the Markov "
                "net are incompatible (their joint proba = 0)");
    }
    return joint;
  }

  /// returns a fresh tensor proportional to P(1st arg,evidence)
  template < GUM_Numeric GUM_SCALAR >
  Tensor< GUM_SCALAR >*
      ShaferShenoyMRFInference< GUM_SCALAR >::_unnormalizedJointPosterior_(NodeId id) {
    const auto& mn = this->MRF();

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
    gum::VariableSet kept_vars{&(mn.variable(id))};
    gum::VariableSet del_vars(nodes.size());
    for (const auto node: nodes) {
      if (node != id) del_vars.insert(&(mn.variable(node)));
    }

    if (pot_list.empty()) return _constantTensor_(kept_vars);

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
                "some evidence entered into the Markov "
                "net are incompatible (their joint proba = 0)");
    }
    return joint;
  }

  /// returns the posterior of a given variable
  template < GUM_Numeric GUM_SCALAR >
  const Tensor< GUM_SCALAR >& ShaferShenoyMRFInference< GUM_SCALAR >::posterior_(NodeId id) {
    // check if we have already computed the posterior
    if (auto p = _target_posteriors_.tryGet(id)) { return *(*p); }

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
      ShaferShenoyMRFInference< GUM_SCALAR >::unnormalizedJointPosterior_(const NodeSet& set) {
    const auto compute = [this, &set]() {
      if (_use_schedules_) {
        Schedule schedule;
        return _unnormalizedJointPosterior_(schedule, set);
      }
      return _unnormalizedJointPosterior_(set);
    };

    // a null joint may come from an underflow of the products (see _scaleTheCombinations_)
    return computeWithScalingRetry(compute, [this]() { return _scaleTheCombinations_(); });
  }

  /// returns the marginal a posteriori proba of a given node
  template < GUM_Numeric GUM_SCALAR >
  Tensor< GUM_SCALAR >*
      ShaferShenoyMRFInference< GUM_SCALAR >::_unnormalizedJointPosterior_(Schedule&      schedule,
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
    if (auto p_clique = _joint_target_to_clique_.tryGet(set)) {
      clique_of_set = *p_clique;
    } else {
      // here, the precise set of targets does not belong to the set of targets
      // defined by the user. So we will try to find a clique in the junction
      // tree that contains "targets":

      // 1/ we should check that all the nodes belong to the join tree
      for (const auto node: targets) {
        if (!_graph_.exists(node)) {
          GUM_ERROR(UndefinedElement,
                    "The variable " << this->MRF().variable(node).name() << "(" << node
                                    << ") does not belong to this optimized inference.")
        }
      }

      // 2/ the clique created by the first eliminated node among target is the
      // one we are looking for
      const std::vector< NodeId >& JT_elim_order = _triangulation_->eliminationOrder();
      NodeProperty< int >          elim_order(Size(JT_elim_order.size()));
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
                    this->MRF().names(set) << "(" << set << ")"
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
    const auto&      mn = this->MRF();
    for (const auto node: nodes) {
      if (!targets.contains(node)) {
        del_vars.insert(&(mn.variable(node)));
      } else {
        kept_vars.insert(&(mn.variable(node)));
      }
    }

    if (pot_list.empty()) return _constantTensor_(kept_vars);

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
                "some evidence entered into the Markov "
                "net are incompatible (their joint proba = 0)");
    }

    return joint;
  }

  /// returns the marginal a posteriori proba of a given node
  template < GUM_Numeric GUM_SCALAR >
  Tensor< GUM_SCALAR >*
      ShaferShenoyMRFInference< GUM_SCALAR >::_unnormalizedJointPosterior_(const NodeSet& set) {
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
    if (auto p_clique = _joint_target_to_clique_.tryGet(set)) {
      clique_of_set = *p_clique;
    } else {
      // here, the precise set of targets does not belong to the set of targets
      // defined by the user. So we will try to find a clique in the junction
      // tree that contains "targets":

      // 1/ we should check that all the nodes belong to the join tree
      for (const auto node: targets) {
        if (!_graph_.exists(node)) {
          GUM_ERROR(UndefinedElement,
                    "The variable " << this->MRF().variable(node).name() << "(" << node
                                    << ") does not belong to this optimized inference.")
        }
      }

      // 2/ the clique created by the first eliminated node among target is the
      // one we are looking for
      const std::vector< NodeId >& JT_elim_order = _triangulation_->eliminationOrder();
      NodeProperty< int >          elim_order(Size(JT_elim_order.size()));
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
          GUM_ERROR(UndefinedElement, set << " is not a joint target")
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
    const auto&      mn = this->MRF();
    for (const auto node: nodes) {
      if (!targets.contains(node)) {
        del_vars.insert(&(mn.variable(node)));
      } else {
        kept_vars.insert(&(mn.variable(node)));
      }
    }

    if (pot_list.empty()) return _constantTensor_(kept_vars);

    // pot_list now contains all the tensors to multiply and marginalize
    // => combine the messages
    const IScheduleMultiDim* new_pot = _marginalizeOut_(pot_list, del_vars, kept_vars);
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
                "some evidence entered into the Markov "
                "net are incompatible (their joint proba = 0)");
    }

    return joint;
  }

  /// returns the posterior of a given set of variables
  template < GUM_Numeric GUM_SCALAR >
  const Tensor< GUM_SCALAR >&
      ShaferShenoyMRFInference< GUM_SCALAR >::jointPosterior_(const NodeSet& set) {
    // check if we have already computed the posterior
    if (auto p = _joint_target_posteriors_.tryGet(set)) { return *(*p); }

    // compute the joint posterior and normalize
    auto joint = unnormalizedJointPosterior_(set);
    joint->normalize();
    _joint_target_posteriors_.insert(set, joint);

    return *joint;
  }

  /// returns the posterior of a given set of variables
  template < GUM_Numeric GUM_SCALAR >
  const Tensor< GUM_SCALAR >&
      ShaferShenoyMRFInference< GUM_SCALAR >::jointPosterior_(const NodeSet& wanted_target,
                                                              const NodeSet& declared_target) {
    // check if we have already computed the posterior of wanted_target
    if (auto p = _joint_target_posteriors_.tryGet(wanted_target)) return *(*p);

    // here, we will have to compute the posterior of declared_target and
    // marginalize out all the variables that do not belong to wanted_target

    // check if we have already computed the posterior of declared_target
    if (!_joint_target_posteriors_.exists(declared_target)) { jointPosterior_(declared_target); }

    // marginalize out all the variables that do not belong to wanted_target
    const auto&      mn = this->MRF();
    gum::VariableSet del_vars;
    for (const auto node: declared_target)
      if (!wanted_target.contains(node)) del_vars.insert(&(mn.variable(node)));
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
  GUM_SCALAR ShaferShenoyMRFInference< GUM_SCALAR >::evidenceProbability() {
    return std::exp2(evidenceLog2Probability());
  }

  template < GUM_Numeric GUM_SCALAR >
  GUM_SCALAR ShaferShenoyMRFInference< GUM_SCALAR >::evidenceLog2Probability() {
    // P(e) = Z(e) / Z where Z is the partition function, i.e., the mass without evidence
    if (!this->hasEvidence()) return GUM_SCALAR(0);

    // Z depends neither on the evidence nor on the targets. Z(e) and Z are computed as logarithms:
    // they may be out of the range of GUM_SCALAR while P(e) is not
    if (!_log2_partition_function_) {
      ShaferShenoyMRFInference< GUM_SCALAR > no_evidence(&this->MRF());
      const GUM_SCALAR                       log2_z = no_evidence._log2EvidenceMassWithScaling_();
      if (!std::isfinite(log2_z)) {
        GUM_ERROR(IncompatibleEvidence,
                  "the partition function of the Markov random field is null");
      }
      _log2_partition_function_ = log2_z;
    }
    return _log2EvidenceMassWithScaling_() - *_log2_partition_function_;
  }

  template < GUM_Numeric GUM_SCALAR >
  GUM_SCALAR ShaferShenoyMRFInference< GUM_SCALAR >::_log2EvidenceMassWithScaling_() {
    try {
      return computeWithScalingRetry([this]() { return _log2EvidenceMass_(); },
                                     [this]() { return _scaleTheCombinations_(); });
    } catch (const IncompatibleEvidence&) { return -std::numeric_limits< GUM_SCALAR >::infinity(); }
  }

  template < GUM_Numeric GUM_SCALAR >
  GUM_SCALAR ShaferShenoyMRFInference< GUM_SCALAR >::_log2EvidenceMass_() {
    // only the messages toward the roots: makeInference() would compute those toward all targets
    this->prepareInference();

    // the messages toward the roots
    if (_use_schedules_) {
      Schedule schedule;
      for (const auto root: _roots_)
        _collectMessage_(schedule, root, root);
      this->scheduler().execute(schedule);
    } else {
      for (const auto root: _roots_)
        _collectMessage_(root, root);
    }

    const auto& mn = this->MRF();
    // the tables of some ScheduleMultiDims (nullptr: none)
    const auto add_tensor = [](std::vector< const Tensor< GUM_SCALAR >* >& tensors,
                               const IScheduleMultiDim*                    pot) {
      if (pot != nullptr)
        tensors.push_back(
            &(static_cast< const ScheduleMultiDim< Tensor< GUM_SCALAR > >* >(pot)->multiDim()));
    };

    // the mass of each component: log2 B_root + s_root + sum_(c->p) (s_c + e_(c->p)), see the
    // documentation of _log2EvidenceMass_. A null mass of root is propagated from any null message
    // of the component
    GUM_SCALAR log2_mass = 0;
    for (const auto root: _roots_) {
      // a depth-first traversal from root: (clique, its parent), root being its own parent
      std::vector< std::pair< NodeId, NodeId > > stack{{root, root}};
      while (!stack.empty()) {
        const auto [clique, parent] = stack.back();
        stack.pop_back();
        for (const auto other: _JT_->neighbours(clique))
          if (other != parent) stack.emplace_back(other, clique);

        // the scale of the tensor of the clique (see _fitCliqueTensorRange_), NaN if unknown
        const auto& tensors    = _clique_tensors_[clique];
        GUM_SCALAR  log2_scale = (tensors.size() > 1) ? _clique_ss_log2_scale_[clique] : 0;
        if ((clique != parent) && !std::isnan(log2_scale)
            && !_unknown_exponent_messages_.contains(Arc(clique, parent))) {
          log2_mass += log2_scale + GUM_SCALAR(_message_exponents_[Arc(clique, parent)]);
          continue;
        }

        // root, or a clique whose scale is unknown (then its tensors themselves): B_c, the
        // product of the tensor of the clique and of the messages sent by its children
        std::vector< const Tensor< GUM_SCALAR >* > pots;
        if (std::isnan(log2_scale)) {
          for (const auto pot: tensors)
            add_tensor(pots, pot);
          log2_scale = 0;
        } else {
          add_tensor(pots, _clique_ss_tensor_[clique]);
        }
        for (const auto other: _JT_->neighbours(clique))
          if (other != parent) add_tensor(pots, _separator_tensors_[Arc(other, clique)]);
        const GUM_SCALAR log2_clique_mass
            = log2MassOfProduct(pots, mn.variables(_JT_->clique(clique))) + log2_scale;
        if (!std::isfinite(log2_clique_mass)) {
          GUM_ERROR(IncompatibleEvidence,
                    "some evidence entered into the Markov "
                    "net are incompatible (their joint proba = 0)");
        }
        log2_mass += log2_clique_mass;
        if (clique != parent) {
          std::vector< const Tensor< GUM_SCALAR >* > message;
          add_tensor(message, _separator_tensors_[Arc(clique, parent)]);
          log2_mass -= log2MassOfProduct(message, mn.variables(_JT_->separator(clique, parent)));
        }
      }
    }

    for (const auto& projected_cpt: _constants_)
      log2_mass += std::log2(projected_cpt.second);

    return log2_mass + this->log2HardEvidenceLikelihood_();
  }

  template < GUM_Numeric GUM_SCALAR >
  bool ShaferShenoyMRFInference< GUM_SCALAR >::isExactJointComputable_(const NodeSet& vars) {
    if (JointTargetedMRFInference< GUM_SCALAR >::isExactJointComputable_(vars)) return true;

    this->prepareInference();

    for (const auto& node: this->_JT_->nodes()) {
      const auto clique = _JT_->clique(node);
      if (vars == clique) return true;
    }
    return false;
  }

  template < GUM_Numeric GUM_SCALAR >
  NodeSet ShaferShenoyMRFInference< GUM_SCALAR >::superForJointComputable_(const NodeSet& vars) {
    const auto superset = JointTargetedMRFInference< GUM_SCALAR >::superForJointComputable_(vars);
    if (!superset.empty()) return superset;

    this->prepareInference();

    for (const auto& node: _JT_->nodes()) {
      const auto clique = _JT_->clique(node);
      if (vars.isStrictSubsetOf(clique)) return clique;
    }


    return NodeSet();
  }

  // the function used to combine two tables
  template < GUM_Numeric GUM_SCALAR >
  static Tensor< GUM_SCALAR > SSNewMNmultiTensor(const Tensor< GUM_SCALAR >& t1,
                                                 const Tensor< GUM_SCALAR >& t2) {
    return t1 * t2;
  }

  // the function used to project (marginalize) a table
  template < GUM_Numeric GUM_SCALAR >
  static Tensor< GUM_SCALAR > SSNewMNprojTensor(const Tensor< GUM_SCALAR >& t1,
                                                const gum::VariableSet&     del_vars) {
    return t1.sumOut(del_vars);
  }

  // brings the maximum of a message into [0.5,1)
  template < GUM_Numeric GUM_SCALAR >
  int ShaferShenoyMRFInference< GUM_SCALAR >::_scaleMessage_(Tensor< GUM_SCALAR >& t) {
    return scaleIfBeyond(t, 0);
  }

  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyMRFInference< GUM_SCALAR >::_fitCliqueTensorRange_(NodeId clique) {
    auto* sched_pot = const_cast< ScheduleMultiDim< Tensor< GUM_SCALAR > >* >(
        static_cast< const ScheduleMultiDim< Tensor< GUM_SCALAR > >* >(_clique_ss_tensor_[clique]));
    const auto& pot = sched_pot->multiDim();
    int         exponent;
    if (exponentOfMax(pot, exponent)) {
      // the next products could overflow or underflow if the exponent is beyond half the range
      GUM_SCALAR log2_scale = 0;
      if (std::abs(exponent) > std::numeric_limits< GUM_SCALAR >::max_exponent / 2) {
        pot.scale(std::ldexp(GUM_SCALAR(1), -exponent));
        log2_scale = GUM_SCALAR(exponent);
      }
      _clique_ss_log2_scale_.set(clique, log2_scale);
      return;
    }

    // the product itself overflowed or underflowed (or is null): combine the tensors of the
    // clique again, each product being scaled
    _TensorSet_ tensors(_clique_tensors_[clique].size());
    for (const auto p: _clique_tensors_[clique])
      tensors.insert(
          &(static_cast< const ScheduleMultiDim< Tensor< GUM_SCALAR > >* >(p)->multiDim()));
    MultiDimCombinationDefault< Tensor< GUM_SCALAR > > combination(multiplyAndScale< GUM_SCALAR >);
    auto* joint = const_cast< Tensor< GUM_SCALAR >* >(combination.execute(tensors));
    sched_pot->setMultiDim(std::move(*joint));
    delete joint;
    _clique_ss_log2_scale_.set(clique, std::numeric_limits< GUM_SCALAR >::quiet_NaN());
  }

  template < GUM_Numeric GUM_SCALAR >
  bool ShaferShenoyMRFInference< GUM_SCALAR >::_scaleTheCombinations_() {
    if (_scaled_combinations_) return false;
    _scaled_combinations_ = true;
    _combination_op_      = multiplyAndScale< GUM_SCALAR >;

    // the tensors of the cliques are plain products: only the messages depend on the operator
    _clearAllMessages_();
    return true;
  }

  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyMRFInference< GUM_SCALAR >::_resetTheCombinations_() {
    if (!_scaled_combinations_) return;
    _scaled_combinations_ = false;
    _combination_op_      = SSNewMNmultiTensor< GUM_SCALAR >;
  }

  template < GUM_Numeric GUM_SCALAR >
  void ShaferShenoyMRFInference< GUM_SCALAR >::onStateChanged_() {}

} /* namespace gum */

#endif   // DOXYGEN_SHOULD_SKIP_THIS
