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
 * @brief KL divergence between BNs -- implementation using Gibbs sampling
 *
 * @author Paul ALAM & Pierre-Henri WUILLEMIN(_at_LIP6)
 */

#include <algorithm>
#include <limits>

#include <agrum/base/core/approximations/approximationScheme.h>
#include <agrum/base/core/hashTable.h>
#include <agrum/BN/algorithms/divergence/GibbsBNdistance.h>
#include <agrum/BN/IBayesNet.h>
#include <agrum/BN/inference/tools/gibbsOperator.h>

#include <agrum/base/core/math/math_utils.h>

namespace gum {


  template < GUM_Numeric GUM_SCALAR >
  GibbsBNdistance< GUM_SCALAR >::GibbsBNdistance(const IBayesNet< GUM_SCALAR >& P,
                                                 const IBayesNet< GUM_SCALAR >& Q) :
      ApproximateBNdistance< GUM_SCALAR >(P, Q),
      GibbsOperator< GUM_SCALAR >(P, nullptr, "gibbsKL") {
    GUM_CONSTRUCTOR(GibbsBNdistance);

    this->setFromConfiguration_("gibbsKL", true);
    setBurnIn(this->sizeFromConfiguration_("gibbsKL", "burnIn"));
  }

  template < GUM_Numeric GUM_SCALAR >
  GibbsBNdistance< GUM_SCALAR >::GibbsBNdistance(const BNdistance< GUM_SCALAR >& kl) :
      ApproximateBNdistance< GUM_SCALAR >(kl),
      GibbsOperator< GUM_SCALAR >(kl.p(), nullptr, "gibbsKL") {
    GUM_CONSTRUCTOR(GibbsBNdistance);

    this->setFromConfiguration_("gibbsKL", true);
    setBurnIn(this->sizeFromConfiguration_("gibbsKL", "burnIn"));
  }

  template < GUM_Numeric GUM_SCALAR >
  GibbsBNdistance< GUM_SCALAR >::~GibbsBNdistance() {
    GUM_DESTRUCTOR(GibbsBNdistance);
  }

  template < GUM_Numeric GUM_SCALAR >
  void GibbsBNdistance< GUM_SCALAR >::initSampling_(Instantiation& I) {
    I = this->monteCarloSample();

    // BURN IN: no stopping criterion is checked, the iterations and the time are counted afterwards
    this->updateSamplingNodes_();
    for (Idx i = 0; i < burnIn(); i++)
      I = this->nextSample(I);
  }

  template < GUM_Numeric GUM_SCALAR >
  void GibbsBNdistance< GUM_SCALAR >::nextSample_(Instantiation& I) {
    I = this->nextSample(I);
  }

  template < GUM_Numeric GUM_SCALAR >
  void GibbsBNdistance< GUM_SCALAR >::setBurnIn(Size b) {
    this->burn_in_ = b;
    this->onApproximationSchemeChanged_();
  }

  template < GUM_Numeric GUM_SCALAR >
  Size GibbsBNdistance< GUM_SCALAR >::burnIn() const {
    return this->burn_in_;
  }
}   // namespace gum
