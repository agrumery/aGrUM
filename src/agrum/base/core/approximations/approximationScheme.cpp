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
 * @brief Outlined implementatioh of gum::ApproximationSettings.
 *
 * ApproximationSettings provides as well 2 signals :
 *   - onProgress(int pourcent,double error)
 *   - onStop(const std::string& message)
 * @see gum::ApproximationListener for dedicated listener.
 *
 * @author Pierre-Henri WUILLEMIN(_at_LIP6)
 */

#include <cstdint>

#include <agrum/base/core/approximations/approximationScheme.h>
#include <agrum/base/core/configuration/configuration.h>

namespace gum {

  ApproximationScheme::ApproximationScheme() :
      ApproximationScheme(Configuration::instance().typed< bool >("approximation", "verbosity")) {}

  ApproximationScheme::ApproximationScheme(bool verbosity) :
      current_state_(ApproximationSchemeSTATE::Undefined), eps_(0.), enabled_eps_(true),
      min_rate_eps_(0.), enabled_min_rate_eps_(true), max_time_(1.), enabled_max_time_(false),
      max_iter_(static_cast< Size >(1)), enabled_max_iter_(true), burn_in_(static_cast< Size >(0)),
      period_size_(static_cast< Size >(1)), verbosity_(verbosity) {
    // the verbosity is the argument, the other parameters come from the configuration
    setFromConfiguration_("approximation", true, false);
    // the timeout is read (and checked) but stays disabled until the user asks for it
    disableMaxTime();

    // after the reading of the configuration, which may throw: the destructor is not called if the
    // constructor throws, so that GUM_CONSTRUCTOR would unbalance the counters of the debug mode
    GUM_CONSTRUCTOR(ApproximationScheme);
  }

  ApproximationScheme::ApproximationScheme(const ApproximationScheme& from) :
      IApproximationSchemeConfiguration(from), current_epsilon_(from.current_epsilon_),
      last_epsilon_(from.last_epsilon_), current_rate_(from.current_rate_),
      current_step_(from.current_step_), timer_(from.timer_), current_state_(from.current_state_),
      history_(from.history_), eps_(from.eps_), enabled_eps_(from.enabled_eps_),
      min_rate_eps_(from.min_rate_eps_), enabled_min_rate_eps_(from.enabled_min_rate_eps_),
      max_time_(from.max_time_), enabled_max_time_(from.enabled_max_time_),
      max_iter_(from.max_iter_), enabled_max_iter_(from.enabled_max_iter_), burn_in_(from.burn_in_),
      period_size_(from.period_size_), verbosity_(from.verbosity_) {
    GUM_CONS_CPY(ApproximationScheme);
  }

  Size ApproximationScheme::sizeFromConfiguration_(const std::string& section,
                                                   const std::string& key) {
    const auto value = Configuration::instance().typed< std::int64_t >(section, key);
    if (value < 0) {
      GUM_ERROR(OutOfBounds,
                "The key " << section << "." << key
                           << " of the configuration must not be negative.")
    }
    return static_cast< Size >(value);
  }

  void ApproximationScheme::setFromConfiguration_(const std::string& section,
                                                  bool               withMaxTime,
                                                  bool               withVerbosity) {
    const auto& conf = Configuration::instance();

    setEpsilon(conf.typed< double >(section, "epsilon"));
    setMinEpsilonRate(conf.typed< double >(section, "minEpsilonRate"));
    setMaxIter(sizeFromConfiguration_(section, "maxIter"));
    setPeriodSize(sizeFromConfiguration_(section, "periodSize"));
    if (withVerbosity) setVerbosity(conf.typed< bool >(section, "verbosity"));
    if (withMaxTime) setMaxTime(conf.typed< double >(section, "maxTime"));
  }

  ApproximationScheme::~ApproximationScheme() { GUM_DESTRUCTOR(ApproximationScheme); }

  void ApproximationScheme::onApproximationSchemeChanged_() {}

  bool ApproximationScheme::continueApproximationScheme(double error) {
    // For coherence, we fix the time used in the method

    double timer_step = timer_.step();

    const bool period_start = startOfPeriod();

    // before any stop: the history has an entry for the last period, whatever the stop
    if (period_start && verbosity() && current_state_ == ApproximationSchemeSTATE::Continue) {
      history_.push_back(error);
    }

    if (enabled_max_time_) {
      if (timer_step > max_time_) {
        stopScheme_(ApproximationSchemeSTATE::TimeLimit);
        return false;
      }
    }

    // the limits on the time and on the number of iterations are checked at every iteration, the
    // other criteria only at the start of a period
    if (enabled_max_iter_) {
      if (current_step_ >= max_iter_) {
        stopScheme_(ApproximationSchemeSTATE::Limit);
        return false;
      }
    }

    if (!period_start) { return true; }

    if (current_state_ != ApproximationSchemeSTATE::Continue) {
      GUM_ERROR(
          OperationNotAllowed,
          "state of the approximation scheme is not correct : " << messageApproximationScheme());
    }

    last_epsilon_    = current_epsilon_;
    current_epsilon_ = error;   // eps rate isEnabled needs it so affectation was
    // moved from eps isEnabled below

    if (enabled_eps_) {
      if (current_epsilon_ <= eps_) {
        stopScheme_(ApproximationSchemeSTATE::Epsilon);
        return false;
      }
    }

    if (last_epsilon_ >= 0.) {
      if (current_epsilon_ > .0) {
        // ! current_epsilon_ can be 0. AND epsilon
        // isEnabled can be disabled !
        current_rate_ = std::fabs((current_epsilon_ - last_epsilon_) / current_epsilon_);
      }
      // limit with current eps ---> 0 is | 1 - ( last_eps / 0 ) | --->
      // infinity the else means a return false if we isEnabled the rate below,
      // as we would have returned false if epsilon isEnabled was enabled
      else {
        current_rate_ = min_rate_eps_;
      }

      if (enabled_min_rate_eps_) {
        if (current_rate_ <= min_rate_eps_) {
          stopScheme_(ApproximationSchemeSTATE::Rate);
          return false;
        }
      }
    }

    if (stateApproximationScheme() == ApproximationSchemeSTATE::Continue) {
      if (onProgress.hasListener()) {
        GUM_EMIT3(onProgress, current_step_, current_epsilon_, timer_step);
      }

      return true;
    } else {
      return false;
    }
  }
}   // namespace gum

#ifdef GUM_NO_INLINE
#  include <agrum/base/core/approximations/approximationScheme_inl.h>
#endif
