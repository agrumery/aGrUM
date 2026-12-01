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
 * @brief A discrete variable in the GUM formats (jgum, bgum): a fast syntax string or a JSON
 * object.
 *
 * A variable is written as its fast syntax (gum::DiscreteVariable::toFast) when gum::fastVariable
 * reads this string back exactly (class, name, domain in its order, empty description), and as a
 * JSON object otherwise, which names its class explicitly:
 *
 * @code
 * {"name": "A", "type": "labelized", "description": "", "labels": ["10", "9"]}
 * {"name": "B", "type": "range", "description": "", "min": 3, "max": 7}
 * {"name": "C", "type": "integer", "description": "", "values": [1, 5, 9]}
 * {"name": "D", "type": "numerical", "description": "", "values": [0.5, 1.25, 3.0]}
 * {"name": "E", "type": "discretized", "ticks": [1.5, 2.5, 5], "empirical": true}
 * @endcode
 *
 * In the object, "description" and "empirical" may be omitted (empty, false); the values and the
 * ticks are strictly increasing (they are not sorted when read). A document of the GUM format with
 * an object is of version 2.0.
 *
 * @author Pierre-Henri WUILLEMIN(_at_LIP6)
 */

#ifndef GUM_GUM_VARIABLE_JSON_H
#define GUM_GUM_VARIABLE_JSON_H

#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include <agrum/config.h>

#include <agrum/base/variables/discreteVariable.h>

#include <agrum/base/external/json/json.hpp>

namespace gum::detail {
  /**
   * The JSON object of a variable (see the file description), whatever its fast syntax.
   *
   * @param var The variable (labelized, range, integer, numerical or discretized).
   * @return    The JSON object.
   * @throw OperationNotAllowed if @p var is of another class.
   */
  GUM_SHARED_PUBLIC nlohmann::ordered_json variableToGumObject(const DiscreteVariable& var);

  /**
   * Whether two variables are the same: class, name, domain in its order (values, bounds, ticks,
   * empirical flag) and description.
   *
   * Unlike DiscreteVariable::operator==, the ticks of two discretized variables are compared as
   * doubles, whatever their types.
   */
  GUM_SHARED_PUBLIC bool isSameVariable(const DiscreteVariable& a, const DiscreteVariable& b);

  /**
   * A variable given as a JSON object (see the file description), checked; for a discretized
   * variable, only checked: its ticks have the type of the model (see ticksOfGumObject).
   *
   * @param object The JSON object.
   * @return       The variable, or nullptr if it is a discretized variable.
   * @throw InvalidArgument if @p object is malformed: not an object, unknown or missing key,
   * unknown type, value of a wrong JSON type, empty domain, values not in increasing order.
   * @throw DuplicateElement if a label or a value appears twice.
   */
  GUM_SHARED_PUBLIC std::unique_ptr< DiscreteVariable >
                    variableFromGumObjectButTicks(const nlohmann::json& object);

  /**
   * The ticks of a discretized variable given as a JSON object (key "ticks"), checked.
   *
   * @throw InvalidArgument if they are missing, empty, not numbers or not in increasing order.
   * @throw DuplicateElement if a tick appears twice.
   */
  GUM_SHARED_PUBLIC std::vector< double > ticksOfGumObject(const nlohmann::json& object);

  /**
   * A variable in the GUM format: its fast syntax if gum::fastVariable< GUM_SCALAR > reads it back
   * exactly (see gum::detail::isSameVariable), its JSON object otherwise.
   *
   * @param var            The variable.
   * @param default_domain The default domain with which the reader will read the fast syntax
   *                       ("[1]" for the utility nodes, which have one state).
   * @return               A JSON string or a JSON object.
   */
  template < GUM_Numeric GUM_SCALAR >
  nlohmann::ordered_json variableToGumJson(const DiscreteVariable& var,
                                           std::string_view        default_domain = "[2]");

  /**
   * A variable of a GUM document of a graphical model (see gum::detail::variableToGumJson): sets
   * the version of the document to gum::detail::GUM_JSON_VERSION_WITH_OBJECTS if it is an object.
   *
   * @param var            The variable.
   * @param document       The GUM document, with its key "GumJsonVersion".
   * @param default_domain See gum::detail::variableToGumJson.
   * @return               A JSON string or a JSON object.
   */
  template < GUM_Numeric GUM_SCALAR >
  nlohmann::ordered_json variableOfGumDocument(const DiscreteVariable& var,
                                               nlohmann::ordered_json& document,
                                               std::string_view        default_domain = "[2]");

  /**
   * A variable read from the GUM format: a fast syntax string or a JSON object.
   *
   * @param element        The JSON string or object.
   * @param withObjects    Whether @p element may be an object (a document of version 2.0, see
   *                       gum::detail::variablesMayBeObjects).
   * @param default_domain The default domain of a fast syntax string (see gum::fastVariable).
   * @return               The variable (the ticks of a discretized variable of type GUM_SCALAR).
   * @throw InvalidArgument if @p element is neither a string nor an object, is an object when
   *        @p withObjects is false, or is malformed.
   * @throw DuplicateElement if a label, a value or a tick appears twice.
   * @throw DefaultInLabel if a tick is infinite in GUM_SCALAR (a double beyond the range of float).
   */
  template < GUM_Numeric GUM_SCALAR >
  std::unique_ptr< DiscreteVariable > variableFromGumJson(const nlohmann::json& element,
                                                          bool                  withObjects,
                                                          std::string_view default_domain = "[2]");

  /**
   * gum::detail::variableToGumJson< double > as a JSON text: the storage of a variable by the
   * models of pyAgrum which are not written in the GUM format (CTBN).
   */
  GUM_SHARED_PUBLIC std::string variableToGumJsonText(const DiscreteVariable& var);

  /**
   * gum::detail::variableFromGumJson< double > of a JSON text (written by variableToGumJsonText).
   *
   * @throw IOError if @p text is not a JSON text.
   * @throw InvalidArgument if it is neither a string nor an object, or is malformed.
   * @throw DuplicateElement if a label, a value or a tick appears twice.
   */
  GUM_SHARED_PUBLIC std::unique_ptr< DiscreteVariable >
                    variableFromGumJsonText(std::string_view text);
}   // namespace gum::detail

#include <agrum/base/io/GumVariableJson_tpl.h>

#endif   // GUM_GUM_VARIABLE_JSON_H
