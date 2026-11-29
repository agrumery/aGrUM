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


/**
 * @file
 * @brief Implementation of BNMutilation.
 *
 * @author Pierre-Henri WUILLEMIN(_at_LIP6)
 */

#include <algorithm>
#include <cmath>
#include <numeric>

#include <agrum/BN/algorithms/BNMutilation.h>

namespace gum {

  template < GUM_Numeric GUM_SCALAR >
  BNMutilation< GUM_SCALAR >::BNMutilation(const BayesNet< GUM_SCALAR >& bn) : _bn_(bn) {
    GUM_CONSTRUCTOR(BNMutilation);
  }

  template < GUM_Numeric GUM_SCALAR >
  BNMutilation< GUM_SCALAR >::~BNMutilation() {
    GUM_DESTRUCTOR(BNMutilation);
  }

  template < GUM_Numeric GUM_SCALAR >
  std::vector< GUM_SCALAR >
      BNMutilation< GUM_SCALAR >::_checkedValue_(const NodeId                     node,
                                                 const std::vector< GUM_SCALAR >& value) const {
    const auto& var = _bn_.variable(node);   // NotFound if node is not in the BN
    const auto  n   = var.domainSize();

    if (value.empty()) return std::vector< GUM_SCALAR >(n, GUM_SCALAR(1) / GUM_SCALAR(n));

    if (value.size() != n)
      GUM_ERROR(InvalidArgument,
                "The value given for '" << var.name() << "' has " << value.size()
                                        << " numbers instead of " << n << ".")
    if (std::any_of(value.begin(), value.end(), [](const GUM_SCALAR v) { return v < 0; }))
      GUM_ERROR(InvalidArgument,
                "The value given for '" << var.name() << "' has a negative number.")

    const bool is_likelihood = std::all_of(value.begin(), value.end(), [](const GUM_SCALAR v) {
      return v == GUM_SCALAR(0) || v == GUM_SCALAR(1);
    });
    const auto sum           = std::accumulate(value.begin(), value.end(), GUM_SCALAR(0));
    // the same tolerance as math.isclose in Python
    if (!is_likelihood
        && std::abs(sum - GUM_SCALAR(1))
               > GUM_SCALAR(1e-9) * std::max(GUM_SCALAR(1), std::abs(sum)))
      GUM_ERROR(InvalidArgument,
                "The value given for '"
                    << var.name() << "' is neither a distribution (sum = 1) nor a 0/1 likelihood.")
    if (sum == GUM_SCALAR(0))
      GUM_ERROR(InvalidArgument, "The likelihood given for '" << var.name() << "' is null.")

    return value;
  }

  template < GUM_Numeric GUM_SCALAR >
  Idx BNMutilation< GUM_SCALAR >::_hardIndex_(const std::vector< GUM_SCALAR >& value) {
    const auto one = std::find(value.begin(), value.end(), GUM_SCALAR(1));
    if (one == value.end()) return value.size();
    const auto ones  = std::count(value.begin(), value.end(), GUM_SCALAR(1));
    const auto zeros = std::count(value.begin(), value.end(), GUM_SCALAR(0));
    if (ones != 1 || std::size_t(ones + zeros) != value.size()) return value.size();
    return Idx(one - value.begin());
  }

  template < GUM_Numeric GUM_SCALAR >
  void BNMutilation< GUM_SCALAR >::addIntervention(const NodeId                     node,
                                                   const std::vector< GUM_SCALAR >& value) {
    auto checked = _checkedValue_(node, value);
    if (_interventions_.exists(node))
      GUM_ERROR(DuplicateElement,
                "'" << _bn_.variable(node).name() << "' already has an intervention.")
    if (_observations_.exists(node))
      GUM_ERROR(InvalidArgument,
                "'" << _bn_.variable(node).name()
                    << "' can not be both an intervention and an observation.")
    _interventions_.insert(node, std::move(checked));
  }

  template < GUM_Numeric GUM_SCALAR >
  void BNMutilation< GUM_SCALAR >::addIntervention(const std::string_view           name,
                                                   const std::vector< GUM_SCALAR >& value) {
    addIntervention(_bn_.idFromName(name), value);
  }

  template < GUM_Numeric GUM_SCALAR >
  void BNMutilation< GUM_SCALAR >::addObservation(const NodeId                     node,
                                                  const std::vector< GUM_SCALAR >& value) {
    auto checked = _checkedValue_(node, value);
    if (_observations_.exists(node))
      GUM_ERROR(DuplicateElement, "'" << _bn_.variable(node).name() << "' is already observed.")
    if (_interventions_.exists(node))
      GUM_ERROR(InvalidArgument,
                "'" << _bn_.variable(node).name()
                    << "' can not be both an intervention and an observation.")
    _observations_.insert(node, std::move(checked));
  }

  template < GUM_Numeric GUM_SCALAR >
  void BNMutilation< GUM_SCALAR >::addObservation(const std::string_view           name,
                                                  const std::vector< GUM_SCALAR >& value) {
    addObservation(_bn_.idFromName(name), value);
  }

  template < GUM_Numeric GUM_SCALAR >
  BayesNet< GUM_SCALAR > BNMutilation< GUM_SCALAR >::mutilatedBN() const {
    BayesNet< GUM_SCALAR > res(_bn_);

    // an intervention removes the arcs from the parents
    for (const auto& [node, value]: _interventions_)
      for (const auto par: _bn_.parents(node))
        res.eraseArc(par, node);

    // a hard value removes the arcs towards the children
    Instantiation hard;   // the hard values, on the variables of _bn_
    NodeSet       hard_nodes;
    for (const auto* values: {&_interventions_, &_observations_})
      for (const auto& [node, value]: *values)
        if (const auto idx = _hardIndex_(value); idx < value.size()) {
          hard.add(_bn_.variable(node));
          hard.chgVal(_bn_.variable(node), idx);
          hard_nodes.insert(node);
          for (const auto child: _bn_.children(node))
            if (res.existsArc(node, child)) res.eraseArc(node, child);
        }

    // a soft intervention replaces the CPT by the normalized value
    for (const auto& [node, value]: _interventions_)
      if (!hard_nodes.contains(node)) {
        const auto                sum = std::accumulate(value.begin(), value.end(), GUM_SCALAR(0));
        std::vector< GUM_SCALAR > normalized(value);
        for (auto& v: normalized)
          v /= sum;
        res.cpt(node).fillWith(normalized);
      }

    // the CPT of a child of a hard value is taken at the hard values of its parents (a child with
    // an intervention no longer depends on its parents)
    NodeSet children;
    for (const auto node: hard_nodes)
      for (const auto child: _bn_.children(node))
        if (!_interventions_.exists(child)) children.insert(child);
    for (const auto child: children) {
      const auto&   cpt = _bn_.cpt(child);
      Instantiation parents;
      for (const auto* var: cpt.variablesSequence())
        if (hard.contains(*var)) {
          parents.add(*var);
          parents.chgVal(*var, hard.val(*var));
        }
      res.cpt(child).fillWith(cpt.extract(parents));
    }

    // a hard intervention removes the variable
    for (const auto& [node, value]: _interventions_)
      if (hard_nodes.contains(node)) res.erase(node);

    return res;
  }

  template < GUM_Numeric GUM_SCALAR >
  NodeSet BNMutilation< GUM_SCALAR >::evidenceNodes() const {
    NodeSet res;
    for (const auto& [node, value]: _observations_)
      res.insert(node);
    for (const auto& [node, value]: _interventions_)
      if (_hardIndex_(value) == value.size()) res.insert(node);
    return res;
  }

  template < GUM_Numeric GUM_SCALAR >
  std::vector< GUM_SCALAR > BNMutilation< GUM_SCALAR >::evidence(const NodeId node) const {
    if (_observations_.exists(node)) return _observations_[node];
    if (_interventions_.exists(node)
        && _hardIndex_(_interventions_[node]) == _interventions_[node].size())
      return _interventions_[node];
    GUM_ERROR(NotFound, "Node " << node << " has no evidence in the mutilated Bayesian network.")
  }

}   // namespace gum
