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


#include <cmath>
#include <limits>
#include <vector>

#include <agrum/base/multidim/tensor.h>
#include <agrum/base/multidim/utils/tensorScaling.h>
#include <agrum/base/variables/rangeVariable.h>

#include <testunits/gumtest/AgrumTestSuite.h>

namespace gum_tests {
  struct TensorScalingTestSuite {
    gum::RangeVariable a{"a", "", 0, 2};
    gum::RangeVariable b{"b", "", 0, 1};

    [[nodiscard]] gum::Tensor< double > tensorAB(const std::vector< double >& values) const {
      gum::Tensor< double > t;
      t << a << b;
      t.fillWith(values);
      return t;
    }
  };

  GUM_TEST(ExponentOfMax) {
    int exponent = 1000;
    CHECK(gum::exponentOfMax(tensorAB({1, 2, 3, 0.5, 6, 4}), exponent));
    CHECK_EQ(exponent, 3);   // 6 = 0.75 * 2^3

    // null, negative or infinite maximum: false, exponent unchanged
    exponent = 1000;
    CHECK_FALSE(gum::exponentOfMax(tensorAB({0, 0, 0, 0, 0, 0}), exponent));
    CHECK_FALSE(gum::exponentOfMax(tensorAB({-1, -2, -3, -1, -1, -1}), exponent));
    CHECK_FALSE(
        gum::exponentOfMax(tensorAB({1, std::numeric_limits< double >::infinity(), 0, 0, 0, 0}),
                           exponent));
    CHECK_EQ(exponent, 1000);
  }

  GUM_TEST(ScaleByAPowerOf2IsExact) {
    const auto t = tensorAB({1e-300, 3e-301, 0, 7e-302, 2e-300, 5e-305});
    auto       s = t;
    CHECK(gum::scaleByAPowerOf2(s));
    CHECK_GE(s.max(), 0.5);
    CHECK_LT(s.max(), 1.0);

    // multiplying by a power of 2 is exact: the ratios are the same, bit for bit
    int exponent;
    CHECK(gum::exponentOfMax(t, exponent));
    gum::Instantiation inst(t);
    for (inst.setFirst(); !inst.end(); ++inst)
      CHECK_EQ(s[inst], std::ldexp(t[inst], -exponent));

    // a null table is kept as is
    auto z = tensorAB({0, 0, 0, 0, 0, 0});
    CHECK_FALSE(gum::scaleByAPowerOf2(z));
    CHECK_EQ(z.max(), 0.0);
  }

  GUM_TEST(ScaleIfBeyond) {
    // within the limit: unchanged
    auto t = tensorAB({1e-30, 3e-31, 0, 7e-32, 2e-30, 5e-35});
    auto s = t;
    CHECK_EQ(gum::scaleIfBeyond(s, 256), 0);
    gum::Instantiation inst(t);
    for (inst.setFirst(); !inst.end(); ++inst)
      CHECK_EQ(s[inst], t[inst]);

    // beyond the limit: multiplied by 2^-exponent, exactly
    const auto u        = tensorAB({1e-300, 3e-301, 0, 7e-302, 2e-300, 5e-305});
    auto       v        = u;
    const int  exponent = gum::scaleIfBeyond(v, 256);
    int        expected;
    CHECK(gum::exponentOfMax(u, expected));
    CHECK_EQ(exponent, expected);
    CHECK_GE(v.max(), 0.5);
    CHECK_LT(v.max(), 1.0);
    for (inst.setFirst(); !inst.end(); ++inst)
      CHECK_EQ(v[inst], std::ldexp(u[inst], -exponent));

    // large values too
    auto w = tensorAB({1e300, 3e301, 0, 7e302, 2e300, 5e305});
    CHECK_GT(gum::scaleIfBeyond(w, 256), 256);
    CHECK_LT(w.max(), 1.0);

    // a null table is kept as is
    auto z = tensorAB({0, 0, 0, 0, 0, 0});
    CHECK_EQ(gum::scaleIfBeyond(z, 0), 0);
    CHECK_EQ(z.max(), 0.0);
  }

  GUM_TEST(Log2MassOfProduct) {
    gum::RangeVariable    c{"c", "", 0, 3};
    gum::Tensor< double > ta, tb;
    ta << a;
    tb << b;
    ta.fillWith({0.1, 0.3, 0.2});
    tb.fillWith({0.25, 0.5});

    // (0.1 + 0.3 + 0.2) * (0.25 + 0.5) * |c| = 0.45 * 4
    CHECK(gum::log2MassOfProduct< double >({&ta, &tb}, gum::VariableSet{&a, &b, &c})
          == doctest::Approx(std::log2(0.45 * 4)).epsilon(1e-12));

    // no tensor: the domain sizes only
    CHECK(gum::log2MassOfProduct< double >({}, gum::VariableSet{&a, &c})
          == doctest::Approx(std::log2(12.0)).epsilon(1e-12));

    // the product of 400 times the same tensor: 1e-4^400 + 3e-4^400 + 2e-4^400, about 1e-1409,
    // far below the smallest double. log2 = 400 log2(3e-4) + log2(1 + (1/3)^400 + (2/3)^400)
    gum::Tensor< double > small;
    small << a;
    small.fillWith({1e-4, 3e-4, 2e-4});
    const std::vector< const gum::Tensor< double >* > many(400, &small);
    const double                                      expected
        = 400 * std::log2(3e-4) + std::log2(1.0 + std::pow(1.0 / 3, 400) + std::pow(2.0 / 3, 400));
    CHECK(gum::log2MassOfProduct(many, gum::VariableSet{&a})
          == doctest::Approx(expected).epsilon(1e-12));

    // tensors over (a, b) and (b, c): the mass of their product over (a, b, c)
    gum::Tensor< double > tbc;
    tbc << b << c;
    tbc.fillWith({0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8});
    gum::Tensor< double > tab;
    tab << a << b;
    tab.fillWith({0.1, 0.2, 0.3, 0.4, 0.5, 0.6});
    CHECK(gum::log2MassOfProduct< double >({&tab, &tbc}, gum::VariableSet{&a, &b, &c})
          == doctest::Approx(std::log2((tab * tbc).sum())).epsilon(1e-12));

    // a null product: -infinity
    gum::Tensor< double > zero;
    zero << a;
    zero.fillWith({0, 0, 0});
    CHECK_EQ(gum::log2MassOfProduct< double >({&ta, &zero}, gum::VariableSet{&a, &b}),
             -std::numeric_limits< double >::infinity());
    // a null first operand, then other ones (the product stays null)
    CHECK_EQ(gum::log2MassOfProduct< double >({&zero, &ta, &tb}, gum::VariableSet{&a, &b, &c}),
             -std::numeric_limits< double >::infinity());
  }

  GUM_TEST(MultiplyAndScaleWhenTheProductUnderflows) {
    gum::Tensor< double > ta, tb;
    ta << a;
    tb << b;
    ta.fillWith({1e-200, 3e-200, 2e-200});
    tb.fillWith({1e-200, 5e-200});

    // the plain product underflows to 0
    CHECK_EQ((ta * tb).max(), 0.0);

    const auto res = gum::multiplyAndScale(ta, tb);
    CHECK_GE(res.max(), 0.5);
    CHECK_LT(res.max(), 1.0);
    gum::Tensor< double > expected;
    expected << a << b;
    expected.fillWith({1, 3, 2, 5, 15, 10});
    GUM_CHECK_TENSOR_ALMOST_EQUALS(gum::Tensor< double >(res).normalize(), expected.normalize());
  }

  GUM_TEST(MultiplyByAPowerOf2BeyondTheRangeOfTheFactor) {
    // subnormal values: 2^n overflows for n >= 1024, the products do not. Exact, bit for bit
    const auto t = tensorAB({1e-310, 3e-311, 0, 7e-312, 2e-310, 5e-315});
    for (const int n: {1, 1023, 1024, 1029, 1074}) {
      auto s = t;
      gum::multiplyByAPowerOf2(s, n);
      gum::Instantiation inst(t);
      for (inst.setFirst(); !inst.end(); ++inst)
        CHECK_EQ(s[inst], std::ldexp(t[inst], n));
    }
  }

  GUM_TEST(ScaleASubnormalMaximum) {
    // max(t) = 2e-310 = m.2^-1028: 2^1028 overflows
    const auto t = tensorAB({1e-310, 3e-311, 0, 7e-312, 2e-310, 5e-315});
    int        exponent;
    CHECK(gum::exponentOfMax(t, exponent));
    CHECK_GE(-exponent, std::numeric_limits< double >::max_exponent);

    // finite values, the null one stays null (no 0 * infinity = NaN)
    auto s = t;
    CHECK(gum::scaleByAPowerOf2(s));
    CHECK_GE(s.max(), 0.5);
    CHECK_LT(s.max(), 1.0);
    gum::Instantiation inst(t);
    for (inst.setFirst(); !inst.end(); ++inst)
      CHECK_EQ(s[inst], std::ldexp(t[inst], -exponent));

    auto v = t;
    CHECK_EQ(gum::scaleIfBeyond(v, 256), exponent);
    for (inst.setFirst(); !inst.end(); ++inst)
      CHECK_EQ(v[inst], std::ldexp(t[inst], -exponent));
  }

  // a null operand: the plain product, null, not scaled (no 0 * infinity = NaN)
  GUM_TEST(MultiplyAndScaleWithANullOperand) {
    gum::Tensor< double > ta, zero;
    ta << a;
    zero << b;
    ta.fillWith({1e300, 3e300, 2e300});
    zero.fillWith({0, 0});
    for (const auto& res: {gum::multiplyAndScale(ta, zero), gum::multiplyAndScale(zero, ta)}) {
      CHECK_EQ(res.nbrDim(), 2);
      CHECK_EQ(res.max(), 0.0);
      CHECK_EQ(res.min(), 0.0);
    }
  }

  // a tensor without variable has a single value: it is scaled as any other tensor
  GUM_TEST(ScalingOfATensorWithoutVariable) {
    gum::Tensor< double > s;
    s.fillWith({0.25});
    int exponent = 1000;
    CHECK(gum::exponentOfMax(s, exponent));
    CHECK_EQ(exponent, -1);   // 0.25 = 0.5 * 2^-1

    auto scaled = s;
    CHECK_EQ(gum::scaleIfBeyond(scaled, 0), -1);
    CHECK_EQ(scaled.max(), 0.5);

    CHECK_EQ(gum::log2MassOfProduct< double >({&s}, gum::VariableSet{}), -2.0);
    CHECK(gum::log2MassOfProduct< double >({&s}, gum::VariableSet{&a})
          == doctest::Approx(std::log2(0.25 * 3)).epsilon(1e-12));
  }

  GUM_TEST(MultiplyAndScaleWhenTheProductIsSubnormal) {
    gum::Tensor< double > ta, tb;
    ta << a;
    tb << b;
    ta.fillWith({1e-155, 3e-155, 2e-155});
    tb.fillWith({1e-155, 0});

    // the plain product is subnormal, not null
    const auto plain = ta * tb;
    CHECK_GT(plain.max(), 0.0);
    CHECK_LT(plain.max(), std::numeric_limits< double >::min());

    const auto res = gum::multiplyAndScale(ta, tb);
    CHECK_GE(res.max(), 0.5);
    CHECK_LT(res.max(), 1.0);
    gum::Tensor< double > expected;
    expected << a << b;
    expected.fillWith({1, 3, 2, 0, 0, 0});
    GUM_CHECK_TENSOR_ALMOST_EQUALS(gum::Tensor< double >(res).normalize(), expected.normalize());
  }

  // a product of a few subnormal ulps: only the product of the scaled operands keeps all the
  // significant digits (the plain product gives a ratio of 3.05 instead of 3)
  GUM_TEST(MultiplyAndScaleWhenTheProductIsDeeplySubnormal) {
    gum::Tensor< double > ta, tb;
    ta << a;
    tb << b;
    ta.fillWith({1e-160, 3e-160, 2e-160});
    tb.fillWith({1e-162, 0});

    const auto plain = ta * tb;
    CHECK_GT(plain.max(), 0.0);
    CHECK_LT(plain.max(), 1e-320);

    const auto res = gum::multiplyAndScale(ta, tb);
    CHECK_GE(res.max(), 0.5);
    CHECK_LT(res.max(), 1.0);
    gum::Instantiation inst(res);
    inst.chgVal(b, 0);
    inst.chgVal(a, 0);
    const double first = res[inst];
    inst.chgVal(a, 1);
    CHECK_EQ(res[inst] / first, doctest::Approx(3.0).epsilon(1e-12));
    inst.chgVal(a, 2);
    CHECK_EQ(res[inst] / first, doctest::Approx(2.0).epsilon(1e-12));
  }

  // the plain product keeps a normal maximum (2^-256) but loses its small cell (2^-1076): the
  // scaled operands keep it, [2^-821, 0.5]
  GUM_TEST(MultiplyAndScaleKeepsTheSmallCellsOfANormalProduct) {
    gum::Tensor< double > t1, t2;
    t1 << b;
    t2 << b;
    t1.fillWith({std::ldexp(1.0, -820), 1.0});
    t2.fillWith({std::ldexp(1.0, -256), std::ldexp(1.0, -256)});

    const auto plain = t1 * t2;
    CHECK_EQ(plain.max(), std::ldexp(1.0, -256));
    CHECK_EQ(plain.min(), 0.0);

    const auto         res = gum::multiplyAndScale(t1, t2);
    gum::Instantiation inst(res);
    inst.chgVal(b, 0);
    CHECK_EQ(res[inst], std::ldexp(1.0, -821));
    inst.chgVal(b, 1);
    CHECK_EQ(res[inst], 0.5);
  }

  GUM_TEST(Log2MassOfProductWithASubnormalTensor) {
    gum::Tensor< double > t1, t2, t3;
    t1 << a;
    t2 << a;
    t3 << a;
    t1.fillWith({0.5, 0.25, 0.125});
    t2.fillWith({1e-310, 2e-310, 0});   // subnormal maximum
    t3.fillWith({1e-100, 1e-100, 1e-100});

    // the plain product underflows to 0; in the scaled one, t1 * t2 has a subnormal maximum
    CHECK_EQ((t1 * t2 * t3).sum(), 0.0);

    // mass = sum_a t1.t2.t3, computed with t2 multiplied by 2^1100 (exact)
    double             mass = 0;
    gum::Instantiation inst(t1);
    for (inst.setFirst(); !inst.end(); ++inst)
      mass += t1[inst] * std::ldexp(t2[inst], 1100) * t3[inst];
    CHECK(gum::log2MassOfProduct< double >({&t1, &t2, &t3}, gum::VariableSet{&a})
          == doctest::Approx(std::log2(mass) - 1100).epsilon(1e-12));
  }

  // a tensor concentrated on b = 0 (b = 1 at 1e-200) and a tensor null for b = 0 whose maximum is
  // 1e-150: the product (1e-350) underflows whatever the order of the tensors
  GUM_TEST(Log2MassOfProductOfTensorsOfVeryDifferentScales) {
    gum::RangeVariable    b{"b", "", 0, 1};
    gum::Tensor< double > m;
    m << b;
    m.fillWith({0.5, 1e-200});
    gum::Tensor< double > g;
    g << b;
    g.fillWith({0.0, 1e-150});
    const double expected = std::log2(1e-200) + std::log2(1e-150);
    CHECK(gum::log2MassOfProduct< double >({&m, &g}, gum::VariableSet{&b})
          == doctest::Approx(expected).epsilon(1e-12));
    CHECK(gum::log2MassOfProduct< double >({&g, &m}, gum::VariableSet{&b})
          == doctest::Approx(expected).epsilon(1e-12));
  }

  // a subnormal plain product (1e-320) has lost most of its precision: its log2 is finite but wrong
  GUM_TEST(Log2MassOfProductWhoseSumIsSubnormal) {
    gum::RangeVariable    b{"b", "", 0, 1};
    gum::Tensor< double > t1;
    t1 << b;
    t1.fillWith({1e-160, 0});
    gum::Tensor< double > t2;
    t2 << b;
    t2.fillWith({1e-160, 1});
    CHECK(gum::log2MassOfProduct< double >({&t1, &t2}, gum::VariableSet{&b})
          == doctest::Approx(2 * std::log2(1e-160)).epsilon(1e-12));
  }

  // the plain product of t1 and t2 is [1e-400 (lost), 1e-300]; t3 brings the lost cell back to
  // 1e-100, the mass of the product: 1e-100 + 1e-300
  GUM_TEST(Log2MassOfProductWithAPartiallyUnderflowedProduct) {
    gum::RangeVariable    b{"b", "", 0, 1};
    gum::Tensor< double > t1, t2, t3;
    t1 << b;
    t2 << b;
    t3 << b;
    t1.fillWith({1e-200, 1});
    t2.fillWith({1e-200, 1e-300});
    t3.fillWith({1e300, 1});
    CHECK(gum::log2MassOfProduct< double >({&t1, &t2, &t3}, gum::VariableSet{&b})
          == doctest::Approx(std::log2(1e-100)).epsilon(1e-12));
  }

  // a computation raising IncompatibleEvidence is done again once the products are scaled; it is
  // raised again if they already were
  GUM_TEST(ComputeWithScalingRetry) {
    int  calls  = 0;
    int  scales = 0;
    bool scaled = false;
    // raises as long as the products are not scaled
    const auto compute = [&]() {
      ++calls;
      if (!scaled) GUM_ERROR(gum::IncompatibleEvidence, "underflow");
      return 42;
    };
    const auto scale = [&]() {
      ++scales;
      if (scaled) return false;
      scaled = true;
      return true;
    };

    CHECK_EQ(gum::computeWithScalingRetry(compute, scale), 42);
    CHECK_EQ(calls, 2);
    CHECK_EQ(scales, 1);

    // no exception: scale is not called
    CHECK_EQ(gum::computeWithScalingRetry(compute, scale), 42);
    CHECK_EQ(calls, 3);
    CHECK_EQ(scales, 1);

    // an exception with scaled products: raised again, no third call
    calls = 0;
    CHECK_THROWS_AS(gum::computeWithScalingRetry(
                        [&]() -> int {
                          ++calls;
                          GUM_ERROR(gum::IncompatibleEvidence, "impossible");
                        },
                        scale),
                    const gum::IncompatibleEvidence&);
    CHECK_EQ(calls, 1);
    CHECK_EQ(scales, 2);
  }

  GUM_TEST(MultiplyAndScaleWhenTheProductOverflows) {
    gum::Tensor< double > ta, tb;
    ta << a;
    tb << b;
    ta.fillWith({1e200, 3e200, 2e200});
    tb.fillWith({1e200, 5e200});

    // the plain product overflows to infinity
    CHECK_EQ((ta * tb).max(), std::numeric_limits< double >::infinity());

    const auto res = gum::multiplyAndScale(ta, tb);
    CHECK_GE(res.max(), 0.5);
    CHECK_LT(res.max(), 1.0);
    gum::Tensor< double > expected;
    expected << a << b;
    expected.fillWith({1, 3, 2, 5, 15, 10});
    GUM_CHECK_TENSOR_ALMOST_EQUALS(gum::Tensor< double >(res).normalize(), expected.normalize());
  }

  // the same functions with float, whose range ends near 1e-38 (1e-45 for subnormals)
  GUM_TEST(ScalingOfFloatTensors) {
    gum::Tensor< float > ta, tb;
    ta << a;
    tb << b;
    ta.fillWith({1e-30f, 3e-30f, 2e-30f});
    tb.fillWith({1e-30f, 5e-30f});
    CHECK_EQ((ta * tb).max(), 0.0f);

    int exponent;
    CHECK(gum::exponentOfMax(ta, exponent));
    auto sa = ta;
    CHECK_EQ(gum::scaleIfBeyond(sa, 64), exponent);
    gum::Instantiation inst(ta);
    for (inst.setFirst(); !inst.end(); ++inst)
      CHECK_EQ(sa[inst], std::ldexp(ta[inst], -exponent));

    const auto res = gum::multiplyAndScale(ta, tb);
    CHECK_GE(res.max(), 0.5f);
    CHECK_LT(res.max(), 1.0f);
    gum::Tensor< float > expected;
    expected << a << b;
    expected.fillWith({1, 3, 2, 5, 15, 10});
    GUM_CHECK_TENSOR_ALMOST_EQUALS(gum::Tensor< float >(res).normalize(), expected.normalize());

    // mass = 6e-30 * 6e-30, about 2^-193
    CHECK(gum::log2MassOfProduct< float >({&ta, &tb}, gum::VariableSet{&a, &b})
          == doctest::Approx(2 * std::log2(6e-30)).epsilon(1e-6));
  }

  // a NaN is neither scaled into a number nor makes the other cells NaN
  GUM_TEST(ScalingWithNaN) {
    const double nan      = std::numeric_limits< double >::quiet_NaN();
    int          exponent = 1000;
    auto         all_nan  = tensorAB({nan, nan, nan, nan, nan, nan});
    CHECK_FALSE(gum::exponentOfMax(all_nan, exponent));
    CHECK_EQ(exponent, 1000);
    CHECK_FALSE(gum::scaleByAPowerOf2(all_nan));
    CHECK_EQ(gum::scaleIfBeyond(all_nan, 0), 0);

    // the maximum may or may not see the NaN: the other cells are scaled by the returned exponent
    const auto         t = tensorAB({1e-300, nan, 0, 7e-302, 2e-300, 5e-305});
    auto               s = t;
    const int          e = gum::scaleIfBeyond(s, 256);
    gum::Instantiation inst(t);
    for (inst.setFirst(); !inst.end(); ++inst)
      if (std::isnan(t[inst])) CHECK(std::isnan(s[inst]));
      else CHECK_EQ(s[inst], std::ldexp(t[inst], -e));
  }
}   // namespace gum_tests
