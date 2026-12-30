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
 * @brief Definition of class for GUM (json) file output for credal networks.
 *
 * @author Pierre-Henri WUILLEMIN(_at_LIP6)
 */

#ifndef GUM_CN_GUM_WRITER_H
#define GUM_CN_GUM_WRITER_H

#include <iostream>
#include <string>
#include <string_view>

#include <agrum/agrum.h>

#include <agrum/CN/credalNet.h>

namespace gum::credal {
  /**
   * @class GumCNWriter
   * @headerfile GumCNWriter.h <agrum/CN/io/GUM/GumCNWriter.h>
   * @brief Writes a CredalNet in the GUM json format.
   * @ingroup cn_group
   *
   * Supports both text (.jgum) and binary msgpack (.bgum) output. The document has the variables
   * and the parents of CredalNet::srcBN() (as a Bayes net, without CPT) and, for each node, the
   * list of its credal sets, one per row of its CPT (in the order of the rows): the vertices of the
   * credal set if they are known (CredalNet::srcCredalSets()), otherwise its intervals (the rows of
   * CredalNet::minBN() and CredalNet::maxBN()). Two sections are written only if needed: the CPTs
   * of srcBN() that differ from those of minBN(), and the perturbations if they are not 0.
   */
  template < GUM_Numeric GUM_SCALAR >
  class GumCNWriter {
    public:
    /**
     * Default constructor. The indentation is the one of the configuration
     * (key `jgumIndent` of section `core`, see gum::Configuration).
     *
     * @param binary If true, output uses the msgpack binary format; otherwise JSON text.
     */
    explicit GumCNWriter(bool binary = false);

    /**
     * Constructor with an explicit indentation (the configuration is not used).
     *
     * @param binary If true, output uses the msgpack binary format; otherwise JSON text.
     * @param indent Indentation level for text output. -1 produces compact output.
     */
    GumCNWriter(bool binary, int indent);

    ~GumCNWriter();

    GumCNWriter(const GumCNWriter&)                = delete;
    GumCNWriter(GumCNWriter&&) noexcept            = delete;
    GumCNWriter& operator=(const GumCNWriter&)     = delete;
    GumCNWriter& operator=(GumCNWriter&&) noexcept = delete;

    /// Serializes a CredalNet to a string in GUM json format.
    std::string toString(const CredalNet< GUM_SCALAR >& cn);

    /**
     * Writes a CredalNet to the output stream.
     * @throws IOError if the stream is not writable.
     */
    void write(std::ostream& output, const CredalNet< GUM_SCALAR >& cn);

    /**
     * Writes a CredalNet to the file at filePath (created or overwritten).
     * @throws IOError if an I/O error occurs.
     */
    void write(std::string_view filePath, const CredalNet< GUM_SCALAR >& cn);

    private:
    bool _binary_;
    int  _indent_;
  };


#ifndef GUM_NO_EXTERN_TEMPLATE_CLASS
  GUM_IGNORE_ATTRIBUTES_BEGIN
  extern template class GUM_PUBLIC_CN GumCNWriter< double >;
  GUM_IGNORE_ATTRIBUTES_END
#endif
}   // namespace gum::credal

#include <agrum/CN/io/GUM/GumCNWriter_tpl.h>

#endif   // GUM_CN_GUM_WRITER_H
