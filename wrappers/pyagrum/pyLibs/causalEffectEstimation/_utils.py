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

from collections import deque

import pyagrum

EXCEPTION_TEXT = "\n(Call `.fit[estimator_name]()` to select an estimator.)"

RCT_ESTIMATORS_LIST = "\n- CausalBNEstimator\n- DM"

BACKDOOR_ESTIMATORS_LIST = "\n- CausalBNEstimator\n- SLearner\n- TLearner\n- XLearner\n- PStratification\n- IPW"

FRONTDOOR_ESTIMATORS_LIST = "\n- CausalBNEstimator\n- SimplePlugIn\n- GeneralizedPlugIn"

IV_ESTIMATORS_LIST = "\n- CausalBNEstimator\n- Wald\n- WaldIPW\n- NormalizedWaldIPW\n- TSLS"


class MisspecifiedAdjustmentError(ValueError):
  def __init__(self, before=None) -> None:
    self.message = (
      f"Please select a valid adjustment before {before}. \n"
      "The supported adjustments are:"
      "\n- randomized controlled trial\t\t: call `.useRCTAdjustment()`"
      "\n- backdoor\t\t\t\t: call `.useBackdoorAdjustment()`"
      "\n- generalized frontdoor\t\t\t: call `.useFrontdoorAdjustment()`"
      "\n- generalized instrumental variable\t: call `.useIVAdjustment()`"
      "\nWith an unknown adjustment (`.useUnknownAdjustment()`), only `.fitCausalBNEstimator()` can be used."
    )
    super().__init__(self.message)


class MisspecifiedLearnerError(ValueError):
  def __init__(self, learner_name=None) -> None:
    self.message = (
      f"The specified learner string: `{learner_name}` is not "
      "recognized or does not correspond to any supported learner.\n"
      "Consider passing the appropriate scikit-learn estimator object "
      "directly, which should implement the `.fit()`, `.predict()`, "
      "and `.predict_proba()` methods, or use one of the following "
      "supported learner strings:"
      "\n- LinearRegression"
      "\n- Ridge"
      "\n- Lasso"
      "\n- PoissonRegressor"
      "\n- DecisionTreeRegressor"
      "\n- RandomForestRegressor"
      "\n- GradientBoostingRegressor"
      "\n- AdaBoostRegressor"
      "\n- SVR"
      "\n- KNeighborsRegressor"
      "\n- XGBRegressor"
      "\n- XGBClassifier"
    )
    super().__init__(self.message)


class EmptyConditionError(ZeroDivisionError):
  def __init__(self) -> None:
    self.message = (
      "No matching instances found in the data for the "
      "provided conditions.\nPlease ensure the conditions "
      "are correctly specified or consider using a Pandas "
      "DataFrame with these conditions containing intervention "
      "and control instances for estimation purposes."
    )
    super().__init__(self.message)


class InvalidConditionError(ValueError):
  def __init__(self) -> None:
    self.message = "Invalid Conditional.\nPlease use a Pandas DataFrame, string or Nonetype as the conditional."
    super().__init__(self.message)


class RCTError(ValueError):
  def __init__(self, estimator_name=None) -> None:
    self.message = (
      f"The specified estimator: '{estimator_name}' is not supported "
      "by the Randomized Controlled Trial criterion. "
      "\nPlease choose a supported estimator:"
      + RCT_ESTIMATORS_LIST
      + "\nWith at least one covariate, the backdoor estimators may also be used:"
      + BACKDOOR_ESTIMATORS_LIST
      + EXCEPTION_TEXT
    )
    super().__init__(self.message)


class BackdoorError(ValueError):
  def __init__(self, estimator_name=None) -> None:
    self.message = (
      f"The specified estimator: '{estimator_name}' is not supported "
      "by the backdoor criterion. "
      "\nPlease choose a supported estimator:" + BACKDOOR_ESTIMATORS_LIST + EXCEPTION_TEXT
    )
    super().__init__(self.message)


class FrontdoorError(ValueError):
  def __init__(self, estimator_name=None) -> None:
    self.message = (
      f"The specified estimator: '{estimator_name}' is not supported "
      "by the (genralized) frontdoor criterion. "
      "\nPlease choose a supported estimator:" + FRONTDOOR_ESTIMATORS_LIST + EXCEPTION_TEXT
    )
    super().__init__(self.message)


class IVError(ValueError):
  def __init__(self, estimator_name=None) -> None:
    self.message = (
      f"The specified estimator: '{estimator_name}' is not supported "
      "by the (conditional) instrumental variable criterion. "
      "\nPlease choose a supported estimator:" + IV_ESTIMATORS_LIST + EXCEPTION_TEXT
    )
    super().__init__(self.message)


def RCT(causal_model: pyagrum.CausalModel, intervention: str, outcome: str) -> set[str] | None:
  """
  Determine the Randomized Controlled Trial (RCT) adjustment.

  Parameters
  ----------
  causal_model : pyagrum.CausalModel
    The causal model containing the DAG and the observational BN.
  intervention: str
      Intervention (treatment) variable.
  outcome: str
      Outcome variable.

  Returns
  -------
  set[str] or None
      Set with the names of the confounders if ignorability.
      None if ignorability is not satisfied.
  """
  cbn_without_T_Y = pyagrum.DAG(causal_model.causalDAG())

  t = causal_model.idFromName(intervention)
  y = causal_model.idFromName(outcome)

  if cbn_without_T_Y.existsArc(t, y):
    cbn_without_T_Y.eraseArc(t, y)

  if cbn_without_T_Y.dSeparation({t}, {y}):
    return {causal_model.variable(pa).name() for pa in cbn_without_T_Y.parents(y)}
  else:
    return None


def _verifyFrontDoorDSep(cbn: pyagrum.CausalModel, t: int, y: int, M: set[int], W: set[int]) -> bool:
  """
  Verify the generalized frontdoor adjustment d-Sepatation assumptions.

  Parameters
  ----------
  cbn: pyagrum.CausalModel
      The causal Model
  t: int
      The intervention node ID.
  y: int
      The outcome node ID.
  M: set[int]
      The set of mediator node IDs.
  W: set[int]
      The set of confounder node IDs.

  Returns
  -------
  bool
      True if the M is d-Sep. from {t} in the mutilated graph without
      the arcs t->M, and M is d-Sep. from {y} in the mutilated graph
      without the arcs M->{y} and t and y are not neighbors.
  """

  cbn_without_T_M = pyagrum.DAG(cbn.causalDAG())
  cbn_without_M_Y = pyagrum.DAG(cbn.causalDAG())

  for m in M:
    if cbn_without_T_M.existsArc(t, m):
      cbn_without_T_M.eraseArc(t, m)
    if cbn_without_M_Y.existsArc(m, y):
      cbn_without_M_Y.eraseArc(m, y)

  res = (
    cbn_without_T_M.dSeparation({t}, M, W)
    and cbn_without_M_Y.dSeparation({y}, M, W | {t})
    and t not in cbn.parents(y) | cbn.children(y)
  )

  return res


def generalizedFrontDoor(
  causal_model: pyagrum.CausalModel, intervention: str, outcome: str
) -> tuple[set[str], set[str]] | tuple[None, None]:
  """
  Identify the generalised frontdoor adjustment set and covariates.

  Parameters
  ----------
  causal_model: pyagrum.CausalModel
      The causal model containing the DAG and the observational BN.
  intervention: str
      Intervention (treatment) variable.
  outcome: str
      Outcome variable.

  Returns
  -------
  tuple[set[str]] or None
      Set with the names of the mediators,
      set with the names of covariates, or None if not applicable.
  """

  obn = causal_model.observationalBN()

  mediators = pyagrum.DoorCriteria.nodesOnDirectedPaths(
    obn.dag(), obn.idFromName(intervention), obn.idFromName(outcome)
  )
  mediators = {obn.variable(m).name() for m in mediators}

  confounders: set[str] = set()

  for m in mediators:
    backdoor_T_M = causal_model.backDoor(intervention, m)
    backdoor_M_Y = causal_model.backDoor(m, outcome)
    backdoor_T_M = set() if backdoor_T_M is None else backdoor_T_M
    backdoor_M_Y = set() if backdoor_M_Y is None else backdoor_M_Y
    confounders |= backdoor_T_M | backdoor_M_Y

  confounders = {causal_model.nameFromId(x) for x in confounders}
  confounders = confounders - {intervention}

  mutilated_dag = pyagrum.DAG(causal_model.causalDAG())

  # mutilation
  for c in confounders:
    if causal_model.existsArc(c, intervention):
      mutilated_dag.eraseArc(causal_model.idFromName(c), causal_model.idFromName(intervention))
    if causal_model.existsArc(c, outcome):
      mutilated_dag.eraseArc(causal_model.idFromName(c), causal_model.idFromName(outcome))
    for m in mediators:
      if causal_model.existsArc(c, m):
        mutilated_dag.eraseArc(causal_model.idFromName(c), causal_model.idFromName(m))

  frontdoor = pyagrum.DoorCriteria.firstFrontdoor(
    mutilated_dag, causal_model.idFromName(intervention), causal_model.idFromName(outcome)
  )

  valid_fd = _verifyFrontDoorDSep(
    causal_model,
    causal_model.idFromName(intervention),
    causal_model.idFromName(outcome),
    {causal_model.idFromName(m) for m in mediators},
    {causal_model.idFromName(m) for m in confounders},
  )

  if frontdoor is not None:
    frontdoor = {causal_model.nameFromId(m) for m in frontdoor}

  return (None, None) if frontdoor is None or len(mediators) == 0 or not valid_fd else (frontdoor, confounders)


def _findPath(
  G: pyagrum.UndiGraph,
  a: int,
  b: int,
) -> list[int]:
  """
  Find a path in the mixed graph ``G`` from node ``a`` to node ``b``.

  Parameters
  ----------
  G: pyagrum.MixedGraph
      The graph.
  a: int
      The starting node ID.
  b: int
      The ending node ID.

  Returns
  -------
  list[int]
      The path from node ``a`` to ``b``.
  """

  stack: deque[tuple[int, list[int]]] = deque()
  stack.append((a, [a]))
  visited = set()

  while stack:
    (node, path) = stack.pop()

    if node == b:
      return path

    if node not in visited:
      visited.add(node)

      for neighbor in G.neighbours(node):
        if neighbor not in visited:
          stack.append((neighbor, path + [neighbor]))

  return []


def _nearestSeparator(obn: pyagrum.DAG, cbn: pyagrum.DAG, t: int, y: int, z: int) -> set[int] | None:
  """
  Find the nearest separator set in the ``causal_model`` according to ``(y,w)``.

  (see https://www.ijcai.org/Proceedings/15/Papers/457.pdf)

  Parameters
  ----------
  causal_model: pyagrum.CausalModel
      The causal graph.
  t: int
      The intervention node ID.
  y: int
      The outcome node ID.
  z: int
      The instrument node ID.

  Returns
  -------
  set[int]
      The nearest separator set in the mutilated graph of
      ``causal_model`` with respect to ``t``.
  """

  M = obn.nodes()
  W = set()

  moralized_ancestral_graph = cbn.moralizedAncestralGraph({z, y})

  while True:
    # Moralized Graph controlling for W
    for node in moralized_ancestral_graph.nodes():
      if node in W:
        moralized_ancestral_graph.eraseNode(node)

    path = _findPath(moralized_ancestral_graph, y, z)

    if path == list() or set(path[1:-1]) & M == set():
      break

    w = next((node for node in path[1:-1] if node in M), None)
    if w is not None:
      W.add(w)

  if cbn.dSeparation({z}, {y}, W):
    return W
  else:
    return None


def _ancestralInstrument(causal_model: pyagrum.CausalModel, t: int, y: int, z: int) -> set[int] | None:
  """
  Find the ancetral instrument conditioning set ``W`` in the ``causal_model``
  with ``t`` as intervention, ``y`` as outcome and ``z`` as instrument.

  (see https://www.ijcai.org/Proceedings/15/Papers/457.pdf)

  Parameters
  ----------
  causal_model: pyagrum.CausalModel
      The causal graph.
  t: int
      The intervention node ID.
  y: int
      The outcome node ID.
  z: int
      The instrument node ID.

  Returns
  -------
  set[int]
      the ancetral instrument conditioning set ``W``.
  """

  mutilated_obn = pyagrum.DAG(causal_model.observationalBN().dag())
  mutilated_cbn = pyagrum.DAG(causal_model.causalDAG())

  if mutilated_obn.existsArc(t, y):
    mutilated_obn.eraseArc(t, y)
  if mutilated_cbn.existsArc(t, y):
    mutilated_cbn.eraseArc(t, y)

  W = _nearestSeparator(mutilated_obn, mutilated_cbn, t, y, z)
  if W is None or bool(W & mutilated_cbn.descendants(y)) or t in W:
    return None
  elif not mutilated_cbn.dSeparation({z}, {t}, W):
    return W - {t}
  else:
    return None


def instrumentalVariable(
  causal_model: pyagrum.CausalModel, intervention: str, outcome: str
) -> tuple[str, set[str]] | tuple[None, None]:
  """
  Identifies the instrumental variables and covariates, using ancestral
  instruments.

  (see https://www.ijcai.org/Proceedings/15/Papers/457.pdf)
  (see https://ftp.cs.ucla.edu/pub/stat_ser/r303-reprint.pdf)

  Parameters
  ----------
  intervention: str
      Intervention (treatment) variable.
  outcome: str
      Outcome variable.

  Returns
  ------
  tuple[set[str], set[str]] or None
      Set with the names of the instrumental variables,
  """

  obn = causal_model.observationalBN()

  t = intervention
  y = outcome
  if not isinstance(intervention, int):
    t = obn.idFromName(intervention)

  if not isinstance(outcome, int):
    y = obn.idFromName(outcome)

  tensor_instruments = obn.parents(intervention)

  for z in tensor_instruments:
    W = _ancestralInstrument(causal_model, t, y, z)
    if W is not None:
      return (obn.variable(z).name(), {obn.variable(w).name() for w in W})
  return (None, None)
