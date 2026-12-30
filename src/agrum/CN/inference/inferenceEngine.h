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


#ifndef GUM_INFERENCE_ENGINE_H
#define GUM_INFERENCE_ENGINE_H

/**
 * @file
 * @brief Abstract class representing CredalNet inference engines
 * @author Matthieu HOURBRACQ and Pierre-Henri WUILLEMIN(_at_LIP6) and Christophe GONZALES(_at_AMU)
 */
#include <map>
#include <memory>
#include <string_view>

#include <agrum/base/core/approximations/approximationScheme.h>
#include <agrum/base/core/threads/threadData.h>
#include <agrum/base/core/threads/threadNumberManager.h>
#include <agrum/CN/tools/varMod2BNsMap.h>

namespace gum {
  namespace credal {

    /**
     * @class InferenceEngine
     * @headerfile inferenceEngine.h <agrum/CN/inferenceEngine.h>
     * @brief Abstract class template representing a CredalNet inference engine.
     * Used
     * by credal network inference algorithms such as CNLoopyPropagation (inner
     * multi-threading) or CNMonteCarloSampling (outer multi-threading).
     *
     * The results (bounds of the posteriors and of the expectations, vertices) are those of the
     * last makeInference(). A change of the evidence (or of the modalities, or storeVertices(true))
     * makes them out of date: the getters then raise OperationNotAllowed and the next inference
     * starts again from scratch. Unlike the inferences in Bayes nets, a getter never launches the
     * inference itself: a credal inference may be costly.
     *
     * The credal net is not copied but only referenced: the engine is not notified of its changes.
     * After a change of its credal sets, call invalidateTensors(). After a change of its variables
     * or of its arcs, or when another net is loaded in it, a new engine must be created.
     * @ingroup cn_group
     * @tparam GUM_SCALAR A floating type ( float, double, long double ... ).
     * @author Matthieu HOURBRACQ and Pierre-Henri WUILLEMIN(_at_LIP6)
     */
    template < GUM_Numeric GUM_SCALAR >
    class InferenceEngine: public ApproximationScheme, public ThreadNumberManager {
      using credalSet = NodeProperty< std::vector< std::vector< GUM_SCALAR > > >;
      using margi     = NodeProperty< std::vector< GUM_SCALAR > >;
      using expe      = NodeProperty< GUM_SCALAR >;

      using dynExpe = typename gum::HashTable< std::string, std::vector< GUM_SCALAR > >;

      using query   = NodeProperty< std::vector< bool > >;
      using cluster = NodeProperty< std::vector< NodeId > >;

      protected:
      /** @brief A pointer to the Credal Net used. */
      const CredalNet< GUM_SCALAR >* credalNet_;

      /** @brief Old lower marginals used to compute epsilon. */
      margi oldMarginalMin_;
      /** @brief Old upper marginals used to compute epsilon. */
      margi oldMarginalMax_;

      /** @brief Lower marginals. */
      margi marginalMin_;
      /** @brief Upper marginals. */
      margi marginalMax_;

      /** @brief Credal sets vertices, if enabled */
      credalSet marginalSets_;

      /** @brief Lower expectations, if some variables modalities were inserted.
       */
      expe expectationMin_;
      /** @brief Upper expectations, if some variables modalities were inserted.
       */
      expe expectationMax_;

      /** @brief Lower dynamic expectations. If the network is not dynamic it's
       * content is the same as expectationMin_. */
      dynExpe dynamicExpMin_;
      /** @brief Upper dynamic expectations. If the network if not dynamic it's
       * content is the same as expectationMax_. */
      dynExpe dynamicExpMax_;

      /** @brief Variables modalities given by insertModals (deprecated), by name. */
      dynExpe modal_;

      /** @brief The numerical value of each state of the variables of the credal net whose
       * expectations are computed: the modalities given by insertModals (deprecated), otherwise
       * the values of a numerical variable (DiscreteVariable::numerical). */
      NodeProperty< std::vector< GUM_SCALAR > > stateValues_;

      /** @brief Holds observed variables states. */
      margi evidence_;
      /** @brief Holds the query nodes states (variables of the credal network). */
      query query_;

      /** @brief Clusters of nodes used with dynamic networks. Any node key in
       * t0_ is
       * present at \f$ t=0 \f$ and any node belonging to the node set of this
       * key
       * share the same CPT than the key. Used for sampling with repetitive
       * independence. */
      cluster t0_;
      /** @brief Clusters of nodes used with dynamic networks. Any node key in
       * t1_ is
       * present at \f$ t=1 \f$ and any node belonging to the node set of this
       * key
       * share the same CPT than the key. Used for sampling with repetitive
       * independence. */
      cluster t1_;

      /** @brief \c True if credal sets vertices are stored, \c False otherwise.
       * \c
       * False by default. */
      bool storeVertices_ = false;

      /** @brief \c True if the results are those of the current evidence (set by makeInference,
       * reset by a change of the evidence). */
      bool resultsUpToDate_ = false;

      /// \c true after invalidateTensors(), until readCredalNet_()
      bool credalNetChanged_ = false;

      /// @throw OperationNotAllowed if the results are not up to date
      void checkResultsUpToDate_() const;

      /// @throw OperationNotAllowed if the vertices are not stored, or the results not up to date
      void checkVerticesStored_() const;

      /// @throw InvalidArgument if the credal net has no node
      void checkNotEmpty_() const;

      /// reads the credal net again after invalidateTensors(): evidence on its nodes, empty results
      /// @throw CPTError, InvalidArgument as CredalNet::checkCredalSets
      virtual void readCredalNet_();

      /// forgets the results of a former inference (bounds, expectations, vertices)
      void resetResults_();
      /** @brief \c True if using repetitive independence ( dynamic network only
       * ),
       * \c False otherwise. \c False by default. */
      bool repetitiveInd_ = false;
      /** @brief Iterations limit stopping rule used by some algorithms such as
       * CNMonteCarloSampling. The algorithms stops if no changes occured within
       * 1000
       * iterations by default. */
      /// int iterStop_;
      /** @brief \c True is optimal bayes net are stored, for each variable and
       * each
       * modality, \c False otherwise. Not all algorithms offers this option. \c
       * False by default. */
      bool storeBNOpt_ = false;

      /** @brief Object used to efficiently store optimal bayes net during
       * inference,
       * for some algorithms. */
      VarMod2BNsMap< GUM_SCALAR > dbnOpt_;

      /** @brief the ranges of elements of marginalMin_ and marginalMax_ processed
       * by each thread
       *
       * these ranges are stored into a vector of pairs (position in nodes_, Idx). For thread
       * number i, the pair at index i is the beginning of the range that the
       * thread will have to process: this is the part of the marginal distribution
       * vector of the node at this position of nodes_ starting at index Idx. The pair
       * at index i+1 is the end of this range (not included).
       * @warning the size of threadRanges_ is the number of threads + 1.
       */
      std::vector< std::pair< Idx, Idx > > threadRanges_;

      /// the nodes of the credal net in increasing order (their ids may be not contiguous): the
      /// threads share out the positions in this vector
      std::vector< NodeId > nodes_;

      // the minimal number of operations that a thread should execute
      Size threadMinimalNbOps_{Size(20)};

      /// @name Protected initialization methods
      /// @{
      /**
       * Initialize t0_ and t1_ clusters.
       * @throw InvalidArgument if the network is not dynamic (the clusters are not changed)
       */
      void repetitiveInit_();

      /**
       * Initialize stateValues_ and the lower and upper expectations before inference, with the
       * lower expectation being initialized on the highest value and the upper expectation being
       * initialized on the lowest value (whatever their order).
       */
      void initExpectations_();

      /**
       * @brief The modalities of a variable.
       *
       * Those given for its name, otherwise those given for its prefix before the first '_' (the
       * variables X_0, X_1... of a dynamic network share the modalities of X).
       * @param modals The modalities, by name.
       * @param varName The name of the variable.
       * @return no value if the variable has no modalities.
       */
      static optional_ref< const std::vector< GUM_SCALAR > >
          modalitiesOf_(const dynExpe& modals, const std::string& varName);

      /**
       * Initialize lower and upper old marginals and marginals before
       * inference,
       * with the lower marginal being 1 and the upper 0.
       */
      void initMarginals_();

      /**
       * computes Vector threadRanges_, that assigns some part of marginalMin_
       * and marginalMax_ to the threads
       */
      void dispatchMarginalsToThreads_();

      /**
       * Initialize credal set vertices with empty sets.
       */
      void initMarginalSets_();

      /// @}

      /// @name Protected algorithms methods
      /// @{
      /**
       * Compute approximation scheme epsilon using the old marginals and the
       *new
       *ones. Highest delta on either lower or upper marginal is epsilon.
       *
       * Also updates oldMarginals to current marginals.
       *
       * @return Epsilon.
       */
      virtual const GUM_SCALAR computeEpsilon_();

      /**
       * Given a node id and one of it's possible vertex, update it's credal
       *set.
       * To maximise efficiency, don't pass a vertex we know is inside the
       *polytope
       *(i.e. not at an extreme value for any modality)
       *
       * @param id The id of the node to be updated
       * @param vertex A (tensor) vertex of the node credal set
       */
      inline void updateCredalSets_(const NodeId& id, const std::vector< GUM_SCALAR >& vertex);

      /// removes the vertices of the credal set of a node which are convex combinations of the
      /// others
      /// @throw FatalError if lrs needs too many digits
      void elimRedundantVertices_(const NodeId id);

      /// @}

      /// @name Proptected post-inference methods
      /// @{
      /**
       * Rearrange lower and upper expectations to suit dynamic networks.
       */
      void dynamicExpectations_();
      /// @}

      /**
       * Checks an evidence before it is stored.
       * @param id The node of the evidence.
       * @param vals The likelihood of the evidence.
       * @throw UndefinedElement if id does not belong to the Bayesian network
       * @throw InvalidArgument if the size of vals is not the domain size of the node, if a value
       * of vals is negative or not finite, or if vals=[0,...,0]
       */
      void checkEvidence_(NodeId id, const std::vector< GUM_SCALAR >& vals) const;

      /**
       * The likelihood of a hard evidence.
       * @throw UndefinedElement if id does not belong to the Bayesian network
       * @throw InvalidArgument if val is not a value for id
       */
      std::vector< GUM_SCALAR > hardEvidence_(NodeId id, Idx val) const;

      /**
       * The node and the likelihood of an evidence given by a tensor over one variable.
       * @throw NotFound if the variable of pot does not belong to the Bayesian network
       */
      std::pair< NodeId, std::vector< GUM_SCALAR > >
          tensorEvidence_(const Tensor< GUM_SCALAR >& pot) const;

      /// to be called after each change of evidence_: the results are out of date
      void evidenceChanged_();

      /**
       * The lower (or upper) bounds of the posterior of a variable of the credal network.
       * @throw NotFound if id is not a node of the credal network
       */
      std::vector< GUM_SCALAR > posteriorValues_(NodeId id, bool lower) const;

      /// computes the expectations (dynamic or not) from the bounds of the posteriors
      void expectationsFromBounds_();

      /**
       * The lowest (or highest) expectation over the distributions p, lower <= p <= upper.
       *
       * If no distribution respects the bounds (approximate on a loopy network), the lower bounds
       * of the last states are truncated (they sum to more than 1), or the first state receives
       * the missing mass (the upper bounds sum to less than 1).
       */
      static GUM_SCALAR extremeExpectation_(const std::vector< GUM_SCALAR >& lower,
                                            const std::vector< GUM_SCALAR >& upper,
                                            const std::vector< GUM_SCALAR >& values,
                                            bool                             minimize);

      /// the lower (or upper) bound of the expectation of a variable (see expectationMin)
      GUM_SCALAR expectationBound_(NodeId id, bool lower) const;

      public:
      /// @name Constructors / Destructors
      /// @{

      // InferenceEngine ();
      /**
       * Construtor.
       *
       * @param credalNet The credal net to be used with this inference engine.
       * @throw InvalidArgument if credalNet has no node
       */
      explicit InferenceEngine(const CredalNet< GUM_SCALAR >& credalNet);
      /**
       * Destructor.
       */
      ~InferenceEngine() override;

      /// @}

      /// @name Pure virtual methods
      /// @{
      /** To be redefined by each credal net algorithm. Starts the inference. */
      /**
       * Starts the inference. If the results are out of date (see the class), it starts again from
       * scratch; otherwise CNMonteCarloSampling adds its samples to those of the former inference.
       */
      virtual void makeInference() = 0;

      /// returns the name of the inference algorithm (e.g. "CNMonteCarloSampling")
      virtual std::string engineName() const = 0;
      /// @}

      /// @name Getters and setters
      /// @{
      /**
       * Get optimum IBayesNet.
       * @return A pointer to the optimal net object.
       */
      VarMod2BNsMap< GUM_SCALAR >* getVarMod2BNsMap();

      /**
       * Get this credal network.
       * @return A constant reference to this CredalNet.
       */
      const CredalNet< GUM_SCALAR >& credalNet() const;

      /**
       * Get the t0_ cluster.
       * @return A constant reference to the t0_ cluster.
       */
      const NodeProperty< std::vector< NodeId > >& getT0Cluster() const;

      /**
       * Get the t1_ cluster.
       * @return A constant reference to the t1_ cluster.
       */
      const NodeProperty< std::vector< NodeId > >& getT1Cluster() const;

      /// no effect, except for CNMonteCarloSampling
      /// @deprecated deprecated after 3.5.1: use CNMonteCarloSampling::setRepetitiveIndependence
      [[deprecated("setRepetitiveInd is deprecated after 3.5.1, use "
                   "CNMonteCarloSampling::setRepetitiveIndependence instead")]] virtual void
          setRepetitiveInd(const bool repetitive);

      /**
       * @param value \c True if the vertices of the credal sets of the posteriors are to be stored
       * by the next inferences (see posteriorVertices), false otherwise. Setting it to true erases
       * the vertices already stored.
       * @warning With CNMonteCarloSampling, the stored vertices describe only a part of the credal
       * set (see posteriorVertices); the bounds and the expectations use every sample.
       */
      void storeVertices(const bool value);
      /**
       * @param value \c True if optimal Bayesian networks are to be stored for
       * each
       * variable and each modality.
       */
      void storeBNOpt(const bool value);

      /// @return \c false, except for CNMonteCarloSampling
      /// @deprecated deprecated after 3.5.1: use CNMonteCarloSampling::repetitiveIndependence
      [[deprecated("repetitiveInd is deprecated after 3.5.1, use "
                   "CNMonteCarloSampling::repetitiveIndependence instead")]] virtual bool
          repetitiveInd() const;
      /**
       * Get the number of iterations without changes used to stop some
       * algorithms.
       * @return the number of iterations.
       */
      /// int iterStop () const;
      /**
       * @return \c True if vertice are stored, \c False otherwise.
       */
      bool storeVertices() const;
      /**
       * @return \c True if optimal bayes net are stored for each variable and
       * each
       * modality, \c False otherwise.
       */
      bool storeBNOpt() const;
      /// @}

      /// adds a new hard evidence on node id
      /**
       * @throw UndefinedElement if id does not belong to the Bayesian network
       * @throw InvalidArgument if val is not a value for id
       * @throw InvalidArgument if id already has an evidence
       */
      virtual void addEvidence(NodeId id, const Idx val) final;

      /// adds a new hard evidence on node named nodeName
      /**
       * @throw NotFound if nodeName does not belong to the Bayesian network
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
       * @throw NotFound if nodeName does not belong to the Bayesian network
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
       * @throw NotFound if nodeName does not belong to the Bayesian network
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

      /// changes the value of an already existing evidence on node id into a hard evidence
      /**
       * @throw UndefinedElement if id does not belong to the Bayesian network
       * @throw InvalidArgument if val is not a value for id
       * @throw InvalidArgument if id does not already have an evidence
       */
      virtual void chgEvidence(NodeId id, const Idx val) final;

      /// changes the value of an already existing evidence on node nodeName into a hard evidence
      /**
       * @throw NotFound if nodeName does not belong to the Bayesian network
       * @throw InvalidArgument if val is not a value for nodeName
       * @throw InvalidArgument if nodeName does not already have an evidence
       */
      virtual void chgEvidence(std::string_view nodeName, const Idx val) final;

      /// changes the value of an already existing evidence on node id into a hard evidence
      /**
       * @throw UndefinedElement if id does not belong to the Bayesian network
       * @throw NotFound if label is not a label of id
       * @throw InvalidArgument if id does not already have an evidence
       */
      virtual void chgEvidence(NodeId id, std::string_view label) final;

      /// changes the value of an already existing evidence on node nodeName into a hard evidence
      /**
       * @throw NotFound if nodeName does not belong to the Bayesian network
       * @throw NotFound if label is not a label of nodeName
       * @throw InvalidArgument if nodeName does not already have an evidence
       */
      virtual void chgEvidence(std::string_view nodeName, std::string_view label) final;

      /// changes the value of an already existing evidence on node id (might be soft or hard)
      /**
       * @throw UndefinedElement if id does not belong to the Bayesian network
       * @throw InvalidArgument if id does not already have an evidence
       * @throw InvalidArgument if a value of vals is negative or not finite, or if vals=[0,...,0]
       * @throw InvalidArgument if the size of vals is different from the domain size of node id
       */
      virtual void chgEvidence(NodeId id, const std::vector< GUM_SCALAR >& vals) final;

      /// changes the value of an already existing evidence on node nodeName (might be soft or hard)
      /**
       * @throw NotFound if nodeName does not belong to the Bayesian network
       * @throw InvalidArgument if nodeName does not already have an evidence
       * @throw InvalidArgument if a value of vals is negative or not finite, or if vals=[0,...,0]
       * @throw InvalidArgument if the size of vals is different from the domain size of nodeName
       */
      virtual void chgEvidence(std::string_view                 nodeName,
                               const std::vector< GUM_SCALAR >& vals) final;

      /// changes the value of an already existing evidence on the node of pot (might be soft or
      /// hard)
      /**
       * @throw NotFound if the variable of pot does not belong to the Bayesian network
       * @throw InvalidArgument if the node of pot does not already have an evidence
       * @throw InvalidArgument if a value of pot is negative or not finite, or if pot=[0,...,0]
       */
      virtual void chgEvidence(const Tensor< GUM_SCALAR >& pot) final;

      /// removes the evidence, if any, on node id (an unknown id is not an error)
      virtual void eraseEvidence(NodeId id) final;

      /// removes the evidence, if any, on node nodeName
      /**
       * @throw NotFound if nodeName does not belong to the Bayesian network
       */
      virtual void eraseEvidence(std::string_view nodeName) final;

      /// indicates whether at least one node has an evidence
      bool hasEvidence() const;

      /// indicates whether node id has an evidence (false for an unknown id)
      bool hasEvidence(NodeId id) const;

      /// indicates whether node nodeName has an evidence
      /**
       * @throw NotFound if nodeName does not belong to the Bayesian network
       */
      bool hasEvidence(std::string_view nodeName) const;

      /// returns the number of nodes with an evidence
      Size nbrEvidence() const;

      /// removes all the evidence entered into the network
      virtual void eraseAllEvidence();

      /**
       * @brief Tells the engine that the credal sets of its credal net changed.
       *
       * The engine is not notified of the changes of its credal net (setVertices, setInterval,
       * setLinearConstraints, contaminate...). After this call, the results are out
       * of date and the next inference reads the credal net again; the evidence and the queries are
       * kept.
       * @warning the variables and the arcs must be the same: otherwise, create a new engine.
       */
      void invalidateTensors();

      /// @name Pre-inference initialization methods
      /// @{
      /**
       * Insert variables modalities from file to compute expectations.
       * @param path The path to the modalities file.
       * @throw OperationNotAllowed if the file can not be read
       * @throw NotFound, InvalidArgument as insertModals: nothing is changed
       * @deprecated deprecated after 3.5.1: the expectations use the values of the numerical
       * variables (DiscreteVariable::numerical).
       */
      [[deprecated("insertModalsFile is deprecated after 3.5.1, the expectations use the values of "
                   "the numerical variables")]] void
          insertModalsFile(std::string_view path);

      /**
       * Insert variables modalities from map to compute expectations (the former modalities are
       * erased).
       * @param modals The map variable name - modalities. A name is the one of a variable, or the
       * prefix of the variables X_0, X_1... of a dynamic network (X).
       * @throw NotFound if a name is neither a variable nor such a prefix: nothing is changed
       * @throw InvalidArgument if the number of modalities is not the domain size of the
       * variables: nothing is changed
       * @deprecated deprecated after 3.5.1: the expectations use the values of the numerical
       * variables (DiscreteVariable::numerical).
       */
      [[deprecated("insertModals is deprecated after 3.5.1, the expectations use the values of the "
                   "numerical variables")]] void
          insertModals(const std::map< std::string, std::vector< GUM_SCALAR > >& modals);

      /**
       * Insert evidence from file (the former evidence is erased).
       * @param path The path to the evidence file.
       * @throw IOError if the file can not be read
       * @throw NotFound if a name does not belong to the Bayesian network
       * @throw InvalidArgument if a likelihood is invalid (see addEvidence): nothing is changed
       */
      virtual void insertEvidenceFile(std::string_view path);

      /**
       * Insert evidence from map (the former evidence is erased).
       * @param eviMap The map variable name - likelihood.
       * @throw NotFound if a name does not belong to the Bayesian network
       * @throw InvalidArgument if a likelihood is invalid (see addEvidence): nothing is changed
       */
      void insertEvidence(const std::map< std::string, std::vector< GUM_SCALAR > >& eviMap);

      /**
       * Insert evidence from Property (the former evidence is erased).
       * @param evidence The on nodes Property containing likelihoods.
       * @throw UndefinedElement if a node does not belong to the Bayesian network
       * @throw InvalidArgument if a likelihood is invalid (see addEvidence): nothing is changed
       */
      void insertEvidence(const NodeProperty< std::vector< GUM_SCALAR > >& evidence);

      /**
       * Insert query variables states from file.
       * @param path The path to the query file.
       */
      void insertQueryFile(std::string_view path);

      /**
       * Insert query variables and states from Property.
       * @param query The on nodes Property containing queried variables states.
       */
      void insertQuery(const NodeProperty< std::vector< bool > >& query);

      /**
       * @brief Returns the queried states: for each queried node, whether each of its states is
       * queried (given by insertQuery or insertQueryFile).
       */
      const NodeProperty< std::vector< bool > >& queries() const;

      /// @}

      /// @name Post-inference methods
      /// @{

      /**
       * Get the lower bounds of the posterior of a given node id.
       * @param id The node id.
       * @return A tensor over the variable: the lower bound of the posterior probability of each
       * of its values.
       * @throw OperationNotAllowed if the results are not up to date (see makeInference)
       */
      Tensor< GUM_SCALAR > posteriorMin(const NodeId id) const;

      /**
       * Get the upper bounds of the posterior of a given node id.
       * @param id The node id.
       * @return A tensor over the variable: the upper bound of the posterior probability of each
       * of its values.
       * @throw OperationNotAllowed if the results are not up to date (see makeInference)
       */
      Tensor< GUM_SCALAR > posteriorMax(const NodeId id) const;

      /**
       * Get the lower bounds of the posterior of a given variable name.
       * @param varName The variable name.
       * @return A tensor over the variable (see posteriorMin(NodeId)).
       * @throw OperationNotAllowed if the results are not up to date (see makeInference)
       */
      Tensor< GUM_SCALAR > posteriorMin(std::string_view varName) const;

      /**
       * Get the upper bounds of the posterior of a given variable name.
       * @param varName The variable name.
       * @return A tensor over the variable (see posteriorMax(NodeId)).
       * @throw OperationNotAllowed if the results are not up to date (see makeInference)
       */
      Tensor< GUM_SCALAR > posteriorMax(std::string_view varName) const;

      /**
       * Get the lower and upper bounds of the posterior of a given node id.
       * @param id The node id.
       * @return The pair (posteriorMin(id), posteriorMax(id)).
       * @throw OperationNotAllowed if the results are not up to date (see makeInference)
       */
      std::pair< Tensor< GUM_SCALAR >, Tensor< GUM_SCALAR > >
          posteriorBounds(const NodeId id) const;

      /**
       * Get the lower and upper bounds of the posterior of a given variable name.
       * @param varName The variable name.
       * @return The pair (posteriorMin(varName), posteriorMax(varName)).
       * @throw OperationNotAllowed if the results are not up to date (see makeInference)
       */
      std::pair< Tensor< GUM_SCALAR >, Tensor< GUM_SCALAR > >
          posteriorBounds(std::string_view varName) const;

      /// @deprecated deprecated after 3.5.1: use posteriorMin
      [[deprecated(
          "marginalMin is deprecated after 3.5.1, use posteriorMin instead")]] Tensor< GUM_SCALAR >
          marginalMin(const NodeId id) const;

      /// @deprecated deprecated after 3.5.1: use posteriorMax
      [[deprecated(
          "marginalMax is deprecated after 3.5.1, use posteriorMax instead")]] Tensor< GUM_SCALAR >
          marginalMax(const NodeId id) const;

      /// @deprecated deprecated after 3.5.1: use posteriorMin
      [[deprecated(
          "marginalMin is deprecated after 3.5.1, use posteriorMin instead")]] Tensor< GUM_SCALAR >
          marginalMin(std::string_view varName) const;

      /// @deprecated deprecated after 3.5.1: use posteriorMax
      [[deprecated(
          "marginalMax is deprecated after 3.5.1, use posteriorMax instead")]] Tensor< GUM_SCALAR >
          marginalMax(std::string_view varName) const;

      /**
       * Get the lower expectation of a given node id.
       * @param id The node id which lower expectation we want.
       * @return The lower expectation of this node: E = sum_i P(X=i).v_i, v_i
       * the numerical value of the state i (the middle of the interval of a discretized variable).
       * @throw ArgumentError if the variable is not numerical (and has no modalities)
       * @throw OperationNotAllowed if the results are not up to date (see makeInference)
       * @throw NotFound if id is not a node of the credal network
       */
      GUM_SCALAR expectationMin(const NodeId id) const;

      /**
       * Get the upper expectation of a given node id.
       * @param id The node id which upper expectation we want.
       * @return The upper expectation of this node: E = sum_i P(X=i).v_i, v_i
       * the numerical value of the state i (the middle of the interval of a discretized variable).
       * @throw ArgumentError if the variable is not numerical (and has no modalities)
       * @throw OperationNotAllowed if the results are not up to date (see makeInference)
       * @throw NotFound if id is not a node of the credal network
       */
      GUM_SCALAR expectationMax(const NodeId id) const;

      /**
       * Get the lower expectation of a given variable name.
       * @param varName The variable name which lower expectation we want.
       * @return The lower expectation of this variable (see above).
       * @throw ArgumentError if the variable is not numerical (and has no modalities)
       * @throw OperationNotAllowed if the results are not up to date (see makeInference)
       */
      GUM_SCALAR expectationMin(std::string_view varName) const;

      /**
       * Get the upper expectation of a given variable name.
       * @param varName The variable name which upper expectation we want.
       * @return The upper expectation of this variable (see above).
       * @throw ArgumentError if the variable is not numerical (and has no modalities)
       * @throw OperationNotAllowed if the results are not up to date (see makeInference)
       */
      GUM_SCALAR expectationMax(std::string_view varName) const;

      /**
       * Get the lower dynamic expectation of a given variable prefix (without
       * the time step included, i.e. call with "temp" to get "temp_0", ..., "temp_T").
       *
       * The variables temp_t form a dynamic variable temp only if their steps are exactly
       * 0, ..., T; otherwise, and for any other numerical variable, the name of the variable gives
       * its single expectation.
       * @param varName The variable name prefix which lower expectation we want.
       * @return A constant reference to the variable lower expectation over all time steps.
       * @throw OperationNotAllowed if the results are not up to date (see makeInference)
       * @throw NotFound if varName has no dynamic expectation
       */
      const std::vector< GUM_SCALAR >& dynamicExpectationMin(std::string_view varName) const;

      /**
       * Get the upper dynamic expectation of a given variable prefix (without
       * the time step included, i.e. call with "temp" to get "temp_0", ..., "temp_T").
       *
       * The variables temp_t form a dynamic variable temp only if their steps are exactly
       * 0, ..., T; otherwise, and for any other numerical variable, the name of the variable gives
       * its single expectation.
       * @param varName The variable name prefix which upper expectation we want.
       * @return A constant reference to the variable upper expectation over all time steps.
       * @throw OperationNotAllowed if the results are not up to date (see makeInference)
       * @throw NotFound if varName has no dynamic expectation
       */
      const std::vector< GUM_SCALAR >& dynamicExpectationMax(std::string_view varName) const;

      /// @deprecated deprecated after 3.5.1: use dynamicExpectationMin
      [[deprecated("dynamicExpMin is deprecated after 3.5.1, use dynamicExpectationMin "
                   "instead")]] const std::vector< GUM_SCALAR >&
          dynamicExpMin(std::string_view varName) const;

      /// @deprecated deprecated after 3.5.1: use dynamicExpectationMax
      [[deprecated("dynamicExpMax is deprecated after 3.5.1, use dynamicExpectationMax "
                   "instead")]] const std::vector< GUM_SCALAR >&
          dynamicExpMax(std::string_view varName) const;

      /**
       * Get the vertices of the credal set of the posterior of a given node id.
       * @param id The node id.
       * @return One tensor over the variable per vertex found by the inference (a posterior of the
       * variable).
       * @warning With CNMonteCarloSampling, only the sampled posteriors that reach a bound (the
       * least or greatest probability of a state, up to core.epsilonStandard) are kept. From 3
       * states, the credal set has other vertices: the convex hull of the vertices given here is
       * only a part of it, and a small one when a bound is reached by a single sample (a node with
       * several parents): about 2 vertices per state.
       * @throw OperationNotAllowed if the vertices are not stored (see storeVertices(bool)).
       * @throw OperationNotAllowed if the results are not up to date (see makeInference)
       * @throw OperationNotAllowed for a variable that is not binary with CNGL2U
       */
      std::vector< Tensor< GUM_SCALAR > > posteriorVertices(const NodeId id) const;

      /**
       * Get the vertices of the credal set of the posterior of a given variable name.
       * @param varName The variable name.
       * @return One tensor over the variable per vertex (see posteriorVertices(NodeId)).
       * @throw OperationNotAllowed if the vertices are not stored (see storeVertices(bool)).
       * @throw OperationNotAllowed if the results are not up to date (see makeInference)
       */
      std::vector< Tensor< GUM_SCALAR > > posteriorVertices(std::string_view varName) const;

      /**
       * Get the vertices of a given node id.
       * @param id The node id.
       * @return A constant reference to the vertices of this node, as vectors of probabilities.
       * @deprecated deprecated after 3.5.1: use posteriorVertices
       */
      [[deprecated(
          "vertices is deprecated after 3.5.1, use posteriorVertices instead")]] const std::
          vector< std::vector< GUM_SCALAR > >&
          vertices(const NodeId id) const;

      /**
       * Saves marginals to file.
       * @param path The path to the file to be used.
       * @throw OperationNotAllowed if the results are not up to date (see makeInference)
       */
      void saveMarginals(std::string_view path) const;

      /**
       * Saves expectations to file.
       *  @param path The path to the file to be used.
       * @throw OperationNotAllowed if the results are not up to date (see makeInference)
       */
      void saveExpectations(std::string_view path) const;

      /**
       * Saves vertices to file.
       * @param path The path to the file to be used.
       * @throw OperationNotAllowed if the vertices are not stored (see storeVertices) or if the
       * results are not up to date (see makeInference)
       */
      void saveVertices(std::string_view path) const;

      /**
       * Compute dynamic expectations.
       * @see dynamicExpectations_
       * Only call this if an algorithm does not call it by itself.
       */
      void dynamicExpectations();   // if someone forgets the protected call at
                                    // the end
                                    // of its own algorithm, the user can call it

      /**
       * @brief Returns a one-line summary of the inference engine.
       *
       * Its name, the number of nodes of the credal net, the numbers of nodes with an evidence and
       * of queried nodes, and whether the results are up to date, e.g. `CNMonteCarloSampling{nodes:
       * 3, evidence: 1, queries: 2, results: up to date}`.
       */
      std::string toString() const;

      /**
       * @brief Returns the lower and upper posterior probabilities of every state of every node.
       *
       * One line per state, `P(X=x|e) = [min, max]`, followed by `QUERY` for a queried state.
       * @throw OperationNotAllowed if the results are not up to date (see makeInference)
       */
      std::string posteriorsToString() const;

      /**
       * Get approximation scheme state.
       * @return A constant string about approximation scheme state.
       */
      const std::string getApproximationSchemeMsg();

      /// @}

      private:
      /// insertModals without the deprecation (also used by insertModalsFile)
      void _insertModals_(const std::map< std::string, std::vector< GUM_SCALAR > >& modals);

      /**
       * Reads a line of a modalities or evidence file: the name of a variable, then its values.
       * The numbers are read whatever the locale of the program (gum::parseDecimals).
       * @param line The line.
       * @param name The name of the variable (set only if the line is not blank).
       * @param values The values that follow the name.
       * @return false if the line is blank.
       * @throw InvalidArgument if a value is not a decimal number
       */
      static bool _readNamedValues_(const std::string&         line,
                                    std::string&               name,
                                    std::vector< GUM_SCALAR >& values);

      /**
       * @brief Whether a line of a query or evidence file is a section marker.
       *
       * @param line The line (blanks around the marker, such as the '\\r' of a CRLF file, are
       * ignored).
       * @param marker The marker, "[QUERY]" or "[EVIDENCE]".
       * @return true if the first word of the line is the marker.
       */
      static bool _isMarker_(const std::string& line, std::string_view marker);
    };


#ifndef GUM_NO_EXTERN_TEMPLATE_CLASS
    GUM_IGNORE_ATTRIBUTES_BEGIN
    extern template class GUM_PUBLIC_CN InferenceEngine< double >;
    GUM_IGNORE_ATTRIBUTES_END
#endif
  }   // namespace credal
}   // namespace gum

#include <agrum/CN/inference/inferenceEngine_tpl.h>

#endif
