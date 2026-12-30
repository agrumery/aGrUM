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
 * @brief Implementation of Gibbs Sampling for inference in Bayesian networks.
 *
 * @author Paul ALAM & Pierre-Henri WUILLEMIN(_at_LIP6)
 */

#include <agrum/base/core/configuration/configuration.h>
#include <agrum/BN/inference/GibbsSampling.h>

namespace gum {

  ///  default constructor
  template < GUM_Numeric GUM_SCALAR >
  GibbsSampling< GUM_SCALAR >::GibbsSampling(const IBayesNet< GUM_SCALAR >* bn) :
      SamplingInference< GUM_SCALAR >(bn),
      GibbsOperator< GUM_SCALAR >(*bn, &this->hardEvidence(), "gibbs") {
    GUM_CONSTRUCTOR(GibbsSampling);

    // the section gibbs only has epsilon, minEpsilonRate and burnIn (the other parameters are those
    // of the section sampling, read by SamplingInference), so setFromConfiguration_ is not used
    const auto& conf = Configuration::instance();
    this->setEpsilon(conf.typed< double >("gibbs", "epsilon"));
    this->setMinEpsilonRate(conf.typed< double >("gibbs", "minEpsilonRate"));
    this->setBurnIn(this->sizeFromConfiguration_("gibbs", "burnIn"));
  }

  /// destructor
  template < GUM_Numeric GUM_SCALAR >
  std::string GibbsSampling< GUM_SCALAR >::engineName() const {
    return "GibbsSampling";
  }

  template < GUM_Numeric GUM_SCALAR >
  GibbsSampling< GUM_SCALAR >::~GibbsSampling() {
    GUM_DESTRUCTOR(GibbsSampling);
  }

  template < GUM_Numeric GUM_SCALAR >
  Instantiation GibbsSampling< GUM_SCALAR >::monteCarloSample_() {
    // the pruning of SamplingInference (same BN, same hard evidence) is reused; without evidence,
    // it was not done
    return GibbsOperator< GUM_SCALAR >::monteCarloSample(
        this->hardEvidence().empty() ? nullptr : &this->prunedDomains_);
  }

  template < GUM_Numeric GUM_SCALAR >
  Instantiation GibbsSampling< GUM_SCALAR >::burnIn_() {
    // we initialize the nodes with hard evidence
    // hypothesis : burnIn_ is called at the beginning of makeInference
    this->updateSamplingNodes_();

    // the chain always starts from a sample, followed by exactly burnIn() transitions
    GUM_SCALAR         w  = 1.0f;
    gum::Instantiation Ip = monteCarloSample_();
    for (Size i = 0; i < this->burnIn(); i++)
      Ip = this->draw_(&w, Ip);

    return Ip;
  }

  /// draws next sample for gibbs sampling

  template < GUM_Numeric GUM_SCALAR >
  Instantiation GibbsSampling< GUM_SCALAR >::draw_(GUM_SCALAR* w, Instantiation prev) {
    *w = 1.0;
    return GibbsOperator< GUM_SCALAR >::nextSample(prev);
  }

  template < GUM_Numeric GUM_SCALAR >
  void GibbsSampling< GUM_SCALAR >::setBurnIn(Size b) {
    this->burn_in_ = b;
    this->onApproximationSchemeChanged_();
  }

  template < GUM_Numeric GUM_SCALAR >
  Size GibbsSampling< GUM_SCALAR >::burnIn() const {
    return this->burn_in_;
  }

}   // namespace gum
