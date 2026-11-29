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
#include <string>

#include <agrum/base/variables/labelizedVariable.h>
#include <agrum/BN/BayesNet.h>
#include <agrum/BN/io/XDSL/XDSLBNReader.h>

#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

// The graph used for the tests:
//          1   2_          1 -> 3
//         / \ / /          1 -> 4
//        3   4 /           3 -> 5
//         \ / /            4 -> 5
//          5_/             2 -> 4
//                          2 -> 5

namespace gum_tests {

  struct XDSLBNReaderTestSuite {
    public:
    // namespace gum_tests
  };

  GUM_TEST(Constuctor) {
    std::string             file = GET_RESSOURCES_PATH("xdsl/benefits.xdsl");
    gum::BayesNet< double > net;

    gum::XDSLBNReader< double >* reader = 0;
    GUM_CHECK_ASSERT_THROWS_NOTHING(reader = new gum::XDSLBNReader< double >(&net, file));
    GUM_CHECK_ASSERT_THROWS_NOTHING(delete reader);
  }

  GUM_TEST(Read_file1) {
    std::string              file = GET_RESSOURCES_PATH("xdsl/benefits.xdsl");
    gum::BayesNet< double >* net  = new gum::BayesNet< double >();

    CHECK_NE(net, nullptr);

    gum::XDSLBNReader< double > reader(net, file);
    GUM_CHECK_ASSERT_THROWS_NOTHING(reader.proceed());

    CHECK_EQ(net->propertyWithDefault("name", ""), "Network3");

    if (net != nullptr) {
      CHECK(!net->empty());
      delete net;
    }
  }

  GUM_TEST(OneStateVariableIsRefused) {
    // a random variable needs at least 2 states
    gum::BayesNet< double >     net;
    gum::XDSLBNReader< double > reader(&net, GET_RESSOURCES_PATH("xdsl/oneStateVariable.xdsl"));
    CHECK_THROWS_AS(reader.proceed(), const gum::OperationNotAllowed&);
    try {
      reader.proceed();
    } catch (
        const gum::OperationNotAllowed& e) {   // the error names the variable, as the other readers
      CHECK_NE(e.errorContent().find("the variable A has 1 state(s)"), std::string::npos);
    }
  }

  GUM_TEST(Unexisting) {
    gum::BayesNet< double >     net;
    gum::XDSLBNReader< double > reader(&net, "Schmurtz");
    CHECK_THROWS_AS(reader.proceed(), const gum::IOError&);
    try {
      reader.proceed();
    } catch (const gum::IOError& e) {
      // as the other readers (the content also gives the place of the error in the C++ sources)
      CHECK_NE(e.errorContent().find("No such file Schmurtz"), std::string::npos);
    }
  }
}   // namespace gum_tests
