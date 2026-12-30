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
 * @brief Implementation of the credal sets of a node for the interval propagation (see
 * IntervalCPT).
 *
 * @author Pierre-Henri WUILLEMIN(_at_LIP6)
 */
#pragma once

#include <algorithm>
#include <cmath>
#include <utility>

#include <agrum/CN/tools/intervalCPT.h>

namespace gum {
  namespace credal {

    template < GUM_Numeric GUM_SCALAR >
    IntervalCPT< GUM_SCALAR >::IntervalCPT(const std::vector< Size >& parentSizes,
                                           const Rows&                rows) :
        _size_(rows.empty() || rows[0].empty() ? Size(0) : Size(rows[0][0].size())),
        _parentSizes_(parentSizes) {
      Size nbrRows = 1;
      for (const auto s: parentSizes)
        nbrRows *= s;
      if (rows.size() != nbrRows) {
        GUM_ERROR(SizeError, rows.size() << " rows given instead of " << nbrRows)
      }

      _rowMin_.resize(_size_ * nbrRows);
      _rowMax_.resize(_size_ * nbrRows);
      _first_.reserve(nbrRows + 1);
      _first_.push_back(0);
      for (Idx row = 0; row < nbrRows; ++row) {
        if (rows[row].empty()) { GUM_ERROR(SizeError, "no vertex in the row " << row) }
        for (const auto& vertex: rows[row]) {
          if (vertex.size() != _size_) {
            GUM_ERROR(SizeError,
                      "a vertex of the row " << row << " has not " << _size_ << " values")
          }
          _vertices_.insert(_vertices_.end(), vertex.begin(), vertex.end());
        }
        _first_.push_back(_first_.back() + rows[row].size());

        for (Idx x = 0; x < _size_; ++x) {
          const auto [low, high]
              = std::ranges::minmax(rows[row], {}, [x](const std::vector< GUM_SCALAR >& v) {
                  return v[x];
                });
          _rowMin_[x * nbrRows + row] = low[x];
          _rowMax_[x * nbrRows + row] = high[x];
        }
      }
    }

    template < GUM_Numeric GUM_SCALAR >
    Size IntervalCPT< GUM_SCALAR >::size() const {
      return _size_;
    }

    template < GUM_Numeric GUM_SCALAR >
    Size IntervalCPT< GUM_SCALAR >::nbrParents() const {
      return _parentSizes_.size();
    }

    template < GUM_Numeric GUM_SCALAR >
    void IntervalCPT< GUM_SCALAR >::_enumerate_(
        std::vector< GUM_SCALAR >&                      table,
        const std::vector< std::vector< GUM_SCALAR > >& vertices) {
      const Size                n = vertices[0].size();
      const Size                m = table.size() / n;
      std::vector< GUM_SCALAR > res;
      res.reserve(m * vertices.size());
      for (const auto& vertex: vertices)
        for (Idx j = 0; j < m; ++j) {
          GUM_SCALAR sum = 0;
          for (Idx i = 0; i < n; ++i)
            sum += vertex[i] * table[j * n + i];
          res.push_back(sum);
        }
      table = std::move(res);
    }

    template < GUM_Numeric GUM_SCALAR >
    void IntervalCPT< GUM_SCALAR >::_greedy_(std::vector< GUM_SCALAR >&           table,
                                             const IntervalMessage< GUM_SCALAR >& message,
                                             bool                                 minimize) {
      const Size n = message.size();
      const Size m = table.size() / n;
      for (Idx j = 0; j < m; ++j) {   // j <= j * n: the values still needed are not overwritten
        const auto* values = table.data() + j * n;
        table[j] = minimize ? message.minExpectation(values) : message.maxExpectation(values);
      }
      table.resize(m);
    }

    template < GUM_Numeric GUM_SCALAR >
    IntervalMessage< GUM_SCALAR > IntervalCPT< GUM_SCALAR >::pi(const Messages& messages,
                                                                Size maxCombinations) const {
      double combinations = 1;
      for (const auto* message: messages)
        combinations *= message->maxNbrVertices();
      const bool enumerate = combinations <= double(maxCombinations);

      std::vector< std::vector< std::vector< GUM_SCALAR > > > vertices;
      if (enumerate)
        for (const auto* message: messages)
          vertices.push_back(message->vertices());

      const auto extremes = [&](const std::vector< GUM_SCALAR >& bounds, bool minimize) {
        const Size                nbrRows = _first_.size() - 1;
        std::vector< GUM_SCALAR > res(_size_);
        for (Idx x = 0; x < _size_; ++x) {
          std::vector< GUM_SCALAR > table(bounds.begin() + x * nbrRows,
                                          bounds.begin() + (x + 1) * nbrRows);
          for (Idx i = 0; i < messages.size(); ++i)
            if (enumerate) _enumerate_(table, vertices[i]);
            else _greedy_(table, *messages[i], minimize);
          res[x] = minimize ? std::ranges::min(table) : std::ranges::max(table);
        }
        return res;
      };
      return IntervalMessage< GUM_SCALAR >(extremes(_rowMin_, true), extremes(_rowMax_, false));
    }

    template < GUM_Numeric GUM_SCALAR >
    IntervalMessage< GUM_SCALAR >
        IntervalCPT< GUM_SCALAR >::lambda(Idx                              parent,
                                          const std::vector< GUM_SCALAR >& lowerLikelihood,
                                          const std::vector< GUM_SCALAR >& upperLikelihood,
                                          const Messages&                  messages,
                                          Size                             maxCombinations) const {
      const Size parentSize = _parentSizes_[parent];

      // without information from the children, neither from the parents
      const auto l0 = lowerLikelihood[0];
      if (l0 > 0 && std::ranges::all_of(lowerLikelihood, [l0](auto l) { return l == l0; })
          && std::ranges::all_of(upperLikelihood, [l0](auto l) { return l == l0; }))
        return IntervalMessage< GUM_SCALAR >(parentSize);

      // the likelihoods used for the lower and the upper values: the corners of their box or, if
      // there are too many of them, its two extreme corners together (wider bounds)
      std::vector< Idx > imprecise;
      for (Idx x = 0; x < _size_; ++x)
        if (lowerLikelihood[x] < upperLikelihood[x]) imprecise.push_back(x);
      double     combinations = std::ldexp(1.0, int(imprecise.size()));
      const bool corners      = combinations <= double(maxCombinations);
      if (!corners) combinations = 1;
      const Size nbrCorners = Size(combinations);

      for (Idx i = 0; i < messages.size(); ++i)
        if (i != parent) combinations *= messages[i]->maxNbrVertices();
      const bool enumerate = combinations <= double(maxCombinations);
      std::vector< std::vector< std::vector< GUM_SCALAR > > > vertices(messages.size());
      if (enumerate)
        for (Idx i = 0; i < messages.size(); ++i)
          if (i != parent) vertices[i] = messages[i]->vertices();

      // the rows in the order of the tables below: parent is the slowest dimension
      const Size         nbrRows = _first_.size() - 1;
      std::vector< Idx > rowOf(nbrRows);
      Size               before = 1;
      for (Idx i = 0; i < parent; ++i)
        before *= _parentSizes_[i];
      const Size after = nbrRows / (before * parentSize);
      Idx        pos   = 0;
      for (Idx u = 0; u < parentSize; ++u)
        for (Idx k = 0; k < after; ++k)
          for (Idx j = 0; j < before; ++j)
            rowOf[pos++] = j + before * (u + parentSize * k);

      // a null denominator: only the state u is possible (lower bound), u is impossible (upper)
      std::vector< GUM_SCALAR > lower(parentSize, 1);
      std::vector< GUM_SCALAR > upper(parentSize, 0);
      bool                      possible = false;

      auto                      forMin = lowerLikelihood;
      auto                      forMax = corners ? lowerLikelihood : upperLikelihood;
      std::vector< GUM_SCALAR > tableMin(nbrRows);
      std::vector< GUM_SCALAR > tableMax(nbrRows);
      for (Size corner = 0; corner < nbrCorners; ++corner) {
        if (corners)
          for (Idx b = 0; b < imprecise.size(); ++b) {
            const auto x = imprecise[b];
            forMin[x] = forMax[x] = ((corner >> b) & 1) ? upperLikelihood[x] : lowerLikelihood[x];
          }

        // the extreme likelihoods over the vertices of each row
        tableMin.resize(nbrRows);
        tableMax.resize(nbrRows);
        for (Idx k = 0; k < nbrRows; ++k) {
          const auto row   = rowOf[k];
          bool       first = true;
          for (Idx v = _first_[row]; v < _first_[row + 1]; ++v) {
            GUM_SCALAR low  = 0;
            GUM_SCALAR high = 0;
            for (Idx x = 0; x < _size_; ++x) {
              low += forMin[x] * _vertices_[v * _size_ + x];
              high += forMax[x] * _vertices_[v * _size_ + x];
            }
            tableMin[k] = first ? low : std::min(tableMin[k], low);
            tableMax[k] = first ? high : std::max(tableMax[k], high);
            first       = false;
          }
        }

        for (Idx i = 0; i < messages.size(); ++i) {
          if (i == parent) continue;
          if (enumerate) {
            _enumerate_(tableMin, vertices[i]);
            _enumerate_(tableMax, vertices[i]);
          } else {
            _greedy_(tableMin, *messages[i], true);
            _greedy_(tableMax, *messages[i], false);
          }
        }

        // one table over the states of parent for each combination of vertices
        for (Idx start = 0; start < tableMin.size(); start += parentSize)
          for (Idx u = 0; u < parentSize; ++u) {
            GUM_SCALAR othersMin = 0;
            GUM_SCALAR othersMax = 0;
            for (Idx other = 0; other < parentSize; ++other)
              if (other != u) {
                othersMin += tableMin[start + other];
                othersMax += tableMax[start + other];
              }
            const auto low  = tableMin[start + u];
            const auto high = tableMax[start + u];
            if (low + othersMax > 0) lower[u] = std::min(lower[u], low / (low + othersMax));
            if (high > 0) {
              possible = true;
              upper[u] = std::max(upper[u], high / (high + othersMin));
            }
          }
      }
      if (!possible) {
        GUM_ERROR(IncompatibleEvidence, "the evidence has a null probability for a node")
      }
      return IntervalMessage< GUM_SCALAR >(std::move(lower), std::move(upper));
    }

  }   // namespace credal
}   // namespace gum
