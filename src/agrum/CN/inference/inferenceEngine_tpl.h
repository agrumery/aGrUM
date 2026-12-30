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
        ApproximationScheme() {
      credalNet_ = &credalNet;

      dbnOpt_.setCNet(credalNet);

      initMarginals_();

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
    void InferenceEngine< GUM_SCALAR >::eraseAllEvidence() {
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

      if (value) initMarginalSets_();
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

      if (!modal_.empty()) modal_.clear();

      // each line: the name of a variable, then its modalities
      for (std::string line; std::getline(mod_stream, line);) {
        std::string               name;
        std::vector< GUM_SCALAR > values;
        if (_readNamedValues_(line, name, values)) modal_.insert(name, values);
      }

      mod_stream.close();

      initExpectations_();
    }

    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::insertModals(
        const std::map< std::string, std::vector< GUM_SCALAR > >& modals) {
      if (!modal_.empty()) modal_.clear();

      for (auto it = modals.cbegin(), theEnd = modals.cend(); it != theEnd; ++it) {
        if (!credalNet_->current_bn().exists(it->first)) continue;

        NodeId id = credalNet_->current_bn().idFromName(it->first);

        // check that modals are net compatible
        auto dSize = credalNet_->current_bn().variable(id).domainSize();

        if (dSize != it->second.size()) continue;

        // GUM_ERROR(OperationNotAllowed, "void InferenceEngine< GUM_SCALAR
        // >::insertModals( const std::map< std::string, std::vector< GUM_SCALAR
        // > >
        // &modals) : modalities does not respect variable cardinality : " <<
        // credalNet_->current_bn().variable( id ).name() << " : " << dSize << "
        // != "
        // << it->second.size());

        modal_.insert(it->first, it->second);   //[ it->first ] = it->second;
      }

      //_modal = modals;

      initExpectations_();
    }

    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::insertEvidence(
        const std::map< std::string, std::vector< GUM_SCALAR > >& eviMap) {
      NodeProperty< std::vector< GUM_SCALAR > > evidence;
      for (const auto& [name, vals]: eviMap)
        evidence.insert(credalNet_->current_bn().idFromName(name), vals);   // NotFound
      insertEvidence(evidence);
    }

    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::insertEvidence(
        const NodeProperty< std::vector< GUM_SCALAR > >& evidence) {
      // everything is checked before the former evidence is erased
      for (const auto& [id, vals]: evidence)
        checkEvidence_(id, vals);

      evidence_ = evidence;

      // forces the computation of the begin iterator to avoid subsequent data races
      // @TODO make HashTableConstIterator constructors thread safe
      evidence_.begin();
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
        if (!credalNet_->current_bn().exists(elt.first)) continue;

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
        if (!(words >> name)) continue;                         // a blank line
        if (!credalNet_->current_bn().exists(name)) continue;   // an unknown variable

        const NodeId node  = credalNet_->current_bn().idFromName(name);
        const auto   dSize = credalNet_->current_bn().variable(node).domainSize();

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
        InferenceEngine< GUM_SCALAR >::marginalMin(std::string_view varName) const {
      return marginalMin(credalNet_->current_bn().idFromName(varName));
    }

    template < GUM_Numeric GUM_SCALAR >
    Tensor< GUM_SCALAR >
        InferenceEngine< GUM_SCALAR >::marginalMax(std::string_view varName) const {
      return marginalMax(credalNet_->current_bn().idFromName(varName));
    }

    template < GUM_Numeric GUM_SCALAR >
    gum::Tensor< GUM_SCALAR > InferenceEngine< GUM_SCALAR >::marginalMin(const NodeId id) const {
      Tensor< GUM_SCALAR > res;
      res.add(credalNet_->current_bn().variable(id));
      res.fillWith(marginalMin_[id]);
      return res;
    }

    template < GUM_Numeric GUM_SCALAR >
    gum::Tensor< GUM_SCALAR > InferenceEngine< GUM_SCALAR >::marginalMax(const NodeId id) const {
      Tensor< GUM_SCALAR > res;
      res.add(credalNet_->current_bn().variable(id));
      res.fillWith(marginalMax_[id]);
      return res;
    }

    template < GUM_Numeric GUM_SCALAR >
    const GUM_SCALAR&
        InferenceEngine< GUM_SCALAR >::expectationMin(std::string_view varName) const {
      return expectationMin_[credalNet_->current_bn().idFromName(varName)];
    }

    template < GUM_Numeric GUM_SCALAR >
    const GUM_SCALAR&
        InferenceEngine< GUM_SCALAR >::expectationMax(std::string_view varName) const {
      return expectationMax_[credalNet_->current_bn().idFromName(varName)];
    }

    template < GUM_Numeric GUM_SCALAR >
    const GUM_SCALAR& InferenceEngine< GUM_SCALAR >::expectationMin(const NodeId id) const {
      return expectationMin_[id];
    }

    template < GUM_Numeric GUM_SCALAR >
    const GUM_SCALAR& InferenceEngine< GUM_SCALAR >::expectationMax(const NodeId id) const {
      return expectationMax_[id];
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
    void InferenceEngine< GUM_SCALAR >::saveMarginals(std::string_view path) const {
      std::ofstream m_stream(std::string(path), std::ios::out | std::ios::trunc);

      if (!m_stream.good()) {
        GUM_ERROR(IOError,
                  "void InferenceEngine< GUM_SCALAR >::saveMarginals(const "
                  "std::string & path) const : could not open output file "
                  ": " << path);
      }

      for (const auto& elt: marginalMin_) {
        Size esize = Size(elt.second.size());

        for (Size mod = 0; mod < esize; mod++) {
          m_stream << std::format("{} {} {} {}\n",
                                  credalNet_->current_bn().variable(elt.first).name(),
                                  mod,
                                  (elt.second)[mod],
                                  marginalMax_[elt.first][mod]);
        }
      }

      m_stream.close();
    }

    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::saveExpectations(std::string_view path) const {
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

          if (!query_.empty()) {
            if (auto p_query = query_.tryGet(elt.first); p_query && (*p_query)[mod])
              output << " QUERY";
          }

        for (Idx mod = 0; mod < var.domainSize(); ++mod) {
          output += std::format("P({}={}|e) = [{}, {}]",
                                var.name(),
                                var.label(mod),
                                lower[mod],
                                upper[mod]);
          if (p_query && (*p_query)[mod]) output += " QUERY";
          output += '\n';
        }

        output << std::endl;
      }

      return output;
    }

    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::saveVertices(std::string_view path) const {
      std::ofstream m_stream(std::string(path), std::ios::out | std::ios::trunc);

      if (!m_stream.good()) {
        GUM_ERROR(IOError,
                  "void InferenceEngine< GUM_SCALAR >::saveVertices(const "
                  "std::string & path) : could not open outpul file : "
                      << path);
      }

      for (const auto& elt: marginalSets_) {
        m_stream << credalNet_->current_bn().variable(elt.first).name() << std::endl;

        for (const auto& elt2: elt.second) {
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

      for (auto node: credalNet_->current_bn().nodes()) {
        auto dSize = credalNet_->current_bn().variable(node).domainSize();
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

      for (auto node: credalNet_->current_bn().nodes())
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

      if (modal_.empty()) return;

      for (auto node: credalNet_->current_bn().nodes()) {
        std::string var_name, time_step;

        var_name   = credalNet_->current_bn().variable(node).name();
        auto delim = var_name.find_first_of("_");
        var_name   = var_name.substr(0, delim);

        auto p_modal = modal_.tryGet(var_name);
        if (!p_modal) continue;

        expectationMin_.insert(node, p_modal->back());
        expectationMax_.insert(node, p_modal->front());
      }
    }

    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::dynamicExpectations() {
      dynamicExpectations_();
    }

    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::dynamicExpectations_() {
      // no modals, no expectations computed during inference
      if (expectationMin_.empty() || modal_.empty()) return;

      // already called by the algorithm or the user
      if (dynamicExpMax_.size() > 0 && dynamicExpMin_.size() > 0) return;

      using innerMap = typename gum::HashTable< int, GUM_SCALAR >;

      using outerMap = typename gum::HashTable< std::string, innerMap >;


      // if non dynamic, directly save expectationMin_ et Max (same but faster)
      outerMap expectationsMin, expectationsMax;

      for (const auto& elt: expectationMin_) {
        std::string var_name, time_step;

        var_name   = credalNet_->current_bn().variable(elt.first).name();
        auto delim = var_name.find_first_of("_");
        time_step  = var_name.substr(delim + 1, var_name.size());
        var_name   = var_name.substr(0, delim);

        // to be sure (don't store not monitored variables' expectations)
        // although it
        // should be taken care of before this point
        if (!modal_.exists(var_name)) continue;

        expectationsMin.getWithDefault(var_name, innerMap())
            .getWithDefault(atoi(time_step.c_str()), 0)
            = elt.second;   // we iterate with min iterators
        expectationsMax.getWithDefault(var_name, innerMap())
            .getWithDefault(atoi(time_step.c_str()), 0) = expectationMax_[elt.first];
      }

      for (const auto& elt: expectationsMin) {
        typename std::vector< GUM_SCALAR > dynExp(elt.second.size());

        for (const auto& elt2: elt.second)
          dynExp[elt2.first] = elt2.second;

        dynamicExpMin_.insert(elt.first, dynExp);
      }

      for (const auto& elt: expectationsMax) {
        typename std::vector< GUM_SCALAR > dynExp(elt.second.size());

        for (const auto& elt2: elt.second) {
          dynExp[elt2.first] = elt2.second;
        }

        dynamicExpMax_.insert(elt.first, dynExp);
      }
    }

    template < GUM_Numeric GUM_SCALAR >
    void InferenceEngine< GUM_SCALAR >::repetitiveInit_() {
      t0_.clear();
      t1_.clear();

      // t = 0 vars belongs to t0_ as keys
      for (auto node: credalNet_->current_bn().internalDag().nodes()) {
        std::string var_name = credalNet_->current_bn().variable(node).name();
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
      for (const auto& node: credalNet_->current_bn().internalDag().nodes()) {
        std::string var_name  = credalNet_->current_bn().variable(node).name();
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
              const Tensor< GUM_SCALAR >* tensor(&credalNet_->current_bn().cpt(node));
              const Tensor< GUM_SCALAR >* tensor2(&credalNet_->current_bn().cpt(elt.first));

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
      for (auto node: credalNet_->current_bn().internalDag().nodes()) {
        std::string var_name  = credalNet_->current_bn().variable(node).name();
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
              const Tensor< GUM_SCALAR >* tensor(&credalNet_->current_bn().cpt(node));
              const Tensor< GUM_SCALAR >* tensor2(&credalNet_->current_bn().cpt(elt.first));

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
                const Tensor< GUM_SCALAR >* tensor(&credalNet_->current_bn().cpt(node));
                const Tensor< GUM_SCALAR >* tensor2(&credalNet_->current_bn().cpt(elt.first));

                if (tensor->domainSize() == tensor2->domainSize()) {
                  t1_[elt.first].push_back(node);
                  break;
                }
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
                                                          const std::vector< GUM_SCALAR >& vertex,
                                                          const bool& elimRedund) {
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

      // we need at least 2 points to make a convex combination
      if (!elimRedund || nodeCredalSet.size() <= 2) return;

      // there may be points not inside the polytope but on one of it's facet,
      // meaning it's still a convex combination of vertices of this facet. Here
      // we
      // need lrs.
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
      auto threadedEps = [this, &tEps](const std::size_t                              this_thread,
                                       const std::size_t                              nb_threads,
                                       const std::vector< std::pair< NodeId, Idx > >& ranges) {
        auto&      this_tEps = tEps[this_thread];
        GUM_SCALAR delta;

        // below, we will loop over indices i and j of marginalMin_ and
        // marginalMax_. Index i represents nodes and j allow to parse their
        // domain. To parse all the domains of all the nodes, we should theorically
        // use 2 loops. However, here, we will use one loop: we start with node i
        // and parse its domain with index j. When this is done, we move to the
        // next node, and so on. The underlying idea is that, by doing so, we
        // need not parse in this function the whole domain of a node: we can start
        // the loop at a given value of node i and complete the loop on another
        // value of another node. These values are computed in Vector threadRanges_
        // by Method dispatchMarginalsToThreads_(), which dispatches the loops
        // among threads
        auto       i                = ranges[this_thread].first;
        auto       j                = ranges[this_thread].second;
        auto       domain_size      = this->marginalMax_[i].size();
        const auto end_i            = ranges[this_thread + 1].first;
        auto       end_j            = ranges[this_thread + 1].second;
        const auto marginalMax_size = this->marginalMax_.size();

        while ((i < end_i) || (j < end_j)) {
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
            ++i;
            if (i < marginalMax_size) domain_size = this->marginalMax_[i].size();
          }
        }
      };

      // launch the threads
      ThreadExecutor::execute(
          nb_threads,
          threadedEps,
          (nb_threads == 1)
              ? std::vector< std::pair< NodeId, Idx > >{{0, 0}, {this->marginalMin_.size(), 0}}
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
      Size       nb_elements      = 0;
      const auto marginalMin_size = this->marginalMin_.size();
      for (const auto& marg_i: this->marginalMin_)
        nb_elements += marg_i.second.size();

      // distribute evenly the elements among the threads
      auto nb_threads = ThreadNumberManager::getNumberOfThreads();
      if (nb_elements < nb_threads) nb_threads = nb_elements;

      // the result that we return is a vector of pairs (NodeId, Idx). For thread number i, the
      // pair at index i is the beginning of the range that the thread will have to process: this
      // is the part of the marginal distribution vector of node NodeId starting at index Idx.
      // The pair at index i+1 is the end of this range (not included)
      threadRanges_.clear();
      threadRanges_.reserve(nb_threads + 1);

      // try to balance the number of elements among the threads
      Idx nb_elts_par_thread = nb_elements / nb_threads;
      Idx rest_elts          = nb_elements - nb_elts_par_thread * nb_threads;

      NodeId current_node         = 0;
      Idx    current_domain_index = 0;
      Size   current_domain_size  = this->marginalMin_[0].size();
      threadRanges_.emplace_back(current_node, current_domain_index);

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
          ++current_node;
          if (current_node != marginalMin_size) {
            current_domain_size = this->marginalMin_[current_node].size();
          }
        }

        // now we can store the range if elements
        threadRanges_.emplace_back(current_node, current_domain_index);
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
    void InferenceEngine< GUM_SCALAR >::addEvidence(NodeId                           id,
                                                    const std::vector< GUM_SCALAR >& vals) {
      checkEvidence_(id, vals);
      if (evidence_.exists(id))
        GUM_ERROR(InvalidArgument,
                  "'" << credalNet_->srcBN().variable(id).name() << "' already has an evidence.")
      evidence_.insert(id, vals);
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
      if (!credalNet_->current_bn().exists(id))
        GUM_ERROR(UndefinedElement, id << " is not a node of the network.")
      const auto& var = credalNet_->current_bn().variable(id);
      if (val >= var.domainSize())
        GUM_ERROR(InvalidArgument, "'" << var.name() << "' has fewer possible values than " << val)
      std::vector< GUM_SCALAR > vals(var.domainSize(), 0);
      vals[val] = 1;
      addEvidence(id, vals);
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
      const auto id = this->credalNet_->current_bn().idFromName(pot.variable(0).name());
      std::vector< GUM_SCALAR > vals(this->credalNet_->current_bn().variable(id).domainSize(), 0);
      Instantiation             I(pot);
      for (I.setFirst(); !I.end(); I.inc()) {
        vals[I.val(0)] = pot[I];
      }
      addEvidence(id, vals);
    }

    template < GUM_Numeric GUM_SCALAR >
    const std::string InferenceEngine< GUM_SCALAR >::getApproximationSchemeMsg() {
      return this->messageApproximationScheme();
    }

  }   // namespace credal
}   // namespace gum
