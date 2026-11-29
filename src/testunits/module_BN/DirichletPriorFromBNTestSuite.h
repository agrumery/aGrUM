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

#include <agrum/base/database/DBTranslator4LabelizedVariable.h>
#include <agrum/base/database/DBTranslatorSet.h>
#include <agrum/base/stattests/recordCounter.h>
#include <agrum/BN/learning/priors/DirichletPriorFromBN.h>

#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

namespace gum_tests {

  struct DirichletPriorFromBNTestSuite {
    protected:
    static void _test_prior_(gum::learning::DirichletPriorFromBN< double >& prior) {
      prior.setWeight(100.0);
      CHECK_EQ(prior.weight(), 100.0);

      CHECK_EQ(prior.getType(), gum::learning::PriorType::DirichletPriorType);

      gum::NodeId                node0 = 0;
      std::vector< gum::NodeId > cond_empty;

      gum::learning::IdCondSet idset1(node0, cond_empty);   // #3,#0
      std::vector< double >    vect(3, 10.0);
      prior.addJointPseudoCount(idset1, vect);
      CHECK(fabs((vect[0]) - (43.33333)) < 1e-5);           // 10 + 0.3333*100
      CHECK(fabs((vect[1]) - (43.33333)) < 1e-5);
      CHECK(fabs((vect[2]) - (43.33333)) < 1e-5);

      gum::NodeId              node1 = 1;                                // B
      gum::learning::IdCondSet idset2(node0, node1, cond_empty, true);   // #9,#0

      vect.clear();
      vect.resize(9, 1.0);
      std::fill(vect.begin(), vect.end(), 1.0);
      prior.setWeight(100.0);
      prior.addJointPseudoCount(idset2, vect);

      CHECK(fabs((vect[0]) - (7.66666)) < 1e-5);   // 1 + 100 * 0.333 * 0.2
      CHECK(fabs((vect[1]) - (7.66666)) < 1e-5);
      CHECK(fabs((vect[2]) - (7.66666)) < 1e-5);
      CHECK(fabs((vect[3]) - (11.0)) < 1e-5);
      CHECK(fabs((vect[4]) - (11.0)) < 1e-5);
      CHECK(fabs((vect[5]) - (11.0)) < 1e-5);
      CHECK(fabs((vect[6]) - (17.66666)) < 1e-5);
      CHECK(fabs((vect[7]) - (17.66666)) < 1e-5);
      CHECK(fabs((vect[8]) - (17.666666)) < 1e-5);

      vect.clear();
      vect.resize(1, 1.0);
      std::fill(vect.begin(), vect.end(), 1.0);
      prior.addConditioningPseudoCount(idset1, vect);
      CHECK(fabs((vect[0]) - (1 + prior.weight())) < 1e-5);

      vect.clear();
      vect.resize(3, 1.0);
      std::fill(vect.begin(), vect.end(), 1.0);
      prior.addJointPseudoCount(idset1, vect);
      CHECK(fabs((vect[0]) - (34.33333)) < 1e-5);   // 1 + 0.3333*100
      CHECK(fabs((vect[1]) - (34.33333)) < 1e-5);
      CHECK(fabs((vect[2]) - (34.33333)) < 1e-5);

      gum::NodeId                node3 = 3;
      std::vector< gum::NodeId > cond1{node3};
      gum::learning::IdCondSet   idset3(node0, cond1, true);   // #9,#0

      vect.clear();
      vect.resize(9, 1.0);
      std::fill(vect.begin(), vect.end(), 1.0);
      prior.addJointPseudoCount(idset3, vect);
      CHECK(fabs((vect[0]) - (12.11111)) < 1e-5);   // 1+100* (1/3) * (1/3)
      CHECK(fabs((vect[1]) - (12.11111)) < 1e-5);
      CHECK(fabs((vect[2]) - (12.11111)) < 1e-5);
      CHECK(fabs((vect[3]) - (12.11111)) < 1e-5);
      CHECK(fabs((vect[4]) - (12.11111)) < 1e-5);
      CHECK(fabs((vect[5]) - (12.11111)) < 1e-5);
      CHECK(fabs((vect[6]) - (12.11111)) < 1e-5);
      CHECK(fabs((vect[7]) - (12.11111)) < 1e-5);
      CHECK(fabs((vect[8]) - (12.11111)) < 1e-5);

      vect.clear();
      vect.resize(3, 100.0);
      std::fill(vect.begin(), vect.end(), 100.0);
      prior.addConditioningPseudoCount(idset3, vect);
      CHECK(fabs((vect[0]) - (133.33333)) < 1e-5);   // 100 + 100*(1/3)
      CHECK(fabs((vect[1]) - (133.33333)) < 1e-5);
      CHECK(fabs((vect[2]) - (133.33333)) < 1e-5);

      gum::NodeId              node4 = 2;                    // C
      gum::learning::IdCondSet idset4(node4, cond1, true);   // C|D
      prior.setWeight(100.0);
      vect.resize(6, 1);
      std::fill(vect.begin(), vect.end(), 1.0);
      prior.addJointPseudoCount(idset4, vect);
      CHECK(fabs((vect[0]) - (4.33333)) < 1e-5);    // 1+ 100 * 1/3 * 0.1
      CHECK(fabs((vect[1]) - (31.0)) < 1e-5);       // 1+ 100 * 1/3 * 0.9
      CHECK(fabs((vect[2]) - (11.0)) < 1e-5);       // 1+ 100 * 1/3 * 0.3
      CHECK(fabs((vect[3]) - (24.33333)) < 1e-5);   // 1+ 100 * 1/3 * 0.7
      CHECK(fabs((vect[4]) - (17.66666)) < 1e-5);   // 1+ 100 * 1/3 * 0.5
      CHECK(fabs((vect[5]) - (17.66666)) < 1e-5);   // 1+ 100 * 1/3 * 0.5

      vect.resize(3, 1);
      std::fill(vect.begin(), vect.end(), 1.0);
      prior.addConditioningPseudoCount(idset4, vect);
      CHECK(fabs((vect[0]) - (34.33333)) < 1e-5);              // 1+ 100 * 1/3
      CHECK(fabs((vect[1]) - (34.33333)) < 1e-5);              // 1+ 100 * 1/3
      CHECK(fabs((vect[2]) - (34.33333)) < 1e-5);              // 1+ 100 * 1/3

      std::vector< gum::NodeId > cond2{node3, node1};
      gum::learning::IdCondSet   idset5(node4, cond2, true);   // C|D,B = C|D
      prior.setWeight(100.0);
      vect.resize(18, 1);
      std::fill(vect.begin(), vect.end(), 1.0);
      prior.addJointPseudoCount(idset5, vect);

      CHECK(fabs((vect[0]) - (1.0 + (100.0 * 1.0 / 3.0 * 0.1 * 0.2))) < 1e-5);
      CHECK(fabs((vect[1]) - (1.0 + (100.0 * 1.0 / 3.0 * 0.9 * 0.2))) < 1e-5);
      CHECK(fabs((vect[2]) - (1.0 + (100.0 * 1.0 / 3.0 * 0.3 * 0.2))) < 1e-5);
      CHECK(fabs((vect[3]) - (1.0 + (100.0 * 1.0 / 3.0 * 0.7 * 0.2))) < 1e-5);
      CHECK(fabs((vect[4]) - (1.0 + (100.0 * 1.0 / 3.0 * 0.5 * 0.2))) < 1e-5);
      CHECK(fabs((vect[5]) - (1.0 + (100.0 * 1.0 / 3.0 * 0.5 * 0.2))) < 1e-5);
      CHECK(fabs((vect[6]) - (1.0 + (100.0 * 1.0 / 3.0 * 0.1 * 0.3))) < 1e-5);
      CHECK(fabs((vect[7]) - (1.0 + (100.0 * 1.0 / 3.0 * 0.9 * 0.3))) < 1e-5);
      CHECK(fabs((vect[8]) - (1.0 + (100.0 * 1.0 / 3.0 * 0.3 * 0.3))) < 1e-5);
      CHECK(fabs((vect[9]) - (1.0 + (100.0 * 1.0 / 3.0 * 0.7 * 0.3))) < 1e-5);
      CHECK(fabs((vect[10]) - (1.0 + (100.0 * 1.0 / 3.0 * 0.5 * 0.3))) < 1e-5);
      CHECK(fabs((vect[11]) - (1.0 + (100.0 * 1.0 / 3.0 * 0.5 * 0.3))) < 1e-5);
      CHECK(fabs((vect[12]) - (1.0 + (100.0 * 1.0 / 3.0 * 0.1 * 0.5))) < 1e-5);
      CHECK(fabs((vect[13]) - (1.0 + (100.0 * 1.0 / 3.0 * 0.9 * 0.5))) < 1e-5);
      CHECK(fabs((vect[14]) - (1.0 + (100.0 * 1.0 / 3.0 * 0.3 * 0.5))) < 1e-5);
      CHECK(fabs((vect[15]) - (1.0 + (100.0 * 1.0 / 3.0 * 0.7 * 0.5))) < 1e-5);
      CHECK(fabs((vect[16]) - (1.0 + (100.0 * 1.0 / 3.0 * 0.5 * 0.5))) < 1e-5);
      CHECK(fabs((vect[17]) - (1.0 + (100.0 * 1.0 / 3.0 * 0.5 * 0.5))) < 1e-5);

      vect.resize(9, 1);
      std::fill(vect.begin(), vect.end(), 1.0);
      prior.setWeight(100.0);
      prior.addConditioningPseudoCount(idset5, vect);
      CHECK(fabs((vect[0]) - (1.0 + (100.0 * 1.0 / 3.0 * 0.2))) < 1e-5);
      CHECK(fabs((vect[1]) - (1.0 + (100.0 * 1.0 / 3.0 * 0.2))) < 1e-5);
      CHECK(fabs((vect[2]) - (1.0 + (100.0 * 1.0 / 3.0 * 0.2))) < 1e-5);
      CHECK(fabs((vect[3]) - (1.0 + (100.0 * 1.0 / 3.0 * 0.3))) < 1e-5);
      CHECK(fabs((vect[4]) - (1.0 + (100.0 * 1.0 / 3.0 * 0.3))) < 1e-5);
      CHECK(fabs((vect[5]) - (1.0 + (100.0 * 1.0 / 3.0 * 0.3))) < 1e-5);
      CHECK(fabs((vect[6]) - (1.0 + (100.0 * 1.0 / 3.0 * 0.5))) < 1e-5);
      CHECK(fabs((vect[7]) - (1.0 + (100.0 * 1.0 / 3.0 * 0.5))) < 1e-5);
      CHECK(fabs((vect[8]) - (1.0 + (100.0 * 1.0 / 3.0 * 0.5))) < 1e-5);
    }   // namespace gum_tests

    public:
  };

  GUM_TEST(1) {
    std::vector< std::string > names{"A", "B", "C", "D", "E", "F"};
    gum::BayesNet< double >    bn
        = gum::BayesNet< double >::fastPrototype("A[3];B[3];C<-D[3];E[3];F[3]");
    for (const auto& nom: names)
      bn.cpt(nom).fillWith(1).normalizeAsCPT();
    bn.cpt("B").fillWith({0.2, 0.3, 0.5});
    bn.cpt("C").fillWith({0.1, 0.9, 0.3, 0.7, 0.5, 0.5});

    gum::LabelizedVariable var("X1", "", 0);
    var.addLabel("0");
    var.addLabel("1");
    var.addLabel("2");

    // create the translator set
    gum::learning::DBTranslatorSet trans_set;
    {
      const std::vector< std::string >              miss;
      gum::learning::DBTranslator4LabelizedVariable translator(var, miss);

      for (auto i = std::size_t(0); i < names.size(); ++i) {
        translator.setVariableName(names[i]);
        trans_set.insertTranslator(translator, i);
      }
    }

    // create the (useless) database
    gum::learning::DatabaseTable database(trans_set);
    database.insertRow({"0", "1", "0", "2", "1", "1"});
    database.insertRow({"1", "2", "0", "1", "2", "2"});
    database.insertRow({"2", "1", "0", "1", "1", "0"});
    database.insertRow({"1", "0", "0", "0", "0", "0"});
    database.insertRow({"0", "0", "0", "1", "1", "1"});

    gum::learning::DirichletPriorFromBN< double > prior(database, &bn);
    CHECK_EQ(prior.weight(), 1.0);
    _test_prior_(prior);

    gum::learning::DirichletPriorFromBN prior2(prior);
    CHECK_EQ(prior2.weight(), 100.0);
    _test_prior_(prior2);

    gum::learning::DirichletPriorFromBN prior3(std::move(prior2));
    CHECK_EQ(prior3.weight(), 100.0);
    _test_prior_(prior3);

    gum::learning::DirichletPriorFromBN< double >* prior4 = prior3.clone();
    CHECK_EQ(prior4->weight(), 100.0);
    _test_prior_(*prior4);
    delete (prior4);

    // a new weight applies to the pseudo-counts already computed
    prior.setWeight(10.0);
    gum::learning::IdCondSet idset(0, 1, std::vector< gum::NodeId >(), true);
    std::vector< double >    vect(9, 1.0);
    prior.addJointPseudoCount(idset, vect);
    CHECK(fabs(vect[0] - (1.0 + (10.0 / 3.0 * 0.2))) < 1e-5);
    CHECK(fabs(vect[8] - (1.0 + (10.0 / 3.0 * 0.5))) < 1e-5);
  }


} /* namespace gum_tests */
