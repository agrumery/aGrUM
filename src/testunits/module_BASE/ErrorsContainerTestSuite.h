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

#include <agrum/base/core/errorsContainer.h>
#include <agrum/base/core/exceptions.h>

#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

namespace gum_tests {

  struct ErrorsContainerTestSuite {};

  GUM_TEST(ExceptionIsAnError) {
    // the message of the error is the type of the exception followed by its content (if any)
    gum::ErrorsContainer errors;
    try {
      GUM_ERROR(gum::NotFound, "A")
    } catch (const gum::Exception& e) { errors.addException(e, "file.txt"); }
    try {
      GUM_ERROR(gum::OperationNotAllowed, "")
    } catch (const gum::Exception& e) { errors.addException(e, "file.txt"); }

    CHECK_EQ(errors.error_count, static_cast< gum::Size >(2));
    CHECK_EQ(errors.warning_count, static_cast< gum::Size >(0));
    CHECK(errors.error(0).is_error);
    // the content of a GUM_ERROR also gives where it has been raised
    CHECK(errors.error(0).msg.starts_with("Object not found: "));
    CHECK_NE(errors.error(0).msg.find("! A"), std::string::npos);
    CHECK_EQ(errors.error(0).filename, "file.txt");
    CHECK(errors.error(1).msg.starts_with("Operation not allowed"));
  }

  GUM_TEST(ExceptionMessage) {
    CHECK_EQ(gum::Exception("content", "Type").message(), "Type: content");
    CHECK_EQ(gum::Exception("", "Type").message(), "Type");
  }

} /* namespace gum_tests */
