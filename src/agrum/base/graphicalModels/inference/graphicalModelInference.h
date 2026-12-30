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
 * @brief This file contains abstract class definitions for graphical models
 *        inference classes.
 *
 * @author Pierre-Henri WUILLEMIN(_at_LIP6) and Christophe GONZALES(_at_AMU)
 */
#ifndef GUM_GRAPHICALMODELINFERENCE_H
#define GUM_GRAPHICALMODELINFERENCE_H


#include <algorithm>
#include <cmath>
#include <exception>
#include <format>
#include <functional>
#include <string>
#include <vector>

#include <agrum/agrum.h>

#include <agrum/base/graphicalModels/graphicalModel.h>
#include <agrum/base/graphicalModels/inference/evidenceValues.h>
#include <agrum/base/multidim/tensor.h>

namespace gum {

  /**
   * @class GraphicalModelInference graphicalModelInference.h
   * <agrum/base/graphicalModels/graphicalModel.h>
   * @brief A generic class for graphical model inference: handles evidence and the
   * current state of the inference
   * @ingroup gm_group
   *
   * The goal of the graphicalModelInference class is twofold:
   * i) handling the common resources of graphical Model inference (model,
   * soft/hard evidence); ii) propose a general high-level scheme for all the
   * inference methods.
   *
   * A specialized inference just has to specify how to prepare inference, how
   * to make inference and how to get the posteriors for nodes and set of nodes.
   * The scheme for every inference derived from graphicalModelInference will be
   * the same:
   *
   * 1- ie=SpecificInference(model);              // state <- OutdatedStructure
   * 2- set targets and evidence in ie
   * 3- ie.prepareInference();                 // state <- Ready4Inference
   * 4.a- change values of evidence in ie      // state <- OutdatedTensors
   * 4.b- change some hard evidence or targets // state <- OutdatedStructure
   * 5- ie.makeInference();                    // state <- Done
   * 6- get posteriors
   * 7- goto 2 or 4
   *
   * graphicalModelInference can be in one of 4 different states:
   * - OutdatedStructure: in this state, the inference is fully unprepared
   *   to be applied because some events changed the "logical" structure of the
   *   model: for instance a node received a hard evidence, which implies that
   *   its outgoing arcs can be removed from the model, hence involving a
   *   structural change in the model.
   * - OutdatedTensors: in this state, the structure of the model remains
   *   unchanged, only some tensors stored in it have changed. Therefore,
   *   the inference probably just needs to invalidate some already computed
   *   tensors to be ready. Only a light amount of preparation is needed to
   *   be able to perform inference.
   * - Ready4Inference: in this state, all the data structures are ready for
   *   inference. There just remains to perform the inference computations.
   * - Done: the heavy computations of inference have been done. There might
   *   still remain a few light computations to perform to get the posterior
   *   tensors we need.
   */

  template < GUM_Numeric GUM_SCALAR >
  class GraphicalModelInference {
    public:
    /**
     * current state of the inference
     *
     * graphicalModelInference can be in one of 4 different states:
     * - OutdatedStructure: in this state, the inference is fully unprepared
     *   to be applied because some events changed the "logical" structure of the
     *   model: for instance a node received a hard evidence, which implies that
     *   its outgoing arcs can be removed from the model, hence involving a
     *   structural change in the model.
     * - OutdatedTensors: in this state, the structure of the model remains
     *   unchanged, only some tensors stored in it have changed. Therefore,
     *   the inference probably just needs to invalidate some already computed
     *   tensors to be ready. Only a light amount of preparation is needed to
     *   be able to perform inference.
     * - Ready4Inference: in this state, all the data structures are ready for
     *   inference. There just remains to perform the inference computations.
     * - Done: the heavy computations of inference have been done. There might
     *   still remain a few light computations to perform to get the posterior
     *   tensors we need.
     */
    enum class StateOfInference { OutdatedStructure, OutdatedTensors, ReadyForInference, Done };


    // ############################################################################
    /// @name Constructors / Destructors
    // ############################################################################
    /// @{

    /// default constructor
    /** @warning note that, by aGrUM's rule, the model is not copied but only
     * referenced by the inference algorithm. */
    explicit GraphicalModelInference(const GraphicalModel* model);

    /// default constructor with a null model (useful for virtual inheritance)
    /** @warning graphicalModelInference is virtually inherited by
     * MarginalTargetedInference. As a result, the lowest descendant of
     * graphicalModelInference will create the latter. To avoid requiring
     * developers to add in the constructors of their inference algorithms a call
     * to graphicalModelInference( model ), we added constructor
     * graphicalModelInference(),
     * which will be called automatically by the lowest descendant.  */
    GraphicalModelInference();

    /// destructor
    virtual ~GraphicalModelInference();

    /// @}


    // ############################################################################
    /// @name Accessors / Modifiers
    // ############################################################################
    /// @{

    /// Returns a constant reference over the IBayesNet referenced by this class
    /** @throws UndefinedElement is raised if no Bayes net has been assigned to
     * the inference. */
    virtual const GraphicalModel& model() const final;

    /// get the domain sizes of the random variables of the model
    virtual const NodeProperty< Size >& domainSizes() const final;

    /// returns whether the inference object is in a ready state
    virtual bool isInferenceReady() const noexcept final;
    /// returns whether the inference object is in a OutdatedStructure state
    virtual bool isInferenceOutdatedStructure() const noexcept final;
    /// returns whether the inference object is in a OutdatedTensor state
    virtual bool isInferenceOutdatedTensors() const noexcept final;
    /// returns whether the inference object is in a InferenceDone state
    /** The inference object is in a done state when the posteriors can be
     * retrieved without performing a new inference, i.e., all the heavy
     * computations have already been performed. Typically, in a junction tree
     * algorithm, this corresponds to a situation in which all the messages
     * needed in the JT have been computed and sent. */
    virtual bool isInferenceDone() const noexcept final;


    /// prepare the internal inference structures for the next inference
    virtual void prepareInference() final;

    /// perform the heavy computations needed to compute the targets' posteriors
    /** In a Junction tree propagation scheme, for instance, the heavy
     * computations are those of the messages sent in the JT. This is precisely
     * what makeInference should compute. Later, the computations of the
     * posteriors can be done "lightly" by multiplying and projecting those
     * messages. */
    virtual void makeInference() final;

    /// clears all the data structures allocated for the last inference
    virtual void clear();

    /**
     * @brief Tells the engine that the values of tensors of its model changed in place.
     *
     * The engine is notified of the changes of the structure of its model and of the evidence, but
     * not of the values of the tensors (CPTs, factors, utilities) modified in place, e.g. by
     * `const_cast< Tensor& >(bn.cpt(node)).fillWith(...)`: it may keep messages or posteriors
     * computed from the former values. After this call, the next inference uses the current values.
     *
     * @post the inference is neither Ready nor Done.
     */
    void invalidateTensors();

    /// returns the state of the inference engine
    virtual StateOfInference state() const noexcept final;

    /// returns the name of the inference algorithm (e.g. "LazyPropagation")
    virtual std::string engineName() const = 0;

    /**
     * @brief Returns a one-line summary of the inference engine.
     *
     * Its name, the number of nodes of its model, the number of evidence, its targets (if any) and
     * its state, e.g. `LazyPropagation{nodes: 3, evidence: 1, targets: 3, joint targets: 0, state:
     * done}`.
     */
    virtual std::string toString() const;
    /// @}


    // ############################################################################
    /// @name Evidence
    // ############################################################################
    /// @{

    /// adds a new hard evidence on node id
    /**
     * @throw UndefinedElement if id does not belong to the Bayesian network
     * @throw InvalidArgument if val is not a value for id
     * @throw InvalidArgument if id already has an evidence
     */
    virtual void addEvidence(NodeId id, const Idx val) final;

    /// adds a new hard evidence on node named nodeName
    /**
     * @throw UndefinedElement if nodeName does not belong to the Bayesian network
     * @throw InvalidArgument if val is not a value for id
     * @throw InvalidArgument if nodeName already has an evidence
     */
    virtual void addEvidence(std::string_view nodeName, const Idx val) final;

    /// adds a new hard evidence on node id
    /**
     * @throw UndefinedElement if id does not belong to the Bayesian network
     * @throw InvalidArgument if val is not a value for id
     * @throw InvalidArgument if id already has an evidence
     */
    virtual void addEvidence(NodeId id, std::string_view label) final;

    /// adds a new hard evidence on node named nodeName
    /**
     * @throw UndefinedElement if nodeName does not belong to the Bayesian network
     * @throw InvalidArgument if val is not a value for id
     * @throw InvalidArgument if nodeName already has an evidence
     */
    virtual void addEvidence(std::string_view nodeName, std::string_view label) final;

    /// adds a new evidence on node id (might be soft or hard)
    /**
     * @throw UndefinedElement if id does not belong to the Bayesian network
     * @throw InvalidArgument if id already has an evidence
     * @throw InvalidArgument if a value of vals is negative or not finite, or if vals=[0,...,0]
     * @throw InvalidArgument if the size of vals is different from the domain
     *        size of node id
     */
    virtual void addEvidence(NodeId id, const std::vector< GUM_SCALAR >& vals) final;

    /// adds a new evidence on node named nodeName (might be soft or hard)
    /**
     * @throw UndefinedElement if id does not belong to the Bayesian network
     * @throw InvalidArgument if nodeName already has an evidence
     * @throw InvalidArgument if a value of vals is negative or not finite, or if vals=[0,...,0]
     * @throw InvalidArgument if the size of vals is different from the domain
     *        size of node nodeName
     */
    virtual void addEvidence(std::string_view                 nodeName,
                             const std::vector< GUM_SCALAR >& vals) final;

    /// adds a new evidence on node id (might be soft or hard)
    /**
     * @throw UndefinedElement if the tensor is defined over several nodes
     * @throw UndefinedElement if the node on which the tensor is defined
     * does not belong to the Bayesian network
     * @throw InvalidArgument if the node of the tensor already has an
     * evidence
     * @throw InvalidArgument if a value of pot is negative or not finite, or if pot=[0,...,0]
     */
    virtual void addEvidence(const Tensor< GUM_SCALAR >& pot) final;

    /// adds a new evidence on node id (might be soft or hard)
    /**
     * @throw UndefinedElement if the tensor is defined over several nodes
     * @throw UndefinedElement if the node on which the tensor is defined
     * does not belong to the Bayesian network
     * @throw InvalidArgument if the node of the tensor already has an
     * evidence
     * @throw InvalidArgument if a value of pot is negative or not finite, or if pot=[0,...,0]
     */
    virtual void addEvidence(Tensor< GUM_SCALAR >&& pot) final;

    /// adds a new set of evidence
    /**
     * @throw UndefinedElement if some tensor is defined over several nodes
     * @throw UndefinedElement if the node on which some tensor is defined
     * does not belong to the Bayesian network
     * @throw InvalidArgument if the node of some tensor already has an
     * evidence
     * @throw InvalidArgument if a value of pot is negative or not finite, or if pot=[0,...,0]
     */
    virtual void addSetOfEvidence(const Set< const Tensor< GUM_SCALAR >* >& potset) final;

    /// adds a new list of evidence
    /**
     * @throw UndefinedElement if some tensor is defined over several nodes
     * @throw UndefinedElement if the node on which some tensor is defined
     * does not belong to the Bayesian network
     * @throw InvalidArgument if the node of some tensor already has an
     * evidence
     * @throw InvalidArgument if a value of pot is negative or not finite, or if pot=[0,...,0]
     */
    virtual void addListOfEvidence(const List< const Tensor< GUM_SCALAR >* >& potlist) final;

    /// change the value of an already existing hard evidence
    /**
     * @throw UndefinedElement if id does not belong to the Bayesian network
     * @throw InvalidArgument if val is not a value for id
     * @throw InvalidArgument if id does not already have an evidence
     */
    virtual void chgEvidence(NodeId id, const Idx val) final;

    /// change the value of an already existing hard evidence
    /**
     * @throw UndefinedElement if nodeName does not belong to the Bayesian network
     * @throw InvalidArgument if val is not a value for id
     * @throw InvalidArgument if id does not already have an evidence
     */
    virtual void chgEvidence(std::string_view nodeName, const Idx val) final;

    /// change the value of an already existing hard evidence
    /**
     * @throw UndefinedElement if id does not belong to the Bayesian network
     * @throw InvalidArgument if val is not a value for id
     * @throw InvalidArgument if id does not already have an evidence
     */
    virtual void chgEvidence(NodeId id, std::string_view label) final;

    /// change the value of an already existing hard evidence
    /**
     * @throw UndefinedElement if nodeName does not belong to the Bayesian network
     * @throw InvalidArgument if val is not a value for id
     * @throw InvalidArgument if id does not already have an evidence
     */
    virtual void chgEvidence(std::string_view nodeName, std::string_view label) final;

    /// change the value of an already existing evidence (might be soft or hard)
    /**
     * @throw UndefinedElement if id does not belong to the Bayesian network
     * @throw InvalidArgument if the node does not already have an evidence
     * @throw InvalidArgument if a value of vals is negative or not finite, or if vals=[0,...,0]
     * @throw InvalidArgument if the size of vals is different from the domain
     *        size of node id
     */
    virtual void chgEvidence(NodeId id, const std::vector< GUM_SCALAR >& vals) final;

    /// change the value of an already existing evidence (might be soft or hard)
    /**
     * @throw UndefinedElement if nodeName does not belong to the Bayesian network
     * @throw InvalidArgument if the node does not already have an evidence
     * @throw InvalidArgument if a value of vals is negative or not finite, or if vals=[0,...,0]
     * @throw InvalidArgument if the size of vals is different from the domain
     *        size of node id
     */
    virtual void chgEvidence(std::string_view                 nodeName,
                             const std::vector< GUM_SCALAR >& vals) final;

    /// change the value of an already existing evidence (might be soft or hard)
    /**
     * @throw UndefinedElement if the tensor is defined over several nodes
     * @throw UndefinedElement if the node on which the tensor is defined
     *        does not belong to the Bayesian network
     * @throw InvalidArgument if the node of the tensor does not already
     *        have an evidence
     * @throw InvalidArgument if a value of pot is negative or not finite, or if pot=[0,...,0]
     */
    virtual void chgEvidence(const Tensor< GUM_SCALAR >& pot) final;

    /// removes all the evidence entered into the network
    virtual void eraseAllEvidence() final;

    /// removes the evidence, if any, corresponding to node id
    /// (an id that is not a node of the model is not an error: nothing is removed)
    virtual void eraseEvidence(NodeId id) final;

    /// removes the evidence, if any, corresponding to node of name nodeName
    /// @throw NotFound if nodeName is not the name of a node of the model
    virtual void eraseEvidence(std::string_view nodeName) final;

    /// indicates whether some node(s) have received evidence
    virtual bool hasEvidence() const final;

    /// indicates whether node id has received an evidence
    /// (false for an id that is not a node of the model)
    virtual bool hasEvidence(NodeId id) const final;

    /// indicates whether node id has received a hard evidence
    /// (false for an id that is not a node of the model)
    virtual bool hasHardEvidence(NodeId id) const final;

    /// indicates whether node id has received a soft evidence
    /// (false for an id that is not a node of the model)
    virtual bool hasSoftEvidence(NodeId id) const final;

    /// indicates whether node nodeName has received an evidence
    /// @throw NotFound if nodeName is not the name of a node of the model
    virtual bool hasEvidence(std::string_view nodeName) const final;

    /// indicates whether node nodeName has received a hard evidence
    /// @throw NotFound if nodeName is not the name of a node of the model
    virtual bool hasHardEvidence(std::string_view nodeName) const final;

    /// indicates whether node nodeName has received a soft evidence
    /// @throw NotFound if nodeName is not the name of a node of the model
    virtual bool hasSoftEvidence(std::string_view nodeName) const final;

    /// returns the number of evidence entered into the Bayesian network
    virtual Size nbrEvidence() const final;

    /// returns the number of hard evidence entered into the Bayesian network
    virtual Size nbrHardEvidence() const final;

    /// returns the number of soft evidence entered into the Bayesian network
    virtual Size nbrSoftEvidence() const final;

    /// returns the set of evidence
    const NodeProperty< const Tensor< GUM_SCALAR >* >& evidence() const;

    /// returns the set of nodes with soft evidence
    const NodeSet& softEvidenceNodes() const;

    /// returns the set of nodes with hard evidence
    const NodeSet& hardEvidenceNodes() const;

    /// indicate for each node with hard evidence which value it took
    const NodeProperty< Idx >& hardEvidence() const;

    /// @}


    protected:
    /// the fields of toString() describing the targets (e.g. ", targets: 3"); empty in this class
    virtual std::string targetsToString_() const;

    /// the part of the state of the inference engine restored by a StateGuard_
    enum class RestoredState_ : char { TargetsAndEvidence, TargetsOnly };

    /**
     * @brief Returns a function restoring the current targets of the inference engine.
     *
     * Nothing to restore in this class: derived classes restore their own targets.
     */
    virtual std::function< void() > targetsRestorer_();

    /// returns a function restoring the current evidence of the inference engine
    std::function< void() > evidenceRestorer_();

    /**
     * @brief Returns a function restoring the current state of the inference engine.
     *
     * The targets (see targetsRestorer_), then, unless state is TargetsOnly, the evidence (see
     * evidenceRestorer_). Restoring the evidence, even unchanged, outdates the inference.
     */
    std::function< void() > stateRestorer_(RestoredState_ state);

    /// restores the state of the inference engine (see stateRestorer_) when destroyed
    /**
     * If the restoration throws while no exception is propagating, this exception is propagated.
     * If the guard is destroyed during stack unwinding, the restoration is still attempted but its
     * own exception (if any) is discarded: the original exception is propagated (a second
     * exception would call std::terminate).
     */
    class StateGuard_ {
      public:
      explicit StateGuard_(GraphicalModelInference< GUM_SCALAR >& inference,
                           RestoredState_ state = RestoredState_::TargetsAndEvidence);
      ~StateGuard_() noexcept(false);

      StateGuard_(const StateGuard_&)            = delete;
      StateGuard_& operator=(const StateGuard_&) = delete;

      private:
      std::function< void() > _restore_;

      /// number of uncaught exceptions when the guard was created
      int _uncaught_exceptions_;
    };

    /// fired when the stage is changed
    virtual void onStateChanged_() = 0;

    /// fired before a new evidence is inserted: an exception thrown by this method cancels the
    /// insertion
    virtual void onEvidenceAdded_(const NodeId id, bool isHardEvidence) = 0;

    /// fired before an evidence is removed
    virtual void onEvidenceErased_(const NodeId id, bool isHardEvidence) = 0;

    /// fired before all the evidence are erased
    virtual void onAllEvidenceErased_(bool contains_hard_evidence) = 0;

    /** @brief fired before an evidence is changed, in particular when its status
     * (soft/hard) changes: an exception thrown by this method cancels the change
     *
     * @param nodeId the node of the changed evidence
     * @param hasChangedSoftHard true if the evidence has changed from Soft to
     * Hard or from Hard to Soft
     *
     */
    virtual void onEvidenceChanged_(const NodeId id, bool hasChangedSoftHard) = 0;

    /// fired after a new Bayes net has been assigned to the engine
    virtual void onModelChanged_(const GraphicalModel* model) = 0;

    /**
     * @brief fired by invalidateTensors(): the values of tensors of the model changed in place
     *
     * By default, nothing: enough for the engines which compute everything from the tensors of the
     * model at each inference. The engines which keep data computed from these values (messages,
     * copies of tensors) discard them here.
     */
    virtual void onTensorsChanged_();

    /// prepares inference when the latter is in OutdatedStructure state
    /** Note that the values of evidence are not necessarily
     * known and can be changed between updateOutdatedStructure_ and
     * makeInference_. */
    virtual void updateOutdatedStructure_() = 0;

    /// prepares inference when the latter is in OutdatedTensors state
    /** Note that the values of evidence are not necessarily
     * known and can be changed between updateOutdatedTensors_ and
     * makeInference_. */
    virtual void updateOutdatedTensors_() = 0;

    /// called when the inference has to be performed effectively
    /** Once the inference is done, fillPosterior_ can be called. */
    virtual void makeInference_() = 0;

    /// put the inference into an outdated model structure state
    /** OutdatedStructure: in this state, the inference is fully unprepared
     * to be applied because some events changed the "logical" structure of the
     * model: for instance a node received a hard evidence, which implies that
     * its outgoing arcs can be removed from the model, hence involving a
     * structural change in the model. As a consequence, the (incremental)
     * inference (probably) needs a significant amount of preparation to be
     * ready for the next inference. In a Lazy propagation, for instance, this
     * step amounts to compute a new join tree, hence a new structure in which
     * inference will be applied. Note that classes that inherit from
     * graphicalModelInference may be smarter than graphicalModelInference and may,
     * in some situations, find out that their data structures are still ok for
     * inference and, therefore, only resort to perform the actions related to the
     * OutdatedTensors state. As an example, consider a LazyPropagation
     * inference in Bayes Net A->B->C->D->E in which C has received hard evidence
     * e_C and E is the only target. In this case, A and B are not needed for
     * inference, the only tensors that matter are P(D|e_C) and P(E|D). So the
     * smallest join tree needed for inference contains only one clique DE. Now,
     * adding new evidence e_A on A has no impact on E given hard evidence e_C. In
     * this case, LazyPropagation can be smart and not update its join tree.*/
    void setOutdatedStructureState_();

    /** @brief puts the inference into an OutdatedTensors state if it is
     * not already in an OutdatedStructure state
     *
     * OutdatedTensors: in this state, the structure of the model remains
     * unchanged, only some tensors stored in it have changed. Therefore,
     * the inference probably just needs to invalidate some already computed
     * tensors to be ready. Only a light amount of preparation is needed to
     * be able to perform inference.
     */
    void setOutdatedTensorsState_();


    private:
    /// the current state of the inference (outdated/ready/done)
    StateOfInference _state_{StateOfInference::OutdatedStructure};

    /// the Bayes net on which we perform inferences
    const GraphicalModel* _model_{nullptr};

    /// the domain sizes of the random variables
    NodeProperty< Size > _domain_sizes_;

    /// the set of evidence entered into the network
    NodeProperty< const Tensor< GUM_SCALAR >* > _evidence_;

    /// assign to each node with a hard evidence the index of its observed value
    NodeProperty< Idx > _hard_evidence_;

    /// assign to each node with a hard evidence the indicator of its observed value
    NodeProperty< const Tensor< GUM_SCALAR >* > _hard_evidence_indicators_;

    /// the set of nodes that received soft evidence
    NodeSet _soft_evidence_nodes_;

    /// the set of nodes that received hard evidence
    NodeSet _hard_evidence_nodes_;


    /// create the internal structure for a hard evidence
    Tensor< GUM_SCALAR > _createHardEvidence_(NodeId id, Idx val) const;

    /// checks the values of an evidence and whether it is a hard evidence (val is then its value)
    /// @throw InvalidArgument if a value is negative or not finite, or if all the values are 0
    bool _isHardEvidence_(const Tensor< GUM_SCALAR >& pot, Idx& val) const;

    /// computes the domain sizes of the random variables
    void _computeDomainSizes_();

    /// sets the indicator of the observed value val of node id (modified in place if it exists)
    void _setHardEvidenceIndicator_(NodeId id, Idx val);

    /// removes the indicator of node id, if any
    void _eraseHardEvidenceIndicator_(NodeId id);

    protected:
    /// set the state of the inference engine and
    /// call the notification onStateChanged_
    /// when necessary (i.e. when the state has effectively changed).
    virtual void setState_(const StateOfInference state) final;

    void setModel_(const GraphicalModel* model);

    /// assigns a model during the inference engine construction
    void setModelDuringConstruction_(const GraphicalModel* model);

    bool hasNoModel_() const;

    /**
     * @brief for each node with a hard evidence, the indicator of its observed value
     *
     * A hard evidence is a tensor with a single non-null value, the likelihood of the observed
     * value, which may differ from 1. The engines project the tensors containing such a node with
     * its indicator, then add log2HardEvidenceLikelihood_() once to log2 P(e).
     */
    const NodeProperty< const Tensor< GUM_SCALAR >* >& hardEvidenceIndicators_() const;

    /// the sum, over the nodes with a hard evidence, of log2 of the likelihood of their observed
    /// value (0 if all these likelihoods are 1)
    GUM_SCALAR log2HardEvidenceLikelihood_() const;
  };
}   // namespace gum

#include <agrum/base/graphicalModels/inference/graphicalModelInference_tpl.h>


#endif   // GUM_GRAPHICALMODELINFERENCE_H
