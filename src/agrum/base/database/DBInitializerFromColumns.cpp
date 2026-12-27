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


/** @file
 * @brief The class for initializing DatabaseTable instances from
 * columns stored in RAM (encoded by a dictionary, or numbers)
 *
 * @author Christophe GONZALES(_at_AMU) and Pierre-Henri WUILLEMIN(_at_LIP6)
 */

#include <algorithm>
#include <utility>

#include <agrum/base/database/DBInitializerFromColumns.h>

#ifndef DOXYGEN_SHOULD_SKIP_THIS

namespace gum {

  namespace learning {

    /// default constructor
    DBInitializerFromColumns::DBInitializerFromColumns(std::vector< std::string > names,
                                                       std::vector< DBColumn >    columns) :
        IDBInitializer(IDBInitializer::InputType::COLUMNS), _names_(std::move(names)),
        _columns_(std::move(columns)) {
      if (_names_.size() != _columns_.size()) {
        GUM_ERROR(SizeError,
                  "there are " << _names_.size() << " names for " << _columns_.size() << " columns")
      }

      for (std::size_t i = 0; i < _columns_.size(); ++i) {
        const auto& codes = _columns_[i].codes;
        if (_columns_[i].nbRows() != _columns_[0].nbRows()) {
          GUM_ERROR(SizeError,
                    "column " << _names_[i] << " has " << _columns_[i].nbRows()
                              << " rows whereas column " << _names_[0] << " has "
                              << _columns_[0].nbRows() << " rows")
        }
        if (_columns_[i].hasNumbers() && !(codes.empty() && _columns_[i].labels.empty())) {
          GUM_ERROR(InvalidArgument,
                    "column " << _names_[i] << " has both numbers and labels or codes")
        }
        const auto max_code = std::ranges::max_element(codes);
        if (max_code != codes.end() && *max_code >= 0
            && static_cast< std::size_t >(*max_code) >= _columns_[i].labels.size()) {
          GUM_ERROR(OutOfBounds,
                    "column " << _names_[i] << " contains code " << *max_code << " but has only "
                              << _columns_[i].labels.size() << " labels")
        }
      }

      GUM_CONSTRUCTOR(DBInitializerFromColumns);
    }

    /// copy constructor
    DBInitializerFromColumns::DBInitializerFromColumns(const DBInitializerFromColumns& from) :
        IDBInitializer(from), _names_(from._names_), _columns_(from._columns_) {
      GUM_CONS_CPY(DBInitializerFromColumns);
    }

    /// move constructor
    DBInitializerFromColumns::DBInitializerFromColumns(DBInitializerFromColumns&& from) :
        IDBInitializer(std::move(from)), _names_(std::move(from._names_)),
        _columns_(std::move(from._columns_)) {
      GUM_CONS_MOV(DBInitializerFromColumns);
    }

    /// virtual copy constructor
    DBInitializerFromColumns* DBInitializerFromColumns::clone() const {
      return new DBInitializerFromColumns(*this);
    }

    /// destructor
    DBInitializerFromColumns::~DBInitializerFromColumns() {
      GUM_DESTRUCTOR(DBInitializerFromColumns);
    }

    /// copy operator
    DBInitializerFromColumns&
        DBInitializerFromColumns::operator=(const DBInitializerFromColumns& from) {
      if (this != &from) {
        IDBInitializer::operator=(from);
        _names_   = from._names_;
        _columns_ = from._columns_;
      }
      return *this;
    }

    /// move operator
    DBInitializerFromColumns& DBInitializerFromColumns::operator=(DBInitializerFromColumns&& from) {
      if (this != &from) {
        IDBInitializer::operator=(std::move(from));
        _names_   = std::move(from._names_);
        _columns_ = std::move(from._columns_);
      }
      return *this;
    }

    // returns the names of the variables
    std::vector< std::string > DBInitializerFromColumns::variableNames_() { return _names_; }

    // returns all the columns
    const std::vector< DBColumn >& DBInitializerFromColumns::columns_() { return _columns_; }

    // always false: all the rows are given at once by columns_
    bool DBInitializerFromColumns::nextRow_() { return false; }

  } /* namespace learning */

} /* namespace gum */

#endif /* DOXYGEN_SHOULD_SKIP_THIS */
