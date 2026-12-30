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

      /** @brief Variables modalities used to compute expectations. */
      dynExpe modal_;

      /** @brief Holds observed variables states. */
      margi evidence_;
      /** @brief Holds the query nodes states. */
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
       * these ranges are stored into a vector of pairs (NodeId, Idx). For thread
       * number i, the pair at index i is the beginning of the range that the
       * thread will have to process: this is the part of the marginal distribution
       * vector of node NodeId starting at index Idx. The pair at index i+1 is the
       * end of this range (not included).
       * @warning the size of threadRanges_ is the number of threads + 1.
       */
      std::vector< std::pair< NodeId, Idx > > threadRanges_;

      // the minimal number of operations that a thread should execute
      Size threadMinimalNbOps_{Size(20)};

      /// @name Protected initialization methods
      /// @{
      /**
       * Initialize t0_ and t1_ clusters.
       */
      void repetitiveInit_();

      /**
       * Initialize lower and upper expectations before inference, with the
       * lower
       * expectation being initialized on the highest modality and the upper
       * expectation being initialized on the lowest modality.
       */
      void initExpectations_();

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
       * Given a node id and one of it's possible vertex obtained during
       *inference,
       *update this node lower and upper expectations.
       *
       * @param id The id of the node to be updated
       * @param vertex A (tensor) vertex of the node credal set
       */
      inline void updateExpectations_(const NodeId& id, const std::vector< GUM_SCALAR >& vertex);

      /**
       * Given a node id and one of it's possible vertex, update it's credal
       *set.
       * To maximise efficiency, don't pass a vertex we know is inside the
       *polytope
       *(i.e. not at an extreme value for any modality)
       *
       * @param id The id of the node to be updated
       * @param vertex A (tensor) vertex of the node credal set
       * @param elimRedund remove redundant vertex (inside a facet)
       */
      inline void updateCredalSets_(const NodeId&                    id,
                                    const std::vector< GUM_SCALAR >& vertex,
                                    const bool&                      elimRedund = false);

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

      public:
      /// @name Constructors / Destructors
      /// @{

      // InferenceEngine ();
      /**
       * Construtor.
       *
       * @param credalNet The credal net to be used with this inference engine.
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

      /**
       * @param repetitive \c True if repetitive independence is to be used,
       * false
       * otherwise. Only useful with dynamic networks.
       */
      void setRepetitiveInd(const bool repetitive);

      /**
       * @param value \c True if vertices are to be stored, false otherwise.
       */
      void storeVertices(const bool value);
      /**
       * @param value \c True if optimal Bayesian networks are to be stored for
       * each
       * variable and each modality.
       */
      void storeBNOpt(const bool value);

      /**
       * Get the current independence status.
       * @return \c True if repetitive, \c False otherwise.
       */
      bool repetitiveInd() const;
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


      /// removes all the evidence entered into the network
      virtual void eraseAllEvidence();

      /// @name Pre-inference initialization methods
      /// @{
      /**
       * Insert variables modalities from file to compute expectations.
       * @param path The path to the modalities file.
       */
      void insertModalsFile(std::string_view path);

      /**
       * Insert variables modalities from map to compute expectations.
       * @param modals The map variable name - modalities.
       */
      void insertModals(const std::map< std::string, std::vector< GUM_SCALAR > >& modals);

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
       * Get the lower marginals of a given node id.
       * @param id The node id which lower marginals we want.
       * @return A constant reference to this node lower marginals.
       */
      Tensor< GUM_SCALAR > marginalMin(const NodeId id) const;

      /**
       * Get the upper marginals of a given node id.
       * @param id The node id which upper marginals we want.
       * @return A constant reference to this node upper marginals.
       */
      Tensor< GUM_SCALAR > marginalMax(const NodeId id) const;

      /**
       * Get the lower marginals of a given variable name.
       * @param varName The variable name which lower marginals we want.
       * @return A constant reference to this variable lower marginals.
       */
      Tensor< GUM_SCALAR > marginalMin(std::string_view varName) const;

      /**
       * Get the upper marginals of a given variable name.
       * @param varName The variable name which upper marginals we want.
       * @return A constant reference to this variable upper marginals.
       */
      Tensor< GUM_SCALAR > marginalMax(std::string_view varName) const;

      /**
       * Get the lower expectation of a given node id.
       * @param id The node id which lower expectation we want.
       * @return A constant reference to this node lower expectation.
       */
      const GUM_SCALAR& expectationMin(const NodeId id) const;

      /**
       * Get the upper expectation of a given node id.
       * @param id The node id which upper expectation we want.
       * @return A constant reference to this node upper expectation.
       */
      const GUM_SCALAR& expectationMax(const NodeId id) const;

      /**
       * Get the lower expectation of a given variable name.
       * @param varName The variable name which lower expectation we want.
       * @return A constant reference to this variable lower expectation.
       */
      const GUM_SCALAR& expectationMin(std::string_view varName) const;

      /**
       * Get the upper expectation of a given variable name.
       * @param varName The variable name which upper expectation we want.
       * @return A constant reference to this variable upper expectation.
       */
      const GUM_SCALAR& expectationMax(std::string_view varName) const;

      /**
       * Get the lower dynamic expectation of a given variable prefix (without
       * the
       * time step included, i.e. call with "temp" to get "temp_0", ...,
       * "temp_T").
       * @param varName The variable name prefix which lower expectation we
       * want.
       * @return A constant reference to the variable lower expectation over all
       * time
       * steps.
       */
      const std::vector< GUM_SCALAR >& dynamicExpectationMin(std::string_view varName) const;

      /**
       * Get the upper dynamic expectation of a given variable prefix (without
       * the
       * time step included, i.e. call with "temp" to get "temp_0", ...,
       * "temp_T").
       * @param varName The variable name prefix which upper expectation we
       * want.
       * @return A constant reference to the variable upper expectation over all
       * time
       * steps.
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
       * Get the vertice of a given node id.
       * @param id The node id which vertice we want.
       * @return A constant reference to this node vertice.
       */
      const std::vector< std::vector< GUM_SCALAR > >& vertices(const NodeId id) const;

      /**
       * Saves marginals to file.
       * @param path The path to the file to be used.
       */
      void saveMarginals(std::string_view path) const;

      /**
       * Saves expectations to file.
       *  @param path The path to the file to be used.
       */
      void saveExpectations(std::string_view path) const;

      /**
       * Saves vertices to file.
       * @param path The path to the file to be used.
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
