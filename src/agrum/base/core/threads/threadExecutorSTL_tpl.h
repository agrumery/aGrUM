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
 * @brief A class to execute several threads by exploiting std::thread
 * @author Christophe GONZALES and Pierre-Henri WUILLEMIN
 */
#include <algorithm>
#include <exception>
#include <utility>
#include <vector>

#include <agrum/base/core/threads/threadExecutorSTL.h>

#ifndef DOXYGEN_SHOULD_SKIP_THIS


namespace gum {

  namespace threadsSTL {

    /// executes a function using several threads
    template < typename FUNCTION, typename... ARGS >
    void ThreadExecutor::execute(std::size_t nb_threads, FUNCTION exec_func, ARGS&&... func_args) {
      if (nb_threads <= 1) {
        exec_func(0, 1, std::forward< ARGS >(func_args)...);
      } else {
        // the exceptions raised by the threads
        std::vector< std::exception_ptr > func_exceptions(nb_threads, nullptr);

        _runParts_(nb_threads, [&](std::size_t this_thread) -> void {
          try {
            exec_func(this_thread, nb_threads, func_args...);
          } catch (...) { func_exceptions[this_thread] = std::current_exception(); }
        });

        // now, check if one exception has been raised
        for (const auto& exc: func_exceptions) {
          if (exc != nullptr) { std::rethrow_exception(exc); }
        }
      }
    }

    /// executes in parallel a function and undoes it if exceptions are raised
    template < typename FUNC1, typename FUNC2, typename... ARGS >
    void ThreadExecutor::executeOrUndo(std::size_t nb_threads,
                                       FUNC1       exec_func,
                                       FUNC2       undo_func,
                                       ARGS&&... func_args) {
      if (nb_threads <= 1) {
        // the arguments are given to both functions: they cannot be moved into the first one
        try {
          exec_func(0, 1, func_args...);
        } catch (...) {
          undo_func(0, 1, func_args...);
          throw;
        }
      } else {
        // the exceptions raised by the threads
        std::vector< std::exception_ptr > func_exceptions(nb_threads, nullptr);

        _runParts_(nb_threads, [&](std::size_t this_thread) -> void {
          try {
            exec_func(this_thread, nb_threads, func_args...);
          } catch (...) { func_exceptions[this_thread] = std::current_exception(); }
        });

        const auto first_exception
            = std::ranges::find_if(func_exceptions, [](const auto& exc) { return exc != nullptr; });
        if (first_exception == func_exceptions.end()) return;

        // we just need to repair the threads that did not raise exceptions
        _runParts_(nb_threads, [&](std::size_t this_thread) -> void {
          if (func_exceptions[this_thread] != nullptr) return;
          try {
            undo_func(this_thread, nb_threads, func_args...);
          } catch (...) {}   // the exception rethrown is that of exec_func
        });

        std::rethrow_exception(*first_exception);
      }
    }

  } /* namespace threadsSTL */

} /* namespace gum */

#endif /* DOXYGEN_SHOULD_SKIP_THIS */
