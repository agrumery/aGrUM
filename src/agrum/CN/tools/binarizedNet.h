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
 * @brief The binarization of a credal network, used by CNGL2U.
 *
 * @author Matthieu HOURBRACQ and Pierre-Henri WUILLEMIN(_at_LIP6)
 */

#ifndef GUM_BINARIZED_NET_H
#define GUM_BINARIZED_NET_H

#include <vector>

#include <agrum/CN/credalNet.h>

namespace gum {
  namespace credal {

    /**
     * @class BinarizedNet
     * @headerfile binarizedNet.h <agrum/CN/tools/binarizedNet.h>
     * @brief The approximate binarization of a separately specified credal network.
     * @ingroup cn_group
     * @tparam GUM_SCALAR A floating type ( float, double, long double ... ).
     *
     * A variable with K > 2 values is replaced by ceil(log2(K)) bits (named X-b0, X-b1...): the
     * bits of a variable are children of all the bits of its parents, and the bit k is a child of
     * the bits 0..k-1 of its variable. Each bit has two vertices, the lowest and the highest
     * probability of its value 1 over the vertices of the credal set of its variable (an
     * enlargement of the credal sets). An indicator node X-vk per value k of a binarized variable,
     * child of all its bits, is 1 if and only if the bits encode k. A binary variable is kept as
     * one bit, of the same name.
     *
     * Given lower bits impossible with a vertex, this vertex does not count in the bounds of the
     * bit; given lower bits impossible with all of them, the bit is uniform.
     *
     * This binarization is used by CNGL2U, on a network whose credal sets are not enlarged by it.
     */
    template < GUM_Numeric GUM_SCALAR >
    class BinarizedNet {
      public:
      using CredalSets = NodeProperty< std::vector< std::vector< std::vector< GUM_SCALAR > > > >;

      /**
       * @brief Binarizes credalNet (its credal sets are checked by checkCredalSets()).
       * @param credalNet the credal network to binarize
       * @param withIndicators whether the indicator nodes are added
       * @warning the binarized net is a copy: a later change of credalNet is not seen.
       */
      explicit BinarizedNet(const CredalNet< GUM_SCALAR >& credalNet, bool withIndicators = true);

      /// a credal network with the nodes of bn() and their credal sets
      CredalNet< GUM_SCALAR > toCredalNet() const;

      /// the binarized Bayes net (bits and indicators; its CPTs are not used)
      const BayesNet< GUM_SCALAR >& bn() const;

      /// the credal sets of the nodes of bn() (two vertices for a bit, one for an indicator)
      const CredalSets& credalSets() const;

      /**
       * @brief The nodes of bn() encoding the variable id of the credal network (its single
       * node for a binary variable).
       * @throw NotFound if id is not a node of the credal network
       */
      const std::vector< NodeId >& bits(NodeId id) const;

      /**
       * @brief The indicator nodes of the variable id (the k-th one is 1 if and only if the
       * variable takes its k-th value), none for a binary variable or without indicators.
       * @throw NotFound if id is not a node of the credal network
       */
      const std::vector< NodeId >& indicators(NodeId id) const;

      /// whether node (of bn()) is an indicator node
      bool isIndicator(NodeId node) const;

      private:
      BayesNet< GUM_SCALAR >                _bn_;
      CredalSets                            _credalSets_;
      NodeProperty< std::vector< NodeId > > _var_bits_;
      NodeProperty< std::vector< NodeId > > _var_indicators_;
      NodeSet                               _isIndicator_;
    };

#ifndef GUM_NO_EXTERN_TEMPLATE_CLASS
    GUM_IGNORE_ATTRIBUTES_BEGIN
    extern template class GUM_PUBLIC_CN BinarizedNet< double >;
    GUM_IGNORE_ATTRIBUTES_END
#endif
  }   // namespace credal
}   // namespace gum

#include <agrum/CN/tools/binarizedNet_tpl.h>

#endif   // GUM_BINARIZED_NET_H
