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


#include <algorithm>
#include <cmath>
#include <filesystem>
#include <format>
#include <fstream>
#include <utility>

#include <agrum/CN/inference/CNLoopyPropagation.h>

namespace gum::credal {

  template < GUM_Numeric GUM_SCALAR >
  void CNLoopyPropagation< GUM_SCALAR >::saveInference(std::string_view path) {
    this->checkResultsUpToDate_();

    // the evidence file is opened before the result file is created
    const std::filesystem::path given{std::string(path)};
    const bool                  withEvidenceFile = given.extension() == ".evi";
    std::ifstream               evi;
    if (withEvidenceFile) {
      evi.open(given);
      if (!evi.good()) GUM_ERROR(NotFound, "saveInference: could not open the file " << path)
    }

    const auto    resPath = std::filesystem::path(given).replace_extension(".res");
    std::ofstream res(resPath, std::ios::out | std::ios::trunc);
    if (!res.good())
      GUM_ERROR(NotFound, "saveInference: could not write the file " << resPath.string())

    if (withEvidenceFile) {
      std::string line;
      while (evi.good()) {
        std::getline(evi, line);
        res << line << "\n";
      }
    }

    res << "[RESULTATS]"
        << "\n";

    for (const auto node: this->credalNet_->nodes()) {
      const auto& var = this->credalNet_->variable(node);
      res << "P(" << var.name() << " | e) = ";
      if (_infE_::evidence_.exists(node)) res << "(observe)";
      res << std::endl;

      const auto lower = _infE_::posteriorValues_(node, true);
      const auto upper = _infE_::posteriorValues_(node, false);
      res << "\t\t";
      for (Idx i = 0; i < var.domainSize(); ++i) {
        if (i > 0) res << " | ";
        res << std::format("{}  [ {}", var.label(i), lower[i]);
        if (lower[i] != upper[i]) res << std::format(", {}", upper[i]);
        res << " ]";
      }
      res << std::endl;
    }

    res.close();
  }

  template < GUM_Numeric GUM_SCALAR >
  void CNLoopyPropagation< GUM_SCALAR >::makeInference() {
    if (_infE_::credalNetChanged_) { readCredalNet_(); }
    // out-of-date results (another evidence): the messages are computed again from scratch
    if (!_infE_::resultsUpToDate_) { _inferenceUpToDate_ = false; }
    if (_inferenceUpToDate_) { return; }

    // the expectations and the vertices are bounds over the results of this inference only (a
    // former one, e.g. before a change of the approximation scheme, is forgotten)
    _infE_::initExpectations_();
    _infE_::dynamicExpMin_.clear();
    _infE_::dynamicExpMax_.clear();
    _infE_::initMarginalSets_();

    _initialize_();

    _infE_::initApproximationScheme();

    switch (_inferenceType_) {
      case InferenceType::nodeToNeighbours : _iterateByNodes_(); break;

      case InferenceType::ordered : _iterateByArcs_(false); break;

      case InferenceType::randomOrder : _iterateByArcs_(true); break;
    }

    // on a forest, the bounds are guaranteed only when no message changes: a small error is not
    // enough (a limit chosen by the user is respected)
    using enum ApproximationScheme::ApproximationSchemeSTATE;
    const auto state = this->stateApproximationScheme();
    if (_isForest_ && state != Limit && state != TimeLimit) _sendInOrder_();

    _updateMarginals_();
    _infE_::expectationsFromBounds_();
    if (_infE_::storeVertices_)
      for (const auto id: this->credalNet_->nodes())
        _infE_::marginalSets_[id]
            = _Message_(_infE_::marginalMin_[id], _infE_::marginalMax_[id]).vertices();

    _inferenceUpToDate_      = true;
    _infE_::resultsUpToDate_ = true;
  }

  template < GUM_Numeric GUM_SCALAR >
  void CNLoopyPropagation< GUM_SCALAR >::eraseAllEvidence() {
    _infE_::eraseAllEvidence();
    _inferenceUpToDate_ = false;
  }

  template < GUM_Numeric GUM_SCALAR >
  void CNLoopyPropagation< GUM_SCALAR >::_initialize_() {
    _nextActiveNodes_.clear();

    // the parents before their children: pi is computed from the pi of the parents
    for (const auto id: this->credalNet_->srcBN().topologicalOrder()) {
      const auto index = _indexes_[id];
      auto&      node  = _nodes_[index];
      node.observed.reset();
      if (const auto evidence = _infE_::evidence_.tryGet(id)) {
        const auto notNull = [](GUM_SCALAR v) { return v != GUM_SCALAR(0); };
        if (std::ranges::count_if(*evidence, notNull) != 1) {
          GUM_ERROR(OperationNotAllowed, "CNLoopyPropagation can only handle HARD evidences")
        }
        node.observed = Idx(std::ranges::find_if(*evidence, notNull) - evidence->begin());
      }

      for (Idx i = 0; i < node.parents.size(); ++i)
        node.toParents[i] = _Message_(_nodes_[node.parents[i]].cpt.size());
      node.piOutdated = true;
      node.toParentsOutdated.assign(node.parents.size(), true);

      _Message_ message = _pi_(index);
      if (node.observed) {
        std::vector< GUM_SCALAR > value(node.cpt.size(), 0);
        value[*node.observed] = 1;
        message               = _Message_(value, value);
      }
      for (const auto& [child, position]: node.children)
        _nodes_[child].fromParents[position] = message;

      if (node.observed || node.parents.empty() || node.children.empty())
        _nextActiveNodes_.insert(index);
    }
  }

  template < GUM_Numeric GUM_SCALAR >
  const typename CNLoopyPropagation< GUM_SCALAR >::_Message_&
      CNLoopyPropagation< GUM_SCALAR >::_pi_(Idx index) {
    auto& node = _nodes_[index];
    if (node.piOutdated) {
      typename IntervalCPT< GUM_SCALAR >::Messages messages;
      for (const auto& message: node.fromParents)
        messages.push_back(&message);
      node.pi         = node.cpt.pi(messages, _maxCombinations_);
      node.piOutdated = false;
    }
    return node.pi;
  }

  template < GUM_Numeric GUM_SCALAR >
  typename CNLoopyPropagation< GUM_SCALAR >::_Likelihood_
      CNLoopyPropagation< GUM_SCALAR >::_likelihood_(Idx index, const _Link_* except) const {
    const auto& node = _nodes_[index];
    const auto  n    = node.cpt.size();
    if (node.observed) {
      std::vector< GUM_SCALAR > value(n, 0);
      value[*node.observed] = 1;
      return {value, value};
    }

    std::vector< GUM_SCALAR > lower(n, 1);
    std::vector< GUM_SCALAR > upper(n, 1);
    for (const auto& [child, position]: node.children) {
      if (except != nullptr && except->child == child) continue;
      const auto& message = _nodes_[child].toParents[position];
      GUM_SCALAR  highest = 0;
      for (Idx i = 0; i < n; ++i) {
        lower[i] *= message.lower()[i];
        upper[i] *= message.upper()[i];
        highest = std::max(highest, upper[i]);
      }
      if (highest <= 0) {
        GUM_ERROR(IncompatibleEvidence, "the evidence has a null probability for a node")
      }
      // only the ratios matter: no underflow with many children
      for (Idx i = 0; i < n; ++i) {
        lower[i] /= highest;
        upper[i] /= highest;
      }
    }
    return {std::move(lower), std::move(upper)};
  }

  template < GUM_Numeric GUM_SCALAR >
  typename CNLoopyPropagation< GUM_SCALAR >::_Message_
      CNLoopyPropagation< GUM_SCALAR >::_combine_(Idx index, const _Likelihood_& likelihood) {
    const auto& [lower, upper] = likelihood;
    const auto isOne           = [](GUM_SCALAR v) { return v == GUM_SCALAR(1); };
    if (std::ranges::all_of(lower, isOne) && std::ranges::all_of(upper, isOne)) return _pi_(index);
    return _pi_(index).combine(lower, upper);
  }

  template < GUM_Numeric GUM_SCALAR >
  bool CNLoopyPropagation< GUM_SCALAR >::_isSilent_(Idx index) const {
    const auto& node = _nodes_[index];
    return !node.observed && node.parents.size() + node.children.size() == 1;
  }

  template < GUM_Numeric GUM_SCALAR >
  void CNLoopyPropagation< GUM_SCALAR >::_sendToChild_(const _Link_& link) {
    auto&      child  = _nodes_[link.child];
    const auto parent = child.parents[link.position];
    // the message of an observed node is constant too
    if (_nodes_[parent].observed || _isSilent_(parent)) return;

    auto message = _combine_(parent, _likelihood_(parent, &link));
    if (!_replace_(child.fromParents[link.position], std::move(message))) return;
    child.piOutdated = true;
    // the message to a parent does not depend on the message from this parent
    for (Idx i = 0; i < child.parents.size(); ++i)
      if (i != link.position) child.toParentsOutdated[i] = true;
    _nextActiveNodes_.insert(link.child);
  }

  template < GUM_Numeric GUM_SCALAR >
  void CNLoopyPropagation< GUM_SCALAR >::_sendToParent_(const _Link_& link) {
    if (_isSilent_(link.child)) return;
    auto& child = _nodes_[link.child];
    if (!child.toParentsOutdated[link.position]) return;

    const auto [lower, upper] = _likelihood_(link.child, nullptr);
    typename IntervalCPT< GUM_SCALAR >::Messages messages;
    for (const auto& message: child.fromParents)
      messages.push_back(&message);
    auto message = child.cpt.lambda(link.position, lower, upper, messages, _maxCombinations_);
    child.toParentsOutdated[link.position] = false;
    if (!_replace_(child.toParents[link.position], std::move(message))) return;
    // the likelihood of the parent changed
    const auto index  = child.parents[link.position];
    auto&      parent = _nodes_[index];
    parent.toParentsOutdated.assign(parent.parents.size(), true);
    _nextActiveNodes_.insert(index);
  }

  template < GUM_Numeric GUM_SCALAR >
  bool CNLoopyPropagation< GUM_SCALAR >::_replace_(_Message_& message, _Message_ newMessage) {
    if (newMessage == message) return false;
    for (Idx i = 0; i < message.size(); ++i)
      _change_ += std::abs(newMessage.lower()[i] - message.lower()[i])
                + std::abs(newMessage.upper()[i] - message.upper()[i]);
    message = std::move(newMessage);
    return true;
  }

  template < GUM_Numeric GUM_SCALAR >
  void CNLoopyPropagation< GUM_SCALAR >::_iterateByNodes_() {
    do {
      _change_               = 0;
      const auto activeNodes = std::exchange(_nextActiveNodes_, Set< Idx >());
      for (const auto index: activeNodes) {
        for (const auto& link: _nodes_[index].children)
          _sendToChild_(link);
        for (Idx i = 0; i < _nodes_[index].parents.size(); ++i)
          _sendToParent_({index, i});
      }

      _infE_::updateApproximationScheme();
    } while (_infE_::continueApproximationScheme(_change_ / (1 + _change_))
             && !_nextActiveNodes_.empty());

    // the scheme does not know that no message changes any more
    _infE_::stopApproximationScheme();
  }

  template < GUM_Numeric GUM_SCALAR >
  void CNLoopyPropagation< GUM_SCALAR >::_iterateByArcs_(bool shuffle) {
    auto       links = _links_;
    const auto n     = links.size();
    do {
      _change_ = 0;
      if (shuffle)
        for (Size i = 0; i < n / 2; ++i)
          std::swap(links[randomValue(n)], links[randomValue(n)]);

      for (const auto& link: links) {
        _sendToChild_(link);
        _sendToParent_(link);
      }

      _infE_::updateApproximationScheme();
    } while (_infE_::continueApproximationScheme(_change_ / (1 + _change_)));
  }

  template < GUM_Numeric GUM_SCALAR >
  void CNLoopyPropagation< GUM_SCALAR >::_sendInOrder_() {
    // to the first node of each component, then from it
    for (auto it = _traversal_.rbegin(); it != _traversal_.rend(); ++it) {
      if (it->second) _sendToParent_(it->first);
      else _sendToChild_(it->first);
    }
    for (const auto& [link, isChild]: _traversal_) {
      if (isChild) _sendToChild_(link);
      else _sendToParent_(link);
    }
  }

  template < GUM_Numeric GUM_SCALAR >
  void CNLoopyPropagation< GUM_SCALAR >::_updateMarginals_() {
    for (Idx index = 0; index < _nodes_.size(); ++index) {
      const auto& node = _nodes_[index];
      // the other impossible observations are detected by the messages to the parents
      if (node.observed && node.parents.empty() && _pi_(index).upper()[*node.observed] <= 0) {
        GUM_ERROR(IncompatibleEvidence, "the evidence has a null probability for a node")
      }
      const auto likelihood         = _likelihood_(index, nullptr);
      const auto marginal           = node.observed ? _Message_(likelihood.first, likelihood.second)
                                                    : _combine_(index, likelihood);
      _infE_::marginalMin_[node.id] = marginal.lower();
      _infE_::marginalMax_[node.id] = marginal.upper();
    }
  }

  template < GUM_Numeric GUM_SCALAR >
  const CredalNet< GUM_SCALAR >& CNLoopyPropagation< GUM_SCALAR >::_checkSpecification_(
      const CredalNet< GUM_SCALAR >& credalNet) {
    if (!credalNet.isSeparatelySpecified()) {
      GUM_ERROR(OperationNotAllowed,
                "CNLoopyPropagation is only available "
                "with separately specified nets");
    }
    return credalNet;
  }

  template < GUM_Numeric GUM_SCALAR >
  void CNLoopyPropagation< GUM_SCALAR >::_readNodes_() {
    const auto& bn   = this->credalNet_->srcBN();
    const auto& sets = this->credalNet_->srcCredalSets();
    _nodes_.clear();
    _indexes_.clear();
    _links_.clear();
    _traversal_.clear();

    for (const auto id: bn.nodes())
      _indexes_.insert(id, _indexes_.size());

    _nodes_.reserve(bn.size());
    for (const auto id: bn.nodes()) {
      const auto&         vars = bn.cpt(id).variablesSequence();   // the node, then its parents
      std::vector< Size > sizes;
      std::vector< Idx >  parents;
      std::vector< _Message_ > fromParents;
      for (Idx i = 1; i < vars.size(); ++i) {
        sizes.push_back(vars[i]->domainSize());
        parents.push_back(_indexes_[bn.nodeId(*vars[i])]);
        fromParents.emplace_back(vars[i]->domainSize());
      }
      _nodes_.push_back(_Node_{id,
                               IntervalCPT< GUM_SCALAR >(sizes, sets[id]),
                               std::move(parents),
                               {},
                               fromParents,
                               fromParents,
                               _Message_(vars[0]->domainSize()),
                               std::nullopt,
                               true,
                               std::vector< bool >(sizes.size(), true)});
    }

    for (const auto& arc: bn.arcs()) {
      const auto   head    = _indexes_[arc.head()];
      const auto   tail    = _indexes_[arc.tail()];
      const auto&  parents = _nodes_[head].parents;
      const _Link_ link{head, Idx(std::ranges::find(parents, tail) - parents.begin())};
      _links_.push_back(link);
      _nodes_[tail].children.push_back(link);
    }

    std::vector< bool > discovered(_nodes_.size(), false);
    Size                nbrComponents = 0;
    for (Idx first = 0; first < _nodes_.size(); ++first) {
      if (discovered[first]) continue;
      ++nbrComponents;
      discovered[first] = true;
      std::vector< Idx > nodes{first};
      const auto         discover = [&](Idx index, const _Link_& link, bool isChild) {
        if (discovered[index]) return;
        discovered[index] = true;
        nodes.push_back(index);
        _traversal_.emplace_back(link, isChild);
      };
      for (Idx k = 0; k < nodes.size(); ++k) {
        const auto  index = nodes[k];
        const auto& node  = _nodes_[index];
        for (const auto& link: node.children)
          discover(link.child, link, true);
        for (Idx i = 0; i < node.parents.size(); ++i)
          discover(node.parents[i], {index, i}, false);
      }
    }
    _isForest_ = _links_.size() + nbrComponents == _nodes_.size();
  }

  template < GUM_Numeric GUM_SCALAR >
  void CNLoopyPropagation< GUM_SCALAR >::readCredalNet_() {
    _inferenceUpToDate_ = false;
    _checkSpecification_(*this->credalNet_);
    _infE_::readCredalNet_();
    _readNodes_();
  }

  template < GUM_Numeric GUM_SCALAR >
  CNLoopyPropagation< GUM_SCALAR >::CNLoopyPropagation(const CredalNet< GUM_SCALAR >& credalNet) :
      InferenceEngine< GUM_SCALAR >::InferenceEngine(_checkSpecification_(credalNet)),
      _inferenceType_(InferenceType::nodeToNeighbours), _inferenceUpToDate_(false) {
    _readNodes_();

    // epsilon, minimal epsilon rate, maximum number of iterations, period size and verbosity (no
    // timeout)
    this->setFromConfiguration_("CNLoopy", false);

    GUM_CONSTRUCTOR(CNLoopyPropagation)
  }

  template < GUM_Numeric GUM_SCALAR >
  void CNLoopyPropagation< GUM_SCALAR >::onApproximationSchemeChanged_() {
    _inferenceUpToDate_ = false;   // the next inference starts again from the initial messages
  }

  template < GUM_Numeric GUM_SCALAR >
  std::string CNLoopyPropagation< GUM_SCALAR >::engineName() const {
    return "CNLoopyPropagation";
  }

  template < GUM_Numeric GUM_SCALAR >
  CNLoopyPropagation< GUM_SCALAR >::~CNLoopyPropagation() {
    GUM_DESTRUCTOR(CNLoopyPropagation)
  }

  template < GUM_Numeric GUM_SCALAR >
  void CNLoopyPropagation< GUM_SCALAR >::inferenceType(InferenceType inft) {
    _inferenceType_ = inft;
  }

  template < GUM_Numeric GUM_SCALAR >
  typename CNLoopyPropagation< GUM_SCALAR >::InferenceType
      CNLoopyPropagation< GUM_SCALAR >::inferenceType() {
    return _inferenceType_;
  }

  template < GUM_Numeric GUM_SCALAR >
  void CNLoopyPropagation< GUM_SCALAR >::insertEvidenceFile(std::string_view path) {
    InferenceEngine< GUM_SCALAR >::insertEvidenceFile(path);
  }

}   // namespace gum::credal
