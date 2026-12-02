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
#include <sstream>
#include <utility>
#include <vector>

#include <agrum/base/core/exceptions.h>
#include <agrum/base/multidim/aggregators/amplitude.h>
#include <agrum/base/multidim/aggregators/and.h>
#include <agrum/base/multidim/aggregators/count.h>
#include <agrum/base/multidim/aggregators/exists.h>
#include <agrum/base/multidim/aggregators/forall.h>
#include <agrum/base/multidim/aggregators/max.h>
#include <agrum/base/multidim/aggregators/median.h>
#include <agrum/base/multidim/aggregators/min.h>
#include <agrum/base/multidim/aggregators/or.h>
#include <agrum/base/multidim/aggregators/sum.h>
#include <agrum/base/multidim/tensor.h>
#include <agrum/base/variables/integerVariable.h>
#include <agrum/base/variables/labelizedVariable.h>
#include <agrum/base/variables/rangeVariable.h>
#include <agrum/BN/BayesNet.h>

#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

namespace gum_tests {

  struct MultiDimAggregatorTestSuite {
    protected:
    static float _is_min_(gum::Idx a, gum::Idx b, gum::Idx c, gum::Idx d) {
      gum::Idx tmp = b;

      if (tmp > c) tmp = c;

      if (tmp > d) tmp = d;

      return (tmp == a) ? static_cast< float >(1) : static_cast< float >(0);
    }   // namespace gum_tests

    static float _is_max_(gum::Idx a, gum::Idx b, gum::Idx c, gum::Idx d) {
      gum::Idx tmp;
      tmp = b;

      if (tmp < c) tmp = c;

      if (tmp < d) tmp = d;

      return (tmp == a) ? static_cast< float >(1) : static_cast< float >(0);
    }

    static float _is_median3_(gum::Idx a, gum::Idx b, gum::Idx c, gum::Idx d) {
      gum::Idx tmp = 0;

      if (b <= c) {
        if (c <= d) {
          tmp = c;     // b<=c<=d
        } else {
          if (b <= d) {
            tmp = d;   // b<=d<c
          } else {
            tmp = b;   // d<b<c
          }
        }
      } else {         // b>c
        if (c >= d) {
          tmp = c;     // b>c>=d
        } else {       // d>b
          if (b >= d) {
            tmp = d;   // b>=d>c
          } else {
            tmp = b;   // c<b<d
          }
        }
      }

      return (tmp == a) ? static_cast< float >(1) : static_cast< float >(0);
    }

    static float _is_median4_(gum::Idx a, gum::Idx b, gum::Idx c, gum::Idx d, gum::Idx e) {
      gum::Idx tmp = 0;
      gum::Idx l1, h1, l2, h2, m1, m2;
      // gum::Idx hh, ll;

      if (b < c) {
        l1 = b;
        h1 = c;
      } else {
        l1 = c;
        h1 = b;
      }

      if (d < e) {
        l2 = d;
        h2 = e;
      } else {
        l2 = e;
        h2 = d;
      }

      if (l1 < l2) {   // we do not keep ll : lowest value
        // ll = l1;
        m1 = l2;
      } else {
        // ll = l2;
        m1 = l1;
      }

      if (h1 > h2) {   // we do not keep hh : highest value
        // hh = h1;
        m2 = h2;
      } else {
        // hh = h2;
        m2 = h1;
      }

      if (m1 > m2) {   // (ll,m2,m1,hh)
        tmp = m2;
        m2  = m1;
        m1  = tmp;
      }

      // the order is now ll<=m1<=m2<=hh
      tmp = (m2 + m1) / 2;
      return (tmp == a) ? static_cast< float >(1) : static_cast< float >(0);
    }

    static float _is_amplitude_(gum::Idx a, gum::Idx b, gum::Idx c, gum::Idx d, gum::Idx e) {
      gum::Idx tmp = 0;
      gum::Idx l1, h1, l2, h2;
      // gum::Idx m1, m2;
      gum::Idx hh, ll;

      if (b < c) {
        l1 = b;
        h1 = c;
      } else {
        l1 = c;
        h1 = b;
      }

      if (d < e) {
        l2 = d;
        h2 = e;
      } else {
        l2 = e;
        h2 = d;
      }

      if (l1 < l2) {   // we do not keep median values
        ll = l1;
        // m1 = l2;
      } else {
        ll = l2;
        // m1 = l1;
      }

      if (h1 > h2) {   // we do not keep median valeus
        hh = h1;
        // m2 = h2;
      } else {
        hh = h2;
        // m2 = h1;
      }

      // the order is now ll<=(m1<=m2)<=hh
      tmp = hh - ll;
      return (tmp == a) ? static_cast< float >(1) : static_cast< float >(0);
    }

    static float _is_count_2_(gum::Idx a, gum::Idx b, gum::Idx c, gum::Idx d) {
      gum::Idx tmp;
      tmp = static_cast< gum::Idx >(0);

      if (b == static_cast< gum::Idx >(2)) tmp++;

      if (c == static_cast< gum::Idx >(2)) tmp++;

      if (d == static_cast< gum::Idx >(2)) tmp++;

      return (tmp == a) ? static_cast< float >(1) : static_cast< float >(0);
    }

    static float _is_forall_2_(gum::Idx a, gum::Idx b, gum::Idx c, gum::Idx d) {
      gum::Idx tmp;

      tmp = ((b == static_cast< gum::Idx >(2)) && (c == static_cast< gum::Idx >(2))
             && (d == static_cast< gum::Idx >(2)))
              ? static_cast< gum::Idx >(1)
              : static_cast< gum::Idx >(0);

      return (tmp == a) ? static_cast< float >(1) : static_cast< float >(0);
    }

    static float _is_exists_2_(gum::Idx a, gum::Idx b, gum::Idx c, gum::Idx d) {
      gum::Idx tmp;

      tmp = ((b == static_cast< gum::Idx >(2)) || (c == static_cast< gum::Idx >(2))
             || (d == static_cast< gum::Idx >(2)))
              ? static_cast< gum::Idx >(1)
              : static_cast< gum::Idx >(0);

      return (tmp == a) ? static_cast< float >(1) : static_cast< float >(0);
    }

    static float _is_or_(gum::Idx a, gum::Idx b, gum::Idx c, gum::Idx d) {
      gum::Idx tmp;

      tmp = ((b == static_cast< gum::Idx >(1)) || (c == static_cast< gum::Idx >(1))
             || (d == static_cast< gum::Idx >(1)))
              ? static_cast< gum::Idx >(1)
              : static_cast< gum::Idx >(0);

      return (tmp == a) ? static_cast< float >(1) : static_cast< float >(0);
    }

    static float _is_and_(gum::Idx a, gum::Idx b, gum::Idx c, gum::Idx d) {
      gum::Idx tmp;

      tmp = ((b == static_cast< gum::Idx >(1)) && (c == static_cast< gum::Idx >(1))
             && (d == static_cast< gum::Idx >(1)))
              ? static_cast< gum::Idx >(1)
              : static_cast< gum::Idx >(0);

      return (tmp == a) ? static_cast< float >(1) : static_cast< float >(0);
    }

    static float _is_sum_(gum::Idx a, gum::Idx b, gum::Idx c, gum::Idx d, gum::Idx maxA) {
      gum::Idx tmp = b + c + d;
      if (tmp > maxA) { tmp = maxA; }
      return (tmp == a) ? static_cast< float >(1) : static_cast< float >(0);
    }

    public:


    protected:
    static std::string pot2arr_(const gum::aggregator::MultiDimAggregator< double >& p) {
      std::stringstream v;
      bool              first = true;

      gum::Instantiation Ind(p);
      for (Ind.setFirst(); !Ind.end(); ++Ind) {
        if (!first) v << "-";
        else first = false;

        v << p.get(Ind);
      }

      return v.str();
    }

    public:
  };

  GUM_TEST(CreationMin) {
    gum::RangeVariable a("a", "", 0, 3), b("b", "", 0, 3), c("c", "", 0, 3), d("d", "", 0, 3);
    gum::aggregator::Min< double > p;
    GUM_CHECK_ASSERT_THROWS_NOTHING(p << a << b << c << d);
    CHECK_EQ(p.toString(), "a:Range([0,3])=min(b:Range([0,3]),c:Range([0,3]),d:Range([0,3]))");

    gum::Instantiation i(p);

    for (i.setFirst(); !i.end(); ++i) {
      CHECK_EQ(p[i], _is_min_(i.val(a), i.val(b), i.val(c), i.val(d)));
    }
  }

  GUM_TEST(CreationMax) {
    gum::RangeVariable a("a", "", 0, 3), b("b", "", 0, 3), c("c", "", 0, 3), d("d", "", 0, 3);
    gum::aggregator::Max< double > p;
    GUM_CHECK_ASSERT_THROWS_NOTHING(p << a << b << c << d);
    CHECK_EQ(p.toString(), "a:Range([0,3])=max(b:Range([0,3]),c:Range([0,3]),d:Range([0,3]))");

    gum::Instantiation i(p);

    for (i.setFirst(); !i.end(); ++i) {
      CHECK_EQ(p[i], _is_max_(i.val(a), i.val(b), i.val(c), i.val(d)));
    }
  }

  GUM_TEST(CreationCount) {
    gum::RangeVariable a("a", "", 0, 3), b("b", "", 0, 3), c("c", "", 0, 3), d("d", "", 0, 3);
    gum::aggregator::Count< double > p(static_cast< gum::Idx >(2));
    GUM_CHECK_ASSERT_THROWS_NOTHING(p << a << b << c << d);
    CHECK((p.toString())
          == ("a:Range([0,3])=count[2](b:Range([0,3]),c:Range([0,3]),d:Range([0,3]))"));

    gum::Instantiation i(p);

    for (i.setFirst(); !i.end(); ++i) {
      CHECK_EQ(p[i], _is_count_2_(i.val(a), i.val(b), i.val(c), i.val(d)));
    }
  }

  GUM_TEST(CreationForall) {
    gum::RangeVariable a("a", "", 0, 3), b("b", "", 0, 3), c("c", "", 0, 3), d("d", "", 0, 3);
    gum::aggregator::Forall< double > p(static_cast< gum::Idx >(2));
    GUM_CHECK_ASSERT_THROWS_NOTHING(p << a << b << c << d);
    CHECK((p.toString())
          == ("a:Range([0,3])=forall[2](b:Range([0,3]),c:Range([0,3]),d:Range([0,3]))"));

    gum::Instantiation i(p);

    for (i.setFirst(); !i.end(); ++i) {
      CHECK_EQ(p[i], _is_forall_2_(i.val(a), i.val(b), i.val(c), i.val(d)));
    }
  }

  GUM_TEST(CreationExists) {
    gum::RangeVariable a("a", "", 0, 3), b("b", "", 0, 3), c("c", "", 0, 3), d("d", "", 0, 3);
    gum::aggregator::Exists< double > p(static_cast< gum::Idx >(2));
    GUM_CHECK_ASSERT_THROWS_NOTHING(p << a << b << c << d);
    CHECK((p.toString())
          == ("a:Range([0,3])=exists[2](b:Range([0,3]),c:Range([0,3]),d:Range([0,3]))"));

    gum::Instantiation i(p);

    for (i.setFirst(); !i.end(); ++i) {
      CHECK_EQ(p[i], _is_exists_2_(i.val(a), i.val(b), i.val(c), i.val(d)));
    }
  }

  GUM_TEST(CreationOR) {
    gum::LabelizedVariable a("a", "", {"0", "1"}), b("b", "", {"0", "1", "2", "3"}),
        c("c", "", {"0", "1"}), d("d", "", {"0", "1"});
    gum::aggregator::Or< double > p;
    GUM_CHECK_ASSERT_THROWS_NOTHING(p << a << b << c << d);
    CHECK((p.toString())
          == ("a:Labelized({0|1})=or(b:Labelized({0|1|2|3}),c:Labelized({0|1}),d:Labelized({0|1})"
              ")"));

    gum::Instantiation i(p);

    for (i.setFirst(); !i.end(); ++i) {
      CHECK_EQ(p[i], _is_or_(i.val(a), i.val(b), i.val(c), i.val(d)));
    }
  }

  GUM_TEST(CreationAND) {
    gum::LabelizedVariable a("a", "", {"0", "1"}), b("b", "", {"0", "1", "2", "3"}),
        c("c", "", {"0", "1"}), d("d", "", {"0", "1"});
    gum::aggregator::And< double > p;
    GUM_CHECK_ASSERT_THROWS_NOTHING(p << a << b << c << d);
    CHECK((p.toString())
          == ("a:Labelized({0|1})=and(b:Labelized({0|1|2|3}),c:Labelized({0|1}),d:Labelized({0|1}"
              "))"));

    gum::Instantiation i(p);

    for (i.setFirst(); !i.end(); ++i) {
      CHECK_EQ(p[i], _is_and_(i.val(a), i.val(b), i.val(c), i.val(d)));
    }
  }

  GUM_TEST(CreationMedian3) {
    gum::LabelizedVariable a("a", "", {"0", "1", "2", "3"}), b("b", "", {"0", "1", "2", "3"}),
        c("c", "", {"0", "1", "2", "3"}), d("d", "", {"0", "1", "2", "3"});
    gum::aggregator::Median< double > p;
    GUM_CHECK_ASSERT_THROWS_NOTHING(p << a << b << c << d);
    CHECK((p.toString())
          == ("a:Labelized({0|1|2|3})=median(b:Labelized({0|1|2|3}),c:Labelized({0|1|2|3})"
              ",d:Labelized({0|1|2|3}))"));

    gum::Instantiation i(p);

    for (i.setFirst(); !i.end(); ++i) {
      CHECK_EQ(_is_median3_(i.val(a), i.val(b), i.val(c), i.val(d)), p[i]);
    }
  }

  GUM_TEST(CreationMedian4) {
    gum::LabelizedVariable a("a", "", {"0", "1", "2", "3"}), b("b", "", {"0", "1", "2", "3"}),
        c("c", "", {"0", "1", "2", "3"}), d("d", "", {"0", "1", "2", "3"}),
        e("e", "", {"0", "1", "2", "3"});
    gum::aggregator::Median< double > p;
    GUM_CHECK_ASSERT_THROWS_NOTHING(p << a << b << c << d << e);
    CHECK((p.toString())
          == ("a:Labelized({0|1|2|3})=median(b:Labelized({0|1|2|3}),c:Labelized({0|1|2|3})"
              ",d:Labelized({0|1|2|3}),e:Labelized({0|1|2|3}))"));

    gum::Instantiation i(p);

    for (i.setFirst(); !i.end(); ++i) {
      CHECK_EQ(_is_median4_(i.val(a), i.val(b), i.val(c), i.val(d), i.val(e)), p[i]);
    }
  }

  GUM_TEST(CreationAmplitude) {
    // amplitude needs numerical variables
    gum::RangeVariable a("a", "", 0, 3), b("b", "", 0, 3), c("c", "", 0, 3), d("d", "", 0, 3),
        e("e", "", 0, 3);
    gum::aggregator::Amplitude< double > p;
    GUM_CHECK_ASSERT_THROWS_NOTHING(p << a << b << c << d << e);
    CHECK((p.toString())
          == ("a:Range([0,3])=amplitude(b:Range([0,3]),c:Range([0,3]),d:Range([0,3]),"
              "e:Range([0,3]))"));

    gum::Instantiation i(p);

    for (i.setFirst(); !i.end(); ++i) {
      CHECK_EQ(_is_amplitude_(i.val(a), i.val(b), i.val(c), i.val(d), i.val(e)), p[i]);
    }
  }

  GUM_TEST(TensorMin) {
    gum::RangeVariable a("a", "", 0, 3), b("b", "", 0, 3), c("c", "", 0, 3), d("d", "", 0, 3);

    gum::Tensor< int > p(new gum::aggregator::Min< int >());
    GUM_CHECK_ASSERT_THROWS_NOTHING(p << a << b << c << d);

    gum::Instantiation i(p);

    for (i.setFirst(); !i.end(); ++i) {
      CHECK_EQ(p[i], _is_min_(i.val(a), i.val(b), i.val(c), i.val(d)));
    }

    // it is not allowed to change a value but can only be detected at the
    // next
    // access
    i.setFirst();

    CHECK_THROWS_AS(p.set(i, 3), const gum::OperationNotAllowed&);

    CHECK_THROWS_AS(p.fill(0), const gum::OperationNotAllowed&);
  }

  GUM_TEST(CreationSum) {
    try {
      gum::RangeVariable a("a", "", 0, 8), b("b", "", 0, 3), c("c", "", 0, 3), d("d", "", 0, 3);
      gum::aggregator::Sum< double > p;
      GUM_CHECK_ASSERT_THROWS_NOTHING(p << a << b << c << d);
      CHECK((p.toString()) == ("a:Range([0,8])=sum(b:Range([0,3]),c:Range([0,3]),d:Range([0,3]))"));

      gum::Instantiation i(p);

      for (i.setFirst(); !i.end(); ++i) {
        CHECK((p[i])
              == (_is_sum_(i.val(a), i.val(b), i.val(c), i.val(d), static_cast< gum::Idx >(8))));
      }
    } catch (gum::Exception& e) { GUM_SHOWERROR(e); }
  }

  GUM_TEST(Or_ZeroParent) {
    gum::RangeVariable a("a", "", 2), b("b", "", 2);

    std::string                   res0 = "1-0";
    std::string                   res1 = "1-0-0-1";
    gum::aggregator::Or< double > p;

    gum::Instantiation ind(p);
    std::string        s;

    CHECK_THROWS_AS(p.get(ind), const gum::NotFound&);

    p << a;
    GUM_CHECK_ASSERT_THROWS_NOTHING(s = pot2arr_(p));
    CHECK_EQ(s, res0);

    p << b;
    GUM_CHECK_ASSERT_THROWS_NOTHING(p.toString());
    GUM_CHECK_ASSERT_THROWS_NOTHING(s = pot2arr_(p));
    CHECK_EQ(s, res1);
  }

  GUM_TEST(And_ZeroParent) {
    gum::RangeVariable a("a", "", 2), b("b", "", 2);

    std::string                    res0 = "0-1";
    std::string                    res1 = "1-0-0-1";
    gum::aggregator::And< double > p;

    gum::Instantiation ind(p);
    std::string        s;

    CHECK_THROWS_AS(p.get(ind), const gum::NotFound&);

    p << a;
    GUM_CHECK_ASSERT_THROWS_NOTHING(s = pot2arr_(p));
    CHECK_EQ(s, res0);

    p << b;
    GUM_CHECK_ASSERT_THROWS_NOTHING(p.toString());
    GUM_CHECK_ASSERT_THROWS_NOTHING(s = pot2arr_(p));
    CHECK_EQ(s, res1);
  }

  GUM_TEST(Exists_ZeroParent) {
    gum::RangeVariable a("a", "", 2), b("b", "", 4);

    std::string                       res0 = "1-0";
    std::string                       res1 = "1-0-1-0-0-1-1-0";
    gum::aggregator::Exists< double > p(2);

    gum::Instantiation ind(p);
    std::string        s;

    CHECK_THROWS_AS(p.get(ind), const gum::NotFound&);

    p << a;
    GUM_CHECK_ASSERT_THROWS_NOTHING(s = pot2arr_(p));
    CHECK_EQ(s, res0);

    p << b;
    GUM_CHECK_ASSERT_THROWS_NOTHING(p.toString());
    GUM_CHECK_ASSERT_THROWS_NOTHING(s = pot2arr_(p));
    CHECK_EQ(s, res1);
  }

  GUM_TEST(Forall_ZeroParent) {
    gum::RangeVariable a("a", "", 2), b("b", "", 4);

    std::string                       res0 = "0-1";
    std::string                       res1 = "1-0-1-0-0-1-1-0";
    gum::aggregator::Forall< double > p(2);

    gum::Instantiation ind(p);
    std::string        s;

    CHECK_THROWS_AS(p.get(ind), const gum::NotFound&);

    p << a;
    GUM_CHECK_ASSERT_THROWS_NOTHING(s = pot2arr_(p));
    CHECK_EQ(s, res0);

    p << b;
    GUM_CHECK_ASSERT_THROWS_NOTHING(p.toString());
    GUM_CHECK_ASSERT_THROWS_NOTHING(s = pot2arr_(p));
    CHECK_EQ(s, res1);
  }

  GUM_TEST(Min_ZeroParent) {
    gum::RangeVariable a("a", "", 4), b("b", "", 4);

    std::string                    res0 = "0-0-0-1";   // min of zero value is +infinity
    std::string                    res1 = "1-0-0-0-0-1-0-0-0-0-1-0-0-0-0-1";
    gum::aggregator::Min< double > p;

    gum::Instantiation ind(p);
    std::string        s;

    CHECK_THROWS_AS(p.get(ind), const gum::NotFound&);

    p << a;
    GUM_CHECK_ASSERT_THROWS_NOTHING(s = pot2arr_(p));
    CHECK_EQ(s, res0);

    p << b;
    GUM_CHECK_ASSERT_THROWS_NOTHING(p.toString());
    GUM_CHECK_ASSERT_THROWS_NOTHING(s = pot2arr_(p));
    CHECK_EQ(s, res1);
  }

  GUM_TEST(Max_ZeroParent) {
    gum::RangeVariable a("a", "", 4), b("b", "", 4);

    std::string                    res0 = "1-0-0-0";   // max of zero value is -infinity
    std::string                    res1 = "1-0-0-0-0-1-0-0-0-0-1-0-0-0-0-1";
    gum::aggregator::Max< double > p;

    gum::Instantiation ind(p);
    std::string        s;

    CHECK_THROWS_AS(p.get(ind), const gum::NotFound&);

    p << a;
    GUM_CHECK_ASSERT_THROWS_NOTHING(s = pot2arr_(p));
    CHECK_EQ(s, res0);

    p << b;
    GUM_CHECK_ASSERT_THROWS_NOTHING(p.toString());
    GUM_CHECK_ASSERT_THROWS_NOTHING(s = pot2arr_(p));
    CHECK_EQ(s, res1);
  }

  GUM_TEST(Count_ZeroParent) {
    gum::RangeVariable a("a", "", 4), b("b", "", 2);

    std::string                      res0 = "1-0-0-0";
    std::string                      res1 = "1-0-0-0-0-1-0-0";
    gum::aggregator::Count< double > p(1);

    gum::Instantiation ind(p);
    std::string        s;

    CHECK_THROWS_AS(p.get(ind), const gum::NotFound&);

    p << a;
    GUM_CHECK_ASSERT_THROWS_NOTHING(s = pot2arr_(p));
    CHECK_EQ(s, res0);

    p << b;
    GUM_CHECK_ASSERT_THROWS_NOTHING(p.toString());
    GUM_CHECK_ASSERT_THROWS_NOTHING(s = pot2arr_(p));
    CHECK_EQ(s, res1);
  }

  GUM_TEST(Amplitude_ZeroParent) {
    gum::RangeVariable a("a", "", 0, 3), b("b", "", 0, 1);

    std::string                          res0 = "1-0-0-0";
    std::string                          res1 = "1-0-0-0-1-0-0-0";
    gum::aggregator::Amplitude< double > p;

    gum::Instantiation ind(p);
    std::string        s;

    CHECK_THROWS_AS(p.get(ind), const gum::NotFound&);

    p << a;
    GUM_CHECK_ASSERT_THROWS_NOTHING(s = pot2arr_(p));
    CHECK_EQ(s, res0);

    p << b;
    GUM_CHECK_ASSERT_THROWS_NOTHING(p.toString());
    GUM_CHECK_ASSERT_THROWS_NOTHING(s = pot2arr_(p));
    CHECK_EQ(s, res1);
  }

  GUM_TEST(Median_ZeroParent) {
    gum::RangeVariable a("a", "", 4), b("b", "", 2);

    std::string                       res0 = "1-0-0-0";
    std::string                       res1 = "1-0-0-0-0-1-0-0";
    gum::aggregator::Median< double > p;

    gum::Instantiation ind(p);
    std::string        s;

    CHECK_THROWS_AS(p.get(ind), const gum::NotFound&);

    p << a;
    GUM_CHECK_ASSERT_THROWS_NOTHING(s = pot2arr_(p));
    CHECK_EQ(s, res0);

    p << b;
    GUM_CHECK_ASSERT_THROWS_NOTHING(p.toString());
    GUM_CHECK_ASSERT_THROWS_NOTHING(s = pot2arr_(p));
    CHECK_EQ(s, res1);
  }

  GUM_TEST(SumOnValuesWithOffsetRanges) {
    // issue #201: Sum adds the values of the parents (not their indices) and saturates at both
    // bounds of the aggregator
    for (const auto& [lo, hi]: {std::pair< long, long >{-5, 5}, {-10, -5}, {5, 7}, {0, 4}}) {
      gum::RangeVariable             s("S", "", lo, hi), a("A", "", lo, hi), b("B", "", lo, hi);
      gum::aggregator::Sum< double > agg;
      agg << s << a << b;
      gum::Instantiation I(agg);
      for (I.setFirst(); !I.end(); I.inc()) {
        const double expected
            = std::clamp(a.numerical(I.val(a)) + b.numerical(I.val(b)), double(lo), double(hi));
        CHECK_MESSAGE(agg.get(I) == ((s.numerical(I.val(s)) == expected) ? 1.0 : 0.0),
                      "[" << lo << "," << hi << "] " << I);
      }
    }
  }

  GUM_TEST(SumOnValuesWithIntegerVariables) {
    gum::IntegerVariable s("S", "", {0, 5, 10, 15, 20}), a("A", "", {0, 5, 10}),
        b("B", "", {0, 5, 10});
    gum::aggregator::Sum< double > agg;
    agg << s << a << b;
    gum::Instantiation I(agg);
    for (I.setFirst(); !I.end(); I.inc()) {
      const double expected = a.numerical(I.val(a)) + b.numerical(I.val(b));
      CHECK_MESSAGE(agg.get(I) == ((s.numerical(I.val(s)) == expected) ? 1.0 : 0.0), I);
    }
  }

  GUM_TEST(MinMaxOnValuesWithHeterogeneousRanges) {
    // issue #198: with parents in [0,1] and [10,11], MIN(A=1, C=10) is 1 (and not the min of the
    // indices, 0)
    gum::RangeVariable             y("Y", "", 0, 11), a("A", "", 0, 1), c("C", "", 10, 11);
    gum::aggregator::Min< double > min;
    min << y << a << c;
    gum::aggregator::Max< double > max;
    max << y << a << c;
    gum::Instantiation I(min);
    for (I.setFirst(); !I.end(); I.inc()) {
      const double va = a.numerical(I.val(a)), vc = c.numerical(I.val(c)),
                   vy = y.numerical(I.val(y));
      CHECK_MESSAGE(min.get(I) == ((vy == std::min(va, vc)) ? 1.0 : 0.0), I);
      CHECK_MESSAGE(max.get(I) == ((vy == std::max(va, vc)) ? 1.0 : 0.0), I);
    }
  }

  GUM_TEST(MedianAndAmplitudeOnValues) {
    gum::RangeVariable a("A", "", 10, 12), b("B", "", 10, 12), c("C", "", 10, 12),
        m("M", "", 10, 12), w("W", "", 0, 2);
    gum::aggregator::Median< double > median;
    median << m << a << b << c;
    gum::aggregator::Amplitude< double > amplitude;
    amplitude << w << a << b << c;
    gum::Instantiation I(median);
    gum::Instantiation J(amplitude);
    for (I.setFirst(); !I.end(); I.inc()) {
      std::vector< double > v
          = {a.numerical(I.val(a)), b.numerical(I.val(b)), c.numerical(I.val(c))};
      std::sort(v.begin(), v.end());
      CHECK_MESSAGE(median.get(I) == ((m.numerical(I.val(m)) == v[1]) ? 1.0 : 0.0), I);
    }
    for (J.setFirst(); !J.end(); J.inc()) {
      std::vector< double > v
          = {a.numerical(J.val(a)), b.numerical(J.val(b)), c.numerical(J.val(c))};
      std::sort(v.begin(), v.end());
      CHECK_MESSAGE(amplitude.get(J) == ((w.numerical(J.val(w)) == v[2] - v[0]) ? 1.0 : 0.0), J);
    }
  }

  GUM_TEST(MinMaxOnLabelsFollowTheirOrder) {
    // labelized variables: the order of the labels is used (ordinal aggregation)
    gum::LabelizedVariable y("Y", "", {"low", "medium", "high"}),
        a("A", "", {"low", "medium", "high"}), b("B", "", {"low", "medium", "high"});
    gum::aggregator::Min< double > min;
    min << y << a << b;
    gum::Instantiation I(min);
    for (I.setFirst(); !I.end(); I.inc())
      CHECK_EQ(min.get(I), (I.val(y) == std::min(I.val(a), I.val(b))) ? 1.0 : 0.0);
  }

  GUM_TEST(NumericalAggregatorsRejectIncompatibleVariables) {
    gum::RangeVariable     r("R", "", 0, 4), r2("R2", "", 0, 4);
    gum::LabelizedVariable l("L", "", {"0", "1"}), l2("L2", "", {"0", "1"});

    // sum and amplitude: numerical variables only (aggregator and parents)
    {
      gum::aggregator::Sum< double > sum;
      sum << r;
      CHECK_THROWS_AS(sum << l, const gum::TypeError&);
      CHECK_EQ(sum.nbrDim(), gum::Size(1));
    }
    {
      gum::aggregator::Sum< double > sum;
      CHECK_THROWS_AS(sum << l, const gum::TypeError&);
    }
    {
      gum::aggregator::Amplitude< double > amplitude;
      amplitude << r;
      CHECK_THROWS_AS(amplitude << l, const gum::TypeError&);
    }
    // min, max, median: labelized or numerical, but not both
    {
      gum::aggregator::Min< double > min;
      min << r << r2;
      CHECK_THROWS_AS(min << l, const gum::TypeError&);
    }
    {
      gum::aggregator::Max< double > max;
      max << l << l2;
      CHECK_THROWS_AS(max << r, const gum::TypeError&);
    }
    {
      gum::aggregator::Median< double > median;
      median << l;
      CHECK_THROWS_AS(median << r, const gum::TypeError&);
    }
  }
}   // namespace gum_tests
