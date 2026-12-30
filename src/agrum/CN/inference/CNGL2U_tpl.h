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
 * @brief Implementation of the algorithm GL2U (see CNGL2U).
 *
 * @author Pierre-Henri WUILLEMIN(_at_LIP6)
 */
#pragma once

#include <algorithm>
#include <utility>

#include <agrum/CN/inference/CNGL2U.h>

namespace gum {
  namespace credal {

    template < GUM_Numeric GUM_SCALAR >
    CredalNet< GUM_SCALAR >
        CNGL2U< GUM_SCALAR >::_addControls_(const CredalNet< GUM_SCALAR >& credalNet) {
      if (!credalNet.isSeparatelySpecified()) {
        GUM_ERROR(OperationNotAllowed, "CNGL2U is only available with separately specified nets")
      }
      credalNet.checkCredalSets();

      using Rows                 = std::vector< std::vector< std::vector< GUM_SCALAR > > >;
      const auto&             bn = credalNet.srcBN();
      CredalNet< GUM_SCALAR > res;
      NodeProperty< NodeId >  nodes;   // those of res (the ids of bn may be not contiguous)
      for (const auto node: bn.nodes())
        nodes.insert(node,
                     res.addVariable(bn.variable(node).name(), bn.variable(node).domainSize()));

      for (const auto node: bn.nodes()) {
        const auto  id          = nodes[node];
        const auto& rows        = credalNet.srcCredalSets()[node];
        Size        nbrVertices = 0;
        for (const auto& row: rows)
          nbrVertices += row.size();

        // the parents of X are those of its control node, in the same order
        const bool   precise = nbrVertices == rows.size();
        const NodeId child
            = precise ? id : res.addVariable(bn.variable(node).name() + "-c", nbrVertices);
        const auto& vars = bn.cpt(node).variablesSequence();
        for (Idx i = 1; i < vars.size(); ++i)
          res.addArc(nodes[bn.nodeId(*vars[i])], child);
        if (precise) {
          res.setAllVertices(id, rows);
          continue;
        }

        // the control node: any distribution over the vertices of the row of its parents
        res.addArc(child, id);
        Rows controlRows;
        Rows variableRows;
        for (const auto& row: rows) {
          controlRows.emplace_back();
          for (const auto& vertex: row) {
            controlRows.back().emplace_back(nbrVertices, GUM_SCALAR(0));
            controlRows.back().back()[variableRows.size()] = 1;
            variableRows.push_back({vertex});
          }
        }
        res.setAllVertices(child, controlRows);
        res.setAllVertices(id, variableRows);
      }
      return res;
    }

    template < GUM_Numeric GUM_SCALAR >
    CredalNet< GUM_SCALAR > CNGL2U< GUM_SCALAR >::_withOneBitPerState_(NodeId id, Idx first) const {
      using Rows      = std::vector< std::vector< std::vector< GUM_SCALAR > > >;
      const auto& bn  = _controlled_.srcBN();
      const Size  n   = bn.variable(id).domainSize();
      const auto  one = [](GUM_SCALAR p) { return std::vector< GUM_SCALAR >{1 - p, p}; };

      std::vector< Idx > states{first};
      for (Idx k = 0; k < n; ++k)
        if (k != first) states.push_back(k);

      CredalNet< GUM_SCALAR > res;
      std::vector< NodeId >   stateNodes;   // in the order of states
      NodeProperty< NodeId >  nodes;        // of the other variables
      for (const auto k: states)
        stateNodes.push_back(res.addVariable(bn.variable(id).name() + "-s" + std::to_string(k), 2));
      for (const auto node: bn.nodes())
        if (node != id)
          nodes.insert(node,
                       res.addVariable(bn.variable(node).name(), bn.variable(node).domainSize()));

      for (const auto node: bn.nodes()) {
        const auto& rows = _controlled_.srcCredalSets()[node];
        const auto& vars = bn.cpt(node).variablesSequence();

        if (node == id) {
          for (Idx i = 0; i < n; ++i) {
            for (Idx j = 1; j < vars.size(); ++j)
              res.addArc(nodes[bn.nodeId(*vars[j])], stateNodes[i]);
            for (Idx j = 0; j < i; ++j)
              res.addArc(stateNodes[j], stateNodes[i]);

            // P(X = states[i] | X is none of the former states), 0 if X is one of them
            Rows newRows;
            for (Idx former = 0; former < (Idx(1) << i); ++former)
              for (const auto& row: rows) {
                GUM_SCALAR lowest  = 1;
                GUM_SCALAR highest = 0;
                for (const auto& vertex: row) {
                  GUM_SCALAR p = 0;
                  if (former == 0) {
                    GUM_SCALAR left = 0;   // P(X is none of the former states)
                    for (Idx j = i; j < n; ++j)
                      left += vertex[states[j]];
                    p = (i + 1 == n || left <= 0)
                          ? GUM_SCALAR(1)
                          : std::min(GUM_SCALAR(1), vertex[states[i]] / left);
                  }
                  lowest  = std::min(lowest, p);
                  highest = std::max(highest, p);
                }
                newRows.push_back({one(lowest)});
                if (lowest < highest) newRows.back().push_back(one(highest));
              }
            res.setAllVertices(stateNodes[i], newRows);
          }
          continue;
        }

        // the row of X = states[k] is used when only the k-th node is 1 (the configurations with
        // another number of 1 are impossible)
        Size stride = 1;   // of X among the rows
        Size after  = 1;
        bool found  = false;
        for (Idx j = 1; j < vars.size(); ++j) {
          const auto parent = bn.nodeId(*vars[j]);
          if (parent == id) {
            found = true;
            continue;
          }
          res.addArc(nodes[parent], nodes[node]);
          (found ? after : stride) *= vars[j]->domainSize();
        }
        if (!found) {
          res.setAllVertices(nodes[node], rows);
          continue;
        }
        for (const auto stateNode: stateNodes)
          res.addArc(stateNode, nodes[node]);
        Rows newRows;
        for (Idx config = 0; config < (Idx(1) << n); ++config) {
          Idx state = states[0];
          for (Idx k = 0; k < n; ++k)
            if (config == (Idx(1) << k)) state = states[k];
          for (Idx a = 0; a < after; ++a)
            for (Idx b = 0; b < stride; ++b)
              newRows.push_back(rows[b + stride * (state + n * a)]);
        }
        res.setAllVertices(nodes[node], newRows);
      }
      return res;
    }

    template < GUM_Numeric GUM_SCALAR >
    void CNGL2U< GUM_SCALAR >::_propagate_(_Engine_&                         engine,
                                           const BinarizedNet< GUM_SCALAR >& bits,
                                           const CredalNet< GUM_SCALAR >&    net) {
      if (this->isEnabledEpsilon()) engine.setEpsilon(this->epsilon());
      else engine.disableEpsilon();
      if (this->isEnabledMinEpsilonRate()) engine.setMinEpsilonRate(this->minEpsilonRate());
      else engine.disableMinEpsilonRate();
      if (this->isEnabledMaxIter()) engine.setMaxIter(this->maxIter());
      else engine.disableMaxIter();
      if (this->isEnabledMaxTime()) engine.setMaxTime(this->maxTime());
      else engine.disableMaxTime();
      engine.setPeriodSize(this->periodSize());
      engine.setVerbosity(this->verbosity());

      for (const auto& [id, likelihood]: _infE_::evidence_) {
        const auto notNull = [](GUM_SCALAR v) { return v != GUM_SCALAR(0); };
        if (std::ranges::count_if(likelihood, notNull) != 1) {
          GUM_ERROR(OperationNotAllowed, "CNGL2U can only handle HARD evidences")
        }
        const auto  value    = Idx(std::ranges::find_if(likelihood, notNull) - likelihood.begin());
        const auto& bitNodes = bits.bits(net.idFromName(this->credalNet_->variable(id).name()));
        for (Idx b = 0; b < bitNodes.size(); ++b)
          engine.addEvidence(bitNodes[b], Idx((value >> b) & 1));
      }
      engine.makeInference();

      if (engine.nbrIterations() > this->current_step_) {
        this->current_step_ = engine.nbrIterations();
        _state_             = engine.stateApproximationScheme();
        if (this->verbosity()) this->history_ = engine.history();
      }
    }

    template < GUM_Numeric GUM_SCALAR >
    void CNGL2U< GUM_SCALAR >::makeInference() {
      if (_infE_::credalNetChanged_) { readCredalNet_(); }
      if (_infE_::resultsUpToDate_) { return; }
      this->resetResults_();
      _bitBounds_.clear();
      this->initApproximationScheme();

      const auto boundsOf = [](const _Engine_& engine, NodeId node) {
        const auto [lower, upper] = engine.posteriorBounds(node);
        std::pair< std::vector< GUM_SCALAR >, std::vector< GUM_SCALAR > > res;
        for (Instantiation i(lower); !i.end(); ++i)
          res.first.push_back(lower[i]);
        for (Instantiation i(upper); !i.end(); ++i)
          res.second.push_back(upper[i]);
        return res;
      };

      _Engine_ onBits(_binarized_);
      _propagate_(onBits, _bits_, _controlled_);

      for (const auto id: this->credalNet_->nodes()) {
        const auto controlledId = _controlled_.idFromName(this->credalNet_->variable(id).name());
        _bitBounds_.insert(id, {});
        for (const auto bit: _bits_.bits(controlledId))
          _bitBounds_[id].push_back(boundsOf(onBits, bit));

        auto& lower = _infE_::marginalMin_[id];
        auto& upper = _infE_::marginalMax_[id];
        if (const auto evidence = _infE_::evidence_.tryGet(id)) {
          for (Idx k = 0; k < evidence->size(); ++k)
            lower[k] = upper[k] = GUM_SCALAR((*evidence)[k] != GUM_SCALAR(0) ? 1 : 0);
        } else if (lower.size() == 2) {
          std::tie(lower, upper) = _bitBounds_[id][0];
        } else {
          for (Idx k = 0; k < lower.size(); ++k) {
            const auto                       net = _withOneBitPerState_(controlledId, k);
            const BinarizedNet< GUM_SCALAR > bits(net, false);
            const auto                       binarized = bits.toCredalNet();
            _Engine_                         engine(binarized);
            _propagate_(engine, bits, net);
            const auto name   = this->credalNet_->variable(id).name() + "-s" + std::to_string(k);
            const auto bounds = boundsOf(engine, binarized.idFromName(name));
            lower[k]          = bounds.first[1];
            upper[k]          = bounds.second[1];
          }
        }
      }

      this->stopApproximationScheme();
      this->current_state_ = _state_;

      _infE_::expectationsFromBounds_();
      if (_infE_::storeVertices_)
        for (const auto id: this->credalNet_->nodes()) {
          // the bounds of the states of the other variables may be inconsistent
          if (_infE_::marginalMin_[id].size() == 2)
            _infE_::marginalSets_[id]
                = IntervalMessage< GUM_SCALAR >(_infE_::marginalMin_[id], _infE_::marginalMax_[id])
                      .vertices();
          else _infE_::marginalSets_.erase(id);
        }
      _infE_::resultsUpToDate_ = true;
    }

    template < GUM_Numeric GUM_SCALAR >
    CNGL2U< GUM_SCALAR >::CNGL2U(const CredalNet< GUM_SCALAR >& credalNet) :
        InferenceEngine< GUM_SCALAR >::InferenceEngine(credalNet),
        _controlled_(_addControls_(credalNet)), _bits_(_controlled_, false),
        _binarized_(_bits_.toCredalNet()) {
      // the parameters of the propagations
      this->setFromConfiguration_("CNLoopy", false);

      GUM_CONSTRUCTOR(CNGL2U)
    }

    template < GUM_Numeric GUM_SCALAR >
    CNGL2U< GUM_SCALAR >::~CNGL2U() {
      GUM_DESTRUCTOR(CNGL2U)
    }

    template < GUM_Numeric GUM_SCALAR >
    void CNGL2U< GUM_SCALAR >::readCredalNet_() {
      _controlled_ = _addControls_(*this->credalNet_);
      _bits_       = BinarizedNet< GUM_SCALAR >(_controlled_, false);
      _binarized_  = _bits_.toCredalNet();
      _infE_::readCredalNet_();
    }

    template < GUM_Numeric GUM_SCALAR >
    void CNGL2U< GUM_SCALAR >::insertEvidenceFile(std::string_view path) {
      _infE_::insertEvidenceFile(path);
    }

    template < GUM_Numeric GUM_SCALAR >
    void CNGL2U< GUM_SCALAR >::onApproximationSchemeChanged_() {
      _infE_::resultsUpToDate_ = false;
    }

    template < GUM_Numeric GUM_SCALAR >
    std::string CNGL2U< GUM_SCALAR >::engineName() const {
      return "CNGL2U";
    }

    template < GUM_Numeric GUM_SCALAR >
    CredalNet< GUM_SCALAR > CNGL2U< GUM_SCALAR >::controlledCN() const {
      return _controlled_;
    }

    template < GUM_Numeric GUM_SCALAR >
    CredalNet< GUM_SCALAR > CNGL2U< GUM_SCALAR >::binarizedCN() const {
      return _binarized_;
    }

    template < GUM_Numeric GUM_SCALAR >
    std::pair< Tensor< GUM_SCALAR >, Tensor< GUM_SCALAR > >
        CNGL2U< GUM_SCALAR >::bitPosterior(NodeId id, Idx bit) const {
      this->checkResultsUpToDate_();
      if (!this->credalNet_->exists(id))
        GUM_ERROR(NotFound, id << " is not a node of the credal network")
      const auto& bounds = _bitBounds_[id];
      if (bit >= bounds.size()) {
        GUM_ERROR(OutOfBounds,
                  "'" << this->credalNet_->variable(id).name() << "' has no bit " << bit
                      << " (only " << bounds.size() << ")")
      }
      if (bounds.size() == 1) return this->posteriorBounds(id);
      Tensor< GUM_SCALAR > lower;
      const auto controlledId = _controlled_.idFromName(this->credalNet_->variable(id).name());
      lower.add(_bits_.bn().variable(_bits_.bits(controlledId)[bit]));
      Tensor< GUM_SCALAR > upper(lower);
      lower.fillWith(bounds[bit].first);
      upper.fillWith(bounds[bit].second);
      return {std::move(lower), std::move(upper)};
    }

    template < GUM_Numeric GUM_SCALAR >
    std::pair< Tensor< GUM_SCALAR >, Tensor< GUM_SCALAR > >
        CNGL2U< GUM_SCALAR >::bitPosterior(std::string_view varName, Idx bit) const {
      return bitPosterior(this->credalNet_->idFromName(varName), bit);
    }

  }   // namespace credal
}   // namespace gum
