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
 * @brief Utilities for manipulating strings.
 *
 * @author Christophe GONZALES(_at_AMU) and Pierre-Henri WUILLEMIN(_at_LIP6)
 *
 */
#ifndef GUM_UTILS_STRING_H
#define GUM_UTILS_STRING_H

#include <cctype>
#include <cstdlib>
#include <string>
#include <string_view>
#include <vector>

#include <agrum/agrum.h>

namespace gum {
  /// @ingroup utilities_group
  /// @{

  /**
   * @brief Returns a path to a unique file name.
   * @return Returns a path to a unique file name.
   * @deprecated deprecated after 3.5.0: the name is predictable and the file is not created
   * (another process may create it first); use std::filesystem::temp_directory_path() with a file
   * created by the caller.
   */
  [[deprecated("gum::getUniqueFileName is deprecated after 3.5.0, use "
               "std::filesystem::temp_directory_path() with a file created by the caller")]]
  GUM_SHARED_PUBLIC std::string getUniqueFileName();

  /**
   * @brief Returns the lowercase version of str.
   * @return Returns the lowercase version of str.
   */
  GUM_SHARED_PUBLIC std::string toLower(std::string_view str);

  /**
   * true if needle in s
   *
   * @param s
   * @param needle   * @return
   */
  GUM_SHARED_PUBLIC bool contains(std::string_view s, std::string_view needle);

  /**
   * @brief Returns true if value ends with ending.
   * @return Returns true if value ends with ending.
   */
  GUM_SHARED_PUBLIC bool endsWith(const std::string_view& value, const std::string_view& ending);

  /**
   * @brief Split str using the delimiter
   * @param orig searched string
   * @param delimiter string
   * @return Vector of splitted strings
   */
  GUM_SHARED_PUBLIC std::vector< std::string > split(std::string_view orig,
                                                     std::string_view delimiter);

  /**
   * @brief Replace each occurrence of val by new_val in s, from left to right.
   *
   * The inserted texts are not searched again. Nothing is replaced if val is empty.
   * @param s A string.
   * @param val The value to replace in s.
   * @param new_val The new value to replace val in s.
   * @return A new string with val replaced by new_val.
   */
  GUM_SHARED_PUBLIC std::string
                    replace(std::string_view s, std::string_view val, std::string_view new_val);

  /**
   * @brief return true is a string contains an integer value
   * @param val A string
   * @return true if val exactly contains an int (val can start with "-" or "+", followed by at
   * least one digit) in the range of an int
   */
  GUM_SHARED_PUBLIC bool isInteger(std::string_view val);

  /**
   * @brief return true is a string contains an integer value
   * @param val A string
   * @param res if not null and val contains an int, receives its value (unchanged otherwise)
   * @return true if val exactly contains an int (val can start with "-" or "+", followed by at
   * least one digit) in the range of an int
   */
  GUM_SHARED_PUBLIC bool isIntegerWithResult(std::string_view val, int* res);

  /**
   * @brief return true is a string contains a numerical (double) value
   * @param s A string
   * @return true if s exactly contains a decimal number (see parseDecimal())
   */
  GUM_SHARED_PUBLIC bool isNumerical(std::string_view val);

  /**
   * @brief return true is a string contains a numerical (double) value
   * @param s A string     *
   * @return true if s exactly contains a decimal number (see parseDecimal())
   */
  GUM_SHARED_PUBLIC bool isNumericalWithResult(std::string_view val, double* res);

  /**
   * @brief parse a decimal number, whatever the locale of the program
   *
   * Every real number read by aGrUM in a text is read by this function. Only the decimal notation
   * (with a '.') and the scientific notation are accepted: hexadecimal, "inf" and "nan" are
   * refused, on every platform. A subnormal number (4.9e-324) is accepted; a number out of the
   * range of a double (1e400, 1e-400) is refused.
   * @param val A string, without leading or trailing space
   * @param res The parsed value. If the function returns false: infinite (with its sign) if the
   * number is too large, 0 if it is too small, NaN if val is not a decimal number
   * @return true if val exactly contains a finite decimal number
   */
  GUM_SHARED_PUBLIC bool parseDecimal(std::string_view val, double& res);

  /**
   * @brief the text without the blanks (space, tab, end of line) around it
   * @return a view on val (no copy, unlike trim_copy()), empty if val has only blanks
   */
  GUM_SHARED_PUBLIC std::string_view withoutBlanks(std::string_view val);

  /**
   * @brief parse the label of a numerical variable: a decimal number, blanks allowed around it
   * @param label the whole label is read: "2,5", "2-3" and "2kg" are refused
   * @param res The parsed value (unspecified if the function returns false)
   * @return true if label contains a decimal number (see parseDecimal()) and nothing else
   */
  GUM_SHARED_PUBLIC bool parseNumericalLabel(std::string_view label, double& res);

  /**
   * @brief parse the label of a numerical variable stored as a float
   * @param label The label, blanks around it are ignored
   * @param res The parsed value, rounded to a float (unchanged if the function returns false)
   * @return true if label contains a decimal number (see parseNumericalLabel()) in the range of a
   * float; a number too small for a float (1e-60) is 0
   */
  GUM_SHARED_PUBLIC bool parseFloatLabel(std::string_view label, float& res);

  /**
   * @brief parse the label of an integer variable: an integer, blanks allowed around it
   * @param label the whole label is read. "2.0" is the integer 2, "2.7" is refused
   * @param res The parsed value (unspecified if the function returns false)
   * @return true if label contains an integer in the range of a long and nothing else
   */
  GUM_SHARED_PUBLIC bool parseIntegerLabel(std::string_view label, long& res);

  /**
   * @brief parse the decimal numbers of a text, separated by blanks, whatever the locale
   *
   * Each word is read by parseDecimal().
   * @param text A text: decimal numbers separated by spaces, tabs or newlines
   * @return the numbers, in the order of the text (empty if the text is blank)
   * @throw InvalidArgument if a word is not a decimal number
   */
  GUM_SHARED_PUBLIC std::vector< double > parseDecimals(std::string_view text);


  /**
   * @brief trim from start (in place)
   * @param s A string
   */
  GUM_SHARED_PUBLIC void ltrim(std::string& s);

  /**
   * @brief trim from end (in place)
   * @param s A string
   */
  GUM_SHARED_PUBLIC void rtrim(std::string& s);

  /**
   * @brief trim from both ends (in place)
   * @param s A string
   */
  GUM_SHARED_PUBLIC void trim(std::string& s);

  /**
   * @brief trim from both ends (copying)
   * @param s A string
   * @return the new string trimmed from start
   */
  GUM_SHARED_PUBLIC std::string trim_copy(std::string_view s);

  /**
   * @brief remove all newlines in a string
   * @param s A string
   * @return the new string with no newline
   */
  GUM_SHARED_PUBLIC std::string remove_newline(std::string_view s);

  template < typename T >
  std::string compact_tostr(T value);

  /// @}
} /* namespace gum */

#ifndef GUM_NO_INLINE
#  include <agrum/base/core/utils_string_inl.h>
#endif   // GUM_NO_INLINE

#include <agrum/base/core/utils_string_tpl.h>

#endif /* GUM_UTILS_STRING_H */
