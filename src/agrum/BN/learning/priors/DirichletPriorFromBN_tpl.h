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


#include <agrum/BN/learning/priors/DirichletPriorFromBN.h>

/** @file
 * @brief A dirichlet priori: computes its N'_ijk from a database
 *
 * @author Christophe GONZALES(_at_AMU) and Pierre-Henri WUILLEMIN(_at_LIP6)
 */
#ifndef DOXYGEN_SHOULD_SKIP_THIS

namespace gum::learning {

  /// default constructor
  template < GUM_Numeric GUM_SCALAR >
  DirichletPriorFromBN< GUM_SCALAR >::DirichletPriorFromBN(
      const DatabaseTable&               learning_db,
      const BayesNet< GUM_SCALAR >*      priorbn,
      const Bijection< NodeId, NodeId >& nodeId2priorId) :
      Prior(learning_db), _prior_bn_(priorbn), _nodeId2priorId_(nodeId2priorId) {
    GUM_CONSTRUCTOR(DirichletPriorFromBN)
  }

  /// copy constructor
  template < GUM_Numeric GUM_SCALAR >
  DirichletPriorFromBN< GUM_SCALAR >::DirichletPriorFromBN(const DirichletPriorFromBN& from) :
      Prior(from), _prior_bn_(from._prior_bn_), _nodeId2priorId_(from._nodeId2priorId_) {
    GUM_CONS_CPY(DirichletPriorFromBN)
  }

  /// move constructor
  template < GUM_Numeric GUM_SCALAR >
  DirichletPriorFromBN< GUM_SCALAR >::DirichletPriorFromBN(DirichletPriorFromBN&& from) noexcept :
      Prior(std::move(from)), _prior_bn_(std::move(from._prior_bn_)),
      _nodeId2priorId_(std::move(from._nodeId2priorId_)),
      _posteriors_(std::move(from._posteriors_)) {
    GUM_CONS_MOV(DirichletPriorFromBN)
  }

  /// virtual copy constructor
  template < GUM_Numeric GUM_SCALAR >
  DirichletPriorFromBN< GUM_SCALAR >* DirichletPriorFromBN< GUM_SCALAR >::clone() const {
    return new DirichletPriorFromBN(*this);
  }

  /// destructor

  template < GUM_Numeric GUM_SCALAR >
  DirichletPriorFromBN< GUM_SCALAR >::~DirichletPriorFromBN() {
    GUM_DESTRUCTOR(DirichletPriorFromBN)
  }

  /// copy operator
  template < GUM_Numeric GUM_SCALAR >
  DirichletPriorFromBN< GUM_SCALAR >&
      DirichletPriorFromBN< GUM_SCALAR >::operator=(const DirichletPriorFromBN& from) {
    if (this != &from) {
      Prior::operator=(from);
      _prior_bn_       = from._prior_bn_;
      _nodeId2priorId_ = from._nodeId2priorId_;
      _posteriors_.clear();
    }
    return *this;
  }

  /// move operator
  template < GUM_Numeric GUM_SCALAR >
  DirichletPriorFromBN< GUM_SCALAR >&
      DirichletPriorFromBN< GUM_SCALAR >::operator=(DirichletPriorFromBN&& from) {
    if (this != &from) {
      Prior::operator=(std::move(from));
      _prior_bn_       = from._prior_bn_;
      _nodeId2priorId_ = std::move(from._nodeId2priorId_);
      _posteriors_     = std::move(from._posteriors_);
    }
    return *this;
  }

  /// returns the type of the prior

  template < GUM_Numeric GUM_SCALAR >
  PriorType DirichletPriorFromBN< GUM_SCALAR >::getType() const {
    return PriorType::DirichletPriorType;
  }

  /// indicates whether the prior is potentially informative

  template < GUM_Numeric GUM_SCALAR >
  bool DirichletPriorFromBN< GUM_SCALAR >::isInformative() const {
    return (this->weight_ != 0.0);
  }

  /// sets the weight of the a prior(kind of effective sample size)
  template < GUM_Numeric GUM_SCALAR >
  void DirichletPriorFromBN< GUM_SCALAR >::setWeight(const double weight) {
    Prior::setWeight(weight);
  }

  /// the id in the prior BN of a node of the graphical model
  template < GUM_Numeric GUM_SCALAR >
  NodeId DirichletPriorFromBN< GUM_SCALAR >::_priorId_(const NodeId id) const {
    return _nodeId2priorId_.empty() ? id : _nodeId2priorId_.second(id);
  }

  /// returns the prior vector all the variables in the idset
  template < GUM_Numeric GUM_SCALAR >
  void DirichletPriorFromBN< GUM_SCALAR >::addJointPseudoCount(const IdCondSet&       idset,
                                                               std::vector< double >& counts) {
    if (this->weight_ == 0.0) return;

    gum::Instantiation Ijoint;
    NodeSet            joint;
    for (auto i = std::size_t(0); i < idset.size(); i++) {
      const auto id = _priorId_(idset.ids()[i]);
      Ijoint.add(_prior_bn_->variable(id));
      joint.insert(id);
    }

    _addCountsForJoint_(Ijoint, joint, counts);
  }

  /// returns the prior vector over only the conditioning set of an idset
  template < GUM_Numeric GUM_SCALAR >
  void DirichletPriorFromBN< GUM_SCALAR >::addConditioningPseudoCount(
      const IdCondSet&       idset,
      std::vector< double >& counts) {
    if (this->weight_ == 0.0) return;
    gum::Instantiation Ijoint;
    NodeSet            conditioning;
    for (auto i = idset.nbLHSIds(); i < idset.size(); i++) {
      const auto id = _priorId_(idset.ids()[i]);
      Ijoint.add(_prior_bn_->variable(id));
      conditioning.insert(id);
    }
    _addCountsForJoint_(Ijoint, conditioning, counts);
  }

  template < GUM_Numeric GUM_SCALAR >
  void DirichletPriorFromBN< GUM_SCALAR >::_addCountsForJoint_(Instantiation&         Ijoint,
                                                               const NodeSet&         joint,
                                                               std::vector< double >& counts) {
    const auto size = counts.size();
    if (size != Ijoint.domainSize())
      GUM_ERROR(ArgumentError,
                "The size of counts ("
                    << size << ") does not match with the size of the asked prior (" << joint
                    << " : " << Ijoint.domainSize() << ")")

    if (joint.empty()) {
      counts[0] += weight_;
      return;
    }

    const auto& p = _posterior_(joint);
    Ijoint.setFirst();
    for (auto i = std::size_t(0); i < size; ++i) {
      counts[i] += weight_ * p[Ijoint];
      Ijoint.inc();
    }
  }

  template < GUM_Numeric GUM_SCALAR >
  const Tensor< GUM_SCALAR >&
      DirichletPriorFromBN< GUM_SCALAR >::_posterior_(const NodeSet& joint) {
    if (_posteriors_.exists(joint)) return _posteriors_[joint];

    // a new inference for each set: its targets are exactly the asked nodes (pruning kept)
    LazyPropagation< GUM_SCALAR > lazy(_prior_bn_);
    if (joint.size() == 1) {
      const auto node = *joint.begin();
      lazy.addTarget(node);
      return _posteriors_.insert(joint, lazy.posterior(node)).second;
    }
    lazy.addJointTarget(joint);
    return _posteriors_.insert(joint, lazy.jointPosterior(joint)).second;
  }
}   // namespace gum::learning

#endif /* DOXYGEN_SHOULD_SKIP_THIS */
