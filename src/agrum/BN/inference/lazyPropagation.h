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
 * @brief Implementation of a Shafer-Shenoy's-like version of lazy propagation
 * for inference in Bayesian networks.
 *
 * @author Christophe GONZALES(_at_AMU) and Pierre-Henri WUILLEMIN(_at_LIP6)
 */
#ifndef GUM_LAZY_PROPAGATION_H
#define GUM_LAZY_PROPAGATION_H

#include <algorithm>
#include <deque>
#include <limits>
#include <utility>
#include <vector>

#include <agrum/agrum.h>

#include <agrum/base/graphicalModels/inference/scheduler/scheduledInference.h>
#include <agrum/base/graphs/algorithms/triangulations/defaultTriangulation.h>
#include <agrum/base/multidim/utils/tensorScaling.h>
#include <agrum/BN/algorithms/barrenNodesFinder.h>
#include <agrum/BN/inference/tools/evidenceInference.h>
#include <agrum/BN/inference/tools/jointTargetedInference.h>
#include <agrum/BN/inference/tools/relevantTensorsFinderType.h>

namespace gum {


  // the function used to combine two tables
  template < GUM_Numeric GUM_SCALAR >
  INLINE static Tensor< GUM_SCALAR > LPNewmultiTensor(const Tensor< GUM_SCALAR >& t1,
                                                      const Tensor< GUM_SCALAR >& t2);

  // the function used to combine two tables with summations
  template < GUM_Numeric GUM_SCALAR >
  INLINE static Tensor< GUM_SCALAR > LPNewprojTensor(const Tensor< GUM_SCALAR >& t1,
                                                     const gum::VariableSet&     del_vars);

  // the function used to combine two tables with max
  template < GUM_Numeric GUM_SCALAR >
  INLINE static Tensor< GUM_SCALAR > LPMaxprojTensor(const Tensor< GUM_SCALAR >& t1,
                                                     const gum::VariableSet&     del_vars);

  /**
   * @class LazyPropagation lazyPropagation.h
   * @headerfile lazyPropagation.h <agrum/BN/inference/lazyPropagation.h>
   * @brief Implementation of a Shafer-Shenoy's-like version of lazy
   * propagation for inference in Bayesian networks
   * @ingroup bn_inference
   */
  template < GUM_Numeric GUM_SCALAR >
  class LazyPropagation:
      public JointTargetedInference< GUM_SCALAR >,
      public EvidenceInference< GUM_SCALAR >,
      public ScheduledInference {
    public:
    // ############################################################################
    /// @name Constructors / Destructors
    // ############################################################################
    /// @{

    /// default constructor
    /** The nodes d-separated from the targets given the evidence are always removed (Bayes-Ball)
     * before the junction tree is built. */
    explicit LazyPropagation(const IBayesNet< GUM_SCALAR >* BN,
                             FindBarrenNodesType            barren_type
                             = FindBarrenNodesType::FIND_BARREN_NODES,
                             bool use_binary_join_tree = true);

    /// constructor with a relevant tensors finder type (ignored)
    /** @deprecated deprecated after 3.4.0: the d-separation analysis is always Bayes-Ball, use
     * LazyPropagation(BN, barren_type, use_binary_join_tree) */
    [[deprecated("LazyPropagation(BN, RelevantTensorsFinderType, ...) is deprecated after 3.4.0: "
                 "the d-separation analysis is always Bayes-Ball, the type is ignored")]]
    LazyPropagation(const IBayesNet< GUM_SCALAR >* BN,
                    RelevantTensorsFinderType      relevant_type,
                    FindBarrenNodesType barren_type = FindBarrenNodesType::FIND_BARREN_NODES,
                    bool                use_binary_join_tree = true);

    /// avoid copy constructors
    LazyPropagation(const LazyPropagation< GUM_SCALAR >&) = delete;

    /// avoid copy operators
    LazyPropagation< GUM_SCALAR >& operator=(const LazyPropagation< GUM_SCALAR >&) = delete;

    /// destructor
    ~LazyPropagation() override;

    /// @}


    // ############################################################################
    /// @name Accessors / Modifiers
    // ############################################################################
    /// @{

    /// use a new triangulation algorithm
    void setTriangulation(const Triangulation& new_triangulation);

    /// does nothing: the d-separation analysis is always Bayes-Ball
    /** @deprecated deprecated after 3.4.0: the nodes d-separated from the targets given the
     * evidence are always removed (Bayes-Ball) before the junction tree is built */
    [[deprecated("LazyPropagation::setRelevantTensorsFinderType is deprecated after 3.4.0: the "
                 "d-separation analysis is always Bayes-Ball, the type is ignored")]]
    void setRelevantTensorsFinderType(RelevantTensorsFinderType type);

    /// sets how we determine barren nodes
    /** Barren nodes are unnecessary for probability inference, so they can
     * be safely discarded in this case (type = FIND_BARREN_NODES). This
     * speeds-up inference. However, there are some cases in which we do not
     * want to remove barren nodes, typically when we want to answer queries
     * such as Most Probable Explanations (MPE). */
    void setFindBarrenNodesType(FindBarrenNodesType type);

    /// returns the current join tree used
    /** Lazy Propagation does not use a junction tree but a binary join tree
     * because this may enable faster inferences. So do not be surprised to
     * see that some cliques are contained into others in this tree. */
    const JoinTree* joinTree();

    /// returns the current junction tree
    /** Lazy Propagation does not use a junction tree but a binary join tree
     * because this may enable faster inferences. This method return the junction
     * tree, before optimizations
     **/
    const JunctionTree* junctionTree();

    /** @brief returns the probability of evidence
     *
     * It is 0 when the evidence is impossible (no exception, unlike the posteriors), but also when
     * it is below the smallest positive GUM_SCALAR (about 5e-324 for double): 0 does not mean an
     * impossible evidence, evidenceLog2Probability() is then finite. Computed as
     * exp2(evidenceLog2Probability()): its relative error is about |log2 P(e)| times the machine
     * epsilon (about 1e-13 for P(e) = 1e-300). */
    GUM_SCALAR evidenceProbability() final;

    /** @brief returns the binary logarithm of the probability of evidence
     *
     * Computed in the log domain: finite even when the probability of evidence is below the
     * smallest positive GUM_SCALAR (long series of observations), unlike
     * log2(evidenceProbability()).
     * @return log2 P(e); -infinity only when the evidence is impossible (no exception) */
    GUM_SCALAR evidenceLog2Probability() final;

    /// returns the most probable explanation, i.e., X* = argmax_X P(X|e)
    /** the MPE request corresponds to computing X* = argmax_X P(X|e), where X is
     * the set of all the variables in the Bayesian network and e is the set of
     * evidence entered into the network. Method mpe() returns X*, i.e., the
     * instantiation of all the variables in the bayesian network with the
     * highest posterior. If you also wish to get P(X*,e), use Method
     * mpeLog2Posterior() instead.
     * @return an instantiation of all the variables, including those that
     * received hard evidence, such that their joint has the highest possible
     * probability.
     */
    Instantiation mpe();

    /** @brief returns the most probable explanation and its probability, i.e.,
     * (X*, log2(P(X*|e))), where X* = argmax_X P(X|e)
     *
     * @return a pair such that:
     * - its first element is an instantiation of all the variables, including
     *   those that received hard evidence, such that their joint has the highest
     *   possible probability.
     * - its second element is the log2 of the posterior probability of this
     *   instantiation.
     * @warning if the posterior is equal to 0, the log2 value will be equal
     * to std::numeric_limits< GUM_SCALAR >::lowest().
     */
    std::pair< Instantiation, GUM_SCALAR > mpeLog2Posterior();

    /// @}


    protected:
    /// fired before a new evidence is inserted
    void onEvidenceAdded_(const NodeId id, bool isHardEvidence) final;

    /// fired before an evidence is removed
    void onEvidenceErased_(const NodeId id, bool isHardEvidence) final;

    /// fired before all the evidence are erased
    void onAllEvidenceErased_(bool has_hard_evidence) final;

    /** @brief fired before an evidence is changed, in particular when its status
     * (soft/hard) changes
     *
     * @param nodeId the node of the changed evidence
     * @param hasChangedSoftHard true if the evidence has changed from Soft to
     * Hard or from Hard to Soft
     */
    void onEvidenceChanged_(const NodeId id, bool hasChangedSoftHard) final;

    /// fired after a new single target is inserted
    /** @param id The target variable's id. */
    void onMarginalTargetAdded_(const NodeId id) final;

    /// fired before a single target is removed
    /** @param id The target variable's id. */
    void onMarginalTargetErased_(const NodeId id) final;

    /// fired after a new Bayes net has been assigned to the inference engine
    void onModelChanged_(const GraphicalModel* bn) final;

    /// fired by invalidateTensors(): the junction tree is kept, all its tensors are recomputed
    void onTensorsChanged_() final;

    /// fired after a new joint target is inserted
    /** @param set The set of target variable's ids. */
    void onJointTargetAdded_(const NodeSet& set) final;

    /// fired before a joint target is removed
    /** @param set The set of target variable's ids. */
    void onJointTargetErased_(const NodeSet& set) final;

    /// fired after all the nodes of the BN are added as single targets
    void onAllMarginalTargetsAdded_() final;

    /// fired before all the single targets are removed
    void onAllMarginalTargetsErased_() final;

    /// fired before all the joint targets are removed
    void onAllJointTargetsErased_() final;

    /// fired before all single and joint targets are removed
    void onAllTargetsErased_() final;

    /// fired when the state of the inference engine is changed
    void onStateChanged_() final;

    /// prepares inference when the latter is in OutdatedStructure state
    /** Note that the values of evidence are not necessarily
     * known and can be changed between updateOutdatedStructure_ and
     * makeInference_. */
    void updateOutdatedStructure_() final;

    /// prepares inference when the latter is in OutdatedTensors state
    /** Note that the values of evidence are not necessarily
     * known and can be changed between updateOutdatedTensors_ and
     * makeInference_. */
    void updateOutdatedTensors_() final;

    /// called when the inference has to be performed effectively
    /** Once the inference is done, fillPosterior_ can be called. */
    void makeInference_() final;


    /// returns the posterior of a given variable
    /** @param id The variable's id. */
    const Tensor< GUM_SCALAR >& posterior_(NodeId id) final;

    /// returns the posterior of a declared target set
    /** @param set The set of ids of the variables whose joint posterior is
     * looked for. */
    const Tensor< GUM_SCALAR >& jointPosterior_(const NodeSet& set) final;

    /** @brief asks derived classes for the joint posterior of a set of
     * variables not declared as a joint target
     *
     * @param wanted_target The set of ids of the variables whose joint
     * posterior is looked for.
     * @param declared_target the joint target declared by the user that contains
     * set */
    const Tensor< GUM_SCALAR >& jointPosterior_(const NodeSet& wanted_target,
                                                const NodeSet& declared_target) final;

    /// returns a fresh tensor proportional to P(argument,evidence)
    Tensor< GUM_SCALAR >* unnormalizedJointPosterior_(NodeId id) final;

    /// returns a fresh tensor proportional to P(argument,evidence)
    Tensor< GUM_SCALAR >* unnormalizedJointPosterior_(const NodeSet& set) final;


    private:
    using _TensorSet_           = Set< const Tensor< GUM_SCALAR >* >;
    using _ScheduleMultiDimSet_ = Set< const IScheduleMultiDim* >;


    /// whether the nodes d-separated from the targets are removed (false only within mpe() and
    /// evidenceProbability(), which need all the nodes)
    bool _dsep_pruning_{true};

    /// whether the d-separation analysis removed nodes from the current junction tree
    bool _is_jt_pruned_{false};

    /// the type of barren nodes computation we wish
    FindBarrenNodesType _barren_nodes_type_{FindBarrenNodesType::FIND_BARREN_NODES};

    /// the operator for performing the projections
    Tensor< GUM_SCALAR > (*_projection_op_)(const Tensor< GUM_SCALAR >&, const gum::VariableSet&)
        = LPNewprojTensor;

    /// the operator for performing the combinations
    Tensor< GUM_SCALAR > (*_combination_op_)(const Tensor< GUM_SCALAR >&,
                                             const Tensor< GUM_SCALAR >&) = LPNewmultiTensor;

    /** @brief whether the combinations are multiplyAndScale (see _scaleTheCombinations_), until
     * the next change of evidence, of tensors or of model (_resetTheCombinations_) */
    bool _scaled_combinations_{false};

    /** @brief the exponents written by the operations of schedules scaling the new tensors of
     * the messages (see _MessageState_)
     *
     * A deque: the addresses of its elements, given to the schedules, stay valid when it grows. The
     * slots of an arc are reused when its message is computed again. */
    std::deque< int > _scheduled_exponents_;

    /** @brief the largest absolute binary exponent of the maximum of a new tensor of a message
     * left unscaled: a clique multiplies several messages, whose product must stay within the
     * range of GUM_SCALAR. The messages of long chains of evidence are thus scaled in both
     * directions. A clique combining at least 5 messages near 2^-limit may underflow: the inference
     * is then done again with scaled products. A non-null subnormal product does not start it (it
     * is only less precise). A clique combining more than 4 messages near 2^limit, or likelihoods
     * near the largest GUM_SCALAR, may overflow (only likelihoods above 1 make the products grow)
     */
    static constexpr int _message_exponent_limit_
        = std::numeric_limits< GUM_SCALAR >::max_exponent / 4;

    /// the triangulation class creating the junction tree used for inference
    Triangulation* _triangulation_;

    /** @brief indicates whether we should transform junction trees into
     * binary join trees */
    bool _use_binary_join_tree_{true};

    /// the undigraph extracted from the BN and used to construct the join tree
    /** If all nodes are targets, this graph corresponds to the moral graph
     * of the BN. Otherwise, it may be a subgraph of this moral graph. For
     * instance if the BN is A->B->C and only B is a target, _graph_ will be
     * equal to A-B if we exploit barren nodes (C is a barren node and,
     * therefore, can be removed for inference). */
    UndiGraph _graph_;

    /// the join (or junction) tree used to answer the last inference query
    JoinTree* _JT_{nullptr};

    /// the junction tree to answer the last inference query
    JunctionTree* _junctionTree_{nullptr};

    /// indicates whether a new join tree is needed for the next inference
    /** when modifying the set of hard evidence, we can determine that
     * the current JT is no more appropriate for inference. This variable
     * enables us to keep track of this. */
    bool _is_new_jt_needed_{true};

    /// indicates whether the values of the CPTs changed since the tensors of the JT were computed
    /** set by invalidateTensors(): the JT is kept, but its clique tensors, the projections of
     * hard evidence, the messages and the posteriors must be computed again. */
    bool _are_tensors_outdated_{false};

    /// a clique node used as a root in each connected component of _JT_
    /** For usual probabilistic inference, roots is useless. This is useful
     * when computing the probability of evidence. In this case, we need to
     * compute this probability in every connected component and multiply
     * them to get the overall probability of evidence.
     * @warning _roots_ should be computed only when evidenceProbability
     * is called. */
    NodeSet _roots_;

    /// for each node of _graph_ (~ in the Bayes net), associate an ID in the JT
    HashTable< NodeId, NodeId > _node_to_clique_;

    /// for each set target, assign a clique in the JT that contains it
    HashTable< NodeSet, NodeId > _joint_target_to_clique_;

    /// the list of all tensors stored in the cliques
    /** This structure contains a list for each clique in the join tree. If
     * a clique did not received any tensor, then its list is empty but
     * the entry for the clique does exist. Note that clique tensors
     * contain also soft evidence and the CPTs that were projected to
     * remove their variables that received hard evidence. */
    NodeProperty< _ScheduleMultiDimSet_ > _clique_tensors_;

    /// the list of all tensors stored in the separators after inferences
    /** This structure contains all the arcs of the join tree (edges in both
     * directions) whether the arc received any tensor or not. */
    ArcProperty< _ScheduleMultiDimSet_ > _separator_tensors_;

    /// the set of tensors created for the last inference messages
    /** This structure contains only the arcs on which tensors have
     * been created.
     * @warning Note that the CPTs that were projected due to hard
     * evidence do not belong to this structure, they are kept in
     *  _node_to_hard_ev_projected_CPTs_. */
    ArcProperty< _ScheduleMultiDimSet_ > _arc_to_created_tensors_;

    /// the set of single posteriors computed during the last inference
    /** the posteriors are owned by LazyPropagation. */
    NodeProperty< const Tensor< GUM_SCALAR >* > _target_posteriors_;

    /// the set of set target posteriors computed during the last inference
    /** the posteriors are owned by LazyPropagation. */
    HashTable< NodeSet, const Tensor< GUM_SCALAR >* > _joint_target_posteriors_;

    /** @brief the constants resulting from the projections of CPTs defined
     * over only hard evidence nodes
     * @TODO remove this constant and insert the notion of a constant into
     * tensors/multidim arrays */
    NodeProperty< GUM_SCALAR > _constants_;

    /** @brief the state of a message (from one clique to another): computed or not, and the
     * binary exponent of its scaling
     *
     * A message is projected by _projection_op_, then its new tensors whose maximum has a binary
     * exponent beyond _message_exponent_limit_ are multiplied by a power of 2 (_scaleMessage_):
     * directly, the exponents being added into exponent, or by the operations computing them with
     * schedules, which write them into the first nb_scheduled of the nb_slots slots of
     * _scheduled_exponents_ reserved for the arc (from first_slot) when the schedule is executed.
     * The message was thus multiplied by 2^-e, e being the sum of exponent and of these
     * nb_scheduled slots (0 almost always). The exponent is unknown (exponent_known false) when the
     * message was computed with scaled combinations. */
    struct _MessageState_ {
      bool        computed{false};
      bool        exponent_known{true};
      int         exponent{0};
      std::size_t first_slot{0};
      std::size_t nb_slots{0};
      std::size_t nb_scheduled{0};
    };

    /** @brief the states of all the messages, computed or not (filled when the junction tree is
     * built) */
    ArcProperty< _MessageState_ > _message_states_;

    /// the soft evidence stored in the cliques per their assigned node in the BN
    /** This variable is useful for method updateOutdatedTensors_: it
     * enables to know which soft evidence should be removed/added into the
     * cliques of the join tree.
     * @warning These tensors are not owned by LazyPropagation, they are only
     * referenced by it. Only the cliques that contain evidence are
     * filled in this structure. */
    NodeProperty< const IScheduleMultiDim* > _node_to_soft_evidence_;

    /// the CPTs that were projected due to hard evidence nodes
    /** For each node whose CPT is defined over some nodes that contain some
     * hard evidence, assigns a new projected CPT that does not contain
     * these nodes anymore.
     * @warning These tensors are owned by LayPropagation.
     * @warning As these tensors are also inserted in _clique_tensors_, we
     * should not parse _node_to_hard_ev_projected_CPTs_ to delete them but rather
     * parse _clique_tensors_ to do it. */
    NodeProperty< const IScheduleMultiDim* > _node_to_hard_ev_projected_CPTs_;

    /// the hard evidence nodes which were projected in CPTs
    NodeSet _hard_ev_nodes_;

    /// the possible types of evidence changes
    enum EvidenceChangeType { EVIDENCE_ADDED, EVIDENCE_ERASED, EVIDENCE_MODIFIED };

    /** @brief indicates which nodes of the BN have evidence that changed
     * since the last inference */
    NodeProperty< EvidenceChangeType > _evidence_changes_;

    /// indicates whether we should use schedules for inference
    bool _use_schedules_{false};

    /// minimal number of operations to perform in the JT to use schedules
    static constexpr double _schedule_threshold_{1000000.0};

    /// for comparisons with 1 - epsilon
    static constexpr GUM_SCALAR _one_minus_epsilon_{GUM_SCALAR(1.0 - 1e-6)};


    /// check whether a new join tree is really needed for the next inference
    bool _isNewJTNeeded_() const;

    /// create a new junction tree as well as its related data structures
    void _createNewJT_();

    /// (re)compute all the tensors of the junction tree from the current CPTs and evidence
    /** clique tensors, projections of hard evidence, soft evidence, constants, messages and
     * posteriors: everything but the structure of the junction tree */
    void _initializeJTTensors_();

    /// put all the CPTs into the cliques when creating the JT using a schedule
    void _initializeJTCliques_(Schedule& schedule);

    /// put all the CPTs into the cliques when creating the JT without using a schedule
    void _initializeJTCliques_();

    /// sets the operator for performing the projections
    void _setProjectionFunction_(Tensor< GUM_SCALAR > (*proj)(const Tensor< GUM_SCALAR >&,
                                                              const gum::VariableSet&));

    /// sets the operator for performing the combinations
    void _setCombinationFunction_(Tensor< GUM_SCALAR > (*comb)(const Tensor< GUM_SCALAR >&,
                                                               const Tensor< GUM_SCALAR >&));

    /// invalidate all the messages sent from a given clique
    void _diffuseMessageInvalidations_(NodeId from_id, NodeId to_id, NodeSet& invalidated_cliques);

    /// invalidate all messages, posteriors and created tensors
    void _invalidateAllMessages_();

    /// remove all the messages and the tensors they created (the posteriors are kept)
    void _clearAllMessages_();

    /** @brief scales all the products from now on (multiplyAndScale)
     *
     * A null joint posterior may come from an underflow, not from incompatible evidence: the
     * product of the many tensors of a clique holding much evidence (a node with many observed
     * children) is below the smallest double before any projection. The messages are removed and
     * computed again on demand with scaled products: the junction tree and the posteriors already
     * computed are kept; only a null result is an incompatible evidence.
     * @return false if the products were already scaled (nothing done) */
    bool _scaleTheCombinations_();

    /** @brief puts back the plain combination after a change of evidence, of tensors or of
     * model (see _scaleTheCombinations_): the scaled one is used again only if needed */
    void _resetTheCombinations_();

    /// compute a root for each connected component of  _JT_
    void _computeJoinTreeRoots_();

    /** @brief the binary logarithm of the mass of the connected component of _JT_ containing
     * root, i.e., of P(evidence in this component)
     *
     * The messages sent toward root are scaled by powers of 2: the message sent by a clique c to
     * its parent p is 2^-e_(c->p) times the sum, over the variables of c not in the separator, of
     * the product of the tensors of c with the messages sent by its children. With B_c the mass
     * of this product, the mass of the component is log2 B_root + sum_(c->p) e_(c->p). An unknown
     * exponent (see _MessageState_) is computed as log2 B_c - log2 M_(c->p), M_(c->p) being
     * the mass of the message: the product B_c is only computed for root and for these cliques.
     * @pre the messages toward root are computed
     * @throws IncompatibleEvidence if the mass of a clique is null */
    GUM_SCALAR _log2ComponentMass_(NodeId root);

    /** @brief scales a new tensor of a message if the binary exponent of its maximum is beyond
     * _message_exponent_limit_ (scaleIfBeyond)
     * @return the exponent e such that t was multiplied by 2^-e */
    static int _scaleMessage_(Tensor< GUM_SCALAR >& t);

    /** @brief makes the operations of schedule computing the new tensors of the message sent
     * along arc scale them (_scaleMessage_, see _MessageState_)
     * @param schedule the schedule computing the message
     * @param arc the arc along which the message is sent
     * @param message the tensors of the message
     * @param inputs the tensors combined into the message (passed through, they are not scaled) */
    void _scheduleMessageScaling_(Schedule&                    schedule,
                                  const Arc&                   arc,
                                  const _ScheduleMultiDimSet_& message,
                                  const _ScheduleMultiDimSet_& inputs);

    /// remove barren variables using schedules and return the newly created projected tensors
    _ScheduleMultiDimSet_ _removeBarrenVariables_(Schedule&              schedule,
                                                  _ScheduleMultiDimSet_& pot_list,
                                                  gum::VariableSet&      del_vars);

    /// remove barren variables without schedules and return the newly created projected tensors
    _TensorSet_ _removeBarrenVariables_(_TensorSet_& pot_list, gum::VariableSet& del_vars);

    /** @brief removes variables del_vars from a list of tensors and
     * returns the resulting list using schedules */
    _ScheduleMultiDimSet_ _marginalizeOut_(Schedule&             schedule,
                                           _ScheduleMultiDimSet_ pot_list,
                                           gum::VariableSet&     del_vars,
                                           gum::VariableSet&     kept_vars);

    /** @brief removes variables del_vars from a list of tensors and
     * returns the resulting list directly without schedules */
    _ScheduleMultiDimSet_ _marginalizeOut_(_ScheduleMultiDimSet_& pot_list,
                                           gum::VariableSet&      del_vars,
                                           gum::VariableSet&      kept_vars);

    /// creates the message sent by clique from_id to clique to_id using schedules
    void _produceMessage_(Schedule& schedule, NodeId from_id, NodeId to_id);

    /// creates the message sent by clique from_id to clique to_id without schedules
    void _produceMessage_(NodeId from_id, NodeId to_id);

    /// perform the collect phase using schedules
    void _collectMessage_(Schedule& schedule, NodeId id, NodeId from);

    /// perform the collect phase directly without schedules
    void _collectMessage_(NodeId id, NodeId from);

    /// computes the unnormalized posterior of a node using schedules
    Tensor< GUM_SCALAR >* _unnormalizedJointPosterior_(Schedule& schedule, NodeId id);

    /// computes the unnormalized posterior of a node without using schedules
    Tensor< GUM_SCALAR >* _unnormalizedJointPosterior_(NodeId id);

    /// returns a fresh tensor proportional to P(argument,evidence) using schedules
    Tensor< GUM_SCALAR >* _unnormalizedJointPosterior_(Schedule& schedule, const NodeSet& set);

    /// returns a fresh tensor proportional to P(argument,evidence) without using schedules
    Tensor< GUM_SCALAR >* _unnormalizedJointPosterior_(const NodeSet& set);
  };


#ifndef GUM_NO_EXTERN_TEMPLATE_CLASS
  GUM_IGNORE_ATTRIBUTES_BEGIN
  extern template class GUM_PUBLIC_BN LazyPropagation< double >;
  GUM_IGNORE_ATTRIBUTES_END
#endif


} /* namespace gum */

#include <agrum/BN/inference/lazyPropagation_tpl.h>

#endif /* GUM_LAZY_PROPAGATION_H */
