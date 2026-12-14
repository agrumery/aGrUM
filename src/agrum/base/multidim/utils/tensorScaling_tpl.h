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
 * @brief Implementation of the rescaling of tensors by powers of 2.
 *
 * @author Christophe GONZALES(_at_AMU) and Pierre-Henri WUILLEMIN(_at_LIP6)
 */

#include <cmath>
#include <cstdlib>
#include <limits>

#include <agrum/base/multidim/utils/tensorScaling.h>   // to ease IDE parser

namespace gum {

  template < std::floating_point GUM_SCALAR >
  bool exponentOfMax(const Tensor< GUM_SCALAR >& t, int& exponent) {
    const GUM_SCALAR max = t.max();
    if (!(max > GUM_SCALAR(0)) || !std::isfinite(max)) return false;
    std::frexp(max, &exponent);
    return true;
  }

  template < std::floating_point GUM_SCALAR >
  void multiplyByAPowerOf2(Tensor< GUM_SCALAR >& t, int n) {
    if (n < std::numeric_limits< GUM_SCALAR >::max_exponent) {
      t.scale(std::ldexp(GUM_SCALAR(1), n));
    } else {
      // 2^n overflows: two representable factors (n may be odd)
      const int half = n / 2;
      t.scale(std::ldexp(GUM_SCALAR(1), half));
      t.scale(std::ldexp(GUM_SCALAR(1), n - half));
    }
  }

  template < std::floating_point GUM_SCALAR >
  bool scaleByAPowerOf2(Tensor< GUM_SCALAR >& t) {
    int exponent;
    if (!exponentOfMax(t, exponent)) return false;
    if (exponent != 0) multiplyByAPowerOf2(t, -exponent);
    return true;
  }

  template < std::floating_point GUM_SCALAR >
  int scaleIfBeyond(Tensor< GUM_SCALAR >& t, int limit) {
    int exponent;
    if (!exponentOfMax(t, exponent) || std::abs(exponent) <= limit) return 0;
    multiplyByAPowerOf2(t, -exponent);
    return exponent;
  }

  template < std::floating_point GUM_SCALAR >
  Tensor< GUM_SCALAR > multiplyAndScale(const Tensor< GUM_SCALAR >& t1,
                                        const Tensor< GUM_SCALAR >& t2) {
    auto res = t1 * t2;
    if (int exponent; exponentOfMax(res, exponent)
                      && (exponent >= std::numeric_limits< GUM_SCALAR >::min_exponent)) {
      if (exponent != 0) multiplyByAPowerOf2(res, -exponent);
      return res;
    }

    // the product overflowed, underflowed or has a subnormal maximum (digits lost), or is null:
    // multiply the scaled operands
    auto s1 = t1;
    auto s2 = t2;
    if (scaleByAPowerOf2(s1) && scaleByAPowerOf2(s2)) {
      res = s1 * s2;
      scaleByAPowerOf2(res);
    }
    return res;
  }

  template < std::floating_point GUM_SCALAR >
  GUM_SCALAR log2MassOfProduct(const std::vector< const Tensor< GUM_SCALAR >* >& tensors,
                               const VariableSet&                                vars) {
    Tensor< GUM_SCALAR > product;
    GUM_SCALAR           log2_mass = 0;
    if (!tensors.empty()) {
      // the operands and the partial products are scaled: none of their cells underflows
      for (const auto t: tensors) {
        if (int exponent; exponentOfMax(*t, exponent) && (exponent != 0)) {
          auto operand = *t;
          multiplyByAPowerOf2(operand, -exponent);
          log2_mass += GUM_SCALAR(exponent);
          product = product * operand;
        } else {
          product = product * *t;
        }
        log2_mass += GUM_SCALAR(scaleIfBeyond(product, 0));
      }
      log2_mass += std::log2(product.sum());
    }

    for (const auto var: vars)
      if (!product.contains(*var)) log2_mass += std::log2(GUM_SCALAR(var->domainSize()));
    return log2_mass;
  }

  template < class COMPUTE, class SCALE >
  std::invoke_result_t< COMPUTE& > computeWithScalingRetry(COMPUTE&& compute, SCALE&& scale) {
    try {
      return compute();
    } catch (const IncompatibleEvidence&) {
      if (!scale()) throw;
    }
    return compute();
  }

} /* namespace gum */
