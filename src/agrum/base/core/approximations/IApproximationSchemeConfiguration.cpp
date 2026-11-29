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
 * @brief This file contains getters and setters definition for
 * ApproximationSchem settings.
 *
 * @see ApproximationScheme
 *
 * @author Pierre-Henri WUILLEMIN(_at_LIP6)
 */

// To help IDE parsers
#include <agrum/base/core/approximations/IApproximationSchemeConfiguration.h>

namespace gum {
  IApproximationSchemeConfiguration::IApproximationSchemeConfiguration() {
    GUM_CONSTRUCTOR(IApproximationSchemeConfiguration);
  }

  IApproximationSchemeConfiguration::IApproximationSchemeConfiguration(
      const IApproximationSchemeConfiguration& from) :
      onProgress(from.onProgress), onStop(from.onStop) {
    GUM_CONS_CPY(IApproximationSchemeConfiguration);
  }

  IApproximationSchemeConfiguration& IApproximationSchemeConfiguration::operator=(
      const IApproximationSchemeConfiguration& /*from*/) {
    // a listener follows an object, not its value: onProgress and onStop are kept
    return *this;
  }

  IApproximationSchemeConfiguration::~IApproximationSchemeConfiguration() {
    GUM_DESTRUCTOR(IApproximationSchemeConfiguration);
  }

  std::string IApproximationSchemeConfiguration::messageApproximationScheme() const {
    switch (stateApproximationScheme()) {
      case ApproximationSchemeSTATE::Continue : return "in progress";

      case ApproximationSchemeSTATE::Epsilon :
        return std::format("stopped with epsilon={}", epsilon());

      case ApproximationSchemeSTATE::Rate :
        return std::format("stopped with rate={}", minEpsilonRate());

      case ApproximationSchemeSTATE::Limit :
        return std::format("stopped with max iteration={}", maxIter());

      case ApproximationSchemeSTATE::TimeLimit :
        return std::format("stopped with timeout={}", maxTime());

      case ApproximationSchemeSTATE::Stopped : return "stopped on request";

      case ApproximationSchemeSTATE::Undefined : return "undefined state";
    }
    return {};
  }
}   // namespace gum

#ifdef GUM_NO_INLINE
#  include <agrum/base/core/approximations/IApproximationSchemeConfiguration_inl.h>
#endif
