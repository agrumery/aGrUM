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
 * @brief Rescaling of tensors by powers of 2, against the overflows and underflows of long
 * products of tensors (messages of the exact inferences).
 *
 * Multiplying a table by a power of 2 is exact in floating point (except when a result is
 * subnormal): a normalized result (a posterior) is the same with or without rescaling, as long
 * as no value overflows nor underflows.
 *
 * @author Christophe GONZALES(_at_AMU) and Pierre-Henri WUILLEMIN(_at_LIP6)
 */

#ifndef GUM_TENSOR_SCALING_H
#define GUM_TENSOR_SCALING_H

#include <concepts>
#include <limits>
#include <optional>
#include <type_traits>
#include <vector>

#include <agrum/base/multidim/tensor.h>

namespace gum {

  /**
   * @brief The binary exponent of the maximum of a tensor.
   *
   * @param t the tensor.
   * @param exponent set to e such that max(t) = m.2^e with m in [0.5,1), when the function returns
   * true; unchanged otherwise.
   * @return true iff the maximum of t is positive and finite.
   */
  template < std::floating_point GUM_SCALAR >
  bool exponentOfMax(const Tensor< GUM_SCALAR >& t, int& exponent);

  /**
   * @brief Multiplies a tensor by 2^n.
   *
   * 2^n may be beyond the range of GUM_SCALAR while the products are not: bringing a maximum
   * below 2^-1024 (subnormal, for a double) into [0.5,1) needs n >= 1024. The tensor is then
   * multiplied by two representable powers of 2. Each product is exact as long as it is a normal
   * number.
   *
   * @param t the tensor, modified in place.
   * @param n the exponent; 2^n must not underflow to 0 (n >= -1074 for a double).
   */
  template < std::floating_point GUM_SCALAR >
  void multiplyByAPowerOf2(Tensor< GUM_SCALAR >& t, int n);

  /**
   * @brief Multiplies a tensor by the power of 2 that brings its maximum into [0.5,1).
   *
   * @param t the tensor, modified in place.
   * @return false (t unchanged) iff the maximum of t is not positive or not finite.
   */
  template < std::floating_point GUM_SCALAR >
  bool scaleByAPowerOf2(Tensor< GUM_SCALAR >& t);

  /**
   * @brief Multiplies a tensor by the power of 2 that brings its maximum into [0.5,1), only if the
   * binary exponent of this maximum is beyond a limit.
   *
   * The lazy counterpart of scaleByAPowerOf2: a tensor whose maximum is far from both ends of the
   * range of GUM_SCALAR costs a single pass (its maximum) and is left unchanged.
   *
   * @param t the tensor, modified in place.
   * @param limit the largest absolute value of the binary exponent of max(t) left unchanged.
   * @return the exponent e such that t was multiplied by 2^-e: 0 if t is unchanged (also when its
   * maximum is not positive or not finite).
   */
  template < std::floating_point GUM_SCALAR >
  int scaleIfBeyond(Tensor< GUM_SCALAR >& t, int limit);

  /**
   * @brief The largest absolute binary exponent of the maximum of a new tensor of a message of the
   * exact inferences (LazyPropagation, ShaferShenoyInference, VariableElimination) left unscaled.
   *
   * A clique multiplies several messages, whose product must stay within the range of GUM_SCALAR.
   * The messages of long chains of evidence are thus scaled in both directions. A clique combining
   * at least 5 messages near 2^-limit may underflow: the inference is then done again with scaled
   * products. A non-null subnormal product does not start it (it is only less precise). A clique
   * combining more than 4 messages near 2^limit, or likelihoods near the largest GUM_SCALAR, may
   * overflow (only likelihoods above 1 make the products grow).
   */
  template < std::floating_point GUM_SCALAR >
  inline constexpr int messageExponentLimit = std::numeric_limits< GUM_SCALAR >::max_exponent / 4;

  /**
   * @brief Scales a new tensor of a message of the exact inferences if the binary exponent of its
   * maximum is beyond messageExponentLimit: scaleIfBeyond(t, messageExponentLimit).
   *
   * Its signature is the one of the post-processings of the operations of a Schedule.
   *
   * @param t the tensor, modified in place.
   * @return the exponent e such that t was multiplied by 2^-e (0 if t is unchanged).
   */
  template < std::floating_point GUM_SCALAR >
  int scaleIfBeyondMessageLimit(Tensor< GUM_SCALAR >& t);

  /**
   * @brief Whether a tensor of non-negative values can be normalized: its sum is positive and
   * finite.
   *
   * False for a null tensor, for a tensor containing an infinite or NaN value, and for a tensor of
   * finite values whose sum overflows. Complexity: one pass (the sum).
   */
  template < std::floating_point GUM_SCALAR >
  bool isNormalizable(const Tensor< GUM_SCALAR >& t);

  /**
   * @brief Multiplies two tensors scaled by powers of 2, then scales the product
   * (scaleByAPowerOf2).
   *
   * Each operand whose maximum is not in [0.5,1) is copied and scaled first: a cell of the
   * product is null only if it is below the smallest subnormal relative to the maximum of the
   * product, even when the plain product would keep a normal maximum and lose small cells. Its
   * signature is the one of the combinations of MultiDimCombinationDefault. An operand whose
   * maximum is not positive or not finite gives the plain product (not scaled).
   * Implementation limit: if the product of the scaled operands still underflows, the result is
   * null (and not scaled).
   */
  template < std::floating_point GUM_SCALAR >
  Tensor< GUM_SCALAR > multiplyAndScale(const Tensor< GUM_SCALAR >& t1,
                                        const Tensor< GUM_SCALAR >& t2);

  /**
   * @brief The binary logarithm of the mass of the product of some tensors, over a set of
   * variables.
   *
   * The mass is the sum of the values of the product over all the values of vars: a variable of
   * vars that belongs to no tensor contributes the binary logarithm of its domain size. Each tensor
   * and each partial product is brought into [0.5,1) by a power of 2, the exponents being summed:
   * the result is finite whenever the mass is positive, even far outside the range of GUM_SCALAR.
   * Implementation limit: a cell of a partial product far below its maximum (beyond the range of
   * GUM_SCALAR) is lost, and so is the mass if the product of two scaled tensors underflows.
   *
   * @param tensors the tensors to multiply (their variables must belong to vars).
   * @param vars the variables of the mass.
   * @return the binary logarithm of the mass, -infinity if the mass is 0.
   */
  template < std::floating_point GUM_SCALAR >
  GUM_SCALAR log2MassOfProduct(const std::vector< const Tensor< GUM_SCALAR >* >& tensors,
                               const VariableSet&                                vars);

  /**
   * @brief Calls compute(), and once more after scale() if it raises IncompatibleEvidence.
   *
   * An inference whose products underflow finds a null table although the evidence is possible:
   * scale() makes its products scaled from now on and returns false if they already were (the
   * evidence is then really impossible, and the exception is raised again).
   * @return the result of compute()
   * @throws IncompatibleEvidence if compute() raises it with scaled products
   */
  template < class COMPUTE, class SCALE >
  std::invoke_result_t< COMPUTE& > computeWithScalingRetry(COMPUTE&& compute, SCALE&& scale);

} /* namespace gum */

// always include the templatized implementations
#include <agrum/base/multidim/utils/tensorScaling_tpl.h>

#endif /* GUM_TENSOR_SCALING_H */
