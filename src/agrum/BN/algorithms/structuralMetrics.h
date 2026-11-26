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


/** @file
 * @brief A class for comparing graphs based on their structures
 *
 * Classifies corresponding arcs, edges and nothing in a graph given a reference
 * graph to then return values of recall, precision and Fscore.
 *
 * @author Quentin FALCAND and Pierre-Henri WUILLEMIN(_at_LIP6)
 */
#ifndef GUM_LEARNING_STRUCTURAL_METRICS_H
#define GUM_LEARNING_STRUCTURAL_METRICS_H

#include <agrum/base/graphs/PDAG.h>
#include <agrum/BN/BayesNet.h>

namespace gum {

  /** @class StructuralMetrics
   * @brief A class for comparing graphs based on their structures
   *
   * For the graph measures, a pair of nodes is a true positive if it has the same arc or the same
   * edge in both graphs, a false positive if it is linked in the tested graph but not in the same
   * way as in the reference (extra link, arc instead of edge or edge instead of arc, and reversed
   * arc: a reversed arc counts as one false positive only, not as a false negative too), and a
   * false negative if it is linked in the reference only. The structural Hamming distance is
   * fp() + fn(). The skeleton measures ignore the orientations (a reversed arc is a true positive).
   *
   * @ingroup bn_group
   */
  class GUM_PUBLIC_BN StructuralMetrics {
    public:
    // ##########################################################################
    /// @name Constructors / Destructors
    // ##########################################################################
    /// @{

    /// default constructor
    StructuralMetrics();

    /// destructor
    ~StructuralMetrics();

    /// @}

    // ##########################################################################
    /// @name Accessors
    // ##########################################################################
    /// @{
    /// compare two DiGraphs (nodes matched by NodeId, no alignment)
    void compare(const DiGraph& ref, const DiGraph& test);
    /// compare two UndiGraphs (nodes matched by NodeId, no alignment)
    void compare(const UndiGraph& ref, const UndiGraph& test);
    /// compare two PDAGs (nodes matched by NodeId, no alignment)
    void compare(const PDAG& ref, const PDAG& test);
    /// compare two BNs via their essential graphs (nodes matched by variable
    /// name). For a DAG-level BN comparison, align NodeIds manually and use
    /// compare(DiGraph, DiGraph) with bn.dag().
    template < typename GS1, typename GS2 >
    void compare(const BayesNet< GS1 >& ref, const BayesNet< GS2 >& test);
    /// compare a PDAG with the essential graph of a reference BN
    /// (nodes matched by NodeId, no name-based alignment)
    template < GUM_Numeric GUM_SCALAR >
    void compare(const BayesNet< GUM_SCALAR >& ref, const PDAG& test);
    /// compare the essential graph of a BN with a reference PDAG
    /// (nodes matched by NodeId, no name-based alignment)
    template < GUM_Numeric GUM_SCALAR >
    void compare(const PDAG& ref, const BayesNet< GUM_SCALAR >& test);

    /// Measures for the skeleton, aka graph without orientations
    double tp_skeleton() const;
    double fp_skeleton() const;
    double fn_skeleton() const;
    double tn_skeleton() const;
    double precision_skeleton() const;
    double recall_skeleton() const;
    double f_score_skeleton() const;
    double shd_skeleton() const;

    /// Measures for the graphs
    double tp() const;
    double fp() const;
    double fn() const;
    double tn() const;
    double precision() const;
    double recall() const;
    double f_score() const;
    double shd() const;

    // Causal measure for DAGs
    double sid(const DAG& ref, const DAG& test) const;
    /// SID overload comparing the DAGs of two BNs (NOT their essential graphs).
    template < typename GS1, typename GS2 >
    double sid(const BayesNet< GS1 >& ref, const BayesNet< GS2 >& test) const;

    private:
    /// Confusion matrix
    /*    __________________________________________________
     *  |   \predicted |           |           |           |
     *  |true\         |    -->    |    ---    |     X     |
     *  |--------------|-----------|-----------|-----------|
     *  |      -->     | true arc  |wrong edge |wrong none |
     *  |              | mis. arc  |      arc  |      arc  |
     *  |--------------|-----------|-----------|-----------|
     *  |      ---     |wrong arc  | true edge |wrong none |
     *  |              |      edge |           |      edge |
     *  |--------------|-----------|-----------|-----------|
     *  |       X      |wrong arc  |wrong edge | true none |
     *  |      	       |      none |      none |           |
     *  | _____________|___________|___________|___________|
     *
     */
    double _true_edge_, _true_arc_, _true_none_;
    double _wrong_edge_arc_, _wrong_edge_none_;
    double _wrong_arc_edge_, _wrong_arc_none_, _misoriented_arc_;
    double _wrong_none_edge_, _wrong_none_arc_;
    // double  _precision_,  _recall_,  _f_score_;

    /// Number of nodes in the compared graphs (set by compare()).
    Size _size_;
  };

} /* namespace gum */

/// always include templated methods
#include <agrum/BN/algorithms/structuralMetrics_tpl.h>

#endif /* GUM_LEARNING_STRUCTURAL_METRICS_H */
