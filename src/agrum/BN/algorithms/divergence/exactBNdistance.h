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
 * @brief algorithm for exact computation KL divergence between BNs
 *
 * @author Pierre-Henri WUILLEMIN(_at_LIP6)
 *
 */
#ifndef GUM_BRUTE_FORCE_KL_H
#define GUM_BRUTE_FORCE_KL_H

#include <agrum/BN/algorithms/divergence/BNdistance.h>

namespace gum {

  /**
   * ExactBNdistance computes exactly the KL divergence betweens 2 BNs.
   *
   * ExactBNdistance should be used only if difficulty() gives an estimation (
   *KL_CORRECT
   *) of the needed time.
   * KL.compute() computes KL(P||Q) using klPQ() and KL(Q||P) using klQP(). The
   *computations are made once for all the distances, and again only when they are outdated
   *(@see compute()).
   * ExactBNdistance allows as well to compute in the same time the Hellinger
   *distance
   *(\f$
   *\sqrt{\sum_i (\sqrt{p_i}-\sqrt{q_i})^2}\f$) (Hellinger, 1909; Kokolakis and Nanopoulos, 2001),
   * the Bhattacharyya distance and the Jensen-Shannon divergence.
   *
   * The quantities are computed in forms which are exactly 0 for identical BNs:
   *  - Bhattacharyya: \f$ B = -\ln(1 - H^2/2) \f$ with \f$ H^2 = \sum_i (\sqrt{p_i}-\sqrt{q_i})^2
   * \f$ if \f$ H^2 < 1 \f$, and \f$ B = -\ln \rho \f$ with \f$ \rho = \sum_i \sqrt{p_i q_i} \f$
   * otherwise (the two forms are equal, since \f$ \rho = 1 - H^2/2 \f$ for normalized BNs; the
   * first one is precise for close BNs, the second one for far BNs);
   *  - Jensen-Shannon: \f$ \frac{1}{2} \sum_i (a_i + b_i) \f$ with \f$ m_i = (p_i + q_i)/2 \f$,
   * \f$ a_i = p_i (\log_2 p_i - \log_2 m_i) \f$ and \f$ b_i = q_i (\log_2 q_i - \log_2 m_i) \f$
   * (a null probability gives a null term);
   *  - Kullback-Leibler: \f$ \sum_i p_i (\log_2 p_i - \log_2 q_i) \f$ (and symmetrically).
   *
   * A negative rounding residue is replaced by 0.
   *
   * KL and JSD use base-2 logarithms: KL(P||Q) is the sum of P*log2(P/Q). This term
   * is not computable when Q=0 and P!=0: KL keeps working but counts these
   * errors (errorPQ() and errorQP()).
   *
   * @warning This ExactBNdistance should be use only if
   *difficulty()==complexity::CORRECT or at most complexity::DIFFICULT ...
   * snippets :
   * @code
   * gum::KL base_kl(net1,net2);
   * if (base_kl.difficulty()!=KL::HEAVY) {
   *  gum::ExactBNdistance kl(base_kl);
   *  std::cout<<"KL net1||net2 :"<<kl.klPQ()<<std::endl;
   * } else {
   *  gum::GibbsKL kl(base_kl);
   *  std::cout<<"KL net1||net2 :"<<kl.klPQ()<<std::endl;
   * }
   * @endcode
   */

  template < GUM_Numeric GUM_SCALAR >
  class ExactBNdistance: public BNdistance< GUM_SCALAR > {
    public:
    /** constructor must give 2 BNs
     * @throw gum::OperationNotAllowed if the 2 BNs have not the same domainSize
     * or
     * compatible node sets.
     */
    ExactBNdistance(const IBayesNet< GUM_SCALAR >& P, const IBayesNet< GUM_SCALAR >& Q);

    /** copy constructor
     */
    explicit ExactBNdistance(const BNdistance< GUM_SCALAR >& kl);

    /** copy constructor (counted by the debug mode)
     */
    ExactBNdistance(const ExactBNdistance< GUM_SCALAR >& from);

    /** destructor */
    ~ExactBNdistance() override;

    protected:
    void computeKL_() final;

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
  extern template class GUM_PUBLIC_BN ExactBNdistance< double >;
  GUM_IGNORE_ATTRIBUTES_END
#endif

}   // namespace gum

#include <agrum/BN/algorithms/divergence/exactBNdistance_tpl.h>

#endif   // GUM_BRUTE_FORCE_KL_H
