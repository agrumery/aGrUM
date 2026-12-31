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
#include <string>

#include <agrum/base/multidim/instantiation.h>
#include <agrum/base/variables/labelizedVariable.h>
#include <agrum/BN/BayesNet.h>
#include <agrum/PRM/o3prm/O3prmBNReader.h>
#include <agrum/PRM/o3prm/O3prmBNWriter.h>

#include <sys/stat.h>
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

  struct O3prmBNWriterTestSuite {
    public:
    gum::BayesNet< double >* bn;
    gum::NodeId              i1, i2, i3, i4, i5;

    O3prmBNWriterTestSuite() {
      bn = new gum::BayesNet< double >();

      gum::RangeVariable n1("1", "", 0, 1);

      gum::DiscretizedVariable< double > n2("2", "");

      n2.addTick(0.0).addTick(0.5).addTick(1.0);

      gum::LabelizedVariable n3("3", "", {"0", "1"});

      gum::LabelizedVariable n4("4", "", {"0", "1"}), n5("5", "", {"0", "1", "2"});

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

    ~O3prmBNWriterTestSuite() { delete bn; }


    protected:
    // Builds a BN to test the inference
    void fill(gum::BayesNet< double >& bn) {
      bn.cpt(i1).fillWith({0.2, 0.8});
      bn.cpt(i2).fillWith({0.3, 0.7});
      bn.cpt(i3).fillWith({0.1, 0.9, 0.9, 0.1});
      bn.cpt(i4).fillWith({0.4, 0.6, 0.5, 0.5, 0.5, 0.5, 1.0, 0.0});
      bn.cpt(i5).fillWith({0.3, 0.6, 0.1, 0.5, 0.5, 0.0, 0.5, 0.5, 0.0, 1.0, 0.0, 0.0,
                           0.4, 0.6, 0.0, 0.5, 0.5, 0.0, 0.5, 0.5, 0.0, 0.0, 0.0, 1.0});
    }
  };

  GUM_TEST(Constuctor) {
    gum::O3prmBNWriter< double >* writer = nullptr;
    GUM_CHECK_ASSERT_THROWS_NOTHING(writer = new gum::O3prmBNWriter< double >());
    delete writer;
  }

  GUM_TEST(Writer_ostream) {
    gum::O3prmBNWriter< double > writer;
    // Uncomment this to check the ouput
    // GUM_CHECK_ASSERT_THROWS_NOTHING(writer.write(std::cerr, *bn));
  }

  GUM_TEST(ReadAfterWrite) {
    std::string                  rfile = GET_RESSOURCES_PATH("o3prm/alarm.o3prm");
    gum::BayesNet< double >      bn;
    gum::O3prmBNReader< double > reader(&bn, rfile);
    gum::Size                    res = 0;
    GUM_CHECK_ASSERT_THROWS_NOTHING(res = reader.proceed());
    CHECK_EQ(res, static_cast< gum::Size >(0));
    CHECK_EQ(reader.warnings(), static_cast< gum::Size >(7));   // no system
    CHECK_EQ(bn.size(), static_cast< gum::Size >(37));
    CHECK_EQ(bn.property("name"), "alarm");


    gum::O3prmBNWriter< double > writer;
    std::string                  wfile = GET_RESSOURCES_PATH("outputs/alarm_written.o3prm");
    GUM_CHECK_ASSERT_THROWS_NOTHING(writer.write(wfile, bn));


    gum::BayesNet< double >      bn2;
    gum::O3prmBNReader< double > reader2(&bn2, wfile, "alarm");
    gum::Size                    res2 = 0;
    GUM_CHECK_ASSERT_THROWS_NOTHING(res2 = reader2.proceed());
    CHECK_EQ(res2, static_cast< gum::Size >(0));
    CHECK_EQ(reader2.warnings(), static_cast< gum::Size >(7));   // no system
    CHECK_EQ(bn2.size(), static_cast< gum::Size >(37));

    std::string nam;
    for (const auto& nod: bn.nodes()) {
      nam = bn.variable(nod).name();
      CHECK_EQ(bn.variable(nam).toString(), bn2.variable(nam).toString());
      const gum::Tensor< double > p(bn.cpt(nam));
      std::vector< std::string >  varmap;
      for (gum::Idx i = 0; i < p.nbrDim(); i++)
        varmap.push_back(p.variable(i).name());
      p.fillWith(bn2.cpt(nam), varmap);
      GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS_DELTA(p, bn.cpt(nam), GUM_SMALL_ERROR);
    }
  }

  GUM_TEST(ReadAfterWriteRandom) {
    gum::BayesNet< double > bn = gum::BayesNet< double >::fastPrototype(
        "A[5]->B{yes|maybe|no}<-C[4];D[3,6]->E[1,2,3,4,5,6,7]->F<-G;F<-H");
    bn.setProperty("name", "random_written");

    gum::O3prmBNWriter< double > writer;
    std::string                  wfile = GET_RESSOURCES_PATH("outputs/random_written.o3prm");
    GUM_CHECK_ASSERT_THROWS_NOTHING(writer.write(wfile, bn));


    gum::BayesNet< double >      bn2;
    gum::O3prmBNReader< double > reader2(&bn2, wfile);
    gum::Size                    res2 = 0;
    GUM_CHECK_ASSERT_THROWS_NOTHING(res2 = reader2.proceed());
    CHECK_EQ(res2, static_cast< gum::Size >(0));
    CHECK_EQ(bn2.size(), static_cast< gum::Size >(8));

    std::string nam;
    for (const auto& nod: bn.nodes()) {
      nam = bn.variable(nod).name();
      CHECK_EQ(bn.variable(nam).toString(), bn2.variable(nam).toString());
      const gum::Tensor< double > p(bn.cpt(nam));
      std::vector< std::string >  varmap;
      for (gum::Idx i = 0; i < p.nbrDim(); i++)
        varmap.push_back(p.variable(i).name());
      p.fillWith(bn2.cpt(nam), varmap);
      GUM_CHECK_TENSOR_ALMOST_EQUALS_SAMEVARS_DELTA(p, bn.cpt(nam), GUM_SMALL_ERROR);
    }
  }

  // writes a BN whose values and ticks are not kept by 6 significant digits or a float, reads it
  // back and checks that every value and every tick is read back exactly
  inline void checkExactO3prmRoundTrip() {
    auto bn = gum::BayesNet< double >::fastPrototype(
        "X{a|b|c|d}->Y{y0|y1};Z[1e-12,0.1,0.3333333333333333,1.0000001]");
    bn.setProperty("name", "precision");
    bn.cpt("X").fillWith({1.0 / 3, 1.0 / 7, 1e-12, 1.0 - 1.0 / 3 - 1.0 / 7 - 1e-12});
    bn.cpt("Y").fillWith({1e-300, 1.0, 2.0 / 3, 1.0 / 3, 0.1, 0.9, 1.0 / 7, 6.0 / 7});
    bn.cpt("Z").fillWith({1.0 / 3, 1.0 / 7, 1.0 - 1.0 / 3 - 1.0 / 7});

    TemporaryFile                file(".o3prm");
    gum::O3prmBNWriter< double > writer;
    GUM_CHECK_ASSERT_THROWS_NOTHING(writer.write(file.path, bn));

    gum::BayesNet< double >      read;
    gum::O3prmBNReader< double > reader(&read, file.path, "precision");
    gum::Size                    errors = 0;
    GUM_CHECK_ASSERT_THROWS_NOTHING(errors = reader.proceed());
    CHECK_EQ(errors, static_cast< gum::Size >(0));
    CHECK_EQ(read.size(), bn.size());
    if (read.size() != bn.size()) return;

    for (const auto n: bn.nodes()) {
      const auto& name = bn.variable(n).name();
      CHECK_EQ(read.variable(name).toFast(), bn.variable(n).toFast());   // ticks written exactly
      checkSameValues(bn.cpt(n), read.cpt(name), "P");
    }
  }

  GUM_TEST(ExactRoundTrip) { checkExactO3prmRoundTrip(); }

  GUM_TEST(ExactRoundTripWithDecimalCommaLocale) {
    // neither the writer nor the reader may depend on the locale of the program
    DecimalCommaLocaleGuard locale;
    if (!locale.active()) {
      MESSAGE("no locale with a decimal comma installed: test skipped");
      return;
    }
    checkExactO3prmRoundTrip();
  }

  GUM_TEST(RefusedNumberReportedAtItsPosition) {
    // 1e400 (out of the range of a double) as a tick of a type (read by the grammar; the values of
    // the CPTs are formulas, see O3prm): one error at its position
    auto bn = gum::BayesNet< double >::fastPrototype("Z[0,0.125,1]");
    bn.setProperty("name", "refused");
    bn.cpt("Z").fillWith({0.25, 0.75});
    const std::string            what = ".o3prm";
    TemporaryFile                file(".o3prm");
    gum::O3prmBNWriter< double > writer;
    GUM_CHECK_ASSERT_THROWS_NOTHING(writer.write(file.path, bn));
    const auto pos = replaceFirstInFile(file.path, "0.125", "1e400");
    CHECK_NE(pos.first, static_cast< std::size_t >(0));

    gum::BayesNet< double >      read;
    gum::O3prmBNReader< double > reader(&read, file.path, "refused");
    gum::Size                    errors = 0;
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
