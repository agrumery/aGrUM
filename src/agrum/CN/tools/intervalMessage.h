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
 * @brief The messages of the interval propagation in credal networks (one interval per state).
 *
 * @author Pierre-Henri WUILLEMIN(_at_LIP6)
 */

#ifndef GUM_INTERVAL_MESSAGE_H
#define GUM_INTERVAL_MESSAGE_H

#include <vector>

#include <agrum/agrum.h>

namespace gum {
  namespace credal {

    /**
     * @class IntervalMessage
     * @headerfile intervalMessage.h <agrum/CN/tools/intervalMessage.h>
     * @brief A set of distributions over the states of a variable, given by one interval per state.
     * @ingroup cn_group
     * @tparam GUM_SCALAR A floating type ( float, double, long double ... ).
     *
     * The set contains the distributions p such that lower()[i] <= p[i] <= upper()[i]. The bounds
     * are tight: each of them is reached by a distribution of the set (up to rounding errors).
     */
    template < GUM_Numeric GUM_SCALAR >
    class IntervalMessage {
      public:
      /// the uniform distribution over size states
      explicit IntervalMessage(Size size);

      /**
       * @brief The distributions within the bounds, which are clipped to [0,1] and tightened (two
       * bounds crossed by rounding errors are swapped).
       * @throw SizeError if the bounds do not have the same size
       */
      IntervalMessage(std::vector< GUM_SCALAR > lower, std::vector< GUM_SCALAR > upper);

      /// whether the two messages have exactly the same bounds
      bool operator==(const IntervalMessage& other) const = default;

      /// the number of states
      Size size() const;

      /// the lowest probability of each state
      const std::vector< GUM_SCALAR >& lower() const;

      /// the highest probability of each state
      const std::vector< GUM_SCALAR >& upper() const;

      /// @return the minimum over the set of the expectation of values (one value per state, from
      /// the address values), by a greedy algorithm in O(n log n)
      GUM_SCALAR minExpectation(const GUM_SCALAR* values) const;

      /// @return the maximum over the set of the expectation of values (see minExpectation())
      GUM_SCALAR maxExpectation(const GUM_SCALAR* values) const;

      /// @return an upper bound of the number of vertices (n.2^(n-1), n: number of states whose
      /// bounds are not equal), as a floating number: it may be very large
      double maxNbrVertices() const;

      /// @return the vertices of the set: at most one state is strictly between its bounds
      std::vector< std::vector< GUM_SCALAR > > vertices() const;

      /**
       * @brief The bounds of the distributions proportional to p * l, for p in the set and
       * lowerLikelihood <= l <= upperLikelihood (state by state, any non-negative values).
       * @throw SizeError if the likelihoods do not have the size of the message
       * @throw IncompatibleEvidence if p * l is always null
       */
      IntervalMessage combine(const std::vector< GUM_SCALAR >& lowerLikelihood,
                              const std::vector< GUM_SCALAR >& upperLikelihood) const;

      private:
      std::vector< GUM_SCALAR > _lower_;
      std::vector< GUM_SCALAR > _upper_;

      /// narrower intervals are rounding errors: the state is precise when counting the vertices
      static constexpr GUM_SCALAR _precision_ = GUM_SCALAR(1e-12);

      /// the states whose bounds are not equal (up to _precision_)
      std::vector< Idx > _imprecise_() const;

      /// clip the bounds to [0,1], then make them reachable by distributions (sum equal to 1)
      void _tighten_();

      /// the states sorted by increasing (or decreasing) values
      static std::vector< Idx > _order_(const GUM_SCALAR* values, Size size, bool increasing);

      /// sum of p[i] * values[i], the states being filled up to their upper bounds in this order
      GUM_SCALAR _fill_(const GUM_SCALAR* values, const std::vector< Idx >& order) const;
    };

#ifndef GUM_NO_EXTERN_TEMPLATE_CLASS
    GUM_IGNORE_ATTRIBUTES_BEGIN
    extern template class GUM_PUBLIC_CN IntervalMessage< double >;
    GUM_IGNORE_ATTRIBUTES_END
#endif
  }   // namespace credal
}   // namespace gum

#include <agrum/CN/tools/intervalMessage_tpl.h>

#endif   // GUM_INTERVAL_MESSAGE_H
