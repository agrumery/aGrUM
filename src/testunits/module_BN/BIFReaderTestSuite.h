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


#include <fstream>
#include <iostream>
#include <string>

#include <agrum/base/variables/labelizedVariable.h>
#include <agrum/BN/BayesNet.h>
#include <agrum/BN/io/BIF/BIFReader.h>
#include <agrum/BN/io/BIF/BIFWriter.h>

#include "agrum/base/variables/discreteVariable.h"

#include <agrum/base/core/math/math_utils.h>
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

  struct BIFReaderTestSuite {
    public:
    // namespace gum_tests

    void dBN_INRA_regression_testing() {
      {
        gum::BayesNet< double >  net;
        gum::BIFReader< double > reader(
            &net,
            std::string(GET_RESSOURCES_PATH("bif/dBN_with_errors.bif")));
        CHECK_EQ(reader.warnings(), static_cast< gum::Size >(3));
        CHECK_EQ(reader.errors(), static_cast< gum::Size >(3));
      }
      {
        gum::BayesNet< double >  net;
        gum::BIFReader< double > reader(&net, std::string(GET_RESSOURCES_PATH("bif/dBN.bif")));
        CHECK_EQ(reader.warnings(), static_cast< gum::Size >(2));
        CHECK_EQ(reader.errors(), static_cast< gum::Size >(0));
      }
    }
  };

  GUM_TEST(Constuctor) {
    std::string file = GET_RESSOURCES_PATH("bif/BIFReader_file1.bif");

    gum::BayesNet< double >   net;
    gum::BIFReader< double >* reader = nullptr;

    GUM_CHECK_ASSERT_THROWS_NOTHING(reader = new gum::BIFReader< double >(&net, file));
    GUM_CHECK_ASSERT_THROWS_NOTHING(delete reader);
  }

  GUM_TEST(Read_file1) {
    std::string file = GET_RESSOURCES_PATH("bif/BIFReader_file1.bif");

    auto                     net = new gum::BayesNet< double >();
    gum::BIFReader< double > reader(net, file);

    reader.trace(false);
    gum::Size nbrErr = 0;

    GUM_CHECK_ASSERT_THROWS_NOTHING(nbrErr = reader.proceed());
    CHECK_EQ(nbrErr, static_cast< gum::Size >(0));
    CHECK_EQ(reader.warnings(), static_cast< gum::Size >(2));
    // 2 warnings : properties
    CHECK_EQ(reader.errors(), static_cast< gum::Size >(0));
    CHECK_NE(net, nullptr);

    if (net != nullptr) {
      CHECK(net->empty());
      delete net;
    }
  }

  GUM_TEST(Read_file2_float) {
    std::string file = GET_RESSOURCES_PATH("bif/BIFReader_file2.bif");
    auto        net  = new gum::BayesNet< double >();

    gum::BIFReader< double > reader(net, file);

    auto nbrErr = static_cast< gum::Size >(0);

    GUM_CHECK_ASSERT_THROWS_NOTHING(nbrErr = reader.proceed());
    CHECK_EQ(nbrErr, static_cast< gum::Size >(0));
    CHECK_EQ(reader.warnings(), static_cast< gum::Size >(2));
    // 2 warnings
    CHECK_EQ(reader.errors(), static_cast< gum::Size >(0));
    CHECK_NE(net, nullptr);

    if (net != nullptr) {
      CHECK_EQ(net->size(), static_cast< gum::Size >(2));
      gum::NodeId node_1 = 0, node_2 = 0;

      for (const auto node: net->nodes())
        if (net->variable(node).name() == "n1") node_1 = node;
        else node_2 = node;

      const gum::DiscreteVariable& var_1 = net->variable(node_1);

      CHECK_EQ(var_1.name(), "n1");
      CHECK_EQ(var_1.domainSize(), static_cast< gum::Size >(2));

      const gum::Tensor< double >& proba_1 = net->cpt(node_1);
      CHECK_EQ(proba_1.domainSize(), static_cast< gum::Size >(2));

      gum::Instantiation inst_1(proba_1);
      inst_1.setFirst();
      CHECK(std::abs((proba_1[inst_1] - 0.2f)) < 0.001f);
      inst_1.setLast();
      CHECK(std::abs((proba_1[inst_1] - 0.8f)) < 0.001f);

      const gum::DiscreteVariable& var_2 = net->variable(node_2);
      CHECK_EQ(var_2.name(), "n2");
      CHECK_EQ(var_2.domainSize(), static_cast< gum::Size >(2));

      const gum::Tensor< double >& proba_2 = net->cpt(node_2);
      CHECK_EQ(proba_2.domainSize(), static_cast< gum::Size >(2));

      gum::Instantiation inst_2(proba_2);
      inst_2.setFirst();
      CHECK(std::abs((proba_2[inst_2] - 0.3f)) < 0.001f);
      inst_2.setLast();
      CHECK(std::abs((proba_2[inst_2] - 0.7f)) < 0.001f);

      delete net;
    }
  }

  GUM_TEST(Read_file2_double) {
    std::string              file = GET_RESSOURCES_PATH("bif/BIFReader_file2.bif");
    auto                     net  = new gum::BayesNet< double >();
    gum::BIFReader< double > reader(net, file);

    gum::Size nbrErr = static_cast< gum::Size >(0);

    GUM_CHECK_ASSERT_THROWS_NOTHING(nbrErr = reader.proceed());
    CHECK_EQ(nbrErr, static_cast< gum::Size >(0));
    CHECK_EQ(reader.warnings(), static_cast< gum::Size >(2));
    CHECK_EQ(reader.errors(), static_cast< gum::Size >(0));
    CHECK_NE(net, nullptr);

    if (net != nullptr) {
      CHECK_EQ(net->size(), static_cast< gum::Size >(2));

      gum::NodeId node_1 = 0, node_2 = 0;

      for (const auto node: net->nodes())
        if (net->variable(node).name() == "n1") node_1 = node;
        else node_2 = node;

      const gum::DiscreteVariable& var_1 = net->variable(node_1);

      CHECK_EQ(var_1.name(), "n1");

      CHECK_EQ(var_1.domainSize(), static_cast< gum::Size >(2));

      const gum::Tensor< double >& proba_1 = net->cpt(node_1);

      CHECK_EQ(proba_1.domainSize(), static_cast< gum::Size >(2));

      gum::Instantiation inst_1(proba_1);

      inst_1.setFirst();

      CHECK(std::abs((proba_1[inst_1] - 0.2)) < 0.001);

      inst_1.setLast();

      CHECK(std::abs((proba_1[inst_1] - 0.8)) < 0.001);

      const gum::DiscreteVariable& var_2 = net->variable(node_2);

      CHECK_EQ(var_2.name(), "n2");

      CHECK_EQ(var_2.domainSize(), static_cast< gum::Size >(2));

      const gum::Tensor< double >& proba_2 = net->cpt(node_2);

      CHECK_EQ(proba_2.domainSize(), static_cast< gum::Size >(2));

      gum::Instantiation inst_2(proba_2);

      inst_2.setFirst();

      CHECK(std::abs((proba_2[inst_2] - 0.3)) < 0.001);

      inst_2.setLast();

      CHECK(std::abs((proba_2[inst_2] - 0.7)) < 0.001);

      delete net;
    }
  }

  GUM_TEST(Read_file3) {
    std::string              file = GET_RESSOURCES_PATH("bif/BIFReader_file3.bif");
    auto                     net  = new gum::BayesNet< double >();
    gum::BIFReader< double > reader(net, file);

    auto nbrErr = static_cast< gum::Size >(0);

    GUM_CHECK_ASSERT_THROWS_NOTHING(nbrErr = reader.proceed());
    CHECK_EQ(nbrErr, static_cast< gum::Size >(0));
    CHECK_EQ(reader.warnings(), static_cast< gum::Size >(3));
    // 3 warnings
    CHECK_EQ(reader.errors(), static_cast< gum::Size >(0));
    CHECK_NE(net, nullptr);

    if (net != nullptr) {
      gum::HashTable< std::string, gum::NodeId > idMap;

      for (const auto node: net->nodes())
        idMap.insert(net->variable(node).name(), node);

      const gum::DiscreteVariable& var_1 = net->variable(idMap["n1"]);

      CHECK_EQ(var_1.name(), "n1");

      CHECK_EQ(var_1.domainSize(), static_cast< gum::Size >(2));

      CHECK_EQ(var_1.label(0), "0");

      CHECK_EQ(var_1.label(1), "1");

      const gum::Tensor< double >& proba_1 = net->cpt(idMap["n1"]);

      CHECK_EQ(proba_1.domainSize(), static_cast< gum::Size >(2));

      gum::Instantiation inst_1(proba_1);

      inst_1.setFirst();

      CHECK((proba_1[inst_1]) == doctest::Approx(0.2f).epsilon(0.001f));

      inst_1.setLast();

      CHECK((proba_1[inst_1]) == doctest::Approx(0.8f).epsilon(0.001f));

      const gum::DiscreteVariable& var_2 = net->variable(idMap["n2"]);

      CHECK_EQ(var_2.name(), "n2");

      CHECK_EQ(var_2.domainSize(), static_cast< gum::Size >(2));

      CHECK_EQ(var_2.label(0), "foo");

      CHECK_EQ(var_2.label(1), "bar");

      const gum::Tensor< double >& proba_2 = net->cpt(idMap["n2"]);

      CHECK_EQ(proba_2.domainSize(), static_cast< gum::Size >(2));

      gum::Instantiation inst_2(proba_2);

      inst_2.setFirst();

      CHECK((proba_2[inst_2]) == doctest::Approx(0.3f).epsilon(0.001f));

      inst_2.setLast();

      CHECK((proba_2[inst_2]) == doctest::Approx(0.7f).epsilon(0.001f));

      const gum::DiscreteVariable& var_3 = net->variable(idMap["n3"]);

      CHECK_EQ(var_3.name(), "n3");

      CHECK_EQ(var_3.domainSize(), static_cast< gum::Size >(2));

      CHECK_EQ(var_3.label(0), "0");

      CHECK_EQ(var_3.label(1), "1");

      CHECK(net->dag().existsArc(idMap["n1"], idMap["n3"]));

      const gum::Tensor< double >& proba_3 = net->cpt(idMap["n3"]);

      CHECK_EQ(proba_3.domainSize(), static_cast< gum::Size >(4));

      gum::Instantiation inst_3(proba_3);

      inst_3.chgVal(var_1, 0);

      inst_3.chgVal(var_3, 0);

      CHECK((proba_3[inst_3]) == doctest::Approx(0.1f).epsilon(0.001f));

      inst_3.chgVal(var_3, 1);

      CHECK((proba_3[inst_3]) == doctest::Approx(0.9f).epsilon(0.001f));

      inst_3.chgVal(var_1, 1);

      inst_3.chgVal(var_3, 0);

      CHECK((proba_3[inst_3]) == doctest::Approx(0.9f).epsilon(0.001f));

      inst_3.chgVal(var_3, 1);

      CHECK((proba_3[inst_3]) == doctest::Approx(0.1f).epsilon(0.001f));

      const gum::DiscreteVariable& var_4 = net->variable(idMap["n4"]);

      CHECK_EQ(var_4.name(), "n4");

      CHECK_EQ(var_4.domainSize(), static_cast< gum::Size >(2));

      CHECK_EQ(var_4.label(0), "0");

      CHECK_EQ(var_4.label(1), "1");

      CHECK(net->dag().existsArc(idMap["n1"], idMap["n4"]));

      CHECK(net->dag().existsArc(idMap["n2"], idMap["n4"]));

      const gum::Tensor< double >& proba_4 = net->cpt(idMap["n4"]);

      CHECK_EQ(proba_4.domainSize(), static_cast< gum::Size >(8));

      gum::Instantiation inst_4(proba_4);

      inst_4.chgVal(var_1, 0);

      inst_4.chgVal(var_2, 0);

      inst_4.chgVal(var_4, 0);

      CHECK((proba_4[inst_4]) == doctest::Approx(0.4f).epsilon(0.001f));

      inst_4.chgVal(var_4, 1);

      CHECK((proba_4[inst_4]) == doctest::Approx(0.6f).epsilon(0.001f));

      inst_4.chgVal(var_1, 1);

      inst_4.chgVal(var_2, 0);

      inst_4.chgVal(var_4, 0);

      CHECK((proba_4[inst_4]) == doctest::Approx(0.5f).epsilon(0.001f));

      inst_4.chgVal(var_4, 1);

      CHECK((proba_4[inst_4]) == doctest::Approx(0.5f).epsilon(0.001f));

      inst_4.chgVal(var_1, 0);

      inst_4.chgVal(var_2, 1);

      inst_4.chgVal(var_4, 0);

      CHECK((proba_4[inst_4]) == doctest::Approx(0.5f).epsilon(0.001f));

      inst_4.chgVal(var_4, 1);

      CHECK((proba_4[inst_4]) == doctest::Approx(0.5f).epsilon(0.001f));

      inst_4.chgVal(var_1, 1);

      inst_4.chgVal(var_2, 1);

      inst_4.chgVal(var_4, 0);

      CHECK_EQ(proba_4[inst_4], 1);

      inst_4.chgVal(var_4, 1);

      CHECK_EQ(proba_4[inst_4], 0);

      const gum::DiscreteVariable& var_5 = net->variable(idMap["n5"]);

      CHECK_EQ(var_5.name(), "n5");

      CHECK_EQ(var_5.domainSize(), static_cast< gum::Size >(3));

      CHECK_EQ(var_5.label(0), "space");

      CHECK_EQ(var_5.label(1), "final");

      CHECK_EQ(var_5.label(2), "frontiere");

      CHECK(net->dag().existsArc(idMap["n2"], idMap["n5"]));

      CHECK(net->dag().existsArc(idMap["n3"], idMap["n5"]));

      const gum::Tensor< double >& proba_5 = net->cpt(idMap["n5"]);

      CHECK_EQ(proba_5.domainSize(), static_cast< gum::Size >(12));

      gum::Instantiation inst_5(proba_5);

      inst_5.chgVal(var_3, 0);

      inst_5.chgVal(var_2, 0);

      inst_5.chgVal(var_5, 0);

      CHECK((proba_5[inst_5]) == doctest::Approx(0.3f).epsilon(0.001f));

      inst_5.chgVal(var_5, 1);

      CHECK((proba_5[inst_5]) == doctest::Approx(0.6f).epsilon(0.001f));

      inst_5.chgVal(var_5, 2);

      CHECK((proba_5[inst_5]) == doctest::Approx(0.1f).epsilon(0.001f));

      inst_5.chgVal(var_2, 0);

      inst_5.chgVal(var_3, 1);

      inst_5.chgVal(var_5, 0);

      CHECK((proba_5[inst_5]) == doctest::Approx(0.5f).epsilon(0.001f));

      inst_5.chgVal(var_5, 1);

      CHECK((proba_5[inst_5]) == doctest::Approx(0.5f).epsilon(0.001f));

      inst_5.chgVal(var_5, 2);

      CHECK((proba_5[inst_5]) == doctest::Approx(0.0f).epsilon(0.001f));

      inst_5.chgVal(var_2, 1);

      inst_5.chgVal(var_3, 0);

      inst_5.chgVal(var_5, 0);

      CHECK((proba_5[inst_5]) == doctest::Approx(0.4f).epsilon(0.001f));

      inst_5.chgVal(var_5, 1);

      CHECK((proba_5[inst_5]) == doctest::Approx(0.6f).epsilon(0.001f));

      inst_5.chgVal(var_5, 2);

      CHECK((proba_5[inst_5]) == doctest::Approx(0.0f).epsilon(0.001f));

      inst_5.chgVal(var_2, 1);

      inst_5.chgVal(var_3, 1);

      inst_5.chgVal(var_5, 0);

      CHECK((proba_5[inst_5]) == doctest::Approx(0.5f).epsilon(0.001f));

      inst_5.chgVal(var_5, 1);

      CHECK((proba_5[inst_5]) == doctest::Approx(0.5f).epsilon(0.001f));

      inst_5.chgVal(var_5, 2);

      CHECK_EQ(proba_5[inst_5], 0);

      const gum::DiscreteVariable& var_6 = net->variable(idMap["n6"]);

      CHECK_EQ(var_6.name(), "n6");

      CHECK_EQ(var_6.domainSize(), static_cast< gum::Size >(2));

      CHECK_EQ(var_6.label(0), "0");

      CHECK_EQ(var_6.label(1), "1");

      CHECK(net->dag().existsArc(idMap["n1"], idMap["n6"]));

      CHECK(net->dag().existsArc(idMap["n5"], idMap["n6"]));

      const gum::Tensor< double >& proba_6 = net->cpt(idMap["n6"]);

      CHECK_EQ(proba_6.domainSize(), static_cast< gum::Size >(12));

      gum::Instantiation inst_6(proba_6);

      inst_6.chgVal(var_6, 0);

      inst_6.chgVal(var_1, 0);

      inst_6.chgVal(var_5, 0);

      CHECK((proba_6[inst_6]) == doctest::Approx(0.1f).epsilon(0.001f));

      inst_6.chgVal(var_5, 1);

      CHECK((proba_6[inst_6]) == doctest::Approx(0.2f).epsilon(0.001f));

      inst_6.chgVal(var_5, 2);

      CHECK((proba_6[inst_6]) == doctest::Approx(0.3f).epsilon(0.001f));

      inst_6.chgVal(var_1, 1);

      inst_6.chgVal(var_5, 0);

      CHECK((proba_6[inst_6]) == doctest::Approx(0.4f).epsilon(0.001f));

      inst_6.chgVal(var_5, 1);

      CHECK((proba_6[inst_6]) == doctest::Approx(0.5f).epsilon(0.001f));

      inst_6.chgVal(var_5, 2);

      CHECK((proba_6[inst_6]) == doctest::Approx(0.6f).epsilon(0.001f));

      inst_6.chgVal(var_6, 1);

      inst_6.chgVal(var_1, 0);

      inst_6.chgVal(var_5, 0);

      CHECK((proba_6[inst_6]) == doctest::Approx(0.7f).epsilon(0.001f));

      inst_6.chgVal(var_5, 1);

      CHECK((proba_6[inst_6]) == doctest::Approx(0.8f).epsilon(0.001f));

      inst_6.chgVal(var_5, 2);

      CHECK((proba_6[inst_6]) == doctest::Approx(0.9f).epsilon(0.001f));

      inst_6.chgVal(var_1, 1);

      inst_6.chgVal(var_5, 0);

      CHECK_EQ(proba_6[inst_6], 1);

      inst_6.chgVal(var_5, 1);

      CHECK_EQ(proba_6[inst_6], 0);

      inst_6.chgVal(var_5, 2);

      CHECK_EQ(proba_6[inst_6], 0);

      delete net;
    }
  }

  GUM_TEST(Alarm) {
    std::string file = GET_RESSOURCES_PATH("bif/alarm.bif");

    auto net = new gum::BayesNet< double >();

    gum::BIFReader< double > reader(net, file);

    auto nbrErr = static_cast< gum::Size >(0);

    GUM_CHECK_ASSERT_THROWS_NOTHING(nbrErr = reader.proceed());

    CHECK_EQ(nbrErr, static_cast< gum::Size >(0));

    CHECK_EQ(reader.warnings(), static_cast< gum::Size >(0));
    CHECK_EQ(reader.errors(), static_cast< gum::Size >(0));

    gum::HashTable< std::string, gum::NodeId > idMap;

    for (const auto node: net->nodes())
      idMap.insert(net->variable(node).name(), node);

    // The node wich we'll test
    CHECK(idMap.exists("HISTORY"));

    // It's parent
    CHECK(idMap.exists("LVFAILURE"));

    if (idMap.exists("HISTORY") && idMap.exists("LVFAILURE")) {
      const gum::DiscreteVariable& history = net->variable(idMap["HISTORY"]);

      CHECK_EQ(history.domainSize(), static_cast< gum::Size >(2));

      CHECK_EQ(history.label(0), "TRUE");

      CHECK_EQ(history.label(1), "FALSE");

      CHECK(net->dag().existsArc(idMap["LVFAILURE"], idMap["HISTORY"]));

      const gum::Tensor< double >& historyCPT = net->cpt(idMap["HISTORY"]);

      CHECK_EQ(historyCPT.domainSize(), static_cast< gum::Size >(4));

      CHECK(historyCPT.contains(net->variable(idMap["HISTORY"])));

      CHECK(historyCPT.contains(net->variable(idMap["LVFAILURE"])));

      gum::Instantiation historyInst(historyCPT);

      // (TRUE | TRUE)
      historyInst.chgVal(history, 0);

      historyInst.chgVal(net->variable(idMap["LVFAILURE"]), 0);

      CHECK(std::abs(historyCPT[historyInst] - 0.9f) < 0.0001f);

      // (FALSE | TRUE)
      historyInst.chgVal(history, 1);

      historyInst.chgVal(net->variable(idMap["LVFAILURE"]), 0);

      CHECK(std::abs(historyCPT[historyInst] - 0.1f) < 0.0001f);

      // (TRUE | FALSE)
      historyInst.chgVal(history, 0);

      historyInst.chgVal(net->variable(idMap["LVFAILURE"]), 1);

      CHECK(std::abs(historyCPT[historyInst] - 0.01f) < 0.0001f);

      // (FALSE | FALSE)
      historyInst.chgVal(history, 1);

      historyInst.chgVal(net->variable(idMap["LVFAILURE"]), 1);

      CHECK(std::abs(historyCPT[historyInst] - 0.99f) < 0.0001f);
    }

    // The node wich we'll test
    CHECK(idMap.exists("ERRLOWOUTPUT"));

    // It's Children
    CHECK(idMap.exists("HRBP"));

    if (idMap.exists("ERRLOWOUTPUT") && idMap.exists("HRBP")) {
      const gum::DiscreteVariable& errlowoutput = net->variable(idMap["ERRLOWOUTPUT"]);

      CHECK_EQ(errlowoutput.domainSize(), static_cast< gum::Size >(2));

      CHECK_EQ(errlowoutput.label(0), "TRUE");

      CHECK_EQ(errlowoutput.label(1), "FALSE");

      CHECK(net->dag().existsArc(idMap["ERRLOWOUTPUT"], idMap["HRBP"]));

      const gum::Tensor< double >& errlowoutputCPT = net->cpt(idMap["ERRLOWOUTPUT"]);

      CHECK_EQ(errlowoutputCPT.domainSize(), static_cast< gum::Size >(2));

      CHECK(errlowoutputCPT.contains(errlowoutput));

      gum::Instantiation errlowoutputInst(errlowoutputCPT);

      errlowoutputInst.chgVal(errlowoutput, 0);

      CHECK(std::abs(errlowoutputCPT[errlowoutputInst] - 0.05f) < 0.001f);

      errlowoutputInst.chgVal(errlowoutput, 1);

      CHECK(std::abs(errlowoutputCPT[errlowoutputInst] - 0.95f) < 0.001f);
    }

    // The nide wich we'll test
    CHECK(idMap.exists("LVEDVOLUME"));

    // It's parents
    CHECK(idMap.exists("HYPOVOLEMIA"));

    CHECK(idMap.exists("LVFAILURE"));

    if (idMap.exists("LVEDVOLUME") && idMap.exists("HYPOVOLEMIA") && idMap.exists("LVFAILURE")) {
      const gum::DiscreteVariable& lvedvolume = net->variable(idMap["LVEDVOLUME"]);

      const gum::DiscreteVariable& hypovolemia = net->variable(idMap["HYPOVOLEMIA"]);

      const gum::DiscreteVariable& lvfailure = net->variable(idMap["LVFAILURE"]);

      // checking label order
      CHECK_EQ(lvedvolume.label(0), "LOW");

      CHECK_EQ(lvedvolume.label(1), "NORMAL");

      CHECK_EQ(lvedvolume.label(2), "HIGH");

      CHECK_EQ(hypovolemia.label(0), "TRUE");

      CHECK_EQ(hypovolemia.label(1), "FALSE");

      CHECK_EQ(lvfailure.label(0), "TRUE");

      CHECK_EQ(lvfailure.label(1), "FALSE");

      const gum::Tensor< double >& cpt = net->cpt(idMap["LVEDVOLUME"]);

      gum::Instantiation inst(cpt);

      gum::Instantiation var_inst;

      var_inst << lvedvolume;

      inst.chgVal(hypovolemia, 0);

      inst.chgVal(lvfailure, 0);

      float array_1[] = {0.95f, 0.04f, 0.01f};

      size_t i = 0;

      for (inst.setFirstIn(var_inst); !inst.end(); inst.incIn(var_inst), ++i) {
        CHECK((cpt[inst]) == doctest::Approx(array_1[i]).epsilon(0.001f));
      }

      inst.chgVal(hypovolemia, 1);

      inst.chgVal(lvfailure, 0);

      float array_2[] = {0.98f, 0.01f, 0.01f};

      i = 0;

      for (inst.setFirstIn(var_inst); !inst.end(); inst.incIn(var_inst), ++i) {
        CHECK((cpt[inst]) == doctest::Approx(array_2[i]).epsilon(0.001f));
      }

      inst.chgVal(hypovolemia, 0);

      inst.chgVal(lvfailure, 1);

      float array_3[] = {0.01f, 0.09f, 0.9f};

      i = 0;

      for (inst.setFirstIn(var_inst); !inst.end(); inst.incIn(var_inst), ++i) {
        CHECK((cpt[inst]) == doctest::Approx(array_3[i]).epsilon(0.001f));
      }

      inst.chgVal(hypovolemia, 1);

      inst.chgVal(lvfailure, 1);

      float array_4[] = {0.05f, 0.9f, 0.05f};

      i = 0;

      for (inst.setFirstIn(var_inst); !inst.end(); inst.incIn(var_inst), ++i) {
        CHECK((cpt[inst]) == doctest::Approx(array_4[i]).epsilon(0.001f));
      }
    }

    delete net;
  }

  GUM_TEST(Unexisting) {
    std::string file = "Schmurtz";
    auto        net  = new gum::BayesNet< double >();

    GUM_CHECK_ASSERT_THROWS_NOTHING(gum::BIFReader< double > reader(net, file));

    gum::BIFReader< double > reader(net, file);
    CHECK_THROWS_AS(reader.proceed(), const gum::IOError&);

    if (net) delete net;
  }

  GUM_TEST(Barley) {
    std::string              file = GET_RESSOURCES_PATH("bif/Barley.bif");
    auto                     net  = new gum::BayesNet< double >();
    gum::BIFReader< double > reader(net, file);

    auto nbrErr = static_cast< gum::Size >(0);

    GUM_CHECK_ASSERT_THROWS_NOTHING(nbrErr = reader.proceed());
    CHECK((net->toString())
          == ("BN{nodes: 47, arcs: 82, domainSize: 10^41.2492, dim: 113749, mem: 1014Ko 640o}"));

    CHECK(nbrErr > static_cast< gum::Size >(0));
    CHECK_EQ(reader.warnings(), static_cast< gum::Size >(96));
    CHECK_EQ(reader.errors(), static_cast< gum::Size >(107));

    if (net != nullptr) delete net;
  }

  GUM_TEST(Carpo) {
    std::string              file = GET_RESSOURCES_PATH("bif/carpo.bif");
    auto                     net  = new gum::BayesNet< double >();
    gum::BIFReader< double > reader(net, file);

    auto nbrErr = static_cast< gum::Size >(0);

    GUM_CHECK_ASSERT_THROWS_NOTHING(nbrErr = reader.proceed());
    CHECK((net->toString())
          == ("BN{nodes: 61, arcs: 74, domainSize: 10^20.6746, dim: 343, mem: 4Ko 528o}"));

    CHECK_EQ(nbrErr, static_cast< gum::Size >(0));
    CHECK_EQ(reader.warnings(), static_cast< gum::Size >(361));
    CHECK_EQ(reader.errors(), static_cast< gum::Size >(0));

    if (net) delete net;
  }

  GUM_TEST(Diabetes) {
    std::string              file = GET_RESSOURCES_PATH("bif/Diabetes.bif");
    auto                     net  = new gum::BayesNet< double >();
    gum::BIFReader< double > reader(net, file);

    auto nbrErr = static_cast< gum::Size >(0);

    GUM_CHECK_ASSERT_THROWS_NOTHING(nbrErr = reader.proceed());
    CHECK((net->toString())
          == ("BN{nodes: 413, arcs: 602, domainSize: 10^406.108, dim: 429409, mem: 3Mo 530Ko "
              "104o}"));

    CHECK_EQ(nbrErr, static_cast< gum::Size >(0));
    CHECK_EQ(reader.warnings(), static_cast< gum::Size >(826));
    CHECK_EQ(reader.errors(), static_cast< gum::Size >(0));

    if (net) delete net;
  }

  GUM_TEST(Hailfinder) {
    std::string              file = GET_RESSOURCES_PATH("bif/hailfinder.bif");
    auto                     net  = new gum::BayesNet< double >();
    gum::BIFReader< double > reader(net, file);

    auto nbrErr = static_cast< gum::Size >(0);

    GUM_CHECK_ASSERT_THROWS_NOTHING(nbrErr = reader.proceed());
    CHECK((net->toString())
          == ("BN{nodes: 56, arcs: 66, domainSize: 10^32.0767, dim: 2656, mem: 29Ko 232o}"));

    CHECK_EQ(nbrErr, static_cast< gum::Size >(0));
    CHECK_EQ(reader.warnings(), static_cast< gum::Size >(0));
    CHECK_EQ(reader.errors(), static_cast< gum::Size >(0));

    if (net) delete net;
  }

  GUM_TEST(Insurance) {
    std::string              file = GET_RESSOURCES_PATH("bif/insurance.bif");
    auto                     net  = new gum::BayesNet< double >();
    gum::BIFReader< double > reader(net, file);

    auto nbrErr = static_cast< gum::Size >(0);

    GUM_CHECK_ASSERT_THROWS_NOTHING(nbrErr = reader.proceed());
    CHECK((net->toString())
          == ("BN{nodes: 27, arcs: 52, domainSize: 10^13.4165, dim: 1008, mem: 11Ko 88o}"));

    CHECK_EQ(nbrErr, static_cast< gum::Size >(0));
    CHECK_EQ(reader.warnings(), static_cast< gum::Size >(0));
    CHECK_EQ(reader.errors(), static_cast< gum::Size >(0));

    if (net != nullptr) delete net;
  }

  GUM_TEST(Link) {
    std::string              file = GET_RESSOURCES_PATH("bif/Link.bif");
    auto                     net  = new gum::BayesNet< double >();
    gum::BIFReader< double > reader(net, file);

    auto nbrErr = static_cast< gum::Size >(0);

    GUM_CHECK_ASSERT_THROWS_NOTHING(nbrErr = reader.proceed());
    CHECK((net->toString())
          == ("BN{nodes: 724, arcs: 1125, domainSize: 10^277.761, dim: 14211, mem: 160Ko 176o}"));

    CHECK_EQ(nbrErr, static_cast< gum::Size >(0));
    CHECK_EQ(reader.warnings(), static_cast< gum::Size >(724));
    CHECK_EQ(reader.errors(), static_cast< gum::Size >(0));

    if (net) delete net;
  }

  GUM_TEST(Mildew) {
    std::string              file = GET_RESSOURCES_PATH("bif/Mildew.bif");
    auto                     net  = new gum::BayesNet< double >();
    gum::BIFReader< double > reader(net, file);

    auto nbrErr = static_cast< gum::Size >(0);

    GUM_CHECK_ASSERT_THROWS_NOTHING(nbrErr = reader.proceed());
    CHECK((net->toString())
          == ("BN{nodes: 35, arcs: 46, domainSize: 10^32.6263, dim: 540150, mem: 4Mo 178Ko 688o}"));

    CHECK_EQ(nbrErr, static_cast< gum::Size >(0));
    CHECK_EQ(reader.warnings(), static_cast< gum::Size >(70));
    CHECK_EQ(reader.errors(), static_cast< gum::Size >(0));

    if (net) delete net;
  }

  GUM_TEST(Munin1) {
    std::string              file = GET_RESSOURCES_PATH("bif/Munin1.bif");
    auto                     net  = new gum::BayesNet< double >();
    gum::BIFReader< double > reader(net, file);

    auto nbrErr = static_cast< gum::Size >(0);

    GUM_CHECK_ASSERT_THROWS_NOTHING(nbrErr = reader.proceed());
    CHECK_EQ(nbrErr, static_cast< gum::Size >(0));
    CHECK_EQ(reader.warnings(), static_cast< gum::Size >(372));
    CHECK_EQ(reader.errors(), static_cast< gum::Size >(0));

    if (net) delete net;
  }

  GUM_TEST(Pigs) {
    std::string              file = GET_RESSOURCES_PATH("bif/Pigs.bif");
    auto                     net  = new gum::BayesNet< double >();
    gum::BIFReader< double > reader(net, file);

    auto nbrErr = static_cast< gum::Size >(0);

    GUM_CHECK_ASSERT_THROWS_NOTHING(nbrErr = reader.proceed());
    CHECK((net->toString())
          == ("BN{nodes: 441, arcs: 592, domainSize: 10^210.41, dim: 5618, mem: 65Ko 856o}"));

    CHECK_EQ(nbrErr, static_cast< gum::Size >(0));
    CHECK_EQ(reader.warnings(), static_cast< gum::Size >(441));
    CHECK_EQ(reader.errors(), static_cast< gum::Size >(0));

    if (net) delete net;
  }

  GUM_TEST(Water) {
    std::string              file = GET_RESSOURCES_PATH("bif/Water.bif");
    auto                     net  = new gum::BayesNet< double >();
    gum::BIFReader< double > reader(net, file);

    auto nbrErr = static_cast< gum::Size >(0);

    GUM_CHECK_ASSERT_THROWS_NOTHING(nbrErr = reader.proceed());
    CHECK((net->toString())
          == ("BN{nodes: 32, arcs: 66, domainSize: 10^17.7667, dim: 10083, mem: 105Ko 352o}"));

    CHECK_EQ(nbrErr, static_cast< gum::Size >(0));
    CHECK_EQ(reader.warnings(), static_cast< gum::Size >(64));
    CHECK_EQ(reader.errors(), static_cast< gum::Size >(0));

    if (net) delete net;
  }

  GUM_TEST(BIFNameRoundtrip) {
    // Regression: BIFReader::proceed() was adding quote characters around
    // the BN name when updating the "name" property.
    gum::BayesNet< double > savedBN("SavedBN");
    gum::LabelizedVariable  n0("node0", "", {"0", "1"});
    savedBN.add(n0);

    std::string              file = GET_RESSOURCES_PATH("outputs/BIFReader_name_roundtrip.bif");
    gum::BIFWriter< double > writer;
    GUM_CHECK_ASSERT_THROWS_NOTHING(writer.write(file, savedBN));

    gum::BayesNet< double >  loadedBN("LoadedBN");
    gum::BIFReader< double > reader(&loadedBN, file);
    GUM_CHECK_ASSERT_THROWS_NOTHING(reader.proceed());

    CHECK_EQ(savedBN.property("name"), "SavedBN");
    CHECK_EQ(loadedBN.property("name"), "SavedBN");
  }

  GUM_TEST(BenchFillingCpt) {
    std::string              file = GET_RESSOURCES_PATH("bif/Diabetes.bif");
    gum::BayesNet< double >  net;
    gum::BIFReader< double > reader(&net, file);
    reader.trace(false);
    gum::Size nbrErr = 0;

    gum::Timer t;
    GUM_CHECK_ASSERT_THROWS_NOTHING(nbrErr = reader.proceed());

    CHECK_EQ(nbrErr, static_cast< gum::Size >(0));
    CHECK_EQ(reader.warnings(), static_cast< gum::Size >(826));
    // 2 warnings : properties
    CHECK_EQ(reader.errors(), static_cast< gum::Size >(0));
  }

  GUM_TEST(OneStateVariableIsRefused) {
    // a random variable needs at least 2 states: the error names the variable
    gum::BayesNet< double >  net;
    gum::BIFReader< double > reader(&net, GET_RESSOURCES_PATH("bif/oneStateVariable.bif"));
    CHECK_NE(reader.proceed(), static_cast< gum::Size >(0));
    bool found = false;
    for (gum::Idx i = 0; i < reader.errors() + reader.warnings(); ++i)
      if (reader.errMsg(i).find("Not enough modalities (1) declared for variable A")
          != std::string::npos)
        found = true;
    CHECK(found);
  }

  GUM_TEST(NumberOfStatesBeyondIntIsRefused) {
    // 3000000000 states (beyond int, read as INT_MAX before): an error at its position
    TemporaryFile file(".bif");
    {
      std::ofstream out(file.path);
      out << "network unknown {}\n"
          << "variable A { type discrete [ 3000000000 ] { a0, a1 }; }\n"
          << "probability ( A ) { table 0.5, 0.5; }\n";
    }
    gum::BayesNet< double >  net;
    gum::BIFReader< double > reader(&net, file.path);
    CHECK_NE(reader.proceed(), static_cast< gum::Size >(0));
    bool found = false;
    for (gum::Idx i = 0; i < reader.errors() + reader.warnings(); ++i)
      if (reader.errMsg(i).find("'3000000000' is not an integer") != std::string::npos) {
        found = true;
        CHECK_EQ(reader.errLine(i), static_cast< gum::Idx >(2));
      }
    CHECK(found);
  }

  GUM_TEST(VeryLongLabel) {
    // a word larger than a memory block of the scanner (64 kB)
    const std::string label(100000, 'x');
    TemporaryFile     file(".bif");
    {
      std::ofstream out(file.path);
      out << "network unknown {}\n"
          << "variable A { type discrete [ 2 ] { " << label << ", b }; }\n"
          << "variable B { type discrete [ 2 ] { c, " << label << "2 }; }\n"
          << "probability ( A ) { table 0.25, 0.75; }\n"
          << "probability ( B ) { table 0.5, 0.5; }\n";
    }
    gum::BayesNet< double >  net;
    gum::BIFReader< double > reader(&net, file.path);
    CHECK_EQ(reader.proceed(), static_cast< gum::Size >(0));
    CHECK_EQ(net.variable("A").label(0), label);
    CHECK_EQ(net.variable("A").label(1), "b");
    CHECK_EQ(net.variable("B").label(1), label + "2");
    CHECK_EQ(net.cpt("A").max(), 0.75);
  }

  GUM_TEST(BeginningOfTheFile) {
    const std::string bif    = "network unknown {}\n"
                               "variable A { type discrete [ 2 ] { a, b }; }\n"
                               "probability ( A ) { table 0.25, 0.75; }\n";
    const auto        errors = [&bif](const std::string& first) {
      TemporaryFile file(".bif");
      {
        std::ofstream out(file.path, std::ios::binary);
        out << first << bif;
      }
      gum::BayesNet< double >  net;
      gum::BIFReader< double > reader(&net, file.path);
      const auto               nb = reader.proceed();
      if (nb > 0) CHECK_EQ(reader.errLine(0), static_cast< gum::Idx >(1));
      return nb;
    };
    CHECK_EQ(errors(""), static_cast< gum::Size >(0));
    CHECK_EQ(errors("\xEF\xBB\xBF"), static_cast< gum::Size >(0));   // byte order mark
    CHECK_NE(errors("\xEF"), static_cast< gum::Size >(0));           // not one: syntax error
    CHECK_NE(errors("\xEF\nz"), static_cast< gum::Size >(0));
  }
}   // namespace gum_tests
