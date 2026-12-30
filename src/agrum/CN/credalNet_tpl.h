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
#include <sstream>

#include <agrum/agrum.h>

#include <agrum/base/core/configuration/configuration.h>
#include <agrum/base/core/dot/dotElements.h>
#include <agrum/CN/credalNet.h>

#include <agrum/base/core/math/math_utils.h>
#include <agrum/base/core/utils_string.h>

namespace gum {
  namespace credal {

    template < GUM_Numeric GUM_SCALAR >
    CredalNet< GUM_SCALAR >::CredalNet() {
      _initParams_();

      _src_bn_     = BayesNet< GUM_SCALAR >();
      _src_bn_min_ = BayesNet< GUM_SCALAR >();
      _src_bn_max_ = BayesNet< GUM_SCALAR >();

      GUM_CONSTRUCTOR(CredalNet);
    }

    template < GUM_Numeric GUM_SCALAR >
    NodeId CredalNet< GUM_SCALAR >::addVariable(std::string_view name, const Size& card) {
      RangeVariable var(name, "node " + std::string{name}, card);

      NodeId a = _src_bn_.add(var);
      NodeId b = _src_bn_min_.add(var);
      NodeId c = _src_bn_max_.add(var);
      _credalSetsChanged_();

      if (a != b || a != c /*|| b != c*/)
        GUM_ERROR(OperationNotAllowed,
                  "addVariable : not the same id over all networks : " << a << ", " << b << ", "
                                                                       << c);

      return a;
    }

    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::addArc(const NodeId& tail, const NodeId& head) {
      _src_bn_.addArc(tail, head);
      _src_bn_min_.addArc(tail, head);
      _src_bn_max_.addArc(tail, head);
      _credalSetsChanged_();
    }

    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::addArc(std::string_view tail, std::string_view head) {
      addArc(_src_bn_.idFromName(tail), _src_bn_.idFromName(head));
    }

    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::setAllVertices(
        const NodeId&                                                  id,
        const std::vector< std::vector< std::vector< GUM_SCALAR > > >& cpt) {
      if (const auto nbrRows = _nbrRows_(id); cpt.size() != nbrRows)
        GUM_ERROR(SizeError,
                  "setAllVertices: " << cpt.size() << " credal sets given for '"
                                     << _src_bn_.variable(id).name() << "', whose CPT has "
                                     << nbrRows << " rows")

      for (Idx entry = 0; entry < cpt.size(); ++entry)
        _checkVertices_(id, entry, cpt[entry]);

      _credalNet_src_cpt_.set(id, cpt);
      for (Size entry = 0; entry < cpt.size(); ++entry)
        _setEnvelope_(id, entry, cpt[entry]);
      _specificationsOf_(id).assign(cpt.size(), {CredalSetSpecification::Vertices, {}});
      _credalSetsChanged_();
    }

    template < GUM_Numeric GUM_SCALAR >
    Size CredalNet< GUM_SCALAR >::_nbrRows_(NodeId id) const {
      return _src_bn_.cpt(id).domainSize() / _src_bn_.variable(id).domainSize();
    }

    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::_checkEntry_(NodeId id, Idx entry) const {
      if (const auto nbrRows = _nbrRows_(id); entry >= nbrRows)
        GUM_ERROR(OutOfBounds,
                  "the CPT of '" << _src_bn_.variable(id).name() << "' has " << nbrRows
                                 << " rows: no row " << entry << " (the first one is 0)")
    }

    template < GUM_Numeric GUM_SCALAR >
    std::vector< std::vector< std::vector< GUM_SCALAR > > >&
        CredalNet< GUM_SCALAR >::_verticesOf_(const NodeId& id) const {
      const auto entry_size = _nbrRows_(id);
      if (!_credalNet_src_cpt_.exists(id)) _credalNet_src_cpt_.insert(id, {});
      auto& rows = _credalNet_src_cpt_[id];
      // the parents may have changed since the vertices were set
      if (rows.size() != entry_size) rows.assign(entry_size, {});
      return rows;
    }

    template < GUM_Numeric GUM_SCALAR >
    std::vector< typename CredalNet< GUM_SCALAR >::_RowSpecification_ >&
        CredalNet< GUM_SCALAR >::_specificationsOf_(const NodeId& id) {
      const auto entry_size = _nbrRows_(id);
      if (!_specifications_.exists(id)) _specifications_.insert(id, {});
      auto& rows = _specifications_[id];
      // the parents may have changed since the specifications were set
      if (rows.size() != entry_size) rows.assign(entry_size, {});
      return rows;
    }

    template < GUM_Numeric GUM_SCALAR >
    const typename CredalNet< GUM_SCALAR >::_RowSpecification_&
        CredalNet< GUM_SCALAR >::_specificationOf_(NodeId id, Idx entry) const {
      static const _RowSpecification_ intervals;
      _checkEntry_(id, entry);
      if (!_specifications_.exists(id) || _specifications_[id].size() != _nbrRows_(id))
        return intervals;
      return _specifications_[id][entry];
    }

    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::_setEnvelope_(
        const NodeId&                                   id,
        const Size&                                     entry,
        const std::vector< std::vector< GUM_SCALAR > >& vertices) {
      std::vector< GUM_SCALAR > lower = vertices[0];
      std::vector< GUM_SCALAR > upper = vertices[0];
      for (const auto& vertex: vertices)
        for (Size k = 0; k < vertex.size(); ++k) {
          lower[k] = std::min(lower[k], vertex[k]);
          upper[k] = std::max(upper[k], vertex[k]);
        }
      _writeInterval_(id, entry, lower, upper);
    }

    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::setVertices(const NodeId&                                   id,
                                              const Size&                                     entry,
                                              const std::vector< std::vector< GUM_SCALAR > >& cpt) {
      _checkEntry_(id, entry);
      _checkVertices_(id, entry, cpt);

      _verticesOf_(id)[entry]       = cpt;
      _specificationsOf_(id)[entry] = {CredalSetSpecification::Vertices, {}};
      _setEnvelope_(id, entry, cpt);
      _credalSetsChanged_();
    }

    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::_checkVertices_(
        const NodeId&                                   id,
        Idx                                             entry,
        const std::vector< std::vector< GUM_SCALAR > >& vertices) const {
      const auto& var = _src_bn_.variable(id);
      if (vertices.empty())
        GUM_ERROR(SizeError, "no vertex for the row " << entry << " of '" << var.name() << "'")
      const auto epsilon = GUM_SCALAR(config().epsilonStandard());
      for (const auto& vertex: vertices) {
        if (vertex.size() != var.domainSize())
          GUM_ERROR(SizeError,
                    "a vertex of the row " << entry << " of '" << var.name() << "' has "
                                           << vertex.size() << " values instead of "
                                           << var.domainSize())
        GUM_SCALAR sum = 0;
        for (const auto p: vertex) {
          if (!(p >= -epsilon && p <= 1 + epsilon))   // NaN included
            GUM_ERROR(CPTError,
                      "a vertex of the row " << entry << " of '" << var.name()
                                             << "' has a value outside [0, 1]: " << vertex)
          sum += p;
        }
        if (!gum::isCloseToOne(sum, epsilon))
          GUM_ERROR(CPTError,
                    "a vertex of the row " << entry << " of '" << var.name()
                                           << "' does not sum to one: " << vertex)
      }
    }

    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::setVertices(const NodeId&                                   id,
                                              Instantiation                                   ins,
                                              const std::vector< std::vector< GUM_SCALAR > >& cpt) {
      setVertices(id, _entryOf_(id, std::move(ins)), cpt);
    }

    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::setAllIntervals(const NodeId&                    id,
                                                  const std::vector< GUM_SCALAR >& givenLower,
                                                  const std::vector< GUM_SCALAR >& givenUpper) {
      const auto dSize = _src_bn_.variable(id).domainSize();
      const auto size  = _src_bn_.cpt(id).domainSize();
      if (givenLower.size() != size || givenUpper.size() != size)
        GUM_ERROR(SizeError,
                  "setAllIntervals: " << givenLower.size() << " lower bounds and "
                                      << givenUpper.size() << " upper bounds given for '"
                                      << _src_bn_.variable(id).name() << "', whose CPT has " << size
                                      << " values")
      auto lower = _boundsInUnitInterval_(id, givenLower);
      auto upper = _boundsInUnitInterval_(id, givenUpper);

      // the vertices of every row are computed before anything is changed
      std::vector< std::vector< std::vector< GUM_SCALAR > > > vertices(size / dSize);
      // the node is the first variable of its CPT: the row entry is [entry * dSize, (entry + 1) *
      // dSize)
      for (Idx entry = 0; entry < vertices.size(); ++entry) {
        const auto from = static_cast< std::ptrdiff_t >(entry * dSize);
        const auto to   = from + static_cast< std::ptrdiff_t >(dSize);
        vertices[entry] = _verticesOfIntervals_(
            id,
            entry,
            std::vector< GUM_SCALAR >(lower.begin() + from, lower.begin() + to),
            std::vector< GUM_SCALAR >(upper.begin() + from, upper.begin() + to));
      }

      _src_bn_min_.cpt(id).fillWith(lower);
      _src_bn_max_.cpt(id).fillWith(upper);
      _verticesOf_(id) = std::move(vertices);
      _specificationsOf_(id).assign(size / dSize, {});
      _credalSetsChanged_();
    }

    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::setInterval(const NodeId&                    id,
                                              const Idx&                       entry,
                                              const std::vector< GUM_SCALAR >& givenLower,
                                              const std::vector< GUM_SCALAR >& givenUpper) {
      const auto dSize = _src_bn_.variable(id).domainSize();
      if (givenLower.size() != dSize || givenUpper.size() != dSize)
        GUM_ERROR(SizeError,
                  "setInterval: " << givenLower.size() << " lower bounds and " << givenUpper.size()
                                  << " upper bounds given for '" << _src_bn_.variable(id).name()
                                  << "', which has " << dSize << " states")
      _checkEntry_(id, entry);
      const auto lower = _boundsInUnitInterval_(id, givenLower);
      const auto upper = _boundsInUnitInterval_(id, givenUpper);

      // the vertices are computed before anything is changed
      auto vertices = _verticesOfIntervals_(id, entry, lower, upper);

      _writeInterval_(id, entry, lower, upper);
      _verticesOf_(id)[entry]       = std::move(vertices);
      _specificationsOf_(id)[entry] = {};
      _credalSetsChanged_();
    }

    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::_writeInterval_(const NodeId&                    id,
                                                  const Idx&                       entry,
                                                  const std::vector< GUM_SCALAR >& lower,
                                                  const std::vector< GUM_SCALAR >& upper) {
      Tensor< GUM_SCALAR >* const tensor_min(
          const_cast< Tensor< GUM_SCALAR >* const >(&_src_bn_min_.cpt(id)));
      Tensor< GUM_SCALAR >* const tensor_max(
          const_cast< Tensor< GUM_SCALAR >* const >(&_src_bn_max_.cpt(id)));

      const auto var_dSize = _src_bn_.variable(id).domainSize();

      Instantiation min(tensor_min);
      Instantiation max(tensor_max);

      // the node is the first variable of its CPT: the row entry starts at entry * var_dSize
      // (the CPTs of a copied or created BayesNet are always MultiDimArray)
      using Array = MultiDimArray< GUM_SCALAR >;
      dynamic_cast< const Array& >(*tensor_min->content()).fromOffset(min, entry * var_dSize);
      dynamic_cast< const Array& >(*tensor_max->content()).fromOffset(max, entry * var_dSize);

      for (Size i = 0; i < var_dSize; i++) {
        tensor_min->set(min, lower[i]);
        tensor_max->set(max, upper[i]);
        ++min;
        ++max;
      }
    }

    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::setInterval(const NodeId&                    id,
                                              Instantiation                    ins,
                                              const std::vector< GUM_SCALAR >& lower,
                                              const std::vector< GUM_SCALAR >& upper) {
      setInterval(id, _entryOf_(id, std::move(ins)), lower, upper);
    }

    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::setAllIntervals(std::string_view                 name,
                                                  const std::vector< GUM_SCALAR >& lower,
                                                  const std::vector< GUM_SCALAR >& upper) {
      setAllIntervals(_src_bn_.idFromName(name), lower, upper);
    }

    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::setInterval(std::string_view                 name,
                                              const Idx&                       entry,
                                              const std::vector< GUM_SCALAR >& lower,
                                              const std::vector< GUM_SCALAR >& upper) {
      setInterval(_src_bn_.idFromName(name), entry, lower, upper);
    }

    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::setInterval(std::string_view                 name,
                                              Instantiation                    ins,
                                              const std::vector< GUM_SCALAR >& lower,
                                              const std::vector< GUM_SCALAR >& upper) {
      setInterval(_src_bn_.idFromName(name), std::move(ins), lower, upper);
    }

    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::setAllVertices(
        std::string_view                                               name,
        const std::vector< std::vector< std::vector< GUM_SCALAR > > >& cpt) {
      setAllVertices(_src_bn_.idFromName(name), cpt);
    }

    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::setVertices(std::string_view                                name,
                                              const Size&                                     entry,
                                              const std::vector< std::vector< GUM_SCALAR > >& cpt) {
      setVertices(_src_bn_.idFromName(name), entry, cpt);
    }

    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::setVertices(std::string_view                                name,
                                              Instantiation                                   ins,
                                              const std::vector< std::vector< GUM_SCALAR > >& cpt) {
      setVertices(_src_bn_.idFromName(name), std::move(ins), cpt);
    }

    template < GUM_Numeric GUM_SCALAR >
    std::vector< std::vector< GUM_SCALAR > > CredalNet< GUM_SCALAR >::_verticesOfConstraints_(
        const NodeId&                                   id,
        const std::vector< std::vector< GUM_SCALAR > >& A,
        const std::vector< GUM_SCALAR >&                b,
        const std::vector< std::vector< GUM_SCALAR > >& Aeq,
        const std::vector< GUM_SCALAR >&                beq) const {
      const auto& var   = _src_bn_.variable(id);
      const auto  dSize = var.domainSize();

      if (A.size() != b.size())
        GUM_ERROR(InvalidArgument,
                  "setLinearConstraints: " << A.size() << " rows of coefficients in A but "
                                           << b.size() << " values in b")
      if (Aeq.size() != beq.size())
        GUM_ERROR(InvalidArgument,
                  "setLinearConstraints: " << Aeq.size() << " rows of coefficients in Aeq but "
                                           << beq.size() << " values in beq")
      for (const auto* rows: {&A, &Aeq})
        for (const auto& row: *rows)
          if (row.size() != dSize)
            GUM_ERROR(InvalidArgument,
                      "setLinearConstraints: a row of coefficients has "
                          << row.size() << " values but the variable '" << var.name() << "' has "
                          << dSize << " states")
      const auto finite = [](const std::vector< GUM_SCALAR >& v) {
        return std::ranges::all_of(v, [](const GUM_SCALAR x) { return std::isfinite(x); });
      };
      if (!finite(b) || !finite(beq) || !std::ranges::all_of(A, finite)
          || !std::ranges::all_of(Aeq, finite))
        GUM_ERROR(InvalidArgument,
                  "setLinearConstraints: a coefficient of the constraints on '"
                      << var.name() << "' is not finite")

      lp::LpInterface< GUM_SCALAR > lp;
      const auto                    cols = lp.addCols(static_cast< unsigned int >(dSize));

      // a row of zero coefficients is either always true or never true: it is not given to lrs
      bool       feasible = true;
      const auto addRow   = [&lp, &cols, &feasible](const std::vector< GUM_SCALAR >& row,
                                                    const GUM_SCALAR&                rhs,
                                                    bool                             equality) {
        if (std::ranges::all_of(row, [](const GUM_SCALAR& c) { return c == 0; })) {
          if (rhs < 0 || (equality && rhs != 0)) feasible = false;
          return;
        }
        lp::LpExpr expr;
        for (Size k = 0; k < row.size(); ++k)
          if (row[k] != 0) expr += lp::LpExpr::multiply(row[k], cols[k]);
        if (equality) lp.addRow(lp::LpExpr::lessThan(rhs, expr));
        lp.addRow(lp::LpExpr::lessThan(std::move(expr), rhs));
      };
      for (Size r = 0; r < A.size(); ++r)
        addRow(A[r], b[r], false);
      for (Size r = 0; r < Aeq.size(); ++r)
        addRow(Aeq[r], beq[r], true);
      lp.addProba();

      std::vector< std::vector< GUM_SCALAR > > vertices;
      if (feasible) vertices = lp.solve();
      if (vertices.empty())
        GUM_ERROR(InvalidArgument,
                  "setLinearConstraints: the constraints on the probabilities of '"
                      << var.name() << "' have no solution")
      return vertices;
    }

    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::setLinearConstraints(
        const NodeId&                                   id,
        const Size&                                     entry,
        const std::vector< std::vector< GUM_SCALAR > >& A,
        const std::vector< GUM_SCALAR >&                b,
        const std::vector< std::vector< GUM_SCALAR > >& Aeq,
        const std::vector< GUM_SCALAR >&                beq) {
      _checkEntry_(id, entry);   // before the computation of the vertices
      setVertices(id, entry, _verticesOfConstraints_(id, A, b, Aeq, beq));
      _specificationsOf_(id)[entry] = {CredalSetSpecification::LinearConstraints, {A, b, Aeq, beq}};
    }

    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::setLinearConstraints(
        const NodeId&                                   id,
        Instantiation                                   ins,
        const std::vector< std::vector< GUM_SCALAR > >& A,
        const std::vector< GUM_SCALAR >&                b,
        const std::vector< std::vector< GUM_SCALAR > >& Aeq,
        const std::vector< GUM_SCALAR >&                beq) {
      setLinearConstraints(id, _entryOf_(id, std::move(ins)), A, b, Aeq, beq);
    }

    template < GUM_Numeric GUM_SCALAR >
    Idx CredalNet< GUM_SCALAR >::_entryOf_(const NodeId& id, Instantiation ins) const {
      const Tensor< GUM_SCALAR >* const tensor(&_src_bn_.cpt(id));

      // the variables of ins are reordered as those of the CPT (beware of slaves & master)
      Instantiation ref(tensor);
      ref.forgetMaster();
      ins.forgetMaster();
      const auto& vseq = ref.variablesSequence();
      if (ins.variablesSequence() != vseq) {
        ins.reorder(ref);
        if (ins.variablesSequence() != vseq)
          GUM_ERROR(OperationNotAllowed,
                    "instantiation : " << ins << " is not valid for node id " << id
                                       << " which accepts instantiations such as (order is not "
                                          "important) : "
                                       << ref);
      }

      Idx entry = 0, jump = 1;
      for (Idx i = 0, end = ins.nbrDim(); i < end; i++) {
        if (_src_bn_.nodeId(ins.variable(i)) == id) continue;
        entry += ins.val(i) * jump;
        jump *= ins.variable(i).domainSize();
      }
      return entry;
    }

    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::setLinearConstraints(
        std::string_view                                name,
        const Size&                                     entry,
        const std::vector< std::vector< GUM_SCALAR > >& A,
        const std::vector< GUM_SCALAR >&                b,
        const std::vector< std::vector< GUM_SCALAR > >& Aeq,
        const std::vector< GUM_SCALAR >&                beq) {
      setLinearConstraints(_src_bn_.idFromName(name), entry, A, b, Aeq, beq);
    }

    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::setLinearConstraints(
        std::string_view                                name,
        Instantiation                                   ins,
        const std::vector< std::vector< GUM_SCALAR > >& A,
        const std::vector< GUM_SCALAR >&                b,
        const std::vector< std::vector< GUM_SCALAR > >& Aeq,
        const std::vector< GUM_SCALAR >&                beq) {
      setLinearConstraints(_src_bn_.idFromName(name), std::move(ins), A, b, Aeq, beq);
    }

    ////////////////////////////////////////////////
    /// bnet accessors / shortcuts

    template < GUM_Numeric GUM_SCALAR >
    Instantiation CredalNet< GUM_SCALAR >::cptInstantiation(const NodeId& id) {
      return Instantiation(_src_bn_.cpt(id));
    }

    template < GUM_Numeric GUM_SCALAR >
    Instantiation CredalNet< GUM_SCALAR >::cptInstantiation(std::string_view name) {
      return cptInstantiation(_src_bn_.idFromName(name));
    }

    template < GUM_Numeric GUM_SCALAR >
    Size CredalNet< GUM_SCALAR >::domainSize(const NodeId& id) {
      return _src_bn_.variable(id).domainSize();
    }

    template < GUM_Numeric GUM_SCALAR >
    Size CredalNet< GUM_SCALAR >::domainSize(std::string_view name) {
      return domainSize(_src_bn_.idFromName(name));
    }

    ///////////////////////////////////////////////

    template < GUM_Numeric GUM_SCALAR >
    CredalNet< GUM_SCALAR >::CredalNet(std::string_view src_min_num, std::string_view src_max_den) {
      _initParams_();
      _initCNNets_(src_min_num, src_max_den);

      GUM_CONSTRUCTOR(CredalNet);
    }

    template < GUM_Numeric GUM_SCALAR >
    CredalNet< GUM_SCALAR >::CredalNet(const BayesNet< GUM_SCALAR >& src_min_num,
                                       const BayesNet< GUM_SCALAR >& src_max_den) {
      _initParams_();
      _initCNNets_(src_min_num, src_max_den);

      GUM_CONSTRUCTOR(CredalNet);
    }

    template < GUM_Numeric GUM_SCALAR >
    CredalNet< GUM_SCALAR >
        CredalNet< GUM_SCALAR >::fromBNWithMargin(const BayesNet< GUM_SCALAR >& bn,
                                                  GUM_SCALAR                    delta) {
      if (!(delta >= 0 && delta <= 1))   // NaN included
        GUM_ERROR(InvalidArgument, "the margin (" << delta << ") is not in [0, 1]")
      return _fromBNBounds_(bn, [delta](GUM_SCALAR p) {
        return std::pair{std::max(GUM_SCALAR(0), p - delta), std::min(GUM_SCALAR(1), p + delta)};
      });
    }

    template < GUM_Numeric GUM_SCALAR >
    CredalNet< GUM_SCALAR >
        CredalNet< GUM_SCALAR >::fromBNWithContamination(const BayesNet< GUM_SCALAR >& bn,
                                                         GUM_SCALAR                    epsilon) {
      if (!(epsilon >= 0 && epsilon <= 1))   // NaN included
        GUM_ERROR(InvalidArgument, "the contamination (" << epsilon << ") is not in [0, 1]")
      return _fromBNBounds_(bn, [epsilon](GUM_SCALAR p) {
        return std::pair{(1 - epsilon) * p, (1 - epsilon) * p + epsilon};
      });
    }

    template < GUM_Numeric GUM_SCALAR >
    CredalNet< GUM_SCALAR > CredalNet< GUM_SCALAR >::_fromBNBounds_(
        const BayesNet< GUM_SCALAR >&                                           bn,
        const std::function< std::pair< GUM_SCALAR, GUM_SCALAR >(GUM_SCALAR) >& bounds) {
      BayesNet< GUM_SCALAR > bnMin(bn);
      BayesNet< GUM_SCALAR > bnMax(bn);
      for (const auto node: bn.nodes()) {
        const auto&               cpt = bn.cpt(node);
        std::vector< GUM_SCALAR > lower;
        std::vector< GUM_SCALAR > upper;
        lower.reserve(cpt.domainSize());
        upper.reserve(cpt.domainSize());
        Instantiation inst(cpt);
        for (inst.setFirst(); !inst.end(); inst.inc()) {
          const auto [lo, hi] = bounds(cpt.get(inst));
          lower.push_back(lo);
          upper.push_back(hi);
        }
        // the CPTs of the copies have the same variables in the same order
        bnMin.cpt(node).fillWith(lower);
        bnMax.cpt(node).fillWith(upper);
      }
      CredalNet< GUM_SCALAR > cn(bnMin, bnMax);
      cn._src_bn_ = bn;   // and not its lower bounds
      cn.checkCredalSets();
      return cn;
    }

    template < GUM_Numeric GUM_SCALAR >
    CredalNet< GUM_SCALAR >::CredalNet(const CredalNet< GUM_SCALAR >& from) :
        _epsilonMin_(from._epsilonMin_), _epsilonMax_(from._epsilonMax_),
        _epsilonMoy_(from._epsilonMoy_), _epsRedund_(from._epsRedund_),
        _separatelySpecified_(from._separatelySpecified_),
        _verticesUpToDate_(from._verticesUpToDate_), _specifications_(from._specifications_),
        _src_bn_(from._src_bn_), _src_bn_min_(from._src_bn_min_), _src_bn_max_(from._src_bn_max_),
        _credalNet_src_cpt_(from._credalNet_src_cpt_),
        _original_nodeType_(from._original_nodeType_),
        _hasComputedBinaryCPTMinMax_(from._hasComputedBinaryCPTMinMax_),
        _binCptMin_(from._binCptMin_), _binCptMax_(from._binCptMax_) {
      GUM_CONS_CPY(CredalNet);
    }

    template < GUM_Numeric GUM_SCALAR >
    CredalNet< GUM_SCALAR >::CredalNet(CredalNet< GUM_SCALAR >&& from) noexcept :
        _epsilonMin_(from._epsilonMin_), _epsilonMax_(from._epsilonMax_),
        _epsilonMoy_(from._epsilonMoy_), _epsRedund_(from._epsRedund_),
        _separatelySpecified_(from._separatelySpecified_),
        _verticesUpToDate_(from._verticesUpToDate_),
        _specifications_(std::move(from._specifications_)), _src_bn_(std::move(from._src_bn_)),
        _src_bn_min_(std::move(from._src_bn_min_)), _src_bn_max_(std::move(from._src_bn_max_)),
        _credalNet_src_cpt_(std::move(from._credalNet_src_cpt_)),
        _original_nodeType_(std::move(from._original_nodeType_)),
        _hasComputedBinaryCPTMinMax_(from._hasComputedBinaryCPTMinMax_),
        _binCptMin_(std::move(from._binCptMin_)), _binCptMax_(std::move(from._binCptMax_)) {
      GUM_CONS_MOV(CredalNet);
    }

    template < GUM_Numeric GUM_SCALAR >
    CredalNet< GUM_SCALAR >&
        CredalNet< GUM_SCALAR >::operator=(const CredalNet< GUM_SCALAR >& from) {
      GUM_OP_CPY(CredalNet);
      if (this != &from) *this = CredalNet< GUM_SCALAR >(from);
      return *this;
    }

    template < GUM_Numeric GUM_SCALAR >
    CredalNet< GUM_SCALAR >&
        CredalNet< GUM_SCALAR >::operator=(CredalNet< GUM_SCALAR >&& from) noexcept {
      GUM_OP_MOV(CredalNet);
      if (this == &from) return *this;
      _epsilonMin_                 = from._epsilonMin_;
      _epsilonMax_                 = from._epsilonMax_;
      _epsilonMoy_                 = from._epsilonMoy_;
      _epsRedund_                  = from._epsRedund_;
      _separatelySpecified_        = from._separatelySpecified_;
      _verticesUpToDate_           = from._verticesUpToDate_;
      _specifications_             = std::move(from._specifications_);
      _src_bn_                     = std::move(from._src_bn_);
      _src_bn_min_                 = std::move(from._src_bn_min_);
      _src_bn_max_                 = std::move(from._src_bn_max_);
      _credalNet_src_cpt_          = std::move(from._credalNet_src_cpt_);
      _original_nodeType_          = std::move(from._original_nodeType_);
      _hasComputedBinaryCPTMinMax_ = from._hasComputedBinaryCPTMinMax_;
      _binCptMin_                  = std::move(from._binCptMin_);
      _binCptMax_                  = std::move(from._binCptMax_);
      return *this;
    }

    template < GUM_Numeric GUM_SCALAR >
    CredalNet< GUM_SCALAR >::~CredalNet() {
      GUM_DESTRUCTOR(CredalNet);
    }

    // from BNs with numerators & denominators or cpts & denominators to credal
    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::contaminate(GUM_SCALAR beta, bool oneNet) {
      this->contaminate(beta, oneNet, false);
    }

    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::contaminate(GUM_SCALAR beta, bool oneNet, bool keepZeroes) {
      if (!(beta >= 0 && beta <= 1))   // NaN included
        GUM_ERROR(InvalidArgument, "contaminate: beta must be in [0, 1], not " << beta)
      // the bounds of every node are computed before anything is changed
      NodeProperty< std::pair< std::vector< GUM_SCALAR >, std::vector< GUM_SCALAR > > > bounds;
      GUM_SCALAR epsi_min = 1.;
      GUM_SCALAR epsi_max = 0.;
      GUM_SCALAR epsi_moy = 0.;
      GUM_SCALAR epsi_den = 0.;

      for (auto node: srcBN().nodes()) {
        auto& [lowers, uppers] = bounds.insert(node, {}).second;
        const Tensor< GUM_SCALAR >* const tensor(&_src_bn_.cpt(node));

        Tensor< GUM_SCALAR >* const tensor_min(
            const_cast< Tensor< GUM_SCALAR >* const >(&_src_bn_min_.cpt(node)));
        Tensor< GUM_SCALAR >* const tensor_max(
            const_cast< Tensor< GUM_SCALAR >* const >(&_src_bn_max_.cpt(node)));

        Size var_dSize  = _src_bn_.variable(node).domainSize();
        Size entry_size = tensor->domainSize() / var_dSize;

        Instantiation ins(tensor);
        Instantiation ins_min(tensor_min);
        Instantiation ins_max(tensor_max);

        ins.setFirst();
        ins_min.setFirst();
        ins_max.setFirst();

        std::vector< GUM_SCALAR > vertex(var_dSize);

        for (Size entry = 0; entry < entry_size; entry++) {
          GUM_SCALAR den;

          if (oneNet) den = 0;
          else den = tensor_max->get(ins_max);

          Size nbm = 0;

          for (Size modality = 0; modality < var_dSize; modality++) {
            vertex[modality] = tensor->get(ins);

            if (oneNet) {
              den += vertex[modality];

              if (vertex[modality] < 1 && vertex[modality] > 0)
                GUM_ERROR(OperationNotAllowed,
                          "contaminate : the BayesNet contains "
                          "probabilities and not event counts "
                          "although user precised oneNet = "
                              << oneNet);
            }

            if (vertex[modality] > 0) nbm++;

            ++ins;
          }

          /// check sum is 1 if not oneNet (we are not using counts)
          if (!oneNet) {
            GUM_SCALAR sum = 0;

            for (auto modality = vertex.cbegin(), theEnd = vertex.cend(); modality != theEnd;
                 ++modality) {
              sum += *modality;
            }

            if (std::fabs(1. - sum) > _epsRedund_) {
              GUM_ERROR(CPTError,
                        _src_bn_.variable(node).name()
                            << "(" << _epsRedund_ << ")  does not sum to one for" << " " << entry
                            << std::endl
                            << vertex << std::endl
                            << ins << std::endl);
            }
          }

          /// end check sum is 1

          GUM_SCALAR epsilon;

          if (beta == 0) epsilon = 0;
          else if (den == 0 || beta == 1) epsilon = GUM_SCALAR(1.0);
          else epsilon = GUM_SCALAR(std::pow(beta, std::log1p(den)));

          epsi_moy += epsilon;
          epsi_den += 1;

          if (epsilon > epsi_max) epsi_max = epsilon;

          if (epsilon < epsi_min) epsi_min = epsilon;

          GUM_SCALAR min, max;

          for (Size modality = 0; modality < var_dSize; modality++) {
            if ((vertex[modality] > 0 && nbm > 1) || !keepZeroes) {
              min = GUM_SCALAR((1. - epsilon) * vertex[modality]);

              if (oneNet) min = GUM_SCALAR(min * 1.0 / den);

              max = GUM_SCALAR(min + epsilon);
            } else {
              // if ( ( vertex[modality] == 0 && keepZeroes ) || (
              // vertex[modality] > 0 && nbm <= 1 ) || ( vertex[modality] == 0
              // && nbm <= 1 ) ) {
              min = vertex[modality];

              if (oneNet) min = GUM_SCALAR(min * 1.0 / den);

              max = min;
            }

            lowers.push_back(min);
            uppers.push_back(max);

            ++ins_min;
            ++ins_max;
          }   // end of : for each modality
        }   // end of : for each entry
      }   // end of : for each variable

      for (const auto& [node, b]: bounds) {
        _src_bn_min_.cpt(node).fillWith(b.first);
        _src_bn_max_.cpt(node).fillWith(b.second);
      }
      _epsilonMin_ = epsi_min;
      _epsilonMax_ = epsi_max;
      _epsilonMoy_ = (GUM_SCALAR)epsi_moy / (GUM_SCALAR)epsi_den;

      _intervalToCredal_();
    }

    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::lagrangeNormalization() {
      for (auto node: _src_bn_.nodes()) {
        const Tensor< GUM_SCALAR >* const tensor(&_src_bn_.cpt(node));

        auto var_dSize  = _src_bn_.variable(node).domainSize();
        auto entry_size = tensor->domainSize() / var_dSize;

        Instantiation ins(tensor);

        ins.setFirst();

        std::vector< GUM_SCALAR > vertex(var_dSize);

        for (Size entry = 0; entry < entry_size; entry++) {
          bool          zeroes   = false;
          Instantiation ins_prev = ins;

          for (Size modality = 0; modality < var_dSize; modality++) {
            vertex[modality] = tensor->get(ins);

            if (vertex[modality] < 1 && vertex[modality] > 0)
              GUM_ERROR(OperationNotAllowed,
                        "lagrangeNormalization : the BayesNet "
                        "contains probabilities and not event "
                        "counts.");

            if (!zeroes && vertex[modality] == 0) { zeroes = true; }

            ++ins;
          }

          if (zeroes) {
            ins = ins_prev;

            for (Size modality = 0; modality < var_dSize; modality++) {
              tensor->set(ins, tensor->get(ins) + 1);
              ++ins;
            }
          }
        }   // end of : for each entry
      }   // end of : for each variable
    }

    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::learnImpreciseDirichletModel(const Idx s, const bool keepZeroes) {
      // the bounds of every node are computed before anything is changed
      NodeProperty< std::pair< std::vector< GUM_SCALAR >, std::vector< GUM_SCALAR > > > bounds;
      for (auto node: _src_bn_.nodes()) {
        auto& [lowers, uppers] = bounds.insert(node, {}).second;
        const Tensor< GUM_SCALAR >* const tensor(&_src_bn_.cpt(node));

        Tensor< GUM_SCALAR >* const tensor_min(
            const_cast< Tensor< GUM_SCALAR >* const >(&_src_bn_min_.cpt(node)));
        Tensor< GUM_SCALAR >* const tensor_max(
            const_cast< Tensor< GUM_SCALAR >* const >(&_src_bn_max_.cpt(node)));

        Size var_dSize  = _src_bn_.variable(node).domainSize();
        Size entry_size = tensor->domainSize() / var_dSize;

        Instantiation ins(tensor);
        Instantiation ins_min(tensor_min);
        Instantiation ins_max(tensor_max);

        ins.setFirst();
        ins_min.setFirst();
        ins_max.setFirst();

        std::vector< GUM_SCALAR > vertex(var_dSize);

        for (Size entry = 0; entry < entry_size; entry++) {
          GUM_SCALAR den = 0;
          Size       nbm = 0;

          for (Size modality = 0; modality < var_dSize; modality++) {
            vertex[modality] = tensor->get(ins);

            if (vertex[modality] < 1 && vertex[modality] > 0)
              GUM_ERROR(OperationNotAllowed,
                        "learnImpreciseDirichletModel : the BayesNet contains "
                        "probabilities and not event counts.");

            den += vertex[modality];

            if (vertex[modality] > 0) nbm++;

            ++ins;
          }

          if (nbm > 1 || !keepZeroes) den += s;
          if (den == 0)
            GUM_ERROR(InvalidArgument,
                      "learnImpreciseDirichletModel: a row of '"
                          << _src_bn_.variable(node).name()
                          << "' has no count (with s = 0 or keepZeroes): no probability")

          GUM_SCALAR min, max;

          for (Size modality = 0; modality < var_dSize; modality++) {
            min = vertex[modality];
            max = min;

            if ((vertex[modality] > 0 && nbm > 1) || !keepZeroes) { max += s; }

            min = GUM_SCALAR(min * 1.0 / den);
            max = GUM_SCALAR(max * 1.0 / den);

            lowers.push_back(min);
            uppers.push_back(max);

            ++ins_min;
            ++ins_max;
          }   // end of : for each modality
        }   // end of : for each entry
      }   // end of : for each variable

      for (const auto& [node, b]: bounds) {
        _src_bn_min_.cpt(node).fillWith(b.first);
        _src_bn_max_.cpt(node).fillWith(b.second);
      }
      _epsilonMin_ = GUM_SCALAR(s);
      _epsilonMax_ = GUM_SCALAR(s);
      _epsilonMoy_ = GUM_SCALAR(s);
      _intervalToCredal_();
    }

    /* no need for lrs : (max ... min ... max) vertices from contaminate() */
    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::_intervalToCredal_() {
      if (!_credalNet_src_cpt_.empty()) _credalNet_src_cpt_.clear();

      _credalNet_src_cpt_.resize(_src_bn_.size());
      _specifications_.clear();   // every credal set is given by intervals
      _credalSetsChanged_();

      for (auto node: _src_bn_.nodes()) {
        const Tensor< GUM_SCALAR >* const tensor_min(&_src_bn_min_.cpt(node));
        const Tensor< GUM_SCALAR >* const tensor_max(&_src_bn_max_.cpt(node));

        Size var_dSize  = _src_bn_.variable(node).domainSize();
        Size entry_size = tensor_min->domainSize() / var_dSize;

        std::vector< std::vector< std::vector< GUM_SCALAR > > > var_cpt(entry_size);

        Instantiation ins_min(tensor_min);
        Instantiation ins_max(tensor_max);

        ins_min.setFirst();
        ins_max.setFirst();

        std::vector< GUM_SCALAR > lower(var_dSize);
        std::vector< GUM_SCALAR > upper(var_dSize);

        // the tolerance is read once per node, not at each test
        const double epsilon = config().epsilonStandard();

        for (Size entry = 0; entry < entry_size; entry++) {
          for (Size modality = 0; modality < var_dSize; modality++, ++ins_min, ++ins_max) {
            lower[modality] = tensor_min->get(ins_min);
            upper[modality] = tensor_max->get(ins_max);
          }

          bool                                     all_equals = true;
          std::vector< std::vector< GUM_SCALAR > > vertices;

          for (Size modality = 0; modality < var_dSize; modality++) {
            if (std::fabs(upper[modality] - lower[modality]) < epsilon) continue;

            all_equals = false;
            std::vector< GUM_SCALAR > vertex(var_dSize);
            vertex[modality] = upper[modality];

            for (Size mod = 0; mod < var_dSize; mod++) {
              if (modality != mod) vertex[mod] = lower[mod];
            }

            GUM_SCALAR total = 0;

            auto vsize = vertex.size();

            for (Size i = 0; i < vsize; i++)
              total += vertex[i];

            if (std::fabs(total - 1.) > epsilon)
              GUM_ERROR(CPTError,
                        _src_bn_.variable(node).name()
                            << "  does not sum to one for " << entry << std::endl
                            << vertex << std::endl);

            vertices.push_back(vertex);
          }

          if (all_equals) {
            std::vector< GUM_SCALAR > vertex(var_dSize);

            for (Size modality = 0; modality < var_dSize; modality++)
              vertex[modality] = lower[modality];

            GUM_SCALAR total = 0.;

            auto vsize = vertex.size();

            for (Size i = 0; i < vsize; i++)
              total += vertex[i];

            if (std::fabs(total - 1.) > epsilon)
              GUM_ERROR(CPTError,
                        _src_bn_.variable(node).name()
                            << "  does not sum to one for " << entry << std::endl
                            << vertex << std::endl);

            vertices.push_back(vertex);
          }

          var_cpt[entry] = vertices;
        }

        _credalNet_src_cpt_.insert(node, var_cpt);
      }   // end of : for each variable (node)

      // get precise/credal/vacuous status of each variable
      _sort_varType_();
      _separatelySpecified_ = true;
    }

    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::checkCredalSets() const {
      _ensureVertices_();
      // a row left without vertices by _ensureVertices_: computed again to raise its error
      for (const auto node: _src_bn_.nodes()) {
        const auto& rows = _credalNet_src_cpt_[node];
        if (std::ranges::none_of(rows, [](const auto& row) { return row.empty(); })) continue;
        const auto&   tensorMin = _src_bn_min_.cpt(node);
        const auto&   tensorMax = _src_bn_max_.cpt(node);
        const Size    dSize     = _src_bn_.variable(node).domainSize();
        Instantiation insMin(tensorMin);
        Instantiation insMax(tensorMax);
        insMin.setFirst();
        insMax.setFirst();
        std::vector< GUM_SCALAR > lower(dSize);
        std::vector< GUM_SCALAR > upper(dSize);
        for (Idx entry = 0; entry < rows.size(); ++entry) {
          for (Size modality = 0; modality < dSize; ++modality, ++insMin, ++insMax) {
            lower[modality] = tensorMin.get(insMin);
            upper[modality] = tensorMax.get(insMax);
          }
          if (rows[entry].empty()) _verticesOfIntervals_(node, entry, lower, upper);
        }
      }
    }

    template < GUM_Numeric GUM_SCALAR >
    std::vector< std::vector< GUM_SCALAR > > CredalNet< GUM_SCALAR >::_verticesOfIntervals_(
        const NodeId&                    id,
        Idx                              entry,
        const std::vector< GUM_SCALAR >& givenLower,
        const std::vector< GUM_SCALAR >& givenUpper) const {
      const auto& name = _src_bn_.variable(id).name();
      const auto  lower
          = _boundsInUnitInterval_(id, givenLower);   // the bounds given to the constructor
      const auto upper = _boundsInUnitInterval_(id, givenUpper);
      for (Size modality = 0; modality < lower.size(); modality++)
        if (lower[modality] > upper[modality])
          GUM_ERROR(CPTError,
                    "For variable " << name << " (row " << entry << " of its CPT, value "
                                    << modality << "), the min is greater than the max : "
                                    << lower[modality] << ">" << upper[modality] << ".");

      const GUM_SCALAR epsilon  = GUM_SCALAR(config().epsilonStandard());
      const auto       sumLower = std::accumulate(lower.begin(), lower.end(), GUM_SCALAR(0));
      const auto       sumUpper = std::accumulate(upper.begin(), upper.end(), GUM_SCALAR(0));
      if (gum::isCloseToOne(sumLower, epsilon)) return {lower};   // a single distribution
      if (gum::isCloseToOne(sumUpper, epsilon)) return {upper};
      if (sumLower > 1 || sumUpper < 1)
        GUM_ERROR(InvalidArgument,
                  "the intervals of '" << name << "' (row " << entry
                                       << " of its CPT) contain no probability distribution")
      return IntervalMessage< GUM_SCALAR >(lower, upper).vertices();
    }

    template < GUM_Numeric GUM_SCALAR >
    std::vector< GUM_SCALAR >
        CredalNet< GUM_SCALAR >::_boundsInUnitInterval_(const NodeId&             id,
                                                        std::vector< GUM_SCALAR > bounds) const {
      for (auto& b: bounds) {
        if (std::isnan(b))
          GUM_ERROR(InvalidArgument,
                    "a bound of a probability of '" << _src_bn_.variable(id).name()
                                                    << "' is not a number")
        b = std::clamp(b, GUM_SCALAR(0), GUM_SCALAR(1));
      }
      return bounds;
    }

    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::_ensureVertices_() const {
      if (_verticesUpToDate_) return;

      for (const auto node: _src_bn_.nodes()) {
        const auto& tensorMin = _src_bn_min_.cpt(node);
        const auto& tensorMax = _src_bn_max_.cpt(node);
        const Size  dSize     = _src_bn_.variable(node).domainSize();
        auto&       rows      = _verticesOf_(node);   // the rows with vertices are kept

        if (std::ranges::none_of(rows, [](const auto& row) { return row.empty(); })) continue;

        // the node is the first variable of its CPT: the row entry is [entry * dSize, (entry + 1) *
        // dSize)
        Instantiation insMin(tensorMin);
        Instantiation insMax(tensorMax);
        insMin.setFirst();
        insMax.setFirst();
        std::vector< GUM_SCALAR > lower(dSize);
        std::vector< GUM_SCALAR > upper(dSize);
        for (Idx entry = 0; entry < rows.size(); ++entry) {
          for (Size modality = 0; modality < dSize; ++modality, ++insMin, ++insMax) {
            lower[modality] = tensorMin.get(insMin);
            upper[modality] = tensorMax.get(insMax);
          }
          if (!rows[entry].empty()) continue;
          try {
            rows[entry] = _verticesOfIntervals_(node, entry, lower, upper);
          } catch (const CPTError&) {   // left without vertices: raised by checkCredalSets
          } catch (const InvalidArgument&) {}
        }
      }

      // the precise/credal/vacuous status of each variable
      _original_nodeType_.clear();
      _sort_varType_();
      _separatelySpecified_ = true;
      _verticesUpToDate_    = true;
    }

    /**
     * to call after contaminate( GUM_SCALAR beta )
     * save a BN with lower probabilities and a BN with upper ones
     */
    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::saveBNsMinMax(std::string_view min_path,
                                                std::string_view max_path) {
      BIFWriter< GUM_SCALAR > writer;

      std::string   minfilename(min_path);   //"min.bif";
      std::string   maxfilename(max_path);   //"max.bif";
      std::ofstream min_file(minfilename.c_str(), std::ios::out | std::ios::trunc);
      std::ofstream max_file(maxfilename.c_str(), std::ios::out | std::ios::trunc);

      if (!min_file.good())
        GUM_ERROR(IOError, "contaminate() : could not open stream : min_file : " << minfilename);

      if (!max_file.good()) {
        min_file.close();
        GUM_ERROR(IOError, "contaminate() : could not open stream : min_file : " << maxfilename);
      }

      try {
        writer.write(min_file, _src_bn_min_);
        writer.write(max_file, _src_bn_max_);
      } catch (Exception& err) {
        GUM_SHOWERROR(err);
        min_file.close();
        max_file.close();
        throw(err);
      }

      min_file.close();
      max_file.close();
    }

    template < GUM_Numeric GUM_SCALAR >
    const NodeProperty< std::vector< std::vector< std::vector< GUM_SCALAR > > > >&
        CredalNet< GUM_SCALAR >::srcCredalSets() const {
      _ensureVertices_();
      return _credalNet_src_cpt_;
    }

    template < GUM_Numeric GUM_SCALAR >
    typename CredalNet< GUM_SCALAR >::CredalSetSpecification
        CredalNet< GUM_SCALAR >::credalSetSpecification(NodeId id, Idx entry) const {
      return _specificationOf_(id, entry).kind;
    }

    template < GUM_Numeric GUM_SCALAR >
    typename CredalNet< GUM_SCALAR >::CredalSetSpecification
        CredalNet< GUM_SCALAR >::credalSetSpecification(std::string_view name, Idx entry) const {
      return credalSetSpecification(idFromName(name), entry);
    }

    template < GUM_Numeric GUM_SCALAR >
    typename CredalNet< GUM_SCALAR >::CredalSetSpecification
        CredalNet< GUM_SCALAR >::credalSetSpecification(NodeId id, Instantiation ins) const {
      return credalSetSpecification(id, _entryOf_(id, std::move(ins)));
    }

    template < GUM_Numeric GUM_SCALAR >
    typename CredalNet< GUM_SCALAR >::CredalSetSpecification
        CredalNet< GUM_SCALAR >::credalSetSpecification(std::string_view name,
                                                        Instantiation    ins) const {
      return credalSetSpecification(idFromName(name), std::move(ins));
    }

    template < GUM_Numeric GUM_SCALAR >
    const typename CredalNet< GUM_SCALAR >::LinearConstraints&
        CredalNet< GUM_SCALAR >::linearConstraints(NodeId id, Idx entry) const {
      const auto& spec = _specificationOf_(id, entry);
      if (spec.kind != CredalSetSpecification::LinearConstraints)
        GUM_ERROR(OperationNotAllowed,
                  "the credal set of '" << _src_bn_.variable(id).name() << "' (row " << entry
                                        << " of its CPT) is not given by linear constraints")
      return spec.constraints;
    }

    template < GUM_Numeric GUM_SCALAR >
    const typename CredalNet< GUM_SCALAR >::LinearConstraints&
        CredalNet< GUM_SCALAR >::linearConstraints(std::string_view name, Idx entry) const {
      return linearConstraints(idFromName(name), entry);
    }

    template < GUM_Numeric GUM_SCALAR >
    const typename CredalNet< GUM_SCALAR >::LinearConstraints&
        CredalNet< GUM_SCALAR >::linearConstraints(NodeId id, Instantiation ins) const {
      return linearConstraints(id, _entryOf_(id, std::move(ins)));
    }

    template < GUM_Numeric GUM_SCALAR >
    const typename CredalNet< GUM_SCALAR >::LinearConstraints&
        CredalNet< GUM_SCALAR >::linearConstraints(std::string_view name, Instantiation ins) const {
      return linearConstraints(idFromName(name), std::move(ins));
    }

    template < GUM_Numeric GUM_SCALAR >
    std::vector< std::string > CredalNet< GUM_SCALAR >::linearConstraintsToString(NodeId id,
                                                                                  Idx entry) const {
      const auto& constraints = linearConstraints(id, entry);
      const auto& var         = _src_bn_.variable(id);

      // P(label), the label quoted unless it is an identifier (not a Python keyword) or an integer
      static const std::set< std::string, std::less<> > keywords = {
          "False", "None",     "True",  "and",    "as",   "assert", "async",  "await",    "break",
          "class", "continue", "def",   "del",    "elif", "else",   "except", "finally",  "for",
          "from",  "global",   "if",    "import", "in",   "is",     "lambda", "nonlocal", "not",
          "or",    "pass",     "raise", "return", "try",  "while",  "with",   "yield"};
      const auto probability = [&var](Idx i) {
        const auto label      = var.label(i);
        const auto identifier = [](std::string_view s) {
          return !s.empty() && (std::isalpha(static_cast< unsigned char >(s[0])) || s[0] == '_')
              && std::ranges::all_of(s, [](unsigned char c) {
                   return c < 128 && (std::isalnum(c) || c == '_');
                 });
        };
        const auto integer = [](std::string_view s) {
          return s == "0"
              || (!s.empty() && s[0] != '0'
                  && std::ranges::all_of(s, [](unsigned char c) { return std::isdigit(c); }));
        };
        if ((identifier(label) && !keywords.contains(label)) || integer(label))
          return "P(" + label + ")";
        std::string quoted = "\"";
        for (const char c: label) {
          if (c == '"' || c == '\\') quoted += '\\';
          quoted += c;
        }
        return "P(" + quoted + "\")";
      };
      // a null bound is written 0, never -0
      const auto number
          = [](GUM_SCALAR v) { return std::format("{}", v == 0 ? GUM_SCALAR(0) : v); };

      // the sum of the terms whose coefficients have the sign sign (written positive)
      const auto terms = [&](const std::vector< GUM_SCALAR >& row, int sign) {
        std::string res;
        for (Idx i = 0; i < row.size(); ++i) {
          const GUM_SCALAR c = sign * row[i];
          if (c <= 0) continue;
          if (!res.empty()) res += " + ";
          if (c != 1) res += number(c) + " * ";
          res += probability(i);
        }
        return res;
      };

      // row . x OP c, the negative terms moved to the right side, the constant on the side without
      // terms; a row with negative terms only is multiplied by -1 (the inequality flips)
      const auto write = [&](const std::vector< GUM_SCALAR >& row, GUM_SCALAR c, bool equality) {
        const auto left  = terms(row, 1);
        const auto right = terms(row, -1);
        const auto op    = equality ? std::string(" == ") : std::string(" <= ");
        if (left.empty() && right.empty()) return "0" + op + number(c);
        if (right.empty()) return left + op + number(c);
        if (left.empty()) return right + (equality ? " == " : " >= ") + number(-c);
        if (c == 0) return left + op + right;
        return left + op + right + (c > 0 ? " + " : " - ") + number(c > 0 ? c : -c);
      };

      // a row whose terms have all the same sign bounds an expression: two rows bounding the same
      // expression from both sides are chained
      const auto oneSign = [](const std::vector< GUM_SCALAR >& row) {
        const bool pos = std::ranges::any_of(row, [](GUM_SCALAR v) { return v > 0; });
        const bool neg = std::ranges::any_of(row, [](GUM_SCALAR v) { return v < 0; });
        return pos != neg ? (pos ? 1 : -1) : 0;
      };
      const auto&                A = constraints.A;
      const auto&                b = constraints.b;
      std::vector< bool >        done(A.size(), false);
      std::vector< std::string > res;
      for (Idx i = 0; i < A.size(); ++i) {
        if (done[i]) continue;
        done[i]           = true;
        const int signI   = oneSign(A[i]);
        bool      chained = false;
        for (Idx j = i + 1; signI != 0 && j < A.size(); ++j) {
          if (done[j] || oneSign(A[j]) != -signI) continue;
          if (!std::ranges::equal(A[i], A[j], [](GUM_SCALAR x, GUM_SCALAR y) { return x == -y; }))
            continue;
          // upper: expr <= u, lower: expr >= l, expr having positive coefficients
          const auto& up = signI > 0 ? A[i] : A[j];
          const auto  u  = signI > 0 ? b[i] : b[j];
          const auto  l  = signI > 0 ? -b[j] : -b[i];
          res.push_back(number(l) + " <= " + terms(up, 1) + " <= " + number(u));
          done[j] = chained = true;
          break;
        }
        if (!chained) res.push_back(write(A[i], b[i], false));
      }
      for (Idx i = 0; i < constraints.Aeq.size(); ++i)
        res.push_back(write(constraints.Aeq[i], constraints.beq[i], true));
      return res;
    }

    template < GUM_Numeric GUM_SCALAR >
    std::vector< std::string >
        CredalNet< GUM_SCALAR >::linearConstraintsToString(std::string_view name, Idx entry) const {
      return linearConstraintsToString(idFromName(name), entry);
    }

    template < GUM_Numeric GUM_SCALAR >
    std::vector< std::string >
        CredalNet< GUM_SCALAR >::linearConstraintsToString(NodeId id, Instantiation ins) const {
      return linearConstraintsToString(id, _entryOf_(id, std::move(ins)));
    }

    template < GUM_Numeric GUM_SCALAR >
    std::vector< std::string >
        CredalNet< GUM_SCALAR >::linearConstraintsToString(std::string_view name,
                                                           Instantiation    ins) const {
      return linearConstraintsToString(idFromName(name), std::move(ins));
    }

    template < GUM_Numeric GUM_SCALAR >
    typename CredalNet< GUM_SCALAR >::NodeType
        CredalNet< GUM_SCALAR >::nodeType(const NodeId& id) const {
      _ensureVertices_();
      return _original_nodeType_[id];
    }

    template < GUM_Numeric GUM_SCALAR >
    typename CredalNet< GUM_SCALAR >::NodeType
        CredalNet< GUM_SCALAR >::nodeType(std::string_view name) const {
      return nodeType(_src_bn_.idFromName(name));
    }

    template < GUM_Numeric GUM_SCALAR >
    bool CredalNet< GUM_SCALAR >::isSeparatelySpecified() const {
      _ensureVertices_();
      return _separatelySpecified_;
    }

    template < GUM_Numeric GUM_SCALAR >
    bool CredalNet< GUM_SCALAR >::hasComputedBinaryCPTMinMax() const {
      return _hasComputedBinaryCPTMinMax_;
    }

    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::computeBinaryCPTMinMax() {
      _computeBinaryCPTMinMax_();
    }

    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::_computeBinaryCPTMinMax_() {
      // vectors indexed by the ids of the nodes: empty bounds if these ids are not contiguous
      // (srcBN built by erasing nodes) or if a variable is not binary
      _binCptMin_.clear();
      _binCptMax_.clear();
      _hasComputedBinaryCPTMinMax_ = true;
      if (_src_bn_.nodes().bound() != _src_bn_.size()) return;
      for (const auto node: _src_bn_.nodes())
        if (_src_bn_.variable(node).domainSize() != 2) return;
      _binCptMin_.resize(_src_bn_.size());
      _binCptMax_.resize(_src_bn_.size());

      for (auto node: _src_bn_.nodes()) {
        auto                      pConf = srcCredalSets()[node].size();
        std::vector< GUM_SCALAR > min(pConf);
        std::vector< GUM_SCALAR > max(pConf);

        for (Size pconf = 0; pconf < pConf; pconf++) {
          GUM_SCALAR v1, v2;
          v1 = srcCredalSets()[node][pconf][0][1];

          if (srcCredalSets()[node][pconf].size() > 1) v2 = srcCredalSets()[node][pconf][1][1];
          else v2 = v1;

          GUM_SCALAR delta = v1 - v2;
          min[pconf]       = (delta >= 0) ? v2 : v1;
          max[pconf]       = (delta >= 0) ? v1 : v2;
        }

        _binCptMin_[node] = min;
        _binCptMax_[node] = max;
      }
    }

    template < GUM_Numeric GUM_SCALAR >
    const GUM_SCALAR& CredalNet< GUM_SCALAR >::perturbationMin() const {
      return _epsilonMin_;
    }

    template < GUM_Numeric GUM_SCALAR >
    const GUM_SCALAR& CredalNet< GUM_SCALAR >::perturbationMax() const {
      return _epsilonMax_;
    }

    template < GUM_Numeric GUM_SCALAR >
    const GUM_SCALAR& CredalNet< GUM_SCALAR >::perturbationMean() const {
      return _epsilonMoy_;
    }

    template < GUM_Numeric GUM_SCALAR >
    std::string CredalNet< GUM_SCALAR >::toString() const {
      _ensureVertices_();
      const BayesNet< GUM_SCALAR >* bn_ptr  = &_src_bn_;
      const auto*                   cpt_ptr = &_credalNet_src_cpt_;

      Size vertices  = 0;
      Size maxPerRow = 0;
      for (const auto& [node, rows]: *cpt_ptr)
        for (const auto& row: rows) {
          vertices += row.size();
          maxPerRow = std::max(maxPerRow, Size(row.size()));
        }

      return std::format("CredalNet{{nodes: {}, arcs: {}, {}, vertices: {} (max {} per row)}}",
                         bn_ptr->size(),
                         bn_ptr->sizeArcs(),
                         GraphicalModel::domainSizeToString(bn_ptr->log10DomainSize()),
                         vertices,
                         maxPerRow);
    }

    template < GUM_Numeric GUM_SCALAR >
    std::string CredalNet< GUM_SCALAR >::verticesToString() const {
      _ensureVertices_();
      std::stringstream             output;
      const BayesNet< GUM_SCALAR >* bn_ptr  = &_src_bn_;
      const auto*                   cpt_ptr = &_credalNet_src_cpt_;

      for (auto node: bn_ptr->nodes()) {
        const Tensor< GUM_SCALAR >* tensor(&bn_ptr->cpt(node));
        auto pconfs = tensor->domainSize() / bn_ptr->variable(node).domainSize();

        output << "\n" << bn_ptr->variable(node) << "\n";

        Instantiation ins(tensor);
        ins.forgetMaster();
        ins.erase(bn_ptr->variable(node));
        ins.setFirst();

        for (Size pconf = 0; pconf < pconfs; pconf++) {
          output << ins << " : ";
          if ((*cpt_ptr)[node][pconf].empty())
            output << "no vertex (its intervals contain no probability distribution)\n";
          else output << (*cpt_ptr)[node][pconf] << "\n";

          if (pconf < pconfs - 1) ++ins;
        }
      }

      output << "\n";

      return output.str();
    }

    template < GUM_Numeric GUM_SCALAR >
    std::string CredalNet< GUM_SCALAR >::toDot() const {
      return toDot(dot::DotOptions());
    }

    template < GUM_Numeric GUM_SCALAR >
    std::string CredalNet< GUM_SCALAR >::toDot(const dot::DotOptions& options) const {
      const auto&    bn    = _src_bn_;
      const auto     style = dot::DotStyle::readCredalNet();
      dot::DotWriter writer(true);
      dot::writePreamble(writer, style, options);

      for (const auto node: bn.nodes()) {
        const auto& name       = bn.variable(node).name();
        auto        attributes = dot::nodeAttributes(style,
                                                     options.node(node),
                                                     "",
                                                     "(" + std::to_string(node) + ") " + name);
        dot::addDefaultAttribute(attributes, "peripheries", "1");
        dot::addDefaultAttribute(attributes, "sides", "7");
        dot::addDefaultAttribute(attributes, "shape", "polygon");
        writer.node(name, attributes);
      }

      for (const auto& arc: bn.arcs()) {
        auto attributes = dot::arcAttributes(options.arc(arc.tail(), arc.head()));
        dot::addDefaultAttribute(attributes,
                                 "tooltip",
                                 std::to_string(arc.tail()) + "&nbsp;&rarr;&nbsp;"
                                     + std::to_string(arc.head()));
        dot::addDefaultAttribute(attributes, "fontsize", "10");
        writer.edge(bn.variable(arc.tail()).name(), bn.variable(arc.head()).name(), attributes);
      }

      return writer.str();
    }

    template < GUM_Numeric GUM_SCALAR >
    const BayesNet< GUM_SCALAR >& CredalNet< GUM_SCALAR >::srcBN() const {
      return _src_bn_;
    }

    template < GUM_Numeric GUM_SCALAR >
    const BayesNet< GUM_SCALAR >& CredalNet< GUM_SCALAR >::minBN() const {
      return _src_bn_min_;
    }

    template < GUM_Numeric GUM_SCALAR >
    const BayesNet< GUM_SCALAR >& CredalNet< GUM_SCALAR >::maxBN() const {
      return _src_bn_max_;
    }

    template < GUM_Numeric GUM_SCALAR >
    const BayesNet< GUM_SCALAR >& CredalNet< GUM_SCALAR >::src_bn() const {
      return srcBN();
    }

    template < GUM_Numeric GUM_SCALAR >
    const BayesNet< GUM_SCALAR >& CredalNet< GUM_SCALAR >::current_bn() const {
      return srcBN();
    }

    template < GUM_Numeric GUM_SCALAR >
    const NodeProperty< std::vector< std::vector< std::vector< GUM_SCALAR > > > >&
        CredalNet< GUM_SCALAR >::credalNet_currentCpt() const {
      return srcCredalSets();
    }

    template < GUM_Numeric GUM_SCALAR >
    const NodeProperty< std::vector< std::vector< std::vector< GUM_SCALAR > > > >&
        CredalNet< GUM_SCALAR >::credalNet_srcCpt() const {
      return srcCredalSets();
    }

    template < GUM_Numeric GUM_SCALAR >
    const std::vector< std::vector< GUM_SCALAR > >&
        CredalNet< GUM_SCALAR >::get_binaryCPT_min() const {
      return _binCptMin_;
    }

    template < GUM_Numeric GUM_SCALAR >
    const std::vector< std::vector< GUM_SCALAR > >&
        CredalNet< GUM_SCALAR >::get_binaryCPT_max() const {
      return _binCptMax_;
    }

    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::setCPTs(
        const NodeId&                                                  id,
        const std::vector< std::vector< std::vector< GUM_SCALAR > > >& cpt) {
      setAllVertices(id, cpt);
    }

    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::setCPT(const NodeId&                                   id,
                                         const Size&                                     entry,
                                         const std::vector< std::vector< GUM_SCALAR > >& cpt) {
      setVertices(id, entry, cpt);
    }

    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::setCPT(const NodeId&                                   id,
                                         Instantiation                                   ins,
                                         const std::vector< std::vector< GUM_SCALAR > >& cpt) {
      setVertices(id, ins, cpt);
    }

    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::fillConstraints(const NodeId&                    id,
                                                  const std::vector< GUM_SCALAR >& lower,
                                                  const std::vector< GUM_SCALAR >& upper) {
      setAllIntervals(id, lower, upper);
    }

    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::fillConstraints(std::string_view                 name,
                                                  const std::vector< GUM_SCALAR >& lower,
                                                  const std::vector< GUM_SCALAR >& upper) {
      setAllIntervals(name, lower, upper);
    }

    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::fillConstraint(const NodeId&                    id,
                                                 const Idx&                       entry,
                                                 const std::vector< GUM_SCALAR >& lower,
                                                 const std::vector< GUM_SCALAR >& upper) {
      setInterval(id, entry, lower, upper);
    }

    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::fillConstraint(const NodeId&                    id,
                                                 Instantiation                    ins,
                                                 const std::vector< GUM_SCALAR >& lower,
                                                 const std::vector< GUM_SCALAR >& upper) {
      setInterval(id, ins, lower, upper);
    }

    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::fillConstraint(std::string_view                 name,
                                                 const Idx&                       entry,
                                                 const std::vector< GUM_SCALAR >& lower,
                                                 const std::vector< GUM_SCALAR >& upper) {
      setInterval(name, entry, lower, upper);
    }

    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::fillConstraint(std::string_view                 name,
                                                 Instantiation                    ins,
                                                 const std::vector< GUM_SCALAR >& lower,
                                                 const std::vector< GUM_SCALAR >& upper) {
      setInterval(name, ins, lower, upper);
    }

    template < GUM_Numeric GUM_SCALAR >
    Instantiation CredalNet< GUM_SCALAR >::instantiation(const NodeId& id) {
      return cptInstantiation(id);
    }

    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::bnToCredal(GUM_SCALAR beta, bool oneNet, bool keepZeroes) {
      contaminate(beta, oneNet, keepZeroes);
    }

    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::bnToCredal(GUM_SCALAR beta, bool oneNet) {
      contaminate(beta, oneNet);
    }

    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::intervalToCredal() {
      checkCredalSets();
    }

    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::idmLearning(const Idx s, const bool keepZeroes) {
      learnImpreciseDirichletModel(s, keepZeroes);
    }

    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::approximatedBinarization() {}

    template < GUM_Numeric GUM_SCALAR >
    typename CredalNet< GUM_SCALAR >::NodeType
        CredalNet< GUM_SCALAR >::currentNodeType(const NodeId& id) const {
      return nodeType(id);
    }

    template < GUM_Numeric GUM_SCALAR >
    const GUM_SCALAR& CredalNet< GUM_SCALAR >::epsilonMin() const {
      return perturbationMin();
    }

    template < GUM_Numeric GUM_SCALAR >
    const GUM_SCALAR& CredalNet< GUM_SCALAR >::epsilonMax() const {
      return perturbationMax();
    }

    template < GUM_Numeric GUM_SCALAR >
    const GUM_SCALAR& CredalNet< GUM_SCALAR >::epsilonMean() const {
      return perturbationMean();
    }

    template < GUM_Numeric GUM_SCALAR >
    Size CredalNet< GUM_SCALAR >::size() const {
      return _src_bn_.size();
    }

    template < GUM_Numeric GUM_SCALAR >
    const NodeGraphPart& CredalNet< GUM_SCALAR >::nodes() const {
      return _src_bn_.nodes();
    }

    template < GUM_Numeric GUM_SCALAR >
    Set< std::string > CredalNet< GUM_SCALAR >::names() const {
      Set< std::string > res;
      for (const auto node: _src_bn_.nodes())
        res.insert(_src_bn_.variable(node).name());
      return res;
    }

    template < GUM_Numeric GUM_SCALAR >
    const DiscreteVariable& CredalNet< GUM_SCALAR >::variable(NodeId id) const {
      return _src_bn_.variable(id);
    }

    template < GUM_Numeric GUM_SCALAR >
    const DiscreteVariable& CredalNet< GUM_SCALAR >::variable(std::string_view name) const {
      return _src_bn_.variableFromName(name);
    }

    template < GUM_Numeric GUM_SCALAR >
    NodeId CredalNet< GUM_SCALAR >::idFromName(std::string_view name) const {
      return _src_bn_.idFromName(name);
    }

    template < GUM_Numeric GUM_SCALAR >
    bool CredalNet< GUM_SCALAR >::exists(NodeId id) const {
      return _src_bn_.exists(id);
    }

    template < GUM_Numeric GUM_SCALAR >
    bool CredalNet< GUM_SCALAR >::exists(std::string_view name) const {
      return _src_bn_.exists(name);
    }

    /////////// protected stuff //////////

    /////////// private stuff ////////////

    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::_credalSetsChanged_() {
      _verticesUpToDate_           = false;
      _hasComputedBinaryCPTMinMax_ = false;
    }

    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::_initParams_() {
      _epsilonMin_ = 0;
      _epsilonMax_ = 0;
      _epsilonMoy_ = 0;

      _epsRedund_ = GUM_SCALAR(config().epsilonStandard());

      _separatelySpecified_        = false;
      _verticesUpToDate_           = false;
      _hasComputedBinaryCPTMinMax_ = false;
    }

    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::_initCNNets_(std::string_view src_min_num,
                                               std::string_view src_max_den) {
      // copied, not read in place: the copy turns the aggregators into writable CPTs
      BayesNet< GUM_SCALAR > bnMin;
      _readBN_(bnMin, src_min_num);
      _src_bn_     = bnMin;
      _src_bn_min_ = bnMin;
      if (src_max_den.empty()) _src_bn_max_ = bnMin;
      else {
        BayesNet< GUM_SCALAR > bnMax;
        _readBN_(bnMax, src_max_den);
        _setMaxBN_(bnMax);
      }
    }

    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::_readBN_(BayesNet< GUM_SCALAR >& bn, std::string_view filename) {
      const auto        dot = filename.rfind('.');
      const std::string ext
          = dot == std::string_view::npos ? "" : toLower(filename.substr(dot + 1));

      // as gum.loadBN: a file with errors is refused (not its network repaired by the parser)
      std::stringstream errors;
      if (ext == "bif") {
        BIFReader< GUM_SCALAR > reader(&bn, filename);
        if (reader.proceed() == 0) return;
        reader.showElegantErrors(errors);
        reader.showErrorCounts(errors);
      } else if (ext == "jgum" || ext == "bgum") {
        GumBNReader< GUM_SCALAR > reader(&bn, filename, ext == "bgum");
        if (reader.proceed() == 0) return;
        reader.elegantErrors(errors);
      } else {
        GUM_ERROR(InvalidArgument,
                  "CredalNet reads only bif, jgum or bgum files, not '" << filename << "'")
      }
      GUM_ERROR(FatalError, errors.str())
    }

    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::_initCNNets_(const BayesNet< GUM_SCALAR >& src_min_num,
                                               const BayesNet< GUM_SCALAR >& src_max_den) {
      _src_bn_     = src_min_num;
      _src_bn_min_ = src_min_num;

      if (src_max_den.size() > 0) _setMaxBN_(src_max_den);
      else _src_bn_max_ = src_min_num;
    }

    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::_setMaxBN_(const BayesNet< GUM_SCALAR >& bn) {
      const auto checkVariables = [](const auto& from, const auto& to) {
        for (const auto node: from.nodes()) {
          const auto& name = from.variable(node).name();
          if (!to.exists(name))
            GUM_ERROR(InvalidArgument,
                      "CredalNet: the variable '" << name << "' is in only one of the two networks")
        }
      };
      checkVariables(_src_bn_min_, bn);
      checkVariables(bn, _src_bn_min_);

      const auto names = [](const Tensor< GUM_SCALAR >& cpt) {
        Set< std::string > names;
        for (const auto* var: cpt.variablesSequence())
          names.insert(var->name());
        return names;
      };

      _src_bn_max_ = _src_bn_min_;   // the same nodes, and the same order in the CPTs
      for (const auto node: _src_bn_min_.nodes()) {
        const auto& var   = _src_bn_min_.variable(node);
        const auto  other = bn.idFromName(var.name());
        if (var.toString() != bn.variable(other).toString())
          GUM_ERROR(InvalidArgument,
                    "CredalNet: the variable '"
                        << var.name() << "' is not the same in the two networks: " << var << " and "
                        << bn.variable(other))
        if (names(_src_bn_min_.cpt(node)) != names(bn.cpt(other)))
          GUM_ERROR(InvalidArgument,
                    "CredalNet: the parents of '" << var.name()
                                                  << "' are not the same in the two networks")
      }
      for (const auto node: _src_bn_min_.nodes())
        _src_bn_max_.cpt(node).fillWith(bn.cpt(bn.idFromName(_src_bn_min_.variable(node).name())));
    }

    template < GUM_Numeric GUM_SCALAR >
    void CredalNet< GUM_SCALAR >::_sort_varType_() const {
      const BayesNet< GUM_SCALAR >* bn_ptr       = &_src_bn_;
      const auto*                   cpt_ptr      = &_credalNet_src_cpt_;
      NodeProperty< NodeType >*     nodeType_ptr = &_original_nodeType_;

      for (auto node: bn_ptr->nodes()) {
        if (nodeType_ptr->exists(node)) continue;

        bool precise = true, vacuous = true;

        for (auto entry = (*cpt_ptr)[node].cbegin(), theEnd2 = (*cpt_ptr)[node].cend();
             entry != theEnd2;
             ++entry) {
          if (entry->empty()) {   // no vertex (checkCredalSets raises): not precise nor vacuous
            nodeType_ptr->insert(node, NodeType::Credal);
            vacuous = precise = false;
            break;
          }
          auto vertices  = entry->size();
          auto var_dSize = (*entry)[0].size();

          if (precise && vertices > 1) precise = false;

          if (vacuous && vertices == var_dSize) {
            std::vector< bool > elem(var_dSize, false);

            for (auto vertex = entry->cbegin(), vEnd = entry->cend(); vertex != vEnd; ++vertex) {
              for (auto probability = vertex->cbegin(), pEnd = vertex->cend(); probability != pEnd;
                   ++probability) {
                if (*probability == 1) {
                  elem[probability - vertex->begin()] = true;
                  break;
                }
              }   // end of : for each modality
            }   // end of : for each vertex

            for (auto probability = elem.cbegin(); probability != elem.cend(); ++probability)
              if (*probability == false) vacuous = false;
          }   // end of : if vertices == dSize
          else
            vacuous = false;

          if (vacuous == false && precise == false) {
            nodeType_ptr->insert(node, NodeType::Credal);
            break;
          }
        }   // end of : for each parents entry

        if (vacuous) nodeType_ptr->insert(node, NodeType::Vacuous);
        else if (precise) nodeType_ptr->insert(node, NodeType::Precise);
      }   // end of : for each variable
    }
  }   // namespace credal
}   // namespace gum
