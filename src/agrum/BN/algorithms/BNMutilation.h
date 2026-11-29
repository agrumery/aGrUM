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
 * @brief The mutilation of a Bayesian network by interventions and observations.
 *
 * @author Pierre-Henri WUILLEMIN(_at_LIP6)
 */

#ifndef GUM_BN_MUTILATION_H
#define GUM_BN_MUTILATION_H

#include <string_view>
#include <vector>

#include <agrum/BN/BayesNet.h>

namespace gum {

  /** @class BNMutilation
   * @brief The Bayesian network modified by interventions and observations on some variables
   *
   * The Bayesian network is supposed to have a causal interpretation. The value given for a
   * variable is a vector of non-negative numbers:
   *   - empty: the equiprobability, SOFT;
   *   - as many numbers as values: a distribution (sum = 1), HARD if it is [0, ..., 1, ..., 0],
   *     or a 0/1 likelihood ([1, ..., 1, 0]), SOFT.
   *
   * An intervention removes the arcs from the parents of the variable. A hard intervention or
   * observation removes the arcs towards the children of the variable, whose CPTs are taken at
   * the value. A hard intervention removes the variable; a soft intervention replaces its CPT by
   * the (normalized) value.
   *
   * The evidence to enter into an inference on the mutilated Bayesian network is the value of
   * every observation and of every soft intervention.
   *
   * The values are checked when they are given (addIntervention, addObservation).
   *
   * @ingroup bn_group
   */
  template < GUM_Numeric GUM_SCALAR >
  class BNMutilation {
    public:
    // ##########################################################################
    /// @name Constructors / Destructors
    // ##########################################################################
    /// @{

    /// a mutilation of bn, without any intervention or observation
    /** @warning bn is referenced, not copied: it must outlive the mutilation */
    explicit BNMutilation(const BayesNet< GUM_SCALAR >& bn);

    /// destructor
    ~BNMutilation();

    /// @}

    // ##########################################################################
    /// @name Interventions and observations
    // ##########################################################################
    /// @{

    /// an intervention on the variable of a node
    /**
     * @param node the node of the variable
     * @param value empty (equiprobability), a distribution or a 0/1 likelihood
     * @throw NotFound if node is not a node of the Bayesian network
     * @throw DuplicateElement if node already has an intervention
     * @throw InvalidArgument if node has an observation, or if value is not valid (size different
     * from the domain size of the variable, negative number, neither a distribution nor a 0/1
     * likelihood, null likelihood)
     */
    void addIntervention(NodeId node, const std::vector< GUM_SCALAR >& value);

    /// an intervention on a variable given by its name
    /** @throw NotFound if no variable has this name
     * @see addIntervention(NodeId, const std::vector< GUM_SCALAR >&) */
    void addIntervention(std::string_view name, const std::vector< GUM_SCALAR >& value);

    /// an observation of the variable of a node
    /**
     * @param node the node of the variable
     * @param value empty (equiprobability), a distribution or a 0/1 likelihood
     * @throw NotFound if node is not a node of the Bayesian network
     * @throw DuplicateElement if node is already observed
     * @throw InvalidArgument if node has an intervention, or if value is not valid (see
     * addIntervention)
     */
    void addObservation(NodeId node, const std::vector< GUM_SCALAR >& value);

    /// an observation of a variable given by its name
    /** @throw NotFound if no variable has this name
     * @see addObservation(NodeId, const std::vector< GUM_SCALAR >&) */
    void addObservation(std::string_view name, const std::vector< GUM_SCALAR >& value);

    /// @}

    // ##########################################################################
    /// @name Results
    // ##########################################################################
    /// @{

    /// the Bayesian network modified by the interventions and the observations
    /** The variables keep their names; the ids of the nodes are those of the Bayesian network,
     * except for the variables removed by a hard intervention. */
    BayesNet< GUM_SCALAR > mutilatedBN() const;

    /// the nodes whose evidence is to be entered in the mutilated Bayesian network
    /** every observation and every soft intervention */
    NodeSet evidenceNodes() const;

    /// the evidence of a node of evidenceNodes(): its value (the equiprobability if it was empty)
    /** @throw NotFound if node is not in evidenceNodes() */
    std::vector< GUM_SCALAR > evidence(NodeId node) const;

    /// @}

    private:
    /// the Bayesian network to mutilate
    const BayesNet< GUM_SCALAR >& _bn_;

    /// the (checked) values of the interventions and the observations
    NodeProperty< std::vector< GUM_SCALAR > > _interventions_;
    NodeProperty< std::vector< GUM_SCALAR > > _observations_;

    /// value checked against the variable of node (the equiprobability if value is empty)
    std::vector< GUM_SCALAR > _checkedValue_(NodeId                           node,
                                             const std::vector< GUM_SCALAR >& value) const;

    /// the index of the value if it is hard ([0, ..., 1, ..., 0]), the domain size otherwise
    static Idx _hardIndex_(const std::vector< GUM_SCALAR >& value);
  };

#ifndef GUM_NO_EXTERN_TEMPLATE_CLASS
  GUM_IGNORE_ATTRIBUTES_BEGIN
  extern template class GUM_PUBLIC_BN BNMutilation< double >;
  GUM_IGNORE_ATTRIBUTES_END
#endif

}   // namespace gum

#include <agrum/BN/algorithms/BNMutilation_tpl.h>

#endif   // GUM_BN_MUTILATION_H
