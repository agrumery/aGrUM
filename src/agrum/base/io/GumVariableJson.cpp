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
 * @brief Implementation of the variables in the GUM formats.
 *
 * @author Pierre-Henri WUILLEMIN(_at_LIP6)
 */

#include <algorithm>
#include <initializer_list>
#include <limits>
#include <string>

#include <agrum/base/core/exceptions.h>
#include <agrum/base/io/GumJson.h>
#include <agrum/base/io/GumVariableJson.h>
#include <agrum/base/variables/allDiscreteVariables.h>

namespace gum::detail {
  namespace {
    using json         = nlohmann::json;
    using ordered_json = nlohmann::ordered_json;

    /// the name of a class of variable in the JSON object
    const char* typeName(VarType type) {
      switch (type) {
        case VarType::LABELIZED : return "labelized";
        case VarType::RANGE : return "range";
        case VarType::INTEGER : return "integer";
        case VarType::NUMERICAL : return "numerical";
        case VarType::DISCRETIZED : return "discretized";
        default : return nullptr;
      }
    }

    /// the name of the variable of a JSON object, for the error messages
    std::string nameForMessages(const json& object) {
      if (object.is_object() && object.contains("name") && object["name"].is_string())
        return "'" + object["name"].get< std::string >() + "'";
      return object.dump();
    }

    /// the strictly increasing values of a key of a JSON object (values or ticks), each read by
    /// read
    template < typename T, typename READ >
    std::vector< T > increasingValues(const json& object, const char* key, READ read) {
      const auto& array = object[key];   // a key of object: checked by checkKeys
      if (!array.is_array() || array.empty())
        GUM_ERROR(InvalidArgument,
                  "'" << key << "' of variable " << nameForMessages(object)
                      << " is not a non-empty array")
      std::vector< T > values;
      values.reserve(array.size());
      for (const auto& value: array) {
        values.push_back(read(value));
        if (values.size() > 1) {
          const auto previous = values[values.size() - 2];
          if (values.back() == previous)
            GUM_ERROR(DuplicateElement,
                      "'" << key << "' of variable " << nameForMessages(object) << " has "
                          << value.dump() << " twice")
          if (values.back() < previous)
            GUM_ERROR(InvalidArgument,
                      "'" << key << "' of variable " << nameForMessages(object)
                          << " are not in increasing order")
        }
      }
      return values;
    }

    /// the strictly increasing numbers of a key of a JSON object (values or ticks)
    std::vector< double > increasingNumbers(const json& object, const char* key) {
      return increasingValues< double >(object, key, [&object, key](const json& value) {
        if (!value.is_number())
          GUM_ERROR(InvalidArgument,
                    "'" << key << "' of variable " << nameForMessages(object) << " has "
                        << value.dump() << ", not a number")
        return value.get< double >();
      });
    }

    /// an integer of a JSON value, in the range of INT
    template < typename INT >
    INT integerOf(const json& value, const json& object, const char* key) {
      if (!value.is_number_integer())
        GUM_ERROR(InvalidArgument,
                  "'" << key << "' of variable " << nameForMessages(object) << " has "
                      << value.dump() << ", not an integer")
      if (value.is_number_unsigned()) {
        if (value.get< std::uint64_t >()
            > static_cast< std::uint64_t >(std::numeric_limits< INT >::max()))
          GUM_ERROR(InvalidArgument,
                    "'" << key << "' of variable " << nameForMessages(object) << " has "
                        << value.dump() << ", out of range")
        return static_cast< INT >(value.get< std::uint64_t >());
      }
      const auto v = value.get< std::int64_t >();
      if (v < std::numeric_limits< INT >::min() || v > std::numeric_limits< INT >::max())
        GUM_ERROR(InvalidArgument,
                  "'" << key << "' of variable " << nameForMessages(object) << " has "
                      << value.dump() << ", out of range")
      return static_cast< INT >(v);
    }

    /// the keys of the object: "name", "type", optional "description", and the keys of the type
    void checkKeys(const json&                               object,
                   std::initializer_list< std::string_view > domainKeys,
                   bool                                      empirical) {
      for (const auto key: domainKeys)
        if (!object.contains(std::string(key)))
          GUM_ERROR(InvalidArgument,
                    "Variable " << nameForMessages(object) << ": missing '" << key << "'")
      for (const auto& [key, value]: object.items()) {
        if (key == "name" || key == "type" || key == "description"
            || std::ranges::find(domainKeys, key) != domainKeys.end())
          continue;
        if (empirical && key == "empirical") continue;
        GUM_ERROR(InvalidArgument,
                  "Variable " << nameForMessages(object) << ": unknown key '" << key << "'")
      }
    }
  }   // namespace

  ordered_json variableToGumObject(const DiscreteVariable& var) {
    const auto type = typeName(var.varType());
    if (type == nullptr)
      GUM_ERROR(OperationNotAllowed,
                "Variable '" << var.name() << "' cannot be written in the GUM format")

    ordered_json object;
    object["name"]        = var.name();
    object["type"]        = type;
    object["description"] = var.description();
    switch (var.varType()) {
      case VarType::LABELIZED : {
        auto labels = ordered_json::array();
        for (Idx i = 0; i < var.domainSize(); ++i)
          labels.push_back(var.label(i));
        object["labels"] = std::move(labels);
        break;
      }
      case VarType::RANGE : {
        const auto& range = static_cast< const RangeVariable& >(var);
        object["min"]     = range.minVal();
        object["max"]     = range.maxVal();
        break;
      }
      case VarType::INTEGER :
        object["values"] = static_cast< const IntegerVariable& >(var).integerDomain();
        break;
      case VarType::NUMERICAL :
        object["values"] = static_cast< const NumericalDiscreteVariable& >(var).numericalDomain();
        break;
      default : {   // DISCRETIZED
        const auto& discretized = static_cast< const IDiscretizedVariable& >(var);
        object["ticks"]         = discretized.ticksAsDoubles();
        object["empirical"]     = discretized.isEmpirical();
      }
    }
    return object;
  }

  bool isSameVariable(const DiscreteVariable& a, const DiscreteVariable& b) {
    if (a.varType() != b.varType() || a.name() != b.name() || a.description() != b.description()
        || a.domainSize() != b.domainSize())
      return false;
    switch (a.varType()) {
      case VarType::LABELIZED :
        for (Idx i = 0; i < a.domainSize(); ++i)
          if (a.label(i) != b.label(i)) return false;
        return true;
      case VarType::RANGE :
        return static_cast< const RangeVariable& >(a).minVal()
            == static_cast< const RangeVariable& >(b).minVal();
      case VarType::INTEGER :
        return static_cast< const IntegerVariable& >(a).integerDomain()
            == static_cast< const IntegerVariable& >(b).integerDomain();
      case VarType::NUMERICAL :
        return static_cast< const NumericalDiscreteVariable& >(a).numericalDomain()
            == static_cast< const NumericalDiscreteVariable& >(b).numericalDomain();
      case VarType::DISCRETIZED : {
        const auto& da = static_cast< const IDiscretizedVariable& >(a);
        const auto& db = static_cast< const IDiscretizedVariable& >(b);
        return da.isEmpirical() == db.isEmpirical() && da.ticksAsDoubles() == db.ticksAsDoubles();
      }
      default : return false;
    }
  }

  std::unique_ptr< DiscreteVariable > variableFromGumObjectButTicks(const json& object) {
    if (!object.is_object())
      GUM_ERROR(InvalidArgument, "A variable is a string or an object, not " << object.dump())
    if (!object.contains("name") || !object["name"].is_string())
      GUM_ERROR(InvalidArgument, "Variable " << object.dump() << ": missing 'name' (a string)")
    if (!object.contains("type") || !object["type"].is_string())
      GUM_ERROR(InvalidArgument,
                "Variable " << nameForMessages(object) << ": missing 'type' (a string)")
    if (object.contains("description") && !object["description"].is_string())
      GUM_ERROR(InvalidArgument,
                "Variable " << nameForMessages(object) << ": 'description' is not a string")

    const auto name        = object["name"].get< std::string >();
    const auto type        = object["type"].get< std::string >();
    const auto description = object.value("description", std::string());

    if (type == "labelized") {
      checkKeys(object, {"labels"}, false);
      const auto& array = object["labels"];
      if (!array.is_array() || array.empty())
        GUM_ERROR(InvalidArgument,
                  "'labels' of variable " << nameForMessages(object) << " is not a non-empty array")
      std::vector< std::string > labels;
      labels.reserve(array.size());
      for (const auto& label: array) {
        if (!label.is_string())
          GUM_ERROR(InvalidArgument,
                    "'labels' of variable " << nameForMessages(object) << " has " << label.dump()
                                            << ", not a string")
        labels.push_back(label.get< std::string >());
      }
      return std::make_unique< LabelizedVariable >(name, description, labels);
    }
    if (type == "range") {
      checkKeys(object, {"min", "max"}, false);
      const auto min = integerOf< long >(object["min"], object, "min");
      const auto max = integerOf< long >(object["max"], object, "max");
      if (max < min)
        GUM_ERROR(InvalidArgument,
                  "Variable " << nameForMessages(object) << ": 'max' is lower than 'min'")
      return std::make_unique< RangeVariable >(name, description, min, max);
    }
    if (type == "integer") {
      checkKeys(object, {"values"}, false);
      const auto values = increasingValues< int >(object, "values", [&object](const json& value) {
        return integerOf< int >(value, object, "values");
      });
      return std::make_unique< IntegerVariable >(name, description, values);
    }
    if (type == "numerical") {
      checkKeys(object, {"values"}, false);
      return std::make_unique< NumericalDiscreteVariable >(name,
                                                           description,
                                                           increasingNumbers(object, "values"));
    }
    if (type == "discretized") {
      checkKeys(object, {"ticks"}, true);
      if (object.contains("empirical") && !object["empirical"].is_boolean())
        GUM_ERROR(InvalidArgument,
                  "Variable " << nameForMessages(object) << ": 'empirical' is not a boolean")
      return nullptr;   // the ticks have the type of the model
    }
    GUM_ERROR(InvalidArgument,
              "Variable " << nameForMessages(object) << ": unknown type '" << type << "'")
  }

  std::vector< double > ticksOfGumObject(const json& object) {
    return increasingNumbers(object, "ticks");
  }

  std::string variableToGumJsonText(const DiscreteVariable& var) {
    return variableToGumJson< double >(var).dump();
  }

  std::unique_ptr< DiscreteVariable > variableFromGumJsonText(std::string_view text) {
    return variableFromGumJson< double >(parseGumText(text), true);
  }
}   // namespace gum::detail
