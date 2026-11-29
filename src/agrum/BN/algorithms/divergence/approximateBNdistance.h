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
 * @brief Base class of the distances between BNs estimated by sampling P
 *
 * @author Pierre-Henri WUILLEMIN(_at_LIP6)
 */

#ifndef GUM_APPROXIMATE_BN_DISTANCE_H
#define GUM_APPROXIMATE_BN_DISTANCE_H

#include <agrum/base/core/approximations/approximationScheme.h>
#include <agrum/BN/algorithms/divergence/BNdistance.h>

namespace gum {

  /**
   * @class ApproximateBNdistance
   * @headerfile approximateBNdistance.h <agrum/BN/algorithms/divergence/approximateBNdistance.h>
   * @brief Distances between 2 BNs estimated from samples drawn from P
   *
   * computeKL_() draws samples of P until the approximation scheme stops and estimates from them
   * KL(P||Q), KL(Q||P), the Hellinger and Bhattacharyya distances and the Jensen-Shannon
   * divergence. A derived class only defines how the samples are drawn (initSampling_() and
   * nextSample_()).
   *
   * As long as no sample has Q>0, the error is 1/nbrIterations(). bhattacharya() is +infinity if
   * and only if no sample has P>0 and Q>0.
   */
  template < GUM_Numeric GUM_SCALAR >
  class ApproximateBNdistance: public BNdistance< GUM_SCALAR >, public ApproximationScheme {
    public:
    /// destructor
    ~ApproximateBNdistance() override;

    protected:
    /** constructor must give 2 BNs
     * @throw gum::OperationNotAllowed if the 2 BNs have not the same domainSize or compatible
     * node sets.
     */
    ApproximateBNdistance(const IBayesNet< GUM_SCALAR >& P, const IBayesNet< GUM_SCALAR >& Q);

    /// copy constructor
    explicit ApproximateBNdistance(const BNdistance< GUM_SCALAR >& kl);

    /** @brief prepares the sampling
     * @param I filled with a first instantiation of the variables of p_, not counted as a sample
     * by the approximation scheme
     */
    virtual void initSampling_(Instantiation& I) = 0;

    /// replaces I by the next sample of the variables of p_
    virtual void nextSample_(Instantiation& I) = 0;

    void computeKL_() final;

    /// a parameter of the scheme changed: the results are outdated
    void onApproximationSchemeChanged_() final;

    using BNdistance< GUM_SCALAR >::p_;
    using BNdistance< GUM_SCALAR >::q_;
    using BNdistance< GUM_SCALAR >::hellinger_;
    using BNdistance< GUM_SCALAR >::bhattacharya_;
    using BNdistance< GUM_SCALAR >::jsd_;

    using BNdistance< GUM_SCALAR >::klPQ_;
    using BNdistance< GUM_SCALAR >::klQP_;

    using BNdistance< GUM_SCALAR >::errorPQ_;
    using BNdistance< GUM_SCALAR >::errorQP_;
  };


#ifndef GUM_NO_EXTERN_TEMPLATE_CLASS
  GUM_IGNORE_ATTRIBUTES_BEGIN
  extern template class GUM_PUBLIC_BN ApproximateBNdistance< double >;
  GUM_IGNORE_ATTRIBUTES_END
#endif

}   // namespace gum

#include <agrum/BN/algorithms/divergence/approximateBNdistance_tpl.h>

#endif   // GUM_APPROXIMATE_BN_DISTANCE_H
