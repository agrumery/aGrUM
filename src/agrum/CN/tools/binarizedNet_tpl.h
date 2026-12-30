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
 * @brief Implementation of the binarization of a credal network (see BinarizedNet).
 *
 * @author Matthieu HOURBRACQ and Pierre-Henri WUILLEMIN(_at_LIP6)
 */
#pragma once

#include <format>

#include <agrum/CN/tools/binarizedNet.h>

#include <agrum/base/core/math/math_utils.h>

namespace gum {
  namespace credal {

    template < GUM_Numeric GUM_SCALAR >
    BinarizedNet< GUM_SCALAR >::BinarizedNet(const CredalNet< GUM_SCALAR >& credalNet,
                                             bool                           withIndicators) {
      credalNet.checkCredalSets();

      const BayesNet< GUM_SCALAR >* const current_bn            = &credalNet.srcBN();
      const auto* const                   credalNet_current_cpt = &credalNet.srcCredalSets();
      auto* const                         bin_bn                = &_bn_;
      auto* const                         credalNet_bin_cpt     = &_credalSets_;

      bin_bn->beginTopologyTransformation();

      for (auto node: current_bn->nodes()) {
        auto var_dSize = current_bn->variable(node).domainSize();

        if (var_dSize != 2) {
          unsigned long b;
          unsigned long c;
          superiorPow(static_cast< unsigned long >(var_dSize), b, c);
          Size nb_bits{b};

          std::string           bit_name;
          std::vector< NodeId > bits(nb_bits);

          for (Size bit = 0; bit < nb_bits; bit++) {
            bit_name = current_bn->variable(node).name() + "-b";
            bit_name += std::to_string(bit);

            RangeVariable var_bit(bit_name, "node " + bit_name, 2);
            NodeId        iD = bin_bn->add(var_bit);

            bits[bit] = iD;
          }   // end of : for each bit

          _var_bits_.insert(node, bits);
        }   // end of : if variable is not binary
        else {
          const std::string bit_name = current_bn->variable(node).name();
          RangeVariable     var_bit(bit_name, "node " + bit_name, 2);
          const NodeId      iD = bin_bn->add(var_bit);

          _var_bits_.insert(node, std::vector< NodeId >(1, iD));
        }
      }   // end of : for each original variable

      for (auto node: current_bn->nodes()) {
        if (NodeSet parents = current_bn->parents(node); !parents.empty()) {
          for (auto par: current_bn->parents(node)) {
            for (Size parent_bit = 0, spbits = static_cast< Size >(_var_bits_[par].size());
                 parent_bit < spbits;
                 parent_bit++)
              for (Size var_bit = 0, mbits = static_cast< Size >(_var_bits_[node].size());
                   var_bit < mbits;
                   var_bit++)
                bin_bn->addArc(_var_bits_[par][parent_bit], _var_bits_[node][var_bit]);
          }
        }

        // arcs with one's bits
        const auto bitsize = _var_bits_[node].size();

        for (Size bit_c = 1; bit_c < bitsize; bit_c++)
          for (Size bit_p = 0; bit_p < bit_c; bit_p++)
            bin_bn->addArc(_var_bits_[node][bit_p], _var_bits_[node][bit_c]);
      }   // end of : for each original variable

      bin_bn->endTopologyTransformation();

      // binarization of cpts

      for (const auto var: current_bn->nodes()) {
        const auto bitsize = _var_bits_[var].size();

        for (Size i = 0; i < bitsize; i++) {
          Tensor< GUM_SCALAR > const* tensor(&bin_bn->cpt(_var_bits_[var][i]));
          Instantiation               ins(tensor);
          ins.setFirst();

          auto entry_size = tensor->domainSize() / 2;
          std::vector< std::vector< std::vector< GUM_SCALAR > > > var_cpt(entry_size);

          // the original parents (in the order of the original cpt) and their bits: a binary
          // configuration of the parents' bits is decoded into the original configuration
          const auto& old_vars = current_bn->cpt(var).variablesSequence();

          for (Size conf = 0; conf < entry_size; conf++) {
            Size old_conf = 0;
            Size stride   = 1;
            bool possible = true;

            for (Idx k = 1; k < old_vars.size(); ++k) {
              const NodeId par     = current_bn->nodeId(*old_vars[k]);
              const auto&  pbits   = _var_bits_[par];
              Idx          old_val = 0;

              for (Size b = 0; b < pbits.size(); ++b)
                old_val += ins.val(bin_bn->variable(pbits[b])) * (Size(1) << b);

              // values beyond the domain size of a parent are never reached
              if (old_val >= old_vars[k]->domainSize()) {
                possible = false;
                break;
              }

              old_conf += old_val * stride;
              stride *= old_vars[k]->domainSize();
            }

            if (!possible) old_conf = 0;

            std::vector< std::vector< GUM_SCALAR > > pvar_cpt;
            auto verticessize = (*credalNet_current_cpt)[var][old_conf].size();

            for (Size old_distri = 0; old_distri < verticessize; old_distri++) {
              const std::vector< GUM_SCALAR >& vertex
                  = (*credalNet_current_cpt)[var][old_conf][old_distri];
              auto vertexsize = vertex.size();

              std::vector< Idx > incc(vertexsize, 0);

              for (Size preced = 0; preced < i; preced++) {
                auto bit_pos = ins.pos(bin_bn->variable(_var_bits_[var][preced]));
                auto val     = ins.val(bit_pos);

                Size pas = Size(int2Pow(preced));
                Size elem;

                if (val == 0) elem = 0;
                else elem = pas;

                while (elem < vertexsize) {
                  incc[elem]++;
                  elem++;

                  if (elem % pas == 0) elem += pas;
                }
              }

              Size pas = Size(int2Pow(i));

              std::vector< GUM_SCALAR > distri(2, 0);
              int                       pos = 1;

              for (Size elem = 0; elem < vertexsize; elem++) {
                if (elem % pas == 0) pos = -pos;

                if (incc[elem] == i)
                  (pos < 0) ? (distri[0] += vertex[elem]) : (distri[1] += vertex[elem]);
              }

              if (i > 0) {
                GUM_SCALAR den = distri[0] + distri[1];

                // the lower bits are impossible with this vertex: it says nothing on this bit
                if (den == 0) continue;

                distri[0] /= den;
                distri[1] /= den;
              }

              pvar_cpt.push_back(distri);
            }   // end of old distris

            // lower bits impossible with every vertex: a row never reached, without information
            if (pvar_cpt.empty()) pvar_cpt.push_back({GUM_SCALAR(0.5), GUM_SCALAR(0.5)});

            // get min/max approx, 2 vertices
            std::vector< std::vector< GUM_SCALAR > > vertices(2, std::vector< GUM_SCALAR >(2, 1));
            vertices[1][1] = 0;

            const auto new_verticessize = pvar_cpt.size();

            for (Size v = 0; v < new_verticessize; v++) {
              if (pvar_cpt[v][1] < vertices[0][1]) vertices[0][1] = pvar_cpt[v][1];

              if (pvar_cpt[v][1] > vertices[1][1]) vertices[1][1] = pvar_cpt[v][1];
            }

            vertices[0][0] = 1 - vertices[0][1];
            vertices[1][0] = 1 - vertices[1][1];

            pvar_cpt = vertices;

            var_cpt[conf] = pvar_cpt;

            ++ins;
            ++ins;
          }   // end of new parent conf

          credalNet_bin_cpt->insert(_var_bits_[var][i], var_cpt);
        }   // end of bit i
      }   // end of old variable

      if (!withIndicators) return;

      bin_bn->beginTopologyTransformation();

      /* indicatrices variables */
      for (const auto i: current_bn->nodes()) {
        auto bitsize = _var_bits_[i].size();

        // binary variable
        if (bitsize == 1) continue;

        auto old_card = current_bn->variable(i).domainSize();

        for (Size mod = 0; mod < old_card; mod++) {
          auto ss_str = std::format("{}-v{}", current_bn->variable(i).name(), mod);

          RangeVariable var(ss_str, "node " + ss_str, 2);
          const NodeId  indic = bin_bn->add(var);
          if (mod == 0) _var_indicators_.insert(i, std::vector< NodeId >());
          _var_indicators_[i].push_back(indic);

          // arcs from one's bits
          for (Size bit = 0; bit < bitsize; bit++)
            bin_bn->addArc(_var_bits_[i][bit], indic);

          // cpt
          Size num = Size(int2Pow(long(bitsize)));

          std::vector< std::vector< std::vector< GUM_SCALAR > > > icpt(num);

          for (Size entry = 0; entry < num; entry++) {
            std::vector< std::vector< GUM_SCALAR > > vertices(1, std::vector< GUM_SCALAR >(2, 0));

            if (mod == entry) vertices[0][1] = 1;
            else vertices[0][0] = 1;

            icpt[entry] = vertices;
          }

          credalNet_bin_cpt->insert(indic, icpt);

          _isIndicator_.insert(indic);
        }   // end of each modality, i.e. as many indicatrice
      }

      bin_bn->endTopologyTransformation();
    }

    template < GUM_Numeric GUM_SCALAR >
    const BayesNet< GUM_SCALAR >& BinarizedNet< GUM_SCALAR >::bn() const {
      return _bn_;
    }

    template < GUM_Numeric GUM_SCALAR >
    CredalNet< GUM_SCALAR > BinarizedNet< GUM_SCALAR >::toCredalNet() const {
      CredalNet< GUM_SCALAR > res(_bn_, _bn_);
      for (const auto& [node, rows]: _credalSets_)
        res.setAllVertices(node, rows);
      return res;
    }

    template < GUM_Numeric GUM_SCALAR >
    const typename BinarizedNet< GUM_SCALAR >::CredalSets&
        BinarizedNet< GUM_SCALAR >::credalSets() const {
      return _credalSets_;
    }

    template < GUM_Numeric GUM_SCALAR >
    const std::vector< NodeId >& BinarizedNet< GUM_SCALAR >::bits(NodeId id) const {
      if (const auto p = _var_bits_.tryGet(id)) return *p;
      GUM_ERROR(NotFound, id << " is not a node of the credal network")
    }

    template < GUM_Numeric GUM_SCALAR >
    const std::vector< NodeId >& BinarizedNet< GUM_SCALAR >::indicators(NodeId id) const {
      static const std::vector< NodeId > none;
      if (!_var_bits_.exists(id)) GUM_ERROR(NotFound, id << " is not a node of the credal network")
      if (const auto p = _var_indicators_.tryGet(id)) return *p;
      return none;
    }

    template < GUM_Numeric GUM_SCALAR >
    bool BinarizedNet< GUM_SCALAR >::isIndicator(NodeId node) const {
      return _isIndicator_.contains(node);
    }
  }   // namespace credal
}   // namespace gum
