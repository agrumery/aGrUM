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


/** @file
 * @brief The inlined implementation of DBCells
 *
 * @author Christophe GONZALES(_at_AMU) and Pierre-Henri WUILLEMIN(_at_LIP6)
 */

#include <agrum/base/database/DBCell.h>   // to ease IDE parser
#ifndef DOXYGEN_SHOULD_SKIP_THIS

#  include <agrum/base/database/DBCell.h>

namespace gum {

  namespace learning {

    /// default constructor
    INLINE DBCell::DBCell() : _val_index_(0) {
      GUM_CONSTRUCTOR(DBCell);
      ;
    }

    /// constructor for a real number
    INLINE DBCell::DBCell(const float nb) : _type_(DBCell::EltType::REAL), _val_real_(nb) {
      GUM_CONSTRUCTOR(DBCell);
    }

    /// constructor for an integer number
    INLINE DBCell::DBCell(const int nb) : _type_(DBCell::EltType::INTEGER), _val_integer_(nb) {
      GUM_CONSTRUCTOR(DBCell);
    }

    /// constructor for a string
    INLINE DBCell::DBCell(const std::string& str) : _type_(DBCell::EltType::STRING) {
      // store the string into the static list of strings
      if (!_strings_().existsFirst(str)) {
        _strings_().insert(str, _string_max_index_);
        _val_index_ = _string_max_index_;
        ++_string_max_index_;
      } else {
        _val_index_ = _strings_().second(str);
      }

      GUM_CONSTRUCTOR(DBCell);
    }

    /// copy constructor
    INLINE DBCell::DBCell(const DBCell& from) : _type_(from._type_) {
      std::memcpy(&_val_index_, &(from._val_index_), sizeof(UnionType));

      // for debugging
      GUM_CONS_CPY(DBCell);
    }

    /// move constructor
    INLINE DBCell::DBCell(DBCell&& from) : _type_(from._type_) {
      std::memcpy(&_val_index_, &(from._val_index_), sizeof(UnionType));

      // for debugging
      GUM_CONS_MOV(DBCell);
    }

    /// destructor
    INLINE DBCell::~DBCell() {
      GUM_DESTRUCTOR(DBCell);
      ;
    }

    /// copy operator
    INLINE DBCell& DBCell::operator=(const DBCell& from) {
      if (this != &from) {
        _type_ = from._type_;
        std::memcpy(&_val_index_, &(from._val_index_), sizeof(UnionType));
      }

      return *this;
    }

    /// move operator
    INLINE DBCell& DBCell::operator=(DBCell&& from) {
      if (this != &from) {
        _type_ = from._type_;
        std::memcpy(&_val_index_, &(from._val_index_), sizeof(UnionType));
      }

      return *this;
    }

    /// assignment operator
    INLINE DBCell& DBCell::operator=(const float x) {
      _type_     = EltType::REAL;
      _val_real_ = x;
      return *this;
    }

    /// assignment operator
    INLINE DBCell& DBCell::operator=(const int x) {
      _type_        = EltType::INTEGER;
      _val_integer_ = x;
      return *this;
    }

    /// assignment operator
    INLINE DBCell& DBCell::operator=(const std::string& str) {
      if (!_strings_().existsFirst(str)) {
        _strings_().insert(str, _string_max_index_);
        _val_index_ = _string_max_index_;
        ++_string_max_index_;
      } else {
        _val_index_ = _strings_().second(str);
      }
      _type_ = EltType::STRING;

      return *this;
    }

    /// test of equality
    INLINE bool DBCell::operator==(const DBCell& from) const {
      return (_type_ == from._type_)
          && ((_type_ == EltType::MISSING)
              || ((_type_ == EltType::REAL) && (_val_real_ == from._val_real_))
              || (_val_integer_ == from._val_integer_));
    }

    /// returns the current type of the DBCell
    INLINE DBCell::EltType DBCell::type() const noexcept { return _type_; }

    /// returns the DBcell as a float
    INLINE float DBCell::real() const {
      if (_type_ == EltType::REAL) return _val_real_;
      else GUM_ERROR(TypeError, _typeErrorMsg_("a real number"))
    }

    /// sets the content of the DBCell
    INLINE void DBCell::setReal(const float x) {
      _type_     = EltType::REAL;
      _val_real_ = x;
    }

    /// sets the content of the DBCell from a string
    INLINE void DBCell::setReal(std::string_view elt) {
      float x;
      if (!_toReal_(elt, x)) GUM_ERROR(TypeError, "'" << elt << "' is not a real number (float)")
      setReal(x);
    }

    /// returns the DBcell as an integer
    INLINE int DBCell::integer() const {
      if (_type_ == EltType::INTEGER) return _val_integer_;
      else GUM_ERROR(TypeError, _typeErrorMsg_("an integer"))
    }

    /// sets the content of the DBCell
    INLINE void DBCell::setInteger(const int x) {
      _type_        = EltType::INTEGER;
      _val_integer_ = x;
    }

    /// sets the content of the DBCell from a string
    INLINE void DBCell::setInteger(std::string_view elt) {
      int x;
      if (!_toInteger_(elt, x)) GUM_ERROR(TypeError, "'" << elt << "' is not an integer (int)")
      setInteger(x);
    }

    /// returns the DBcell as a string
    INLINE const std::string& DBCell::string() const {
      if (_type_ == EltType::STRING) return _strings_().first(_val_index_);
      else GUM_ERROR(TypeError, _typeErrorMsg_("a string"))
    }

    /// returns the DBcell as a string index (if it contains a string)
    INLINE int DBCell::stringIndex() const {
      if (_type_ == EltType::STRING) return _val_index_;
      else GUM_ERROR(TypeError, _typeErrorMsg_("a string"))
    }

    /// returns the DBcell as a string (without checking its type)
    INLINE const std::string& DBCell::string(const int index) { return _strings_().first(index); }

    /// set the content of the DBCell from a string
    INLINE void DBCell::setString(const std::string& str) {
      if (!_strings_().existsFirst(str)) {
        _strings_().insert(str, _string_max_index_);
        _val_index_ = _string_max_index_;
        ++_string_max_index_;
      } else {
        _val_index_ = _strings_().second(str);
      }
      _type_ = EltType::STRING;
    }

    /// sets the DBCell as a missing element
    INLINE void DBCell::setMissingState() { _type_ = EltType::MISSING; }

    /// indicates whether the cell contains a missing value
    INLINE bool DBCell::isMissing() const { return _type_ == EltType::MISSING; }

    // checks whether a string correspond to a missing value
    INLINE bool DBCell::isMissing(std::string_view                  str,
                                  const std::vector< std::string >& missingVals) {
      for (const auto& missing: missingVals) {
        if (str == missing) return true;
      }
      return false;
    }

    // returns the type induced by the content of a string
    INLINE DBCell::EltType
           DBCell::inducedTypeFromString(std::string_view                  str,
                                         const std::vector< std::string >& missingVals) {
      if (isMissing(str, missingVals)) return EltType::MISSING;
      if (int x; isInteger(str)) return _toInteger_(str, x) ? EltType::INTEGER : EltType::STRING;
      if (float x; _toReal_(str, x)) return EltType::REAL;
      return EltType::STRING;
    }

    // returns the DBCell whose type is induced by the content of a string
    INLINE DBCell DBCell::inducedCellFromString(std::string_view                  str,
                                                const std::vector< std::string >& missingVals) {
      if (isMissing(str, missingVals)) return {};
      // an integer too large for an int is not a real number: the float would not be its value
      if (int x; isInteger(str)) return _toInteger_(str, x) ? DBCell(x) : DBCell(std::string(str));
      if (float x; _toReal_(str, x)) return DBCell(x);
      return DBCell(std::string(str));
    }

    // deprecated name of inducedTypeFromString
    INLINE DBCell::EltType DBCell::bestType(std::string_view                  str,
                                            const std::vector< std::string >& missingVals) {
      return inducedTypeFromString(str, missingVals);
    }

    // deprecated name of inducedCellFromString
    INLINE DBCell DBCell::bestDBCell(std::string_view                  str,
                                     const std::vector< std::string >& missingVals) {
      return inducedCellFromString(str, missingVals);
    }


  } /* namespace learning */

} /* namespace gum */

#endif /* DOXYGEN_SHOULD_SKIP_THIS */
