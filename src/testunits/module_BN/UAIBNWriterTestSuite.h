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


#include <format>
#include <iostream>
#include <sstream>
#include <string>

#include <agrum/base/variables/rangeVariable.h>
#include <agrum/BN/BayesNet.h>
#include <agrum/BN/io/UAI/UAIBNReader.h>
#include <agrum/BN/io/UAI/UAIBNWriter.h>

#include <sys/stat.h>
#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

// The graph used for the tests:
//          0   1_          0 -> 2
//         / \ / /          0 -> 3
//        2   3 /           2 -> 4
//         \ / /            3 -> 4
//          4_/             1 -> 3
//                          1 -> 4

namespace gum_tests {

  struct UAIBNWriterTestSuite {
    public:
    gum::BayesNet< double >* bn;
    gum::NodeId              i1, i2, i3, i4, i5;

    UAIBNWriterTestSuite() {
      bn = new gum::BayesNet< double >();

      // the UAI readers create RangeVariables: the round trip compares equal models
      gum::RangeVariable n1("0", "", 2), n2("1", "", 2), n3("2", "", 2);

      gum::RangeVariable n4("3", "", 2), n5("4", "", 3);

      i1 = bn->add(n1);

      i2 = bn->add(n2);

      i3 = bn->add(n3);

      i4 = bn->add(n4);

      i5 = bn->add(n5);

      bn->addArc(i1, i3);

      bn->addArc(i1, i4);

      bn->addArc(i3, i5);

      bn->addArc(i4, i5);

      bn->addArc(i2, i4);

      bn->addArc(i2, i5);

      fill(*bn);
    }

    ~UAIBNWriterTestSuite() { delete bn; }


    protected:
    // Builds a BN to test the inference
    void fill(gum::BayesNet< double >& bn) const {
      bn.cpt(i1).fillWith({0.2, 0.8});
      bn.cpt(i2).fillWith({0.3, 0.7});
      bn.cpt(i3).fillWith({0.1, 0.9, 0.9, 0.1});
      bn.cpt(i4).fillWith({0.4, 0.6, 0.5, 0.5, 0.5, 0.5, 1.0, 0.0});
      bn.cpt(i5).fillWith({0.3, 0.6, 0.1, 0.5, 0.5, 0.0, 0.5, 0.5, 0.0, 1.0, 0.0, 0.0,
                           0.4, 0.6, 0.0, 0.5, 0.5, 0.0, 0.5, 0.5, 0.0, 0.0, 0.0, 1.0});
    }
  };

  GUM_TEST(Constructor) {
    gum::UAIBNWriter< double >* writer = nullptr;
    GUM_CHECK_ASSERT_THROWS_NOTHING(writer = new gum::UAIBNWriter< double >());
    delete writer;
  }

  GUM_TEST(Writer_ostream) {
    gum::UAIBNWriter< double > writer;
    std::string                file = GET_RESSOURCES_PATH("outputs/uaibn_generated.uai");
    // Uncomment this to check the ouput
    writer.write(file, *bn);

    gum::BayesNet< double >    net;
    gum::UAIBNReader< double > reader(&net, file);

    gum::Size nbErr = 0;
    GUM_CHECK_ASSERT_THROWS_NOTHING(nbErr = reader.proceed());
    CHECK_EQ(nbErr, static_cast< gum::Size >(0));

    CHECK_EQ(*bn, net);
  }

  GUM_TEST(TheLastVariableOfAScopeVariesFastest) {
    // UAI format: in the table of P(Z | X, Y) written with the scope "Y X Z", Z varies fastest,
    // then X, then Y
    auto net = gum::BayesNet< double >::fastPrototype("X->Z;Y");
    net.addArc(net.idFromName("Y"), net.idFromName("Z"));
    gum::Instantiation inst(net.cpt("Z"));
    for (gum::Idx a = 0; a < 2; ++a)
      for (gum::Idx b = 0; b < 2; ++b) {
        const double p = 0.1 * double(1 + 2 * a + b);   // P(Z=0 | X=a, Y=b)
        inst.chgVal(net.variable("X"), a);
        inst.chgVal(net.variable("Y"), b);
        inst.chgVal(net.variable("Z"), 0);
        net.cpt("Z").set(inst, p);
        inst.chgVal(net.variable("Z"), 1);
        net.cpt("Z").set(inst, 1 - p);
      }

    std::stringstream          out;
    gum::UAIBNWriter< double > writer;
    writer.write(out, net);
    const std::string text = out.str();

    const std::string scope = "3 " + std::to_string(net.idFromName("Y")) + " "
                            + std::to_string(net.idFromName("X")) + " "
                            + std::to_string(net.idFromName("Z"));
    CHECK_NE(text.find(scope), std::string::npos);
    // rows (Y=0,X=0), (Y=0,X=1), (Y=1,X=0), (Y=1,X=1), values written exactly as set above
    const auto row = [&text](gum::Idx a, gum::Idx b) {
      const double p = 0.1 * double(1 + 2 * a + b);
      return text.find(std::format("{} {}", p, 1 - p));
    };
    const auto r1 = row(0, 0);
    const auto r2 = row(1, 0);
    const auto r3 = row(0, 1);
    const auto r4 = row(1, 1);
    CHECK_NE(r4, std::string::npos);
    CHECK(r1 < r2);
    CHECK(r2 < r3);
    CHECK(r3 < r4);
  }
}   // namespace gum_tests
