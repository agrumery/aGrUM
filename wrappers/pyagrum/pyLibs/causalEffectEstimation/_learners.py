############################################################################
#   This file is part of the aGrUM/pyAgrum library.                        #
#                                                                          #
#   Copyright (c) 2005-2026 by                                             #
#       - Pierre-Henri WUILLEMIN(_at_LIP6)                                 #
#       - Christophe GONZALES(_at_AMU)                                     #
#                                                                          #
#   The aGrUM/pyAgrum library is free software; you can redistribute it    #
#   and/or modify it under the terms of either :                           #
#                                                                          #
#    - the GNU Lesser General Public License as published by               #
#      the Free Software Foundation, either version 3 of the License,      #
#      or (at your option) any later version,                              #
#    - the MIT license (MIT),                                              #
#    - or both in dual license, as here.                                   #
#                                                                          #
#   (see https://agrum.gitlab.io/articles/dual-licenses-lgplv3mit.html)    #
#                                                                          #
#   This aGrUM/pyAgrum library is distributed in the hope that it will be  #
#   useful, but WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,          #
#   INCLUDING BUT NOT LIMITED TO THE WARRANTIES MERCHANTABILITY or FITNESS #
#   FOR A PARTICULAR PURPOSE  AND NONINFRINGEMENT. IN NO EVENT SHALL THE   #
#   AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER #
#   LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE,        #
#   ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR  #
#   OTHER DEALINGS IN THE SOFTWARE.                                        #
#                                                                          #
#   See LICENCES for more details.                                         #
#                                                                          #
#   SPDX-FileCopyrightText: Copyright 2005-2026                            #
#       - Pierre-Henri WUILLEMIN(_at_LIP6)                                 #
#       - Christophe GONZALES(_at_AMU)                                     #
#   SPDX-License-Identifier: LGPL-3.0-or-later OR MIT                      #
#                                                                          #
#   Contact  : info_at_agrum_dot_org                                       #
#   homepage : http://agrum.gitlab.io                                      #
#   gitlab   : https://gitlab.com/agrumery/agrum                           #
#                                                                          #
############################################################################

from __future__ import annotations

from typing import Any

import pyagrum

from ._utils import MisspecifiedLearnerError


def _seed() -> int:
  """A seed for the random learners, drawn from the generator of aGrUM (reproducible with pyagrum.initRandom)."""
  return pyagrum.randomValue(2**31 - 1)


def learnerFromString(learner_string: str) -> Any:
  """
  Retrieve a scikit-learn learner based on a string specification.

  Parameters
  ----------
  learner_string: str
      The string specifying a supported scikit-learn model.

  Returns
  -------
  sklearn.base.BaseEstimator
      An instance of a scikit-learn estimator corresponding to the
      specified string. This object will be used as the learner.
  """
  match learner_string:
    case "LinearRegression":
      import sklearn.linear_model

      return sklearn.linear_model.LinearRegression()
    case "LogisticRegression":
      import sklearn.linear_model

      return sklearn.linear_model.LogisticRegression()
    case "Ridge":
      import sklearn.linear_model

      return sklearn.linear_model.Ridge()
    case "Lasso":
      import sklearn.linear_model

      return sklearn.linear_model.Lasso()
    case "PoissonRegressor":
      import sklearn.linear_model

      return sklearn.linear_model.PoissonRegressor()
    case "HuberRegressor":
      import sklearn.linear_model

      return sklearn.linear_model.HuberRegressor()
    case "DecisionTreeRegressor":
      import sklearn.tree

      return sklearn.tree.DecisionTreeRegressor(random_state=_seed())
    case "RandomForestRegressor":
      import sklearn.ensemble

      return sklearn.ensemble.RandomForestRegressor(random_state=_seed())
    case "GradientBoostingRegressor":
      import sklearn.ensemble

      return sklearn.ensemble.GradientBoostingRegressor(random_state=_seed())
    case "AdaBoostRegressor":
      import sklearn.ensemble

      return sklearn.ensemble.AdaBoostRegressor(random_state=_seed())
    case "SVR":
      import sklearn.svm

      return sklearn.svm.SVR()
    case "KNeighborsRegressor":
      import sklearn.neighbors

      return sklearn.neighbors.KNeighborsRegressor()
    case "XGBRegressor":
      import xgboost

      return xgboost.XGBRegressor(n_jobs=1)
    case "XGBClassifier":
      import xgboost

      return xgboost.XGBClassifier(n_jobs=1)
    case _:
      raise MisspecifiedLearnerError(learner_string)
