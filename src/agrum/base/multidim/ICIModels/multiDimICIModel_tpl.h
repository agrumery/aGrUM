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
 * @brief A Interface to all Causal Independence models
 *
 * Causal Independence (CI) is a method of defining a discrete distribution
 * that can dramatically reduce the number of prior probabilities necessary to
 * define a distribution.
 *
 * @author Pierre-Henri WUILLEMIN(_at_LIP6) & Christophe GONZALES(_at_AMU)
 */
#include <sstream>

#include <agrum/base/core/bijection.h>
#include <agrum/base/multidim/ICIModels/multiDimICIModel.h>
#include <agrum/base/multidim/implementations/multiDimReadOnly.h>

namespace gum {

  // Default constructor
  template < typename GUM_SCALAR >
  MultiDimICIModel< GUM_SCALAR >::MultiDimICIModel(GUM_SCALAR external_weight,
                                                   GUM_SCALAR default_weight) :
      MultiDimReadOnly< GUM_SCALAR >(), _external_weight_(external_weight),
      _default_weight_(default_weight) {
    GUM_CONSTRUCTOR(MultiDimICIModel);
  }

  // Default constructor
  template < typename GUM_SCALAR >
  MultiDimICIModel< GUM_SCALAR >::MultiDimICIModel(const MultiDimICIModel< GUM_SCALAR >& from) :
      MultiDimReadOnly< GUM_SCALAR >(from) {
    GUM_CONS_CPY(MultiDimICIModel);
    _default_weight_  = from._default_weight_;
    _external_weight_ = from._external_weight_;
    _causal_weights_  = from._causal_weights_;
  }

  // Copy constructor using a bijection to replace variables from source.
  template < typename GUM_SCALAR >
  MultiDimICIModel< GUM_SCALAR >::MultiDimICIModel(
      const Bijection< const DiscreteVariable*, const DiscreteVariable* >& bij,
      const MultiDimICIModel< GUM_SCALAR >& from) : MultiDimReadOnly< GUM_SCALAR >() {
    GUM_CONSTRUCTOR(MultiDimICIModel);
    _default_weight_  = from._default_weight_;
    _external_weight_ = from._external_weight_;

    for (HashTableConstIteratorSafe< const DiscreteVariable*, GUM_SCALAR > iter
         = from._causal_weights_.beginSafe();
         iter != from._causal_weights_.endSafe();
         ++iter) {
      if (auto pFirst = bij.tryFirst(iter.key())) {
        causalWeight(**pFirst, iter.val());
      } else {
        causalWeight(*(iter.key()), iter.val());
      }
    }
  }

  // destructor
  template < typename GUM_SCALAR >
  MultiDimICIModel< GUM_SCALAR >::~MultiDimICIModel() {
    GUM_DESTRUCTOR(MultiDimICIModel);
  }

  template < typename GUM_SCALAR >
  GUM_SCALAR MultiDimICIModel< GUM_SCALAR >::causalWeight(const DiscreteVariable& v) const {
    auto p = _causal_weights_.tryGet(&v);
    return p ? *p : _default_weight_;
  }

  template < typename GUM_SCALAR >
  void MultiDimICIModel< GUM_SCALAR >::causalWeight(const DiscreteVariable& v, GUM_SCALAR w) const {
    if (!this->contains(v)) {
      GUM_ERROR(InvalidArgument, v.name() << " is not a cause for this CI Model")
    }

    if (w == (GUM_SCALAR)0) { GUM_ERROR(gum::OutOfBounds, "causal weight in CI Model>0") }
    checkCausalWeight_(_external_weight_, w);

    _causal_weights_.set(&v, w);
  }

  template < typename GUM_SCALAR >
  GUM_SCALAR MultiDimICIModel< GUM_SCALAR >::externalWeight() const {
    return _external_weight_;
  }

  template < typename GUM_SCALAR >
  void MultiDimICIModel< GUM_SCALAR >::externalWeight(GUM_SCALAR w) const {
    // the default weight is checked only if a cause actually uses it (see also add())
    for (Idx i = 1; i < this->nbrDim(); i++)
      checkCausalWeight_(w, causalWeight(this->variable(i)));
    // without any cause, the external weight is checked alone (a causal weight equal to the leak
    // is compatible with it)
    if (this->nbrDim() <= 1) checkCausalWeight_(w, w);
    _external_weight_ = w;
  }

  template < typename GUM_SCALAR >
  void MultiDimICIModel< GUM_SCALAR >::add(const DiscreteVariable& v) {
    // every variable but the first one is a cause: without an explicit weight, it uses the default
    // weight
    if (this->nbrDim() > 0 && !_causal_weights_.exists(&v))
      checkCausalWeight_(_external_weight_, _default_weight_);
    MultiDimReadOnly< GUM_SCALAR >::add(v);
  }

  template < typename GUM_SCALAR >
  void MultiDimICIModel< GUM_SCALAR >::checkCausalWeight_(GUM_SCALAR, GUM_SCALAR) const {}

  template < typename GUM_SCALAR >
  void MultiDimICIModel< GUM_SCALAR >::checkWeightsAreProbabilities_(GUM_SCALAR external_weight,
                                                                     GUM_SCALAR causal_weight) {
    if (!(external_weight >= (GUM_SCALAR)0 && external_weight <= (GUM_SCALAR)1)) {
      GUM_ERROR(OutOfBounds, "The external weight (" << external_weight << ") must be in [0,1]")
    }
    if (!(causal_weight >= (GUM_SCALAR)0 && causal_weight <= (GUM_SCALAR)1)) {
      GUM_ERROR(OutOfBounds, "A causal weight (" << causal_weight << ") must be in [0,1]")
    }
  }

  template < typename GUM_SCALAR >
  std::string MultiDimICIModel< GUM_SCALAR >::toString() const {
    std::stringstream s;
    s << this->variable(0) << "=CIModel([" << externalWeight() << "]";

    for (Idx i = 1; i < this->nbrDim(); i++)
      s << ", " << this->variable(i) << "[" << causalWeight(this->variable(i)) << "]";

    s << ")";
    return s.str();
  }

  template < typename GUM_SCALAR >
  void MultiDimICIModel< GUM_SCALAR >::copyFrom(const MultiDimContainer< GUM_SCALAR >& src) const {
    if (auto p = dynamic_cast< const MultiDimICIModel< GUM_SCALAR >* >(&src)) {
      if (src.domainSize() != this->domainSize()) {
        GUM_ERROR(OperationNotAllowed, "Domain sizes do not fit")
      }
      for (Idx i = 1; i < this->nbrDim(); i++)
        checkCausalWeight_(p->_external_weight_, p->causalWeight(this->variable(i)));
      _external_weight_ = p->_external_weight_;
      _default_weight_  = p->_default_weight_;
      for (Idx i = 1; i < this->nbrDim(); i++) {
        _causal_weights_.set(const_cast< const DiscreteVariable* >(&this->variable(i)),
                             p->causalWeight(this->variable(i)));
      }
    } else {
      MultiDimReadOnly< GUM_SCALAR >::copyFrom(src);
    }
  }

  // returns the name of the implementation
  template < typename GUM_SCALAR >
  const std::string& MultiDimICIModel< GUM_SCALAR >::name() const {
    static const std::string str = "MultiDimICIModel";
    return str;
  }

  template < typename GUM_SCALAR >
  void MultiDimICIModel< GUM_SCALAR >::replace_(const DiscreteVariable* x,
                                                const DiscreteVariable* y) {
    MultiDimReadOnly< GUM_SCALAR >::replace_(x, y);
    _causal_weights_.insert(y, _causal_weights_[x]);
    _causal_weights_.erase(x);
  }

  template < typename GUM_SCALAR >
  void MultiDimICIModel< GUM_SCALAR >::changeNotification(const gum::Instantiation&,
                                                          const gum::DiscreteVariable* const,
                                                          gum::Idx,
                                                          gum::Idx) {}

  template < typename GUM_SCALAR >
  void MultiDimICIModel< GUM_SCALAR >::setFirstNotification(const gum::Instantiation&) {}

  template < typename GUM_SCALAR >
  void MultiDimICIModel< GUM_SCALAR >::setLastNotification(const gum::Instantiation&) {}

  template < typename GUM_SCALAR >
  void MultiDimICIModel< GUM_SCALAR >::setIncNotification(const gum::Instantiation&) {}

  template < typename GUM_SCALAR >
  void MultiDimICIModel< GUM_SCALAR >::setDecNotification(const gum::Instantiation&) {}

  template < typename GUM_SCALAR >
  void MultiDimICIModel< GUM_SCALAR >::setChangeNotification(const gum::Instantiation&) {}

  template < typename GUM_SCALAR >
  std::string MultiDimICIModel< GUM_SCALAR >::toString(const gum::Instantiation* i) const {
    return i->toString();
  }

  template < typename GUM_SCALAR >
  Size MultiDimICIModel< GUM_SCALAR >::realSize() const {
    return this->nbrDim();
  }

} /* namespace gum */
