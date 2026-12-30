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
 * @brief Outlined implementation of directed and undirected edges
 *
 * @author Christophe GONZALES(_at_AMU) and Pierre-Henri WUILLEMIN(_at_LIP6)
 */
#include <format>
#include <iostream>
#include <string>

#include <agrum/agrum.h>

#include <agrum/base/graphs/graphElements.h>

#ifdef GUM_NO_INLINE
#  include <agrum/base/graphs/graphElements_inl.h>
#endif /* GUM_NO_INLINE */

#ifndef DOXYGEN_SHOULD_SKIP_THIS

std::format_context::iterator std::formatter< gum::Edge >::format(const gum::Edge&     edge,
                                                                  std::format_context& ctx) const {
  return std::formatter< std::string >::format(std::format("{}--{}", edge.first(), edge.second()),
                                               ctx);
}

std::format_context::iterator std::formatter< gum::Arc >::format(const gum::Arc&      arc,
                                                                 std::format_context& ctx) const {
  return std::formatter< std::string >::format(std::format("{}->{}", arc.first(), arc.second()),
                                               ctx);
}

namespace gum {

  ////////////////////////////////////////////////////////////////
  // we need to provide hash functions for some Edge and Arc

  /// A \c << operator for edges
  std::ostream& operator<<(std::ostream& stream, const Edge& edge) {
    return stream << std::format("{}", edge);
  }

  /// A \c << operator for arcs
  std::ostream& operator<<(std::ostream& stream, const Arc& arc) {
    return stream << std::format("{}", arc);
  }

} /* namespace gum */

#  ifndef GUM_NO_EXTERN_TEMPLATE_CLASS
GUM_IGNORE_ATTRIBUTES_BEGIN
template class GUM_SHARED_PUBLIC gum::HashFunc< gum::NodeSet >;
GUM_IGNORE_ATTRIBUTES_END
#  endif

#endif /* DOXYGEN_SHOULD_SKIP_THIS */
