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

// Pre-template directives for gum::learning::KTBNLearner and
// gum::learning::KTBNAdaptiveLearner. Must be %include'd BEFORE
// aGrUM_wrap_KTBN.i's %include of KTBNLearner.h/KTBNAdaptiveLearner.h, since
// SWIG only applies a %typemap to declarations parsed after it.

// KTBNLearner::latentVariables() returns by value, KTBNAdaptiveLearner::
// latentVariables() by const reference -- both need their own typemap
// (SWIG typemaps do not implicitly cover a by-value type from a
// reference-to-that-type declaration, or vice versa).
%typemap(out) std::vector<std::pair<std::string,std::string>> {
  $result = PyAgrumHelper::PyTupleFromStrStrVector($1);
  if (!$result) SWIG_fail;
}
%typemap(out) const std::vector<std::pair<std::string,std::string>>& {
  $result = PyAgrumHelper::PyTupleFromStrStrVector(*$1);
  if (!$result) SWIG_fail;
}

// KTBNAdaptiveLearner::scorePerCandidateK() returns by const reference.
%typemap(out) const std::vector<std::pair<gum::Size,double>>& {
  $result = PyAgrumHelper::PyTupleFromSizeDoubleVector(*$1);
  if (!$result) SWIG_fail;
}

// KTBNLearner::state()/KTBNAdaptiveLearner::state() return by value.
%typemap(out) std::vector<std::tuple<std::string,std::string,std::string>> {
  $result = PyAgrumHelper::PyTupleFromStrStrStrVector($1);
  if (!$result) SWIG_fail;
}

// KTBNLearner::nbRows() returns by value.
%typemap(out) std::vector<gum::Size> {
  $result = PyAgrumHelper::PyTupleFromSizeVector($1);
  if (!$result) SWIG_fail;
}

// useScoreMDL is deprecated in C++ (ScoreMDL is ScoreBIC) and never exposed in Python
%ignore gum::learning::KTBNLearner<double>::useScoreMDL;
%ignore gum::learning::KTBNAdaptiveLearner<double>::useScoreMDL;

// Renamed so that the public methods (added in %pythoncode below) keep named arguments and default their
// optional parameters to None: the library then uses the keys of the section "learning" of
// pyagrum.config (see the section learning of the configuration), while an explicit value is used as is.
%rename(_useSmoothingPrior) gum::learning::KTBNLearner::useSmoothingPrior;
%rename(_useLocalSearchWithTabuList) gum::learning::KTBNLearner::useLocalSearchWithTabuList;
%rename(_useSmoothingPrior) gum::learning::KTBNAdaptiveLearner::useSmoothingPrior;
%rename(_useLocalSearchWithTabuList) gum::learning::KTBNAdaptiveLearner::useLocalSearchWithTabuList;

%define KTBN_LEARNER_DEFAULTS(classname, PYCLASSNAME)
%extend classname {
%pythoncode {
def useSmoothingPrior(self, weight: float | None = None) -> "pyagrum.ktbn.PYCLASSNAME":
  """
  Use a Laplace/BDeu-style smoothing prior.

  Parameters
  ----------
  weight : float, optional
    the prior weight, which must not be negative. By default, it is ``pyagrum.config['learning', 'priorWeight']`` (1.0).

  Returns
  -------
  pyagrum.ktbn.PYCLASSNAME
    the learner itself, so that we can chain the calls.

  Raises
  ------
  pyagrum.OutOfBounds
    if ``weight`` is negative.
  """
  if weight is None:
    self._useSmoothingPrior()
  else:
    self._useSmoothingPrior(weight)
  return self

def useLocalSearchWithTabuList(self, tabu_size: int | None = None, nb_decrease: int | None = None) -> "pyagrum.ktbn.PYCLASSNAME":
  """
  Use local search with a tabu list.

  Parameters
  ----------
  tabu_size : int, optional
    the tabu list size. By default, it is ``pyagrum.config['learning', 'tabuListSize']`` (100).
  nb_decrease : int, optional
    the number of non-improving moves tolerated before stopping. By default, it is
    ``pyagrum.config['learning', 'tabuNbDecrease']`` (2).

  Returns
  -------
  pyagrum.ktbn.PYCLASSNAME
    the learner itself, so that we can chain the calls.
  """
  if tabu_size is None:
    if nb_decrease is None:
      self._useLocalSearchWithTabuList()
    else:
      self._useLocalSearchWithTabuList(pyagrum.config.typed["learning", "tabuListSize"], nb_decrease)
  elif nb_decrease is None:
    self._useLocalSearchWithTabuList(tabu_size)
  else:
    self._useLocalSearchWithTabuList(tabu_size, nb_decrease)
  return self
}
}
%enddef

KTBN_LEARNER_DEFAULTS(gum::learning::KTBNLearner<double>, KTBNLearner);
KTBN_LEARNER_DEFAULTS(gum::learning::KTBNAdaptiveLearner<double>, KTBNAdaptiveLearner);

