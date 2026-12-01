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
 * @brief Implementation of the templates of the variables in the GUM formats.
 *
 * @author Pierre-Henri WUILLEMIN(_at_LIP6)
 */

#pragma once

#include <agrum/base/core/exceptions.h>
#include <agrum/base/io/GumJson.h>
#include <agrum/base/io/GumVariableJson.h>
#include <agrum/base/variables/allDiscreteVariables.h>

namespace gum::detail {
  template < GUM_Numeric GUM_SCALAR >
  nlohmann::ordered_json variableToGumJson(const DiscreteVariable& var,
                                           std::string_view        default_domain) {
    // the fast syntax never gives a description: a variable with one is an object
    if (var.description().empty()) {
      const auto fast = var.toFast();
      try {
        if (isSameVariable(*fastVariable< GUM_SCALAR >(fast, default_domain), var)) return fast;
      } catch (const Exception&) {
        // the fast syntax cannot read this string back: the object
      }
    }
    return variableToGumObject(var);
  }

  template < GUM_Numeric GUM_SCALAR >
  nlohmann::ordered_json variableOfGumDocument(const DiscreteVariable& var,
                                               nlohmann::ordered_json& document,
                                               std::string_view        default_domain) {
    auto variable = variableToGumJson< GUM_SCALAR >(var, default_domain);
    if (variable.is_object()) document["GumJsonVersion"] = GUM_JSON_VERSION_WITH_OBJECTS;
    return variable;
  }

  template < GUM_Numeric GUM_SCALAR >
  std::unique_ptr< DiscreteVariable > variableFromGumJson(const nlohmann::json& element,
                                                          bool                  withObjects,
                                                          std::string_view      default_domain) {
    if (element.is_string())
      return fastVariable< GUM_SCALAR >(element.get< std::string >(), default_domain);
    if (element.is_object() && !withObjects)
      GUM_ERROR(
          InvalidArgument,
          "A variable is an object in a document of a version older than 2.0: " << element.dump())

    auto var = variableFromGumObjectButTicks(element);
    if (var != nullptr) return var;

    const auto                ticks = ticksOfGumObject(element);
    std::vector< GUM_SCALAR > scalarTicks;
    scalarTicks.reserve(ticks.size());
    for (const auto tick: ticks)
      scalarTicks.push_back(static_cast< GUM_SCALAR >(tick));
    const bool empirical = element.value("empirical", false);
    return std::make_unique< DiscretizedVariable< GUM_SCALAR > >(
        element["name"].get< std::string >(),
        element.value("description", ""),
        scalarTicks,
        empirical);
  }
}   // namespace gum::detail
