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

#include <algorithm>
#include <atomic>
#include <barrier>
#include <chrono>
#include <set>
#include <stdexcept>
#include <thread>
#include <vector>

#ifndef _WIN32
#  include <csignal>
#  include <unistd.h>

#  include <sys/wait.h>
#endif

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

    // every part waits for the other ones: blocked if the parts do not run simultaneously.
    // Returns the number of distinct threads
    static std::size_t simultaneousParts_(std::size_t nb_threads) {
      std::barrier                   all_running{std::ptrdiff_t(nb_threads)};
      std::vector< std::thread::id > ids(nb_threads);
      gum::threadsSTL::ThreadExecutor::execute(nb_threads,
                                               [&](std::size_t this_thread, std::size_t) {
                                                 ids[this_thread] = std::this_thread::get_id();
                                                 all_running.arrive_and_wait();
                                               });
      return std::set< std::thread::id >(ids.begin(), ids.end()).size();
    }

    // the max number of parts already executed by one of the threads, except the calling one
    static int maxPartsByThread_(std::size_t nb_threads) {
      std::vector< int > nb_parts(nb_threads, 0);
      gum::threadsSTL::ThreadExecutor::execute(nb_threads,
                                               [&](std::size_t this_thread, std::size_t) {
                                                 thread_local int nb = 0;
                                                 ++nb;
                                                 if (this_thread != 0) nb_parts[this_thread] = nb;
                                               });
      return *std::max_element(nb_parts.begin(), nb_parts.end());
    }
  };

  GUM_TEST(ExecuteOrUndoGivesTheArgumentsToTheUndoFunction) {
    CHECK_EQ(sizeSeenByUndo_< gum::threadsSTL::ThreadExecutor >(), std::size_t(3));
    CHECK_EQ(sizeSeenByUndo_< gum::threadsOMP::ThreadExecutor >(), std::size_t(3));
  }

  // Both executors are tested whatever GUM_THREADS (it only selects the alias gum::ThreadExecutor).
  // threadsOMP::ThreadExecutor is compiled even without openMP (e.g. requested but not found by
  // CMake: the build silently falls back to STL); it then runs exec_func once, as thread 0 of 1:
  // expected sizes {3, 0}, the single call still receiving the whole vector.
  GUM_TEST(ExecuteOrUndoGivesTheArgumentsToEveryThread) {
    const std::vector< std::size_t > expected(2, 3);
    CHECK_EQ(sizesSeenByThreads_< gum::threadsSTL::ThreadExecutor >(), expected);

    // without openMP, the openMP executor only runs thread 0
    const std::vector< std::size_t > expected_omp
        = gum::threadsOMP::hasOMPSupport() ? expected : std::vector< std::size_t >{3, 0};
    CHECK_EQ(sizesSeenByThreads_< gum::threadsOMP::ThreadExecutor >(), expected_omp);
  }

  GUM_TEST(StlPartsRunSimultaneouslyOnDistinctThreads) {
    for (const std::size_t nb_threads: {2, 16, 3, 40, 1, 8})
      CHECK_EQ(simultaneousParts_(nb_threads), nb_threads);
  }

  GUM_TEST(StlFirstPartOnTheCallingThread) {
    std::thread::id first;
    gum::threadsSTL::ThreadExecutor::execute(4, [&first](std::size_t this_thread, std::size_t) {
      if (this_thread == 0) first = std::this_thread::get_id();
    });
    CHECK_EQ(first, std::this_thread::get_id());
  }

  GUM_TEST(StlThreadsAreReused) {
    int nb_parts = 0;
    for (int i = 0; i < 20; ++i)
      nb_parts = std::max(nb_parts, maxPartsByThread_(4));
    CHECK_GT(nb_parts, 1);
  }

  GUM_TEST(StlThreadsAfterAnIdlePeriod) {
    CHECK_EQ(simultaneousParts_(8), std::size_t(8));
    // around the delay after which the idle threads stop
    for (const int ms: {990, 1000, 1010, 1500}) {
      std::this_thread::sleep_for(std::chrono::milliseconds(ms));
      CHECK_EQ(simultaneousParts_(8), std::size_t(8));
    }
  }

  GUM_TEST(StlNestedCalls) {
    std::atomic< std::size_t > nb_threads{0};
    gum::threadsSTL::ThreadExecutor::execute(4, [&nb_threads](std::size_t, std::size_t) {
      nb_threads += simultaneousParts_(4);
    });
    CHECK_EQ(nb_threads.load(), std::size_t(16));
    CHECK_EQ(gum::threadsSTL::ThreadExecutor::nbRunningThreadsExecutors(), 0);
  }

  GUM_TEST(StlSimultaneousCalls) {
    std::atomic< std::size_t > nb_threads{0};
    std::vector< std::thread > callers;
    for (int i = 0; i < 6; ++i)
      callers.emplace_back([&nb_threads] {
        for (std::size_t j = 0; j < 200; ++j)
          nb_threads += simultaneousParts_(2 + j % 4);
      });
    for (auto& caller: callers)
      caller.join();
    CHECK_EQ(nb_threads.load(), std::size_t(6 * 50 * (2 + 3 + 4 + 5)));
  }

  GUM_TEST(StlExceptions) {
    using Executor = gum::threadsSTL::ThreadExecutor;
    for (std::size_t failing = 0; failing < 4; ++failing) {
      auto exec = [failing](std::size_t this_thread, std::size_t) {
        if (this_thread == failing) throw std::runtime_error("failure");
      };
      CHECK_THROWS_AS(Executor::execute(4, exec), std::runtime_error);

      // only the parts which succeeded are undone; an exception of undo is not rethrown
      std::vector< int > undone(4, 0);
      auto               undo = [&undone](std::size_t this_thread, std::size_t) {
        undone[this_thread] = 1;
        throw std::logic_error("undo");
      };
      std::vector< int > expected(4, 1);
      expected[failing] = 0;
      CHECK_THROWS_AS(Executor::executeOrUndo(4, exec, undo), std::runtime_error);
      CHECK_EQ(undone, expected);
    }
    CHECK_EQ(Executor::nbRunningThreadsExecutors(), 0);
    CHECK_EQ(simultaneousParts_(4), std::size_t(4));
  }

#ifndef _WIN32
  GUM_TEST(StlExecuteInAForkedProcess) {
    CHECK_EQ(simultaneousParts_(4), std::size_t(4));
    for (int i = 0; i < 5; ++i) {
      const pid_t child = fork();
      if (child == 0) _exit(simultaneousParts_(4) == 4 ? 0 : 1);
      REQUIRE_GT(child, 0);

      int   status = -1;
      pid_t ended  = 0;
      for (int ms = 0; ms < 20000 && ended == 0; ms += 5) {
        ended = waitpid(child, &status, WNOHANG);
        if (ended == 0) std::this_thread::sleep_for(std::chrono::milliseconds(5));
      }
      if (ended == 0) {   // blocked
        kill(child, SIGKILL);
        waitpid(child, &status, 0);
      }
      CHECK_EQ(ended, child);
      CHECK_EQ(status, 0);
      CHECK_EQ(simultaneousParts_(4), std::size_t(4));
    }
  }
#endif

} /* namespace gum_tests */
