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


/** @file
 * @brief Abstract class representing CredalNet inference engines
 * @author Matthieu HOURBRACQ and Pierre-Henri WUILLEMIN(_at_LIP6) and Christophe GONZALES(_at_AMU)
 */

#include <algorithm>
#include <charconv>
#include <cstdlib>
#include <format>
#include <map>
#include <numeric>
#include <sstream>
#include <string>
#include <system_error>
#include <vector>

#include <agrum/agrum.h>

#include <agrum/base/core/configuration/configuration.h>
#include <agrum/base/graphicalModels/inference/evidenceValues.h>
#include <agrum/CN/inference/inferenceEngine.h>

#include <agrum/base/core/utils_string.h>

namespace gum {
  namespace credal {

    /*template< GumScalar GUM_SCALAR >
    InferenceEngine< GUM_SCALAR >::InferenceEngine () : ApproximationScheme() {
      std::cout << "InferenceEngine construct ()" << std::endl;
      GUM_CONSTRUCTOR ( InferenceEngine )
    }*/

    template < GUM_Numeric GUM_SCALAR >
    InferenceEngine< GUM_SCALAR >::InferenceEngine(const CredalNet< GUM_SCALAR >& credalNet) :
        ApproximationScheme(), credalNet_(&credalNet) {
      checkNotEmpty_();
      credalNet_->checkCredalSets();

      dbnOpt_.setCNet(*credalNet_);

      initMarginals_();
      initExpectations_();

      GUM_CONSTRUCTOR(InferenceEngine);
    }

    template < GUM_Numeric GUM_SCALAR >
    InferenceEngine< GUM_SCALAR >::~InferenceEngine() {
      GUM_DESTRUCTOR(InferenceEngine);
    }

    template < GUM_Numeric GUM_SCALAR >
    const CredalNet< GUM_SCALAR >& InferenceEngine< GUM_SCALAR >::credalNet() const {
      return *credalNet_;
    }

    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::checkResultsUpToDate_() const {
      if (!resultsUpToDate_)
        GUM_ERROR(OperationNotAllowed,
                  "The results are not up to date: call makeInference (a credal inference is "
                  "never launched by a getter)")
    }

    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::checkVerticesStored_() const {
      if (!storeVertices_)
        GUM_ERROR(OperationNotAllowed,
                  "The vertices are not stored: call storeVertices(true) before makeInference")
      checkResultsUpToDate_();
    }

    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::resetResults_() {
      initMarginals_();
      initExpectations_();
      initMarginalSets_();
      dynamicExpMin_.clear();
      dynamicExpMax_.clear();
    }

    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::invalidateTensors() {
      credalNetChanged_ = true;
      resultsUpToDate_  = false;
    }

    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::checkNotEmpty_() const {
      if (credalNet_->size() == 0)
        GUM_ERROR(InvalidArgument, "no inference on a credal network without any node")
    }

    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::readCredalNet_() {
      checkNotEmpty_();
      credalNet_->checkCredalSets();
      dbnOpt_.setCNet(*credalNet_);
      resetResults_();
      credalNetChanged_ = false;
    }

    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::eraseAllEvidence() {
      resultsUpToDate_ = false;
      evidence_.clear();
      query_.clear();
      /*
          marginalMin_.clear();
          marginalMax_.clear();
          oldMarginalMin_.clear();
          oldMarginalMax_.clear();
      */
      initMarginals_();
      /*
          expectationMin_.clear();
          expectationMax_.clear();
      */
      initExpectations_();

      //  marginalSets_.clear();
      initMarginalSets_();

      dynamicExpMin_.clear();
      dynamicExpMax_.clear();

      //_modal.clear();

      //_t0.clear();
      //_t1.clear();
    }

    /*
    template< GumScalar GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::setIterStop ( const int &iter_stop ) {
      iterStop_ = iter_stop;
    }*/

    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::storeBNOpt(const bool value) {
      storeBNOpt_ = value;
    }

    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::storeVertices(const bool value) {
      storeVertices_ = value;

      if (value) {
        initMarginalSets_();
        resultsUpToDate_ = false;
      }
    }

    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::setRepetitiveInd(const bool repetitive) {
      bool oldValue  = repetitiveInd_;
      repetitiveInd_ = repetitive;

    template < GUM_Numeric GUM_SCALAR >
    bool InferenceEngine< GUM_SCALAR >::repetitiveInd() const {
      return false;
    }

    template < GUM_Numeric GUM_SCALAR >
    const std::vector< GUM_SCALAR >&
        InferenceEngine< GUM_SCALAR >::dynamicExpMin(std::string_view varName) const {
      return dynamicExpectationMin(varName);
    }

    template < GUM_Numeric GUM_SCALAR >
    const std::vector< GUM_SCALAR >&
        InferenceEngine< GUM_SCALAR >::dynamicExpMax(std::string_view varName) const {
      return dynamicExpectationMax(varName);
    }

    /*
        template< GumScalar GUM_SCALAR >
        int InferenceEngine< GUM_SCALAR >::iterStop () const {
          return iterStop_;
        }*/

    template < GUM_Numeric GUM_SCALAR >
    bool InferenceEngine< GUM_SCALAR >::storeVertices() const {
      return storeVertices_;
    }

    template < GUM_Numeric GUM_SCALAR >
    bool InferenceEngine< GUM_SCALAR >::storeBNOpt() const {
      return storeBNOpt_;
    }

    template < GUM_Numeric GUM_SCALAR >
    VarMod2BNsMap< GUM_SCALAR >* InferenceEngine< GUM_SCALAR >::getVarMod2BNsMap() {
      return &dbnOpt_;
    }

    template < GUM_Numeric GUM_SCALAR >
    bool InferenceEngine< GUM_SCALAR >::_readNamedValues_(const std::string&         line,
                                                          std::string&               name,
                                                          std::vector< GUM_SCALAR >& values) {
      std::istringstream words(line);
      if (!(words >> name)) return false;
      std::string rest;
      std::getline(words, rest);
      for (const auto v: parseDecimals(rest))
        values.push_back(GUM_SCALAR(v));
      return true;
    }

    template < GUM_Numeric GUM_SCALAR >
    bool InferenceEngine< GUM_SCALAR >::_isMarker_(const std::string& line,
                                                   std::string_view   marker) {
      std::istringstream words(line);
      std::string        first;
      return (words >> first) && first == marker;
    }

    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::insertModalsFile(std::string_view path) {
      std::ifstream mod_stream(std::string(path), std::ios::in);

      if (!mod_stream.good()) {
        GUM_ERROR(OperationNotAllowed,
                  "void InferenceEngine< GUM_SCALAR "
                  ">::insertModals(const std::string & path) : "
                  "could not open input file : "
                      << path);
      }

      // each line: the name of a variable, then its modalities
      std::map< std::string, std::vector< GUM_SCALAR > > modals;
      for (std::string line; std::getline(mod_stream, line);) {
        std::string               name;
        std::vector< GUM_SCALAR > values;
        if (_readNamedValues_(line, name, values)) modals[name] = std::move(values);
      }

      mod_stream.close();

      _insertModals_(modals);
    }

    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::insertModals(
        const std::map< std::string, std::vector< GUM_SCALAR > >& modals) {
      _insertModals_(modals);
    }

    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::_insertModals_(
        const std::map< std::string, std::vector< GUM_SCALAR > >& modals) {
      // every name is checked before anything is changed
      const auto& bn = credalNet_->srcBN();
      for (const auto& [name, values]: modals) {
        bool found = false;
        for (const auto node: bn.nodes()) {
          const auto& var      = bn.variable(node);
          const auto& var_name = var.name();
          if (var_name != name && var_name.substr(0, var_name.find('_')) != name) continue;
          found = true;
          if (var.domainSize() != values.size()) {
            GUM_ERROR(InvalidArgument,
                      "the " << values.size() << " modalities of '" << name
                             << "' do not match the domain size of " << var_name << " ("
                             << var.domainSize() << ")");
          }
        }
        if (!found) {
          GUM_ERROR(NotFound,
                    "no variable '" << name << "' (nor variables '" << name
                                    << "_t') in the credal network");
        }
      }

      modal_.clear();
      for (const auto& [name, values]: modals)
        modal_.insert(name, values);

      initExpectations_();
      resultsUpToDate_ = false;
    }

    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::insertEvidence(
        const std::map< std::string, std::vector< GUM_SCALAR > >& eviMap) {
      NodeProperty< std::vector< GUM_SCALAR > > evidence;
      for (const auto& [name, vals]: eviMap)
        evidence.insert(credalNet_->idFromName(name), vals);   // NotFound
      insertEvidence(evidence);
    }

    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::insertEvidence(
        const NodeProperty< std::vector< GUM_SCALAR > >& evidence) {
      // everything is checked before the former evidence is erased
      for (const auto& [id, vals]: evidence)
        checkEvidence_(id, vals);

      evidence_ = evidence;
      evidenceChanged_();
    }

    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::insertEvidenceFile(std::string_view path) {
      std::ifstream evi_stream(std::string(path), std::ios::in);

      if (!evi_stream.good()) {
        GUM_ERROR(IOError,
                  "void InferenceEngine< GUM_SCALAR "
                  ">::insertEvidence(const std::string & path) : could not "
                  "open input file : "
                      << path);
      }

      std::string line;
      while (evi_stream.good() && !_isMarker_(line, "[EVIDENCE]")) {
        getline(evi_stream, line);
      }

      // each line: the name of a variable, then its likelihood
      std::map< std::string, std::vector< GUM_SCALAR > > eviMap;
      while (evi_stream.good()) {
        getline(evi_stream, line);
        if (_isMarker_(line, "[QUERY]")) break;

        std::string               name;
        std::vector< GUM_SCALAR > values;
        if (_readNamedValues_(line, name, values)) eviMap[name] = std::move(values);
      }

      insertEvidence(eviMap);
    }

    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::insertQuery(
        const NodeProperty< std::vector< bool > >& query) {
      if (!query_.empty()) query_.clear();

      for (const auto& elt: query) {
        if (!credalNet_->exists(elt.first)) continue;

        query_.insert(elt.first, elt.second);
      }
    }

    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::insertQueryFile(std::string_view path) {
      std::ifstream evi_stream(std::string(path), std::ios::in);

      if (!evi_stream.good()) {
        GUM_ERROR(IOError,
                  "void InferenceEngine< GUM_SCALAR >::insertQuery(const "
                  "std::string & path) : could not open input file : "
                      << path);
      }

      // read in a local query: query_ is left unchanged if the file is refused
      query       queries;
      std::string line;
      while (evi_stream.good() && !_isMarker_(line, "[QUERY]")) {
        std::getline(evi_stream, line);
      }

      // each line: the name of a variable, then the queried modalities (all of them if none)
      while (std::getline(evi_stream, line)) {
        if (_isMarker_(line, "[EVIDENCE]")) break;

        std::istringstream words(line);
        std::string        name;
        if (!(words >> name)) continue;            // a blank line
        if (!credalNet_->exists(name)) continue;   // an unknown variable

        const NodeId node  = credalNet_->idFromName(name);
        const auto   dSize = credalNet_->variable(node).domainSize();

        std::vector< bool > values(dSize, false);
        bool                withModality = false;
        for (std::string word; words >> word;) {
          long       mod       = 0;
          const auto last      = word.data() + word.size();
          const auto [ptr, ec] = std::from_chars(word.data(), last, mod);
          if (ec != std::errc() || ptr != last)
            GUM_ERROR(InvalidArgument,
                      "query modality '" << word << "' of " << name << " is not an integer");
          if (mod < 0 || Size(mod) >= dSize)
            GUM_ERROR(OutOfBounds,
                      "void InferenceEngine< GUM_SCALAR "
                      ">::insertQuery(const std::string & path) : "
                      "query modality is negative or higher or equal to "
                      "cardinality");
          values[mod]  = true;
          withModality = true;
        }
        if (!withModality) values.assign(dSize, true);
        queries.insert(node, values);
      }

      evi_stream.close();
      query_ = std::move(queries);
    }

    template < GUM_Numeric GUM_SCALAR >
    Tensor< GUM_SCALAR >
        InferenceEngine< GUM_SCALAR >::posteriorMin(std::string_view varName) const {
      return posteriorMin(credalNet_->idFromName(varName));
    }

    template < GUM_Numeric GUM_SCALAR >
    Tensor< GUM_SCALAR >
        InferenceEngine< GUM_SCALAR >::posteriorMax(std::string_view varName) const {
      return posteriorMax(credalNet_->idFromName(varName));
    }

    template < GUM_Numeric GUM_SCALAR >
    Tensor< GUM_SCALAR >
        InferenceEngine< GUM_SCALAR >::marginalMin(std::string_view varName) const {
      return posteriorMin(varName);
    }

    template < GUM_Numeric GUM_SCALAR >
    Tensor< GUM_SCALAR >
        InferenceEngine< GUM_SCALAR >::marginalMax(std::string_view varName) const {
      return posteriorMax(varName);
    }

    template < GUM_Numeric GUM_SCALAR >
    Tensor< GUM_SCALAR > InferenceEngine< GUM_SCALAR >::marginalMin(const NodeId id) const {
      return posteriorMin(id);
    }

    template < GUM_Numeric GUM_SCALAR >
    Tensor< GUM_SCALAR > InferenceEngine< GUM_SCALAR >::marginalMax(const NodeId id) const {
      return posteriorMax(id);
    }

    template < GUM_Numeric GUM_SCALAR >
    gum::Tensor< GUM_SCALAR > InferenceEngine< GUM_SCALAR >::posteriorMin(const NodeId id) const {
      checkResultsUpToDate_();
      Tensor< GUM_SCALAR > res;
      res.add(credalNet_->variable(id));
      res.fillWith(posteriorValues_(id, true));
      return res;
    }

    template < GUM_Numeric GUM_SCALAR >
    gum::Tensor< GUM_SCALAR > InferenceEngine< GUM_SCALAR >::posteriorMax(const NodeId id) const {
      checkResultsUpToDate_();
      Tensor< GUM_SCALAR > res;
      res.add(credalNet_->variable(id));
      res.fillWith(posteriorValues_(id, false));
      return res;
    }

    template < GUM_Numeric GUM_SCALAR >
    std::pair< Tensor< GUM_SCALAR >, Tensor< GUM_SCALAR > >
        InferenceEngine< GUM_SCALAR >::posteriorBounds(const NodeId id) const {
      return {posteriorMin(id), posteriorMax(id)};
    }

    template < GUM_Numeric GUM_SCALAR >
    std::pair< Tensor< GUM_SCALAR >, Tensor< GUM_SCALAR > >
        InferenceEngine< GUM_SCALAR >::posteriorBounds(std::string_view varName) const {
      return posteriorBounds(credalNet_->idFromName(varName));
    }

    template < GUM_Numeric GUM_SCALAR >
    GUM_SCALAR InferenceEngine< GUM_SCALAR >::expectationMin(std::string_view varName) const {
      return expectationMin(credalNet_->idFromName(varName));
    }

    template < GUM_Numeric GUM_SCALAR >
    GUM_SCALAR InferenceEngine< GUM_SCALAR >::expectationMax(std::string_view varName) const {
      return expectationMax(credalNet_->idFromName(varName));
    }

    template < GUM_Numeric GUM_SCALAR >
    GUM_SCALAR InferenceEngine< GUM_SCALAR >::expectationMin(const NodeId id) const {
      return expectationBound_(id, true);
    }

    template < GUM_Numeric GUM_SCALAR >
    GUM_SCALAR InferenceEngine< GUM_SCALAR >::expectationMax(const NodeId id) const {
      return expectationBound_(id, false);
    }

    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::expectationsFromBounds_() {
      for (const auto& [id, values]: stateValues_) {
        expectationMin_[id] = extremeExpectation_(marginalMin_[id], marginalMax_[id], values, true);
        expectationMax_[id]
            = extremeExpectation_(marginalMin_[id], marginalMax_[id], values, false);
      }
      dynamicExpectations_();
    }

    template < GUM_Numeric GUM_SCALAR >
    GUM_SCALAR
        InferenceEngine< GUM_SCALAR >::extremeExpectation_(const std::vector< GUM_SCALAR >& lower,
                                                           const std::vector< GUM_SCALAR >& upper,
                                                           const std::vector< GUM_SCALAR >& values,
                                                           bool minimize) {
      std::vector< Idx > order(values.size());
      std::iota(order.begin(), order.end(), Idx(0));
      std::ranges::sort(order, [&values, minimize](Idx i, Idx j) {
        return minimize ? values[i] < values[j] : values[i] > values[j];
      });

      GUM_SCALAR mass        = 1;   // still to be given to the states
      GUM_SCALAR expectation = 0;
      const auto give        = [&](Idx state, GUM_SCALAR p) {
        p = std::clamp(p, GUM_SCALAR(0), mass);
        mass -= p;
        expectation += p * values[state];
      };

      for (const auto i: order)
        give(i, lower[i]);
      for (const auto i: order)
        give(i, upper[i] - lower[i]);
      give(order.front(), mass);   // not null only if the upper bounds sum to less than 1

      return expectation;
    }

    template < GUM_Numeric GUM_SCALAR >
    GUM_SCALAR InferenceEngine< GUM_SCALAR >::expectationBound_(NodeId id, bool lower) const {
      checkResultsUpToDate_();
      if (!credalNet_->exists(id)) GUM_ERROR(NotFound, id << " is not a node of the credal network")
      const auto& bounds = lower ? expectationMin_ : expectationMax_;
      if (!bounds.exists(id))
        GUM_ERROR(ArgumentError,
                  "The variable " << credalNet_->variable(id).name() << " is not numerical")
      return bounds[id];
    }

    template < GUM_Numeric GUM_SCALAR >
    const std::vector< GUM_SCALAR >&
        InferenceEngine< GUM_SCALAR >::dynamicExpectationMin(std::string_view varName) const {
      checkResultsUpToDate_();
      std::string errTxt = "const std::vector< GUM_SCALAR > & InferenceEngine< "
                           "GUM_SCALAR >::dynamicExpectationMin ( const std::string & "
                           "varName ) const : ";

      if (dynamicExpMin_.empty())
        GUM_ERROR(OperationNotAllowed, errTxt + "_dynamicExpectations() needs to be called before")

      auto p = dynamicExpMin_.tryGet(varName);
      if (!p /*dynamicExpMin_.find(varName) == dynamicExpMin_.end()*/)
        GUM_ERROR(NotFound, errTxt + "variable name not found : " << varName)

      return *p;
    }

    template < GUM_Numeric GUM_SCALAR >
    const std::vector< GUM_SCALAR >&
        InferenceEngine< GUM_SCALAR >::dynamicExpectationMax(std::string_view varName) const {
      checkResultsUpToDate_();
      std::string errTxt = "const std::vector< GUM_SCALAR > & InferenceEngine< "
                           "GUM_SCALAR >::dynamicExpectationMax ( const std::string & "
                           "varName ) const : ";

      if (dynamicExpMax_.empty())
        GUM_ERROR(OperationNotAllowed, errTxt + "_dynamicExpectations() needs to be called before")

      auto p = dynamicExpMax_.tryGet(varName);
      if (!p /*dynamicExpMin_.find(varName) == dynamicExpMin_.end()*/)
        GUM_ERROR(NotFound, errTxt + "variable name not found : " << varName)

      return *p;
    }

    template < GUM_Numeric GUM_SCALAR >
    const std::vector< std::vector< GUM_SCALAR > >&
        InferenceEngine< GUM_SCALAR >::vertices(const NodeId id) const {
      return marginalSets_[id];
    }

    template < GUM_Numeric GUM_SCALAR >
    std::vector< Tensor< GUM_SCALAR > >
        InferenceEngine< GUM_SCALAR >::posteriorVertices(const NodeId id) const {
      checkVerticesStored_();
      if (!credalNet_->exists(id)) GUM_ERROR(NotFound, id << " is not a node of the credal network")
      if (!marginalSets_.exists(id))
        GUM_ERROR(OperationNotAllowed,
                  "The vertices of '" << credalNet_->variable(id).name()
                                      << "' are not available with " << engineName())
      const auto&                         var = credalNet_->variable(id);
      std::vector< Tensor< GUM_SCALAR > > res;
      for (const auto& vertex: marginalSets_[id]) {
        Tensor< GUM_SCALAR > t;
        t.add(var);
        t.fillWith(vertex);
        res.push_back(std::move(t));
      }
      return res;
    }

    template < GUM_Numeric GUM_SCALAR >
    std::vector< Tensor< GUM_SCALAR > >
        InferenceEngine< GUM_SCALAR >::posteriorVertices(std::string_view varName) const {
      return posteriorVertices(credalNet_->idFromName(varName));
    }

    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::saveMarginals(std::string_view path) const {
      checkResultsUpToDate_();
      std::ofstream m_stream(std::string(path), std::ios::out | std::ios::trunc);

      if (!m_stream.good()) {
        GUM_ERROR(IOError,
                  "void InferenceEngine< GUM_SCALAR >::saveMarginals(const "
                  "std::string & path) const : could not open output file "
                  ": " << path);
      }

      for (const auto node: credalNet_->nodes()) {
        const auto lower = posteriorValues_(node, true);
        const auto upper = posteriorValues_(node, false);
        for (Size mod = 0; mod < lower.size(); mod++)
          m_stream << std::format("{} {} {} {}\n",
                                  credalNet_->variable(node).name(),
                                  mod,
                                  lower[mod],
                                  upper[mod]);
      }

      m_stream.close();
    }

    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::saveExpectations(std::string_view path) const {
      checkResultsUpToDate_();
      if (dynamicExpMin_.empty()) return;   // dynamicExpectations() not called

      std::ofstream m_stream(std::string(path), std::ios::out | std::ios::trunc);

      if (!m_stream.good()) {
        GUM_ERROR(IOError, "saveExpectations: could not open output file " << path);
      }

      // one line per variable: its name, then its expectations; the minima, then the maxima
      for (const auto* table: {&dynamicExpMin_, &dynamicExpMax_})
        for (const auto& [name, values]: *table) {
          m_stream << name;
          for (const auto v: values)
            m_stream << std::format(" {}", v);
          m_stream << '\n';
        }
    }

    template < GUM_Numeric GUM_SCALAR >
    std::string InferenceEngine< GUM_SCALAR >::toString() const {
      return std::format("{}{{nodes: {}, evidence: {}, queries: {}, results: {}}}",
                         engineName(),
                         credalNet_->size(),
                         evidence_.size(),
                         query_.size(),
                         resultsUpToDate_ ? "up to date" : "out of date");
    }

    template < GUM_Numeric GUM_SCALAR >
    const NodeProperty< std::vector< bool > >& InferenceEngine< GUM_SCALAR >::queries() const {
      return query_;
    }

    template < GUM_Numeric GUM_SCALAR >
    std::string InferenceEngine< GUM_SCALAR >::posteriorsToString() const {
      checkResultsUpToDate_();
      std::string output;

      for (const auto node: credalNet_->nodes()) {
        const auto& var     = credalNet_->variable(node);
        const auto  p_query = query_.tryGet(node);
        const auto  lower   = posteriorValues_(node, true);
        const auto  upper   = posteriorValues_(node, false);

        for (Idx mod = 0; mod < var.domainSize(); ++mod) {
          output += std::format("P({}={}|e) = [{}, {}]",
                                var.name(),
                                var.label(mod),
                                lower[mod],
                                upper[mod]);
          if (p_query && (*p_query)[mod]) output += " QUERY";
          output += '\n';
        }
      }

      return output;
    }

    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::saveVertices(std::string_view path) const {
      checkVerticesStored_();
      std::ofstream m_stream(std::string(path), std::ios::out | std::ios::trunc);

      if (!m_stream.good()) {
        GUM_ERROR(IOError, "saveVertices: could not open output file " << path);
      }

      for (const auto id: credalNet_->nodes()) {
        if (!marginalSets_.exists(id)) continue;
        m_stream << credalNet_->variable(id).name() << std::endl;

        for (const auto& elt2: marginalSets_[id]) {
          m_stream << "[";
          bool first = true;

          for (const auto& elt3: elt2) {
            if (!first) { m_stream << ","; }
            first = false;
            m_stream << std::format("{}", elt3);
          }

          m_stream << "]\n";
        }
      }

      m_stream.close();
    }

    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::initMarginals_() {
      marginalMin_.clear();
      marginalMax_.clear();
      oldMarginalMin_.clear();
      oldMarginalMax_.clear();
      nodes_.clear();

      for (auto node: credalNet_->srcBN().nodes()) {
        nodes_.push_back(node);
        auto dSize = credalNet_->srcBN().variable(node).domainSize();
        marginalMin_.insert(node, std::vector< GUM_SCALAR >(dSize, 1));
        oldMarginalMin_.insert(node, std::vector< GUM_SCALAR >(dSize, 1));

        marginalMax_.insert(node, std::vector< GUM_SCALAR >(dSize, 0));
        oldMarginalMax_.insert(node, std::vector< GUM_SCALAR >(dSize, 0));
      }

      // now that we know the sizes of marginalMin_ and marginalMax_, we can
      // dispatch their processes to the threads
      dispatchMarginalsToThreads_();
    }

    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::initMarginalSets_() {
      marginalSets_.clear();

      if (!storeVertices_) return;

      for (auto node: credalNet_->srcBN().nodes())
        marginalSets_.insert(node, std::vector< std::vector< GUM_SCALAR > >());
    }

    // since only monitored variables in modal_ will be alble to compute
    // expectations, it is useless to initialize those for all variables
    // modal_ variables will always be checked further, so it is not necessary
    // to
    // check it here, but doing so will use less memory
    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::initExpectations_() {
      expectationMin_.clear();
      expectationMax_.clear();
      stateValues_.clear();

      for (const auto id: credalNet_->nodes()) {
        const auto& var = credalNet_->variable(id);
        if (const auto p_modal = modalitiesOf_(modal_, var.name())) {
          stateValues_.insert(id, *p_modal);
        } else if (var.isNumerical()) {
          std::vector< GUM_SCALAR > values(var.domainSize());
          for (Idx i = 0; i < values.size(); ++i)
            values[i] = GUM_SCALAR(var.numerical(i));
          stateValues_.insert(id, std::move(values));
        } else {
          continue;
        }

        expectationMin_.insert(id, std::ranges::max(stateValues_[id]));
        expectationMax_.insert(id, std::ranges::min(stateValues_[id]));
      }
    }

    template < GUM_Numeric GUM_SCALAR >
    optional_ref< const std::vector< GUM_SCALAR > >
        InferenceEngine< GUM_SCALAR >::modalitiesOf_(const dynExpe&     modals,
                                                     const std::string& varName) {
      if (const auto p_modal = modals.tryGet(varName)) return p_modal;
      const auto delim = varName.find('_');
      if (delim == std::string::npos) return {};
      return modals.tryGet(varName.substr(0, delim));
    }

    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::dynamicExpectations() {
      dynamicExpectations_();
    }

    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::dynamicExpectations_() {
      // no expectations computed during inference
      if (expectationMin_.empty()) return;

      // already called by the algorithm or the user
      if (dynamicExpMax_.size() > 0 && dynamicExpMin_.size() > 0) return;

      // X_t (t a decimal number) is the step t of X; any other name is a single step
      struct Step {
        Size        step;
        std::string name;
        NodeId      node;
      };

      std::map< std::string, std::vector< Step > > groups;
      for (const auto id: credalNet_->nodes()) {
        if (!expectationMin_.exists(id)) continue;
        const auto& name  = credalNet_->variable(id).name();
        const auto  delim = name.find('_');
        Size        step  = 0;
        if (delim != std::string::npos) {
          const char* const first = name.data() + delim + 1;
          const char* const last  = name.data() + name.size();
          const auto [ptr, ec]    = std::from_chars(first, last, step);
          if (first != last && ec == std::errc() && ptr == last) {
            groups[name.substr(0, delim)].push_back({step, name, id});
            continue;
          }
        }
        groups[name].push_back({0, name, id});
      }

      // a group is dynamic if its steps are exactly 0..T and no variable is named base (the names
      // would collide); otherwise each variable keeps its name
      for (auto& [base, steps]: groups) {
        std::ranges::sort(steps, {}, &Step::step);
        bool dynamic
            = std::ranges::none_of(steps, [&base](const Step& s) { return s.name == base; });
        for (Size t = 0; t < steps.size(); ++t)
          dynamic = dynamic && steps[t].step == t;
        if (dynamic) {
          std::vector< GUM_SCALAR > lower, upper;
          for (const auto& s: steps) {
            lower.push_back(expectationMin_[s.node]);
            upper.push_back(expectationMax_[s.node]);
          }
          dynamicExpMin_.insert(base, std::move(lower));
          dynamicExpMax_.insert(base, std::move(upper));
          continue;
        }
        for (const auto& s: steps) {
          dynamicExpMin_.insert(s.name, {expectationMin_[s.node]});
          dynamicExpMax_.insert(s.name, {expectationMax_[s.node]});
        }
      }
    }

    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::repetitiveInit_() {
      t0_.clear();
      t1_.clear();

      // t = 0 vars belongs to t0_ as keys
      for (auto node: credalNet_->srcBN().internalDag().nodes()) {
        std::string var_name = credalNet_->srcBN().variable(node).name();
        auto        delim    = var_name.find_first_of("_");

        if (delim > var_name.size()) {
          GUM_ERROR(InvalidArgument,
                    "void InferenceEngine< GUM_SCALAR "
                    ">::repetitiveInit_() : the network does not "
                    "appear to be dynamic");
        }

        std::string time_step = var_name.substr(delim + 1, 1);

        if (time_step.compare("0") == 0) t0_.insert(node, std::vector< NodeId >());
      }

      // t = 1 vars belongs to either t0_ as member value or t1_ as keys
      for (const auto& node: credalNet_->srcBN().internalDag().nodes()) {
        std::string var_name  = credalNet_->srcBN().variable(node).name();
        auto        delim     = var_name.find_first_of("_");
        std::string time_step = var_name.substr(delim + 1, var_name.size());
        var_name              = var_name.substr(0, delim);
        delim                 = time_step.find_first_of("_");
        time_step             = time_step.substr(0, delim);

        if (time_step.compare("1") == 0) {
          bool found = false;

          for (const auto& elt: t0_) {
            std::string var_0_name = credalNet_->current_bn().variable(elt.first).name();
            delim                  = var_0_name.find_first_of("_");
            var_0_name             = var_0_name.substr(0, delim);

            if (var_name.compare(var_0_name) == 0) {
              const Tensor< GUM_SCALAR >* tensor(&credalNet_->srcBN().cpt(node));
              const Tensor< GUM_SCALAR >* tensor2(&credalNet_->srcBN().cpt(elt.first));

              if (tensor->domainSize() == tensor2->domainSize()) t0_[elt.first].push_back(node);
              else t1_.insert(node, std::vector< NodeId >());

              found = true;
              break;
            }
          }

          if (!found) { t1_.insert(node, std::vector< NodeId >()); }
        }
      }

      // t > 1 vars belongs to either t0_ or t1_ as member value
      for (auto node: credalNet_->srcBN().internalDag().nodes()) {
        std::string var_name  = credalNet_->srcBN().variable(node).name();
        auto        delim     = var_name.find_first_of("_");
        std::string time_step = var_name.substr(delim + 1, var_name.size());
        var_name              = var_name.substr(0, delim);
        delim                 = time_step.find_first_of("_");
        time_step             = time_step.substr(0, delim);

        if (time_step.compare("0") != 0 && time_step.compare("1") != 0) {
          std::string var_0_name;
          bool        found = false;

          for (const auto& elt: t0_) {
            std::string var_0_name = credalNet_->current_bn().variable(elt.first).name();
            delim                  = var_0_name.find_first_of("_");
            var_0_name             = var_0_name.substr(0, delim);

            if (var_name.compare(var_0_name) == 0) {
              const Tensor< GUM_SCALAR >* tensor(&credalNet_->srcBN().cpt(node));
              const Tensor< GUM_SCALAR >* tensor2(&credalNet_->srcBN().cpt(elt.first));

              if (tensor->domainSize() == tensor2->domainSize()) {
                t0_[elt.first].push_back(node);
                found = true;
                break;
              }
            }
          }

          if (!found) {
            for (const auto& elt: t1_) {
              std::string var_0_name = credalNet_->current_bn().variable(elt.first).name();
              auto        delim      = var_0_name.find_first_of("_");
              var_0_name             = var_0_name.substr(0, delim);

              if (var_name.compare(var_0_name) == 0) {
                const Tensor< GUM_SCALAR >* tensor(&credalNet_->srcBN().cpt(node));
                const Tensor< GUM_SCALAR >* tensor2(&credalNet_->srcBN().cpt(elt.first));

                if (tensor->domainSize() == tensor2->domainSize()) {
                  t1_[elt.first].push_back(node);
                  break;
                }
              }
            }
          }
        }
      }

    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::updateExpectations_(
        const NodeId&                    id,
        const std::vector< GUM_SCALAR >& vertex) {
      std::string var_name = credalNet_->current_bn().variable(id).name();
      auto        delim    = var_name.find_first_of("_");

      var_name = var_name.substr(0, delim);

      if (auto p_modal = modal_.tryGet(var_name)) {
        GUM_SCALAR exp   = 0;
        auto       vsize = vertex.size();

        for (Size mod = 0; mod < vsize; mod++)
          exp += vertex[mod] * (*p_modal)[mod];

        if (exp > expectationMax_[id]) expectationMax_[id] = exp;

        if (exp < expectationMin_[id]) expectationMin_[id] = exp;
      }
    }

    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::updateCredalSets_(const NodeId&                    id,
                                                          const std::vector< GUM_SCALAR >& vertex) {
      auto& nodeCredalSet = marginalSets_[id];
      auto  dsize         = vertex.size();

      bool         eq      = true;
      const double epsilon = config().epsilonStandard();

      for (auto it = nodeCredalSet.cbegin(), itEnd = nodeCredalSet.cend(); it != itEnd; ++it) {
        eq = true;

        for (Size i = 0; i < dsize; i++) {
          if (std::fabs(vertex[i] - (*it)[i]) > epsilon) {
            eq = false;
            break;
          }
        }

        if (eq) break;
      }

      if (!eq || nodeCredalSet.size() == 0) {
        nodeCredalSet.push_back(vertex);
      } else return;

      // because of next lambda return condition
      if (nodeCredalSet.size() == 1) return;

      // check that the point and all previously added ones are not inside the
      // actual
      // polytope
      auto itEnd = std::remove_if(
          nodeCredalSet.begin(),
          nodeCredalSet.end(),
          [&](const std::vector< GUM_SCALAR >& v) -> bool {
            for (auto jt       = v.cbegin(),
                      jtEnd    = v.cend(),
                      minIt    = marginalMin_[id].cbegin(),
                      minItEnd = marginalMin_[id].cend(),
                      maxIt    = marginalMax_[id].cbegin(),
                      maxItEnd = marginalMax_[id].cend();
                 jt != jtEnd && minIt != minItEnd && maxIt != maxItEnd;
                 ++jt, ++minIt, ++maxIt) {
              if ((std::fabs(*jt - *minIt) < epsilon || std::fabs(*jt - *maxIt) < epsilon)
                  && std::fabs(*minIt - *maxIt) > epsilon)
                return false;
            }
            return true;
          });

      nodeCredalSet.erase(itEnd, nodeCredalSet.end());
    }

    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::elimRedundantVertices_(const NodeId id) {
      auto& nodeCredalSet = marginalSets_[id];

      // with 2 states or 2 points, no point is a convex combination of the others
      if (nodeCredalSet.size() <= 2 || nodeCredalSet[0].size() <= 2) return;
      const auto dsize = nodeCredalSet[0].size();

      // there may be points on a facet of the polytope: convex combinations of its vertices
      LRSWrapper< GUM_SCALAR > lrsWrapper;
      lrsWrapper.setUpV((unsigned int)dsize, (unsigned int)(nodeCredalSet.size()));

      for (const auto& vtx: nodeCredalSet)
        lrsWrapper.fillV(vtx);

      lrsWrapper.elimRedundVrep();

      marginalSets_[id] = lrsWrapper.getOutput();
    }

    template < GUM_Numeric GUM_SCALAR >
    const NodeProperty< std::vector< NodeId > >&
        InferenceEngine< GUM_SCALAR >::getT0Cluster() const {
      return t0_;
    }

    template < GUM_Numeric GUM_SCALAR >
    const NodeProperty< std::vector< NodeId > >&
        InferenceEngine< GUM_SCALAR >::getT1Cluster() const {
      return t1_;
    }

    template < GUM_Numeric GUM_SCALAR >
    const GUM_SCALAR InferenceEngine< GUM_SCALAR >::computeEpsilon_() {
      // compute the number of threads and prepare for the result
      const Size                nb_threads = ThreadExecutor::nbRunningThreadsExecutors() == 0
                                               ? this->threadRanges_.size() - 1
                                               : 1;   // no nested multithreading
      std::vector< GUM_SCALAR > tEps(nb_threads, GUM_SCALAR(0));

      // create the function to be executed by the threads
      auto threadedEps = [this, &tEps](const std::size_t                           this_thread,
                                       const std::size_t                           nb_threads,
                                       const std::vector< std::pair< Idx, Idx > >& ranges) {
        auto&      this_tEps = tEps[this_thread];
        GUM_SCALAR delta;

        // below, we will loop over indices i and j of marginalMin_ and
        // marginalMax_. Index i represents the node nodes_[pos] and j allow to parse their
        // domain. To parse all the domains of all the nodes, we should theorically
        // use 2 loops. However, here, we will use one loop: we start with node i
        // and parse its domain with index j. When this is done, we move to the
        // next node, and so on. The underlying idea is that, by doing so, we
        // need not parse in this function the whole domain of a node: we can start
        // the loop at a given value of node i and complete the loop on another
        // value of another node. These values are computed in Vector threadRanges_
        // by Method dispatchMarginalsToThreads_(), which dispatches the loops
        // among threads
        auto       pos         = ranges[this_thread].first;
        auto       i           = this->nodes_[pos];
        auto       j           = ranges[this_thread].second;
        auto       domain_size = this->marginalMax_[i].size();
        const auto end_pos     = ranges[this_thread + 1].first;
        const auto end_j       = ranges[this_thread + 1].second;

        while ((pos < end_pos) || (j < end_j)) {
          // on min
          delta     = marginalMin_[i][j] - oldMarginalMin_[i][j];
          delta     = (delta < 0) ? (-delta) : delta;
          this_tEps = (this_tEps < delta) ? delta : this_tEps;

          // on max
          delta     = marginalMax_[i][j] - oldMarginalMax_[i][j];
          delta     = (delta < 0) ? (-delta) : delta;
          this_tEps = (this_tEps < delta) ? delta : this_tEps;

          oldMarginalMin_[i][j] = marginalMin_[i][j];
          oldMarginalMax_[i][j] = marginalMax_[i][j];

          if (++j == domain_size) {
            j = 0;
            if (++pos < this->nodes_.size()) {
              i           = this->nodes_[pos];
              domain_size = this->marginalMax_[i].size();
            }
          }
        }
      };

      // launch the threads
      ThreadExecutor::execute(
          nb_threads,
          threadedEps,
          (nb_threads == 1) ? std::vector< std::pair< Idx, Idx > >{{0, 0}, {this->nodes_.size(), 0}}
                            : this->threadRanges_);

      // aggregate all the results
      GUM_SCALAR eps = tEps[0];
      for (const auto nb: tEps)
        if (eps < nb) eps = nb;

      return eps;
    }

    /*
      // old openMP code:
      GUM_SCALAR eps = 0;
      #pragma omp parallel
      {
        GUM_SCALAR tEps = 0;
        GUM_SCALAR delta;

        /// int tId = getThreadNumber();
        int nsize = int(marginalMin_.size());

        #pragma omp for

        for (int i = 0; i < nsize; i++) {
          auto dSize = marginalMin_[i].size();

          for (Size j = 0; j < dSize; j++) {
            // on min
            delta = marginalMin_[i][j] - oldMarginalMin_[i][j];
            delta = (delta < 0) ? (-delta) : delta;
            tEps  = (tEps < delta) ? delta : tEps;

            // on max
            delta = marginalMax_[i][j] - oldMarginalMax_[i][j];
            delta = (delta < 0) ? (-delta) : delta;
            tEps  = (tEps < delta) ? delta : tEps;

            oldMarginalMin_[i][j] = marginalMin_[i][j];
            oldMarginalMax_[i][j] = marginalMax_[i][j];
          }
        }   // end of : all variables

        #pragma omp critical(epsilon_max)
        {
        #pragma omp flush(eps)
          eps = (eps < tEps) ? tEps : eps;
        }
      }

      return eps;
    }
    */


    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::dispatchMarginalsToThreads_() {
      // we compute the number of elements in the 2 loops (over i,j in marginalMin_[i][j])
      Size nb_elements = 0;
      for (const auto& marg_i: this->marginalMin_)
        nb_elements += marg_i.second.size();

      // distribute evenly the elements among the threads
      auto nb_threads = ThreadNumberManager::getNumberOfThreads();
      if (nb_elements < nb_threads) nb_threads = nb_elements;

      // the result is a vector of pairs (position in nodes_, Idx). For thread number i, the
      // pair at index i is the beginning of the range that the thread will have to process: this
      // is the part of the marginal distribution vector of this node starting at index Idx.
      // The pair at index i+1 is the end of this range (not included)
      threadRanges_.clear();
      threadRanges_.reserve(nb_threads + 1);

      // try to balance the number of elements among the threads
      Idx nb_elts_par_thread = nb_elements / nb_threads;
      Idx rest_elts          = nb_elements - nb_elts_par_thread * nb_threads;

      Idx  current_pos          = 0;
      Idx  current_domain_index = 0;
      Size current_domain_size  = this->marginalMin_[nodes_[0]].size();
      threadRanges_.emplace_back(current_pos, current_domain_index);

      for (Idx i = Idx(0); i < nb_threads; ++i) {
        // compute the end of the threads, assuming that the current node has a domain
        // sufficiently large
        current_domain_index += nb_elts_par_thread;
        if (rest_elts != Idx(0)) {
          ++current_domain_index;
          --rest_elts;
        }

        // if the current node is not sufficient to hold all the elements that
        // the current thread should process. So we should add elements of the
        // next nodes
        while (current_domain_index >= current_domain_size) {
          current_domain_index -= current_domain_size;
          ++current_pos;
          if (current_pos != nodes_.size()) {
            current_domain_size = this->marginalMin_[nodes_[current_pos]].size();
          }
        }

        // now we can store the range if elements
        threadRanges_.emplace_back(current_pos, current_domain_index);
      }
    }

    template < GUM_Numeric GUM_SCALAR >
    void
        InferenceEngine< GUM_SCALAR >::checkEvidence_(NodeId                           id,
                                                      const std::vector< GUM_SCALAR >& vals) const {
      const auto& bn = credalNet_->srcBN();
      if (!bn.exists(id)) GUM_ERROR(UndefinedElement, id << " is not a node of the network.")
      const auto& var = bn.variable(id);
      if (vals.size() != var.domainSize())
        GUM_ERROR(InvalidArgument,
                  "The evidence on '" << var.name() << "' has " << vals.size()
                                      << " values instead of " << var.domainSize() << ".")
      checkEvidenceValues(vals, "evidence on '" + var.name() + "'");
    }

    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::evidenceChanged_() {
      resultsUpToDate_ = false;
      // forces the computation of the begin iterator to avoid subsequent data races
      // @TODO make HashTableConstIterator constructors thread safe
      evidence_.begin();
    }

    template < GUM_Numeric GUM_SCALAR >
    std::vector< GUM_SCALAR > InferenceEngine< GUM_SCALAR >::posteriorValues_(NodeId id,
                                                                              bool   lower) const {
      if (!credalNet_->exists(id)) GUM_ERROR(NotFound, id << " is not a node of the credal network")
      return lower ? marginalMin_[id] : marginalMax_[id];
    }

    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::addEvidence(NodeId                           id,
                                                    const std::vector< GUM_SCALAR >& vals) {
      checkEvidence_(id, vals);
      if (evidence_.exists(id))
        GUM_ERROR(InvalidArgument,
                  "'" << credalNet_->srcBN().variable(id).name() << "' already has an evidence.")
      evidence_.insert(id, vals);
      evidenceChanged_();
    }

    template < GUM_Numeric GUM_SCALAR >
    std::vector< GUM_SCALAR > InferenceEngine< GUM_SCALAR >::hardEvidence_(NodeId id,
                                                                           Idx    val) const {
      if (!credalNet_->srcBN().exists(id))
        GUM_ERROR(UndefinedElement, id << " is not a node of the network.")
      const auto& var = credalNet_->srcBN().variable(id);
      if (val >= var.domainSize())
        GUM_ERROR(InvalidArgument, "'" << var.name() << "' has fewer possible values than " << val)
      std::vector< GUM_SCALAR > vals(var.domainSize(), 0);
      vals[val] = 1;
      return vals;
    }

    template < GUM_Numeric GUM_SCALAR >
    std::pair< NodeId, std::vector< GUM_SCALAR > >
        InferenceEngine< GUM_SCALAR >::tensorEvidence_(const Tensor< GUM_SCALAR >& pot) const {
      if (pot.nbrDim() != 1)
        GUM_ERROR(InvalidArgument, "The evidence " << pot << " is not mono-dimensional.")
      const auto  id  = credalNet_->srcBN().idFromName(pot.variable(0).name());
      const auto& var = credalNet_->srcBN().variable(id);
      if (pot.variable(0).domainSize() != var.domainSize())
        GUM_ERROR(InvalidArgument,
                  "The evidence on '" << var.name() << "' has " << pot.variable(0).domainSize()
                                      << " values instead of " << var.domainSize() << ".")
      std::vector< GUM_SCALAR > vals(var.domainSize(), 0);
      Instantiation             I(pot);
      for (I.setFirst(); !I.end(); I.inc()) {
        vals[I.val(0)] = pot[I];
      }
      return {id, std::move(vals)};
    }

    /// adds a new hard evidence on node id
    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::addEvidence(NodeId id, const Idx val) {
      addEvidence(id, hardEvidence_(id, val));
    }

    /// adds a new hard evidence on node named nodeName
    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::addEvidence(std::string_view nodeName, const Idx val) {
      addEvidence(credalNet_->srcBN().idFromName(nodeName), val);
    }

    /// adds a new hard evidence on node id
    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::addEvidence(NodeId id, std::string_view label) {
      addEvidence(id, credalNet_->srcBN().variable(id)[label]);
    }

    /// adds a new hard evidence on node named nodeName
    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::addEvidence(std::string_view nodeName,
                                                    std::string_view label) {
      const NodeId id = credalNet_->srcBN().idFromName(nodeName);
      addEvidence(id, credalNet_->srcBN().variable(id)[label]);
    }

    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::addEvidence(std::string_view                 nodeName,
                                                    const std::vector< GUM_SCALAR >& vals) {
      addEvidence(credalNet_->srcBN().idFromName(nodeName), vals);
    }

    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::addEvidence(const Tensor< GUM_SCALAR >& pot) {
      const auto [id, vals] = tensorEvidence_(pot);
      addEvidence(id, vals);
    }

    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::chgEvidence(NodeId                           id,
                                                    const std::vector< GUM_SCALAR >& vals) {
      checkEvidence_(id, vals);
      if (!evidence_.exists(id))
        GUM_ERROR(InvalidArgument,
                  "'" << credalNet_->srcBN().variable(id).name() << "' has no evidence to change.")
      evidence_[id] = vals;
      evidenceChanged_();
    }

    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::chgEvidence(NodeId id, const Idx val) {
      chgEvidence(id, hardEvidence_(id, val));
    }

    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::chgEvidence(std::string_view nodeName, const Idx val) {
      chgEvidence(credalNet_->srcBN().idFromName(nodeName), val);
    }

    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::chgEvidence(NodeId id, std::string_view label) {
      chgEvidence(id, credalNet_->srcBN().variable(id)[label]);
    }

    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::chgEvidence(std::string_view nodeName,
                                                    std::string_view label) {
      chgEvidence(credalNet_->srcBN().idFromName(nodeName), label);
    }

    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::chgEvidence(std::string_view                 nodeName,
                                                    const std::vector< GUM_SCALAR >& vals) {
      chgEvidence(credalNet_->srcBN().idFromName(nodeName), vals);
    }

    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::chgEvidence(const Tensor< GUM_SCALAR >& pot) {
      const auto [id, vals] = tensorEvidence_(pot);
      chgEvidence(id, vals);
    }

    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::eraseEvidence(NodeId id) {
      if (evidence_.exists(id)) {
        evidence_.erase(id);
        evidenceChanged_();
      }
    }

    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::eraseEvidence(std::string_view nodeName) {
      eraseEvidence(credalNet_->srcBN().idFromName(nodeName));
    }

    template < GUM_Numeric GUM_SCALAR >
    bool InferenceEngine< GUM_SCALAR >::hasEvidence() const {
      return !evidence_.empty();
    }

    template < GUM_Numeric GUM_SCALAR >
    bool InferenceEngine< GUM_SCALAR >::hasEvidence(NodeId id) const {
      return evidence_.exists(id);
    }

    template < GUM_Numeric GUM_SCALAR >
    bool InferenceEngine< GUM_SCALAR >::hasEvidence(std::string_view nodeName) const {
      return hasEvidence(credalNet_->srcBN().idFromName(nodeName));
    }

    template < GUM_Numeric GUM_SCALAR >
    Size InferenceEngine< GUM_SCALAR >::nbrEvidence() const {
      return evidence_.size();
    }

    template < GUM_Numeric GUM_SCALAR >
    const std::string InferenceEngine< GUM_SCALAR >::getApproximationSchemeMsg() {
      return this->messageApproximationScheme();
    }

  }   // namespace credal
}   // namespace gum
