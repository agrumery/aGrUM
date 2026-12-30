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
 * @brief The algorithm GL2U for the inference in credal networks.
 *
 * @author Pierre-Henri WUILLEMIN(_at_LIP6)
 */

#ifndef GUM_CNGL2U_H
#define GUM_CNGL2U_H

#include <string_view>
#include <utility>
#include <vector>

#include <agrum/CN/inference/CNLoopyPropagation.h>
#include <agrum/CN/tools/binarizedNet.h>

namespace gum {
  namespace credal {

    /**
     * @class CNGL2U
     * @headerfile CNGL2U.h <agrum/CN/inference/CNGL2U.h>
     * @brief The algorithm GL2U (Antonucci, Sun, de Campos and Zaffalon, 2010): loopy propagation
     * on an exact binarization of the credal network.
     * @ingroup cn_group
     * @tparam GUM_SCALAR A floating type ( float, double, long double ... ).
     *
     * A control node per variable whose credal sets are not precise enumerates their vertices (see
     * controlledCN()); then each variable that is not binary is encoded by bits (see
     * binarizedCN()). This binary network represents the same distributions as the credal network,
     * but it has cycles: the bounds are approximate, neither inner nor outer, even on a polytree.
     *
     * The posteriors of the binary variables come from one propagation. Each state of another
     * variable needs its own propagation, on a network where the variable is encoded by one bit per
     * state, the queried one being the first.
     *
     * The parameters of the approximation scheme are those of each propagation; nbrIterations(),
     * history() and messageApproximationScheme() describe the longest one. Only hard evidence is
     * supported. If a propagation finds that the evidence is impossible, IncompatibleEvidence is
     * raised: with cycles, it may happen with a possible evidence.
     * @warning the size of the binary network is exponential in the number of parents, and in the
     * domain size of a queried variable.
     */
    template < GUM_Numeric GUM_SCALAR >
    class CNGL2U: public InferenceEngine< GUM_SCALAR > {
      public:
      /**
       * @param credalNet The credal network of the inference.
       * @throw OperationNotAllowed if credalNet is not separately specified.
       */
      explicit CNGL2U(const CredalNet< GUM_SCALAR >& credalNet);

      ~CNGL2U() override;

      /// Starts the inference.
      void makeInference() override;

      void insertEvidenceFile(std::string_view path) override;

      /// returns "CNGL2U", the name of this inference algorithm
      std::string engineName() const override;

      /// @name Introspection of the transformed networks
      /// @{
      /**
       * The credal network with its control nodes (a new one): X-c, child of the parents of X, has
       * one state per vertex of the credal sets of X and is the only parent of X. It has no control
       * node if all its credal sets are precise. The nodes of the variables keep their ids.
       */
      CredalNet< GUM_SCALAR > controlledCN() const;

      /**
       * The binary network of the propagation (a new one), whose variables are the bits (X-b0,
       * X-b1...) of the variables of controlledCN(), or its binary variables.
       */
      CredalNet< GUM_SCALAR > binarizedCN() const;

      /**
       * The lower and upper bounds of the posterior of a bit of a variable (over the variable of
       * the bit in binarizedCN()); posteriorBounds(id) for the bit 0 of a binary variable.
       * @throw NotFound if id is not a node of the credal network
       * @throw OutOfBounds if the variable has not this bit
       * @throw OperationNotAllowed if the results are not up to date (see makeInference)
       */
      std::pair< Tensor< GUM_SCALAR >, Tensor< GUM_SCALAR > > bitPosterior(NodeId id,
                                                                           Idx    bit) const;

      /// bitPosterior() of the variable named varName
      /// @throw NotFound if no variable is named varName
      std::pair< Tensor< GUM_SCALAR >, Tensor< GUM_SCALAR > > bitPosterior(std::string_view varName,
                                                                           Idx bit) const;
      /// @}

      protected:
      /// also transforms the credal net again
      void readCredalNet_() override;

      /// a parameter of the scheme changed: the next inference is a new computation
      void onApproximationSchemeChanged_() override;

      private:
      /// To easily access InferenceEngine< GUM_SCALAR > methods.
      using _infE_ = InferenceEngine< GUM_SCALAR >;

      using _Engine_ = CNLoopyPropagation< GUM_SCALAR >;

      CredalNet< GUM_SCALAR >    _controlled_;
      BinarizedNet< GUM_SCALAR > _bits_;        // of _controlled_
      CredalNet< GUM_SCALAR >    _binarized_;   // the network of _bits_

      /// the bounds of each bit of each variable, after an inference
      NodeProperty<
          std::vector< std::pair< std::vector< GUM_SCALAR >, std::vector< GUM_SCALAR > > > >
          _bitBounds_;

      /// the network of controlledCN()
      /// @throw OperationNotAllowed if credalNet is not separately specified
      static CredalNet< GUM_SCALAR > _addControls_(const CredalNet< GUM_SCALAR >& credalNet);

      /**
       * _controlled_, with the variable id encoded by one binary variable per state: X-s0, X-s1...
       * where X-sk is 1 if and only if X takes its k-th value.
       * @param first the state whose binary variable has no other one as a parent
       */
      CredalNet< GUM_SCALAR > _withOneBitPerState_(NodeId id, Idx first) const;

      /// makes the inference of an engine on a binarization of the controlled network
      /// @param queried the variable that is not encoded by the bits of its values (if any)
      /// the scheme of this engine keeps the state of the longest propagation
      void _propagate_(_Engine_&                         engine,
                       const BinarizedNet< GUM_SCALAR >& bits,
                       const CredalNet< GUM_SCALAR >&    net);

      /// how the longest propagation stopped
      ApproximationScheme::ApproximationSchemeSTATE _state_
          = ApproximationScheme::ApproximationSchemeSTATE::Undefined;
    };

#ifndef GUM_NO_EXTERN_TEMPLATE_CLASS
    GUM_IGNORE_ATTRIBUTES_BEGIN
    extern template class GUM_PUBLIC_CN CNGL2U< double >;
    GUM_IGNORE_ATTRIBUTES_END
#endif
  }   // namespace credal
}   // namespace gum

#include <agrum/CN/inference/CNGL2U_tpl.h>

#endif   // GUM_CNGL2U_H
