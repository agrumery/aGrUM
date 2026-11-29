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

#include <memory>

#include <agrum/base/core/cocoR/common.h>

#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

namespace gum_tests {

  struct CocoRStringsTestSuite {};

  GUM_TEST(CreateFromNullIsEmpty) {
    wchar_t* s = gum::coco_string_create(static_cast< const wchar_t* >(nullptr), 2, 5);
    CHECK(gum::coco_string_equal(s, L""));
    gum::coco_string_delete(s);
  }

  GUM_TEST(CreateIsClampedToTheString) {
    // the substring is clamped to the string: never a read or a write out of bounds
    const auto check = [](wchar_t* s, const wchar_t* expected) {
      CHECK(gum::coco_string_equal(s, expected));
      gum::coco_string_delete(s);
    };
    check(gum::coco_string_create(L"abcde", 1, 3), L"bcd");
    check(gum::coco_string_create(L"abcde", 1, -1), L"");     // negative length
    check(gum::coco_string_create(L"abcde", 7, 2), L"");      // start beyond the end
    check(gum::coco_string_create(L"abcde", 7), L"");         // idem, to the end of the string
    check(gum::coco_string_create(L"abcde", 3, 10), L"de");   // length beyond the end
    check(gum::coco_string_create(L"abcde", -2, 2), L"ab");   // negative start
  }

  GUM_TEST(CreateFromNonTerminatedBuffer) {
    // the scanners pass their token buffer, which is not null-terminated
    auto buffer = std::make_unique< wchar_t[] >(3);
    buffer[0]   = L'a';
    buffer[1]   = L'b';
    buffer[2]   = L'c';
    wchar_t* s  = gum::coco_string_create(buffer.get(), 0, 3);
    CHECK(gum::coco_string_equal(s, L"abc"));
    gum::coco_string_delete(s);
    s = gum::coco_string_create(buffer.get(), 1, 2);
    CHECK(gum::coco_string_equal(s, L"bc"));
    gum::coco_string_delete(s);
  }

  GUM_TEST(CreateLower) {
    wchar_t* s = gum::coco_string_create_lower(L"aBcDe", 1, 3);
    CHECK(gum::coco_string_equal(s, L"bcd"));
    gum::coco_string_delete(s);

    CHECK_EQ(gum::coco_string_create_lower(L"aBcDe", 0, -1), nullptr);
  }

} /* namespace gum_tests */
