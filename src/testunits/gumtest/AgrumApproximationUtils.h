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


#ifndef AGRUM_AGRUMAPPROXIMATIONUTILS_H_H
#define AGRUM_AGRUMAPPROXIMATIONUTILS_H_H
#include <algorithm>

#include <agrum/agrum.h>

#include <agrum/base/core/approximations/IApproximationSchemeConfiguration.h>
#include <agrum/BN/BayesNet.h>
#include <agrum/BN/inference/lazyPropagation.h>
#include <agrum/BN/inference/tools/approximateInference.h>

#include <testunits/gumtest/AgrumTestSuite.h>

template < gum::GUM_Numeric GUM_SCALAR >
void unsharpen(const gum::BayesNet< GUM_SCALAR >& bn) {
  for (const auto nod: bn.nodes().asNodeSet()) {
    bn.cpt(nod).translate(1);
    bn.cpt(nod).normalizeAsCPT();
  }
}

template < gum::GUM_Numeric GUM_SCALAR >
bool compareInference(const std::string&                       file,
                      int                                      line,
                      const gum::BayesNet< GUM_SCALAR >&       bn,
                      gum::LazyPropagation< GUM_SCALAR >&      lazy,
                      gum::ApproximateInference< GUM_SCALAR >& inf,
                      double                                   errmax = 5e-2) {
  GUM_SCALAR  err    = static_cast< GUM_SCALAR >(0);
  std::string argstr = "";

  for (const auto& node: bn.nodes()) {
    if (!inf.BN().internalDag().exists(node)) continue;
    GUM_SCALAR e = (inf.posterior(node) - lazy.posterior(node)).abs().max();

    if (e > err) {
      err    = e;
      argstr = bn.variable(node).name() + " (err=" + std::to_string(err) + ") : \n";
      argstr += "  lazy : " + lazy.posterior(node).toString() + "\n";
      argstr += "  inf : " + inf.posterior(node).toString() + " \n";
    }
  }
  /*if (err > errmax) {
     _GUM_PRINT(file, line, argstr);
     _GUM_PRINT(file, line, inf.messageApproximationScheme());
  }*/
  return err <= errmax;
}

#define GUM_APPROX_TEST_BEGIN_ITERATION \
  bool res = false;                     \
  for (int ii = 0; ii < 10; ii++) {
// one try: leaves the loop with res = true if the approximation is close enough
#define GUM_APPROX_TEST_TRY_(ERRMAX)                                 \
  if (compareInference(__FILE__, __LINE__, bn, lazy, inf, ERRMAX)) { \
    res = true;                                                      \
    break;                                                           \
  }
#define GUM_APPROX_TEST_END_ITERATION(ERRMAX)         \
  GUM_APPROX_TEST_TRY_(ERRMAX)                        \
  std::cout << "![" << __LINE__ << "]" << std::flush; \
  }                                                   \
  if (!res) FAIL("even with 10 tries.");

// The CPTs of a parent (A) and of a child (C) of the hard evidence (B=1) are changed in place after
// a first inference. After invalidateTensors(), the next inference must follow them (the samplers
// copy the CPT of C when they contextualize the BN). Returns the largest difference with
// LazyPropagation on A and C. The evidence is rare after the change (about 10% of the samples of
// MonteCarloSampling are kept): a coarser epsilon in debug mode, where 1e-3 takes hours.
template < typename INFERENCE >
double errorAfterInvalidateTensors() {
#ifdef GUM_DEBUG_MODE
  constexpr double epsilon = 1e-2;
#else
  constexpr double epsilon = 1e-3;
#endif
  auto bn = gum::BayesNet< double >::fastPrototype("A->B->C");
  bn.cpt("A").fillWith({0.2, 0.8});
  bn.cpt("B").fillWith({0.9, 0.1, 0.3, 0.7});
  bn.cpt("C").fillWith({0.6, 0.4, 0.1, 0.9});

  INFERENCE ie(&bn);
  ie.setEpsilon(epsilon);
  ie.setVerbosity(false);
  ie.addEvidence("B", 1);
  ie.makeInference();

  bn.cpt("A").fillWith({0.999, 0.001});
  bn.cpt("C").fillWith({0.6, 0.4, 0.95, 0.05});
  ie.invalidateTensors();
  ie.makeInference();

  gum::LazyPropagation< double > lazy(&bn);
  lazy.addEvidence("B", 1);
  lazy.makeInference();
  double err = 0.0;
  for (const auto name: {"A", "C"})
    err = std::max(err, double((ie.posterior(name) - lazy.posterior(name)).abs().max()));
  return err;
}

namespace gum_tests {
  using ApproximationSTATE = gum::IApproximationSchemeConfiguration::ApproximationSchemeSTATE;

  // Runs an approximation scheme that can stop on a single criterion and checks that it stopped on
  // it. Epsilon, the rate and the time limit are disabled and maxIter is set to safetyMaxIter (a
  // criterion that never fires ends on Limit instead of running forever), then the criterion is
  // enabled with its threshold: epsilon (Epsilon), minimal rate (Rate), number of iterations
  // (Limit) or seconds (TimeLimit). The caller checks the number of iterations when it is known.
  template < typename SCHEME, typename RUN >
  void checkStopsOn(SCHEME&            scheme,
                    ApproximationSTATE criterion,
                    double             threshold,
                    gum::Size          safetyMaxIter,
                    RUN&&              run) {
    scheme.disableEpsilon();
    scheme.disableMinEpsilonRate();
    scheme.disableMaxTime();
    scheme.setMaxIter(safetyMaxIter);
    switch (criterion) {
      case ApproximationSTATE::Epsilon : scheme.setEpsilon(threshold); break;
      case ApproximationSTATE::Rate : scheme.setMinEpsilonRate(threshold); break;
      case ApproximationSTATE::Limit :
        scheme.setMaxIter(static_cast< gum::Size >(threshold));
        break;
      case ApproximationSTATE::TimeLimit : scheme.setMaxTime(threshold); break;
      default : FAIL("not a stopping criterion");
    }
    run();
    CHECK_EQ(scheme.stateApproximationScheme(), criterion);
  }
}   // namespace gum_tests

// same loop, silent and without failure: the caller checks res itself
#define GUM_APPROX_TEST_END_ITERATION_NO_FAIL(ERRMAX) \
  GUM_APPROX_TEST_TRY_(ERRMAX)                        \
  }
#endif   // AGRUM_AGRUMAPPROXIMATIONUTILS_H_H
