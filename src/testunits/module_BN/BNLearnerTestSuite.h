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


// floating point env
#include <algorithm>
#include <atomic>
#include <cfenv>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>
#include <string>
#include <thread>
#include <vector>

#include <agrum/base/core/approximations/approximationSchemeListener.h>
#include <agrum/base/core/threads/threadExecutor.h>
#include <agrum/base/database/DBInitializerFromColumns.h>
#include <agrum/base/graphs/algorithms/orientation.h>
#include <agrum/base/graphs/CPDAG.h>
#include <agrum/base/variables/allDiscreteVariables.h>
#include <agrum/BN/database/BNDatabaseGenerator.h>
#include <agrum/BN/learning/BNLearner.h>

#include <testunits/gumtest/AgrumApproximationUtils.h>
#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

namespace gum_tests {
  class aSimpleBNLeanerListener: public gum::ApproximationSchemeListener {
    protected:
    gum::Size   _nbr_  = 0;
    std::string _mess_ = "";

    public:
    using gum::ApproximationSchemeListener::ApproximationSchemeListener;

    void whenProgress(const void* buffer, const gum::Size a, const double b, const double c) final {
      _nbr_++;
    }

    void whenStop(const void* buffer, std::string_view s) final { _mess_ = s; }

    gum::Size getNbr() { return _nbr_; }

    std::string getMess() { return _mess_; }
  };

  struct BNLearnerTestSuite {
    public:
    // namespace gum_tests


    // WARNING: this test is commented on purpose: you need a running database
    // with a table filled with the content of the asia.csv file. You will also
    // need a proper odbc configuration (under linux and macos you'll need
    // unixodbc and specific database odbc drivers).


    protected:
    static void _test_dirichlet(const gum::BayesNet< double >& model) {
      gum::learning::BNLearner all(GET_RESSOURCES_PATH("dirichlet/dirichlet.csv"), model);
      all.useNoPrior();
      auto full = all.learnParameters(model.internalDag(), true);

      const std::vector< std::string > parts = {GET_RESSOURCES_PATH("dirichlet/dir_part1.csv"),
                                                GET_RESSOURCES_PATH("dirichlet/dir_part2.csv"),
                                                GET_RESSOURCES_PATH("dirichlet/dir_part3.csv"),
                                                GET_RESSOURCES_PATH("dirichlet/dir_part4.csv")};

      gum::Size               nb_elt = 0;
      gum::BayesNet< double > partial;
      for (auto num_part = gum::Size(0); num_part < parts.size(); num_part++) {
        gum::learning::BNLearner learner(parts[num_part], model);
        if (num_part == 0) {
          // first part
          learner.useNoPrior();
        } else {
          // other parts, using partial(i-1) as prior
          learner.useDirichletPrior(partial, double(nb_elt));
        }
        partial = learner.learnParameters(model.internalDag(), true);
        nb_elt += learner.nbRows();
      }

      for (const auto& node: full.nodes()) {
        GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS(
            full.cpt(node),
            gum::Tensor(full.cpt(node)).fillWith(partial.cpt(node)));
      }
    }

    public:
  };   // class BNLearnerTestSuite

  GUM_TEST(_moveConstructor) {
    gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia3.csv"));
    learner.useGreedyHillClimbing();
    const auto dag = gum::learning::BNLearner< double >(learner).learnDAG();

    gum::learning::BNLearner< double > moved(std::move(learner));
    CHECK_EQ(moved.nbRows(), gum::Size(934));
    CHECK_EQ(moved.nbCols(), gum::Size(8));
    CHECK_EQ(moved.learnDAG(), dag);
  }

  GUM_TEST(_asia) {
    gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia3.csv"));

    learner.useLocalSearchWithTabuList(100, 1);
    learner.setMaxIndegree(10);
    learner.useScoreLog2Likelihood();

    GUM_CHECK_ASSERT_THROWS_NOTHING(learner.useScoreBD());
    CHECK_NE("", learner.checkScorePriorCompatibility());
    GUM_CHECK_ASSERT_THROWS_NOTHING(learner.useScoreBDeu());
    CHECK_EQ("", learner.checkScorePriorCompatibility());
    learner.useScoreLog2Likelihood();

    learner.useK2(std::vector< gum::NodeId >{1, 5, 2, 6, 0, 3, 4, 7});
    // learner.addForbiddenArc ( gum::Arc (4,3) );
    // learner.addForbiddenArc ( gum::Arc (5,1) );
    // learner.addForbiddenArc ( gum::Arc (5,7) );

    // learner.addMandatoryArc ( gum::Arc ( learner.nodeId ( "bronchitis" ),
    //                                      learner.nodeId ( "lung_cancer" )
    //                                      ) );

    learner.addMandatoryArc("bronchitis", "lung_cancer");

    learner.useSmoothingPrior();
    // learner.useDirichletPrior (  GET_RESSOURCES_PATH( "asia.csv" ) );

    gum::NodeProperty< gum::Size > slice_order{
        std::make_pair(gum::NodeId(0), static_cast< gum::Size >(1)),
        std::make_pair(gum::NodeId(3), static_cast< gum::Size >(0)),
        std::make_pair(gum::NodeId(1), static_cast< gum::Size >(0))};
    learner.setSliceOrder(slice_order);

    const std::vector< std::string >& names = learner.names();
    CHECK(!names.empty());

    try {
      gum::BayesNet< double > bn = learner.learnBN();
      CHECK_EQ(bn.internalDag().arcs().size(), static_cast< gum::Size >(9));
    } catch (gum::Exception& e) { GUM_SHOWERROR(e) }

    learner.setDatabaseWeight(10.0);
    const auto&  db     = learner.database();
    const double weight = 10.0 / double(db.nbRows());
    for (const auto& row: db) {
      CHECK_EQ(row.weight(), weight);
    }
    CHECK((learner.databaseWeight()) == doctest::Approx(10.0).epsilon(1e-4));

    const std::size_t nbr = db.nbRows();
    for (auto i = std::size_t(0); i < nbr; ++i) {
      if (i % 2) learner.setRecordWeight(i, 2.0);
    }

    auto index = std::size_t(0);
    for (const auto& row: db) {
      if (index % 2) {
        CHECK_EQ(row.weight(), 2.0);
        CHECK_EQ(learner.recordWeight(index), 2.0);
      } else {
        CHECK_EQ(row.weight(), 10.0);
        CHECK_EQ(learner.recordWeight(index), 10.0);
      }
      ++index;
    }
  }

  GUM_TEST(_induceTypes) {
    {
      gum::learning::BNLearner< double > learner1(GET_RESSOURCES_PATH("csv/asia.csv"));
      learner1.useScoreBDeu();
      learner1.useNoPrior();
      gum::BayesNet< double > bn1 = learner1.learnBN();

      gum::learning::BNLearner< double > learner2(GET_RESSOURCES_PATH("csv/asia.csv"), {"?"}, true);
      for (const auto trans2: learner2.database().translatorSet().translators()) {
        const auto& var2 = trans2->variable();
        CHECK(((var2->varType() == gum::VarType::RANGE)
               || (var2->varType() == gum::VarType::INTEGER)));
      }
      learner2.useScoreBDeu();
      learner2.useNoPrior();
      gum::BayesNet< double > bn2 = learner2.learnBN();

      CHECK_EQ(bn1.internalDag(), bn2.internalDag());
    }

    {
      gum::learning::BNLearner< double > learner1(GET_RESSOURCES_PATH("csv/alarm.csv"));
      learner1.useScoreBDeu();
      learner1.useNoPrior();
      gum::BayesNet< double > bn1 = learner1.learnBN();

      gum::learning::BNLearner< double > learner2(GET_RESSOURCES_PATH("csv/alarm.csv"),
                                                  {"?"},
                                                  true);

      for (const auto trans2: learner2.database().translatorSet().translators()) {
        const auto& var2 = trans2->variable();
        CHECK(((var2->varType() == gum::VarType::RANGE)
               || (var2->varType() == gum::VarType::INTEGER)));
      }

      learner2.useScoreBDeu();
      learner2.useNoPrior();
      gum::BayesNet< double > bn2 = learner2.learnBN();

      CHECK_EQ(bn1.internalDag(), bn2.internalDag());
    }

    {
      auto bn = gum::BayesNet< double >::fastPrototype("A->B<-C->D->E<-B");
      gum::learning::BNDatabaseGenerator< double > genere(bn);
      genere.setRandomVarOrder();
      genere.drawSamples(2000);
      genere.toCSV(GET_RESSOURCES_PATH("outputs/bnlearner_dirichlet.csv"));

      auto bn2 = gum::BayesNet< double >::fastPrototype("A->B->C->D->E");
      // uniform CPTs: every label appears in the 100 rows, otherwise the induced range of a
      // variable misses labels found in the Dirichlet database and the translation throws
      for (const auto node: bn2.nodes())
        bn2.cpt(node).fillWith(1).normalizeAsCPT();
      gum::learning::BNDatabaseGenerator< double > genere2(bn2);
      genere2.drawSamples(100);
      genere2.toCSV(GET_RESSOURCES_PATH("outputs/bnlearner_database.csv"));

      gum::learning::BNLearner< double > learner1(
          GET_RESSOURCES_PATH("outputs/bnlearner_database.csv"));
      learner1.useDirichletPrior(GET_RESSOURCES_PATH("outputs/bnlearner_dirichlet.csv"), 10);
      learner1.useScoreAIC();
      gum::BayesNet< double > xbn1 = learner1.learnBN();

      gum::learning::BNLearner< double > learner2(
          GET_RESSOURCES_PATH("outputs/bnlearner_database.csv"),
          {"?"},
          true);

      for (const auto trans2: learner2.database().translatorSet().translators()) {
        const auto& var2 = trans2->variable();
        CHECK(((var2->varType() == gum::VarType::RANGE)
               || (var2->varType() == gum::VarType::INTEGER)));
      }

      learner2.useDirichletPrior(GET_RESSOURCES_PATH("outputs/bnlearner_dirichlet.csv"), 10);
      learner2.useScoreAIC();
      gum::BayesNet< double > xbn2 = learner2.learnBN();

      CHECK_EQ(xbn1.internalDag(), xbn2.internalDag());
    }
  }

  GUM_TEST(_guill) {
    CHECK_THROWS_AS(
        gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia3_withguill.csv")),
        gum::SyntaxError&);
  }

  GUM_TEST(_ranges) {
    gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia3.csv"));

    learner.useGreedyHillClimbing();
    learner.useScoreBIC();
    learner.useSmoothingPrior();

    const std::size_t k        = 5;
    const auto&       database = learner.database();
    const std::size_t dbsize   = database.nbRows();
    std::size_t       foldSize = dbsize / k;

    gum::learning::DBRowGeneratorSet    genset;
    gum::learning::DBRowGeneratorParser parser(database.handler(), genset);
    gum::learning::SmoothingPrior       prior(database);
    prior.setWeight(1);

    gum::learning::StructuralConstraintSetStatic< gum::learning::StructuralConstraintForbiddenArcs >
        invariable_constraints;
    gum::learning::StructuralConstraintSetStatic< gum::learning::StructuralConstraintDAG >
        variable_constraints;

    gum::learning::GreedyHillClimbing search;

    gum::learning::ScoreBIC         score(parser, prior);
    gum::learning::ParamEstimatorML estimator(parser, prior, score.internalPrior());
    for (std::size_t fold = 0; fold < k; fold++) {
      // create the ranges of rows over which we perform the learning
      const std::size_t unfold_deb = fold * foldSize;
      const std::size_t unfold_end = unfold_deb + foldSize;

      std::vector< std::pair< std::size_t, std::size_t > > ranges;
      if (fold == std::size_t(0)) {
        ranges.push_back(std::pair< std::size_t, std::size_t >(unfold_end, dbsize));
      } else {
        ranges.push_back(std::pair< std::size_t, std::size_t >(std::size_t(0), unfold_deb));

        if (fold != k - 1) {
          ranges.push_back(std::pair< std::size_t, std::size_t >(unfold_end, dbsize));
        }
      }

      learner.useDatabaseRanges(ranges);
      CHECK_EQ(learner.databaseRanges(), ranges);

      learner.clearDatabaseRanges();
      CHECK_NE(learner.databaseRanges(), ranges);

      learner.useCrossValidationFold(fold, k);
      CHECK_EQ(learner.databaseRanges(), ranges);

      gum::BayesNet< double > bn1 = learner.learnBN();


      score.setRanges(ranges);
      estimator.setRanges(ranges);
      gum::learning::GraphChangesSelector4DiGraph< decltype(invariable_constraints),
                                                   decltype(variable_constraints) >
                              selector(score, invariable_constraints, variable_constraints);
      gum::BayesNet< double > bn2 = search.learnBN< double >(selector, estimator);

      CHECK_EQ(bn1.internalDag(), bn2.internalDag());

      gum::Instantiation I1;
      gum::Instantiation I2;

      for (auto& name: database.variableNames()) {
        I1.add(bn1.variableFromName(name));
        I2.add(bn2.variableFromName(name));
      }

      double            LL1   = 0.0;
      double            LL2   = 0.0;
      const std::size_t nbCol = database.nbVariables();
      parser.setRange(unfold_deb, unfold_end);
      while (parser.hasRows()) {
        const gum::learning::DBRow< gum::learning::DBTranslatedValue >& row = parser.row();
        for (std::size_t i = 0; i < nbCol; ++i) {
          I1.chgVal(i, row[i].discr_val);
          I2.chgVal(i, row[i].discr_val);
        }

        LL1 += bn1.log2JointProbability(I1) * row.weight();
        LL2 += bn2.log2JointProbability(I2) * row.weight();
      }

      CHECK_EQ(LL1, LL2);
    }
  }

  GUM_TEST(_constraintMiic_PossibleEdges) {
    //[smoking , lung_cancer , bronchitis , visit_to_Asia , tuberculosis ,
    // tuberculos_or_cancer , dyspnoea , positive_XraY]
    // possible edges are not relevant
    try {
      gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia3.csv"));
      learner.useMIIC();
      learner.addPossibleEdge("visit_to_Asia", "lung_cancer");
      learner.addPossibleEdge("visit_to_Asia", "smoking");

      auto mg = learner.learnPDAG();
      CHECK_EQ(mg.sizeArcs(), static_cast< gum::Size >(0));
    } catch (gum::Exception& e) { GUM_SHOWERROR(e) }
  }

  GUM_TEST(_asia_constraintMiic_) {
    gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia.csv"));

    aSimpleBNLeanerListener listen(learner);

    learner.useGreedyHillClimbing();
    learner.useMIIC();
    learner.useMDLCorrection();

    // Constraints
    // learner.addForbiddenArc(gum::Arc(1, 5));
    learner.addForbiddenArc(gum::Arc(2, 6));
    learner.addForbiddenArc(gum::Arc(6, 2));

    learner.addMandatoryArc(gum::Arc(3, 4));

    try {
      auto mg = learner.learnPDAG();
      // CHECK(!mg.existsArc(1, 5));
      CHECK(!mg.existsEdge(2, 6));
      CHECK(!mg.existsArc(2, 6));
      CHECK(!mg.existsArc(6, 2));

      CHECK(mg.existsArc(3, 4));
    } catch (gum::Exception& e) { GUM_SHOWERROR(e) }
  }

  GUM_TEST(_census_Miic) {
    gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/Census01.csv"));

    aSimpleBNLeanerListener listen(learner);

    learner.useGreedyHillClimbing();
    learner.useMIIC();
    learner.useMDLCorrection();


    try {
      auto mg = learner.learnDAG();
    } catch (gum::Exception& e) { GUM_SHOWERROR(e) }
  }

  GUM_TEST(_alarm_constraintMiic) {
    gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/alarm.csv"));

    aSimpleBNLeanerListener listen(learner);

    learner.useGreedyHillClimbing();
    learner.useMIIC();
    learner.useNMLCorrection();

    gum::NodeProperty< gum::Size > slice_order{
        std::make_pair(gum::NodeId(34), static_cast< gum::Size >(0)),
        std::make_pair(gum::NodeId(33), static_cast< gum::Size >(0)),
        std::make_pair(gum::NodeId(29), static_cast< gum::Size >(1)),
        std::make_pair(gum::NodeId(30), static_cast< gum::Size >(1))};

    learner.setSliceOrder(slice_order);
    learner.setMaxIndegree(3);

    try {
      auto mg = learner.learnPDAG();

      gum::NodeSet nodesSet = mg.asNodeSet();
      for (auto& x: nodesSet) {
        CHECK(mg.parents(x).size() <= 3);
      }

      CHECK(!mg.existsArc(29, 33));
      CHECK(!mg.existsArc(29, 34));
      CHECK(!mg.existsArc(30, 33));
      CHECK(!mg.existsArc(30, 34));
    } catch (gum::Exception& e) { GUM_SHOWERROR(e) }
  }

  GUM_TEST(_asia_db) {
#ifdef _ODBC
    try {
      auto db = gum::learning::DatabaseFromSQL(
          "PostgreSQL",
          "lto",
          "Password2Change",
          "select smoking , lung_cancer , bronchitis , visit_to_asia , "
          "tuberculosis , tuberculos_or_cancer , dyspnoea , positive_xray "
          "from asia;");
      gum::learning::BNLearner< double > learner(db);

      learner.useLocalSearchWithTabuList(100, 1);
      learner.setMaxIndegree(10);
      learner.useScoreLog2Likelihood();

      CHECK_THROWS_AS(learner.useScoreBD(), gum::IncompatibleScorePrior);
      GUM_CHECK_ASSERT_THROWS_NOTHING(learner.useScoreBDeu());
      learner.useScoreLog2Likelihood();

      learner.useK2(std::vector< gum::NodeId >{1, 5, 2, 6, 0, 3, 4, 7});
      learner.addMandatoryArc("bronchitis", "lung_cancer");
      learner.useSmoothingPrior();

      gum::NodeProperty< unsigned int > slice_order{std::make_pair(gum::NodeId(0), 1),
                                                    std::make_pair(gum::NodeId(3), 0),
                                                    std::make_pair(gum::NodeId(1), 0)};

      const std::vector< std::string >& names = learner.names();
      CHECK(!names.empty());

      try {
        gum::BayesNet< double > bn = learner.learnBN();
        CHECK_EQ(bn.internalDag().arcs().size(), 9);
      } catch (gum::Exception& e) { GUM_SHOWERROR(e) }
    } catch (gum::Exception& e) {
      GUM_TRACE(e.errorType());
      GUM_TRACE(e.errorContent());
      GUM_TRACE(e.errorCallStack());
      FAIL("plop");
    }
#endif   // _ODBC
  }

  GUM_TEST(_asia_with_domain_sizes) {
    gum::learning::BNLearner< double > learn(GET_RESSOURCES_PATH("csv/asia3.csv"));
    const auto&                        database = learn.database();

    gum::BayesNet< double > bn;
    for (auto& name: database.variableNames()) {
      gum::LabelizedVariable var(name, name, {"false", "true", "big"});
      bn.add(var);
    }

    gum::learning::BNLearner learner(GET_RESSOURCES_PATH("csv/asia3.csv"), bn);
    learner.useScoreBIC();
    learner.useSmoothingPrior();

    gum::BayesNet< double > bn2 = learner.learnBN();
    for (auto& name: database.variableNames()) {
      CHECK_EQ(bn2.variableFromName(name).domainSize(), static_cast< gum::Size >(3));
    }
  }

  GUM_TEST(asia_with_user_modalities_string_min) {
    gum::NodeProperty< gum::Sequence< std::string > > modals;
    modals.insert(0, gum::Sequence< std::string >());
    modals[0].insert("false");
    modals[0].insert("true");
    modals[0].insert("big");

    modals.insert(2, gum::Sequence< std::string >());
    modals[2].insert("big");
    modals[2].insert("bigbig");
    modals[2].insert("true");
    modals[2].insert("bigbigbig");
    modals[2].insert("false");

    gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia3.csv"));
    // GET_RESSOURCES_PATH("csv/asia3.csv"), modals, true);

    learner.useGreedyHillClimbing();
    learner.setMaxIndegree(10);
    learner.useScoreLog2Likelihood();

    GUM_CHECK_ASSERT_THROWS_NOTHING(learner.useScoreBDeu());
    learner.useScoreLog2Likelihood();

    learner.useK2(std::vector< gum::NodeId >{1, 5, 2, 6, 0, 3, 4, 7});
    // learner.addForbiddenArc ( gum::Arc (4,3) );
    // learner.addForbiddenArc ( gum::Arc (5,1) );
    // learner.addForbiddenArc ( gum::Arc (5,7) );

    // learner.addMandatoryArc ( gum::Arc ( learner.nodeId ( "bronchitis" ),
    //                                      learner.nodeId ( "lung_cancer" )
    //                                      ) );

    learner.addMandatoryArc("bronchitis", "lung_cancer");

    learner.useSmoothingPrior();
    // learner.useDirichletPrior (  GET_RESSOURCES_PATH( "asia.csv" ) );

    gum::NodeProperty< gum::Size > slice_order{
        std::make_pair(gum::NodeId(0), static_cast< gum::Size >(1)),
        std::make_pair(gum::NodeId(3), static_cast< gum::Size >(0)),
        std::make_pair(gum::NodeId(1), static_cast< gum::Size >(0))};
    learner.setSliceOrder(slice_order);

    const std::vector< std::string >& names = learner.names();
    CHECK(!names.empty());

    try {
      gum::BayesNet< double > bn = learner.learnBN();
      CHECK_EQ(bn.variable(0).domainSize(), static_cast< gum::Size >(2));
      CHECK_EQ(bn.variable(2).domainSize(), static_cast< gum::Size >(2));
      CHECK_EQ(bn.variable(0).label(0), "false");
      CHECK_EQ(bn.variable(0).label(1), "true");
    } catch (gum::Exception& e) { GUM_SHOWERROR(e) }
  }

  GUM_TEST(_asia_with_user_modalities_string_incorrect) {
    auto bn = gum::BayesNet< double >::fastPrototype(
        "smoking{False|true|big};lung_cancer{big|bigbig|true|bigbigbig|false}");
    CHECK_THROWS_AS(
        gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia3.csv"), bn),
        gum::UnknownLabelInDatabase&);
  }

  GUM_TEST(_asia_with_user_modalities_numbers) {
    gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia.csv"));
    // learner(GET_RESSOURCES_PATH("csv/asia.csv"), modals);
    learner.useGreedyHillClimbing();
    learner.setMaxIndegree(10);
    learner.useScoreLog2Likelihood();

    GUM_CHECK_ASSERT_THROWS_NOTHING(learner.useScoreBDeu());
    learner.useScoreLog2Likelihood();

    learner.useK2(std::vector< gum::NodeId >{1, 5, 2, 6, 0, 3, 4, 7});
    learner.addForbiddenArc(gum::Arc(4, 3));
    learner.addForbiddenArc(gum::Arc(5, 1));
    learner.addForbiddenArc(gum::Arc(5, 7));

    learner.addMandatoryArc("bronchitis", "lung_cancer");

    learner.useSmoothingPrior();
    // learner.useDirichletPrior (  GET_RESSOURCES_PATH( "asia.csv" ) );

    gum::NodeProperty< gum::Size > slice_order{
        std::make_pair(gum::NodeId(0), static_cast< gum::Size >(1)),
        std::make_pair(gum::NodeId(3), static_cast< gum::Size >(0)),
        std::make_pair(gum::NodeId(1), static_cast< gum::Size >(0))};
    learner.setSliceOrder(slice_order);

    const std::vector< std::string >& names = learner.names();
    CHECK(!names.empty());

    try {
      gum::BayesNet< double > bn = learner.learnBN();
      CHECK_EQ(bn.variable(0).domainSize(), static_cast< gum::Size >(2));
      CHECK_EQ(bn.variable(2).domainSize(), static_cast< gum::Size >(2));
      CHECK_EQ(bn.variable(0).label(0), "0");
      CHECK_EQ(bn.variable(0).label(1), "1");
    } catch (gum::Exception& e) { GUM_SHOWERROR(e) }
  }

  GUM_TEST(_asia_with_user_modalities_numbers_incorrect) {
    auto bn = gum::BayesNet< double >::fastPrototype(
        "smoking{1|2|big};lung_cancer{big|bigbig|3|bigbigbig|0}");
    GUM_CHECK_ASSERT_THROWS_NOTHING(
        gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia.csv")));
    //,                   gum::UnknownLabelInDatabase&)
  }

  GUM_TEST(_asia_param) {
    gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia3.csv"));

    gum::DAG dag;

    for (unsigned int i = 0; i < 8; ++i) {
      dag.addNodeWithId(i);
    }

    for (unsigned int i = 0; i < 7; ++i) {
      dag.addArc(i, i + 1);
    }

    dag.addArc(0, 7);
    dag.addArc(2, 4);
    dag.addArc(5, 7);
    dag.addArc(3, 6);

    learner.useNoPrior();

    try {
      gum::BayesNet< double > bn = learner.learnParameters(dag);
      CHECK_EQ(bn.dim(), static_cast< gum::Size >(25));
    } catch (gum::Exception& e) { GUM_SHOWERROR(e) }
  }

  GUM_TEST(_asia_param_from_bn) {
    gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia3.csv"));

    learner.useK2(std::vector< gum::NodeId >{1, 5, 2, 6, 0, 3, 4, 7});
    gum::BayesNet< double > bn = learner.learnBN();

    try {
      gum::BayesNet< double > bn2 = learner.learnParameters(bn.internalDag());
      CHECK_EQ(bn2.internalDag().arcs().size(), bn.internalDag().arcs().size());
    } catch (gum::Exception& e) { GUM_SHOWERROR(e) }
  }

  GUM_TEST(_asia_param_float) {
    gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia3.csv"));

    gum::DAG dag;

    for (unsigned int i = 0; i < 8; ++i) {
      dag.addNodeWithId(i);
    }

    for (unsigned int i = 0; i < 7; ++i) {
      dag.addArc(i, i + 1);
    }

    dag.addArc(0, 7);
    dag.addArc(2, 4);
    dag.addArc(5, 7);
    dag.addArc(3, 6);

    learner.useNoPrior();

    try {
      gum::BayesNet< double > bn = learner.learnParameters(dag);
      CHECK_EQ(bn.dim(), static_cast< gum::Size >(25));
    } catch (gum::Exception& e) { GUM_SHOWERROR(e) }
  }

  GUM_TEST(_asia_param_from_bn_float) {
    gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia3.csv"));

    learner.useK2(std::vector< gum::NodeId >{1, 5, 2, 6, 0, 3, 4, 7});
    gum::BayesNet< double > bn = learner.learnBN();

    try {
      gum::BayesNet< double > bn2 = learner.learnParameters(bn.internalDag());
      CHECK_EQ(bn2.internalDag().arcs().size(), bn.internalDag().arcs().size());
    } catch (gum::Exception& e) { GUM_SHOWERROR(e) }
  }

  GUM_TEST(_asia_param_bn) {
    auto s = gum::fastVariable("smoking{false|true}");
    auto l = gum::fastVariable("lung_cancer{false|true}");
    auto b = gum::fastVariable("bronchitis{false|true}");
    auto v = gum::fastVariable("visit_to_Asia{false|true}");
    auto t = gum::fastVariable("tuberculosis{false|true}");
    auto o = gum::fastVariable("tuberculos_or_cancer{false|true}");
    auto d = gum::fastVariable("dyspnoea{false|true}");
    auto p = gum::fastVariable("positive_XraY{false|true}");

    gum::BayesNet< double > bn;
    gum::NodeId             ns = bn.add(*s);
    gum::NodeId             nl = bn.add(*l);
    gum::NodeId             nb = bn.add(*b);
    gum::NodeId             nv = bn.add(*v);
    gum::NodeId             nt = bn.add(*t);
    gum::NodeId             no = bn.add(*o);
    gum::NodeId             nd = bn.add(*d);
    gum::NodeId             np = bn.add(*p);

    bn.addArc(ns, nl);
    bn.addArc(ns, nb);
    bn.addArc(nl, no);
    bn.addArc(nb, nd);
    bn.addArc(nv, nt);
    bn.addArc(nt, no);
    bn.addArc(no, nd);
    bn.addArc(no, np);

    gum::learning::BNLearner learner(GET_RESSOURCES_PATH("csv/asia3.csv"), bn);

    learner.useScoreLog2Likelihood();
    learner.useSmoothingPrior();

    try {
      gum::BayesNet< double > bn2 = learner.learnParameters(bn.internalDag());
      CHECK_EQ(bn2.dim(), bn.dim());

      for (gum::NodeId node: bn.nodes()) {
        gum::NodeId node2 = bn2.idFromName(bn.variable(node).name());
        CHECK_EQ(bn.variable(node).toString(), bn2.variable(node2).toString());
      }
    } catch (gum::Exception& e) { GUM_SHOWERROR(e) }
  }

  GUM_TEST(_asia_param_bn_with_not_matching_variable) {
    auto s = gum::fastVariable("smoking{false|true}");
    auto l = gum::fastVariable("lung_cancer{false|true}");
    auto b = gum::fastVariable("bronchitis{false|true}");
    auto v = gum::fastVariable("visit_to_Asia{false|true}");
    auto t = gum::fastVariable("tuberculosis{false|true}");
    auto o = gum::fastVariable("tuberculos_or_cancer{false|true}");
    auto d = gum::fastVariable("dyspnoea{false|true}");

    // uncorrect name is : will it be correctly handled
    auto p = gum::fastVariable("ZORBLOBO{false|true}");

    gum::BayesNet< double > bn;
    bn.add(*s);
    bn.add(*l);
    bn.add(*b);
    bn.add(*v);
    bn.add(*t);
    bn.add(*o);
    bn.add(*d);
    bn.add(*p);

    CHECK_THROWS_AS(
        gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia3.csv"), bn),
        const gum::MissingVariableInDatabase&);


    // learner.useScoreLog2Likelihood();
    // learner.useSmoothingPrior();

    // CHECK_THROWS_AS(gum::BayesNet< double > bn2 =
    // learner.learnParameters(bn),
    //                 const gum::MissingVariableInDatabase&);
  }

  GUM_TEST(_asia_param_bn_with_subset_of_variables_in_base) {
    auto s = gum::fastVariable("smoking{false|true}");
    auto t = gum::fastVariable("tuberculosis{false|true}");
    auto o = gum::fastVariable("tuberculos_or_cancer{false|true}");
    auto d = gum::fastVariable("dyspnoea{false|true}");

    gum::BayesNet< double > bn;
    gum::NodeId             ns = bn.add(*s);
    gum::NodeId             nt = bn.add(*t);
    gum::NodeId             no = bn.add(*o);
    gum::NodeId             nd = bn.add(*d);

    bn.addArc(ns, nt);
    bn.addArc(nt, no);
    bn.addArc(no, nd);

    gum::learning::BNLearner learner(GET_RESSOURCES_PATH("csv/asia3.csv"), bn);


    learner.useScoreLog2Likelihood();
    learner.useSmoothingPrior();

    gum::BayesNet< double > bn2 = learner.learnParameters(bn.internalDag());
  }

  GUM_TEST(_asia_param_bn_with_unknow_modality) {
    auto s = gum::fastVariable("smoking{false|true}");
    auto t = gum::fastVariable("tuberculosis{false|true}");
    auto o = gum::fastVariable("tuberculos_or_cancer{false|true}");
    auto d = gum::fastVariable("dyspnoea{false|true}");

    gum::BayesNet< double > bn;
    gum::NodeId             ns = bn.add(*s);
    gum::NodeId             nt = bn.add(*t);
    gum::NodeId             no = bn.add(*o);
    gum::NodeId             nd = bn.add(*d);

    bn.addArc(ns, nt);
    bn.addArc(nt, no);
    bn.addArc(no, nd);

    // asia3-faulty contains a label "beurk" for variable "smokin"
    CHECK_THROWS_AS(
        gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia3-faulty.csv"), bn),
        const gum::UnknownLabelInDatabase&);
  }

  GUM_TEST(_listener) {
    {
      gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia.csv"));
      aSimpleBNLeanerListener            listen(learner);

      learner.setVerbosity(true);
      learner.setMaxIndegree(10);
      learner.useScoreK2();
      learner.useK2(std::vector< gum::NodeId >{1, 5, 2, 6, 0, 3, 4, 7});

      gum::BayesNet< double > bn = learner.learnBN();

      CHECK_EQ(listen.getNbr(), static_cast< gum::Size >(9));
      CHECK_EQ(listen.getMess(), "stopped on request");
      CHECK_EQ(learner.messageApproximationScheme(), "stopped on request");
    }
    {
      gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia2.csv"));
      aSimpleBNLeanerListener            listen(learner);

      learner.setVerbosity(true);
      learner.setMaxIndegree(10);
      learner.useScoreK2();
      learner.useK2(std::vector< gum::NodeId >{1, 5, 2, 6, 0, 3, 4, 7});

      gum::BayesNet< double > bn = learner.learnBN();

      CHECK_EQ(listen.getNbr(), static_cast< gum::Size >(11));
      CHECK_EQ(listen.getMess(), "stopped on request");
      CHECK_EQ(learner.messageApproximationScheme(), "stopped on request");
    }
    {
      gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia.csv"));
      aSimpleBNLeanerListener            listen(learner);

      learner.setVerbosity(true);
      learner.setMaxIndegree(2);
      learner.useLocalSearchWithTabuList();

      gum::BayesNet< double > bn = learner.learnBN();

      CHECK((listen.getNbr()) == doctest::Approx(static_cast< gum::Size >(15)).epsilon(1));   // 75
      CHECK_EQ(listen.getMess(), "stopped on request");
      CHECK_EQ(learner.messageApproximationScheme(), "stopped on request");
    }
    {
      gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia.csv"));
      aSimpleBNLeanerListener            listen(learner);

      learner.setVerbosity(true);
      learner.setMaxIndegree(2);
      learner.useGreedyHillClimbing();

      gum::BayesNet< double > bn = learner.learnBN();

      CHECK((listen.getNbr()) == doctest::Approx(static_cast< gum::Size >(3)).epsilon(1));   // 2?
      CHECK_EQ(listen.getMess(), "stopped on request");
      CHECK_EQ(learner.messageApproximationScheme(), "stopped on request");
    }
  }

  GUM_TEST(ApproximationParametersAreReadableBeforeLearning) {
    gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia.csv"));

    learner.useGreedyHillClimbing();
    CHECK_EQ(learner.epsilon(), 0.0);   // default of the greedy hill climbing
    CHECK(!learner.isEnabledMaxIter());

    learner.setEpsilon(0.1);
    learner.setMaxIter(5);
    learner.setMaxTime(2.0);
    learner.setMinEpsilonRate(0.2);
    learner.setPeriodSize(3);
    learner.setVerbosity(true);
    CHECK_EQ(learner.epsilon(), 0.1);
    CHECK_EQ(learner.maxIter(), static_cast< gum::Size >(5));
    CHECK(learner.isEnabledMaxIter());
    CHECK_EQ(learner.maxTime(), 2.0);
    CHECK(learner.isEnabledMaxTime());
    CHECK_EQ(learner.minEpsilonRate(), 0.2);
    CHECK_EQ(learner.periodSize(), static_cast< gum::Size >(3));
    CHECK(learner.verbosity());

    // no learning yet: there is no result to read
    CHECK_EQ(learner.stateApproximationScheme(),
             gum::IApproximationSchemeConfiguration::ApproximationSchemeSTATE::Undefined);
    CHECK_THROWS_AS(learner.nbrIterations(), const gum::OperationNotAllowed&);
  }

  GUM_TEST(ApproximationParametersFollowTheSelectedAlgorithm) {
    gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia.csv"));

    learner.useGreedyHillClimbing();
    learner.learnBN();
    CHECK_EQ(learner.epsilon(), 0.0);

    // the local search with tabu list disables the threshold on epsilon by default
    learner.useLocalSearchWithTabuList();
    CHECK(!learner.isEnabledEpsilon());
    CHECK_EQ(learner.stateApproximationScheme(),
             gum::IApproximationSchemeConfiguration::ApproximationSchemeSTATE::Undefined);
  }

  GUM_TEST(ApproximationSettersReachEveryStructureAlgorithm) {
    const std::vector< gum::NodeId > order{1, 5, 2, 6, 0, 3, 4, 7};
    for (int algo = 0; algo < 8; ++algo) {
      CAPTURE(algo);
      gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia.csv"));
      learner.setMaxIter(1);
      learner.setMaxTime(100.0);
      switch (algo) {
        case 0 : learner.useGreedyHillClimbing(); break;
        case 1 : learner.useExtendedGreedyHillClimbing(); break;
        case 2 : learner.useGreedyThickThinning(); break;
        case 3 : learner.useLocalSearchWithTabuList(); break;
        case 4 : learner.useK2(order); break;
        case 5 : learner.useMIIC(); break;
        case 6 : learner.usePC(); break;
        default : learner.useFCI(); break;
      }
      CHECK_EQ(learner.maxIter(), static_cast< gum::Size >(1));
      CHECK(learner.isEnabledMaxIter());
      CHECK_EQ(learner.maxTime(), 100.0);
      CHECK(learner.isEnabledMaxTime());
      if (algo < 5) {   // the score-based algorithms stop on the limit of iterations
        learner.learnDAG();
        CHECK_EQ(learner.stateApproximationScheme(),
                 gum::IApproximationSchemeConfiguration::ApproximationSchemeSTATE::Limit);
        CHECK_EQ(learner.nbrIterations(), static_cast< gum::Size >(1));
      }
    }
  }

  // The score-based searches stop on each criterion enabled by the user (their constructors disable
  // all of them but epsilon=0 for the hill climbings; the limit of iterations is checked by
  // ApproximationSettersReachEveryStructureAlgorithm). The error is the variation of the score of
  // the best change: the greedy searches check it only when it is positive, the local search with
  // tabu list after every change (positive or not). Deterministic: the database and the searches
  // are, and the thresholds fire at the first check whatever the error (finite, below an epsilon of
  // 1e100), the second one for the rate (computed from the second check on; a finite rate, or the
  // minimal rate itself when the error is not positive, is below 1e100); the search of the first
  // change lasts more than 1e-9 s. asia3.csv gives more than 2 positive changes.
  GUM_TEST(ScoreBasedSearchesStopOnEachCriterion) {
    using S = gum_tests::ApproximationSTATE;
    for (int algo = 0; algo < 3; ++algo) {
      CAPTURE(algo);
      // number of iterations at the first check: before the first change for the greedy searches,
      // after it for the tabu list
      const gum::Size first = (algo == 2) ? 1 : 0;
      for (const auto criterion: {S::Epsilon, S::Rate, S::TimeLimit}) {
        gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia3.csv"));
        switch (algo) {
          case 0 : learner.useGreedyHillClimbing(); break;
          case 1 : learner.useGreedyThickThinning(); break;
          default : learner.useLocalSearchWithTabuList(); break;
        }
        learner.setPeriodSize(1);
        const auto run = [&learner] { learner.learnDAG(); };
        switch (criterion) {
          case S::Epsilon :
            gum_tests::checkStopsOn(learner, criterion, 1e100, 1000, run);
            CHECK_EQ(learner.nbrIterations(), first);
            break;
          case S::Rate :
            gum_tests::checkStopsOn(learner, criterion, 1e100, 1000, run);
            CHECK_EQ(learner.nbrIterations(), first + 1);
            break;
          default : gum_tests::checkStopsOn(learner, criterion, 1e-9, 1000, run); break;
        }
      }
    }
  }

  GUM_TEST(ExtendedGreedyHillClimbingSendsItsProgress) {
    gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia.csv"));
    aSimpleBNLeanerListener            listen(learner);
    learner.useExtendedGreedyHillClimbing();
    learner.setVerbosity(true);
    learner.learnBN();
    CHECK_GT(listen.getNbr(), static_cast< gum::Size >(0));
    CHECK_EQ(learner.history().size(), learner.nbrIterations());
  }

  GUM_TEST(GenericApproximationSettersDoNotChangeEM) {
    gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia.csv"));
    learner.useEMWithRateCriterion(1e-3);
    const double em_rate     = learner.EMMinEpsilonRate();
    const double em_eps      = learner.EMEpsilon();
    const auto   em_max_iter = learner.EMMaxIter();
    const double em_max_time = learner.EMMaxTime();
    const auto   em_period   = learner.EMPeriodSize();
    const bool   em_verbose  = learner.EMVerbosity();
    const bool   em_use_eps  = learner.EMisEnabledEpsilon();
    const bool   em_use_rate = learner.EMisEnabledMinEpsilonRate();
    const bool   em_use_iter = learner.EMisEnabledMaxIter();
    const bool   em_use_time = learner.EMisEnabledMaxTime();

    // 0 is a valid threshold for the structure learning (and the default of the greedy hill
    // climbing) even if EM refuses it
    GUM_CHECK_ASSERT_THROWS_NOTHING(learner.setEpsilon(0.0));
    learner.setMinEpsilonRate(0.5);
    learner.setMaxIter(1);
    learner.setMaxTime(0.5);
    learner.setPeriodSize(7);
    learner.setVerbosity(!em_verbose);
    learner.disableMinEpsilonRate();
    learner.enableEpsilon();
    learner.disableMaxIter();
    learner.enableMaxTime();

    CHECK_EQ(learner.EMMinEpsilonRate(), em_rate);
    CHECK_EQ(learner.EMEpsilon(), em_eps);
    CHECK_EQ(learner.EMMaxIter(), em_max_iter);
    CHECK_EQ(learner.EMMaxTime(), em_max_time);
    CHECK_EQ(learner.EMPeriodSize(), em_period);
    CHECK_EQ(learner.EMVerbosity(), em_verbose);
    CHECK_EQ(learner.EMisEnabledEpsilon(), em_use_eps);
    CHECK_EQ(learner.EMisEnabledMinEpsilonRate(), em_use_rate);
    CHECK_EQ(learner.EMisEnabledMaxIter(), em_use_iter);
    CHECK_EQ(learner.EMisEnabledMaxTime(), em_use_time);
  }

  GUM_TEST(_DBNTonda) {
    gum::BayesNet< double > dbn;
    gum::NodeId bf_0 = dbn.add(gum::LabelizedVariable("bf_0", "bf_0", {"0", "1", "2", "3"}));
    /*gum::NodeId bf_t =*/
    dbn.add(gum::LabelizedVariable("bf_t", "bf_t", {"0", "1", "2", "3"}));
    gum::NodeId c_0  = dbn.add(gum::LabelizedVariable("c_0", "c_0", {"0", "1", "2", "3", "4"}));
    gum::NodeId c_t  = dbn.add(gum::LabelizedVariable("c_t", "c_t", {"0", "1", "2", "3", "4"}));
    gum::NodeId h_0  = dbn.add(gum::LabelizedVariable("h_0", "h_0", {"0", "1", "2", "3", "4"}));
    gum::NodeId h_t  = dbn.add(gum::LabelizedVariable("h_t", "h_t", {"0", "1", "2", "3", "4"}));
    gum::NodeId tf_0 = dbn.add(gum::LabelizedVariable("tf_0", "tf_0", {"0", "1", "2", "3", "4"}));
    /*gum::NodeId tf_t =*/
    dbn.add(gum::LabelizedVariable("tf_t", "tf_t", {"0", "1", "2", "3", "4"}));
    gum::NodeId wl_0 = dbn.add(gum::LabelizedVariable("wl_0", "wl_0", {"0", "1", "2", "3"}));
    gum::NodeId wl_t = dbn.add(gum::LabelizedVariable("wl_t", "wl_t", {"0", "1", "2", "3"}));

    for (auto n: {c_t, h_t, wl_t}) {
      dbn.addArc(tf_0, n);
      dbn.addArc(bf_0, n);
    }
    dbn.addArc(c_0, c_t);
    dbn.addArc(h_0, h_t);
    dbn.addArc(wl_0, wl_t);

    gum::BayesNet< double > learn1;
    {
      // inductive learning leads to scrambled modalities
      gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/DBN_Tonda.csv"));
      learner.useScoreLog2Likelihood();
      learner.useSmoothingPrior(1.0);
      learn1 = learner.learnParameters(dbn.internalDag());
    }
    gum::BayesNet< double > learn2;
    {
      try {
        // while explicit learning does the right thing
        gum::learning::BNLearner learner(GET_RESSOURCES_PATH("csv/DBN_Tonda.csv"), learn1);
        learner.useScoreLog2Likelihood();
        learner.useSmoothingPrior(1.0);
        learn2 = learner.learnParameters(dbn.internalDag());
      } catch (gum::Exception& e) { GUM_SHOWERROR(e) }
    }
    gum::BayesNet< double > learn3;
    {
      // while explicit learning does the right thing
      gum::learning::BNLearner learner(GET_RESSOURCES_PATH("csv/DBN_Tonda.csv"), dbn);
      learner.useScoreLog2Likelihood();
      learner.useSmoothingPrior(1.0);
      learn3 = learner.learnParameters(dbn.internalDag());
    }

    CHECK_EQ(learn1.variable(learn1.idFromName("wl_0")).toString(), "wl_0:Range([0,3])");
    CHECK_EQ(learn2.variable(learn2.idFromName("wl_0")).toString(), "wl_0:Range([0,3])");
    CHECK_EQ(learn2.variable(learn3.idFromName("wl_0")).toString(), "wl_0:Range([0,3])");

    auto&              p1 = learn1.cpt(learn1.idFromName("c_0"));
    auto&              p2 = learn2.cpt(learn2.idFromName("c_0"));
    auto&              p3 = learn3.cpt(learn3.idFromName("c_0"));
    gum::Instantiation I1(p1);
    gum::Instantiation I2(p2);
    gum::Instantiation I3(p3);

    for (I1.setFirst(), I2.setFirst(), I3.setFirst(); !I1.end(); I1.inc(), I2.inc(), I3.inc()) {
      CHECK_EQ(I1.toString(), I2.toString());   // same modalities orders
      CHECK_EQ(I1.toString(), I3.toString());   // same modalities orders
      CHECK_EQ(p1[I1], p2[I2]);                 // same probabilities
      CHECK_EQ(p1[I1], p3[I3]);                 // same probabilities
    }

    gum::BayesNet< double > learn4;
    {
      // inductive learning leads to scrambled modalities
      gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/DBN_Tonda.csv"),
                                                 {"?"},
                                                 false);
      learner.useScoreLog2Likelihood();
      learner.useSmoothingPrior(1.0);
      learn4 = learner.learnParameters(dbn.internalDag());
    }
    CHECK((learn4.variable(learn1.idFromName("wl_0")).toString()) == ("wl_0:Labelized({0|1|2|3})"));
  }

  GUM_TEST(_asia_with_missing_values) {
    CHECK_THROWS_AS(
        {
          gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia3-faulty.csv"),
                                                     std::vector< std::string >{"BEURK"});
          learner.useK2(std::vector< gum::NodeId >{1, 5, 2, 6, 0, 3, 4, 7});
          learner.learnBN();
        },
        gum::MissingValueInDatabase&);

    CHECK_THROWS_AS(
        {
          gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia3-faulty.csv"),
                                                     std::vector< std::string >{"BEURK"});
          [[maybe_unused]] auto              n = learner.rawPseudoCount({
              "smoking",
              "lung_cancer",
              "bronchitis",
          });
        },
        gum::MissingValueInDatabase&);
  }

  GUM_TEST(_BugDoumenc) {
    gum::BayesNet< double >    templ;
    std::vector< std::string > varBool{"S",
                                       "DEP",
                                       "TM",
                                       "TE",
                                       "TV",
                                       "PSY",
                                       "AL",
                                       "PT",
                                       "HYP",
                                       "FRE",
                                       "PC",
                                       "C",
                                       "MN",
                                       "AM",
                                       "PR",
                                       "AR",
                                       "DFM"};                      // binary variables for the BN

    std::vector< std::string > varTer{"NBC", "MED", "DEM", "SP"};   // ternary variables for the bN

    std::vector< std::string > varContinuous{"A", "ADL"};   // continuous variables for the BN


    std::vector< gum::NodeId > nodeList;                    // nodes list for the BN

    for (const auto& var: varBool)
      nodeList.push_back(
          templ.add(gum::LabelizedVariable(var, var, {"0", "1"})));   // adding binary variables

    for (const auto& var: varTer)
      nodeList.push_back(templ.add(
          gum::LabelizedVariable(var, var, {"0", "1", "2"})));   // adding ternary variables

    gum::DiscretizedVariable< double > A("A", "A");
    for (int i = 60; i <= 105; i += 5) {
      A.addTick(double(i));
    }

    gum::NodeId a_id = templ.add(A);
    nodeList.push_back(a_id);   // adding continuous variable

    // adding continuous variable
    nodeList.push_back(templ.add(gum::RangeVariable("ADL", "ADL", 0, 6)));
    // Création du noeud central NRC (niveau de risque de chute)
    gum::LabelizedVariable NRC("NRC", "NRC", {"faible", "modere", "eleve"});
    auto                   iNRC = templ.add(NRC);

    // adding arcs from NRC
    for (auto node: nodeList) {
      templ.addArc(iNRC, node);
    }

    gum::learning::BNLearner learner(GET_RESSOURCES_PATH("csv/bugDoumenc.csv"), templ);
    learner.useScoreLog2Likelihood();
    learner.useSmoothingPrior();
    auto bn = learner.learnParameters(templ.internalDag());
  }

  GUM_TEST(_BugDoumencWithInt) {
    gum::BayesNet< double >    templ;
    std::vector< std::string > varBool{"S",
                                       "DEP",
                                       "TM",
                                       "TE",
                                       "TV",
                                       "PSY",
                                       "AL",
                                       "PT",
                                       "HYP",
                                       "FRE",
                                       "PC",
                                       "C",
                                       "MN",
                                       "AM",
                                       "PR",
                                       "AR",
                                       "DFM"};   // les vraibles booléennes du RB

    std::vector< std::string > varTer{
        "NBC",
        "MED",
        "DEM",
        "SP"};   // les variables pouvant prendre 3 valeurs possibles du RB

    std::vector< std::string > varContinuous{"A", "ADL"};   // les variables continues du RB


    std::vector< gum::NodeId > nodeList;                    // Liste des noeuds du RB

    for (const auto& var: varBool)
      nodeList.push_back(templ.add(gum::LabelizedVariable(
          var,
          var,
          {"0", "1"})));   // Ajout des variables booléennes à la liste des noeuds

    for (const auto& var: varTer)
      nodeList.push_back(templ.add(gum::LabelizedVariable(
          var,
          var,
          {"0", "1", "2"})));   // Ajout des variables ternaires à la liste des noeuds

    gum::DiscretizedVariable< int > A("A", "A");
    for (int i = 60; i <= 105; i += 5) {
      A.addTick(i);
    }

    nodeList.push_back(templ.add(A));   // Ajout de la variable Age allant de 60
    // à 100 ans à la liste des noeuds

    // Ajout de la variable ADL allant de 0 à 6 à la liste des noeuds
    nodeList.push_back(templ.add(gum::RangeVariable("ADL", "ADL", 0, 6)));
    // Création du noeud central NRC (niveau de risque de chute)
    gum::LabelizedVariable NRC("NRC", "NRC", {"faible", "modere", "eleve"});
    auto                   iNRC = templ.add(NRC);

    // Création des arcs partant du noeud NRC vers les autres noeuds
    for (auto node: nodeList) {
      templ.addArc(iNRC, node);
    }


    gum::learning::BNLearner learner(GET_RESSOURCES_PATH("csv/bugDoumenc.csv"), templ);
    learner.useScoreLog2Likelihood();
    learner.useSmoothingPrior();

    auto bn = learner.learnParameters(templ.internalDag());

    const gum::DiscreteVariable& var_discr = bn.variable("A");
    int                          good      = 1;
    try {
      const auto& xvar_discr = dynamic_cast< const gum::DiscretizedVariable< int >& >(var_discr);
      CHECK_EQ(xvar_discr.domainSize(), static_cast< gum::Size >(9));
      CHECK_EQ(xvar_discr.label(0), "[60;65[");
      CHECK_EQ(xvar_discr.label(1), "[65;70[");
      CHECK_EQ(xvar_discr.label(8), "[100;105]");
    } catch (const std::bad_cast&) { good = 0; }
    CHECK_EQ(good, 1);
  }

  GUM_TEST(_setSliceOrderWithNames) {
    gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia3.csv"));
    learner.setSliceOrder(
        {{"smoking", "lung_cancer"}, {"bronchitis", "visit_to_Asia"}, {"tuberculosis"}});


    gum::learning::BNLearner< double > learner2(GET_RESSOURCES_PATH("csv/asia3.csv"));
    CHECK_THROWS_AS(learner2.setSliceOrder({{"smoking", "lung_cancer"},
                                            {"bronchitis", "visit_to_Asia"},
                                            {"smoking", "tuberculosis", "lung_cancer"}}),
                    const gum::DuplicateElement&);

    gum::learning::BNLearner< double > learner3(GET_RESSOURCES_PATH("csv/asia3.csv"));
    CHECK_THROWS_AS(learner3.setSliceOrder(
                        {{"smoking", "lung_cancer"}, {"bronchitis", "visit_to_Asia"}, {"CRUCRU"}}),
                    const gum::MissingVariableInDatabase&);
  }

  GUM_TEST(_dirichlet) {
    auto bn = gum::BayesNet< double >::fastPrototype("A->B<-C->D->E<-B");

    gum::learning::BNDatabaseGenerator< double > genere(bn);
    genere.setRandomVarOrder();
    genere.drawSamples(2000);
    genere.toCSV(GET_RESSOURCES_PATH("outputs/bnlearner_dirichlet.csv"));

    auto bn2 = gum::BayesNet< double >::fastPrototype("A->B->C->D->E");
    gum::learning::BNDatabaseGenerator< double > genere2(bn2);
    genere2.drawSamples(100);
    genere2.toCSV(GET_RESSOURCES_PATH("outputs/bnlearner_database.csv"));

    gum::learning::BNLearner learner(GET_RESSOURCES_PATH("outputs/bnlearner_database.csv"), bn);
    learner.useDirichletPrior(GET_RESSOURCES_PATH("outputs/bnlearner_dirichlet.csv"), 10);
    learner.useScoreAIC();

    try {
      gum::BayesNet< double > bn3 = learner.learnBN();
    } catch (gum::Exception& e) { GUM_SHOWERROR(e) }
  }

  GUM_TEST(_dirichlet2) {
    // read the learning database
    gum::learning::DBInitializerFromCSV initializer(
        GET_RESSOURCES_PATH("csv/db_dirichlet_learning.csv"));
    const auto&       var_names = initializer.variableNames();
    const std::size_t nb_vars   = var_names.size();

    gum::learning::DBTranslatorSet                translator_set;
    gum::learning::DBTranslator4LabelizedVariable translator;
    for (std::size_t i = 0; i < nb_vars; ++i) {
      translator_set.insertTranslator(translator, i);
    }

    gum::learning::DatabaseTable database(translator_set);
    database.setVariableNames(initializer.variableNames());
    initializer.fillDatabase(database);


    // read the prior database
    gum::learning::DBInitializerFromCSV dirichlet_initializer(
        GET_RESSOURCES_PATH("csv/db_dirichlet_prior.csv"));
    const auto&       dirichlet_var_names = initializer.variableNames();
    const std::size_t dirichlet_nb_vars   = dirichlet_var_names.size();

    gum::learning::DBTranslatorSet dirichlet_translator_set;
    for (std::size_t i = 0; i < dirichlet_nb_vars; ++i) {
      dirichlet_translator_set.insertTranslator(translator, i);
    }

    gum::learning::DatabaseTable dirichlet_database(dirichlet_translator_set);
    dirichlet_database.setVariableNames(dirichlet_initializer.variableNames());
    dirichlet_initializer.fillDatabase(dirichlet_database);
    dirichlet_database.reorder();


    // create the score and the prior
    gum::learning::DBRowGeneratorSet          dirichlet_genset;
    gum::learning::DBRowGeneratorParser       dirichlet_parser(dirichlet_database.handler(),
                                                               dirichlet_genset);
    gum::learning::DirichletPriorFromDatabase prior(dirichlet_database, dirichlet_parser);

    gum::learning::DBRowGeneratorSet    genset;
    gum::learning::DBRowGeneratorParser parser(database.handler(), genset);

    std::vector< double > weights{0, 1.0, 5.0, 10.0, 1000.0, 7000.0, 100000.0};

    gum::learning::BNLearner< double > learner(
        GET_RESSOURCES_PATH("csv/db_dirichlet_learning.csv"));
    learner.useGreedyHillClimbing();
    learner.useScoreBIC();

    for (const auto weight: weights) {
      prior.setWeight(weight);
      gum::learning::ScoreBIC score(parser, prior);

      // finalize the learning algorithm
      gum::learning::StructuralConstraintSetStatic< gum::learning::StructuralConstraintTotalOrder >
          invariable_constraint;
      gum::learning::StructuralConstraintSetStatic< gum::learning::StructuralConstraintDAG >
          struct_constraint;

      gum::learning::ParamEstimatorML estimator(parser, prior, score.internalPrior());

      gum::learning::GraphChangesSelector4DiGraph selector(score,
                                                           invariable_constraint,
                                                           struct_constraint);

      gum::learning::GreedyHillClimbing search;

      gum::BayesNet< double > bn = search.learnBN(selector, estimator);


      learner.useDirichletPrior(GET_RESSOURCES_PATH("csv/db_dirichlet_prior.csv"), weight);

      gum::BayesNet< double > xbn = learner.learnBN();

      CHECK_EQ(xbn.moralGraph(), bn.moralGraph());
    }
  }

  GUM_TEST(_EM_historyHasOneEntryPerIteration) {
    gum::DAG dag;
    for (auto i = gum::NodeId(0); i < gum::NodeId(4); ++i) {
      dag.addNodeWithId(i);
    }
    dag.addArc(gum::NodeId(1), gum::NodeId(0));
    dag.addArc(gum::NodeId(2), gum::NodeId(1));
    dag.addArc(gum::NodeId(3), gum::NodeId(2));

    const auto check = [&dag](auto&& configure) {
      // several runs: the initial CPTs are noised
      for (int run = 0; run < 5; ++run) {
        gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/EM.csv"),
                                                   std::vector< std::string >{"?"});
        configure(learner);
        learner.useSmoothingPrior();
        learner.EMsetVerbosity(true);
        learner.learnParameters(dag, false);
        CHECK_EQ(learner.EMHistory().size(), learner.EMnbrIterations());
      }
    };

    check([](auto& learner) { learner.useEMWithRateCriterion(1e-3, 0.1); });
    check([](auto& learner) { learner.useEMWithDiffCriterion(1e-3, 0.1); });
    check([](auto& learner) {
      learner.useEMWithRateCriterion(1e-12, 0.1);
      learner.EMsetMaxIter(3);
    });
    check([](auto& learner) {
      learner.useEMWithRateCriterion(1e-12, 0.1);
      learner.EMsetMaxTime(1e-9);
    });
  }

  GUM_TEST(_EM_historyHasOneEntryPerIterationWhenStoppedByDecreases) {
    auto bn = gum::BayesNet< double >::fastPrototype("A{0|1}->B{0|1}->C{0|1}");
    bn.cpt("A").fillWith({0.3, 0.7});
    bn.cpt("B").fillWith({0.8, 0.2, 0.2, 0.8});
    bn.cpt("C").fillWith({0.7, 0.3, 0.5, 0.5});

    // no noise: the initial CPTs of EM are those of bn, so this run always stops on the decreases
    gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/EMdecreasing.csv"),
                                               bn,
                                               std::vector< std::string >{"?"});
    learner.useEMWithRateCriterion(1e-12, 0.0);
    learner.EMsetMaxIter(500);
    learner.EMsetVerbosity(true);
    learner.learnParameters(bn, false);

    CHECK_EQ(learner.EMState(), gum::learning::IBNLearner::ApproximationSchemeSTATE::Stopped);
    CHECK_EQ(learner.EMHistory().size(), learner.EMnbrIterations());
  }

  GUM_TEST(_EM) {
    gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/EM.csv"),
                                               std::vector< std::string >{"?"});

    CHECK(learner.hasMissingValues());

    gum::DAG dag;
    for (auto i = std::size_t(0); i < learner.database().nbVariables(); ++i) {
      dag.addNodeWithId(gum::NodeId(i));
    }
    dag.addArc(gum::NodeId(1), gum::NodeId(0));
    dag.addArc(gum::NodeId(2), gum::NodeId(1));
    dag.addArc(gum::NodeId(3), gum::NodeId(2));

    CHECK_THROWS_AS(learner.learnParameters(dag), const gum::MissingValueInDatabase&);

    // EM with log-likelihood's evolution rate stopping criterion (tight enough for bn1 to be a
    // fixed point of EM whatever the random initial CPTs)
    learner.useEM(1e-6, 0.15)
        .EMsetMaxIter(10)
        .EMsetMaxTime(200)
        .EMdisableMaxIter()
        .EMdisableMaxTime()
        .useSmoothingPrior();
    CHECK_EQ(learner.EMMinEpsilonRate(), 1e-6);
    CHECK_EQ(learner.EMisEnabledMinEpsilonRate(), true);
    CHECK_EQ(learner.EMisEnabledEpsilon(), false);
    CHECK_EQ(learner.EMisEnabledMaxIter(), false);
    CHECK_EQ(learner.EMisEnabledMaxTime(), false);
    CHECK_EQ(learner.EMMaxIter(), gum::Size(10));
    CHECK_EQ(learner.EMMaxTime(), 200);

    GUM_CHECK_ASSERT_THROWS_NOTHING(learner.learnParameters(dag, false));
    GUM_CHECK_ASSERT_THROWS_NOTHING(learner.EM().nbrIterations());
    GUM_CHECK_ASSERT_THROWS_NOTHING(learner.EMnbrIterations());

    const auto bn1 = learner.learnParameters(dag, false);

    // relaunch EM with the output of the previous EM to initialize the CPTs
    learner.useEMWithRateCriterion(1e-6, 0.002);
    const auto bn2 = learner.learnParameters(bn1, false);

    // check that bn1 and bn2 are more or less the same
    for (auto i: bn1.nodes()) {
      const auto pot1 = bn1.cpt(i);
      const auto pot2 = bn2.cpt(i);
      GUM_CHECK_TENSOR_ALMOST_EQUALS_DELTA(pot1, pot2, 1e-2);
    }

    // relaunch EM with diff stopping criterion
    learner.useEMWithDiffCriterion(0.05, 0.0);
    const auto bn3 = learner.learnParameters(bn2, false);

    for (auto i: bn1.nodes()) {
      const auto pot1 = bn1.cpt(i);
      const auto pot3 = bn3.cpt(i);
      GUM_CHECK_TENSOR_ALMOST_EQUALS_DELTA(pot1, pot3, 1e-2);
    }

    GUM_CHECK_ASSERT_THROWS_NOTHING(learner.EM());
    learner.forbidEM();
    CHECK_THROWS_AS(learner.EM(), const gum::NotFound&);
  }

  GUM_TEST(_EMStoppingCriteriaAreIndependent) {
    gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia3.csv"));
    CHECK(learner.EMisEnabledMinEpsilonRate());
    CHECK(!learner.EMisEnabledEpsilon());

    learner.EMenableEpsilon();
    CHECK(learner.EMisEnabledEpsilon());
    CHECK(learner.EMisEnabledMinEpsilonRate());

    learner.EMdisableMinEpsilonRate();
    learner.EMsetMinEpsilonRate(1e-3);
    CHECK(learner.EMisEnabledEpsilon());
    CHECK(learner.EMisEnabledMinEpsilonRate());

    learner.EMdisableEpsilon();
    CHECK(!learner.EMisEnabledEpsilon());
    CHECK(learner.EMisEnabledMinEpsilonRate());

    // useEMWith...Criterion: this criterion only
    learner.useEMWithDiffCriterion(1e-3);
    CHECK(learner.EMisEnabledEpsilon());
    CHECK(!learner.EMisEnabledMinEpsilonRate());
    learner.useEMWithRateCriterion(1e-3);
    CHECK(learner.EMisEnabledMinEpsilonRate());
    CHECK(!learner.EMisEnabledEpsilon());
  }

  GUM_TEST(_EMStopsOnEachCriterion) {
    const auto bn = gum::BayesNet< double >::fastPrototype("A{0|1}->B{0|1}->C{0|1}");

    using STATE = gum::learning::IBNLearner::ApproximationSchemeSTATE;
    // all the criteria disabled, then configure enables some of them; the thresholds are reached
    // at the first iteration (or at once for the time), before any stop on decreases (more than 3
    // needed)
    const auto run = [&bn](auto&& configure) {
      gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/EMdecreasing.csv"),
                                                 bn,
                                                 std::vector< std::string >{"?"});
      learner.useEM(1e-3);
      learner.useSmoothingPrior();
      learner.EMdisableEpsilon();
      learner.EMdisableMinEpsilonRate();
      learner.EMdisableMaxIter();
      learner.EMdisableMaxTime();
      configure(learner);
      learner.learnParameters(bn.dag(), false);
      return std::pair{learner.EMState(), learner.EMnbrIterations()};
    };

    CHECK_EQ(run([](auto& l) { l.EMsetEpsilon(1e100); }).first, STATE::Epsilon);
    CHECK_EQ(run([](auto& l) { l.EMsetMinEpsilonRate(1e100); }).first, STATE::Rate);
    // both enabled: each one may stop EM, whatever the other
    CHECK_EQ(run([](auto& l) {
               l.EMsetEpsilon(1e100);
               l.EMsetMinEpsilonRate(1e-300);
             }).first,
             STATE::Epsilon);
    CHECK_EQ(run([](auto& l) {
               l.EMsetEpsilon(1e-300);
               l.EMsetMinEpsilonRate(1e100);
             }).first,
             STATE::Rate);
    const auto [limit_state, limit_iterations] = run([](auto& l) { l.EMsetMaxIter(2); });
    CHECK_EQ(limit_state, STATE::Limit);
    CHECK_EQ(limit_iterations, gum::Size(2));
    CHECK_EQ(run([](auto& l) { l.EMsetMaxTime(1e-9); }).first, STATE::TimeLimit);
  }

  GUM_TEST(_EM2) {
    gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/EM.csv"),
                                               std::vector< std::string >{"?"});

    CHECK(learner.hasMissingValues());

    gum::BayesNet< double > bn;
    const auto&             names = learner.database().variableNames();
    for (auto i = std::size_t(0); i < learner.database().nbVariables(); ++i) {
      bn.add(gum::LabelizedVariable(names[i], "", {"0", "1"}));
    }
    bn.addArc(gum::NodeId(1), gum::NodeId(0));
    bn.addArc(gum::NodeId(2), gum::NodeId(1));
    bn.addArc(gum::NodeId(3), gum::NodeId(2));

    learner.useEM(1e-3);
    learner.EMsetMaxIter(10);
    learner.useSmoothingPrior();

    GUM_CHECK_ASSERT_THROWS_NOTHING(learner.learnParameters(bn));
    GUM_CHECK_ASSERT_THROWS_NOTHING(learner.learnParameters(bn, false));
    GUM_CHECK_ASSERT_THROWS_NOTHING(learner.EMnbrIterations());
  }

  GUM_TEST(_statisticsWithAPriorDatabase) {
    gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia.csv"));
    const std::string                  asia = GET_RESSOURCES_PATH("csv/asia.csv");
    const std::string prior_file = GET_RESSOURCES_PATH("outputs/bnlearner_prior_database.csv");
    const auto        writePrior = [&prior_file]() {
      std::ofstream out(prior_file);
      out << "smoking,lung_cancer,bronchitis,visit_to_Asia,tuberculosis,tuberculos_or_cancer,"
             "dyspnoea,positive_XraY\n"
          << "1,0,0,0,0,0,0,0\n0,1,1,1,1,1,1,1\n0,1,0,0,0,0,0,0\n";
    };

    learner.useDirichletPrior(asia, 1.0);
    const auto chi2_asia = learner.chi2("smoking", "lung_cancer").first;
    CHECK(learner.chi2("smoking", "lung_cancer").first == chi2_asia);

    writePrior();
    learner.useDirichletPrior(prior_file, 1.0);
    const auto chi2_prior = learner.chi2("smoking", "lung_cancer").first;
    CHECK(chi2_prior != doctest::Approx(chi2_asia));
    CHECK(learner.chi2("smoking", "lung_cancer").first == chi2_prior);

    learner.useDirichletPrior(asia, 1.0);
    CHECK(learner.chi2("smoking", "lung_cancer").first == chi2_asia);

    // a file changed on disk is read again by useDirichletPrior
    std::filesystem::copy_file(asia, prior_file, std::filesystem::copy_options::overwrite_existing);
    learner.useDirichletPrior(prior_file, 1.0);
    CHECK(learner.chi2("smoking", "lung_cancer").first == chi2_asia);
    writePrior();
    learner.useDirichletPrior(prior_file, 1.0);
    CHECK(learner.chi2("smoking", "lung_cancer").first == chi2_prior);
  }

  GUM_TEST(_chi2) {
    gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia3.csv"));

    auto reschi2 = learner.chi2("smoking", "lung_cancer");
    CHECK((reschi2.first) == doctest::Approx(36.2256).epsilon(1e-4));
    CHECK((reschi2.second) == doctest::Approx(0).epsilon(1e-4));

    reschi2 = learner.chi2("smoking", "visit_to_Asia");
    CHECK((reschi2.first) == doctest::Approx(1.1257).epsilon(1e-4));
    CHECK((reschi2.second) == doctest::Approx(0.2886).epsilon(1e-4));

    reschi2 = learner.chi2("lung_cancer", "tuberculosis");
    CHECK((reschi2.first) == doctest::Approx(0.6297).epsilon(1e-4));
    CHECK((reschi2.second) == doctest::Approx(0.4274).epsilon(1e-4));

    reschi2 = learner.chi2("lung_cancer", "tuberculosis", {"tuberculos_or_cancer"});
    CHECK((reschi2.first) == doctest::Approx(58.0).epsilon(1e-4));
    CHECK((reschi2.second) == doctest::Approx(0.0).epsilon(1e-4));

    // see IndepTestChi2TestSuite::test_statistics
    gum::learning::BNLearner< double > learner2(GET_RESSOURCES_PATH("csv/chi2.csv"));

    auto stat = learner2.chi2("A", "C");
    CHECK((stat.first) == doctest::Approx(0.0007).epsilon(1e-3));
    CHECK((stat.second) == doctest::Approx(0.978).epsilon(1e-3));

    stat = learner2.chi2("A", "B");
    CHECK((stat.first) == doctest::Approx(21.4348).epsilon(1e-3));
    CHECK((stat.second) == doctest::Approx(3.6e-6).epsilon(GUM_SMALL_ERROR));

    stat = learner2.chi2("B", "A");
    CHECK((stat.first) == doctest::Approx(21.4348).epsilon(1e-3));
    CHECK((stat.second) == doctest::Approx(3.6e-6).epsilon(GUM_SMALL_ERROR));

    stat = learner2.chi2("B", "D");
    CHECK((stat.first) == doctest::Approx(0.903).epsilon(1e-3));
    CHECK((stat.second) == doctest::Approx(0.341).epsilon(1e-3));

    stat = learner2.chi2("A", "C", {"B"});
    CHECK((stat.first) == doctest::Approx(15.2205).epsilon(1e-3));
    CHECK((stat.second) == doctest::Approx(0.0005).epsilon(1e-4));
  }

  GUM_TEST(_G2) {
    gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia3.csv"));
    auto                               resg2 = learner.G2("smoking", "lung_cancer");
    CHECK((resg2.first) == doctest::Approx(43.0321).epsilon(1e-4));
    CHECK((resg2.second) == doctest::Approx(0).epsilon(1e-4));

    resg2 = learner.G2("smoking", "visit_to_Asia");
    CHECK((resg2.first) == doctest::Approx(1.1418).epsilon(1e-4));
    CHECK((resg2.second) == doctest::Approx(0.2852).epsilon(1e-4));

    resg2 = learner.G2("lung_cancer", "tuberculosis");
    CHECK((resg2.first) == doctest::Approx(1.2201).epsilon(1e-4));
    CHECK((resg2.second) == doctest::Approx(0.2693).epsilon(1e-4));

    resg2 = learner.G2("lung_cancer", "tuberculosis", {"tuberculos_or_cancer"});
    CHECK((resg2.first) == doctest::Approx(59.1386).epsilon(1e-4));
    CHECK((resg2.second) == doctest::Approx(0.0).epsilon(1e-4));

    // see IndepTestChi2TestSuite::test_statistics
    gum::learning::BNLearner< double > learner2(GET_RESSOURCES_PATH("csv/chi2.csv"));

    auto stat = learner2.G2("A", "C");
    CHECK((stat.first) == doctest::Approx(0.0007).epsilon(1e-3));
    CHECK((stat.second) == doctest::Approx(0.978).epsilon(1e-4));

    stat = learner2.G2("A", "B");
    CHECK((stat.first) == doctest::Approx(21.5846).epsilon(1e-3));
    CHECK((stat.second) == doctest::Approx(3.6e-6).epsilon(1e-4));

    stat = learner2.G2("B", "A");
    CHECK((stat.first) == doctest::Approx(21.5846).epsilon(1e-3));
    CHECK((stat.second) == doctest::Approx(3.6e-6).epsilon(1e-4));

    stat = learner2.G2("B", "D");
    CHECK((stat.first) == doctest::Approx(0.903).epsilon(1e-3));
    CHECK((stat.second) == doctest::Approx(0.342).epsilon(1e-4));

    stat = learner2.G2("A", "C", {"B"});
    CHECK((stat.first) == doctest::Approx(16.3470).epsilon(1e-3));
    CHECK((stat.second) == doctest::Approx(0.0002).epsilon(1e-4));
  }

  GUM_TEST(_cmpG2Chi2) {
    gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/testXYbase.csv"));
    auto [a0, b0] = learner.chi2("X", "Y");
    CHECK((a0) == doctest::Approx(15.3389).epsilon(1e-3));
    CHECK((b0) == doctest::Approx(0.01777843046460533).epsilon(1e-6));
    auto [a1, b1] = learner.G2("X", "Y");
    CHECK((a1) == doctest::Approx(16.6066).epsilon(1e-3));
    CHECK((b1) == doctest::Approx(0.0108433).epsilon(1e-6));
  }

  GUM_TEST(_loglikelihood) {
    gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/chi2.csv"));
    CHECK_EQ(learner.nbRows(), static_cast< gum::Size >(500));
    CHECK_EQ(learner.nbCols(), static_cast< gum::Size >(4));

    double siz = -1.0 * learner.database().size();
    learner.useNoPrior();

    auto stat = learner.logLikelihood({"A"}) / siz;                  // LL=-N.H
    CHECK((stat) == doctest::Approx(0.99943499).epsilon(GUM_SMALL_ERROR));
    stat = learner.logLikelihood({"B"}) / siz;                       // LL=-N.H
    CHECK((stat) == doctest::Approx(0.9986032).epsilon(GUM_SMALL_ERROR));
    stat = learner.logLikelihood({std::string("A"), "B"}) / siz;     // LL=-N.H
    CHECK((stat) == doctest::Approx(1.9668973).epsilon(GUM_SMALL_ERROR));
    stat = learner.logLikelihood({std::string("A")}, {"B"}) / siz;   // LL=-N.H
    CHECK((stat) == doctest::Approx(1.9668973 - 0.9986032).epsilon(GUM_SMALL_ERROR));

    stat = learner.logLikelihood({"C"}) / siz;                       // LL=-N.H
    CHECK((stat) == doctest::Approx(0.99860302).epsilon(GUM_SMALL_ERROR));
    stat = learner.logLikelihood({"D"}) / siz;                       // LL=-N.H
    CHECK((stat) == doctest::Approx(0.40217919).epsilon(GUM_SMALL_ERROR));
    stat = learner.logLikelihood({std::string("C"), "D"}) / siz;     // LL=-N.H
    CHECK((stat) == doctest::Approx(1.40077995).epsilon(GUM_SMALL_ERROR));
    stat = learner.logLikelihood({std::string("C")}, {"D"}) / siz;   // LL=-N.H
    CHECK((stat) == doctest::Approx(1.40077995 - 0.40217919).epsilon(GUM_SMALL_ERROR));
  }

  GUM_TEST(_errorFromPyagrum) {
    try {
      gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/sample_asia.csv"));
      learner.useMIIC();
      learner.useNMLCorrection();
      auto ge3off2 = learner.learnPDAG();
    } catch (gum::Exception& e) { GUM_SHOWERROR(e) }
  }

  GUM_TEST(_PossibleEdgesMIIC) {
    //[smoking , lung_cancer , bronchitis , visit_to_Asia , tuberculosis ,
    // tuberculos_or_cancer , dyspnoea , positive_XraY]
    {
      // possible edges are not relevant
      gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia3.csv"));
      learner.useMIIC();
      learner.addPossibleEdge("visit_to_Asia", "lung_cancer");
      learner.addPossibleEdge("visit_to_Asia", "smoking");

      gum::BayesNet< double > bn = learner.learnBN();
      CHECK_EQ(bn.sizeArcs(), static_cast< gum::Size >(0));
    }

    {
      // possible edges are relevant
      gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia3.csv"));
      learner.useMIIC();
      learner.addPossibleEdge("smoking", "lung_cancer");
      learner.addPossibleEdge("bronchitis", "smoking");

      gum::BayesNet< double > bn = learner.learnBN();
      CHECK_LE(bn.sizeArcs(), static_cast< gum::Size >(2));
      gum::ArcSet possible_arcs{gum::Arc(bn.idFromName("smoking"), bn.idFromName("lung_cancer")),
                                gum::Arc(bn.idFromName("bronchitis"), bn.idFromName("smoking")),
                                gum::Arc(bn.idFromName("smoking"), bn.idFromName("bronchitis")),
                                gum::Arc(bn.idFromName("lung_cancer"), bn.idFromName("smoking"))};
      CHECK(possible_arcs.isSupersetOrEqual(bn.arcs()));
    }

    {
      // possible edges are relevant
      // mixed with a forbidden arcs
      gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia3.csv"));
      learner.useMIIC();
      learner.addPossibleEdge("smoking", "lung_cancer");
      learner.addPossibleEdge("bronchitis", "smoking");
      learner.addForbiddenArc("smoking", "bronchitis");

      gum::BayesNet< double > bn = learner.learnBN();
      CHECK_LE(bn.sizeArcs(), static_cast< gum::Size >(2));
      gum::ArcSet possible_arcs{gum::Arc(bn.idFromName("bronchitis"), bn.idFromName("smoking")),
                                gum::Arc(bn.idFromName("smoking"), bn.idFromName("bronchitis")),
                                gum::Arc(bn.idFromName("lung_cancer"), bn.idFromName("smoking"))};
      CHECK(possible_arcs.isSupersetOrEqual(bn.arcs()));
    }

    {
      // possible edges are relevant
      // mixed with a mandatory arcs
      gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia3.csv"));
      learner.useMIIC();
      learner.addPossibleEdge("smoking", "lung_cancer");
      learner.addPossibleEdge("bronchitis", "smoking");
      learner.addMandatoryArc("visit_to_Asia", "bronchitis");

      gum::BayesNet< double > bn = learner.learnBN();
      CHECK_LE(bn.sizeArcs(), static_cast< gum::Size >(3));
      CHECK_LE(static_cast< gum::Size >(1), bn.sizeArcs());

      gum::ArcSet possible_arcs{
          gum::Arc(bn.idFromName("smoking"), bn.idFromName("lung_cancer")),
          gum::Arc(bn.idFromName("bronchitis"), bn.idFromName("smoking")),
          gum::Arc(bn.idFromName("smoking"), bn.idFromName("bronchitis")),
          gum::Arc(bn.idFromName("lung_cancer"), bn.idFromName("smoking")),
          gum::Arc(bn.idFromName("visit_to_Asia"), bn.idFromName("bronchitis"))};
      CHECK(possible_arcs.isSupersetOrEqual(bn.arcs()));
      CHECK(bn.arcs().contains(
          gum::Arc(bn.idFromName("visit_to_Asia"), bn.idFromName("bronchitis"))));
    }
  }

  GUM_TEST(_PossibleEdgesGHC) {
    //[smoking , lung_cancer , bronchitis , visit_to_Asia , tuberculosis ,
    // tuberculos_or_cancer , dyspnoea , positive_XraY]
    {
      // possible edges are not relevant
      gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia3.csv"));
      learner.useGreedyHillClimbing();
      learner.addPossibleEdge("visit_to_Asia", "lung_cancer");
      learner.addPossibleEdge("visit_to_Asia", "smoking");

      gum::BayesNet< double > bn = learner.learnBN();
      CHECK_EQ(bn.sizeArcs(), static_cast< gum::Size >(0));
    }

    {
      // possible edges are relevant
      gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia3.csv"));
      learner.useGreedyHillClimbing();
      learner.addPossibleEdge("smoking", "lung_cancer");
      learner.addPossibleEdge("bronchitis", "smoking");

      gum::BayesNet< double > bn = learner.learnBN();
      CHECK_EQ(bn.sizeArcs(), static_cast< gum::Size >(2));
      CHECK(bn.parents("lung_cancer").contains(bn.idFromName("smoking")));
      CHECK(bn.parents("bronchitis").contains(bn.idFromName("smoking")));
    }

    {
      // possible edges are relevant
      // mixed with a forbidden arcs
      gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia3.csv"));
      learner.useGreedyHillClimbing();
      learner.addPossibleEdge("smoking", "lung_cancer");
      learner.addPossibleEdge("bronchitis", "smoking");
      learner.addForbiddenArc("smoking", "bronchitis");

      gum::BayesNet< double > bn = learner.learnBN();
      CHECK_EQ(bn.sizeArcs(), static_cast< gum::Size >(2));
      CHECK(bn.parents("lung_cancer").contains(bn.idFromName("smoking")));
      CHECK(bn.parents("smoking").contains(bn.idFromName("bronchitis")));
    }

    {
      // possible edges are relevant
      // mixed with a mandatory arcs
      gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia3.csv"));
      learner.useGreedyHillClimbing();
      learner.addPossibleEdge("smoking", "lung_cancer");
      learner.addPossibleEdge("bronchitis", "smoking");
      learner.addMandatoryArc("visit_to_Asia", "bronchitis");

      gum::BayesNet< double > bn = learner.learnBN();
      CHECK_EQ(bn.sizeArcs(), static_cast< gum::Size >(3));
      CHECK(bn.parents("lung_cancer").contains(bn.idFromName("smoking")));
      CHECK(bn.parents("smoking").contains(bn.idFromName("bronchitis")));
      CHECK(bn.parents("bronchitis").contains(bn.idFromName("visit_to_Asia")));
    }
  }

  GUM_TEST(_PossibleEdgesTabu) {
    //[smoking , lung_cancer , bronchitis , visit_to_Asia , tuberculosis ,
    // tuberculos_or_cancer , dyspnoea , positive_XraY]
    {
      // possible edges are not relevant
      gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia3.csv"));
      learner.useLocalSearchWithTabuList();
      learner.addPossibleEdge("visit_to_Asia", "lung_cancer");
      learner.addPossibleEdge("visit_to_Asia", "smoking");

      gum::BayesNet< double > bn = learner.learnBN();
      CHECK_EQ(bn.sizeArcs(), static_cast< gum::Size >(0));
    }

    {
      // possible edges are relevant
      gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia3.csv"));
      learner.useLocalSearchWithTabuList();
      learner.addPossibleEdge("smoking", "lung_cancer");
      learner.addPossibleEdge("bronchitis", "smoking");

      gum::BayesNet< double > bn = learner.learnBN();
      CHECK_EQ(bn.sizeArcs(), static_cast< gum::Size >(2));
      CHECK(bn.parents("lung_cancer").contains(bn.idFromName("smoking")));
      CHECK(bn.parents("bronchitis").contains(bn.idFromName("smoking")));
    }

    {
      // possible edges are relevant
      // mixed with a forbidden arcs
      gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia3.csv"));
      learner.useLocalSearchWithTabuList();
      learner.addPossibleEdge("smoking", "lung_cancer");
      learner.addPossibleEdge("bronchitis", "smoking");
      learner.addForbiddenArc("smoking", "bronchitis");

      gum::BayesNet< double > bn = learner.learnBN();
      CHECK_EQ(bn.sizeArcs(), static_cast< gum::Size >(2));
      CHECK(bn.parents("lung_cancer").contains(bn.idFromName("smoking")));
      CHECK(bn.parents("smoking").contains(bn.idFromName("bronchitis")));
    }

    {
      // possible edges are relevant
      // mixed with a mandatory arcs
      gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia3.csv"));
      learner.useLocalSearchWithTabuList();
      learner.addPossibleEdge("smoking", "lung_cancer");
      learner.addPossibleEdge("bronchitis", "smoking");
      learner.addMandatoryArc("visit_to_Asia", "bronchitis");

      gum::BayesNet< double > bn = learner.learnBN();
      CHECK_EQ(bn.sizeArcs(), static_cast< gum::Size >(3));
      CHECK(bn.parents("lung_cancer").contains(bn.idFromName("smoking")));
      CHECK(bn.parents("smoking").contains(bn.idFromName("bronchitis")));
      CHECK(bn.parents("bronchitis").contains(bn.idFromName("visit_to_Asia")));
    }
  }

  GUM_TEST(_PossibleEdgesPC) {
    //[smoking , lung_cancer , bronchitis , visit_to_Asia , tuberculosis ,
    // tuberculos_or_cancer , dyspnoea , positive_XraY]
    {
      // possible edges are not relevant
      gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia3.csv"));
      learner.usePC();
      learner.addPossibleEdge("visit_to_Asia", "lung_cancer");
      learner.addPossibleEdge("visit_to_Asia", "smoking");

      gum::BayesNet< double > bn = learner.learnBN();
      CHECK_EQ(bn.sizeArcs(), static_cast< gum::Size >(0));
    }

    {
      // possible edges are relevant
      gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia3.csv"));
      learner.usePC();
      learner.addPossibleEdge("smoking", "lung_cancer");
      learner.addPossibleEdge("bronchitis", "smoking");

      gum::BayesNet< double > bn = learner.learnBN();
      CHECK_LE(bn.sizeArcs(), static_cast< gum::Size >(2));
      gum::ArcSet possible_arcs{gum::Arc(bn.idFromName("smoking"), bn.idFromName("lung_cancer")),
                                gum::Arc(bn.idFromName("bronchitis"), bn.idFromName("smoking")),
                                gum::Arc(bn.idFromName("smoking"), bn.idFromName("bronchitis")),
                                gum::Arc(bn.idFromName("lung_cancer"), bn.idFromName("smoking"))};
      CHECK(possible_arcs.isSupersetOrEqual(bn.arcs()));
    }

    {
      // possible edges + forbidden arc
      gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia3.csv"));
      learner.usePC();
      learner.addPossibleEdge("smoking", "lung_cancer");
      learner.addPossibleEdge("bronchitis", "smoking");
      learner.addForbiddenArc("smoking", "bronchitis");

      gum::BayesNet< double > bn = learner.learnBN();
      CHECK_LE(bn.sizeArcs(), static_cast< gum::Size >(2));
      gum::ArcSet possible_arcs{gum::Arc(bn.idFromName("bronchitis"), bn.idFromName("smoking")),
                                gum::Arc(bn.idFromName("smoking"), bn.idFromName("bronchitis")),
                                gum::Arc(bn.idFromName("lung_cancer"), bn.idFromName("smoking")),
                                gum::Arc(bn.idFromName("smoking"), bn.idFromName("lung_cancer"))};
      CHECK(possible_arcs.isSupersetOrEqual(bn.arcs()));
    }

    {
      // possible edges + mandatory arc
      gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia3.csv"));
      learner.usePC();
      learner.addPossibleEdge("smoking", "lung_cancer");
      learner.addPossibleEdge("bronchitis", "smoking");
      learner.addMandatoryArc("visit_to_Asia", "bronchitis");

      gum::BayesNet< double > bn = learner.learnBN();
      CHECK_LE(bn.sizeArcs(), static_cast< gum::Size >(3));
      CHECK_LE(static_cast< gum::Size >(1), bn.sizeArcs());
      gum::ArcSet possible_arcs{
          gum::Arc(bn.idFromName("smoking"), bn.idFromName("lung_cancer")),
          gum::Arc(bn.idFromName("bronchitis"), bn.idFromName("smoking")),
          gum::Arc(bn.idFromName("smoking"), bn.idFromName("bronchitis")),
          gum::Arc(bn.idFromName("lung_cancer"), bn.idFromName("smoking")),
          gum::Arc(bn.idFromName("visit_to_Asia"), bn.idFromName("bronchitis"))};
      CHECK(possible_arcs.isSupersetOrEqual(bn.arcs()));
      CHECK(bn.arcs().contains(
          gum::Arc(bn.idFromName("visit_to_Asia"), bn.idFromName("bronchitis"))));
    }
  }

  GUM_TEST(PseudoCount) {
    gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/minimal.csv"));
    CHECK_EQ(learner.domainSize(0), 2u);
    CHECK_EQ(learner.domainSize("X"), 2u);
    CHECK_EQ(learner.domainSize(1), 2u);
    CHECK_EQ(learner.domainSize("Y"), 2u);
    CHECK_EQ(learner.domainSize(2), 3u);
    CHECK_EQ(learner.domainSize("Z"), 3u);
    learner.useNoPrior();

    CHECK((learner.rawPseudoCount(std::vector< gum::NodeId >({0})))
          == (std::vector< double >({3, 4})));
    CHECK((learner.rawPseudoCount(std::vector< gum::NodeId >({0, 2})))
          == (std::vector< double >({2, 1, 1, 1, 0, 2})));
    CHECK((learner.rawPseudoCount(std::vector< gum::NodeId >({2, 0})))
          == (std::vector< double >({2, 1, 0, 1, 1, 2})));

    CHECK((learner.rawPseudoCount(std::vector< std::string >({"X"})))
          == (std::vector< double >({3, 4})));
    CHECK((learner.rawPseudoCount(std::vector< std::string >({"X", "Z"})))
          == (std::vector< double >({2, 1, 1, 1, 0, 2})));
    CHECK((learner.rawPseudoCount(std::vector< std::string >({"Z", "X"})))
          == (std::vector< double >({2, 1, 0, 1, 1, 2})));


    CHECK_THROWS_AS(
        { [[maybe_unused]] auto n = learner.rawPseudoCount(std::vector< gum::NodeId >({})); },
        gum::OutOfBounds&);
  }

  GUM_TEST(NonRegressionZeroCount) {
    //////////////////////////
    // without specific score
    auto templ12 = gum::BayesNet< double >::fastPrototype("smoking->lung_cancer");
    gum::learning::BNLearner learner(GET_RESSOURCES_PATH("csv/asia.csv"), templ12);
    auto                     bn = learner.learnParameters(templ12.internalDag());

    gum::learning::BNLearner learner2(GET_RESSOURCES_PATH("csv/asia.csv"), templ12);
    auto                     bn2 = learner2.learnParameters(templ12.internalDag());
    CHECK_EQ(bn.cpt("lung_cancer").toString(), bn2.cpt("lung_cancer").toString());

    //////////////////////////
    // with score AIC
    auto templ34 = gum::BayesNet< double >::fastPrototype("smoking[3]->lung_cancer[3]");
    gum::learning::BNLearner learner3(GET_RESSOURCES_PATH("csv/asia.csv"), templ34);
    learner3.useScoreAIC();
    learner3.useSmoothingPrior(1e-6);

    auto bn3 = learner3.learnParameters(templ34.internalDag());
    {
      const gum::Tensor< double >& p = bn.cpt("lung_cancer");
      const gum::Tensor< double >& q = bn3.cpt("lung_cancer");

      auto I = gum::Instantiation(p);
      auto J = gum::Instantiation(q);

      CHECK((p[I]) == doctest::Approx(q[J]).epsilon(1e-6));
      ++I;
      ++J;
      CHECK((p[I]) == doctest::Approx(q[J]).epsilon(1e-6));
      ++J;
      CHECK((0.0) == doctest::Approx(q[J]).epsilon(1e-6));
      ++I;
      ++J;
      CHECK((p[I]) == doctest::Approx(q[J]).epsilon(1e-6));
      ++I;
      ++J;
      CHECK((p[I]) == doctest::Approx(q[J]).epsilon(1e-6));
      ++J;
      CHECK((0.0) == doctest::Approx(q[J]).epsilon(1e-6));
      ++J;
      CHECK((1.0 / 3.0) == doctest::Approx(q[J]).epsilon(1e-6));
      ++J;
      CHECK((1.0 / 3.0) == doctest::Approx(q[J]).epsilon(1e-6));
      ++J;
      CHECK((1.0 / 3.0) == doctest::Approx(q[J]).epsilon(1e-6));
    }

    auto templ35 = gum::BayesNet< double >::fastPrototype("smoking[3]->lung_cancer[3]");
    gum::learning::BNLearner learner4(GET_RESSOURCES_PATH("csv/asia.csv"), templ35);
    learner4.useScoreAIC();

    CHECK_THROWS_AS(learner4.learnParameters(templ34.internalDag()), const gum::DatabaseError&);
  }

  GUM_TEST(_misorientation_MIIC) {
    gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/renewal.csv"));

    learner.useMIIC();
    learner.useNMLCorrection();

    auto bn = learner.learnBN();
    auto expected_arcs
        = std::vector< std::pair< std::string, std::string > >({{"coupon", "loyalty"},
                                                                {"coupon", "recent visit"},
                                                                {"loyalty", "renewal"},
                                                                {"loyalty", "recent visit"},
                                                                {"corporate customer", "loyalty"},
                                                                {"yearly consumption", "loyalty"}});
    for (const auto& [tail, head]: expected_arcs) {
      CHECK(bn.existsArc(tail, head));
    }
    // reversible: their orientation depends on the sizes of the CPTs
    auto expected_edges = std::vector< std::pair< std::string, std::string > >(
        {{"corporate customer", "yearly consumption"}, {"yearly consumption", "coupon"}});
    for (const auto& [x, y]: expected_edges) {
      CHECK((bn.existsArc(x, y) || bn.existsArc(y, x)));
    }
  }

  GUM_TEST(State) {
    gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/renewal.csv"));
    {
      auto state = learner.state();
      CHECK_EQ(state.size(), static_cast< gum::Size >(8));
      CHECK_EQ(std::get< 0 >(state[0]), "Filename");
      CHECK_EQ(std::get< 1 >(state[0]), GET_RESSOURCES_PATH("csv/renewal.csv"));

      CHECK_EQ(std::get< 0 >(state[1]), "Size");
      CHECK_EQ(std::get< 1 >(state[1]), "(50000,6)");

      CHECK_EQ(std::get< 0 >(state[2]), "Variables");
      CHECK((std::get< 1 >(state[2]))
            == ("loyalty[2], renewal[2], yearly consumption[5], corporate customer[2], "
                "coupon[2], recent visit[2]"));

      CHECK_EQ(std::get< 0 >(state[3]), "Induced types");
      CHECK_EQ(std::get< 1 >(state[3]), "True");

      CHECK_EQ(std::get< 0 >(state[4]), "Missing values");
      CHECK_EQ(std::get< 1 >(state[4]), "False");

      CHECK_EQ(std::get< 0 >(state[5]), "Algorithm");
      CHECK_EQ(std::get< 1 >(state[5]), "MIIC");

      CHECK_EQ(std::get< 0 >(state[6]), "Correction");
      CHECK_EQ(std::get< 1 >(state[6]), "MDL");

      CHECK_EQ(std::get< 0 >(state[7]), "Prior");
      CHECK_EQ(std::get< 1 >(state[7]), "-");

      //        CHECK_EQ(std::get< 0 >(state[5]), "Algorithm");
      //        CHECK_EQ(std::get< 1 >(state[5]), "Extended Greedy Hill Climbing");
      //
      //        CHECK_EQ(std::get< 0 >(state[6]), "Score");
      //        CHECK_EQ(std::get< 1 >(state[6]), "BDeu");
      //
      //        CHECK_EQ(std::get< 0 >(state[7]), "Prior");
      //        CHECK_EQ(std::get< 1 >(state[7]), "-");
    }

    learner.useMIIC();
    learner.useNMLCorrection();

    {
      auto state = learner.state();
      CHECK_EQ(state.size(), static_cast< gum::Size >(8));
      CHECK_EQ(std::get< 0 >(state[0]), "Filename");
      CHECK_EQ(std::get< 1 >(state[0]), GET_RESSOURCES_PATH("csv/renewal.csv"));

      CHECK_EQ(std::get< 0 >(state[1]), "Size");
      CHECK_EQ(std::get< 1 >(state[1]), "(50000,6)");

      CHECK_EQ(std::get< 0 >(state[2]), "Variables");
      CHECK((std::get< 1 >(state[2]))
            == ("loyalty[2], renewal[2], yearly consumption[5], corporate customer[2], "
                "coupon[2], recent visit[2]"));


      CHECK_EQ(std::get< 0 >(state[3]), "Induced types");
      CHECK_EQ(std::get< 1 >(state[3]), "True");

      CHECK_EQ(std::get< 0 >(state[4]), "Missing values");
      CHECK_EQ(std::get< 1 >(state[4]), "False");

      CHECK_EQ(std::get< 0 >(state[5]), "Algorithm");
      CHECK_EQ(std::get< 1 >(state[5]), "MIIC");

      CHECK_EQ(std::get< 0 >(state[6]), "Correction");
      CHECK_EQ(std::get< 1 >(state[6]), "NML");

      CHECK_EQ(std::get< 0 >(state[7]), "Prior");
      CHECK_EQ(std::get< 1 >(state[7]), "-");
    }

    learner.addPossibleEdge("loyalty", "renewal");
    learner.setSliceOrder({{"loyalty", "renewal"}, {"recent visit", "corporate customer"}});
    {
      auto state = learner.state();
      CHECK_EQ(state.size(), static_cast< gum::Size >(10));
      CHECK_EQ(std::get< 0 >(state[0]), "Filename");
      CHECK_EQ(std::get< 1 >(state[0]), GET_RESSOURCES_PATH("csv/renewal.csv"));

      CHECK_EQ(std::get< 0 >(state[1]), "Size");
      CHECK_EQ(std::get< 1 >(state[1]), "(50000,6)");

      CHECK_EQ(std::get< 0 >(state[2]), "Variables");
      CHECK((std::get< 1 >(state[2]))
            == ("loyalty[2], renewal[2], yearly consumption[5], corporate customer[2], "
                "coupon[2], recent visit[2]"));


      CHECK_EQ(std::get< 0 >(state[3]), "Induced types");
      CHECK_EQ(std::get< 1 >(state[3]), "True");

      CHECK_EQ(std::get< 0 >(state[4]), "Missing values");
      CHECK_EQ(std::get< 1 >(state[4]), "False");

      CHECK_EQ(std::get< 0 >(state[5]), "Algorithm");
      CHECK_EQ(std::get< 1 >(state[5]), "MIIC");

      CHECK_EQ(std::get< 0 >(state[6]), "Correction");
      CHECK_EQ(std::get< 1 >(state[6]), "NML");

      CHECK_EQ(std::get< 0 >(state[7]), "Prior");
      CHECK_EQ(std::get< 1 >(state[7]), "-");

      CHECK_EQ(std::get< 0 >(state[8]), "Constraint Possible Edges");
      CHECK_EQ(std::get< 1 >(state[8]), "{loyalty--renewal}");

      CHECK_EQ(std::get< 0 >(state[9]), "Constraint Slice Order");
      CHECK((std::get< 1 >(state[9]))
            == ("{corporate customer:1, renewal:0, loyalty:0, recent visit:1}"));
    }

    gum::DAG dag;
    dag.addNodes(learner.nbCols());
    dag.addArc(0, 1);
    learner.setInitialDAG(dag);
    {
      auto state = learner.state();
      CHECK_EQ(state.size(), static_cast< gum::Size >(11));
      CHECK_EQ(std::get< 0 >(state[10]), "Initial DAG");
      CHECK_EQ(std::get< 1 >(state[10]), "True");
    }
  }

  GUM_TEST(StateContinued) {
    gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/renewal.csv"));
    learner.setDatabaseWeight(1000);
    learner.useK2(std::vector< gum::NodeId >{5, 4, 3, 2, 1, 0});
    {
      auto state = learner.state();
      CHECK_EQ(state.size(), static_cast< gum::Size >(10));
      CHECK_EQ(std::get< 0 >(state[6]), "K2 order");
      CHECK((std::get< 1 >(state[6]))
            == ("recent visit, coupon, corporate customer, yearly consumption, renewal, loyalty"));

      CHECK_EQ(std::get< 0 >(state[9]), "Database weight");
      CHECK_EQ(std::get< 1 >(state[9]), "1000.000000");
    }
    learner.useScoreAIC();
    learner.useBDeuPrior();
    {
      auto state = learner.state();
      CHECK_EQ(state.size(), static_cast< gum::Size >(11));
      CHECK_EQ(std::get< 0 >(state[8]), "Prior");
      CHECK_NE(std::get< 2 >(state[8]), "");   // there is a comment about AIC versus BDeu
    }
  }

  GUM_TEST(_multicore) {
    gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia3.csv"));

    learner.useGreedyHillClimbing();
    learner.useScoreBIC();
    learner.useSmoothingPrior();

    const std::size_t k        = 5;
    const auto&       database = learner.database();
    const std::size_t dbsize   = database.nbRows();
    std::size_t       foldSize = dbsize / k;

    gum::learning::DBRowGeneratorSet    genset;
    gum::learning::DBRowGeneratorParser parser(database.handler(), genset);
    gum::learning::SmoothingPrior       prior(database);
    prior.setWeight(1);

    gum::learning::StructuralConstraintSetStatic< gum::learning::StructuralConstraintTotalOrder >
        invariable_constraint;
    gum::learning::StructuralConstraintSetStatic< gum::learning::StructuralConstraintDAG >
        struct_constraint;

    gum::learning::GreedyHillClimbing search;

    gum::learning::ScoreBIC         score(parser, prior);
    gum::learning::ParamEstimatorML estimator(parser, prior, score.internalPrior());
    for (std::size_t fold = 0; fold < k; fold++) {
      // create the ranges of rows over which we perform the learning
      const std::size_t unfold_deb = fold * foldSize;
      const std::size_t unfold_end = unfold_deb + foldSize;

      std::vector< std::pair< std::size_t, std::size_t > > ranges;
      if (fold == std::size_t(0)) {
        ranges.push_back(std::pair< std::size_t, std::size_t >(unfold_end, dbsize));
      } else {
        ranges.push_back(std::pair< std::size_t, std::size_t >(std::size_t(0), unfold_deb));

        if (fold != k - 1) {
          ranges.push_back(std::pair< std::size_t, std::size_t >(unfold_end, dbsize));
        }
      }

      for (auto nb_threads = std::size_t(1); nb_threads < std::size_t(24); ++nb_threads) {
        learner.useDatabaseRanges(ranges);
        learner.setNumberOfThreads(nb_threads);

        CHECK_EQ(learner.databaseRanges(), ranges);

        learner.clearDatabaseRanges();
        CHECK_NE(learner.databaseRanges(), ranges);

        learner.useCrossValidationFold(fold, k);
        CHECK_EQ(learner.databaseRanges(), ranges);

        gum::BayesNet< double > bn1 = learner.learnBN();


        score.setRanges(ranges);
        estimator.setRanges(ranges);
        gum::learning::GraphChangesSelector4DiGraph selector(score,
                                                             invariable_constraint,
                                                             struct_constraint);
        gum::BayesNet< double > bn2 = search.learnBN< double >(selector, estimator);

        CHECK_EQ(bn1.internalDag(), bn2.internalDag());

        gum::Instantiation I1;
        gum::Instantiation I2;

        for (auto& name: database.variableNames()) {
          I1.add(bn1.variableFromName(name));
          I2.add(bn2.variableFromName(name));
        }

        double            LL1   = 0.0;
        double            LL2   = 0.0;
        const std::size_t nbCol = database.nbVariables();
        parser.setRange(unfold_deb, unfold_end);
        while (parser.hasRows()) {
          const gum::learning::DBRow< gum::learning::DBTranslatedValue >& row = parser.row();
          for (std::size_t i = 0; i < nbCol; ++i) {
            I1.chgVal(i, row[i].discr_val);
            I2.chgVal(i, row[i].discr_val);
          }

          LL1 += bn1.log2JointProbability(I1) * row.weight();
          LL2 += bn2.log2JointProbability(I2) * row.weight();
        }

        CHECK_EQ(LL1, LL2);
      }
    }
  }

  GUM_TEST(MutualInformation) {
    gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia3.csv"));

    CHECK((learner.mutualInformation("lung_cancer", "smoking"))
          == doctest::Approx(0.0332346154587978).epsilon(GUM_SMALL_ERROR));

    learner.useNoCorrection();
    CHECK((learner.mutualInformation("lung_cancer", "smoking"))
          == doctest::Approx(0.0332346154587978).epsilon(GUM_SMALL_ERROR));

    learner.useMDLCorrection();
    CHECK((learner.mutualInformation("lung_cancer", "smoking"))
          == doctest::Approx(0.0332346154587978).epsilon(GUM_SMALL_ERROR));

    learner.useNMLCorrection();
    CHECK((learner.mutualInformation("lung_cancer", "smoking"))
          == doctest::Approx(0.0332346154587978).epsilon(GUM_SMALL_ERROR));

    learner.useNoCorrection();
    CHECK((learner.correctedMutualInformation("lung_cancer", "smoking"))
          == doctest::Approx(0.0332346154587978).epsilon(GUM_SMALL_ERROR));

    learner.useMDLCorrection();
    CHECK((learner.correctedMutualInformation("lung_cancer", "smoking"))
          == doctest::Approx(0.0279523).epsilon(GUM_SMALL_ERROR));

    learner.useNMLCorrection();
    CHECK((learner.correctedMutualInformation("lung_cancer", "smoking"))
          == doctest::Approx(0.0292368).epsilon(GUM_SMALL_ERROR));
  }

  GUM_TEST(ConditionalMutualInformation) {
    gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia3.csv"));

    CHECK((learner.mutualInformation("bronchitis", "lung_cancer", {"smoking"}))
          == doctest::Approx(0.00159046091867418).epsilon(GUM_SMALL_ERROR));

    learner.useNoCorrection();
    CHECK((learner.mutualInformation("bronchitis", "lung_cancer", {"smoking"}))
          == doctest::Approx(0.00159046091867418).epsilon(GUM_SMALL_ERROR));

    learner.useMDLCorrection();
    CHECK((learner.mutualInformation("bronchitis", "lung_cancer", {"smoking"}))
          == doctest::Approx(0.00159046091867418).epsilon(GUM_SMALL_ERROR));

    learner.useNMLCorrection();
    CHECK((learner.mutualInformation("bronchitis", "lung_cancer", {"smoking"}))
          == doctest::Approx(0.00159046091867418).epsilon(GUM_SMALL_ERROR));

    learner.useNoCorrection();
    CHECK((learner.correctedMutualInformation("bronchitis", "lung_cancer", {"smoking"}))
          == doctest::Approx(0.00159046091867418).epsilon(GUM_SMALL_ERROR));

    learner.useMDLCorrection();
    CHECK((learner.correctedMutualInformation("bronchitis", "lung_cancer", {"smoking"}))
          == doctest::Approx(-0.00897408).epsilon(GUM_SMALL_ERROR));

    learner.useNMLCorrection();
    CHECK((learner.correctedMutualInformation("bronchitis", "lung_cancer", {"smoking"}))
          == doctest::Approx(-0.00486096).epsilon(GUM_SMALL_ERROR));
  }

  GUM_TEST(learnParametersEM) {
    // default BN
    gum::BayesNet< double > bn;

    gum::LabelizedVariable b("b", "", {"0", "1"}), f("f", "", {"0", "1"}), w("w", "", {"0", "1"}),
        h("h", "", {"0", "1"});
    auto bb = bn.add(b);
    auto ff = bn.add(f);
    auto ww = bn.add(w);
    auto hh = bn.add(h);
    bn.addArc(bb, ff);
    bn.addArc(bb, ww);
    bn.addArc(bb, hh);

    bn.cpt(bb).fillWith({0.5, 0.5});
    bn.cpt(ww).fillWith({0.8, 0.2, 0.3, 0.7});
    bn.cpt(ff).fillWith({0.8, 0.2, 0.3, 0.7});
    bn.cpt(hh).fillWith({0.2, 0.8, 0.7, 0.3});

    gum::learning::BNLearner learner(GET_RESSOURCES_PATH("csv/paramEM.csv"), bn);
    CHECK_EQ(learner.hasMissingValues(), true);

    learner.useEM(1e-2);
    learner.useSmoothingPrior();
    learner.setVerbosity(true);
    auto bn1 = learner.learnParameters(bn.internalDag());
    CHECK_LE(1UL, learner.EMnbrIterations());

    for (auto node: bn.internalDag()) {
      const auto& cpt  = bn1.cpt(node);
      auto        cpt2 = cpt;
      cpt2.normalizeAsCPT();
      CHECK_EQ(cpt, cpt2);
    }
  }

  GUM_TEST(_DirichletFromBN) {
    _test_dirichlet(gum::BayesNet< double >::fastPrototype("A;B;C;D", 3));
    _test_dirichlet(gum::BayesNet< double >::fastPrototype("A->B->C->D", 3));
    _test_dirichlet(gum::BayesNet< double >::fastPrototype("A<-B<-C<-D", 3));
    _test_dirichlet(gum::BayesNet< double >::fastPrototype("A<-B<-C->D", 3));
    _test_dirichlet(gum::BayesNet< double >::fastPrototype("A<-B->C->D", 3));
  }

  GUM_TEST(MiicMandatoryArcWithForbiddenReverse) {
    // a mandatory arc whose reverse is also forbidden (here by the user): DuplicateElement in MIIC
    for (const bool miic: {true, false}) {
      gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia.csv"));
      if (miic) learner.useMIIC();
      else learner.usePC();
      learner.addMandatoryArc("smoking", "lung_cancer");
      learner.addForbiddenArc("lung_cancer", "smoking");
      gum::BayesNet< double > bn;
      CHECK_NOTHROW(bn = learner.learnBN());
      CHECK(bn.dag().existsArc(bn.idFromName("smoking"), bn.idFromName("lung_cancer")));
    }
  }

  GUM_TEST(LearnEssentialGraph) {
    {   // constraint-based: also the CPDAG of the learned DAG (the learned PDAG is learnPDAG())
      gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia.csv"));
      learner.useMIIC();
      const auto eg = learner.learnEssentialGraph();
      const auto cp = gum::graph::cpdag(learner.learnDAG()).graph();
      CHECK(eg.arcs() == cp.arcs());
      CHECK(eg.edges() == cp.edges());
      CHECK_EQ(eg.nameFromId(learner.idFromName("smoking")), "smoking");
    }
    {   // score-based: the CPDAG of the learned DAG
      gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia.csv"));
      learner.useGreedyHillClimbing();
      const auto eg = learner.learnEssentialGraph();
      const auto cp = gum::graph::cpdag(learner.learnDAG()).graph();
      CHECK(eg.arcs() == cp.arcs());
      CHECK(eg.edges() == cp.edges());
      CHECK(eg.cpdag().contains(learner.learnDAG()));
      CHECK_EQ(eg.idFromName("bronchitis"), learner.idFromName("bronchitis"));
    }
  }

  GUM_TEST(NoCycleTest24) {
    gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/24.csv"));
    // used to raise a undirected cycle exception
    GUM_CHECK_ASSERT_THROWS_NOTHING(auto bn = learner.learnBN(););
  }

  GUM_TEST(NoCycleTest125) {
    gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/bn125.csv"));
    GUM_CHECK_ASSERT_THROWS_NOTHING(auto bn = learner.learnBN(););
  }

  GUM_TEST(NoParentNoChildrenTest) {
    {
      gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia.csv"));
      auto                               bn = learner.learnBN();
      CHECK_LT(static_cast< gum::Size >(0), bn.parents("smoking").size());
      // visit_to_Asia-tuberculosis is reversible: its orientation depends on the sizes of the CPTs
      CHECK_LT(static_cast< gum::Size >(0),
               bn.parents("visit_to_Asia").size() + bn.children("visit_to_Asia").size());
    }
    {
      gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia.csv"));
      learner.addNoParentNode("smoking");
      auto bn = learner.learnBN();
      CHECK_EQ(static_cast< gum::Size >(0), bn.parents("smoking").size());
    }
    {
      gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia.csv"));
      learner.addNoChildrenNode("visit_to_Asia");
      auto bn = learner.learnBN();
      CHECK_EQ(static_cast< gum::Size >(0), bn.children("visit_to_Asia").size());
    }
  }

  GUM_TEST(CopyState) {
    gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia.csv"));
    learner.addNoChildrenNode("visit_to_Asia");
    learner.addNoParentNode("smoking");
    learner.addMandatoryArc("visit_to_Asia", "bronchitis");

    auto state = learner.state();

    gum::learning::BNLearner< double > learner2(GET_RESSOURCES_PATH("csv/asia.csv"));
    learner2.copyState(learner);

    auto state2 = learner2.state();
    CHECK_EQ(state.size(), state2.size());
    for (gum::Size i = 0; i < state.size(); ++i) {
      CHECK_EQ(std::get< 0 >(state[i]), std::get< 0 >(state2[i]));
      CHECK_EQ(std::get< 1 >(state[i]), std::get< 1 >(state2[i]));
    }
  }

  GUM_TEST(CopyStateMixedNames) {
    gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia.csv"));
    learner.addNoChildrenNode("visit_to_Asia");
    learner.addNoParentNode("smoking");
    learner.addMandatoryArc("visit_to_Asia", "bronchitis");

    auto state = learner.state();

    gum::learning::BNLearner< double > learner2(GET_RESSOURCES_PATH("csv/asia_mixednames.csv"));
    learner2.copyState(learner);

    auto state2 = learner2.state();
    CHECK_EQ(state.size(), state2.size());
    for (gum::Size i = 0; i < state.size(); ++i) {
      const auto& key = std::get< 0 >(state[i]);
      const auto& val = std::get< 1 >(state[i]);
      if ((key == "Filename") || (key == "Variables")) continue;
      CHECK_EQ(key, std::get< 0 >(state2[i]));
      CHECK_EQ(val, std::get< 1 >(state2[i]));
    }
  }

  GUM_TEST(_mapping_DBCOLUMN_NODEID) {
    gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/XYZ.csv"));
    auto                               bn  = gum::BayesNet< double >::fastPrototype("Y->X;Z");
    auto                               bn2 = learner.learnParameters(bn);

    for (const auto& arc: bn.arcs()) {
      CHECK(bn2.existsArc(bn2.idFromName(bn.variable(arc.tail()).name()),
                          bn2.idFromName(bn.variable(arc.head()).name())));
    }
  }

  GUM_TEST(NonRegressionGHCWithInitialDAG) {
    // Regression: GHC raised DuplicateElement when setInitialDAG was called
    // with a DAG from a large network (alarm, 37 nodes).
    const auto initial_bn = gum::BayesNet< double >::fastPrototype(
        "VENTTUBE{ZERO|LOW|NORMAL|HIGH}->MINVOL{ZERO|LOW|NORMAL|HIGH};"
        "HYPOVOLEMIA{TRUE|FALSE}->LVEDVOLUME{LOW|NORMAL|HIGH};"
        "CO{LOW|NORMAL|HIGH}->BP{LOW|NORMAL|HIGH};"
        "LVFAILURE{TRUE|FALSE}->LVEDVOLUME;"
        "PAP{LOW|NORMAL|HIGH}->PULMEMBOLUS{TRUE|FALSE};"
        "VENTALV{ZERO|LOW|NORMAL|HIGH}->ARTCO2{LOW|NORMAL|HIGH};"
        "PULMEMBOLUS->SHUNT{NORMAL|HIGH};"
        "HISTORY{TRUE|FALSE}->LVFAILURE;"
        "ERRCAUTER{TRUE|FALSE}->HREKG{LOW|NORMAL|HIGH};"
        "VENTLUNG{ZERO|LOW|NORMAL|HIGH}->EXPCO2{ZERO|LOW|NORMAL|HIGH};"
        "MINVOL->VENTLUNG;"
        "MINVOLSET{LOW|NORMAL|HIGH}->VENTMACH{ZERO|LOW|NORMAL|HIGH};"
        "PRESS{ZERO|LOW|NORMAL|HIGH}->KINKEDTUBE{TRUE|FALSE};"
        "ARTCO2->EXPCO2;"
        "ANAPHYLAXIS{TRUE|FALSE}->TPR{LOW|NORMAL|HIGH};"
        "INTUBATION{NORMAL|ESOPHAGEAL|ONESIDED}->SHUNT;"
        "ARTCO2->CATECHOL{NORMAL|HIGH};"
        "LVEDVOLUME->PCWP{LOW|NORMAL|HIGH};"
        "FIO2{LOW|NORMAL}->PVSAT{LOW|NORMAL|HIGH};"
        "HR{LOW|NORMAL|HIGH}->HREKG;"
        "VENTTUBE->PRESS;"
        "DISCONNECT{TRUE|FALSE}->VENTTUBE;"
        "VENTALV->PVSAT;"
        "LVFAILURE->STROKEVOLUME{LOW|NORMAL|HIGH};"
        "HYPOVOLEMIA->STROKEVOLUME;"
        "STROKEVOLUME->CO;"
        "ERRCAUTER->HRSAT{LOW|NORMAL|HIGH};"
        "TPR->CATECHOL;"
        "VENTMACH->VENTTUBE;"
        "PVSAT->SAO2{LOW|NORMAL|HIGH};"
        "TPR->BP;"
        "STROKEVOLUME->LVEDVOLUME;"
        "CATECHOL->HR;"
        "HR->HRSAT;"
        "LVEDVOLUME->CVP{LOW|NORMAL|HIGH};"
        "HR->HRBP{LOW|NORMAL|HIGH};"
        "VENTALV->INTUBATION;"
        "SHUNT->SAO2;"
        "HRSAT->HREKG;"
        "HR->CO;"
        "MINVOL->VENTALV;"
        "VENTLUNG->VENTALV;"
        "ERRLOWOUTPUT{TRUE|FALSE}->HRBP;"
        "INSUFFANESTH{TRUE|FALSE}");

    gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/alarm.csv"));
    learner.useGreedyHillClimbing();
    learner.useNMLCorrection();
    learner.useScoreBDeu();
    learner.setInitialDAG(initial_bn.dag());
    const auto bn4 = learner.learnBN();
    CHECK_EQ(bn4.size(), static_cast< gum::Size >(37));
  }

  // non-regression (#208): the constraint-based algorithms do not ignore the maximum indegree
  GUM_TEST(ConstraintBasedLearnDAGChecksTheMaxIndegree) {
    using Learner = gum::learning::BNLearner< double >;
    for (const auto& select: {+[](Learner& l) { l.usePC(); },
                              +[](Learner& l) { l.useFCI(); },
                              +[](Learner& l) { l.useMIIC(); }}) {
      Learner learner(GET_RESSOURCES_PATH("csv/asia3.csv"));
      select(learner);
      const auto dag        = learner.learnDAG();
      gum::Size  maxParents = 0;
      for (const auto node: dag.nodes())
        maxParents = std::max(maxParents, dag.parents(node).size());
      CHECK_LT(0u, maxParents);

      // a bound that the learned DAG satisfies changes nothing, even when it is reached (an
      // off-by-one error would show)
      learner.setMaxIndegree(maxParents);
      CHECK_EQ(learner.learnDAG().arcs(), dag.arcs());

      CHECK(!learner.maxIndegreeExceeded());

      // no edge can be kept with no parent at all: the bound cannot be satisfied
      learner.setMaxIndegree(0);
      CHECK_EQ(learner.errorOnExceededMaxIndegree(),
               gum::config().typed< bool >("learning", "errorOnExceededMaxIndegree"));
      learner.setErrorOnExceededMaxIndegree(true);
      CHECK_THROWS_AS(learner.learnDAG(), gum::OperationNotAllowed);
      CHECK_THROWS_AS(learner.learnBN(), gum::OperationNotAllowed);
      GUM_CHECK_ASSERT_THROWS_NOTHING(learner.learnPDAG());

      // ... or the DAG is returned, the excess being recorded: the edges are kept (the bound only
      // prevents some orientations of v-structures)
      learner.setErrorOnExceededMaxIndegree(false);
      const auto exceeding = learner.learnDAG();
      CHECK(learner.maxIndegreeExceeded());
      CHECK_EQ(exceeding.sizeArcs(), dag.sizeArcs());
      for (const auto& arc: dag.arcs())
        CHECK((exceeding.existsArc(arc.tail(), arc.head())
               || exceeding.existsArc(arc.head(), arc.tail())));
      GUM_CHECK_ASSERT_THROWS_NOTHING(learner.learnBN());
      CHECK(learner.maxIndegreeExceeded());
      // the indicator is about the last learning: a PDAG is not checked
      GUM_CHECK_ASSERT_THROWS_NOTHING(learner.learnPDAG());
      CHECK(!learner.maxIndegreeExceeded());
      GUM_CHECK_ASSERT_THROWS_NOTHING(learner.learnDAG());
      CHECK(learner.maxIndegreeExceeded());

      // the option is kept by a copy of the learner
      Learner copy(learner);
      CHECK(!copy.errorOnExceededMaxIndegree());
    }
  }

  // non-regression (#206): a structural constraint compatible with a collider does not hide it
  GUM_TEST(ConstraintBasedLearningKeepsCollidersCompatibleWithConstraints) {
    using Learner       = gum::learning::BNLearner< double >;
    const std::string L = "lung_cancer";
    const std::string T = "tuberculosis";
    const std::string E = "tuberculos_or_cancer";

    for (const auto& select: {+[](Learner& l) { l.usePC(); },
                              +[](Learner& l) { l.useFCI(); },
                              +[](Learner& l) { l.useMIIC(); }}) {
      for (const auto& constrain:
           {+[](Learner&) {},
            +[](Learner& l) { l.addMandatoryArc("tuberculosis", "tuberculos_or_cancer"); },
            +[](Learner& l) {
              l.addForbiddenArc("lung_cancer", "tuberculosis");
              l.addForbiddenArc("tuberculosis", "lung_cancer");
            }}) {
        Learner learner(GET_RESSOURCES_PATH("csv/asia3.csv"));
        select(learner);
        constrain(learner);
        const auto pdag = learner.learnPDAG();
        CHECK(pdag.existsArc(learner.idFromName(L), learner.idFromName(E)));
        CHECK(pdag.existsArc(learner.idFromName(T), learner.idFromName(E)));
      }
    }
  }

  GUM_TEST(CopiesKeepTheConstraintBasedState) {
    using Learner = gum::learning::BNLearner< double >;
    // copyState: the parameters of FCI
    Learner learner(GET_RESSOURCES_PATH("csv/asia3.csv"));
    learner.useFCI();
    learner.setFCIErrorOnInvalidPAG(!learner.fciErrorOnInvalidPAG());
    Learner other(GET_RESSOURCES_PATH("csv/asia3.csv"));
    other.copyState(learner);
    CHECK_EQ(other.fciErrorOnInvalidPAG(), learner.fciErrorOnInvalidPAG());

    // a copy keeps whether the last learned DAG exceeded the max indegree, for each algorithm
    for (const auto& select: {+[](Learner& l) { l.usePC(); },
                              +[](Learner& l) { l.useFCI(); },
                              +[](Learner& l) { l.useMIIC(); }}) {
      Learner exceeding(GET_RESSOURCES_PATH("csv/asia3.csv"));
      select(exceeding);
      exceeding.setMaxIndegree(0);
      exceeding.setErrorOnExceededMaxIndegree(false);
      exceeding.learnDAG();
      REQUIRE(exceeding.maxIndegreeExceeded());
      const Learner copy(exceeding);
      CHECK(copy.maxIndegreeExceeded());
      Learner assigned(GET_RESSOURCES_PATH("csv/asia3.csv"));
      assigned = exceeding;
      CHECK(assigned.maxIndegreeExceeded());
    }
  }

  GUM_TEST(LearnParametersUsesTheCurrentScore) {
    // after a structure learning, the parameters take into account the internal prior of the
    // current score, even if the score was changed after the structure learning
    gum::DAG dag;
    for (gum::NodeId i = 0; i < 8; ++i)
      dag.addNodeWithId(i);
    for (gum::NodeId i = 0; i < 7; ++i)
      dag.addArc(i, i + 1);

    gum::learning::BNLearner< double > changed(GET_RESSOURCES_PATH("csv/asia3.csv"));
    changed.useScoreK2();
    changed.learnBN();
    changed.useScoreBDeu();
    const auto bn_changed = changed.learnParameters(dag);

    gum::learning::BNLearner< double > direct(GET_RESSOURCES_PATH("csv/asia3.csv"));
    direct.useScoreBDeu();
    direct.learnBN();
    const auto bn_direct = direct.learnParameters(dag);

    for (const auto node: dag.nodes()) {
      const auto& cpt_changed = bn_changed.cpt(node);
      const auto& cpt_direct  = bn_direct.cpt(node);
      // both networks have their own variables, in the same order: parse them in lockstep
      gum::Instantiation inst_direct(cpt_direct);
      for (gum::Instantiation inst(cpt_changed); !inst.end(); ++inst, ++inst_direct)
        CHECK_EQ(cpt_changed.get(inst),
                 doctest::Approx(cpt_direct.get(inst_direct)).epsilon(1e-12));
    }
  }

  GUM_TEST(ScorefNMLIsTheLogLikelihoodMinusTheNMLRegret) {
    gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia3.csv"));
    learner.useGreedyHillClimbing();   // the score is only reported for score-based algorithms
    CHECK_EQ(&learner.useScorefNML(), &learner);

    const auto scoreOf = [](const gum::learning::BNLearner< double >& l) {
      for (const auto& [key, value, comment]: l.state())
        if (key == "Score") return value;
      return std::string();
    };
    CHECK_EQ(scoreOf(learner), "fNML");
    const gum::learning::BNLearner< double > copy(learner);
    CHECK_EQ(scoreOf(copy), "fNML");

    // log2 of the normalizing sum of the NML distribution of a binary variable over n records:
    // C(2, n) = sum_h binom(n, h) (h/n)^h ((n-h)/n)^(n-h), computed in log space
    const auto log2C2 = [](double n) {
      double sum = 0.0;
      for (double h = 0.0; h <= n; ++h) {
        double lterm = std::lgamma(n + 1) - std::lgamma(h + 1) - std::lgamma(n - h + 1);
        if (h > 0) lterm += h * std::log(h / n);
        if (h < n) lterm += (n - h) * std::log((n - h) / n);
        sum += std::exp(lterm);
      }
      return std::log2(sum);
    };

    // asia3.csv has 934 records: the regret is read from a precomputed table (n < 1000), whose
    // entries are within 1e-6 bit of the exact values
    const std::vector< std::string > target{"lung_cancer"};
    const std::vector< std::string > parents{"smoking"};
    double                           regret = 0.0;
    for (const double n_j: learner.rawPseudoCount(parents))
      regret += log2C2(n_j);
    CHECK(std::abs(learner.score(target[0], parents)
                   - (learner.logLikelihood(target, parents) - regret))
          < 1e-5);
    CHECK(std::abs(learner.score(target[0]) - (learner.logLikelihood(target) - log2C2(934.0)))
          < 1e-5);
  }

  GUM_TEST(TotalOrderByNames) {
    gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia3.csv"));
    learner.useGreedyHillClimbing();
    // the reverse of the columns: every arc goes from a variable to a later one in this order
    std::vector< std::string > order(learner.names().rbegin(), learner.names().rend());
    learner.setTotalOrder(order);
    const auto bn = learner.learnBN();
    CHECK(bn.sizeArcs() > 0);
    const auto pos = [&order, &bn](gum::NodeId node) {
      return std::find(order.begin(), order.end(), bn.variable(node).name()) - order.begin();
    };
    for (const auto& arc: bn.arcs())
      CHECK(pos(arc.tail()) < pos(arc.head()));

    CHECK_THROWS_AS(learner.setTotalOrder(std::vector< std::string >{"smoking", "unknown"}),
                    const gum::MissingVariableInDatabase&);
    CHECK_THROWS_AS(learner.setTotalOrder(std::vector< std::string >{"smoking", "smoking"}),
                    const gum::DuplicateElement&);
  }

  GUM_TEST(TemplateWithNonContiguousIds) {
    // the ids of the template are not the positions of the variables in the database: a learner
    // built on a template whose ids are {0, 2, 3} gives the same results as the one on the same
    // template with ids {0, 1, 2}
    const std::vector< std::string > names = {"smoking", "lung_cancer", "bronchitis"};
    const auto templateWithIds             = [&names](const std::vector< gum::NodeId >& ids) {
      gum::BayesNet< double > bn;
      for (std::size_t i = 0; i < names.size(); ++i)
        bn.add(gum::LabelizedVariable(names[i], names[i], {"false", "true"}), ids[i]);
      return bn;
    };
    const auto contiguous = templateWithIds({0, 1, 2});
    const auto holes      = templateWithIds({0, 2, 3});

    gum::learning::BNLearner< double > ref(GET_RESSOURCES_PATH("csv/asia3.csv"), contiguous);
    gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia3.csv"), holes);
    for (const auto& name: names) {
      CHECK_EQ(learner.idFromName(name), holes.idFromName(name));
      CHECK_EQ(learner.nameFromId(holes.idFromName(name)), name);
      CHECK_EQ(learner.domainSize(holes.idFromName(name)), gum::Size(2));
    }
    CHECK_THROWS_AS(learner.domainSize(gum::NodeId(1)), const gum::NotFound&);
    CHECK_NOTHROW(learner.state());

    using S = std::vector< std::string >;
    CHECK_EQ(learner.chi2("smoking", "bronchitis", S{"lung_cancer"}),
             ref.chi2("smoking", "bronchitis", S{"lung_cancer"}));
    CHECK_EQ(learner.G2("smoking", "bronchitis", S{"lung_cancer"}),
             ref.G2("smoking", "bronchitis", S{"lung_cancer"}));
    CHECK_EQ(learner.logLikelihood(S{"smoking"}, S{"bronchitis"}),
             doctest::Approx(ref.logLikelihood(S{"smoking"}, S{"bronchitis"})));
    CHECK_EQ(learner.mutualInformation("smoking", "lung_cancer"),
             doctest::Approx(ref.mutualInformation("smoking", "lung_cancer")));
    CHECK_EQ(learner.correctedMutualInformation("smoking", "lung_cancer"),
             doctest::Approx(ref.correctedMutualInformation("smoking", "lung_cancer")));
    CHECK_EQ(learner.rawPseudoCount(S{"smoking", "bronchitis"}),
             ref.rawPseudoCount(S{"smoking", "bronchitis"}));
    CHECK_EQ(learner.score("smoking", S{"bronchitis"}),
             doctest::Approx(ref.score("smoking", S{"bronchitis"})));

    const auto arcsByName = [](const gum::BayesNet< double >& bn) {
      std::set< std::pair< std::string, std::string > > res;
      for (const auto& arc: bn.arcs())
        res.insert({bn.variable(arc.tail()).name(), bn.variable(arc.head()).name()});
      return res;
    };
    for (const bool miic: {false, true}) {
      if (miic) {
        ref.useMIIC();
        learner.useMIIC();
      } else {
        ref.useGreedyHillClimbing();
        learner.useGreedyHillClimbing();
      }
      const auto bn_ref = ref.learnBN();
      const auto bn     = learner.learnBN();
      for (const auto& name: names)
        CHECK_EQ(bn.idFromName(name), holes.idFromName(name));   // the ids of the template are kept
      if (miic) {
        // edges outside v-structures (here, all) are oriented by the hash table order of the nodes,
        // hence by their ids: only the skeletons are compared
        const auto skeleton = [&arcsByName](const gum::BayesNet< double >& b) {
          std::set< std::set< std::string > > res;
          for (const auto& [t, h]: arcsByName(b))
            res.insert({t, h});
          return res;
        };
        CHECK_EQ(skeleton(bn), skeleton(bn_ref));
      } else {
        CHECK_EQ(arcsByName(bn), arcsByName(bn_ref));
        for (const auto& name: names)
          CHECK_EQ(bn.cpt(name).toString(), bn_ref.cpt(name).toString());
      }
    }

    // the parameters of a given structure, and a constraint given by ids
    gum::DAG dag;
    for (const auto node: holes.nodes())
      dag.addNodeWithId(node);
    dag.addArc(holes.idFromName("smoking"), holes.idFromName("bronchitis"));
    const auto params = learner.learnParameters(dag);
    CHECK(params.existsArc("smoking", "bronchitis"));
    learner.useGreedyHillClimbing();
    learner.addForbiddenArc(holes.idFromName("smoking"), holes.idFromName("bronchitis"));
    learner.addForbiddenArc(holes.idFromName("bronchitis"), holes.idFromName("smoking"));
    const auto constrained = learner.learnBN();
    CHECK_FALSE(constrained.existsArc("smoking", "bronchitis"));
    CHECK_FALSE(constrained.existsArc("bronchitis", "smoking"));
  }

  GUM_TEST(RepeatedVariablesInTheStatistics) {
    gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia3.csv"));
    using Ids = std::vector< gum::NodeId >;

    CHECK_EQ(learner.mutualInformation(0, 1, Ids{2, 2}), learner.mutualInformation(0, 1, Ids{2}));
    CHECK_EQ(learner.correctedMutualInformation(0, 1, Ids{2, 2}),
             learner.correctedMutualInformation(0, 1, Ids{2}));
    CHECK_EQ(learner.chi2(0, 1, Ids{2, 2}), learner.chi2(0, 1, Ids{2}));
    CHECK_EQ(learner.G2(0, 1, Ids{2, 2}), learner.G2(0, 1, Ids{2}));
    CHECK_EQ(learner.logLikelihood(Ids{0}, Ids{2, 2}), learner.logLikelihood(Ids{0}, Ids{2}));

    CHECK_THROWS_AS(learner.mutualInformation(0, 0), const gum::DuplicateElement&);
    CHECK_THROWS_AS(learner.mutualInformation(0, 1, Ids{1}), const gum::DuplicateElement&);
    CHECK_THROWS_AS(learner.correctedMutualInformation(0, 0), const gum::DuplicateElement&);
    CHECK_THROWS_AS(learner.chi2(0, 0), const gum::DuplicateElement&);
    CHECK_THROWS_AS(learner.G2(0, 1, Ids{2, 0}), const gum::DuplicateElement&);
    CHECK_THROWS_AS(learner.logLikelihood(Ids{0, 0}), const gum::DuplicateElement&);

    CHECK_EQ(learner.score(0, Ids{2, 2}), learner.score(0, Ids{2}));
    CHECK_THROWS_AS(learner.score(0, Ids{2, 0}), const gum::DuplicateElement&);
    CHECK_THROWS_AS(learner.rawPseudoCount(Ids{0, 1, 0}), const gum::DuplicateElement&);
  }

  GUM_TEST(DirichletPriorFromABayesNetIsReadByNames) {
    // the same CPTs (the variables of b are found by their names in a)
    const auto checkSameCPTs
        = [](const gum::BayesNet< double >& a, const gum::BayesNet< double >& b) {
            for (const auto node: a.nodes()) {
              const auto&           name = a.variable(node).name();
              gum::Tensor< double > other(a.cpt(name));
              other.fillWith(b.cpt(name));
              gum::Instantiation inst(other);
              for (inst.setFirst(); !inst.end(); inst.inc())
                CHECK_EQ(other.get(inst), doctest::Approx(a.cpt(name).get(inst)).epsilon(1e-10));
            }
          };

    // the priors are learned by other learners: learnParameters depends on a previous learnBN
    const auto prior
        = gum::learning::BNLearner< double >(GET_RESSOURCES_PATH("csv/asia3.csv")).learnBN();
    gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia3.csv"));
    const auto&                        names = learner.names();
    gum::BayesNet< double > reversed;   // the prior, its variables added in reverse order
    for (auto i = names.size(); i-- > 0;)
      reversed.add(prior.variable(names[i]));
    for (const auto& arc: prior.arcs())
      reversed.addArc(prior.variable(arc.tail()).name(), prior.variable(arc.head()).name());
    for (const auto& name: names)
      reversed.cpt(name).fillWith(prior.cpt(name));
    REQUIRE_NE(reversed.idFromName(names[0]), prior.idFromName(names[0]));

    gum::DAG dag;
    for (gum::NodeId id = 0; id < names.size(); ++id)
      dag.addNodeWithId(id);
    dag.addArc(0, 1);
    learner.useDirichletPrior(prior, 1000.);
    const auto byPrior = learner.learnParameters(dag);
    learner.useDirichletPrior(reversed, 1000.);
    const auto byReversed = learner.learnParameters(dag);
    checkSameCPTs(byPrior, byReversed);

    // a copy of the learner keeps its prior
    gum::learning::BNLearner< double > copy(learner);
    checkSameCPTs(byPrior, copy.learnParameters(dag));

    // a column missing in the prior, or other labels
    CHECK_THROWS_AS(
        learner.useDirichletPrior(gum::BayesNet< double >::fastPrototype("smoking->lung_cancer"),
                                  10.),
        const gum::NotFound&);
    gum::BayesNet< double > relabeled;
    for (const auto& name: names) {
      const auto& var = prior.variable(name);
      if (name == names[0])
        relabeled.add(gum::LabelizedVariable(name, name, {var.label(1), var.label(0)}));
      else relabeled.add(var);
    }
    CHECK_THROWS_AS(learner.useDirichletPrior(relabeled, 10.), const gum::InvalidArgument&);

    // a template whose ids are not the positions of the columns
    const std::vector< std::string > some = {"smoking", "lung_cancer", "bronchitis"};
    const auto templateWithIds            = [&some](const std::vector< gum::NodeId >& ids) {
      gum::BayesNet< double > bn;
      for (std::size_t i = 0; i < some.size(); ++i)
        bn.add(gum::LabelizedVariable(some[i], some[i], {"false", "true"}), ids[i]);
      bn.addArc("smoking", "lung_cancer");
      return bn;
    };
    const auto contiguous = templateWithIds({0, 1, 2});
    const auto holes      = templateWithIds({0, 2, 3});
    const auto someprior
        = gum::learning::BNLearner< double >(GET_RESSOURCES_PATH("csv/asia3.csv"), contiguous)
              .learnParameters(contiguous.dag());
    gum::learning::BNLearner< double > ref(GET_RESSOURCES_PATH("csv/asia3.csv"), contiguous);
    ref.useDirichletPrior(someprior, 1000.);
    gum::learning::BNLearner< double > withHoles(GET_RESSOURCES_PATH("csv/asia3.csv"), holes);
    withHoles.useDirichletPrior(someprior, 1000.);
    checkSameCPTs(ref.learnParameters(contiguous.dag()), withHoles.learnParameters(holes.dag()));
  }

  GUM_TEST(NamesAndIdsOfTheColumns) {
    gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia3.csv"));

    for (gum::NodeId id = 0; id < learner.database().nbVariables(); ++id)
      CHECK_EQ(learner.idFromName(learner.nameFromId(id)), id);

    CHECK_THROWS_AS(learner.idFromName("absent"), const gum::MissingVariableInDatabase&);
    CHECK_THROWS_AS(learner.idFromName(""), const gum::MissingVariableInDatabase&);
    CHECK_THROWS_AS(learner.nameFromId(gum::NodeId(99)), const gum::MissingVariableInDatabase&);
    CHECK_THROWS_AS(learner.chi2("smoking", "absent"), const gum::MissingVariableInDatabase&);
  }

  GUM_TEST(ConstantColumnIsRefusedWhenTheBNIsCreated) {
    // a constant column would give a variable with a single state, which no BN accepts
    const std::string file = GET_RESSOURCES_PATH("outputs/learner_constant.csv");
    {
      std::ofstream os(file);
      os << "X,Y,C\n0,1,c\n1,0,c\n0,0,c\n1,1,c\n0,1,c\n";
    }
    gum::learning::BNLearner< double > learner(file);
    // the statistics on the other columns stay available
    CHECK_NOTHROW(learner.chi2("X", "Y"));
    try {
      learner.learnBN();
      CHECK(false);
    } catch (const gum::OperationNotAllowed& e) {
      CHECK(e.errorContent().find("variable C ") != std::string::npos);
    }
  }

  GUM_TEST(TooLargeCPTIsRefusedBeforeItsAllocation) {
    // learning.maxCPTSize is read when the learner is created
    ConfigurationGuard guard;
    gum::config().set("learning", "maxCPTSize", "8");
    gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia.csv"));
    gum::config().set("learning", "maxCPTSize", "1000");

    const auto id = [&learner](const std::string& name) { return learner.idFromName(name); };
    gum::DAG   dag;
    for (gum::NodeId node = 0; node < learner.database().nbVariables(); ++node)
      dag.addNodeWithId(node);
    // 2 binary parents of a binary node: 8 parameters, accepted
    dag.addArc(id("smoking"), id("dyspnoea"));
    dag.addArc(id("bronchitis"), id("dyspnoea"));
    CHECK_NOTHROW(learner.learnParameters(dag));

    // a 3rd one: 16 parameters, refused
    dag.addArc(id("lung_cancer"), id("dyspnoea"));
    try {
      learner.learnParameters(dag);
      CHECK(false);
    } catch (const gum::SizeError& e) {
      CHECK(e.errorContent().find("The CPT of dyspnoea (3 parents)") != std::string::npos);
      CHECK(e.errorContent().find("more than 8 parameters") != std::string::npos);
    }
  }

  // the content of a learner's database, encoded by columns (labels by order of first appearance)
  struct EncodedDatabase {
    std::vector< std::vector< std::int32_t > > codes;
    std::vector< gum::learning::DBColumn >     columns;

    explicit EncodedDatabase(const gum::learning::DatabaseTable& db) : codes(db.nbVariables()) {
      for (std::size_t k = 0; k < codes.size(); ++k) {
        std::vector< std::string > labels;
        for (const auto& row: db.content()) {
          if (db.translator(k).isMissingValue(row[k])) {
            codes[k].push_back(-1);
            continue;
          }
          const auto label = db.translator(k).translateBack(row[k]);
          const auto pos   = std::find(labels.begin(), labels.end(), label);
          codes[k].push_back(std::int32_t(pos - labels.begin()));
          if (pos == labels.end()) labels.push_back(label);
        }
        columns.push_back({labels, codes[k]});
      }
    }
  };

  static void checkSameDatabases(const gum::learning::DatabaseTable& expected,
                                 const gum::learning::DatabaseTable& db) {
    CHECK_EQ(db.variableNames(), expected.variableNames());
    REQUIRE_EQ(db.nbRows(), expected.nbRows());
    for (std::size_t k = 0; k < expected.nbVariables(); ++k)
      CHECK((db.variable(k) == expected.variable(k)));
    std::size_t nb_differences = 0;
    for (std::size_t i = 0; i < expected.nbRows(); ++i) {
      if (db.hasMissingValues(i) != expected.hasMissingValues(i)) ++nb_differences;
      for (std::size_t k = 0; k < expected.nbVariables(); ++k)
        if (db.content()[i][k].discr_val != expected.content()[i][k].discr_val) ++nb_differences;
    }
    CHECK_EQ(nb_differences, std::size_t(0));
  }

  GUM_TEST(ColumnsGiveTheSameLearnerAsTheCSVFile) {
    for (const std::string file: {GET_RESSOURCES_PATH("csv/asia.csv"),
                                  GET_RESSOURCES_PATH("csv/alarm.csv"),
                                  GET_RESSOURCES_PATH("csv/database_missingvalue.csv")}) {
      for (const bool induceTypes: {true, false}) {
        gum::learning::BNLearner< double >      expected(file, {"?"}, induceTypes);
        const EncodedDatabase                   encoded(expected.database());
        gum::learning::DBInitializerFromColumns source(expected.names(), encoded.columns);
        gum::learning::BNLearner< double >      learner(source, {"?"}, induceTypes);
        checkSameDatabases(expected.database(), learner.database());
        CHECK_EQ(learner.domainSizes(), expected.domainSizes());

        // any other source of data
        gum::learning::DBInitializerFromCSV csvSource(file);
        gum::learning::BNLearner< double >  fromCSV(csvSource, {"?"}, induceTypes);
        checkSameDatabases(expected.database(), fromCSV.database());
      }
    }
  }

  GUM_TEST(ColumnsWithATemplateBN) {
    const std::string                  file = GET_RESSOURCES_PATH("csv/asia.csv");
    gum::learning::BNLearner< double > learner(file);
    const auto                         full = learner.learnBN();

    // a part of the variables, in another order than the columns
    gum::BayesNet< double > bn;
    bn.add(full.variableFromName("lung_cancer"));
    bn.add(full.variableFromName("smoking"));
    bn.addArc("smoking", "lung_cancer");

    const EncodedDatabase                   encoded(learner.database());
    gum::learning::DBInitializerFromColumns source(learner.names(), encoded.columns);
    gum::learning::BNLearner< double >      expected(file, bn);
    gum::learning::BNLearner< double >      fromColumns(source, bn);
    checkSameDatabases(expected.database(), fromColumns.database());
    CHECK_EQ(fromColumns.learnParameters(bn.dag()), expected.learnParameters(bn.dag()));

    bn.add(gum::RangeVariable("absent", "", 0, 1));
    CHECK_THROWS_AS(gum::learning::BNLearner< double >(source, bn),
                    const gum::MissingVariableInDatabase&);
  }

  // two columns: x with the given labels, y with 2 labels
  static gum::learning::BNLearner< double > learnerOf(const std::vector< std::string >& labels) {
    std::vector< std::int32_t > x, y;
    for (int i = 0; i < 120; ++i) {
      x.push_back(std::int32_t(i % labels.size()));
      y.push_back(std::int32_t((i / 3) % 2));
    }
    gum::learning::DBInitializerFromColumns source({"x", "y"}, {{labels, x}, {{"a", "b"}, y}});
    return gum::learning::BNLearner< double >(source);
  }

  GUM_TEST(ParametersOfAContinuousVariable) {
    gum::DAG dag;
    dag.addNodeWithId(0);
    dag.addNodeWithId(1);
    dag.addArc(0, 1);

    // a few values: a discrete variable
    auto few = learnerOf({"0.5", "1.5", "2.5"});
    CHECK_EQ(few.domainSize(0), gum::Size(3));
    CHECK_NOTHROW(few.learnBN());
    CHECK_EQ(few.learnParameters(dag).variable(0).varType(), gum::VarType::NUMERICAL);

    std::vector< std::string > many;
    for (int i = 0; i < 30; ++i)
      many.push_back(std::to_string(i) + ".5");
    auto learner = learnerOf(many);
    CHECK_THROWS_AS(learner.learnBN(), const gum::TypeError&);
    CHECK_THROWS_AS(learner.learnParameters(dag), const gum::TypeError&);
    try {
      learner.learnParameters(dag);
    } catch (const gum::TypeError& e) {
      CHECK(e.errorContent().find("continuous variables (x).") != std::string::npos);
    }

    // the other variables can still be used
    gum::DAG only_y;
    only_y.addNodeWithId(1);
    CHECK_EQ(learner.learnParameters(only_y).size(), gum::Size(1));
  }

  GUM_TEST(NumbersTooLargeForAFloat) {
    gum::DAG dag;
    dag.addNodeWithId(0);
    const auto variable = [&dag](const std::vector< std::string >& labels) {
      auto learner = learnerOf(labels);
      CHECK_NOTHROW(learner.learnBN());
      return learner.learnParameters(dag).variable(0).toString();
    };
    CHECK_EQ(variable({"1e300", "2.5", "-1e300"}), "x:NumericalDiscrete({-1e+300|2.5|1e+300})");
    CHECK_EQ(variable({"1e+16", "1e-60"}), "x:NumericalDiscrete({1e-60|1e+16})");
    // these ones stay labels, sorted by value
    CHECK_EQ(variable({"12345678902", "9", "12345678901"}),
             "x:Labelized({9|12345678901|12345678902})");
    CHECK_EQ(variable({"1e999", "2.5"}), "x:Labelized({2.5|1e999})");
  }

  GUM_TEST(DatesAndDashesAreLabels) {
    gum::DAG dag;
    dag.addNodeWithId(0);
    for (const std::vector< std::string >& labels:
         std::vector< std::vector< std::string > >{{"2020-01-01", "2020-01-02"},
                                                   {"1-2", "3-4"},
                                                   {"-", "1", "2"}}) {
      auto learner = learnerOf(labels);
      CHECK_EQ(learner.domainSize(0), labels.size());
      CHECK_EQ(learner.learnParameters(dag).variable(0).domainSize(), labels.size());
      CHECK_NOTHROW(learner.learnBN());
    }
  }

  // whether f, called several times, executes something in parallel
  template < typename FUNCTION >
  static bool runsInParallel_(int nb_calls, FUNCTION f) {
    std::atomic< bool > parallel{false};
    std::atomic< bool > finished{false};
    std::thread         observer([&parallel, &finished] {
      while (!finished && !parallel)
        if (gum::ThreadExecutor::nbRunningThreadsExecutors() != 0) parallel = true;
    });
    for (int i = 0; i < nb_calls && !parallel; ++i)
      f();
    finished = true;
    observer.join();
    return parallel;
  }

  // the number of threads of the learner is that of all its algorithms and statistics
  GUM_TEST(NumberOfThreadsOfTheLearner) {
    const auto nb_threads = gum::getNumberOfThreads();
    gum::setNumberOfThreads(4);

    gum::learning::BNLearner< double > learner(GET_RESSOURCES_PATH("csv/asia2.csv"));
    learner.setNumberOfThreads(1);
    const std::vector< gum::NodeId > knowing{2};

    CHECK(!runsInParallel_(5, [&] { learner.useMIIC().learnBN(); }));
    CHECK(!runsInParallel_(5, [&] { learner.usePC().learnPDAG(); }));
    CHECK(!runsInParallel_(5, [&] { learner.useFCI().learnPAG(); }));
    CHECK(!runsInParallel_(5, [&] { learner.useGreedyHillClimbing().learnBN(); }));
    CHECK(!runsInParallel_(50, [&] { learner.chi2(0, 1, knowing); }));
    CHECK(!runsInParallel_(50, [&] { learner.G2(0, 1, knowing); }));
    CHECK(!runsInParallel_(50, [&] {
      learner.logLikelihood(std::vector< gum::NodeId >{0, 1}, knowing);
    }));
    CHECK(!runsInParallel_(50, [&] { learner.mutualInformation(0, 1, knowing); }));
    CHECK(!runsInParallel_(50, [&] { learner.correctedMutualInformation(0, 1, knowing); }));
    CHECK(!runsInParallel_(50, [&] { learner.score(0, knowing); }));
    CHECK(!runsInParallel_(50, [&] { learner.rawPseudoCount(std::vector< gum::NodeId >{0, 1}); }));

    gum::setNumberOfThreads(nb_threads);
  }
} /* namespace gum_tests */
