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
 * @author Pierre-Henri WUILLEMIN(_at_LIP6) & Christophe GONZALES(_at_AMU)
 *
 */
#include <algorithm>
#include <charconv>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <limits>
#include <locale>
#include <sstream>
#include <string>

#include <agrum/base/core/exceptions.h>

#include <agrum/base/core/utils_random.h>
#include <agrum/base/core/utils_string.h>

namespace gum {

  // get a unique file name using std::filesystem

  std::string getUniqueFileName() {
    // Get the temporary directory path
    std::filesystem::path temp_dir = std::filesystem::temp_directory_path();

    // Generate a unique file name using a timestamp and a random number
    auto now = std::chrono::system_clock::now();
    auto timestamp
        = std::chrono::duration_cast< std::chrono::milliseconds >(now.time_since_epoch()).count();

    auto dis = gum::randomValue(1000);

    std::string filename
        = "tempfile_" + std::to_string(timestamp) + "_" + std::to_string(dis) + ".tmp";

    // Combine the directory path and the file name
    std::filesystem::path temp_file_path = temp_dir / filename;

    return temp_file_path.string();
  }

  bool endsWith(const std::string_view& value, const std::string_view& ending) {
    if (ending.size() > value.size()) return false;
    return std::equal(ending.rbegin(), ending.rend(), value.rbegin());
  }

  std::vector< std::string > split(std::string_view str, std::string_view delim) {
    std::vector< std::string > tokens;
    size_t                     prev = 0, pos = 0;
    do {
      pos = str.find(delim, prev);
      if (pos == std::string::npos) pos = str.length();
      std::string token(str.substr(prev, pos - prev));
      if (!token.empty()) tokens.push_back(token);
      prev = pos + delim.length();
    } while (pos < str.length() && prev < str.length());
    return tokens;
  }

  std::string replace(std::string_view s, std::string_view val, std::string_view new_val) {
    std::string retVal(s);
    auto        pos = retVal.find(val);
    while (pos != std::string::npos) {
      std::stringstream sBuff;
      sBuff << retVal.substr(0, pos) << new_val << retVal.substr(pos + val.size());
      retVal = sBuff.str();
      pos    = retVal.find(val);
    }
    return retVal;
  }

  bool isIntegerWithResult(std::string_view val, int* res) {
    // an optional sign followed by at least one digit, and nothing else
    const std::size_t digits = (!val.empty() && (val[0] == '+' || val[0] == '-')) ? 1 : 0;
    if (val.size() == digits) return false;
    if (val.find_first_not_of("0123456789", digits) != std::string_view::npos) return false;

    // from_chars handles '-' natively but not '+'; a value out of the range of an int is refused
    const std::size_t from  = (val[0] == '+') ? 1 : 0;
    int               value = 0;
    if (std::from_chars(val.data() + from, val.data() + val.size(), value).ec != std::errc())
      return false;
    if (res != nullptr) *res = value;
    return true;
  }

  bool isNumericalWithResult(std::string_view val, double* res) {
    std::string s(val);
    char*       endptr = nullptr;
    const char* str    = s.c_str();
    double      d      = std::strtod(str, &endptr);

    if (*endptr != '\0' || endptr == str) return false;
    if (res != nullptr) *res = d;

    return true;
  }

  std::vector< double > parseDecimals(std::string_view text) {
    std::vector< double > res;
    std::istringstream    words{std::string(text)};
    words.imbue(std::locale::classic());
    for (std::string word; words >> word;) {
      double value;
      if (!parseDecimal(word, value)) {
        GUM_ERROR(InvalidArgument, "'" << word << "' is not a decimal number")
      }
      res.push_back(value);
    }
    return res;
  }

  bool parseDecimal(std::string_view val, double& res) {
    // the standard library accepts more than that (hexadecimal, inf, nan) on some platforms
    if (val.empty() || val.find_first_not_of("0123456789+-.eE") != std::string_view::npos) {
      return false;
    }
    // a subnormal number (written by std::format) is a decimal number: a stream refuses it under
    // libc++ (strtod sets ERANGE), from_chars accepts it. libc++ does not define __cpp_lib_to_chars
    // (to_chars of long double is missing), and its from_chars of a double depends on the
    // deployment target (macOS)
#if defined(__cpp_lib_to_chars) \
    || (defined(_LIBCPP_VERSION) && _LIBCPP_AVAILABILITY_HAS_FROM_CHARS_FLOATING_POINT)
    // from_chars handles '-' natively but not '+'
    if (val.front() == '+') {
      val.remove_prefix(1);
      if (val.empty() || val.front() == '+' || val.front() == '-') return false;
    }
    const auto [ptr, error] = std::from_chars(val.data(), val.data() + val.size(), res);
    return error == std::errc() && ptr == val.data() + val.size();
#else
    std::istringstream in{std::string(val)};
    in.imbue(std::locale::classic());
    in >> res;
    const bool whole = in.rdbuf()->in_avail() == 0;   // in.peek() is eof as soon as in.fail()
    if (!in.fail()) return whole;
    // a subnormal number: the stream fails (ERANGE) but keeps the value read by strtod
    return whole && std::fpclassify(res) == FP_SUBNORMAL;
#endif
  }

  std::string_view withoutBlanks(std::string_view val) {
    const auto first = val.find_first_not_of(" \t\r\n");
    if (first == std::string_view::npos) return {};
    return val.substr(first, val.find_last_not_of(" \t\r\n") + 1 - first);
  }

  bool parseNumericalLabel(std::string_view label, double& res) {
    return parseDecimal(withoutBlanks(label), res);
  }

  bool parseIntegerLabel(std::string_view label, long& res) {
    const auto text         = withoutBlanks(label);
    const auto end          = text.data() + text.size();
    const auto [ptr, error] = std::from_chars(text.data(), end, res);
    if (error == std::errc() && ptr == end) return true;

    // other notations: +2, 2.0, 2e3 (above 2^53, a double is no longer an exact integer)
    double value;
    if (!parseDecimal(text, value) || value != std::floor(value)) return false;
    if (std::abs(value) > std::min(9007199254740992.0, double(std::numeric_limits< long >::max())))
      return false;
    res = static_cast< long >(value);
    return true;
  }


} /* namespace gum */

#ifdef GUM_NO_INLINE
#  include <agrum/base/core/utils_string_inl.h>
#endif   // GUM_NO_INLINE
