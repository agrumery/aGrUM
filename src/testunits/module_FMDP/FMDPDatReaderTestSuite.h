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


// =====================================================================
#include <algorithm>
#include <iostream>
#include <string>
#include <vector>
// =====================================================================
#include <utils.h>

#include <testunits/gumtest/AgrumTestSuite.h>
// =====================================================================
#include <agrum/base/core/set.h>
// =====================================================================
#include <agrum/base/variables/labelizedVariable.h>
// =====================================================================
#include <agrum/FMDP/fmdp.h>
#include <agrum/FMDP/fmdpFactory.h>
#include <agrum/FMDP/io/dat/fmdpDatReader.h>

// =====================================================================


namespace gum_tests {

  struct FMDPDatReaderTestSuite {
    protected:
    std::string _file_;

    void _run_() {
      gum::FMDP< double >          fmdp(true);
      gum::FMDPDatReader< double > reader(&fmdp, _file_);

      reader.trace(false);
      auto nbrErr = static_cast< gum::Size >(0);
      GUM_CHECK_ASSERT_THROWS_NOTHING(nbrErr = reader.proceed());

      CHECK_EQ(nbrErr, static_cast< gum::Size >(0));
      CHECK_EQ(reader.warnings(), static_cast< gum::Size >(0));
      CHECK_EQ(reader.errors(), static_cast< gum::Size >(0));
      reader.showElegantErrorsAndWarnings();


      std::ofstream _traceAlgoSaveFile_;
      _traceAlgoSaveFile_.open(GET_RESSOURCES_PATH("outputs/FMDPDatRead.dot"),
                               std::ios::out | std::ios::trunc);
      if (!_traceAlgoSaveFile_) return;
      GUM_CHECK_ASSERT_THROWS_NOTHING(_traceAlgoSaveFile_ << fmdp.toString());
      _traceAlgoSaveFile_.close();

      int deletedFile = std::remove(GET_RESSOURCES_PATH("outputs/FMDPDatRead.dot"));
      if (deletedFile != 0) std::cout << "Couldn't delete output _file_." << std::endl;


      // Only way to ensure diagrams are read correctly
      for (gum::SequenceIteratorSafe< gum::Idx > actIter = fmdp.beginActions();
           actIter != fmdp.endActions();
           ++actIter)
        for (gum::SequenceIteratorSafe< const gum::DiscreteVariable* > varIter
             = fmdp.beginVariables();
             varIter != fmdp.endVariables();
             ++varIter) {
          gum::MultiDimFunctionGraph< double >* hey = new gum::MultiDimFunctionGraph< double >(
              *static_cast< const gum::MultiDimFunctionGraph< double >* >(
                  fmdp.transition(*actIter, *varIter)));
          delete hey;
        }
    }

    public:
  };

  GUM_TEST(Constuctor) {
    std::string _file_ = GET_RESSOURCES_PATH("FMDP/nonexistent_file.dat");

    gum::FMDP< double >           fmdp(true);
    gum::FMDPDatReader< double >* reader = nullptr;

    GUM_CHECK_ASSERT_THROWS_NOTHING(reader = new gum::FMDPDatReader< double >(&fmdp, _file_));

    GUM_CHECK_ASSERT_THROWS_NOTHING(if (reader != nullptr) delete reader);
  }

  GUM_TEST(ReadFileCoffeeRobot) {
    _file_ = GET_RESSOURCES_PATH("FMDP/coffee/coffee.dat");
    _run_();
  }

  GUM_TEST(ReadFileTinyFactory) {
    _file_ = GET_RESSOURCES_PATH("FMDP/factory/tiny-factory.dat");
    _run_();
  }

  GUM_TEST(ReadFileFactory) {
    _file_ = GET_RESSOURCES_PATH("FMDP/factory/factory.dat");
    _run_();
  }

  GUM_TEST(ReadFileTaxi) {
    _file_ = GET_RESSOURCES_PATH("FMDP/taxi/taxi.dat");
    _run_();
  }

  GUM_TEST(DiscountStoredAfterRead) {
    // coffee.dat declares "discount 0.9" — verify addDiscount() stores the value
    gum::FMDP< double >          fmdp(true);
    gum::FMDPDatReader< double > reader(&fmdp, GET_RESSOURCES_PATH("FMDP/coffee/coffee.dat"));
    reader.trace(false);
    gum::Size nbrErr = 0;
    GUM_CHECK_ASSERT_THROWS_NOTHING(nbrErr = reader.proceed());
    CHECK_EQ(nbrErr, static_cast< gum::Size >(0));
    CHECK_EQ(reader.errors(), static_cast< gum::Size >(0));
    CHECK(std::abs(fmdp.discount() - 0.9) < 1e-6);
  }

  GUM_TEST(NumbersReadExactly) {
    // coffee.dat declares "discount 0.9": read as a double, whatever the locale of the program
    auto check = []() {
      gum::FMDP< double >          fmdp(true);
      gum::FMDPDatReader< double > reader(&fmdp, GET_RESSOURCES_PATH("FMDP/coffee/coffee.dat"));
      reader.trace(false);
      gum::Size nbrErr = 0;
      GUM_CHECK_ASSERT_THROWS_NOTHING(nbrErr = reader.proceed());
      CHECK_EQ(nbrErr, static_cast< gum::Size >(0));
      CHECK_EQ(fmdp.discount(), 0.9);
    };
    check();

    DecimalCommaLocaleGuard locale;
    if (!locale.active()) {
      MESSAGE("no locale with a decimal comma installed: locale part skipped");
      return;
    }
    check();
  }

  GUM_TEST(FMDPQuotedActionName) {
    // Regression: FMDPDatReader STRING rule was not stripping surrounding
    // quotes from action names, producing e.g. '"move"' instead of 'move'.
    gum::FMDP< double >          fmdp(true);
    gum::FMDPDatReader< double > reader(&fmdp,
                                        GET_RESSOURCES_PATH("FMDP/coffee/coffee_quoted.dat"));
    reader.trace(false);
    gum::Size nbrErr = 0;
    GUM_CHECK_ASSERT_THROWS_NOTHING(nbrErr = reader.proceed());
    CHECK_EQ(nbrErr, static_cast< gum::Size >(0));
    CHECK_EQ(reader.errors(), static_cast< gum::Size >(0));

    const std::vector< std::string > expected = {"move", "delc", "getu", "buyc"};
    std::vector< std::string >       actual;
    for (auto actIter = fmdp.beginActions(); actIter != fmdp.endActions(); ++actIter)
      actual.push_back(fmdp.actionName(*actIter));

    CHECK_EQ(actual.size(), expected.size());
    for (const auto& name: expected)
      CHECK(std::find(actual.begin(), actual.end(), name) != actual.end());
  }

  GUM_TEST(RewardCompositionSingleDiagram) {
    // Bug1: single-element _ddBag_ with setOperationModeOn used to call
    // add2MultiDimFunctionGraphs(nullptr, elt) -> UB
    gum::FMDP< double >        fmdp;
    gum::FMDPFactory< double > factory(&fmdp);

    factory.startVariableDeclaration();
    factory.variableName("x");
    factory.variableDescription("test");
    factory.addModality("a");
    factory.addModality("b");
    factory.endVariableDeclaration();

    factory.startRewardDeclaration();
    factory.setOperationModeOn("+");
    gum::NodeId root = factory.addTerminalNode(1.0f);
    factory.setRoot(root);
    GUM_CHECK_ASSERT_THROWS_NOTHING(factory.addReward());
    GUM_CHECK_ASSERT_THROWS_NOTHING(factory.endRewardDeclaration());

    CHECK(fmdp.reward() != nullptr);
  }

  GUM_TEST(RefusedNumberReportedAtItsPosition) {
    // 1e400 (out of the range of a double) in the file: one error at its position
    const std::string what = ".dat";
    TemporaryFile     file(".dat");
    std::filesystem::copy_file(GET_RESSOURCES_PATH("FMDP/coffee/coffee.dat"),
                               file.path,
                               std::filesystem::copy_options::overwrite_existing);
    const auto pos = replaceFirstInFile(file.path, "0.9", "1e400");
    CHECK_NE(pos.first, static_cast< std::size_t >(0));

    gum::FMDP< double >          fmdp(true);
    gum::FMDPDatReader< double > reader(&fmdp, file.path);
    reader.trace(false);
    gum::Size errors = 0;
    GUM_CHECK_ASSERT_THROWS_NOTHING(errors = reader.proceed());
    CHECK_MESSAGE(errors == 1, std::format("{}: {} errors instead of 1", what, errors));
    if (errors == 0) return;
    CHECK_MESSAGE((reader.errLine(0) == pos.first && reader.errCol(0) == pos.second),
                  std::format("{}: error at {}:{} instead of {}:{}",
                              what,
                              reader.errLine(0),
                              reader.errCol(0),
                              pos.first,
                              pos.second));
    CHECK_MESSAGE(reader.errMsg(0).find("'1e400' is not a decimal number") != std::string::npos,
                  std::format("{}: {}", what, reader.errMsg(0)));
  }

}   // namespace gum_tests
