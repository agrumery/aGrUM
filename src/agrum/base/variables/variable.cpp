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


#include <algorithm>
#include <format>
#include <string>

#include <agrum/base/core/exceptions.h>
#include <agrum/base/variables/variable.h>

#ifdef GUM_NO_INLINE
#  include <agrum/base/variables/variable_inl.h>
#endif /* GUM_NO_INLINE */

#ifndef DOXYGEN_SHOULD_SKIP_THIS

namespace gum {

  /// for friendly displaying the content of the variable

  std::ostream& operator<<(std::ostream& s, const Variable& LDRV) {
    s << LDRV.name() << ": " << LDRV.description();
    return s;
  }

  namespace detail {
    namespace {
      bool isControl(char c) {
        const auto code = static_cast< unsigned char >(c);
        return code < 0x20 || code == 0x7F;
      }

      /// a control character as in C ("\n") or in hexadecimal ("\x01")
      std::string escaped(char c) {
        switch (c) {
          case '\n' : return "\\n";
          case '\r' : return "\\r";
          case '\t' : return "\\t";
          default : return std::format("\\x{:02x}", static_cast< unsigned char >(c));
        }
      }

      /// the text with its control characters escaped, for the messages
      std::string printable(std::string_view text) {
        std::string result;
        for (const auto c: text) {
          if (isControl(c)) result += escaped(c);
          else result.push_back(c);
        }
        return result;
      }
    }   // namespace

    void checkVariableName(std::string_view name) {
      if (name.empty()) GUM_ERROR(InvalidArgument, "The name of a variable cannot be empty")
      if (const auto c = std::ranges::find_if(name, isControl); c != name.end())
        GUM_ERROR(InvalidArgument,
                  std::format("The name '{}' of a variable cannot have the control character '{}'",
                              printable(name),
                              escaped(*c)))
    }

    void checkLabel(std::string_view variable, std::string_view label) {
      if (const auto c = std::ranges::find_if(label, isControl); c != label.end())
        GUM_ERROR(
            InvalidArgument,
            std::format("The label '{}' of variable '{}' cannot have the control character '{}'",
                        printable(label),
                        printable(variable),
                        escaped(*c)))
    }
  }   // namespace detail

} /* namespace gum */

#endif   // DOXYGEN_SHOULD_SKIP_THIS
