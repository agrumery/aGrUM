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


#pragma once

#include <agrum/CN/io/GUM/GumCNWriter.h>   // to ease IDE parser
#ifndef DOXYGEN_SHOULD_SKIP_THIS

#  include <fstream>
#  include <sstream>
#  include <vector>

#  include <agrum/base/io/GumBinaryIO.h>
#  include <agrum/base/io/GumJson.h>
#  include <agrum/base/io/GumVariableJson.h>

#  include <agrum/base/external/json/json.hpp>

namespace gum::credal {
  template < GUM_Numeric GUM_SCALAR >
  GumCNWriter< GUM_SCALAR >::GumCNWriter(bool binary) : GumCNWriter(binary, defaultJgumIndent()) {}

  template < GUM_Numeric GUM_SCALAR >
  GumCNWriter< GUM_SCALAR >::GumCNWriter(bool binary, int indent) :
      _binary_(binary), _indent_((indent < -1) ? -1 : indent) {
    GUM_CONSTRUCTOR(GumCNWriter);
  }

  template < GUM_Numeric GUM_SCALAR >
  GumCNWriter< GUM_SCALAR >::~GumCNWriter() {
    GUM_DESTRUCTOR(GumCNWriter);
  }

  template < GUM_Numeric GUM_SCALAR >
  void GumCNWriter< GUM_SCALAR >::write(std::ostream& output, const CredalNet< GUM_SCALAR >& cn) {
    using ordered_json = nlohmann::ordered_json;
    if (!output.good()) GUM_ERROR(IOError, "Input/Output error : stream not writable.")

    const auto& bn     = cn.srcBN();
    const auto  values = [](const Tensor< GUM_SCALAR >& cpt) {
      std::vector< GUM_SCALAR > vals;
      vals.reserve(cpt.domainSize());
      Instantiation I(cpt);
      for (I.setFirst(); !I.end(); ++I)
        vals.push_back(cpt[I]);
      return vals;
    };

    ordered_json content;
    content["type"]           = "CN";
    content["GumJsonVersion"] = detail::GUM_JSON_VERSION;   // the version 2.0 if an object below

    content["nodes"] = ordered_json::array();
    for (const auto node: bn.nodes())
      content["nodes"].push_back(
          detail::variableOfGumDocument< GUM_SCALAR >(bn.variable(node), content));

    content["parents"] = ordered_json::object();
    for (const auto node: bn.nodes()) {
      ordered_json parents = ordered_json::array();
      const auto&  cpt     = bn.cpt(node);
      for (Idx i = 1; i < cpt.nbrDim(); ++i)
        parents.push_back(cpt.variable(i).name());
      content["parents"][bn.variable(node).name()] = parents;
    }

    // one credal set per row of the CPT, written as it was given: vertices, intervals or
    // constraints
    using Spec            = typename CredalNet< GUM_SCALAR >::CredalSetSpecification;
    content["credalSets"] = ordered_json::object();
    for (const auto node: bn.nodes()) {
      const Size size  = bn.variable(node).domainSize();
      const Size nrows = bn.cpt(node).domainSize() / size;
      const auto lower = values(cn.minBN().cpt(node));
      const auto upper = values(cn.maxBN().cpt(node));

      ordered_json rows = ordered_json::array();
      for (Idx row = 0; row < nrows; ++row) {
        ordered_json set;
        switch (cn.credalSetSpecification(node, row)) {
          case Spec::Vertices : set["vertices"] = cn.srcCredalSets()[node][row]; break;
          case Spec::LinearConstraints : {
            const auto& constraints = cn.linearConstraints(node, row);
            set["A"]                = constraints.A;
            set["b"]                = constraints.b;
            set["Aeq"]              = constraints.Aeq;
            set["beq"]              = constraints.beq;
            break;
          }
          case Spec::Intervals : {
            const auto begin = static_cast< std::ptrdiff_t >(row * size);
            const auto end   = static_cast< std::ptrdiff_t >((row + 1) * size);
            set["min"] = std::vector< GUM_SCALAR >(lower.begin() + begin, lower.begin() + end);
            set["max"] = std::vector< GUM_SCALAR >(upper.begin() + begin, upper.begin() + end);
            break;
          }
        }
        rows.push_back(std::move(set));
      }
      content["credalSets"][bn.variable(node).name()] = std::move(rows);
    }

    // the CPTs of srcBN() that are not the lower bounds (contaminate, setVertices...)
    for (const auto node: bn.nodes()) {
      auto cpt = values(bn.cpt(node));
      if (cpt != values(cn.minBN().cpt(node)))
        content["cpt"][bn.variable(node).name()] = std::move(cpt);
    }

    if (bn.size() > 0
        && (cn.perturbationMin() != 0 || cn.perturbationMax() != 0 || cn.perturbationMean() != 0)) {
      content["perturbations"]["min"]  = cn.perturbationMin();
      content["perturbations"]["max"]  = cn.perturbationMax();
      content["perturbations"]["mean"] = cn.perturbationMean();
    }

    for (const auto& prop: bn.properties())
      content["properties"][prop] = bn.property(prop);

    if (_binary_) detail::writeVector(output, nlohmann::json::to_msgpack(content));
    else output << content.dump(_indent_);

    if (output.fail()) {
      GUM_ERROR(IOError, "Writing in the ostream failed. Check if the stream is writable.")
    }
  }

  template < GUM_Numeric GUM_SCALAR >
  void GumCNWriter< GUM_SCALAR >::write(std::string_view               filePath,
                                        const CredalNet< GUM_SCALAR >& cn) {
    std::ofstream output(std::string(filePath),
                         _binary_ ? (std::ios_base::trunc | std::ios::binary)
                                  : std::ios_base::trunc);
    write(output, cn);
    output.close();
    if (output.fail()) { GUM_ERROR(IOError, "Writing in the ostream failed.") }
  }

  template < GUM_Numeric GUM_SCALAR >
  std::string GumCNWriter< GUM_SCALAR >::toString(const CredalNet< GUM_SCALAR >& cn) {
    std::ostringstream oss;
    write(oss, cn);
    return oss.str();
  }
}   // namespace gum::credal

#endif   // DOXYGEN_SHOULD_SKIP_THIS
