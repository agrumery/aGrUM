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
 * @brief Implements approximate inference algorithms from Loopy Belief
 * Propagation.
 *
 * @author Paul ALAM & Pierre-Henri WUILLEMIN(_at_LIP6)
 *
 */


#include <cmath>

#include <agrum/base/core/configuration/configuration.h>
#include <agrum/BN/inference/loopySamplingInference.h>

namespace gum {


  template < GUM_Numeric GUM_SCALAR, template < typename > class APPROX >
  LoopySamplingInference< GUM_SCALAR, APPROX >::LoopySamplingInference(
      const IBayesNet< GUM_SCALAR >* BN) :
      APPROX< GUM_SCALAR >(BN),
      // an int of the configuration, which is positive according to the domain of its key
      virtualLBPSize_(static_cast< GUM_SCALAR >(
          Configuration::instance().typed< std::int64_t >("loopySampling", "virtualLBPSize"))) {
    GUM_CONSTRUCTOR(LoopySamplingInference);
  }

  template < GUM_Numeric GUM_SCALAR, template < typename > class APPROX >
  std::string LoopySamplingInference< GUM_SCALAR, APPROX >::engineName() const {
    return "Loopy" + APPROX< GUM_SCALAR >::engineName();
  }

  template < GUM_Numeric GUM_SCALAR, template < typename > class APPROX >
  LoopySamplingInference< GUM_SCALAR, APPROX >::~LoopySamplingInference() {
    GUM_DESTRUCTOR(LoopySamplingInference);
  }

  template < GUM_Numeric GUM_SCALAR, template < typename > class APPROX >
  void LoopySamplingInference< GUM_SCALAR, APPROX >::makeInference_() {
    LoopyBeliefPropagation< GUM_SCALAR > lbp(&this->BN());
    for (const auto& x: this->hardEvidence()) {
      lbp.addEvidence(x.first, x.second);
    }
    lbp.makeInference();

    if (!this->isSetEstimator) { this->setEstimatorFromLBP_(&lbp, virtualLBPSize_); }

    this->loopApproxInference_();
  }

  template < GUM_Numeric GUM_SCALAR, template < typename > class APPROX >
  GUM_SCALAR LoopySamplingInference< GUM_SCALAR, APPROX >::virtualLBPSize() const {
    return virtualLBPSize_;
  }

  template < GUM_Numeric GUM_SCALAR, template < typename > class APPROX >
  void LoopySamplingInference< GUM_SCALAR, APPROX >::setVirtualLBPSize(GUM_SCALAR vlbpsize) {
    if (!std::isfinite(vlbpsize) || vlbpsize <= 0) {   // NaN and infinities refused too
      GUM_ERROR(OutOfBounds,
                "the size of the virtual LBP sample should be finite and > 0, not " << vlbpsize)
    }
    virtualLBPSize_ = vlbpsize;
    this->onApproximationSchemeChanged_();
  }

}   // namespace gum
