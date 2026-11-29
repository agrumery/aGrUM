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
#include <tuple>
#include <utility>

#include <agrum/base/variables/labelizedVariable.h>
#include <agrum/BN/BayesNet.h>
#include <agrum/BN/io/UAI/UAIBNReader.h>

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

  struct UAIBNReaderTestSuite {
    public:
    // namespace gum_tests
  };

  GUM_TEST(Constuctor) {
    std::string             file = GET_RESSOURCES_PATH("uai/BNUAIReader_file1.uai");
    gum::BayesNet< double > net;

    gum::UAIBNReader< double >* reader = 0;
    GUM_CHECK_ASSERT_THROWS_NOTHING(reader = new gum::UAIBNReader< double >(&net, file));
    GUM_CHECK_ASSERT_THROWS_NOTHING(delete reader);
  }

  GUM_TEST(Read_file1) {
    std::string              file = GET_RESSOURCES_PATH("uai/BNUAIReader_file1.uai");
    gum::BayesNet< double >* net  = new gum::BayesNet< double >();

    CHECK_NE(net, nullptr);

    gum::UAIBNReader< double > reader(net, file);
    reader.proceed();

    if (net != nullptr) {
      CHECK(net->empty());
      delete net;
    }
  }

  GUM_TEST(Read_file2_float) {
    std::string                file = GET_RESSOURCES_PATH("uai/BNUAIReader_file2.uai");
    gum::BayesNet< double >*   net  = new gum::BayesNet< double >();
    gum::UAIBNReader< double > reader(net, file);

    gum::Size nbErr = 0;
    GUM_CHECK_ASSERT_THROWS_NOTHING(nbErr = reader.proceed());
    CHECK_EQ(nbErr, static_cast< gum::Size >(0));

    CHECK_NE(net, nullptr);

    if (net != nullptr) {
      CHECK(!net->empty());
      CHECK_EQ(net->size(), static_cast< gum::Size >(5));

      gum::NodeId node_1 = 0, node_2 = 0;
      node_1 = net->idFromName("0");
      node_2 = net->idFromName("1");

      const gum::DiscreteVariable& var_1 = net->variable(node_1);

      CHECK_EQ(var_1.name(), "0");
      CHECK_EQ(var_1.domainSize(), static_cast< gum::Size >(2));

      const gum::Tensor< double >& proba_1 = net->cpt(node_1);
      CHECK_EQ(proba_1.domainSize(), static_cast< gum::Size >(2));

      gum::Instantiation inst_1(proba_1);
      inst_1.setFirst();
      CHECK((proba_1[inst_1]) == doctest::Approx(0.2).epsilon(0.001));
      inst_1.setLast();
      CHECK((proba_1[inst_1]) == doctest::Approx(0.8).epsilon(0.001));

      const gum::DiscreteVariable& var_2 = net->variable(node_2);
      CHECK_EQ(var_2.name(), "1");
      CHECK_EQ(var_2.domainSize(), static_cast< gum::Size >(2));

      const gum::Tensor< double >& proba_2 = net->cpt(node_2);
      CHECK_EQ(proba_2.domainSize(), static_cast< gum::Size >(2));

      gum::Instantiation inst_2(proba_2);
      inst_2.setFirst();
      CHECK((proba_2[inst_2]) == doctest::Approx(0.3).epsilon(0.001));
      inst_2.setLast();
      CHECK((proba_2[inst_2]) == doctest::Approx(0.7).epsilon(0.001));
      delete net;
    }
  }

  GUM_TEST(Read_dog_double) {
    // from Charniak, Bayesian networks Without Tears, AI Magazine, 1991
    std::string                file = GET_RESSOURCES_PATH("uai/dog.uai");
    gum::BayesNet< double >*   net  = new gum::BayesNet< double >();
    gum::UAIBNReader< double > reader(net, file);

    gum::Size nbErr = false;
    GUM_CHECK_ASSERT_THROWS_NOTHING(nbErr = reader.proceed());
    CHECK_EQ(nbErr, static_cast< gum::Size >(0));

    CHECK_NE(net, nullptr);

    if (net != nullptr) {
      CHECK_EQ(net->size(), static_cast< gum::Size >(5));

      const gum::Tensor< double >& proba = net->cpt(net->idFromName("2"));

      CHECK_EQ(proba.domainSize(), static_cast< gum::Size >(8));

      delete (net);
    }
  }

  GUM_TEST(Read_file3) {
    std::string                file = GET_RESSOURCES_PATH("uai/BNUAIReader_file3.uai");
    gum::BayesNet< double >*   net  = new gum::BayesNet< double >();
    gum::UAIBNReader< double > reader(net, file);

    gum::Size nbErr = 0;
    GUM_CHECK_ASSERT_THROWS_NOTHING(nbErr = reader.proceed());
    CHECK_EQ(nbErr, static_cast< gum::Size >(0));
    CHECK_NE(net, nullptr);

    if (net != nullptr) {
      gum::HashTable< std::string, gum::NodeId > idMap;

      for (const auto node: net->nodes())
        idMap.insert(net->variable(node).name(), node);

      const gum::DiscreteVariable& var_1 = net->variable(idMap["4"]);

      CHECK_EQ(var_1.name(), "4");

      CHECK_EQ(var_1.domainSize(), static_cast< gum::Size >(2));

      CHECK_EQ(var_1.label(0), "0");

      CHECK_EQ(var_1.label(1), "1");

      const gum::Tensor< double >& proba_1 = net->cpt(idMap["4"]);

      CHECK_EQ(proba_1.domainSize(), static_cast< gum::Size >(2));

      gum::Instantiation inst_1(proba_1);

      inst_1.setFirst();

      CHECK((proba_1[inst_1]) == doctest::Approx(0.2).epsilon(0.001));

      inst_1.setLast();

      CHECK((proba_1[inst_1]) == doctest::Approx(0.8).epsilon(0.001));

      const gum::DiscreteVariable& var_2 = net->variable(idMap["2"]);

      CHECK_EQ(var_2.name(), "2");

      CHECK_EQ(var_2.domainSize(), static_cast< gum::Size >(2));

      CHECK_EQ(var_2.label(0), "0");

      CHECK_EQ(var_2.label(1), "1");

      const gum::Tensor< double >& proba_2 = net->cpt(idMap["2"]);

      CHECK_EQ(proba_2.domainSize(), static_cast< gum::Size >(2));

      gum::Instantiation inst_2(proba_2);

      inst_2.setFirst();

      CHECK((proba_2[inst_2]) == doctest::Approx(0.3).epsilon(0.001));

      inst_2.setLast();

      CHECK((proba_2[inst_2]) == doctest::Approx(0.7).epsilon(0.001));

      const gum::DiscreteVariable& var_3 = net->variable(idMap["0"]);

      CHECK_EQ(var_3.name(), "0");

      CHECK_EQ(var_3.domainSize(), static_cast< gum::Size >(2));

      CHECK_EQ(var_3.label(0), "0");

      CHECK_EQ(var_3.label(1), "1");

      CHECK(net->dag().existsArc(idMap["4"], idMap["0"]));

      const gum::Tensor< double >& proba_3 = net->cpt(idMap["0"]);

      CHECK_EQ(proba_3.domainSize(), static_cast< gum::Size >(4));

      gum::Instantiation inst_3(proba_3);

      inst_3.chgVal(var_1, 0);

      inst_3.chgVal(var_3, 0);

      CHECK((proba_3[inst_3]) == doctest::Approx(0.1).epsilon(0.001));

      inst_3.chgVal(var_3, 1);

      CHECK((proba_3[inst_3]) == doctest::Approx(0.9).epsilon(0.001));

      inst_3.chgVal(var_1, 1);

      inst_3.chgVal(var_3, 0);

      CHECK((proba_3[inst_3]) == doctest::Approx(0.9).epsilon(0.001));

      inst_3.chgVal(var_3, 1);

      CHECK((proba_3[inst_3]) == doctest::Approx(0.1).epsilon(0.001));

      const gum::DiscreteVariable& var_4 = net->variable(idMap["3"]);

      CHECK_EQ(var_4.name(), "3");

      CHECK_EQ(var_4.domainSize(), static_cast< gum::Size >(2));

      CHECK_EQ(var_4.label(0), "0");

      CHECK_EQ(var_4.label(1), "1");

      CHECK(net->dag().existsArc(idMap["4"], idMap["3"]));

      CHECK(net->dag().existsArc(idMap["2"], idMap["3"]));

      const gum::Tensor< double >& proba_4 = net->cpt(idMap["3"]);

      CHECK_EQ(proba_4.domainSize(), static_cast< gum::Size >(8));

      gum::Instantiation inst_4(proba_4);

      inst_4.chgVal(var_1, 0);

      inst_4.chgVal(var_2, 0);

      inst_4.chgVal(var_4, 0);

      CHECK((proba_4[inst_4]) == doctest::Approx(0.4).epsilon(0.001));

      inst_4.chgVal(var_4, 1);

      CHECK((proba_4[inst_4]) == doctest::Approx(0.6).epsilon(0.001));

      inst_4.chgVal(var_1, 1);

      inst_4.chgVal(var_2, 0);

      inst_4.chgVal(var_4, 0);

      CHECK((proba_4[inst_4]) == doctest::Approx(0.5).epsilon(0.001));

      inst_4.chgVal(var_4, 1);

      CHECK((proba_4[inst_4]) == doctest::Approx(0.5).epsilon(0.001));

      inst_4.chgVal(var_1, 0);

      inst_4.chgVal(var_2, 1);

      inst_4.chgVal(var_4, 0);

      CHECK((proba_4[inst_4]) == doctest::Approx(0.5).epsilon(0.001));

      inst_4.chgVal(var_4, 1);

      CHECK((proba_4[inst_4]) == doctest::Approx(0.5).epsilon(0.001));

      inst_4.chgVal(var_1, 1);

      inst_4.chgVal(var_2, 1);

      inst_4.chgVal(var_4, 0);

      CHECK_EQ(proba_4[inst_4], 1);

      inst_4.chgVal(var_4, 1);

      CHECK_EQ(proba_4[inst_4], 0);

      const gum::DiscreteVariable& var_5 = net->variable(idMap["1"]);

      CHECK_EQ(var_5.name(), "1");

      CHECK_EQ(var_5.domainSize(), static_cast< gum::Size >(3));

      CHECK_EQ(var_5.label(0), "0");

      CHECK_EQ(var_5.label(1), "1");

      CHECK_EQ(var_5.label(2), "2");

      CHECK(net->dag().existsArc(idMap["2"], idMap["1"]));

      CHECK(net->dag().existsArc(idMap["0"], idMap["1"]));

      const gum::Tensor< double >& proba_5 = net->cpt(idMap["1"]);

      CHECK_EQ(proba_5.domainSize(), static_cast< gum::Size >(12));

      gum::Instantiation inst_5(proba_5);

      inst_5.chgVal(var_3, 0);

      inst_5.chgVal(var_2, 0);

      inst_5.chgVal(var_5, 0);

      CHECK((proba_5[inst_5]) == doctest::Approx(0.3).epsilon(0.001));

      inst_5.chgVal(var_5, 1);

      CHECK((proba_5[inst_5]) == doctest::Approx(0.6).epsilon(0.001));

      inst_5.chgVal(var_5, 2);

      CHECK((proba_5[inst_5]) == doctest::Approx(0.1).epsilon(0.001));

      inst_5.chgVal(var_2, 0);

      inst_5.chgVal(var_3, 1);

      inst_5.chgVal(var_5, 0);

      CHECK((proba_5[inst_5]) == doctest::Approx(0.5).epsilon(0.001));

      inst_5.chgVal(var_5, 1);

      CHECK((proba_5[inst_5]) == doctest::Approx(0.5).epsilon(0.001));

      inst_5.chgVal(var_5, 2);

      CHECK((proba_5[inst_5]) == doctest::Approx(0.0).epsilon(0.001));

      inst_5.chgVal(var_2, 1);

      inst_5.chgVal(var_3, 0);

      inst_5.chgVal(var_5, 0);

      CHECK((proba_5[inst_5]) == doctest::Approx(0.4).epsilon(0.001));

      inst_5.chgVal(var_5, 1);

      CHECK((proba_5[inst_5]) == doctest::Approx(0.6).epsilon(0.001));

      inst_5.chgVal(var_5, 2);

      CHECK((proba_5[inst_5]) == doctest::Approx(0.0).epsilon(0.001));

      inst_5.chgVal(var_2, 1);

      inst_5.chgVal(var_3, 1);

      inst_5.chgVal(var_5, 0);

      CHECK((proba_5[inst_5]) == doctest::Approx(0.5).epsilon(0.001));

      inst_5.chgVal(var_5, 1);

      CHECK((proba_5[inst_5]) == doctest::Approx(0.5).epsilon(0.001));

      inst_5.chgVal(var_5, 2);

      CHECK_EQ(proba_5[inst_5], 0);

      const gum::DiscreteVariable& var_6 = net->variable(idMap["5"]);

      CHECK_EQ(var_6.name(), "5");

      CHECK_EQ(var_6.domainSize(), static_cast< gum::Size >(2));

      CHECK_EQ(var_6.label(0), "0");

      CHECK_EQ(var_6.label(1), "1");

      CHECK(net->dag().existsArc(idMap["4"], idMap["5"]));

      CHECK(net->dag().existsArc(idMap["1"], idMap["5"]));

      const gum::Tensor< double >& proba_6 = net->cpt(idMap["5"]);

      CHECK_EQ(proba_6.domainSize(), static_cast< gum::Size >(12));

      gum::Instantiation inst_6(proba_6);

      inst_6.chgVal(var_6, 0);

      inst_6.chgVal(var_1, 0);

      inst_6.chgVal(var_5, 0);

      CHECK((proba_6[inst_6]) == doctest::Approx(0.1).epsilon(0.001));

      inst_6.chgVal(var_5, 1);

      CHECK((proba_6[inst_6]) == doctest::Approx(0.2).epsilon(0.001));

      inst_6.chgVal(var_5, 2);

      CHECK((proba_6[inst_6]) == doctest::Approx(0.3).epsilon(0.001));

      inst_6.chgVal(var_1, 1);

      inst_6.chgVal(var_5, 0);

      CHECK((proba_6[inst_6]) == doctest::Approx(0.4).epsilon(0.001));

      inst_6.chgVal(var_5, 1);

      CHECK((proba_6[inst_6]) == doctest::Approx(0.5).epsilon(0.001));

      inst_6.chgVal(var_5, 2);

      CHECK((proba_6[inst_6]) == doctest::Approx(0.6).epsilon(0.001));

      inst_6.chgVal(var_6, 1);

      inst_6.chgVal(var_1, 0);

      inst_6.chgVal(var_5, 0);

      CHECK((proba_6[inst_6]) == doctest::Approx(0.7).epsilon(0.001));

      inst_6.chgVal(var_5, 1);

      CHECK((proba_6[inst_6]) == doctest::Approx(0.8).epsilon(0.001));

      inst_6.chgVal(var_5, 2);

      CHECK((proba_6[inst_6]) == doctest::Approx(0.9).epsilon(0.001));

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

  GUM_TEST(DogRead) {
    std::string                file = GET_RESSOURCES_PATH("uai/dog.uai");
    gum::BayesNet< double >    net;
    gum::UAIBNReader< double > reader(&net, file);

    gum::Size nbErr = 0;
    GUM_CHECK_ASSERT_THROWS_NOTHING(nbErr = reader.proceed());
    CHECK_EQ(nbErr, static_cast< gum::Size >(0));
  }

  GUM_TEST(AsiaRead) {
    std::string                file = GET_RESSOURCES_PATH("uai/asia.uai");
    gum::BayesNet< double >    net;
    gum::UAIBNReader< double > reader(&net, file);

    gum::Size nbErr = 0;
    GUM_CHECK_ASSERT_THROWS_NOTHING(nbErr = reader.proceed());
    CHECK_EQ(nbErr, static_cast< gum::Size >(0));
  }

  GUM_TEST(OneStateVariableIsRefused) {
    // a random variable needs at least 2 states: the error names the variable
    gum::BayesNet< double >    net;
    gum::UAIBNReader< double > reader(&net, GET_RESSOURCES_PATH("uai/oneStateVariable.uai"));
    // the fatal error is counted once and nothing is printed
    CHECK_EQ(reader.proceed(), static_cast< gum::Size >(1));
    CHECK_EQ(reader.errors(), static_cast< gum::Size >(1));
    bool found = false;
    for (gum::Idx i = 0; i < reader.errors() + reader.warnings(); ++i)
      if (reader.errMsg(i).find("Number of modalities should be at least 2") != std::string::npos)
        found = true;
    CHECK(found);
  }

  // the reader on a UAI file given as a string: the number of errors and the first message
  static std::pair< gum::Size, std::string > readUAIString(gum::BayesNet< double >& net,
                                                           const std::string&       name,
                                                           const std::string&       text) {
    const std::string file = GET_RESSOURCES_PATH("outputs/" + name + ".uai");
    {
      std::ofstream out(file);
      out << text;
    }
    gum::UAIBNReader< double > reader(&net, file);
    const auto                 nbErr = reader.proceed();
    return {nbErr, reader.errors() > 0 ? reader.errMsg(0) : std::string()};
  }

  GUM_TEST(TheLastVariableOfAScopeVariesFastest) {
    // UAI format: "3 0 1 2" is P(2 | 0, 1); in its table, 2 varies fastest, then 1, then 0
    gum::BayesNet< double > net;
    const auto [nbErr, msg] = readUAIString(net,
                                            "uai_two_parents",
                                            "BAYES\n3\n2 2 2\n3\n1 0\n1 1\n3 0 1 2\n\n"
                                            "2\n0.5 0.5\n\n2\n0.5 0.5\n\n"
                                            "8\n0.1 0.9\n0.2 0.8\n0.3 0.7\n0.4 0.6\n");
    CHECK_EQ(nbErr, gum::Size(0));
    gum::Instantiation inst(net.cpt("2"));
    for (gum::Idx a = 0; a < 2; ++a)
      for (gum::Idx b = 0; b < 2; ++b) {
        inst.chgVal(net.variable("0"), a);
        inst.chgVal(net.variable("1"), b);
        inst.chgVal(net.variable("2"), 0);
        CHECK(net.cpt("2")[inst] == doctest::Approx(0.1 * double(1 + 2 * a + b)));
      }
  }

  GUM_TEST(TheFunctionsFollowTheOrderOfThePreamble) {
    // the CPT of the node 1 is given before the one of the node 0
    gum::BayesNet< double > net;
    const auto [nbErr, msg]
        = readUAIString(net,
                        "uai_reversed",
                        "BAYES\n2\n2 2\n2\n2 0 1\n1 0\n\n4\n0.9 0.1\n0.3 0.7\n\n2\n0.2 0.8\n");
    CHECK_EQ(nbErr, gum::Size(0));
    CHECK(net.cpt("0").max() == doctest::Approx(0.8));
    CHECK(net.dag().existsArc(net.idFromName("0"), net.idFromName("1")));
    gum::Instantiation inst(net.cpt("1"));
    inst.chgVal(net.variable("0"), 1);
    inst.chgVal(net.variable("1"), 1);
    CHECK(net.cpt("1")[inst] == doctest::Approx(0.7));
  }

  GUM_TEST(AnInvalidPreambleIsOneFatalError) {
    const std::string head = "BAYES\n2\n2 2\n2\n";
    const std::string tail = "\n2\n0.5 0.5\n\n4\n0.5 0.5\n0.5 0.5\n";
    for (const auto& [name, preamble, message]:
         {std::tuple< std::string, std::string, std::string >{"uai_bad_parent",
                                                              "1 0\n2 5 1\n",
                                                              "Not enough variables"},
          {"uai_bad_node", "1 0\n2 0 7\n", "Not enough variables"},
          {"uai_no_variable", "1 0\n0 0 1\n", "0 is not possible here"},
          {"uai_twice", "1 0\n1 0\n", "Parents already defined"}}) {
      gum::BayesNet< double > net;
      const auto [nbErr, msg] = readUAIString(net, name, head + preamble + tail);
      CHECK_EQ(nbErr, gum::Size(1));
      CHECK_NE(msg.find(message), std::string::npos);
    }
  }
}   // namespace gum_tests
