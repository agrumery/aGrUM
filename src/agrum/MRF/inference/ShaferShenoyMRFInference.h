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
 * @brief Implementation of Shafer-Shenoy's algorithm for inference
 * in Markov random fields.
 *
 * @author Christophe GONZALES(_at_AMU) and Pierre-Henri WUILLEMIN(_at_LIP6)
 */
#ifndef GUM_SHAFER_SHENOY_MN_INFERENCE_H
#define GUM_SHAFER_SHENOY_MN_INFERENCE_H

#include <optional>
#include <utility>

#include <agrum/agrum.h>

#include <agrum/base/graphicalModels/inference/scheduler/scheduledInference.h>
#include <agrum/base/graphs/algorithms/triangulations/defaultTriangulation.h>
#include <agrum/base/multidim/utils/tensorScaling.h>
#include <agrum/MRF/inference/tools/evidenceMRFInference.h>
#include <agrum/MRF/inference/tools/jointTargetedMRFInference.h>

namespace gum {


  // the function used to combine two tables
  template < GUM_Numeric GUM_SCALAR >
  INLINE static Tensor< GUM_SCALAR > SSNewMNmultiTensor(const Tensor< GUM_SCALAR >& t1,
                                                        const Tensor< GUM_SCALAR >& t2);

  // the function used to combine two tables
  template < GUM_Numeric GUM_SCALAR >
  INLINE static Tensor< GUM_SCALAR > SSNewMNprojTensor(const Tensor< GUM_SCALAR >& t1,
                                                       const gum::VariableSet&     del_vars);

  /**
   * @class ShaferShenoyMRFInference ShaferShenoyMRFInference.h
   * <agrum/MRF/inference/ShaferShenoyMRFInference.h>
   * @brief Implementation of Shafer-Shenoy's propagation algorithm
   * for inference in Markov random fields
   * @ingroup mn_inference
   *
   * @details The factors of a Markov random field are not normalized: the products of factors
   * and messages may overflow or underflow. Two kinds of tables are multiplied by a power of 2
   * (exact in floating point, the normalized posteriors are unchanged):
   * - each message, whose maximum is brought into [0.5,1) after its projection (_scaleMessage_,
   *   directly or by the operation of the schedule computing it), its exponent being kept in
   *   _message_exponents_;
   * - the tensor of a clique combined from several tensors, only when the exponent of its
   *   maximum exceeds half the range of exponents, or combined again with scaled products if it
   *   overflowed or underflowed (_fitCliqueTensorRange_, scale kept in _clique_ss_log2_scale_).
   *
   * Z(e) is computed as a binary logarithm from the messages sent toward a root of each connected
   * component of the junction tree, the scales being added back (_log2EvidenceMass_), and
   * evidenceLog2Probability() returns log2 Z(e) - log2 Z, log2 Z being computed once without
   * evidence.
   */
  template < GUM_Numeric GUM_SCALAR >
  class ShaferShenoyMRFInference:
      public JointTargetedMRFInference< GUM_SCALAR >,
      public EvidenceMRFInference< GUM_SCALAR >,
      public ScheduledInference {
    public:
    // ############################################################################
    /// @name Constructors / Destructors
    // ############################################################################
    /// @{

    /// default constructor
    explicit ShaferShenoyMRFInference(const IMarkovRandomField< GUM_SCALAR >* MN,
                                      bool use_binary_join_tree = true);

    /// destructor
    ~ShaferShenoyMRFInference() override;

    /// @}


    // ############################################################################
    /// @name Accessors / Modifiers
    // ############################################################################
    /// @{

    /// use a new triangulation algorithm
    void setTriangulation(const Triangulation& new_triangulation);

    /// returns the current join tree used
    /** ShaferShenoy does not use a junction tree but a binary join tree
     * because this may enable faster inferences. So do not be surprised to
     * see that some cliques are contained into others in this tree. */
    const JoinTree* joinTree();

    /// returns the current junction tree
    /** ShaferShenoy does not use a junction tree but a binary join tree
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
     * epsilon (about 1e-13 for P(e) = 1e-300).
     * @throw IncompatibleEvidence if some evidence is entered and the partition function Z of the
     * MRF is null (every configuration has a null weight): P(e) = Z(e) / Z is not defined. */
    GUM_SCALAR evidenceProbability() final;

    /** @brief returns the binary logarithm of the probability of evidence
     *
     * P(e) = Z(e) / Z, computed in the log domain: finite even when P(e) is below the smallest
     * positive GUM_SCALAR, unlike log2(evidenceProbability()). The partition function Z is computed
     * (by an inference without evidence) at the first call and kept until the MRF assigned to the
     * engine changes.
     * @return log2 P(e); -infinity only when the evidence is impossible (no exception)
     * @throw IncompatibleEvidence if some evidence is entered and the partition function Z of the
     * MRF is null (every configuration has a null weight): P(e) = Z(e) / Z is not defined.
     * @warning modifying in place the values of a factor of the MRF is not detected by the engine.
     */
    GUM_SCALAR evidenceLog2Probability() final;

    /// @}


    protected:
    /// check if the vars form a possible computable joint (can be redefined by
    /// subclass)
    bool    isExactJointComputable_(const NodeSet& vars) final;
    NodeSet superForJointComputable_(const NodeSet& vars) final;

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

    /// fired after a new Markov net has been assigned to the inference engine
    void onModelChanged_(const GraphicalModel* mn) final;

    /// fired by invalidateTensors(): the junction tree is kept, all its tensors are recomputed
    void onTensorsChanged_() final;

    /// fired after a new Markov net has been assigned to the inference engine
    virtual void onMRFChanged_(const IMarkovRandomField< GUM_SCALAR >* mn) final;

    /// fired after a new joint target is inserted
    /** @param set The set of target variable's ids. */
    void onJointTargetAdded_(const NodeSet& set) final;

    /// fired before a joint target is removed
    /** @param set The set of target variable's ids. */
    void onJointTargetErased_(const NodeSet& set) final;

    /// fired after all the nodes of the MRF are added as single targets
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
     * makeMRFInference_. */
    void updateOutdatedStructure_() final;

    /// prepares inference when the latter is in OutdatedTensors state
    /** Note that the values of evidence are not necessarily
     * known and can be changed between updateOutdatedStructure_ and
     * makeMRFInference_. */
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
    /** @brief returns the binary logarithm of the unnormalized mass Z(e) of the evidence (the
     * partition function without evidence)
     *
     * For each connected component of the junction tree, the messages are collected toward a
     * root r. The message sent by a clique c to its parent p is computed from the tensor of c,
     * divided by 2^s_c (_clique_ss_log2_scale_), and is multiplied by 2^-e_(c->p)
     * (_message_exponents_). With B_r the mass of the product of the tensor of r with the messages
     * it receives, the binary logarithm of the mass of the component is then
     * log2 B_r + s_r + sum_(c->p) (s_c + e_(c->p)). When s_c (NaN) or e_(c->p)
     * (_unknown_exponent_messages_) is unknown, the term of arc (c,p) is computed as
     * log2 B_c - log2 M_(c->p), M_(c->p) being the mass of the message, B_c being computed from
     * the tensors of c themselves if s_c is unknown. log2 Z(e) is the sum of these masses and of
     * the binary logarithms of the constants.
     * @throw IncompatibleEvidence if Z(e) = 0 */
    GUM_SCALAR _log2EvidenceMass_();

    /** @brief brings the tensor of a clique combined from several tensors back into range
     *
     * The product of the factors of a clique may overflow or underflow: if its maximum is beyond
     * half the range of exponents, it is multiplied by a power of 2 (exact, the messages and the
     * posteriors do not depend on this scale); if it is not finite or null, the tensors of the
     * clique are combined again, each product being scaled. The usual tables are left unchanged.
     * The scale is stored into _clique_ss_log2_scale_.
     * @pre _clique_ss_tensor_[clique] is the result of a combination (owned by the engine) */
    void _fitCliqueTensorRange_(NodeId clique);

    /// log2 Z, Z being the partition function of the MRF (cache for evidenceLog2Probability)
    std::optional< GUM_SCALAR > _log2_partition_function_;

    using _TensorSet_           = Set< const Tensor< GUM_SCALAR >* >;
    using _ScheduleMultiDimSet_ = Set< const IScheduleMultiDim* >;
    using _TensorSetIterator_   = SetIteratorSafe< const Tensor< GUM_SCALAR >* >;

    /// the operator for performing the projections
    Tensor< GUM_SCALAR > (*_projection_op_)(const Tensor< GUM_SCALAR >&, const gum::VariableSet&)
        = SSNewMNprojTensor;

    /** @brief the operator for performing the combinations of the messages and of the posteriors
     *
     * The tensors of the cliques are combined by plain products, their scale being set by
     * _fitCliqueTensorRange_. multiplyAndScale after an underflow (_scaleTheCombinations_). */
    Tensor< GUM_SCALAR > (*_combination_op_)(const Tensor< GUM_SCALAR >&,
                                             const Tensor< GUM_SCALAR >&) = SSNewMNmultiTensor;

    /// the triangulation class creating the junction tree used for inference
    Triangulation* _triangulation_;

    /** @brief indicates whether we should transform junction trees into
     * binary join trees */
    bool _use_binary_join_tree_{true};

    /// the undigraph extracted from the MRF and used to construct the join tree
    /** If all nodes are targets, this graph corresponds to the graph
     * of the MRF. Otherwise, it may be a subgraph of this moral graph. */
    UndiGraph _graph_;

    /// the join (or junction) tree used to answer the last inference query
    JoinTree* _JT_{nullptr};

    /// a root for each connected component of _JT_ (for the probability of evidence)
    std::vector< NodeId > _roots_;

    /// the junction tree to answer the last inference query
    JunctionTree* _junctionTree_{nullptr};

    /// indicates whether a new join tree is needed for the next inference
    /** when modifying the set of hard evidence, we can determine that
     * the current JT is no more appropriate for inference. This variable
     * enables us to keep track of this. */
    bool _is_new_jt_needed_{true};

    /// indicates whether the values of the factors changed since the tensors of the JT were
    /// computed
    /** set by invalidateTensors(): the JT is kept, but its clique tensors, the projections of
     * hard evidence, the messages and the posteriors must be computed again. */
    bool _are_tensors_outdated_{false};

    /// for each node of _graph_ (~ in the Markov net), associate an ID in the JT
    /** This mapping is useful notably to determine where the soft evidence are
     * entered into the _JT_.
     * @warning: nodes that received hard evidence do not belong to this
     * data structure (as they do not belong to the _JT_) */
    NodeProperty< NodeId > _node_to_clique_;

    /// assign to each factor in the MRF the clique that will contain it
    HashTable< const Tensor< GUM_SCALAR >*, NodeId > _factor_to_clique_;

    /// assign to each node the set of factors containing it
    /** Nodes that are assigned no factor (do they exist?) are assigned
     * an empty factor set */
    NodeProperty< _TensorSet_ > _node_to_factors_;

    /// for each set target, assign a clique in the JT that contains it
    HashTable< NodeSet, NodeId > _joint_target_to_clique_;

    /// the list of all tensors stored in the cliques
    /** This structure contains a list for each clique in the join tree. If
     * a clique did not received any tensor, then its list is empty but
     * the entry for the clique does exist. Note that clique tensors
     * contain also soft evidence and the factors that were projected to
     * remove their variables that received hard evidence. The product of all
     * these tensors is precisely the tensor stored into
     * _clique_ss_tensor_ */
    NodeProperty< _ScheduleMultiDimSet_ > _clique_tensors_;

    /// the tensors stored into the cliques by Shafer-Shenoy
    /** For a given clique, there is an entry in _clique_ss_tensor_ even
     * if the clique received no tensor. In this case, the tensor stored is
     * equal to nullptr, else it is equal to the combination of all the
     * corresponding list of tensors in _clique_ss_tensor_. */
    NodeProperty< const IScheduleMultiDim* > _clique_ss_tensor_;

    /** @brief for each clique whose tensor is combined from several tensors, the binary logarithm
     * of the power of 2 by which _fitCliqueTensorRange_ divided it (0 if unchanged, NaN if unknown:
     * the tensors were combined again with scaled products) */
    NodeProperty< GUM_SCALAR > _clique_ss_log2_scale_;

    /** @brief the binary exponents of the messages: the message sent along arc (c,p) was
     * multiplied by 2^-e after its projection (_scaleMessage_), e being the exponent of the arc
     *
     * With schedules, e is written by the operation computing the message when the schedule is
     * executed. */
    ArcProperty< int > _message_exponents_;

    /// the messages computed with scaled products, whose exponent does not give their scale
    ArcSet _unknown_exponent_messages_;

    /// whether the products of the messages and of the posteriors are scaled (multiplyAndScale)
    bool _scaled_combinations_{false};

    /** @brief brings the maximum of a message into [0.5,1) by a power of 2 (always, the factors of
     * an MRF being of any magnitude)
     * @return the exponent e such that t was multiplied by 2^-e */
    static int _scaleMessage_(Tensor< GUM_SCALAR >& t);

    /// the list of all tensors stored in the separators after inferences
    /** This structure contains all the arcs of the join tree (edges in both
     * directions) whether the arc received any tensor or not. If they did
     * not receive any tensor, then they contain a nullptr pointer. */
    ArcProperty< const IScheduleMultiDim* > _separator_tensors_;

    /// the set of tensors created for the last inference messages
    /** This structure contains some pointer only for the arcs on which a
     * tensor has been created. Arcs for which no tensor was created do
     * not belong to this structure.
     * @warning Note that the factors that were projected due to hard
     * evidence do not belong to this structure, they are kept in
     *  _node_to_hard_ev_projected_factors_. */
    ArcProperty< const IScheduleMultiDim* > _arc_to_created_tensors_;

    /// the set of single posteriors computed during the last inference
    /** the posteriors are owned by ShaferShenoyMRFInference. */
    NodeProperty< const Tensor< GUM_SCALAR >* > _target_posteriors_;

    /// the set of set target posteriors computed during the last inference
    /** the posteriors are owned by ShaferShenoyMRFInference. */
    HashTable< NodeSet, const Tensor< GUM_SCALAR >* > _joint_target_posteriors_;

    /** @brief the constants resulting from the projections of CPTs defined
     * over only hard evidence nodes
     * @TODO remove this constant and insert the notion of a constant into
     * tensors/multidim arrays */
    HashTable< const Tensor< GUM_SCALAR >*, GUM_SCALAR > _constants_;

    /// indicates whether a message (from one clique to another) has been computed
    /** Here, all the messages, computed or not, are put into the property, only
     * the Boolean makes the difference between messages computed and those that
     * were not computed */
    ArcProperty< bool > _messages_computed_;

    /// the soft evidence stored in the cliques per their assigned node in the MRF
    /** This variable is useful for method updateOutdatedTensors_: it
     * enables to know which soft evidence should be removed/added into the
     * cliques of the join tree.
     * @warning These tensors are not owned by ShaferShenoyMRFInference,
     * they are only referenced by it. Only the cliques that contain evidence
     * are filled in this structure. */
    NodeProperty< const IScheduleMultiDim* > _node_to_soft_evidence_;

    /// the factors that were projected due to hard evidence nodes
    /** For each node whose factor is defined over some nodes that contain some
     * hard evidence, assigns a new projected factor that does not contain
     * these nodes anymore.
     * @warning These tensors are owned by the inference class. */
    HashTable< const Tensor< GUM_SCALAR >*, const IScheduleMultiDim* > _hard_ev_projected_factors_;

    /// the hard evidence nodes which were projected in factors
    NodeSet _hard_ev_nodes_;

    /// the possible types of evidence changes
    enum EvidenceChangeType { EVIDENCE_ADDED, EVIDENCE_ERASED, EVIDENCE_MODIFIED };

    /** @brief indicates which nodes of the MRF have evidence that changed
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

    /// (re)compute all the tensors of the junction tree from the current factors and evidence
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

    /** @brief scales the products of the messages and of the posteriors from now on
     *
     * A product of a clique tensor and of messages may underflow although the evidence is possible:
     * the messages are then computed again on demand with multiplyAndScale.
     * @return false if the products were already scaled */
    bool _scaleTheCombinations_();

    /// puts back the plain products (fired by the changes of the evidence and of the model)
    void _resetTheCombinations_();

    /// log2 Z(e), -infinity if the evidence is impossible: a null mass is computed again with
    /// scaled products (see _scaleTheCombinations_)
    GUM_SCALAR _log2EvidenceMassWithScaling_();

    /// a new tensor of 1 over vars: the unnormalized posterior of a clique without tensor (its
    /// variables have no factor and no evidence)
    static Tensor< GUM_SCALAR >* _constantTensor_(const gum::VariableSet& vars);

    /** @brief removes variables del_vars from a list of tensors and
     * returns the resulting list using schedules */
    const IScheduleMultiDim* _marginalizeOut_(Schedule&             schedule,
                                              _ScheduleMultiDimSet_ pot_list,
                                              gum::VariableSet&     del_vars,
                                              gum::VariableSet&     kept_vars);

    /** @brief removes variables del_vars from a list of tensors and
     * returns the resulting list directly without schedules */
    const IScheduleMultiDim* _marginalizeOut_(_ScheduleMultiDimSet_& pot_list,
                                              gum::VariableSet&      del_vars,
                                              gum::VariableSet&      kept_vars);

    /// creates the message sent by clique from_id to clique to_id using schedules
    void _produceMessage_(Schedule& schedule, NodeId from_id, NodeId to_id);

    /// creates the message sent by clique from_id to clique to_id without schedules
    void _produceMessage_(NodeId from_id, NodeId to_id);

    /// perform the collect phase using schedules
    void _collectMessage_(Schedule& schedule, NodeId id, NodeId from);

    /// actually perform the collect phase directly without schedules
    void _collectMessage_(NodeId id, NodeId from);

    /// computes the unnormalized posterior of a node using schedules
    Tensor< GUM_SCALAR >* _unnormalizedJointPosterior_(Schedule& schedule, NodeId id);

    /// computes the unnormalized posterior of a node without using schedules
    Tensor< GUM_SCALAR >* _unnormalizedJointPosterior_(NodeId id);

    /// returns a fresh tensor proportional to P(argument,evidence) using schedules
    Tensor< GUM_SCALAR >* _unnormalizedJointPosterior_(Schedule& schedule, const NodeSet& set);

    /// returns a fresh tensor proportional to P(argument,evidence) without using schedules
    Tensor< GUM_SCALAR >* _unnormalizedJointPosterior_(const NodeSet& set);


    /// avoid copy constructors
    ShaferShenoyMRFInference(const ShaferShenoyMRFInference< GUM_SCALAR >&) = delete;

    /// avoid copy operators
    ShaferShenoyMRFInference< GUM_SCALAR >& operator=(const ShaferShenoyMRFInference< GUM_SCALAR >&)
        = delete;
  };


#ifndef GUM_NO_EXTERN_TEMPLATE_CLASS
  GUM_IGNORE_ATTRIBUTES_BEGIN
  extern template class GUM_PUBLIC_MRF ShaferShenoyMRFInference< double >;
  GUM_IGNORE_ATTRIBUTES_END
#endif


} /* namespace gum */

#include <agrum/MRF/inference/ShaferShenoyMRFInference_tpl.h>

#endif /* SHAFER_SHENOY_INFERENCE_H */
