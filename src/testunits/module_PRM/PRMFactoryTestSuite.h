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


#include <memory>

#include <agrum/PRM/elements/PRMClassElement.h>
#include <agrum/PRM/elements/PRMParameter.h>
#include <agrum/PRM/PRMFactory.h>

#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

namespace gum_tests {
  struct PRMFactoryTestSuite {
    public:
    // namespace gum_tests
  };

  GUM_TEST(Init) {
    gum::prm::PRMFactory< double > f;
    delete f.prm();
  }

  GUM_TEST(AddParameter) {
    try {
      gum::prm::PRMFactory< double > f;
      auto                           prm = f.prm();

      f.startClass("MyClass");
      f.addParameter("real", "lambda", 0.001);
      f.endClass();

      const auto& c = prm->getClass("MyClass");
      CHECK_EQ(static_cast< gum::Size >(1), c.parameters().size());
      const auto& elt = c.get("lambda");
      CHECK(gum::prm::PRMClassElement< double >::isParameter(elt));
      const auto& lambda = static_cast< const gum::prm::PRMParameter< double >& >(elt);
      CHECK_EQ(lambda.valueType(), gum::prm::PRMParameter< double >::REAL);
      CHECK_EQ(lambda.value(), 0.001);

      delete prm;

    } catch (gum::Exception& e) {
      std::cout << e.errorType() << std::endl;
      std::cout << e.errorContent() << std::endl;
      std::cout << e.errorCallStack() << std::endl;

      CHECK(false);
    }
  }

  GUM_TEST(ParameterSubClass) {
    try {
      gum::prm::PRMFactory< double > f;
      auto                           prm = f.prm();

      f.startClass("MyClass");
      f.addParameter("real", "lambda", 0.001);
      f.endClass();

      CHECK_EQ(prm->classes().size(), static_cast< gum::Size >(1));

      f.startSystem("MySystem");
      f.addInstance("MyClass", "i");
      f.endSystem();

      CHECK_EQ(prm->classes().size(), static_cast< gum::Size >(2));

      const auto& super_c = prm->getClass("MyClass");
      const auto& c       = prm->getClass("MyClass<lambda=0.001>");

      CHECK(c.isSubTypeOf(super_c));

      CHECK_EQ(static_cast< gum::Size >(1), c.parameters().size());
      const auto& elt = c.get("lambda");
      CHECK(gum::prm::PRMClassElement< double >::isParameter(elt));
      const auto& lambda = static_cast< const gum::prm::PRMParameter< double >& >(elt);
      CHECK_EQ(lambda.valueType(), gum::prm::PRMParameter< double >::REAL);
      CHECK_EQ(lambda.value(), 0.001);

      delete prm;

    } catch (gum::Exception& e) {
      std::cout << e.errorType() << std::endl;
      std::cout << e.errorContent() << std::endl;
      std::cout << e.errorCallStack() << std::endl;

      CHECK(false);
    }
  }

  GUM_TEST(ParameterInstantiation) {
    try {
      gum::prm::PRMFactory< double > f;
      auto                           prm = f.prm();

      f.startClass("MyClass");
      f.addParameter("real", "lambda", 0.001);
      f.endClass();

      f.startSystem("MySystem");
      f.addInstance("MyClass", "i");
      f.endSystem();

      const auto& s = prm->getSystem("MySystem");

      CHECK(s.exists("i"));

      const auto& i = s.get("i");

      const auto& c = prm->getClass("MyClass<lambda=0.001>");
      CHECK(c == i.type());

      delete prm;

    } catch (gum::Exception& e) {
      std::cout << e.errorType() << std::endl;
      std::cout << e.errorContent() << std::endl;
      std::cout << e.errorCallStack() << std::endl;

      CHECK(false);
    }
  }

  GUM_TEST(NameOfSubClassWithSeveralParameters) {
    // the parameters are sorted by name, whatever the order in which they are given
    const std::vector< std::pair< std::string, std::string > > names{{"lambda", "t"},
                                                                     {"a", "e"},
                                                                     {"a", "b"},
                                                                     {"t", "x"}};
    for (const auto& [first, second]: names) {
      gum::prm::PRMFactory< double > f;
      auto                           prm = f.prm();

      f.startClass("MyClass");
      f.addParameter("real", second, 0.5);
      f.addParameter("int", first, 4);
      f.endClass();

      gum::HashTable< std::string, double > params;
      params.insert(first, 4);
      params.insert(second, 0.5);
      gum::HashTable< std::string, double > reversed;
      reversed.insert(second, 0.5);
      reversed.insert(first, 4);

      f.startSystem("MySystem");
      f.addInstance("MyClass", "i", params);
      f.addInstance("MyClass", "j", reversed);
      f.addInstance("MyClass", "k");
      f.endSystem();

      INFO(first);
      CHECK_EQ(prm->classes().size(), static_cast< gum::Size >(2));
      GUM_CHECK_ASSERT_THROWS_NOTHING(prm->getClass("MyClass<" + first + "=4," + second + "=0.5>"));

      delete prm;
    }
  }

  GUM_TEST(ParameterSpecificInstantiation) {
    try {
      gum::prm::PRMFactory< double > f;
      auto                           prm = f.prm();

      f.startClass("MyClass");
      f.addParameter("real", "lambda", 0.001);
      f.endClass();

      f.startSystem("MySystem");
      gum::HashTable< std::string, double > params;
      params.insert("lambda", 0.009);
      f.addInstance("MyClass", "i", params);
      f.addInstance("MyClass", "j");
      f.addInstance("MyClass", "k", params);

      CHECK_EQ(prm->classes().size(), static_cast< gum::Size >(3));

      f.endSystem();
      const auto& s = prm->getSystem("MySystem");

      CHECK(s.exists("i"));

      const auto& i = s.get("i");
      const auto& j = s.get("j");
      const auto& k = s.get("k");

      const auto& super_c = prm->getClass("MyClass");
      const auto& c       = prm->getClass("MyClass<lambda=0.009>");

      const auto& c_default = prm->getClass("MyClass<lambda=0.001>");

      CHECK(c.isSubTypeOf(super_c));
      CHECK(c == i.type());
      CHECK(c == k.type());

      CHECK(c_default.isSubTypeOf(super_c));
      CHECK(c_default == j.type());

      delete prm;

    } catch (gum::Exception& e) {
      std::cout << e.errorType() << std::endl;
      std::cout << e.errorContent() << std::endl;
      std::cout << e.errorCallStack() << std::endl;

      CHECK(false);
    }
  }

  // the name of the subclass had only 6 digits: the second instance had the parameters of the first
  GUM_TEST(ParametersEqualUpTo6Digits) {
    gum::prm::PRMFactory< double >                   f;
    const std::unique_ptr< gum::prm::PRM< double > > prm(f.prm());

    f.startClass("MyClass");
    f.addParameter("real", "lambda", 0.001);
    f.addParameter("int", "t", 4);
    f.endClass();

    f.startSystem("MySystem");
    const auto add = [&f](const std::string& name, double lambda, double t) {
      gum::HashTable< std::string, double > params;
      params.insert("lambda", lambda);
      params.insert("t", t);
      f.addInstance("MyClass", name, params);
    };
    add("a", 0.12345671, 4);
    add("b", 0.12345674, 4);
    add("c", 0.12345674, 4);
    add("d", 0.5, 1234567);
    add("e", 0.5, 1234568);
    f.endSystem();

    const auto& system = prm->getSystem("MySystem");
    const auto  value  = [&system](const std::string& name, const std::string& param) {
      const auto& type = system.get(name).type();
      return static_cast< const gum::prm::PRMParameter< double >& >(type.get(param)).value();
    };
    CHECK_EQ(value("a", "lambda"), 0.12345671);
    CHECK_EQ(value("b", "lambda"), 0.12345674);
    CHECK_EQ(value("d", "t"), 1234567);
    CHECK_EQ(value("e", "t"), 1234568);

    // MyClass and 4 subclasses: the same values still give the same class
    CHECK_EQ(prm->classes().size(), static_cast< gum::Size >(5));
    CHECK(system.get("b").type() == system.get("c").type());
    GUM_CHECK_ASSERT_THROWS_NOTHING(prm->getClass("MyClass<lambda=0.12345674,t=4>"));
    GUM_CHECK_ASSERT_THROWS_NOTHING(prm->getClass("MyClass<lambda=0.5,t=1234567>"));
  }
}   // namespace gum_tests
