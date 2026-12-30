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
 * @brief Implementation of the messages of the interval propagation (see IntervalMessage).
 *
 * @author Pierre-Henri WUILLEMIN(_at_LIP6)
 */
#pragma once

#include <algorithm>
#include <cmath>
#include <functional>
#include <numeric>
#include <utility>

#include <agrum/CN/tools/intervalMessage.h>

namespace gum {
  namespace credal {

    template < GUM_Numeric GUM_SCALAR >
    IntervalMessage< GUM_SCALAR >::IntervalMessage(Size size) :
        _lower_(size, GUM_SCALAR(1) / GUM_SCALAR(size)), _upper_(_lower_) {}

    template < GUM_Numeric GUM_SCALAR >
    IntervalMessage< GUM_SCALAR >::IntervalMessage(std::vector< GUM_SCALAR > lower,
                                                   std::vector< GUM_SCALAR > upper) :
        _lower_(std::move(lower)), _upper_(std::move(upper)) {
      if (_lower_.size() != _upper_.size()) {
        GUM_ERROR(SizeError,
                  "the lower bounds (" << _lower_.size() << ") and the upper bounds ("
                                       << _upper_.size() << ") must have the same size")
      }
      _tighten_();
    }

    template < GUM_Numeric GUM_SCALAR >
    Size IntervalMessage< GUM_SCALAR >::size() const {
      return _lower_.size();
    }

    template < GUM_Numeric GUM_SCALAR >
    const std::vector< GUM_SCALAR >& IntervalMessage< GUM_SCALAR >::lower() const {
      return _lower_;
    }

    template < GUM_Numeric GUM_SCALAR >
    const std::vector< GUM_SCALAR >& IntervalMessage< GUM_SCALAR >::upper() const {
      return _upper_;
    }

    template < GUM_Numeric GUM_SCALAR >
    void IntervalMessage< GUM_SCALAR >::_tighten_() {
      for (auto& l: _lower_)
        l = std::clamp(l, GUM_SCALAR(0), GUM_SCALAR(1));
      for (auto& u: _upper_)
        u = std::clamp(u, GUM_SCALAR(0), GUM_SCALAR(1));
      for (Idx i = 0; i < size(); ++i)
        if (_upper_[i] < _lower_[i]) std::swap(_lower_[i], _upper_[i]);

      const auto sumLower = std::accumulate(_lower_.begin(), _lower_.end(), GUM_SCALAR(0));
      const auto sumUpper = std::accumulate(_upper_.begin(), _upper_.end(), GUM_SCALAR(0));
      for (Idx i = 0; i < size(); ++i) {
        // a bound already tight up to rounding errors is kept as it was given (0.8, not 0.79999...)
        const auto tightLower = 1 - (sumUpper - _upper_[i]);
        const auto tightUpper = 1 - (sumLower - _lower_[i]);
        const auto lower      = tightLower > _lower_[i] + _precision_ ? tightLower : _lower_[i];
        const auto upper      = tightUpper < _upper_[i] - _precision_ ? tightUpper : _upper_[i];
        // crossed bounds are rounding errors on a (nearly) precise state: it is not changed
        if (lower <= upper) {
          _lower_[i] = lower;
          _upper_[i] = upper;
        }
      }
    }

    template < GUM_Numeric GUM_SCALAR >
    std::vector< Idx > IntervalMessage< GUM_SCALAR >::_order_(const GUM_SCALAR* values,
                                                              Size              size,
                                                              bool              increasing) {
      std::vector< Idx > order(size);
      std::iota(order.begin(), order.end(), Idx(0));
      std::ranges::sort(order, [values, increasing](Idx i, Idx j) {
        return increasing ? values[i] < values[j] : values[i] > values[j];
      });
      return order;
    }

    template < GUM_Numeric GUM_SCALAR >
    GUM_SCALAR IntervalMessage< GUM_SCALAR >::_fill_(const GUM_SCALAR*         values,
                                                     const std::vector< Idx >& order) const {
      GUM_SCALAR mass = 1;   // still to be given to the states
      GUM_SCALAR res  = 0;
      for (Idx i = 0; i < size(); ++i) {
        mass -= _lower_[i];
        res += _lower_[i] * values[i];
      }
      for (const auto i: order) {
        if (mass <= 0) break;
        const auto given = std::min(mass, _upper_[i] - _lower_[i]);
        mass -= given;
        res += given * values[i];
      }
      return res;
    }

    template < GUM_Numeric GUM_SCALAR >
    GUM_SCALAR IntervalMessage< GUM_SCALAR >::minExpectation(const GUM_SCALAR* values) const {
      return _fill_(values, _order_(values, size(), true));
    }

    template < GUM_Numeric GUM_SCALAR >
    GUM_SCALAR IntervalMessage< GUM_SCALAR >::maxExpectation(const GUM_SCALAR* values) const {
      return _fill_(values, _order_(values, size(), false));
    }

    template < GUM_Numeric GUM_SCALAR >
    std::vector< Idx > IntervalMessage< GUM_SCALAR >::_imprecise_() const {
      std::vector< Idx > res;
      for (Idx i = 0; i < size(); ++i)
        if (_upper_[i] - _lower_[i] > _precision_) res.push_back(i);
      return res;
    }

    template < GUM_Numeric GUM_SCALAR >
    double IntervalMessage< GUM_SCALAR >::maxNbrVertices() const {
      const auto n = _imprecise_().size();
      if (n <= 2) return n == 2 ? 2.0 : 1.0;
      return std::ldexp(double(n), int(n) - 1);
    }

    template < GUM_Numeric GUM_SCALAR >
    std::vector< std::vector< GUM_SCALAR > > IntervalMessage< GUM_SCALAR >::vertices() const {
      const auto imprecise = _imprecise_();
      if (imprecise.size() < 2) return {_lower_};   // a single distribution

      const GUM_SCALAR mass = 1 - std::accumulate(_lower_.begin(), _lower_.end(), GUM_SCALAR(0));

      // the largest mass that the states imprecise[k], imprecise[k+1]... can take
      std::vector< GUM_SCALAR > capacity(imprecise.size() + 1, 0);
      for (Idx k = imprecise.size(); k-- > 0;)
        capacity[k] = capacity[k + 1] + _upper_[imprecise[k]] - _lower_[imprecise[k]];

      std::vector< std::vector< GUM_SCALAR > > res;
      std::vector< GUM_SCALAR >                current(_lower_);
      // the state free takes the mass left by the other ones, each at one of its bounds
      const std::function< void(Idx, Idx, GUM_SCALAR) > explore
          = [&](Idx k, Idx free, GUM_SCALAR left) {
              if (left < -_precision_) return;
              if (left > capacity[k] + _upper_[free] - _lower_[free] + _precision_) return;
              if (k == imprecise.size()) {
                const auto width = _upper_[free] - _lower_[free];
                if (left > width + _precision_) return;
                // exactly at a bound if close to it: the same vertex is found with another state
                // free
                if (left <= _precision_) current[free] = _lower_[free];
                else if (left >= width - _precision_) current[free] = _upper_[free];
                else current[free] = _lower_[free] + left;
                res.push_back(current);
                current[free] = _lower_[free];
                return;
              }
              const auto i = imprecise[k];
              explore(k + 1, free, left);
              if (i != free) {
                current[i] = _upper_[i];
                explore(k + 1, free, left - (_upper_[i] - _lower_[i]));
                current[i] = _lower_[i];
              }
            };
      for (const auto free: imprecise)
        explore(0, free, mass);

      std::ranges::sort(res);   // a vertex with no state strictly between its bounds is found twice
      const auto duplicates = std::ranges::unique(res);
      res.erase(duplicates.begin(), duplicates.end());
      return res;
    }

    template < GUM_Numeric GUM_SCALAR >
    IntervalMessage< GUM_SCALAR > IntervalMessage< GUM_SCALAR >::combine(
        const std::vector< GUM_SCALAR >& lowerLikelihood,
        const std::vector< GUM_SCALAR >& upperLikelihood) const {
      const auto n = size();
      if (lowerLikelihood.size() != n || upperLikelihood.size() != n) {
        GUM_ERROR(SizeError, "a likelihood must have one value for each of the " << n << " states")
      }

      // the extreme sum of p[i] * values[i] over the states i != x, p[x] being given
      const auto others = [&](const std::vector< GUM_SCALAR >& values,
                              const std::vector< Idx >&        order,
                              Idx                              x,
                              GUM_SCALAR                       px) {
        GUM_SCALAR mass = 1 - px;
        GUM_SCALAR res  = 0;
        for (Idx i = 0; i < n; ++i)
          if (i != x) {
            mass -= _lower_[i];
            res += _lower_[i] * values[i];
          }
        for (const auto i: order) {
          if (mass <= 0) break;
          if (i == x) continue;
          const auto given = std::min(mass, _upper_[i] - _lower_[i]);
          mass -= given;
          res += given * values[i];
        }
        return res;
      };

      const auto decreasing = _order_(upperLikelihood.data(), n, false);
      const auto increasing = _order_(lowerLikelihood.data(), n, true);
      // a null denominator: only the state x is possible (lower bound), x is impossible (upper)
      std::vector< GUM_SCALAR > lower(n, 1);
      std::vector< GUM_SCALAR > upper(n, 0);
      bool                      possible = false;
      for (Idx x = 0; x < n; ++x) {
        const auto low      = _lower_[x] * lowerLikelihood[x];
        const auto lowTotal = low + others(upperLikelihood, decreasing, x, _lower_[x]);
        if (lowTotal > 0) lower[x] = low / lowTotal;

        const auto high = _upper_[x] * upperLikelihood[x];
        if (high > 0) {
          possible = true;
          upper[x] = high / (high + others(lowerLikelihood, increasing, x, _upper_[x]));
        }
      }
      if (!possible) {
        GUM_ERROR(IncompatibleEvidence, "the evidence has a null probability for a node")
      }
      return IntervalMessage(std::move(lower), std::move(upper));
    }

  }   // namespace credal
}   // namespace gum
