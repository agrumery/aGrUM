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

#include <agrum/CN/io/GUM/GumCNReader.h>   // to ease IDE parser
#ifndef DOXYGEN_SHOULD_SKIP_THIS

#  include <algorithm>
#  include <cmath>
#  include <fstream>
#  include <initializer_list>
#  include <tuple>
#  include <vector>

#  include <agrum/base/io/GumBinaryIO.h>
#  include <agrum/base/io/GumJson.h>
#  include <agrum/base/io/GumVariableJson.h>

namespace gum::credal {
  template < GUM_Numeric GUM_SCALAR >
  GumCNReader< GUM_SCALAR >::GumCNReader(CredalNet< GUM_SCALAR >* cn,
                                         std::string_view         filename,
                                         bool                     binary) :
      _cn_(cn), _streamName_(filename), _parseDone_(false), _binary_(binary) {
    GUM_CONSTRUCTOR(GumCNReader)
  }

  template < GUM_Numeric GUM_SCALAR >
  GumCNReader< GUM_SCALAR >::GumCNReader(CredalNet< GUM_SCALAR >* cn) :
      _cn_(cn), _parseDone_(false), _binary_(false) {
    GUM_CONSTRUCTOR(GumCNReader)
  }

  template < GUM_Numeric GUM_SCALAR >
  GumCNReader< GUM_SCALAR >::~GumCNReader() {
    GUM_DESTRUCTOR(GumCNReader)
  }

  template < GUM_Numeric GUM_SCALAR >
  Size GumCNReader< GUM_SCALAR >::_proceedFromJson_(const nlohmann::json& content) {
    using Vertices = std::vector< std::vector< GUM_SCALAR > >;

    if (!content.is_object() || !content.contains("type") || content["type"] != "CN") {
      addError("Invalid GUM file format: expected the type 'CN'", _streamName_, 0, 0);
      return 1;
    }
    // a fast syntax string for every variable, or an object (version 2.0)
    const auto withObjects = detail::variablesMayBeObjects(content);
    if (!withObjects) {
      addError("Unsupported GumJsonVersion '" + detail::gumJsonVersionOf(content) + "'",
               _streamName_,
               0,
               0);
      return 1;
    }
    if (!content.contains("nodes") || !content.contains("parents")
        || !content.contains("credalSets")) {
      addError("Invalid GUM file format: missing 'nodes', 'parents' or 'credalSets' sections",
               _streamName_,
               0,
               0);
      return 1;
    }

    try {
      BayesNet< GUM_SCALAR > bn;
      for (const auto& node: content["nodes"])
        bn.add(*detail::variableFromGumJson< GUM_SCALAR >(node, *withObjects));
      bn.beginTopologyTransformation();
      for (const auto& [name, parents]: content["parents"].items())
        for (const auto& parent: parents)   // in the order of the variables of the CPT
          bn.addArc(parent.template get< std::string >(), name);
      bn.endTopologyTransformation();
      if (content.contains("properties"))
        for (const auto& [key, value]: content["properties"].items())
          bn.setProperty(key, value.template get< std::string >());

      const auto& credalSets = content["credalSets"];
      if (!credalSets.is_object() || credalSets.size() != bn.size())
        GUM_ERROR(InvalidArgument, "'credalSets' must give the credal sets of every node")

      // the bounds of the rows given by intervals, the envelope of the rows given by vertices, any
      // bounds for the rows given by constraints (replaced by setLinearConstraints)
      BayesNet< GUM_SCALAR >                             bmin(bn);
      BayesNet< GUM_SCALAR >                             bmax(bn);
      std::vector< std::tuple< NodeId, Idx, Vertices > > withVertices;
      std::vector< std::tuple< NodeId,
                               Idx,
                               Vertices,
                               std::vector< GUM_SCALAR >,
                               Vertices,
                               std::vector< GUM_SCALAR > > >
          withConstraints;
      for (const auto node: bn.nodes()) {
        const auto& name  = bn.variable(node).name();
        const Size  size  = bn.variable(node).domainSize();
        const Size  nrows = bn.cpt(node).domainSize() / size;
        if (!credalSets.contains(name) || !credalSets[name].is_array()
            || credalSets[name].size() != nrows)
          GUM_ERROR(InvalidArgument,
                    "'credalSets' must give " << nrows << " credal set(s) for '" << name << "'")

        std::vector< GUM_SCALAR > lower(nrows * size);
        std::vector< GUM_SCALAR > upper(nrows * size);
        for (Idx row = 0; row < nrows; ++row) {
          const auto& set   = credalSets[name][row];
          const auto  given = [&set](std::initializer_list< const char* > keys) {
            return std::ranges::any_of(keys, [&set](const char* key) { return set.contains(key); });
          };
          if (given({"vertices"}) + given({"min", "max"}) + given({"A", "b", "Aeq", "beq"}) > 1)
            GUM_ERROR(InvalidArgument,
                      "row " << row << " of '" << name << "': several descriptions of a credal set")
          Vertices bounds;   // the lower then the upper bounds of the row
          if (set.contains("vertices")) {
            auto vertices = set["vertices"].template get< Vertices >();
            if (vertices.empty() || vertices[0].size() != size)
              GUM_ERROR(InvalidArgument,
                        "row " << row << " of '" << name << "': vertices of size " << size)
            bounds = {vertices[0], vertices[0]};
            for (const auto& vertex: vertices) {
              if (vertex.size() != size)
                GUM_ERROR(InvalidArgument,
                          "row " << row << " of '" << name << "': vertices of size " << size)
              for (Idx k = 0; k < size; ++k) {
                bounds[0][k] = std::min(bounds[0][k], vertex[k]);
                bounds[1][k] = std::max(bounds[1][k], vertex[k]);
              }
            }
            withVertices.emplace_back(node, row, std::move(vertices));
          } else if (set.contains("min") && set.contains("max")) {
            bounds = {set["min"].template get< std::vector< GUM_SCALAR > >(),
                      set["max"].template get< std::vector< GUM_SCALAR > >()};
            if (bounds[0].size() != size || bounds[1].size() != size)
              GUM_ERROR(InvalidArgument,
                        "row " << row << " of '" << name << "': 'min' and 'max' of size " << size)
          } else if (set.contains("A") && set.contains("b") && set.contains("Aeq")
                     && set.contains("beq")) {
            withConstraints.emplace_back(node,
                                         row,
                                         set["A"].template get< Vertices >(),
                                         set["b"].template get< std::vector< GUM_SCALAR > >(),
                                         set["Aeq"].template get< Vertices >(),
                                         set["beq"].template get< std::vector< GUM_SCALAR > >());
            bounds = {std::vector< GUM_SCALAR >(size, 0), std::vector< GUM_SCALAR >(size, 1)};
          } else {
            GUM_ERROR(InvalidArgument,
                      "row " << row << " of '" << name
                             << "': 'vertices', 'min' and 'max', or 'A', 'b', 'Aeq' and 'beq'")
          }
          std::ranges::copy(bounds[0], lower.begin() + static_cast< std::ptrdiff_t >(row * size));
          std::ranges::copy(bounds[1], upper.begin() + static_cast< std::ptrdiff_t >(row * size));
        }
        bmin.cpt(node).fillWith(lower);
        bmax.cpt(node).fillWith(upper);
      }

      CredalNet< GUM_SCALAR > cn(bmin, bmax);
      for (const auto& [node, row, vertices]: withVertices)
        cn.setVertices(node, row, vertices);
      for (const auto& [node, row, A, b, Aeq, beq]: withConstraints)
        cn.setLinearConstraints(node, row, A, b, Aeq, beq);

      const auto cpts = content.value("cpt", nlohmann::json::object());
      for (const auto& [name, values]: cpts.items())
        if (!bn.exists(name)) GUM_ERROR(InvalidArgument, "'cpt': unknown node '" << name << "'")
      for (const auto node: bn.nodes()) {
        const auto& name = bn.variable(node).name();
        const auto& cpt  = cn._src_bn_.cpt(node);
        if (!cpts.contains(name)) {
          cpt.fillWith(cn._src_bn_min_.cpt(node));
          continue;
        }
        const auto values = cpts.at(name).template get< std::vector< GUM_SCALAR > >();
        if (values.size() != cpt.domainSize()
            || !std::ranges::all_of(values, [](const GUM_SCALAR p) { return std::isfinite(p); }))
          GUM_ERROR(InvalidArgument,
                    "'cpt' must give " << cpt.domainSize() << " finite values for '" << name << "'")
        cpt.fillWith(values);
      }

      if (content.contains("perturbations")) {
        const auto perturbation = [&](const char* key) {
          const auto value = content["perturbations"].at(key).template get< GUM_SCALAR >();
          if (!std::isfinite(value)) GUM_ERROR(InvalidArgument, "'perturbations': finite values")
          return value;
        };
        cn._epsilonMin_ = perturbation("min");
        cn._epsilonMax_ = perturbation("max");
        cn._epsilonMoy_ = perturbation("mean");
      }

      *_cn_       = std::move(cn);
      _parseDone_ = true;
    } catch (const gum::Exception& e) {
      addError(e.errorContent(), _streamName_, 0, 0);
      return 1;
    } catch (const std::exception& e) {   // a value of a wrong JSON type
      addError(e.what(), _streamName_, 0, 0);
      return 1;
    }
    return 0;
  }

  template < GUM_Numeric GUM_SCALAR >
  Size GumCNReader< GUM_SCALAR >::proceed() {
    if (_parseDone_) { return 0; }
    if (_streamName_.empty()) {
      GUM_ERROR(OperationNotAllowed,
                "GumCNReader was constructed without a filename: use proceedFromString() instead "
                "of proceed()")
    }
    std::ifstream file(_streamName_, _binary_ ? std::ios::binary : std::ios::in);
    if (!file.is_open()) { GUM_ERROR(IOError, "No such file " << _streamName_) }
    try {
      const auto content = _binary_ ? detail::parseGumBinary(detail::readVector(file))
                                    : detail::parseGumText(file);
      file.close();
      return _proceedFromJson_(content);
    } catch (const IOError& e) {   // not a JSON text or a msgpack content, a key written twice
      addException("Error parsing file: " + e.errorContent(), _streamName_);
      return 1;
    } catch (const std::exception& e) {
      addException(std::string("Error reading file: ") + e.what(), _streamName_);
      return 1;
    }
  }

  template < GUM_Numeric GUM_SCALAR >
  Size GumCNReader< GUM_SCALAR >::proceedFromString(std::string_view content) {
    if (_parseDone_) { return 0; }
    nlohmann::json j;
    try {
      j = detail::parseGumText(content);
    } catch (const IOError& e) {   // not a JSON text, a key written twice
      addException("Invalid JSON string: " + e.errorContent(), _streamName_);
      return 1;
    }
    return _proceedFromJson_(j);
  }

  template < GUM_Numeric GUM_SCALAR >
  void GumCNReader< GUM_SCALAR >::showElegantErrorsAndWarnings(std::ostream& stream) const {
    if (_parseDone_ || count() > 0) elegantErrorsAndWarnings(stream);
    else GUM_ERROR(OperationNotAllowed, "File not parsed yet")
  }

  template < GUM_Numeric GUM_SCALAR >
  void GumCNReader< GUM_SCALAR >::showErrorCounts(std::ostream& stream) const {
    if (_parseDone_ || count() > 0) syntheticResults(stream);
    else GUM_ERROR(OperationNotAllowed, "File not parsed yet")
  }
}   // namespace gum::credal

#endif   // DOXYGEN_SHOULD_SKIP_THIS
