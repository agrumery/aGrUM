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


#include <agrum/BN/io/UAI/UAIBNReader.h>   // to ease IDE parser
#ifndef DOXYGEN_SHOULD_SKIP_THIS

namespace gum {

  template < GUM_Numeric GUM_SCALAR >
  UAIBNReader< GUM_SCALAR >::UAIBNReader(BayesNet< GUM_SCALAR >* bn, std::string_view filename) :
      BNReader< GUM_SCALAR >(bn, filename) {
    GUM_CONSTRUCTOR(UAIBNReader);
    _bn_         = bn;
    _streamName_ = filename;
    _parseDone_  = false;

    _ioerror_ = false;

    try {
      _scanner_ = new UAIBN::Scanner(_streamName_.c_str());
      _parser_  = new UAIBN::Parser(_scanner_);
    } catch (IOError const&) { _ioerror_ = true; }
  }

  template < GUM_Numeric GUM_SCALAR >
  UAIBNReader< GUM_SCALAR >::~UAIBNReader() {
    GUM_DESTRUCTOR(UAIBNReader);

    if (!_ioerror_) {
      // this could lead to memory leak !!
      if (_parser_) delete (_parser_);

      if (_scanner_) delete (_scanner_);
    }
  }

  template < GUM_Numeric GUM_SCALAR >
  UAIBN::Scanner& UAIBNReader< GUM_SCALAR >::scanner() {
    if (_ioerror_) { GUM_ERROR(gum::IOError, "No such file " + streamName()) }

    return *_scanner_;
  }

  template < GUM_Numeric GUM_SCALAR >
  const std::string& UAIBNReader< GUM_SCALAR >::streamName() const {
    return _streamName_;
  }

  template < GUM_Numeric GUM_SCALAR >
  bool UAIBNReader< GUM_SCALAR >::trace() const {
    return _traceScanning_;
  }

  template < GUM_Numeric GUM_SCALAR >
  void UAIBNReader< GUM_SCALAR >::trace(bool b) {
    _traceScanning_ = b;
    scanner().setTrace(b);
  }

  template < GUM_Numeric GUM_SCALAR >
  Size UAIBNReader< GUM_SCALAR >::proceed() {
    if (_ioerror_) { GUM_ERROR(gum::IOError, "No such file " + streamName()) }

    if (!_parseDone_) {
      _parseDone_ = true;   // the errors are readable even if the parser raises
      try {
        _parser_->Parse();
        buildFromQuartets(_parser_->getQuartets());
      } catch (const FatalError_&) {
        // already in the errors
      } catch (gum::Exception& e) { _parser_->errors().addException(e, _streamName_); }
    }

    return (_parser_->errors().error_count);
  }

  template < GUM_Numeric GUM_SCALAR >
  void UAIBNReader< GUM_SCALAR >::buildFromQuartets(
      std::vector< std::tuple< double, int, int, int > > quartets) {
    Idx  current;
    Size max = quartets.size();
    if (max == 0) {
      _addWarning_(1, 1, "Empty BayesNet");
      return;
    }

    // a quartet: the value, the int (-1 for a float or an integer too large), the line, the column
    auto isInt = [&]() -> bool { return (std::get< 1 >(quartets[current]) != -1); };
    auto lig   = [&]() -> int { return std::get< 2 >(quartets[current]); };
    auto col   = [&]() -> int { return std::get< 3 >(quartets[current]); };

    auto getInt = [&]() -> int {
      if (!isInt()) this->_addFatalError_(lig(), col(), "int expected");
      return std::get< 1 >(quartets[current]);
    };
    auto getVal = [&]() -> GUM_SCALAR {
      return static_cast< GUM_SCALAR >(std::get< 0 >(quartets[current]));
    };
    auto incCurrent = [&]() {
      current += 1;
      if (current >= max) this->_addFatalError_(lig(), col(), "Not enough data in UAI file");
    };

    current      = 0;
    Size nbrNode = (Size)getInt();

    for (NodeId i = 0; i < nbrNode; i++) {
      incCurrent();
      int mod = getInt();
      if (mod < 2) _addFatalError_(lig(), col(), "Number of modalities should be at least 2");
      _bn_->add(gum::RangeVariable(std::to_string(i), "", static_cast< Size >(mod)));
    }

    incCurrent();
    Size nbrPot = (Size)getInt();
    if (nbrPot != nbrNode)
      _addWarning_(lig(), col(), "Number of CPTs should be the same as number of nodes");

    // the scope of each function, in the order of the preamble: the parents, then the node
    std::vector< std::vector< NodeId > > scopes;
    Set< NodeId >                        s;
    for (NodeId i = 0; i < nbrPot; i++) {
      incCurrent();
      Size nbrPar = (Size)getInt();
      if (nbrPar == 0) _addFatalError_(lig(), col(), "0 is not possible here");

      std::vector< NodeId > scope;
      for (NodeId j = 0; j < nbrPar; j++) {
        incCurrent();
        NodeId node = (NodeId)getInt();
        if (node >= nbrNode) _addFatalError_(lig(), col(), "Not enough variables in the BayesNet");
        scope.push_back(node);
      }

      const NodeId nodePot = scope.back();
      if (s.contains(nodePot)) _addFatalError_(lig(), col(), "Parents already defined");
      s.insert(nodePot);

      for (Idx j = 0; j + 1 < scope.size(); ++j) {
        _bn_->addArc(scope[j], nodePot);
      }
      scopes.push_back(std::move(scope));
    }

    // the functions are given in the order of the preamble and, in a function, the last variable
    // of the scope varies fastest: it is the first variable of a tensor
    std::vector< GUM_SCALAR > v;
    for (const auto& scope: scopes) {
      const auto& cpt = _bn_->cpt(scope.back());
      incCurrent();
      Size nbrParam = (Size)getInt();
      if (nbrParam != cpt.domainSize())
        _addFatalError_(lig(), col(), "Size does not fit between parents and parameters");
      for (Idx j = 0; j < nbrParam; j++) {
        incCurrent();
        v.push_back(getVal());
      }
      // a scope that is the reversed sequence of the variables of the CPT (as written by aGrUM)
      // gives the values in the order of the CPT; otherwise, they are mapped through a tensor
      bool sameOrder = true;
      for (Idx k = 0; k < scope.size() && sameOrder; ++k)
        sameOrder = (&cpt.variable(k) == &_bn_->variable(scope[scope.size() - 1 - k]));
      if (sameOrder) {
        cpt.fillWith(v);
      } else {
        Tensor< GUM_SCALAR > table;
        for (auto node = scope.rbegin(); node != scope.rend(); ++node)
          table.add(_bn_->variable(*node));
        table.fillWith(v);
        cpt.fillWith(table);
      }
      v.clear();
    }

    if (current != max - 1) _addError_(lig(), col(), "Too many data in this file");
  }

  // @{
  // publishing Errors API
  template < GUM_Numeric GUM_SCALAR >
  Idx UAIBNReader< GUM_SCALAR >::errLine(Idx i) {
    if (_parseDone_) return _parser_->errors().error(i).line;
    else { GUM_ERROR(OperationNotAllowed, "UAI file not parsed yet") }
  }

  template < GUM_Numeric GUM_SCALAR >
  Idx UAIBNReader< GUM_SCALAR >::errCol(Idx i) {
    if (_parseDone_) return _parser_->errors().error(i).column;
    else { GUM_ERROR(OperationNotAllowed, "UAI file not parsed yet") }
  }

  template < GUM_Numeric GUM_SCALAR >
  bool UAIBNReader< GUM_SCALAR >::errIsError(Idx i) {
    if (_parseDone_) return _parser_->errors().error(i).is_error;
    else { GUM_ERROR(OperationNotAllowed, "UAI file not parsed yet") }
  }

  template < GUM_Numeric GUM_SCALAR >
  std::string UAIBNReader< GUM_SCALAR >::errMsg(Idx i) {
    if (_parseDone_) return _parser_->errors().error(i).msg;
    else { GUM_ERROR(OperationNotAllowed, "UAI file not parsed yet") }
  }

  template < GUM_Numeric GUM_SCALAR >
  void UAIBNReader< GUM_SCALAR >::showElegantErrors(std::ostream& o) {
    if (_parseDone_) _parser_->errors().elegantErrors(o);
    else { GUM_ERROR(OperationNotAllowed, "UAI file not parsed yet") }
  }

  template < GUM_Numeric GUM_SCALAR >
  void UAIBNReader< GUM_SCALAR >::showElegantErrorsAndWarnings(std::ostream& o) {
    if (_parseDone_) _parser_->errors().elegantErrorsAndWarnings(o);
    else { GUM_ERROR(OperationNotAllowed, "UAI file not parsed yet") }
  }

  template < GUM_Numeric GUM_SCALAR >
  void UAIBNReader< GUM_SCALAR >::showErrorsAndWarnings(std::ostream& o) {
    if (_parseDone_) _parser_->errors().simpleErrorsAndWarnings(o);
    else { GUM_ERROR(OperationNotAllowed, "UAI file not parsed yet") }
  }

  template < GUM_Numeric GUM_SCALAR >
  void UAIBNReader< GUM_SCALAR >::showErrorCounts(std::ostream& o) {
    if (_parseDone_) _parser_->errors().syntheticResults(o);
    else { GUM_ERROR(OperationNotAllowed, "UAI file not parsed yet") }
  }

  template < GUM_Numeric GUM_SCALAR >
  Size UAIBNReader< GUM_SCALAR >::errors() {
    return (!_parseDone_) ? (Size)0 : _parser_->errors().error_count;
  }

  template < GUM_Numeric GUM_SCALAR >
  Size UAIBNReader< GUM_SCALAR >::warnings() {
    return (!_parseDone_) ? (Size)0 : _parser_->errors().warning_count;
  }

  template < GUM_Numeric GUM_SCALAR >
  void UAIBNReader< GUM_SCALAR >::_addFatalError_(Idx lig, Idx col, std::string_view s) {
    _parser_->errors().addError(s, _streamName_, lig, col);
    throw FatalError_{};
  }

  template < GUM_Numeric GUM_SCALAR >
  void UAIBNReader< GUM_SCALAR >::_addError_(Idx lig, Idx col, std::string_view s) {
    _parser_->errors().addError(s, _streamName_, lig, col);
  }

  template < GUM_Numeric GUM_SCALAR >
  void UAIBNReader< GUM_SCALAR >::_addWarning_(Idx lig, Idx col, std::string_view s) {
    _parser_->errors().addWarning(s, _streamName_, lig, col);
  }

  // @}
}   // namespace gum

#endif   // DOXYGEN_SHOULD_SKIP_THIS
