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
 * @brief Implementation of an influence diagram inference algorithm based upon
 * Shaffer-Shenoy's one for bayes net inferences
 */

#ifndef GUM_SHAFERSHENOY_LIMIDS_H
#define GUM_SHAFERSHENOY_LIMIDS_H

#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <agrum/agrum.h>

#include <agrum/base/core/exceptions.h>
#include <agrum/base/graphs/algorithms/triangulations/defaultTriangulation.h>
#include <agrum/base/graphs/algorithms/triangulations/partialOrderedTriangulation.h>
#include <agrum/base/multidim/implementations/multiDimBucket.h>
#include <agrum/base/multidim/implementations/multiDimSparse.h>
#include <agrum/ID/inference/tools/decisionTensor.h>
#include <agrum/ID/inference/tools/influenceDiagramInference.h>

namespace gum {

  /**
   * @class InfluenceDiagramInference influenceDiagramInference.h
   *<agrum/ID/inference/influenceDiagramInference.h>
   * @brief This class implements an algorithm for inference
   * in influence diagrams based upon  Shafer-Shenoy's one for bayes net
   *inferences
   * @ingroup id_group
   *
   * The decisions are solved by single policy update (Lauritzen and Nilsson 2001), which is exact
   * if the diagram is soluble: there is an order of the decisions where each one is extremal (its
   * utility descendants are d-separated from the families of the decisions not solved yet given
   * its own family) once the previous ones are solved. When the decisions are totally ordered (a
   * directed path goes through all of them, as in a classical influence diagram), the no-forgetting
   * assumption is implicit (unless switched off by setImplicitNoForgetting()): each decision is
   * assumed to know the family of the previous one, and the diagram is then soluble. An explicit
   * order given by addNoForgettingAssumption() takes precedence. Otherwise (a LIMID), solubility is
   * checked as above.
   *
   * A LIMID that is not soluble is solved by iterated single policy updating (Lauritzen and Nilsson
   * 2001): starting from the uniform strategy, each decision in turn receives its optimal policy
   * given the current policies of the other ones, the new policy being kept only if it strictly
   * increases the expected utility (by more than a relative tolerance of sqrt(epsilon) of
   * GUM_SCALAR, above the rounding errors: the iteration ends), until no policy changes. The
   * strategy found is a local maximum:
   * no change of a single policy improves it, but it may not be optimal. Its expected utility
   * (MEU()) is computed exactly.
   */
  template < GUM_Numeric GUM_SCALAR >
  class PYGUM_PUBLIC ShaferShenoyLIMIDInference: public InfluenceDiagramInference< GUM_SCALAR > {
    using PhiNodeProperty = NodeProperty< DecisionTensor< GUM_SCALAR > >;
    using PsiArcProperty  = ArcProperty< DecisionTensor< GUM_SCALAR > >;
    using SetOfVars       = gum::VariableSet;


    public:
    // ====================================================================
    /// @name Constructor & destructor
    // ====================================================================
    /// @{

    /**
     * Default constructor.
     * @param infDiag the influence diagram we want to perform inference upon
     */
    explicit ShaferShenoyLIMIDInference(const InfluenceDiagram< GUM_SCALAR >* infDiag);

    /**
     * Destructor.
     */
    virtual ~ShaferShenoyLIMIDInference();

    /// returns "ShaferShenoyLIMIDInference", the name of this inference algorithm
    std::string engineName() const override;

    const JunctionTree* junctionTree() const;

    void clear() override;

    ///@{
    /// No forgetting rule assumption
    void addNoForgettingAssumption(const std::vector< NodeId >& ids);
    void addNoForgettingAssumption(const std::vector< std::string >& names);
    bool hasNoForgettingAssumption() const;

    /**
     * Switches on or off the implicit no-forgetting assumption.
     *
     * When the decisions are totally ordered (a directed path goes through all of them), each
     * decision is by default assumed to know the family of the previous one (classical influence
     * diagram). Switched off, the diagram is solved as a LIMID: each decision only knows its
     * parents. An explicit order given by addNoForgettingAssumption() is applied in both cases.
     *
     * @param on true (default) to assume no-forgetting when the decisions are totally ordered
     */
    void setImplicitNoForgetting(bool on);

    /// true if the no-forgetting assumption is made when the decisions are totally ordered
    bool implicitNoForgetting() const;

    ///@}

    DAG reducedGraph() const;

    std::vector< NodeSet > reversePartialOrder() const;

    InfluenceDiagram< GUM_SCALAR > reducedLIMID() const;

    /**
     * true if the diagram (with the no-forgetting assumption if any) is soluble: the strategy found
     * by makeInference() is then optimal. Otherwise, it is only a local maximum (see the class).
     */
    bool isSolvable() const;


    gum::Tensor< GUM_SCALAR > optimalDecision(NodeId decisionId) final;

    gum::Tensor< GUM_SCALAR > optimalDecision(std::string_view decisionName) final;

    /**
     * Return the posterior probability of a node
     *
     * @param node
     * @return the posterior probability
     */
    virtual const Tensor< GUM_SCALAR >& posterior(NodeId node) final;

    const Tensor< GUM_SCALAR >& posterior(std::string_view name) final;

    /**
     * Return the posterior utility of a node
     *
     * @param node
     * @return the posterior utility of a node
     */
    virtual const Tensor< GUM_SCALAR >& posteriorUtility(NodeId node) final;

    virtual const Tensor< GUM_SCALAR >& posteriorUtility(std::string_view name) final;

    /**
     * Return the pair (mean,variance) for a node
     *
     * @param node
     * @return the pair (mean,variance) for a node
     */
    virtual std::pair< GUM_SCALAR, GUM_SCALAR > meanVar(NodeId node) final;

    std::pair< GUM_SCALAR, GUM_SCALAR > meanVar(std::string_view name) final;

    /**
     * Return the pair (mean,variance) for the total utility (MEU)
     *
     * The variance is the one of the sum of all the utilities (covariances included). It is
     * computed by a collect of the junction tree in the second-order expectation semiring (Li and
     * Eisner, EMNLP 2009), using the optimal strategies: each factor is a triple
     * \f$(\phi, \phi U, \phi U^2)\f$ and the cost is about one additional message passing.
     *
     * @return the pair (mean,variance) for MEU
     */
    std::pair< GUM_SCALAR, GUM_SCALAR > MEU() final;

    protected:
    void onStateChanged_() override;
    void onEvidenceAdded_(NodeId id, bool isHardEvidence) override;
    void onEvidenceErased_(NodeId id, bool isHardEvidence) override;
    void onAllEvidenceErased_(bool contains_hard_evidence) override;
    void onEvidenceChanged_(NodeId id, bool hasChangedSoftHard) override;
    void onModelChanged_(const GraphicalModel* model) override;
    void updateOutdatedStructure_() override;
    void updateOutdatedTensors_() override;
    void makeInference_() override;

    /// Returns the set of non-requisite for node d
    NodeSet nonRequisiteNodes_(NodeId d) const;

    DAG                                          reduced_;
    CliqueGraph                                  reducedJunctionTree_;
    NodeProperty< NodeId >                       node_to_clique_;
    EdgeProperty< SetOfVars >                    varsSeparator_;
    NodeProperty< Tensor< GUM_SCALAR > >         strategies_;
    NodeProperty< DecisionTensor< GUM_SCALAR > > posteriors_;
    NodeProperty< DecisionTensor< GUM_SCALAR > > unconditionalDecisions_;

    void                   createReduced_();
    std::vector< NodeSet > reversePartialOrder_;
    std::vector< NodeId >  solvabilityOrder_;
    /// true if the diagram is soluble (solvabilityOrder_ is empty for a diagram without decision)
    bool                  solvable_ = false;
    std::vector< NodeId > noForgettingOrder_;

    /// the no-forgetting order applied: noForgettingOrder_ if given, else the order of the
    /// decisions if they are totally ordered and implicitNoForgetting_, else empty
    std::vector< NodeId > activeNoForgettingOrder_;

    /// no-forgetting assumed when the decisions are totally ordered
    bool implicitNoForgetting_ = true;

    private:
    /// unnormalized moments of the total utility U: (phi, phi.U, phi.U^2). A missing proba means 1,
    /// a missing utility means 0.
    struct _UtilityMoments_ {
      Tensor< GUM_SCALAR > proba;
      Tensor< GUM_SCALAR > util;
      Tensor< GUM_SCALAR > util2;
      bool                 hasProba   = false;
      bool                 hasUtility = false;
    };

    /// combines other into moments (product in the second-order expectation semiring)
    void _combineMoments_(_UtilityMoments_& moments, const _UtilityMoments_& other) const;

    /// sums out all the variables that do not belong to kept
    _UtilityMoments_ _marginalizeMoments_(const _UtilityMoments_& moments,
                                          const SetOfVars&        kept) const;

    void _completingNoForgettingAssumption_();
    void _reducingLIMID_();
    void _creatingPartialOrder_(const NodeSet& utilities);
    void _checkingSolvability_(const NodeSet& utilities);
    void _creatingJunctionTree_();
    void _findingCliqueForEachNode_(DefaultTriangulation& triangulation);

    /// the factors of the junction tree: the policies of the decisions given in policies, the
    /// uniform policy for the other decisions without evidence
    void initializingInference_(PhiNodeProperty&                            phi,
                                PsiArcProperty&                             psi,
                                const NodeProperty< Tensor< GUM_SCALAR > >& policies);
    /// iterated single policy updating for a LIMID that is not soluble
    void _iteratingSinglePolicyUpdating_();
    void collectingMessage_(PhiNodeProperty& phi, PsiArcProperty& psi, NodeId rootClique);
    void collectingToFollowingRoot_(PhiNodeProperty& phi,
                                    PsiArcProperty&  psi,
                                    NodeId           fromClique,
                                    NodeId           toClique);
    /// computes the optimal policy of decisionNode given the factors in the junction tree (stored
    /// in strategies_) and returns the potential on its family it is computed from (empty with
    /// evidence)
    DecisionTensor< GUM_SCALAR >
         deciding_(PhiNodeProperty& phi, PsiArcProperty& psi, NodeId decisionNode);
    void transmittingMessage_(PhiNodeProperty& phi,
                              PsiArcProperty&  psi,
                              NodeId           fromClique,
                              NodeId           toClique);
    void transmittingFinalMessage_(PhiNodeProperty& phi,
                                   PsiArcProperty&  psi,
                                   NodeId           fromClique,
                                   NodeId           toClique);
    void distributingMessage_(PhiNodeProperty& phi, PsiArcProperty& psi, NodeId rootClique);
    void computingPosteriors_(const PhiNodeProperty& phi, const PsiArcProperty& psi);
    DecisionTensor< GUM_SCALAR > integrating_(const PhiNodeProperty& phi,
                                              const PsiArcProperty&  psi,
                                              NodeId                 clique,
                                              NodeId                 except) const;
    DecisionTensor< GUM_SCALAR >
         integrating_(const PhiNodeProperty& phi, const PsiArcProperty& psi, NodeId clique) const;
    void binarizingMax_(const Tensor< GUM_SCALAR >& decision,
                        const Tensor< GUM_SCALAR >& proba) const;
  };
} /* namespace gum */

#include <agrum/ID/inference/ShaferShenoyLIMIDInference_tpl.h>

#endif /* GUM_SHAFERSHENOY_LIMIDS_H */
