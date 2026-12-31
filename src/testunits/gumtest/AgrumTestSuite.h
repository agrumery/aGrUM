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

#ifndef AGRUM_TEST_SUITE_H
#  define AGRUM_TEST_SUITE_H

#  include <algorithm>
#  include <cmath>
#  include <limits>

#  include <gumtest/utils.h>

#  ifndef GUM_TRACE_ON
#    define GUM_TRACE_ON   // always enable traces in test units
#  endif

#  include <agrum/agrum.h>

#  include <agrum/base/core/debug.h>

#  include <doctest/doctest.h>

// ============================================================================
// Error tolerance constants
// ============================================================================
#  define GUM_SMALL_ERROR      (1e-5)
#  define GUM_VERY_SMALL_ERROR (1e-10)

// ============================================================================
// aGrUM-specific assertion macro for exception handling with error display
// ============================================================================
#  define GUM_CHECK_ASSERT_THROWS_NOTHING(block)    \
    CHECK_NOTHROW(                                  \
        try { block; } catch (gum::Exception & e) { \
          GUM_TRACE_NEWLINE;                        \
          GUM_SHOWERROR(e);                         \
          FAIL("gum::Exception thrown");            \
        })

// ============================================================================
// Tensor comparison macros (aGrUM-specific)
// ============================================================================
namespace gum_tests {
  // max |p1 - p2|, NaN (hence every comparison fails) if a cell of p1 or p2 is not finite: max()
  // skips the NaN
  template < typename GUM_SCALAR >
  GUM_SCALAR maxAbsDiff(const gum::Tensor< GUM_SCALAR >& p1, const gum::Tensor< GUM_SCALAR >& p2) {
    const auto finite = [](GUM_SCALAR ok, GUM_SCALAR v) {
      return std::isfinite(v) ? ok : std::numeric_limits< GUM_SCALAR >::quiet_NaN();
    };
    const GUM_SCALAR check = p2.reduce(finite, p1.reduce(finite, GUM_SCALAR(0)));
    return std::isnan(check) ? check : (p1 - p2).abs().max();
  }

  // the greatest of the two errors, NaN if one of them is NaN (std::max may skip it)
  template < typename T >
  T worstError(T err1, T err2) {
    return std::isnan(err2) ? err2 : std::max(err1, err2);
  }
}   // namespace gum_tests

#  define GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS_DELTA(var_check_p1, var_check_p2, delta) \
    CHECK_LT(gum_tests::maxAbsDiff((var_check_p1), (var_check_p2)), delta)
#  define GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS(var_check_p1, var_check_p2) \
    CHECK_LT(gum_tests::maxAbsDiff((var_check_p1), (var_check_p2)), GUM_SMALL_ERROR)
#  define GUM_CHECK_TENSOR_ALMOST_EQUALS_DELTA(var_check_p1, var_check_p2, delta) \
    GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS_DELTA(                                \
        (var_check_p1),                                                           \
        (gum::Tensor(var_check_p1).fillWith(var_check_p2)),                       \
        delta)
#  define GUM_CHECK_TENSOR_ALMOST_EQUALS(var_check_p1, var_check_p2) \
    GUM_CHECK_TENSOR_ALMOST_EQUALS_DELTA(var_check_p1, var_check_p2, GUM_SMALL_ERROR)
#  define GUM_CHECK_TENSOR_QUASI_EQUALS(var_check_p1, var_check_p2) \
    GUM_CHECK_TENSOR_ALMOST_EQUALS_DELTA(var_check_p1, var_check_p2, GUM_VERY_SMALL_ERROR)

#  define GUM_CHECK_TENSOR_DIFFERS_SAMEVARS(var_check_p1, var_check_p2) \
    CHECK_GT(gum_tests::maxAbsDiff((var_check_p1), (var_check_p2)), GUM_VERY_SMALL_ERROR)
#  define GUM_CHECK_TENSOR_DIFFERS(var_check_p1, var_check_p2) \
    GUM_CHECK_TENSOR_DIFFERS_SAMEVARS((var_check_p1),          \
                                      (gum::Tensor(var_check_p1).fillWith(var_check_p2)))

#  define GUM_CHECK_TENSOR_SHOW_DELTA(var_check_p1, var_check_p2, delta)      \
    {                                                                         \
      GUM_TRACE_NEWLINE GUM_TRACE_VAR(var_check_p1)                           \
      GUM_TRACE_VAR(var_check_p2)                                             \
      CHECK_LT(gum_tests::maxAbsDiff((var_check_p1), (var_check_p2)), delta); \
    }

// ============================================================================
// Test registration macros to reduce boilerplate
// ============================================================================
//
// GUM_CURRENT_SUITE and GUM_CURRENT_MODULE are injected per-file by CMake
// (see src/cmake/doctest.agrum.cmake), derived from the test file's directory
// (module) and filename (suite) -- no #define needed in the test file itself.
//
// Usage: write the test body directly after GUM_TEST(TestName), exactly like
// a plain TEST_CASE_FIXTURE. The fixture struct only needs to hold shared
// state/helpers (constructor/destructor act as setUp/tearDown); it does not
// need one method per test.
//
// Example (in BayesNetTestSuite.h, module_BN/):
//   struct BayesNetTestSuite { ... shared helpers, if any ... };
//
//   GUM_TEST(Constructor) {
//     ...
//   }
//
// GUM_TEST(Constructor) expands to:
//   TEST_CASE_FIXTURE(BayesNetTestSuite, "[BN][BayesNet] Constructor")
//
// A doctest decorator goes with the name of the test (GUM_TEST_DECORATED):
//   GUM_TEST_INACTIVE(Constructor) { ... }
//     the test is skipped;
//   GUM_TEST_EXPECTED_FAILURE(Constructor) { ... }
//     the test must fail (a known bug, its test written first): it is an error once it passes.
//
#  define GUM_TEST_IMPL_(Suite, Module, TestName, Decorators) \
    TEST_CASE_FIXTURE(Suite##TestSuite, "[" #Module "][" #Suite "] " #TestName Decorators)
#  define GUM_TEST_IMPL(Suite, Module, TestName, Decorators) \
    GUM_TEST_IMPL_(Suite, Module, TestName, Decorators)
#  define GUM_TEST(TestName) GUM_TEST_IMPL(GUM_CURRENT_SUITE, GUM_CURRENT_MODULE, TestName, )
#  define GUM_TEST_DECORATED(TestName, Decorator) \
    GUM_TEST_IMPL(GUM_CURRENT_SUITE, GUM_CURRENT_MODULE, TestName, *Decorator)
#  define GUM_TEST_INACTIVE(TestName)         GUM_TEST_DECORATED(TestName, doctest::skip())
#  define GUM_TEST_EXPECTED_FAILURE(TestName) GUM_TEST_DECORATED(TestName, doctest::should_fail())

#endif   // AGRUM_TEST_SUITE_H
