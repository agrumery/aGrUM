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

#pragma once


/**
 * @file
 * @brief KL divergence between BNs -- implementation using independent Monte
 * Carlo sampling
 *
 * @author Pierre-Henri WUILLEMIN(_at_LIP6)
 */

#include <algorithm>
#include <limits>

#include <agrum/base/core/approximations/approximationScheme.h>
#include <agrum/base/core/hashTable.h>
#include <agrum/BN/algorithms/divergence/MCBNDistance.h>
#include <agrum/BN/IBayesNet.h>

#include <agrum/base/core/math/math_utils.h>

namespace gum {

  template < GUM_Numeric GUM_SCALAR >
  MCBNDistance< GUM_SCALAR >::MCBNDistance(const IBayesNet< GUM_SCALAR >& P,
                                           const IBayesNet< GUM_SCALAR >& Q) :
      ApproximateBNdistance< GUM_SCALAR >(P, Q) {
    GUM_CONSTRUCTOR(MCBNDistance);

    this->setFromConfiguration_("mcKL", true);
  }

  template < GUM_Numeric GUM_SCALAR >
  MCBNDistance< GUM_SCALAR >::MCBNDistance(const BNdistance< GUM_SCALAR >& kl) :
      ApproximateBNdistance< GUM_SCALAR >(kl) {
    GUM_CONSTRUCTOR(MCBNDistance);

    this->setFromConfiguration_("mcKL", true);
  }

  template < GUM_Numeric GUM_SCALAR >
  MCBNDistance< GUM_SCALAR >::~MCBNDistance() {
    GUM_DESTRUCTOR(MCBNDistance);
  }

  template < GUM_Numeric GUM_SCALAR >
  Instantiation MCBNDistance< GUM_SCALAR >::drawSample_(const Sequence< NodeId >& topoOrder) const {
    gum::Instantiation I;

    for (const auto nod: topoOrder) {
      I.add(p_.variable(nod));
      gum::Instantiation Itop(I);
      Itop.erase(p_.variable(nod));
      I.chgVal(p_.variable(nod), p_.cpt(nod).extract(Itop).draw());
    }
    return I;
  }

  template < GUM_Numeric GUM_SCALAR >
  void MCBNDistance< GUM_SCALAR >::initSampling_(Instantiation& /*I*/) {
    _topoOrder_ = p_.topologicalOrder();
  }

  template < GUM_Numeric GUM_SCALAR >
  void MCBNDistance< GUM_SCALAR >::nextSample_(Instantiation& I) {
    I = drawSample_(_topoOrder_);
  }
}   // namespace gum
