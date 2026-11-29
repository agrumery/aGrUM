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
 * @brief Class for parsing SQL results using Nanodbc.
 *
 * @author Lionel TORTI, Christophe GONZALES(_at_AMU) and Pierre-Henri WUILLEMIN(_at_LIP6)
 */

#ifdef _ODBC

#  ifndef GUM_NANODBC_PARSER_H
#    define GUM_NANODBC_PARSER_H

#    include <string>
#    include <cstdlib>
#    include <vector>
#    include <stdexcept>
#    include <sql.h>

#    include <agrum/agrum.h>
#    include <agrum/base/external/nanodbc/nanodbc.h>

namespace gum {

  namespace learning {

    /** @class NanodbcParser
     * @headerfile NanodbcParser.h <agrum/base/database/NanodbcParser.h>
     * @brief Class for parsing SQL results using Nanodbc.
     *
     * This class should probably not be used by itself. It is essentially used
     * by Class DBInitializerFromSQL.
     * @ingroup learning_database
     */
    class GUM_SHARED_PUBLIC NanodbcParser {
      public:
      // ##########################################################################
      /// @name Constructors / Destructors
      // ##########################################################################
      /// @{

      /// Default constructor: create a parser without being connected
      NanodbcParser();

      /// constructor that executes an SQL query if the connection is active
      /** @param connection a nanODBC connection to a SQL database
       * @param query a string containing an SQL query
       */
      NanodbcParser(nanodbc::connection& connection, const std::string& query);

      /// destructor
      virtual ~NanodbcParser();

      /// @}


      // ########################################################################
      /// @name Accessors / Modifiers
      // ########################################################################
      /// @{

      /// Gets the next line of the SQL stream and parses it.
      /** @return false if there is no next line. */
      bool next();

      /// returns the current parsed line.
      /** @throw NullElement is raised if there is no data. */
      const std::vector< std::string >& current() const;

      /// returns the current line number within the query
      std::size_t nbLine() const;

      /// returns the number of columns in the query result
      std::size_t nbColumns() const;

      /// returns the name of the ith column
      std::string columnName(const std::size_t i) const;

      /// start a new query
      void useNewQuery(nanodbc::connection& connexion, const std::string& query);

      /// @}


#    ifndef DOXYGEN_SHOULD_SKIP_THIS

      private:
      // the result of the last SQL query performed
      nanodbc::result _result_;

      // the line number within the current query
      std::size_t _nb_line_{std::size_t(0)};

      // a vector that will contain the content of the current line of result
      std::vector< std::string > _data_;

#    endif /* DOXYGEN_SHOULD_SKIP_THIS */
    };

  }   // namespace learning

}   // namespace gum

// include the inlined functions if necessary
#ifndef GUM_NO_INLINE
#    include <agrum/base/database/nanodbcParser_inl.h>
#endif /* GUM_NO_INLINE */

#  endif   // GUM_NANODBC_PARSER_H

#endif   // _ODBC
