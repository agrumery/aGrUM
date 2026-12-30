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
 * @brief Definition of class for reading a credal network from a GUM (json) file.
 *
 * @author Pierre-Henri WUILLEMIN(_at_LIP6)
 */

#ifndef GUM_CN_GUM_READER_H
#define GUM_CN_GUM_READER_H

#include <iostream>
#include <string>
#include <string_view>

#include <agrum/agrum.h>

#include <agrum/base/io/GumJson.h>
#include <agrum/CN/credalNet.h>

namespace gum::credal {
  /**
   * @class GumCNReader
   * @headerfile GumCNReader.h <agrum/CN/io/GUM/GumCNReader.h>
   * @ingroup cn_group
   * @brief Reads a CredalNet from a GUM (json) file, written by gum::credal::GumCNWriter.
   *
   * Supports both text (.jgum) and binary msgpack (.bgum) formats. A credal set given by its
   * vertices is read by CredalNet::setVertices (minBN() and maxBN() get the envelope of the
   * vertices), a credal set given by its intervals by CredalNet::setInterval. The CPTs of srcBN()
   * are the ones of the section 'cpt', otherwise those of minBN(); the perturbations are 0 without
   * the section 'perturbations'.
   */
  template < GUM_Numeric GUM_SCALAR >
  class GumCNReader: public ErrorsContainer {
    public:
    /**
     * Constructor.
     *
     * @param cn       The CredalNet to replace by the one of the file.
     * @param filename Path to the file to read.
     * @param binary   If true, the file is in msgpack binary format.
     */
    GumCNReader(CredalNet< GUM_SCALAR >* cn, std::string_view filename, bool binary = false);

    /// Constructor for string-based parsing only (no file).
    /// Use exclusively with proceedFromString(); calling proceed() will fail.
    explicit GumCNReader(CredalNet< GUM_SCALAR >* cn);

    ~GumCNReader();

    GumCNReader(const GumCNReader&)                = delete;
    GumCNReader(GumCNReader&&) noexcept            = delete;
    GumCNReader& operator=(const GumCNReader&)     = delete;
    GumCNReader& operator=(GumCNReader&&) noexcept = delete;

    /**
     * Parses the file and replaces the CredalNet (unchanged if an error is found).
     * @return the number of detected errors (0 if successful).
     * @throws IOError if the file cannot be opened.
     * @throws OperationNotAllowed if the reader was constructed without a filename.
     */
    Size proceed();

    /// Parses a jgum JSON string directly (no file I/O).
    /// @return the number of detected errors
    Size proceedFromString(std::string_view content);

    void showElegantErrorsAndWarnings(std::ostream& stream = std::cerr) const;
    void showErrorCounts(std::ostream& stream = std::cerr) const;

    private:
    Size _proceedFromJson_(const nlohmann::json& content);

    CredalNet< GUM_SCALAR >* _cn_;
    std::string              _streamName_;
    bool                     _parseDone_;
    bool                     _binary_;
  };


#ifndef GUM_NO_EXTERN_TEMPLATE_CLASS
  GUM_IGNORE_ATTRIBUTES_BEGIN
  extern template class GUM_PUBLIC_CN GumCNReader< double >;
  GUM_IGNORE_ATTRIBUTES_END
#endif
}   // namespace gum::credal

#include <agrum/CN/io/GUM/GumCNReader_tpl.h>

#endif   // GUM_CN_GUM_READER_H
