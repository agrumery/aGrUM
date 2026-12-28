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


#include <algorithm>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>

#include <agrum/base/core/hashTable.h>
#include <agrum/base/core/list.h>

#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

namespace gum_tests {

  struct HashTableTestSuite {
    public:
    // namespace gum_tests


    protected:
    static void fill(gum::HashTable< int, std::string >& table) {
      table.insert(1, "a");
      table.insert(2, "b");
      table.insert(3, "c");
      table.insert(4, "d");
      table.insert(5, "e");
      table.insert(6, "f");
    }

    static void fillEven(gum::HashTable< int, std::string >& table) {
      table.insert(2, "b");
      table.insert(4, "d");
      table.insert(6, "f");
    }

    static void fillOdd(gum::HashTable< int, std::string >& table) {
      table.insert(1, "a");
      table.insert(3, "c");
      table.insert(5, "e");
    }

    static gum::HashTable< int, std::string > getIntersection(gum::HashTable< int, bool > table) {
      gum::HashTable< int, std::string > full;
      fill(full);
      gum::HashTable< int, std::string > inter;

      for (int i = 1; i < 7; i++) {
        if (table.exists(i) && table[i]) { inter.insert(i, full[i]); }
      }

      return inter;
    }

    static gum::HashTable< int, std::string > getUnion(gum::HashTable< int, bool > table) {
      gum::HashTable< int, std::string > full;
      fill(full);
      gum::HashTable< int, std::string > unionTable;

      for (int i = 1; i < 7; i++) {
        if (table.exists(i) && table[i]) { unionTable.insert(i, full[i]); }
      }

      return unionTable;
    }

    static std::string mappingTestFunc_1(const std::string& s) { return s + ".foo"; }

    static std::string mappingTestFunc_2(std::string& s) { return s + ".bar"; }

    static std::string mappingTestFunc_3(std::string s) { return s + ".42"; }

    static int mappingTestFunc_4(std::string s) { return 2; }
  };

  GUM_TEST(Constructor) {
    gum::HashTable< int, int >* table = nullptr;
    GUM_CHECK_ASSERT_THROWS_NOTHING((table = new gum::HashTable< int, int >()));
    GUM_CHECK_ASSERT_THROWS_NOTHING(delete table);

    gum::HashTable< int, int > t2{std::pair< int, int >(3, 4)};
    table = new gum::HashTable< int, int >(t2);
    CHECK_EQ(*table, t2);

    gum::HashTable< int, int > t3(t2);
    CHECK_EQ(t3, t2);

    gum::HashTable< int, int > t4(t3);
    CHECK_EQ(t4, t3);

    gum::HashTable< int, int > t5(std::move(*table));
    delete table;

    t5 = t3;
    CHECK_EQ(t5, t3);
    t5 = t2;
    CHECK_EQ(t5, t2);
    t5.clear();
    t5 = std::move(t2);
    CHECK_EQ(t5.size(), static_cast< gum::Size >(1));
  }

  GUM_TEST(Moves) {
    gum::HashTable< int, int > t1{std::pair< int, int >(3, 4), std::pair< int, int >(5, 6)};

    gum::HashTable< int, int > t2{std::pair< int, int >(1, 4),
                                  std::pair< int, int >(3, 6),
                                  std::pair< int, int >(2, 7)};

    gum::HashTable< int, int > t3{std::pair< int, int >(2, 7)};

    gum::HashTable< int, int > t4 = std::move(t3);
    t3                            = std::move(t2);
    t2                            = std::move(t1);

    CHECK_EQ(t2.size(), static_cast< gum::Size >(2));
    CHECK(t2.exists(5));
  }

  GUM_TEST(Insert) {
    gum::HashTable< int, std::string > table;
    GUM_CHECK_ASSERT_THROWS_NOTHING(table.insert(1, "a"));
    GUM_CHECK_ASSERT_THROWS_NOTHING(table.insert(2, "b"));
    GUM_CHECK_ASSERT_THROWS_NOTHING(table.insert(3, "c"));
    GUM_CHECK_ASSERT_THROWS_NOTHING(table.insert(4, "d"));
    GUM_CHECK_ASSERT_THROWS_NOTHING(table.insert(5, "e"));
    GUM_CHECK_ASSERT_THROWS_NOTHING(table.insert(6, "f"));

    int         nb  = 7;
    std::string str = "kkk";
    GUM_CHECK_ASSERT_THROWS_NOTHING(table.insert(nb, str));
    CHECK(table.exists(1));
    CHECK(table.exists(7));

    std::pair< int, std::string > p(8, "toto");
    GUM_CHECK_ASSERT_THROWS_NOTHING(table.insert(p));
    CHECK(table.exists(8));

    GUM_CHECK_ASSERT_THROWS_NOTHING(table.insert(std::pair< int, std::string >(9, "l")));
    CHECK(table.exists(9));

    GUM_CHECK_ASSERT_THROWS_NOTHING(table.emplace(10, "m"));
    CHECK(table.exists(10));
    CHECK(!table.exists(11));
  }

  GUM_TEST(Equality) {
    gum::HashTable< int, std::string > t1, t2, t3;
    fill(t1);
    fill(t2);
    fill(t3);

    CHECK_EQ(t1, t1);
    CHECK_EQ(t2, t2);
    CHECK_EQ(t3, t3);

    CHECK_EQ(t1, t2);
    CHECK_EQ(t2, t1);
    CHECK_EQ(t1, t3);
    CHECK_EQ(t3, t1);
    CHECK_EQ(t2, t3);
    CHECK_EQ(t3, t2);

    t2.erase(1);
    t2.erase(3);
    t2.erase(5);

    t3.erase(2);
    t3.erase(4);
    t3.erase(6);

    CHECK_NE(t1, t2);
    CHECK_NE(t2, t1);
    CHECK_NE(t1, t3);
    CHECK_NE(t3, t1);
    CHECK_NE(t2, t3);
    CHECK_NE(t3, t2);
  }

  GUM_TEST(size) {
    gum::HashTable< int, std::string > table;

    CHECK_EQ(table.size(), static_cast< gum::Size >(0));
    fill(table);
    CHECK_EQ(table.size(), static_cast< gum::Size >(6));
  }

  GUM_TEST(Erase) {
    gum::HashTable< int, std::string > table;
    fill(table);

    GUM_CHECK_ASSERT_THROWS_NOTHING(table.erase(4));
    CHECK_EQ(table.size(), static_cast< gum::Size >(5));
    GUM_CHECK_ASSERT_THROWS_NOTHING(table.erase(6));
    CHECK_EQ(table.size(), static_cast< gum::Size >(4));
    GUM_CHECK_ASSERT_THROWS_NOTHING(table.erase(1));
    CHECK_EQ(table.size(), static_cast< gum::Size >(3));
    GUM_CHECK_ASSERT_THROWS_NOTHING(table.erase(3));
    CHECK_EQ(table.size(), static_cast< gum::Size >(2));
    GUM_CHECK_ASSERT_THROWS_NOTHING(table.erase(5));
    CHECK_EQ(table.size(), static_cast< gum::Size >(1));

    GUM_CHECK_ASSERT_THROWS_NOTHING(table.erase(4));
    GUM_CHECK_ASSERT_THROWS_NOTHING(table.erase(-23));
    GUM_CHECK_ASSERT_THROWS_NOTHING(table.erase(10000));
    GUM_CHECK_ASSERT_THROWS_NOTHING(table.erase(42));

    CHECK_EQ(table.size(), static_cast< gum::Size >(1));
  }

  GUM_TEST(EraseIterator) {
    gum::HashTable< int, std::string > table(4);
    fill(table);
    CHECK_EQ(table.size(), static_cast< gum::Size >(6));

    gum::HashTable< int, std::string >::iterator_safe iter
        = table.beginSafe();   // safe iterator needed here

    GUM_CHECK_ASSERT_THROWS_NOTHING(table.erase(iter));
    CHECK_EQ(table.size(), static_cast< gum::Size >(5));

    ++iter;
    ++iter;

    GUM_CHECK_ASSERT_THROWS_NOTHING(table.erase(iter));
    CHECK_EQ(table.size(), static_cast< gum::Size >(4));

    iter = table.beginSafe();   // safe iterator needed here
    GUM_CHECK_ASSERT_THROWS_NOTHING(table.erase(iter));
    CHECK_EQ(table.size(), static_cast< gum::Size >(3));

    iter = table.endSafe();
    GUM_CHECK_ASSERT_THROWS_NOTHING(table.erase(iter));
    CHECK_EQ(table.size(), static_cast< gum::Size >(3));

    iter = table.endSafe();
    GUM_CHECK_ASSERT_THROWS_NOTHING(table.erase(iter));
    CHECK_EQ(table.size(), static_cast< gum::Size >(3));
  }

  GUM_TEST(EraseByVal) {
    gum::HashTable< int, std::string > table;
    fill(table);

    GUM_CHECK_ASSERT_THROWS_NOTHING(table.eraseByVal("a"));
    CHECK_EQ(table.size(), static_cast< gum::Size >(5));
    GUM_CHECK_ASSERT_THROWS_NOTHING(table.eraseByVal("d"));
    CHECK_EQ(table.size(), static_cast< gum::Size >(4));
    GUM_CHECK_ASSERT_THROWS_NOTHING(table.eraseByVal("e"));
    CHECK_EQ(table.size(), static_cast< gum::Size >(3));
    GUM_CHECK_ASSERT_THROWS_NOTHING(table.eraseByVal("b"));
    CHECK_EQ(table.size(), static_cast< gum::Size >(2));
    GUM_CHECK_ASSERT_THROWS_NOTHING(table.eraseByVal("f"));
    CHECK_EQ(table.size(), static_cast< gum::Size >(1));

    GUM_CHECK_ASSERT_THROWS_NOTHING(table.eraseByVal("f"));
    GUM_CHECK_ASSERT_THROWS_NOTHING(table.eraseByVal("foo"));
    GUM_CHECK_ASSERT_THROWS_NOTHING(table.eraseByVal("bar"));
    GUM_CHECK_ASSERT_THROWS_NOTHING(table.eraseByVal("42"));

    CHECK_EQ(table.size(), static_cast< gum::Size >(1));
  }

  GUM_TEST(EraseAllVal) {
    gum::HashTable< int, std::string > table;

    GUM_CHECK_ASSERT_THROWS_NOTHING(table.insert(1, "Space, the final frontiere"));
    GUM_CHECK_ASSERT_THROWS_NOTHING(table.insert(2, "Space, the final frontiere"));
    GUM_CHECK_ASSERT_THROWS_NOTHING(table.insert(3, "Space, the final frontiere"));
    GUM_CHECK_ASSERT_THROWS_NOTHING(table.insert(4, "Space, the final frontiere"));
    GUM_CHECK_ASSERT_THROWS_NOTHING(table.insert(5, "Space, the final frontiere"));
    GUM_CHECK_ASSERT_THROWS_NOTHING(table.insert(6, "Space, the final frontiere"));
    GUM_CHECK_ASSERT_THROWS_NOTHING(table.insert(7, "Space, the final frontiere"));
    GUM_CHECK_ASSERT_THROWS_NOTHING(table.insert(8, "Space, the final frontiere"));
    GUM_CHECK_ASSERT_THROWS_NOTHING(table.insert(9, "Space, the final frontiere"));

    GUM_CHECK_ASSERT_THROWS_NOTHING(table.insert(10, "foo"));
    GUM_CHECK_ASSERT_THROWS_NOTHING(table.insert(11, "bar"));

    CHECK_EQ(table.size(), static_cast< gum::Size >(11));

    GUM_CHECK_ASSERT_THROWS_NOTHING(table.eraseAllVal("Space, the final frontiere"));

    CHECK_EQ(table.size(), static_cast< gum::Size >(2));

    GUM_CHECK_ASSERT_THROWS_NOTHING(table.eraseAllVal("Space, the final frontiere"));
    CHECK_EQ(table.size(), static_cast< gum::Size >(2));
  }

  GUM_TEST(Clear) {
    gum::HashTable< int, std::string > table;

    CHECK_EQ(table.size(), static_cast< gum::Size >(0));
    GUM_CHECK_ASSERT_THROWS_NOTHING(table.clear());
    CHECK_EQ(table.size(), static_cast< gum::Size >(0));

    fill(table);
    CHECK_EQ(table.size(), static_cast< gum::Size >(6));
    GUM_CHECK_ASSERT_THROWS_NOTHING(table.clear());
    CHECK_EQ(table.size(), static_cast< gum::Size >(0));
  }

  GUM_TEST(IsEmpty) {
    gum::HashTable< int, std::string > table;

    CHECK(table.empty());
    fill(table);
    CHECK(!table.empty());
    GUM_CHECK_ASSERT_THROWS_NOTHING(table.clear());
    CHECK(table.empty());
  }

  GUM_TEST(Exist) {
    gum::HashTable< int, std::string > table;

    CHECK(!table.exists(1));
    CHECK(!table.exists(42));

    fill(table);

    CHECK(table.exists(1));
    CHECK(table.exists(2));
    CHECK(table.exists(3));
    CHECK(table.exists(4));
    CHECK(table.exists(5));
    CHECK(table.exists(6));

    GUM_CHECK_ASSERT_THROWS_NOTHING(table.erase(4));

    CHECK(table.exists(1));
    CHECK(table.exists(2));
    CHECK(table.exists(3));
    CHECK(!table.exists(4));
    CHECK(table.exists(5));
    CHECK(table.exists(6));
  }

  GUM_TEST(key) {
    gum::HashTable< int, std::string > table;
    fill(table);
    int val = -1;

    GUM_CHECK_ASSERT_THROWS_NOTHING(val = table.key(1));
    CHECK_EQ(val, 1);
    GUM_CHECK_ASSERT_THROWS_NOTHING(val = table.key(2));
    CHECK_EQ(val, 2);
    GUM_CHECK_ASSERT_THROWS_NOTHING(val = table.key(3));
    CHECK_EQ(val, 3);
    GUM_CHECK_ASSERT_THROWS_NOTHING(val = table.key(4));
    CHECK_EQ(val, 4);
    GUM_CHECK_ASSERT_THROWS_NOTHING(val = table.key(5));
    CHECK_EQ(val, 5);
    GUM_CHECK_ASSERT_THROWS_NOTHING(val = table.key(6));
    CHECK_EQ(val, 6);

    CHECK_THROWS(table.key(42));
    GUM_CHECK_ASSERT_THROWS_NOTHING(table.erase(6));
    CHECK_THROWS(table.key(6));
  }

  GUM_TEST(keyByVal) {
    gum::HashTable< int, std::string > table;
    fill(table);

    int key = 0;

    GUM_CHECK_ASSERT_THROWS_NOTHING(key = table.keyByVal("a"));
    CHECK_EQ(key, 1);
    GUM_CHECK_ASSERT_THROWS_NOTHING(key = table.keyByVal("b"));
    CHECK_EQ(key, 2);
    GUM_CHECK_ASSERT_THROWS_NOTHING(key = table.keyByVal("c"));
    CHECK_EQ(key, 3);
    GUM_CHECK_ASSERT_THROWS_NOTHING(key = table.keyByVal("d"));
    CHECK_EQ(key, 4);
    GUM_CHECK_ASSERT_THROWS_NOTHING(key = table.keyByVal("e"));
    CHECK_EQ(key, 5);
    GUM_CHECK_ASSERT_THROWS_NOTHING(key = table.keyByVal("f"));
    CHECK_EQ(key, 6);

    CHECK_THROWS(table.keyByVal("foo"));
    GUM_CHECK_ASSERT_THROWS_NOTHING(table.erase(6));
    CHECK_THROWS(table.keyByVal("f"));
  }

  GUM_TEST(CopyOperator) {
    gum::HashTable< int, std::string > t1, t2, t3;
    fill(t1);

    GUM_CHECK_ASSERT_THROWS_NOTHING(t2 = t1);
    GUM_CHECK_ASSERT_THROWS_NOTHING(t3 = t2);

    CHECK_EQ(t1, t2);
    CHECK_EQ(t3, t2);
    CHECK_EQ(t1, t3);

    GUM_CHECK_ASSERT_THROWS_NOTHING(t2.clear());

    CHECK_NE(t1, t2);
    CHECK_NE(t2, t3);
    CHECK_EQ(t1, t3);
  }

  GUM_TEST(GenCopyOperator) {
    gum::HashTable< int, std::string > t2;
    gum::HashTable< int, std::string > t1, t3;
    fill(t1);

    GUM_CHECK_ASSERT_THROWS_NOTHING(t2 = t1);
    GUM_CHECK_ASSERT_THROWS_NOTHING(t3 = t2);

    CHECK_EQ(t1, t2);
    CHECK_EQ(t3, t2);
    CHECK_EQ(t1, t3);

    GUM_CHECK_ASSERT_THROWS_NOTHING(t2.clear());

    CHECK_NE(t1, t2);
    CHECK_NE(t2, t3);
    CHECK_EQ(t1, t3);
  }

  GUM_TEST(GetOperator) {
    gum::HashTable< int, std::string > t1;
    fill(t1);

    CHECK_EQ(t1[1], "a");
    CHECK_EQ(t1[2], "b");
    CHECK_EQ(t1[3], "c");
    CHECK_EQ(t1[4], "d");
    CHECK_EQ(t1[5], "e");
    CHECK_EQ(t1[6], "f");

    CHECK_THROWS(t1[42]);
    CHECK_THROWS(t1[-1]);
  }

  GUM_TEST(GetCopyOperator) {
    gum::HashTable< int, std::string > t1, t2;
    fill(t1);

    GUM_CHECK_ASSERT_THROWS_NOTHING(t2.insert(1, t1[1]));
    GUM_CHECK_ASSERT_THROWS_NOTHING(t2.insert(2, t1[2]));
    GUM_CHECK_ASSERT_THROWS_NOTHING(t2.insert(3, t1[3]));
    GUM_CHECK_ASSERT_THROWS_NOTHING(t2.insert(4, t1[4]));
    GUM_CHECK_ASSERT_THROWS_NOTHING(t2.insert(5, t1[5]));
    GUM_CHECK_ASSERT_THROWS_NOTHING(t2.insert(6, t1[6]));

    CHECK_EQ(t1, t2);

    CHECK_THROWS(t2.insert(4, t1[42]));
    CHECK_EQ(t2[4], t1[4]);
  }

  GUM_TEST(KeyUniqueness) {
    gum::HashTable< int, std::string > t1, t2;
    fill(t1);
    fill(t2);

    CHECK(t1.keyUniquenessPolicy());
    CHECK(t2.keyUniquenessPolicy());

    GUM_CHECK_ASSERT_THROWS_NOTHING(t2.setKeyUniquenessPolicy(false));
    CHECK(!t2.keyUniquenessPolicy());
    CHECK_EQ(t1, t2);
  }

  GUM_TEST(ResizePolicy) {
    gum::HashTable< int, std::string > t1, t2;
    fill(t1);
    fill(t2);

    CHECK(t1.resizePolicy());
    CHECK(t2.resizePolicy());

    GUM_CHECK_ASSERT_THROWS_NOTHING(t2.setResizePolicy(false));
    CHECK(!t2.resizePolicy());
    CHECK_EQ(t1, t2);
  }

  GUM_TEST(Size) {
    gum::HashTable< int, int > t1, t2;

    GUM_CHECK_ASSERT_THROWS_NOTHING(t2.setResizePolicy(false));

    CHECK_EQ(t1.capacity(), static_cast< gum::Size >(4));
    CHECK_EQ(t2.capacity(), static_cast< gum::Size >(4));

    for (int i = 0; i < 10000; i++) {
      GUM_CHECK_ASSERT_THROWS_NOTHING(t1.insert(i, i));
      GUM_CHECK_ASSERT_THROWS_NOTHING(t2.insert(i, i));
    }

    CHECK_NE(t1.capacity(), static_cast< gum::Size >(4));

    CHECK_EQ(t2.capacity(), static_cast< gum::Size >(4));
  }

  GUM_TEST(Map) {
    gum::HashTable< int, std::string > t1, map1, map2, map3, map4;
    fill(t1);

    GUM_CHECK_ASSERT_THROWS_NOTHING(map1 = t1.map(&mappingTestFunc_1));
    GUM_CHECK_ASSERT_THROWS_NOTHING(map2 = t1.map(&mappingTestFunc_2));
    GUM_CHECK_ASSERT_THROWS_NOTHING(map3 = t1.map(&mappingTestFunc_3));
    std::string str = "Space, the final frontiere.";
    GUM_CHECK_ASSERT_THROWS_NOTHING(map4 = t1.map(str));

    for (int i = 1; i < 7; i++) {
      CHECK_EQ(map1[i], t1[i] + ".foo");
      CHECK_EQ(map2[i], t1[i] + ".bar");
      CHECK_EQ(map3[i], t1[i] + ".42");
      CHECK_EQ(map4[i], str);
    }
  }

  GUM_TEST(Map2) {
    gum::HashTable< int, std::string > t1, map1, map2, map4;
    gum::HashTable< int, int >         map3, map5;
    fill(t1);

    GUM_CHECK_ASSERT_THROWS_NOTHING(map1 = t1.map(&mappingTestFunc_1));
    GUM_CHECK_ASSERT_THROWS_NOTHING(map2 = t1.map(&mappingTestFunc_2));
    GUM_CHECK_ASSERT_THROWS_NOTHING(map3 = t1.map(&mappingTestFunc_4));
    std::string str = "Space, the final frontiere.";
    GUM_CHECK_ASSERT_THROWS_NOTHING(map4 = t1.map(str));
    GUM_CHECK_ASSERT_THROWS_NOTHING(map5 = t1.map(12));

    for (int i = 1; i < 7; i++) {
      CHECK_EQ(map1[i], t1[i] + ".foo");
      CHECK_EQ(map2[i], t1[i] + ".bar");
      CHECK_EQ(map3[i], 2);
      CHECK_EQ(map4[i], str);
    }
  }

  GUM_TEST(Iterator_1) {
    gum::HashTable< int, std::string > t1;
    fill(t1);

    gum::List< std::string > expected, obtained;

    for (int i = 1; i < 7; i++) {
      expected.insert(t1[i]);
    }

    for (const auto& elt: t1)
      obtained.insert(elt.second);

    CHECK_EQ(expected.size(), obtained.size());

    for (gum::Size i = 0; i < obtained.size(); i++) {
      CHECK(expected.exists(obtained[i]));
    }
  }

  GUM_TEST(Iterator_2) {
    gum::HashTable< int, std::string > t1;
    fill(t1);

    gum::List< std::string > expected, obtained;

    for (int i = 1; i < 7; i++) {
      expected.insert(t1[i]);
    }

    for (const auto& elt: t1)
      obtained.insert(elt.second);

    CHECK_EQ(expected.size(), obtained.size());

    for (gum::Size i = 0; i < obtained.size(); i++) {
      CHECK(expected.exists(obtained[i]));
    }
  }

  GUM_TEST(_float_hash) {
    gum::Size                             size = 20;
    gum::HashTable< float, unsigned int > t1;

    for (unsigned int i = 0; i < size; ++i) {
      float nb = i + i * 0.01f;
      t1.insert(nb, i * 1000 + i);
    }

    std::vector< float > vect(size + 1);

    for (gum::Idx i = 0; i < vect.size(); ++i) {
      vect[i] = i + i * 0.01f;
    }

    for (gum::Idx i = 0; i < size; ++i) {
      CHECK(t1.exists(vect[i]));
      CHECK_EQ(t1[vect[i]], i * 1000 + i);
    }
  }

  GUM_TEST(_float_pair_hash) {
    gum::Size                                                 size = 20;
    gum::HashTable< std::pair< float, float >, unsigned int > t1;

    for (unsigned int i = 0; i < size; ++i) {
      float nb1 = i + i * 0.01f;
      float nb2 = float(i * 2);
      t1.insert(std::pair< float, float >(nb1, nb2), i * 1000 + i);
    }

    std::vector< float > vect(size + 1);

    for (gum::Idx i = 0; i < vect.size(); ++i) {
      vect[i] = i + i * 0.01f;
    }

    for (gum::Idx i = 0; i < size; ++i) {
      std::pair< float, float > thepair(vect[i], float(2.0 * i));
      CHECK(t1.exists(thepair));
      CHECK_EQ(t1[thepair], i * 1000 + i);
    }
  }

  GUM_TEST(_double_hash) {
    gum::Size                              size = 20;
    gum::HashTable< double, unsigned int > t1;

    for (unsigned int i = 0; i < size; ++i) {
      double nb = i + i * 0.01f;
      t1.insert(nb, i * 1000 + i);
    }

    std::vector< double > vect(size + 1);

    for (gum::Idx i = 0; i < vect.size(); ++i) {
      vect[i] = i + i * 0.01f;
    }

    for (gum::Idx i = 0; i < size; ++i) {
      CHECK(t1.exists(vect[i]));
      CHECK_EQ(t1[vect[i]], i * 1000 + i);
    }
  }

  GUM_TEST(_double_pair_hash) {
    gum::Size                                                   size = 20;
    gum::HashTable< std::pair< double, double >, unsigned int > t1;

    for (unsigned int i = 0; i < size; ++i) {
      double nb1 = i + i * 0.01;
      double nb2 = i * 2;
      t1.insert(std::pair< double, double >(nb1, nb2), i * 1000 + i);
    }

    std::vector< double > vect(size + 1);

    for (gum::Idx i = 0; i < vect.size(); ++i) {
      vect[i] = i + i * 0.01;
    }

    for (gum::Idx i = 0; i < size; ++i) {
      std::pair< double, double > thepair(vect[i], double(2.0 * i));
      CHECK(t1.exists(thepair));
      CHECK_EQ(t1[thepair], i * 1000 + i);
    }
  }

  GUM_TEST(StringsAreSpread) {
    // strings of 8 characters (once all in the same slot), shorter and longer ones
    for (const std::string prefix:
         {"", "id", "label", "node_", "AB100", "client-", "a_long_prefix_"}) {
      gum::HashFunc< std::string > hash;
      hash.resize(512);
      std::vector< int > slots(512, 0);
      for (int i = 100; i < 1000; ++i) {
        const auto key  = prefix + std::to_string(i);
        const auto slot = hash(key);
        REQUIRE_LT(slot, gum::Size(512));
        CHECK_EQ(hash(std::string_view(key)), slot);
        ++slots[slot];
      }
      INFO(prefix);
      CHECK_LT(*std::max_element(slots.begin(), slots.end()), 20);
    }
  }

  GUM_TEST(Initializer_list) {
    gum::HashTable< unsigned int, std::string > table{std::make_pair(3U, "a"),
                                                      std::make_pair(2U, "b")};

    CHECK_EQ(table.size(), (gum::Size) static_cast< gum::Size >(2));
    CHECK_EQ(table.exists(3U), true);
    CHECK_EQ(table.exists(2U), true);
  }
}   // namespace gum_tests
