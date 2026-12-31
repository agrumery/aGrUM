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
 * @brief A class to execute several threads by exploiting std::thread
 * @author Christophe GONZALES and Pierre-Henri WUILLEMIN
 */

#include <chrono>
#include <condition_variable>
#include <list>
#include <mutex>
#include <thread>

#include <agrum/base/core/threads/threadExecutorSTL.h>

#ifndef _WIN32
#  include <pthread.h>
#endif

namespace gum {

  namespace threadsSTL {

    namespace {

      /// how long an idle thread waits for a new part before stopping
      constexpr std::chrono::seconds MAX_IDLE_TIME{1};

      /// the parts of one call given to the threads of the pool
      struct Team {
        const std::function< void(std::size_t) >& part;
        std::size_t                               nb_running;
        std::mutex                                mutex{};
        std::condition_variable                   finished{};

        void run(std::size_t index) {
          part(index);
          // notify with the lock: the team is destroyed as soon as wait() returns
          std::lock_guard< std::mutex > lock(mutex);
          if (--nb_running == 0) finished.notify_one();
        }

        void wait() {
          std::unique_lock< std::mutex > lock(mutex);
          finished.wait(lock, [this] { return nb_running == 0; });
        }
      };

      /// a thread executing one part after the other
      class Worker {
        public:
        Worker() : _thread_([this] { _loop_(); }) {}

        Worker(const Worker&)            = delete;
        Worker& operator=(const Worker&) = delete;

        void start(Team& team, std::size_t index) {
          {
            std::lock_guard< std::mutex > lock(_mutex_);
            _team_  = &team;
            _index_ = index;
          }
          _wake_up_.notify_one();
        }

        void stop() {
          {
            std::lock_guard< std::mutex > lock(_mutex_);
            _stopped_ = true;
          }
          _wake_up_.notify_one();
          _thread_.join();
        }

        void detach() { _thread_.detach(); }

        private:
        std::mutex              _mutex_;
        std::condition_variable _wake_up_;
        Team*                   _team_{nullptr};
        std::size_t             _index_{0};
        bool                    _stopped_{false};
        std::thread             _thread_;   // the last attribute: it uses the other ones

        void _loop_();
      };

      /// the idle threads
      class WorkerPool {
        public:
        /// never destroyed: a thread may still use it when the program ends
        static WorkerPool& instance() {
          static WorkerPool* pool = new WorkerPool();
          return *pool;
        }

        /// takes idle threads out of the pool, creating the missing ones
        std::list< Worker > borrow(std::size_t nb) {
          std::list< Worker > workers;
          {
            std::lock_guard< std::mutex > lock(_mutex_);
            while (workers.size() < nb && !_idle_.empty())
              workers.splice(workers.end(), _idle_, _idle_.begin());
          }
          try {
            while (workers.size() < nb)
              workers.emplace_back();
          } catch (...) {
            giveBack(workers);
            throw;
          }
          return workers;
        }

        /// the last threads used are the first ones borrowed: the other ones can stop
        void giveBack(std::list< Worker >& workers) {
          std::lock_guard< std::mutex > lock(_mutex_);
          _idle_.splice(_idle_.begin(), workers);
        }

        /// destroys an idle worker whose thread is ending; false if it has just been borrowed
        bool remove(const Worker* worker) {
          std::list< Worker >           removed;
          std::lock_guard< std::mutex > lock(_mutex_);
          for (auto it = _idle_.begin(); it != _idle_.end(); ++it) {
            if (&*it == worker) {
              it->detach();
              removed.splice(removed.begin(), _idle_, it);
              return true;
            }
          }
          return false;
        }

        private:
        std::mutex          _mutex_;
        std::list< Worker > _idle_;

        WorkerPool() {
#ifndef _WIN32
          // the threads do not exist in the child process
          pthread_atfork([] { instance()._lockWithoutIdle_(); },
                         [] { instance()._mutex_.unlock(); },
                         [] { instance()._mutex_.unlock(); });
#endif
        }

        /// stops the idle threads and keeps the pool locked
        void _lockWithoutIdle_() {
          _mutex_.lock();
          while (!_idle_.empty()) {
            std::list< Worker > stopped;
            stopped.swap(_idle_);
            // a thread which is stopping by itself needs the mutex
            _mutex_.unlock();
            for (auto& worker: stopped)
              worker.stop();
            _mutex_.lock();
          }
        }
      };

      void Worker::_loop_() {
        std::unique_lock< std::mutex > lock(_mutex_);
        while (true) {
          const bool woken_up = _wake_up_.wait_for(lock, MAX_IDLE_TIME, [this] {
            return _team_ != nullptr || _stopped_;
          });
          if (_stopped_) return;

          if (woken_up) {
            Team&             team  = *_team_;
            const std::size_t index = _index_;
            _team_                  = nullptr;
            lock.unlock();
            team.run(index);
          } else {
            lock.unlock();
            // if removed, *this does not exist anymore
            if (WorkerPool::instance().remove(this)) return;
          }
          lock.lock();
        }
      }

    }   // namespace

    // runs the parts simultaneously and waits for their end
    void ThreadExecutor::_runParts_(std::size_t                               nb_threads,
                                    const std::function< void(std::size_t) >& part) {
      auto& pool    = WorkerPool::instance();
      auto  workers = pool.borrow(nb_threads - 1);

      // indicate that we start a new threadExecutor
      ++nbRunningThreadsExecutors_;

      Team        team{part, nb_threads - 1};
      std::size_t index = 0;
      for (auto& worker: workers)
        worker.start(team, ++index);
      part(0);
      team.wait();

      --nbRunningThreadsExecutors_;

      pool.giveBack(workers);
    }

  } /* namespace threadsSTL */

} /* namespace gum */
