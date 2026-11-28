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

#include <stdexcept>
#include <vector>

#include <agrum/base/core/threads/threadExecutorOMP.h>
#include <agrum/base/core/threads/threadExecutorSTL.h>

#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

namespace gum_tests {

  struct ThreadExecutorTestSuite {
    // runs executeOrUndo with a temporary vector taken by value, the execution
    // function failing: the undo function must still receive the whole vector
    template < typename EXECUTOR >
    static std::size_t sizeSeenByUndo_() {
      std::size_t size_seen_by_undo = 0;
      auto        exec              = [](std::size_t, std::size_t, std::vector< int > values) {
        if (!values.empty()) throw std::runtime_error("failure");
      };
      auto undo = [&size_seen_by_undo](std::size_t, std::size_t, std::vector< int > values) {
        size_seen_by_undo = values.size();
      };
      CHECK_THROWS_AS(EXECUTOR::executeOrUndo(1, exec, undo, std::vector< int >{1, 2, 3}),
                      std::runtime_error);
      return size_seen_by_undo;
    }

    // runs executeOrUndo on 2 threads with a temporary vector taken by value:
    // every thread must receive the whole vector
    template < typename EXECUTOR >
    static std::vector< std::size_t > sizesSeenByThreads_() {
      std::vector< std::size_t > sizes(2, 0);
      auto exec = [&sizes](std::size_t this_thread, std::size_t, std::vector< int > values) {
        sizes[this_thread] = values.size();
      };
      auto undo = [](std::size_t, std::size_t, std::vector< int >) {};
      EXECUTOR::executeOrUndo(2, exec, undo, std::vector< int >{1, 2, 3});
      return sizes;
    }
  };

  GUM_TEST(ExecuteOrUndoGivesTheArgumentsToTheUndoFunction) {
    CHECK_EQ(sizeSeenByUndo_< gum::threadsSTL::ThreadExecutor >(), std::size_t(3));
    CHECK_EQ(sizeSeenByUndo_< gum::threadsOMP::ThreadExecutor >(), std::size_t(3));
  }

  // Both executors are tested explicitly, whatever the thread flavor of the build (GUM_THREADS
  // only selects which of them gum::ThreadExecutor is an alias of). threadsOMP::ThreadExecutor is
  // compiled even when openMP is not available, e.g., when openMP is requested but CMake does not
  // find it: the build then silently falls back to the STL flavor. In that case, the openMP
  // executor runs exec_func only once, as thread 0 of 1 thread, so thread 1 never sees the
  // arguments: the expected sizes are {3, 0} and the test checks that this single call still
  // receives the whole vector.
  GUM_TEST(ExecuteOrUndoGivesTheArgumentsToEveryThread) {
    const std::vector< std::size_t > expected(2, 3);
    CHECK_EQ(sizesSeenByThreads_< gum::threadsSTL::ThreadExecutor >(), expected);

    // without openMP, the openMP executor only runs thread 0
    const std::vector< std::size_t > expected_omp
        = gum::threadsOMP::hasOMPSupport() ? expected : std::vector< std::size_t >{3, 0};
    CHECK_EQ(sizesSeenByThreads_< gum::threadsOMP::ThreadExecutor >(), expected_omp);
  }

} /* namespace gum_tests */
