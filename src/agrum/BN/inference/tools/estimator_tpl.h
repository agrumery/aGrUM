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
 * @brief Implementation of Estimator for approximate inference in bayesian
 * networks
 *
 * @author Paul ALAM & Pierre-Henri WUILLEMIN(_at_LIP6)
 */

#include <cmath>
#include <limits>

#include <agrum/BN/inference/tools/estimator.h>   // to ease IDE parser

namespace gum {

  template < GUM_Numeric GUM_SCALAR >
  Estimator< GUM_SCALAR >::Estimator() {
    GUM_CONSTRUCTOR(Estimator);
    wtotal_   = (GUM_SCALAR)0.;
    w2total_  = (GUM_SCALAR)0.;
    ntotal_   = (Size)0;
    nvirtual_ = (GUM_SCALAR)0.;
    bn_       = nullptr;
  }

  template < GUM_Numeric GUM_SCALAR >
  Estimator< GUM_SCALAR >::Estimator(const IBayesNet< GUM_SCALAR >* bn) : Estimator() {
    bn_ = bn;

    for (gum::NodeGraphPartIterator iter = bn->nodes().begin(); iter != bn->nodes().end(); ++iter)
      estimator_.insert(bn->variable(*iter).name(),
                        std::vector< GUM_SCALAR >(bn->variable(*iter).domainSize(), 0.0));
    // already counted by the delegated constructor
  }

  template < GUM_Numeric GUM_SCALAR >
  Estimator< GUM_SCALAR >::~Estimator() {
    GUM_DESTRUCTOR(Estimator);
    // remove all the posteriors computed
    clear();
  }

  /* adds all tensor target variables from a given BN to the Estimator */

  template < GUM_Numeric GUM_SCALAR >
  void Estimator< GUM_SCALAR >::setFromBN(const IBayesNet< GUM_SCALAR >* bn,
                                          const NodeSet&                 hardEvidence) {
    prior_.clear();
    nvirtual_ = (GUM_SCALAR)0;
    for (gum::NodeGraphPartIterator iter = bn->nodes().begin(); iter != bn->nodes().end(); ++iter) {
      auto v = bn->variable(*iter).name();

      if (!hardEvidence.contains(*iter)) {
        if (estimator_.exists(v))
          estimator_[v]
              = std::vector< GUM_SCALAR >(bn->variable(*iter).domainSize(), (GUM_SCALAR)0.0);
        else
          estimator_.insert(
              v,
              std::vector< GUM_SCALAR >(bn->variable(*iter).domainSize(), (GUM_SCALAR)0.0));
      }
    }
  }

  // the posteriors obtained by LoopyBeliefPropagation are used as a prior worth virtualLBPSize
  // samples (see EV)
  template < GUM_Numeric GUM_SCALAR >
  void Estimator< GUM_SCALAR >::setFromLBP(LoopyBeliefPropagation< GUM_SCALAR >* lbp,
                                           const NodeSet&                        hardEvidence,
                                           GUM_SCALAR                            virtualLBPSize) {
    for (const auto& node: lbp->BN().nodes()) {
      if (!hardEvidence.contains(node)) {
        std::vector< GUM_SCALAR > v;
        auto                      p = lbp->posterior(node);
        gum::Instantiation        inst(p);

        for (inst.setFirst(); !inst.end(); ++inst) {
          v.push_back(p[inst]);
        }

        const auto& name = lbp->BN().variable(node).name();
        estimator_.insert(name, std::vector< GUM_SCALAR >(v.size(), (GUM_SCALAR)0.0));
        prior_.insert(name, std::move(v));
      }
    }
    ntotal_   = (Size)0;
    nvirtual_ = virtualLBPSize;
    wtotal_   = (GUM_SCALAR)0.;
    w2total_  = (GUM_SCALAR)0.;
  }

  template < GUM_Numeric GUM_SCALAR >
  bool Estimator< GUM_SCALAR >::isPriorOutweighed() const {
    return (GUM_SCALAR)ntotal_ >= nvirtual_;
  }

  /*update the Estimator given an instantiation I with weight bias w*/

  template < GUM_Numeric GUM_SCALAR >
  void Estimator< GUM_SCALAR >::update(Instantiation I, GUM_SCALAR w) {
    wtotal_ += w;
    w2total_ += w * w;
    ntotal_ += (Size)1;

    for (Idx i = 0; i < I.nbrDim(); i++) {
      if (estimator_.exists(I.variable(i).name())) estimator_[I.variable(i).name()][I.val(i)] += w;
    }
  }

  /* returns the approximation CPT of a variable */

  template < GUM_Numeric GUM_SCALAR >
  const Tensor< GUM_SCALAR >& Estimator< GUM_SCALAR >::posterior(const DiscreteVariable& var) {
    Tensor< GUM_SCALAR >* p = nullptr;

    if (!estimator_.exists(var.name())) GUM_ERROR(NotFound, "Target variable not found")

    // check if we have already computed the posterior
    if (_target_posteriors_.exists(var.name())) {
      p = _target_posteriors_[var.name()];
    } else {
      p = new Tensor< GUM_SCALAR >();
      *p << var;
      _target_posteriors_.insert(var.name(), p);
    }

    if (nvirtual_ > (GUM_SCALAR)0 && prior_.exists(var.name())) {
      std::vector< GUM_SCALAR > v(var.domainSize());
      for (Idx i = 0; i < v.size(); ++i)
        v[i] = EV(var.name(), i);
      p->fillWith(v);
    } else {
      p->fillWith(estimator_[var.name()]);
    }
    p->normalize();
    return *p;
  }

  /* expected value considering a Bernouilli variable with parameter val */

  template < GUM_Numeric GUM_SCALAR >
  GUM_SCALAR Estimator< GUM_SCALAR >::EV(std::string_view name, Idx val) {
    if (nvirtual_ > (GUM_SCALAR)0) {
      if (const auto prior = prior_.tryGet(name)) {
        // The prior is worth nvirtual_ samples of the mean weight of the generated samples: the
        // weights of the generated samples (e.g. likelihood or importance weights) may be far from
        // 1, the prior must be expressed in the same unit to be balanced against them.
        const auto n = (GUM_SCALAR)ntotal_;
        const auto sampled
            = (wtotal_ > (GUM_SCALAR)0) ? estimator_[name][val] / wtotal_ : (GUM_SCALAR)0;
        return (nvirtual_ * (*prior)[val] + n * sampled) / (nvirtual_ + n);
      }
    }
    return estimator_[name][val] / wtotal_;
  }

  /* variance considering a Bernouilli variable with parameter val */

  template < GUM_Numeric GUM_SCALAR >
  GUM_SCALAR Estimator< GUM_SCALAR >::variance(std::string_view name, Idx val) {
    GUM_SCALAR p = EV(name, val);
    return p * (1 - p);
  }

  /* returns maximum length of the Wilson score intervals for each variable, each
   * parameter */

  template < GUM_Numeric GUM_SCALAR >
  GUM_SCALAR Estimator< GUM_SCALAR >::confidence() {
    // the virtual samples of the prior (if any) count in the size of the sample, the generated ones
    // for their effective size (Kish) (sum w)^2 / sum w^2: n with equal weights, less with a few
    // large weights (with n, a weighted sample looked converged long before it was)
    const double effective
        = (w2total_ > (GUM_SCALAR)0) ? double(wtotal_) * double(wtotal_) / double(w2total_) : 0.;
    const double n = double(nvirtual_) + effective;
    if (n <= 0) return std::numeric_limits< GUM_SCALAR >::max();

    // Wilson score interval at 95%: unlike the Wald interval (z.sqrt(p(1-p)/n)), its length
    // never vanishes, even when all the samples agree (p=0 or p=1), which happens with few samples
    constexpr double z     = 1.96;
    constexpr double z2    = z * z;
    const double     scale = 2 * z / (1 + z2 / n);
    const double     shift = z2 / (4 * n * n);

    double ic_max = 0;
    for (auto iter = estimator_.begin(); iter != estimator_.end(); ++iter) {
      for (Idx i = 0; i < iter.val().size(); i++) {
        const double ic = scale * std::sqrt(double(variance(iter.key(), i)) / n + shift);
        if (ic > ic_max) ic_max = ic;
      }
    }

    return GUM_SCALAR(ic_max);
  }

  template < GUM_Numeric GUM_SCALAR >
  void Estimator< GUM_SCALAR >::clear() {
    estimator_.clear();
    prior_.clear();
    wtotal_   = (GUM_SCALAR)0;
    w2total_  = (GUM_SCALAR)0;
    ntotal_   = Size(0);
    nvirtual_ = (GUM_SCALAR)0;
    for (const auto& pot: _target_posteriors_)
      delete pot.second;
    _target_posteriors_.clear();
  }
}   // namespace gum
