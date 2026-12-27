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
#ifndef GUM_LEARNING_DB_INITIALIZER_FROM_COLUMNS_H
#define GUM_LEARNING_DB_INITIALIZER_FROM_COLUMNS_H

#include <string>
#include <vector>

#include <agrum/agrum.h>

#include <agrum/base/database/IDBInitializer.h>

namespace gum {

  namespace learning {

    /** @class DBInitializerFromColumns
     * @headerfile DBInitializerFromColumns.h <agrum/base/database/DBInitializerFromColumns.h>
     * @brief The class for initializing DatabaseTable instances from
     * columns stored in RAM (encoded by a dictionary, or numbers)
     * @ingroup learning_database
     *
     * The counterpart of DBInitializerFromCSV for a dataset which is already in memory (a dataframe
     * for instance): nothing is written nor parsed, and each distinct value of a column is
     * translated only once. The labels are used as is: no character has a special meaning. Each
     * call to fillDatabase inserts all the rows.
     *
     * Here is an example of how to use the class:
     * @code
     * const std::vector< std::int32_t > smoking{0, 1, -1, 0};   // yes, no, missing, yes
     * const std::vector< std::int32_t > age{0, 1, 2, 1};        // 31, 45, 27, 45
     * gum::learning::DBInitializerFromColumns initializer(
     *     {"smoking", "age"},
     *     {{{"yes", "no"}, smoking}, {{"31", "45", "27"}, age}});
     *
     * gum::learning::DBTranslatorSet translator_set;
     * gum::learning::DBTranslator4LabelizedVariable translator;
     * translator_set.insertTranslator(translator, 0);
     * translator_set.insertTranslator(translator, 1);
     *
     * gum::learning::DatabaseTable database(translator_set);
     * database.setVariableNames(initializer.variableNames());
     * initializer.fillDatabase(database);   // 4 rows
     * @endcode
     *
     * @warning the codes and the numbers are not copied: they must outlive the initializer (and its
     * copies).
     */
    class GUM_SHARED_PUBLIC DBInitializerFromColumns: public IDBInitializer {
      public:
      // ##########################################################################
      /// @name Constructors / Destructors
      // ##########################################################################
      /// @{

      /// default constructor
      /** @param names the names of the columns
       * @param columns the content of the columns
       * @throws SizeError if there are not as many names as columns or if the columns do not have
       * the same number of rows
       * @throws OutOfBounds if a code is neither negative nor the index of a label
       * @throws InvalidArgument if a column has both numbers and labels or codes */
      DBInitializerFromColumns(std::vector< std::string > names, std::vector< DBColumn > columns);

      /// copy constructor
      DBInitializerFromColumns(const DBInitializerFromColumns& from);

      /// move constructor
      DBInitializerFromColumns(DBInitializerFromColumns&& from);

      /// virtual copy constructor
      [[nodiscard]] DBInitializerFromColumns* clone() const override;

      /// destructor
      ~DBInitializerFromColumns() override;

      /// @}

      // ##########################################################################
      /// @name Operators
      // ##########################################################################
      /// @{

      /// copy operator
      DBInitializerFromColumns& operator=(const DBInitializerFromColumns& from);

      /// move operator
      DBInitializerFromColumns& operator=(DBInitializerFromColumns&& from);

      /// @}

      protected:
      /// returns the names of the variables
      std::vector< std::string > variableNames_() final;

      /// returns all the columns
      const std::vector< DBColumn >& columns_() final;

      /// always false: all the rows are given at once by columns_
      bool nextRow_() final;

#ifndef DOXYGEN_SHOULD_SKIP_THIS

      private:
      // the names of the columns
      std::vector< std::string > _names_;

      // the content of the columns
      std::vector< DBColumn > _columns_;

#endif /* DOXYGEN_SHOULD_SKIP_THIS */
    };

  } /* namespace learning */

} /* namespace gum */

#endif /* GUM_LEARNING_DB_INITIALIZER_FROM_COLUMNS_H */
