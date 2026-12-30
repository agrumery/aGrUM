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
 * @brief Loopy propagation of probability intervals in credal networks.
 * @author Matthieu HOURBRACQ and Pierre-Henri WUILLEMIN(_at_LIP6) and Christophe GONZALES(_at_AMU)
 */

#ifndef GUM_CN_LOOPY_PROPAGATION_H
#define GUM_CN_LOOPY_PROPAGATION_H

#include <optional>
#include <string_view>
#include <utility>
#include <vector>

#include <agrum/CN/inference/inferenceEngine.h>
#include <agrum/CN/tools/intervalCPT.h>

namespace gum {
  namespace credal {

    /**
     * @class CNLoopyPropagation CNLoopyPropagation.h
     * <agrum/CN/CNLoopyPropagation.h>
     * @ingroup cn_group
     * @brief Loopy propagation of probability intervals in a credal network.
     *
     * The messages of Pearl, with one interval per state (see IntervalMessage and IntervalCPT): an
     * extension of the algorithm A/R+ (da Rocha, Cozman and de Campos, UAI 2003) to any graph and
     * any domain size. On binary networks, the messages are those of the algorithm L2U.
     *
     * If the graph of the net is a forest, the bounds contain the exact ones (and are equal to them
     * for a binary net with positive probabilities), unless the inference is stopped by maxIter or
     * maxTime. With cycles, there is no guarantee and the convergence itself is not certain. The
     * error of the approximation scheme is s / (1 + s), where s is the sum of the changes of the
     * bounds of the messages in an iteration.
     *
     * The credal net is read at construction, then after invalidateTensors(). Only hard evidence is
     * supported.
     * @tparam GUM_SCALAR A floating type ( float, double, long double ... ).
     * @author Matthieu HOURBRACQ and Pierre-Henri WUILLEMIN(_at_LIP6)
     */
    template < GUM_Numeric GUM_SCALAR >
    class CNLoopyPropagation: public InferenceEngine< GUM_SCALAR > {
      public:
      /**
       * Inference type to be used by the algorithm.
       */
      enum class InferenceType : char {
        nodeToNeighbours, /**< Uses a node-set so we don't iterate on nodes that
                             can't send a new message. Should be the fastest
                             inference type. A step is going through the
                             node-set. */

        ordered,          /**< Chooses an arc ordering and sends messages accordingly at
                             all
                             steps. Avoid it since it can give slightly worse results
                             than
                             other inference types. A step is going through all arcs. */

        randomOrder       /**< Chooses a random arc ordering and sends messages
                             accordingly. A new order is set at each step. A step is
                             going
                             through all arcs. */
      };

      /// @name Public algorithm methods
      /// @{

      /** Starts the inference. */
      void makeInference() override;

      void insertEvidenceFile(std::string_view path) override;

      /// @}

      /// @name Getters and setters
      /// @{

      /**
       * %Set the inference type.
       * @param inft The chosen \c InferenceType.
       */
      void inferenceType(InferenceType inft);

      /**
       * Get the inference type.
       * @return The inference type.
       */
      InferenceType inferenceType();

      /// @}

      /// @name Post-inference methods
      /// @{

      /**
       * Erase all inference related data to perform another one. You need to
       * insert
       * evidence again if needed but modalities are kept. You can insert new
       * ones by
       * using the appropriate method which will delete the old ones.
       */
      void eraseAllEvidence() override;

      /**
       * Saves the marginals in a text file (easier to read but harder for scripts to parse than
       * saveMarginals()).
       * @param path The file written is \c path whose extension is replaced by .res; a file .evi is
       * copied at its beginning.
       * @throw OperationNotAllowed if the results are not up to date (see makeInference)
       * @throw NotFound if the file cannot be written, or the file .evi cannot be read
       * @deprecated deprecated after 3.5.0: use saveMarginals() of InferenceEngine.
       */
      [[deprecated("CNLoopyPropagation::saveInference is deprecated after 3.5.0, use "
                   "saveMarginals instead")]] void
          saveInference(std::string_view path);

      /// @}

      /// @name Constructors / Destructors
      /// @{
      /**
       * Constructor.
       * @param credalNet The CredalNet to be used with this algorithm.
       * @throw OperationNotAllowed if credalNet is not separately specified.
       */
      explicit CNLoopyPropagation(const CredalNet< GUM_SCALAR >& credalNet);
      /** Destructor. */
      ~CNLoopyPropagation() override;

      /// returns "CNLoopyPropagation", the name of this inference algorithm
      std::string engineName() const override;
      /// @}

      protected:
      /// also reads the credal sets again
      void readCredalNet_() override;

      /// a parameter of the scheme changed: the next inference is a new computation
      void onApproximationSchemeChanged_() override;

      private:
      /// To easily access InferenceEngine< GUM_SCALAR > methods.
      using _infE_ = InferenceEngine< GUM_SCALAR >;

      using _Message_ = IntervalMessage< GUM_SCALAR >;

      /// the bounds of a likelihood: for each state, its lowest and its highest values
      using _Likelihood_ = std::pair< std::vector< GUM_SCALAR >, std::vector< GUM_SCALAR > >;

      /// an arc of the net: its head and the position of its tail among the parents of the head
      struct _Link_ {
        Idx child;   // in _nodes_
        Idx position;
      };

      /// a node, with the messages exchanged with its parents
      struct _Node_ {
        NodeId                    id;
        IntervalCPT< GUM_SCALAR > cpt;
        std::vector< Idx >        parents;   // in _nodes_, in the order of the CPT
        std::vector< _Link_ >     children;
        std::vector< _Message_ >  fromParents;
        std::vector< _Message_ >  toParents;
        _Message_                 pi;                  // from fromParents, valid if !piOutdated
        std::optional< Idx >      observed;            // the observed state
        bool                      piOutdated;          // a message of fromParents changed since pi
        std::vector< bool >       toParentsOutdated;   // an input of the message changed since it
      };

      /// the largest number of combinations of vertices enumerated for a message (see IntervalCPT)
      static constexpr Size _maxCombinations_ = Size(1) << 16;

      /// The chosen inference type. nodeToNeighbours by Default.
      InferenceType _inferenceType_;

      /// whether the messages are those of a finished inference
      bool _inferenceUpToDate_;

      /// the nodes of the credal net, in increasing order of their ids (which may be not
      /// contiguous): the links and the methods below designate a node by its index in this vector
      std::vector< _Node_ > _nodes_;

      /// the index in _nodes_ of each node of the credal net
      NodeProperty< Idx > _indexes_;

      /// the arcs of the credal net
      std::vector< _Link_ > _links_;

      /// a traversal of the graph: each node (but the first one of its component) is discovered by
      /// a link; true if this node is the child of the link
      std::vector< std::pair< _Link_, bool > > _traversal_;

      /// the sum of the changes of the bounds of the messages in the current iteration (the
      /// marginals may stay the same while messages change; the largest change may be the same
      /// twice, when a node sends its message to two children)
      GUM_SCALAR _change_ = 0;

      /// whether the graph of the credal net has no undirected cycle
      bool _isForest_;

      /// the nodes that will send messages at the next step (InferenceType::nodeToNeighbours)
      Set< Idx > _nextActiveNodes_;

      /// @throw OperationNotAllowed if credalNet is not separately specified
      static const CredalNet< GUM_SCALAR >&
          _checkSpecification_(const CredalNet< GUM_SCALAR >& credalNet);

      /// fills _nodes_, _indexes_, _links_, _traversal_ and _isForest_ from the credal net
      void _readNodes_();

      /// the initial messages: no information from the children, pi of the parents
      /// @throw OperationNotAllowed if an evidence is not a hard one
      void _initialize_();

      /// the message pi of a node (computed again only if a message of its parents changed)
      const _Message_& _pi_(Idx index);

      /// the likelihood of a node from its children, but the one of the link except (if any)
      /// @throw IncompatibleEvidence if it is null
      _Likelihood_ _likelihood_(Idx index, const _Link_* except) const;

      /// pi combined with this likelihood
      _Message_ _combine_(Idx index, const _Likelihood_& likelihood);

      /// sends the message of the parent of this link to its child
      void _sendToChild_(const _Link_& link);

      /// sends the message of the child of this link to its parent
      void _sendToParent_(const _Link_& link);

      /// whether the messages of a node never change: a single neighbour and no evidence
      bool _isSilent_(Idx index) const;

      /// iterations of InferenceType::nodeToNeighbours
      void _iterateByNodes_();

      /// iterations of InferenceType::ordered and InferenceType::randomOrder
      void _iterateByArcs_(bool shuffle);

      /// on a forest: sends each message once, after those on which it depends
      void _sendInOrder_();

      /// computes the bounds of the posteriors from the current messages
      /// @throw IncompatibleEvidence if an observed root cannot have its value
      void _updateMarginals_();

      /// changes a message and updates _change_
      /// @return whether the message is not the same as before
      bool _replace_(_Message_& message, _Message_ newMessage);
    };


#ifndef GUM_NO_EXTERN_TEMPLATE_CLASS
    GUM_IGNORE_ATTRIBUTES_BEGIN
    extern template class GUM_PUBLIC_CN CNLoopyPropagation< double >;
    GUM_IGNORE_ATTRIBUTES_END
#endif
  }   // namespace credal
}   // namespace gum

#include <agrum/CN/inference/CNLoopyPropagation_tpl.h>

#endif
