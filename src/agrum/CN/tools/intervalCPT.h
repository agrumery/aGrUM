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
 * @brief The credal sets of a node and its messages in the interval propagation.
 *
 * @author Pierre-Henri WUILLEMIN(_at_LIP6)
 */

#ifndef GUM_INTERVAL_CPT_H
#define GUM_INTERVAL_CPT_H

#include <vector>

#include <agrum/CN/tools/intervalMessage.h>

namespace gum {
  namespace credal {

    /**
     * @class IntervalCPT
     * @headerfile intervalCPT.h <agrum/CN/tools/intervalCPT.h>
     * @brief The credal sets of a node X given its parents, and the messages computed from them.
     * @ingroup cn_group
     * @tparam GUM_SCALAR A floating type ( float, double, long double ... ).
     *
     * Interval version of the messages of Pearl. If the messages given contain those of a Bayes
     * net whose conditional distributions are in the credal sets, so does the result.
     *
     * The bounds come from the enumeration of the combinations of the vertices of the messages.
     * With more than maxCombinations of them, the parents are eliminated one after the other by a
     * greedy algorithm: the bounds are wider, never narrower.
     */
    template < GUM_Numeric GUM_SCALAR >
    class IntervalCPT {
      public:
      using Rows     = std::vector< std::vector< std::vector< GUM_SCALAR > > >;
      using Messages = std::vector< const IntervalMessage< GUM_SCALAR >* >;

      /**
       * @brief Copies the credal sets of a node.
       * @param parentSizes the number of states of each parent
       * @param rows the vertices for each instantiation of the parents (the first one is the
       * fastest), as in CredalNet::srcCredalSets()
       * @throw SizeError if the number of rows or the size of a vertex is wrong
       */
      IntervalCPT(const std::vector< Size >& parentSizes, const Rows& rows);

      /// the number of states of X
      Size size() const;

      /// the number of parents of X
      Size nbrParents() const;

      /**
       * @brief The bounds of P(X | evidence above X).
       * @param messages the message of each parent, in their order
       * @param maxCombinations the largest number of combinations enumerated for a state
       */
      IntervalMessage< GUM_SCALAR > pi(const Messages& messages, Size maxCombinations) const;

      /**
       * @brief The bounds of the likelihood of the evidence below X and above its other parents,
       * for each state of a parent, normalized.
       * @param parent the position of this parent (its message is not read)
       * @param lowerLikelihood the lowest likelihood of each state of X, from its children
       * @param upperLikelihood the highest likelihood of each state of X, from its children
       * @param messages the message of each parent, in their order
       * @param maxCombinations the largest number of combinations enumerated
       * @throw IncompatibleEvidence if this likelihood is always null
       */
      IntervalMessage< GUM_SCALAR > lambda(Idx                              parent,
                                           const std::vector< GUM_SCALAR >& lowerLikelihood,
                                           const std::vector< GUM_SCALAR >& upperLikelihood,
                                           const Messages&                  messages,
                                           Size                             maxCombinations) const;

      private:
      Size                      _size_;
      std::vector< Size >       _parentSizes_;
      std::vector< GUM_SCALAR > _vertices_;   // all the vertices, row by row
      std::vector< Size >       _first_;      // the first vertex of each row, then their number
      std::vector< GUM_SCALAR > _rowMin_;     // [state][row]: lowest probability of the state
      std::vector< GUM_SCALAR > _rowMax_;     // [state][row]: highest probability of the state

      /// eliminates the first dimension of table: one result per vertex (the slowest dimension)
      static void _enumerate_(std::vector< GUM_SCALAR >&                      table,
                              const std::vector< std::vector< GUM_SCALAR > >& vertices);

      /// eliminates the first dimension of table: the extreme expectation over the message
      static void _greedy_(std::vector< GUM_SCALAR >&           table,
                           const IntervalMessage< GUM_SCALAR >& message,
                           bool                                 minimize);
    };

#ifndef GUM_NO_EXTERN_TEMPLATE_CLASS
    GUM_IGNORE_ATTRIBUTES_BEGIN
    extern template class GUM_PUBLIC_CN IntervalCPT< double >;
    GUM_IGNORE_ATTRIBUTES_END
#endif
  }   // namespace credal
}   // namespace gum

#include <agrum/CN/tools/intervalCPT_tpl.h>

#endif   // GUM_INTERVAL_CPT_H
