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
      BNdistance< GUM_SCALAR >(P, Q), ApproximationScheme() {
    GUM_CONSTRUCTOR(MCBNDistance);

    setFromConfiguration_("mcKL", true);
  }

  template < GUM_Numeric GUM_SCALAR >
  MCBNDistance< GUM_SCALAR >::MCBNDistance(const BNdistance< GUM_SCALAR >& kl) :
      BNdistance< GUM_SCALAR >(kl), ApproximationScheme() {
    GUM_CONSTRUCTOR(MCBNDistance);

    setFromConfiguration_("mcKL", true);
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
  void MCBNDistance< GUM_SCALAR >::onApproximationSchemeChanged_() {
    this->setOutdated_();
  }

  template < GUM_Numeric GUM_SCALAR >
  void MCBNDistance< GUM_SCALAR >::computeKL_() {
    auto       Iq        = q_.completeInstantiation();
    const auto topoOrder = p_.topologicalOrder();
    initApproximationScheme();

    // map between drawSample_() variables and q_ variables (using name of vars)
    HashTable< const DiscreteVariable*, const DiscreteVariable* > map;
    {
      auto Ip = p_.completeInstantiation();
      for (Idx ite = 0; ite < Ip.nbrDim(); ++ite) {
        map.insert(&Ip.variable(ite), &q_.variableFromName(Ip.variable(ite).name()));
      }
    }

    klPQ_ = klQP_ = hellinger_ = bhattacharya_ = jsd_ = (GUM_SCALAR)0.0;
    errorPQ_ = errorQP_ = 0;
    GUM_SCALAR delta, ratio, error;
    delta = ratio = error = (GUM_SCALAR)-1;
    GUM_SCALAR oldPQ      = 0.0;
    GUM_SCALAR pp, pq, pmid;
    GUM_SCALAR sumRatio = 0.0;     // sum of q/p over the samples: estimates Q(p > 0)
    bool       overlap  = false;   // true as soon as a sample contributes to klPQ_

    // the rate criterion is checked only after a sample which contributes to klPQ_ (if the user
    // enabled it)
    CriteriaSuspension_ rateCheck(*this);

    do {
      rateCheck.suspendMinEpsilonRate();
      bool               contributes = false;   // true if the sample changes klPQ_
      gum::Instantiation I           = drawSample_(topoOrder);
      updateApproximationScheme();

      Iq.setValsFrom(map, I);

      pp   = p_.jointProbability(I);
      pq   = q_.jointProbability(Iq);
      pmid = (pp + pq) / 2.0;

      if (pp != (GUM_SCALAR)0.0) {
        if (pq != (GUM_SCALAR)0.0) {
          bhattacharya_ += std::sqrt(pq / pp);
          contributes = true;
          rateCheck.restore();
          ratio = pq / pp;
          delta = (GUM_SCALAR)std::log2(ratio);
          klPQ_ += delta;

          // pmid!=0
          jsd_ -= std::log2(pp / pmid) + ratio * std::log2(pq / pmid);
          sumRatio += ratio;
        } else {
          // q=0: pmid=p/2, the term log2(p/pmid) is 1 and the term of q is 0
          jsd_ -= (GUM_SCALAR)1.0;
          errorPQ_++;
        }
      }

      if (pq != (GUM_SCALAR)0.0) {
        if (pp != (GUM_SCALAR)0.0) {
          // if we are here, it is certain that delta and ratio have been
          // computed further lines above.
          klQP_ += (GUM_SCALAR)(-delta * ratio);
        } else {
          errorQP_++;
        }
      }

      if (contributes) {
        overlap = true;
        // delta is used as a temporary variable
        delta = klPQ_ / nbrIterations();
        error = (GUM_SCALAR)std::abs(delta - oldPQ);
        oldPQ = delta;
      } else if (!overlap) {
        // no sample with q>0 yet: the mass of P on the support of Q is at most of the order of 1/n.
        // With disjoint supports, the epsilon criterion still stops the computation
        error = (GUM_SCALAR)1.0 / nbrIterations();
      }
    } while (continueApproximationScheme(error));

    // 0 - x instead of -x: no -0.0 for identical BNs
    klPQ_ = (GUM_SCALAR)0.0 - klPQ_ / (nbrIterations());
    klQP_ = (GUM_SCALAR)0.0 - klQP_ / (nbrIterations());
    jsd_  = (GUM_SCALAR)0.0 - (GUM_SCALAR)0.5 * jsd_ / (nbrIterations());
    // the configurations where p=0 are never drawn. If p has a null parameter, their part of the
    // divergence, Q(p=0)/2, is estimated with Q(p=0) = 1 - E_P[q/p]; otherwise Q(p=0) = 0 exactly
    if (this->pHasNullParameter_()) jsd_ += 0.5 * ((GUM_SCALAR)1.0 - sumRatio / nbrIterations());
    jsd_ = std::clamp(jsd_, (GUM_SCALAR)0.0, (GUM_SCALAR)1.0);   // the estimation may leave [0,1]
    // H^2 = sum (sqrt(p)-sqrt(q))^2 = 2 - 2 rho with rho = sum sqrt(p.q) = E_P[sqrt(q/p)]: unlike
    // the mean of (sqrt(p)-sqrt(q))^2/p, this estimate takes into account the mass of Q where p=0
    // (never drawn)
    const GUM_SCALAR rho = bhattacharya_ / nbrIterations();
    hellinger_           = std::sqrt(std::max((GUM_SCALAR)0.0, (GUM_SCALAR)2.0 - 2 * rho));
    bhattacharya_        = (GUM_SCALAR)0.0 - std::log(rho);
    // a sample with p>0 and q=0 proves that KL(P||Q) is infinite
    if (errorPQ_ > 0) klPQ_ = std::numeric_limits< GUM_SCALAR >::infinity();
  }
}   // namespace gum
