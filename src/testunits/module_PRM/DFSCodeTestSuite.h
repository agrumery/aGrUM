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


#include <iostream>

#include <agrum/PRM/gspan/DFSCode.h>

#include "utils.h"

#include <testunits/gumtest/AgrumTestSuite.h>

/*
 * Test of gum::prm::gspan::DFSCode and gum::prm::gspan::EdgeCode.
 *
 * @author Lionel TORTI
 */

namespace gum_tests {

  struct DFSCodeTestSuite {
    protected:
    gum::prm::gspan::DFSCode* alpha;
    gum::prm::gspan::DFSCode* beta;
    gum::prm::gspan::DFSCode* gamma;

    int X;
    int Y;
    int Z;

    int a;
    int b;
    int c;
    int d;

    void _build_alpha_() {
      alpha = new gum::prm::gspan::DFSCode();
      alpha->codes.push_back(new gum::prm::gspan::EdgeCode(0, 1, X, a, Y));
      alpha->codes.push_back(new gum::prm::gspan::EdgeCode(1, 2, Y, b, X));
      alpha->codes.push_back(new gum::prm::gspan::EdgeCode(2, 0, X, a, X));
      alpha->codes.push_back(new gum::prm::gspan::EdgeCode(2, 3, X, c, Z));
      alpha->codes.push_back(new gum::prm::gspan::EdgeCode(3, 1, Z, b, Y));
      alpha->codes.push_back(new gum::prm::gspan::EdgeCode(1, 4, Y, d, Z));
    }

    void _build_beta_() {
      beta = new gum::prm::gspan::DFSCode();
      beta->codes.push_back(new gum::prm::gspan::EdgeCode(0, 1, Y, a, X));
      beta->codes.push_back(new gum::prm::gspan::EdgeCode(1, 2, X, a, X));
      beta->codes.push_back(new gum::prm::gspan::EdgeCode(2, 0, X, b, Y));
      beta->codes.push_back(new gum::prm::gspan::EdgeCode(2, 3, X, c, Z));
      beta->codes.push_back(new gum::prm::gspan::EdgeCode(3, 0, Z, b, Y));
      beta->codes.push_back(new gum::prm::gspan::EdgeCode(0, 4, Y, d, Z));
    }

    void _build_gamma_() {
      gamma = new gum::prm::gspan::DFSCode();
      gamma->codes.push_back(new gum::prm::gspan::EdgeCode(0, 1, X, a, X));
      gamma->codes.push_back(new gum::prm::gspan::EdgeCode(1, 2, X, a, Y));
      gamma->codes.push_back(new gum::prm::gspan::EdgeCode(2, 0, Y, b, X));
      gamma->codes.push_back(new gum::prm::gspan::EdgeCode(2, 3, Y, b, Z));
      gamma->codes.push_back(new gum::prm::gspan::EdgeCode(3, 0, Z, c, X));
      gamma->codes.push_back(new gum::prm::gspan::EdgeCode(2, 4, Y, d, Z));
    }

    public:
    DFSCodeTestSuite() {
      X = 0;

      Y = 1;

      Z = 2;

      a = 0;

      b = 1;

      c = 2;

      d = 3;

      _build_alpha_();

      _build_beta_();

      _build_gamma_();
    }

    ~DFSCodeTestSuite() {
      delete alpha;

      delete beta;

      delete gamma;
    }
  };

  GUM_TEST(LesserThan) {
    CHECK_LT(*gamma, *alpha);
    CHECK_LT(*gamma, *beta);
    CHECK_LT(*alpha, *beta);
    CHECK(!((*alpha) < (*alpha)));
    CHECK(!((*beta) < (*beta)));
    CHECK(!((*gamma) < (*gamma)));
    CHECK(!((*alpha) < (*gamma)));
    CHECK(!((*beta) < (*gamma)));
    CHECK(!((*beta) < (*alpha)));
  }

  GUM_TEST(LesserOrEqualThan) {
    CHECK_LE(*gamma, *alpha);
    CHECK_LE(*gamma, *beta);
    CHECK_LE(*alpha, *beta);
    CHECK_LE(*alpha, *alpha);
    CHECK_LE(*beta, *beta);
    CHECK_LE(*gamma, *gamma);
    CHECK(!((*alpha) <= (*gamma)));
    CHECK(!((*beta) <= (*gamma)));
    CHECK(!((*beta) <= (*alpha)));
  }

  GUM_TEST(Equality) {
    // alpha and beta have the same size but different edge codes
    CHECK(!((*alpha) == (*beta)));
    CHECK((*alpha) != (*beta));
    CHECK(!((*alpha) == (*gamma)));

    gum::prm::gspan::DFSCode copy(*alpha);
    CHECK((*alpha) == copy);
    CHECK(!((*alpha) != copy));

    copy.codes.push_back(new gum::prm::gspan::EdgeCode(4, 5, Z, a, X));
    CHECK((*alpha) != copy);
  }

  GUM_TEST(Assignment) {
    gum::prm::gspan::DFSCode code(*beta);
    code = *alpha;
    CHECK_EQ(code.codes.size(), alpha->codes.size());
    CHECK(code == (*alpha));

    const auto& same = code;
    code             = same;
    CHECK(code == (*alpha));
  }

  GUM_TEST(AlphaNeighbors) {
    for (gum::prm::gspan::DFSCode::iterator iter = alpha->codes.begin() + 1;
         iter != alpha->codes.end();
         ++iter) {
      CHECK(gum::prm::gspan::DFSCode::validNeighbors(*(iter - 1), *iter));
    }
  }

  GUM_TEST(BetaNeighbors) {
    for (gum::prm::gspan::DFSCode::iterator iter = beta->codes.begin() + 1;
         iter != beta->codes.end();
         ++iter) {
      CHECK(gum::prm::gspan::DFSCode::validNeighbors(*(iter - 1), *iter));
    }
  }

  GUM_TEST(GammaNeighbors) {
    for (gum::prm::gspan::DFSCode::iterator iter = gamma->codes.begin() + 1;
         iter != gamma->codes.end();
         ++iter) {
      CHECK(gum::prm::gspan::DFSCode::validNeighbors(*(iter - 1), *iter));
    }
  }

  GUM_TEST(AlphaPrint) {
    CHECK_NOTHROW({
      std::stringstream ss;
      ss << std::endl << (*alpha) << std::endl;
    });
  }

  GUM_TEST(BetaPrint) {
    CHECK_NOTHROW({
      std::stringstream ss;
      ss << std::endl << (*beta) << std::endl;
    });
  }

  GUM_TEST(GammaPrint) {
    CHECK_NOTHROW({
      std::stringstream ss;
      ss << std::endl << (*gamma) << std::endl;
    });
  }
}   // namespace gum_tests
