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
 * @brief A column of a dataset stored in RAM, encoded by a dictionary
 *
 * @author Christophe GONZALES(_at_AMU) and Pierre-Henri WUILLEMIN(_at_LIP6)
 */
#ifndef GUM_LEARNING_DB_COLUMN_H
#define GUM_LEARNING_DB_COLUMN_H

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include <agrum/agrum.h>

namespace gum {

  namespace learning {

    /** @struct DBColumn
     * @headerfile DBColumn.h <agrum/base/database/DBColumn.h>
     * @brief A column of a dataset stored in RAM, encoded by a dictionary or made of numbers
     * @ingroup learning_database
     *
     * The value of the ith row is labels[codes[i]], or a missing value if codes[i] < 0. A column of
     * numbers has neither labels nor codes: the value of the ith row is numbers[i], or a missing
     * value if it is NaN. It is faster when most of the values are distinct and discretized.
     * @warning the codes and the numbers are views: the memory they refer to must outlive the
     * column. */
    struct GUM_SHARED_PUBLIC DBColumn {
      /// the distinct values of the column
      std::vector< std::string > labels;

      /// for each row, the index of its value in labels (negative: missing value)
      std::span< const std::int32_t > codes;

      /// the values of the rows of a column of numbers (NaN: missing value)
      std::span< const double > numbers = {};

      /// whether this is a column of numbers
      bool hasNumbers() const;

      /// the number of rows
      std::size_t nbRows() const;
    };

  } /* namespace learning */

} /* namespace gum */

#endif /* GUM_LEARNING_DB_COLUMN_H */
