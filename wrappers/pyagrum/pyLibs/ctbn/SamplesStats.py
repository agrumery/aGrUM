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

import csv
import math

import matplotlib.pyplot as plt

import pyagrum
from pyagrum.ctbn.CIM import CIM, _keepAlive
from pyagrum.ctbn.CTBN import CTBN

"""
Contains Trajectory Class and functions to compute stats from samples and tools for trajectory plotting.
Also contains Stats Class to store stats that are used for independence tests.
"""


def readTrajectoryCSV(filename: str) -> dict[int, list[tuple[float, str, str]]]:
  """
  Reads trajectories from a csv file.
  Storing format : {IdSample, time, var, state}

  Parameters
  ----------
  filename : str
      Path to the file.

  Returns
  -------
  dict[int, list[tuple[float, str, str]]]
      The trajectories, a trajectory for every index.
  """
  data: dict[int, list[tuple[float, str, str]]] = {}
  with open(filename, newline="") as csvfile:
    reader = csv.DictReader(csvfile)
    for row in reader:
      IdSample, time, var, state = (row["IdSample"], row["time"], row["var"], row["state"])
      IdSample = int(IdSample)
      if IdSample not in data:
        data[IdSample] = list()
      data[IdSample].append((float(time), var, state))
  return data


def plotTrajectory(
  v: pyagrum.DiscreteVariable,
  traj: list[tuple[float, str, str]],
  timeHorizon: float | None = None,
  plotname: str | None = None,
):
  """
  Plot a variable's trajectory using matplotlib.pyplot.

  Parameters
  ----------
  v : pyagrum.DiscreteVariable
      Variable to follow.
  traj : list[tuple[float, str, str]]
      Trajectory to plot.
  timeHorizon : float
      Maximum time length to show.
  plotname : str
      Name of the plot.
  """
  if plotname is None:
    name = f"trajectory of {v.name()}"
  else:
    name = plotname

  if timeHorizon is None:
    Tlim = traj[-1][0]
  else:
    Tlim = timeHorizon

  XAxis = []
  YAxis = []

  prevtimepoint = 0
  for timepoint, var, state in traj:
    if timepoint == 0:
      continue
    if timepoint > Tlim:
      break
    if var == v.name():
      XAxis.append(prevtimepoint)
      XAxis.append(timepoint)
      YAxis.append(state)
      YAxis.append(state)
      prevtimepoint = timepoint

  plt.plot(XAxis, YAxis)
  plt.yticks(range(v.domainSize()), v.labels())
  plt.title(name)
  plt.xlabel("time")
  plt.ylabel("state")
  plt.show()


def plotFollowVar(
  v: pyagrum.DiscreteVariable,
  trajectories: dict[int, list[tuple[float, str, str]]],
  timeHorizon: float | None = None,
  N: int | None = None,
  plotname: str | None = None,
):
  """
  Plot the evolution (the proportions of the states the variable transition into) of a variable over time.

  Parameters
  ----------
  v : pyagrum.DiscreteVariable
      The variable to follow.
  trajectories : dict[int, list[tuple[float, str, str]]]
      Contains trajectories. The result is a mean over all the trajectories.
  timeHorizon : float
      Maximum time length to plot. If None, then the entire time length of the trajectories is used.
  N : int
      Number of division of interval [0, timeHorizon].
  plotname : str
      Name of the plot. If None, the picked name is "Proportions for each state of {v.name()}".

  """
  if plotname is None:
    name = f"Proportions for each state of {v.name()}"
  else:
    name = plotname

  if timeHorizon is None:
    # timeHorizon is always found at the end of a trajectory.
    T = trajectories[0][-1][0]
  else:
    T = timeHorizon

  if N is None:
    h = 1.0
  else:
    h = timeHorizon / N

  n = len(trajectories.keys())
  domain = sorted(v.labels())
  division = [h * i for i in range(math.ceil(T // h) + 1)]
  count = {label: {h * i: 0.0 for i in range(math.ceil(T // h) + 1)} for label in domain}
  total = {h * i: 0 for i in range(math.ceil(T // h) + 1)}

  # Counting transitions
  for i in range(n):
    traj = trajectories[i]
    for time, var, state in traj:
      if var == v.name() and time > 0:
        step = math.ceil(time / h) * h
        # if a transition appears at time t, then we count it for all the next step(>t) until the end
        for d in division:
          if d >= step:
            count[state][d] += 1
            total[d] += 1

  # Compute average of all sums
  for label in domain:
    for step in division:
      if total[step] != 0:
        count[label][step] /= total[step]

  YAxisList = [[count[lab][step] for step in division] for lab in domain]

  _, ax = plt.subplots()
  plt.xlim(left=0, right=T)
  plt.ylim(top=1, bottom=0)

  plt.xlabel("time")
  plt.ylabel("state proportion")
  ax.stackplot(division, YAxisList)
  plt.title(name)
  plt.legend(domain)
  plt.show()


def CTBNFromData(data: dict[int, list[tuple[float, str, str]]]) -> CTBN:
  """
  Constructs a CTBN and add the corresponding variables found in the trajectories.

  Warnings
  --------
  If data is too short, some variables or state labels might be missed.

  Parameters
  ----------
  data : dict[int, list[tuple[float, str, str]]]
      The trajectories used to look for variables.

  Returns
  -------
  CTBN
      The resulting CTBN.
  """
  names: set[str] = set()
  labels: dict[str, set[str]] = dict()

  for i in range(len(data.keys())):
    for t, var, state in data[i]:
      names.add(var)
      if var not in labels:
        labels[var] = set()
      labels[var].add(state)

  ctbn = CTBN()

  for name in names:
    var = pyagrum.LabelizedVariable(name, "", sorted(list(labels[name])))
    ctbn.add(var)

  return ctbn


def computeCIMFromStats(X: str, M: pyagrum.Tensor, T: pyagrum.Tensor) -> pyagrum.Tensor:
  """
  Computes a CIM (Conditional Intensity Matrix) using stats from a trajectory. Variables in the tensor
  are not copied but directly used in the result to avoid memory issues.

  Parameters
  ----------
  X : str
      Name of the variable to compute CIM for.
  M : pyagrum.Tensor
      Tensor containing the number of transitions for each pair of ``X``'s states.
  T : pyagrum.Tensor
      Tensor containing the time spent to transition from every state of ``X``.

  Returns
  -------
  pyagrum.Tensor
      The resulting tensor, ``X``'s CIM.
  """

  res: pyagrum.Tensor = pyagrum.Tensor(M)
  res.fillWith(0)

  i = pyagrum.Instantiation(res)
  iTime = pyagrum.Instantiation(T)

  i.setFirst()
  iTime.setFirst()

  posI = i.pos(res.variable(CIM.varI(X)))
  posJ = i.pos(res.variable(CIM.varJ(X)))

  while not i.end():
    iTime.setVals(i)
    t = T.get(iTime)

    if t != 0:  # maximum likelihood estimates, not rounded
      if i.val(posI) == i.val(posJ):
        # the diagonal is minus the sum of the other rates of the row
        iSum = pyagrum.Instantiation(i)
        sumCIM = 0.0
        iSum.setFirstVar(i.variable(posJ))
        while not iSum.end():
          if iSum.val(posJ) != i.val(posI):
            sumCIM += M.get(iSum) / t
          iSum.incVar(i.variable(posJ))
        res.set(i, -sumCIM)
      else:
        res.set(i, M.get(i) / t)
    i.inc()

  return _keepAlive(res, M, T)


class Trajectory:
  """
  Tools to extract useful informations from a trajectory. It is used for parameters/graph learning.
  It can be created from a trajectory (a dict of trajectories) or from a file that contains one.

  Parameters
  ----------
  source : str|dict[int, list[tuple[float, str, str]]]
      The path to a csv file containing the samples or the dict of trajectories itself.
      A row ``(t, var, state)`` means that ``var`` leaves ``state`` at time ``t``. The first rows give the state of every
      variable at time 0, the last rows give the state of every variable at the end of the trajectory.
  ctbn : CTBN
      To link the variables's name in the trajectory to their pyAgrum variable. If not given, a new CTBN is created
      with the variables and labels found in the trajectory. (warning : if the trajectory is short, all of the variables
      may not be found correctly).

  Attributes
  ----------
  data : dict[int, list[tuple[float, str, str]]]
      The samples.
  ctbn : CTBN
      The CTBN used to link the names in the trajectory to pyAgrum variables.
  timeHorizon : float
      The time length of the first trajectory (each trajectory is read up to its own end).
  """

  def __init__(self, source, ctbn: CTBN | None = None):
    if isinstance(source, str):
      self.data = readTrajectoryCSV(source)
    else:
      self.data = source

    if ctbn is None:
      self.ctbn = CTBNFromData(self.data)
    else:
      self.ctbn = ctbn
    # to assert
    self.timeHorizon = self.data[0][-1][0]

  def _checkTrajectories(self, names: list[str]):
    """
    Checks that the states of the variables are known from the beginning to the end of every trajectory, and that the
    first transition of a variable leaves its initial state.

    Parameters
    ----------
    names : list[str]
        The names of the variables to check.

    Raises
    ------
    pyagrum.InvalidArgument
        If the initial state of a variable is missing, or its state after its last transition, or if its first
        transition does not leave its initial state.
    """
    for i in range(len(self.data)):
      traj = self.data[i]
      horizon = traj[-1][0]
      initial: dict[str, str] = {}
      left: dict[str, tuple[float, str]] = {}  # the first row of each variable after time 0
      last: dict[str, float] = {}
      for time, var, state in traj:
        if time == 0:
          initial[var] = state
        else:
          left.setdefault(var, (time, state))
        last[var] = time
      for name in names:
        if name not in initial:
          raise pyagrum.InvalidArgument(
            f"trajectory {i}: the state of '{name}' at time 0 is missing (the first rows must give the state of every "
            "variable at time 0)"
          )
        if name in left and left[name][1] != initial[name]:
          raise pyagrum.InvalidArgument(
            f"trajectory {i}: '{name}' is in state '{initial[name]}' at time 0 but leaves '{left[name][1]}' at time "
            f"{left[name][0]} (a row (t, var, state) means that var leaves state at time t: state is not the new state)"
          )
        if 0 < last[name] < horizon:
          raise pyagrum.InvalidArgument(
            f"trajectory {i}: the state of '{name}' after its transition at time {last[name]} is missing (a row "
            "(t, var, state) means that var leaves state at time t: the last rows must give the state of every variable "
            f"at the end of the trajectory, here {horizon})"
          )

  def setStatValues(self, X: str, inst_u: dict[str, str], Txu: pyagrum.Tensor, Mxu: pyagrum.Tensor):
    """
    Fills the tensors given.

    Parameters
    ----------
    X : str
        Name of the variable.
    inst_u : dict[str, str]
        Instance of conditioning variables.
    Txu : pyagrum.Tensor
        Tensor to fill. Contains the time spent in each state.
    Mxu : pyagrum.Tensor
        Tensor to fill. Contains the number of transitions from any pair of states.
    """

    def checkAllValues(curr, goal):
      for e in curr.keys():
        if curr[e] != goal[e]:
          return False
      return True

    def findNextValue(X, traj, start):
      for i in range(start + 1, len(traj)):
        if traj[i][1] == X:
          return traj[i][2]

    X_i = CIM.varI(X)
    X_j = CIM.varJ(X)
    data = self.data
    for i in range(len(data)):
      traj = data[i]
      horizon = traj[-1][0]  # the last rows give the states at the end of this trajectory
      prev_duration = 0.0
      duration = 0.0

      # store current values at duration
      u_values: dict[str, str | None] = dict()
      X_value = None

      # init (find initial values)
      for l in range(len(traj)):
        time, var, state = traj[l]
        if time != 0:
          break
        if var == X:
          X_value = state
        elif var in inst_u:
          u_values[var] = state

      # loop over the transitions
      for l in range(len(traj)):
        time, var, state = traj[l]
        if time == 0:
          continue

        prev_duration = duration
        duration = time

        ########## begin check
        if checkAllValues(u_values, inst_u):
          # update T
          inst1 = u_values.copy()
          inst1[X_i] = X_value
          Txu[inst1] += duration - prev_duration

          # update M
          if time < horizon and var == X:
            nextv = findNextValue(X, traj, l)
            if nextv != X_value:
              inst2 = u_values.copy()
              inst2[X_i] = X_value
              inst2[X_j] = nextv
              Mxu[inst2] += 1
        ########## end check

        if time < horizon and var == X:
          X_value = findNextValue(X, traj, l)
        elif time < horizon and var in inst_u:
          u_values[var] = findNextValue(var, traj, l)

  def computeStats(self, X: str, U: list[str]) -> tuple[pyagrum.Tensor, pyagrum.Tensor]:
    """
    Computes time spent and number of transitions values of ``X`` and returns them as `pyagrum.Tensor`.

    Parameters
    ----------
    X : str
        Name of the variable.
    U : list[str]
        List of conditioning variable's name.

    Returns
    -------
    tuple[pyagrum.Tensor, pyagrum.Tensor]
        The resulting tensors.

    Raises
    ------
    pyagrum.InvalidArgument
        If the initial or the final state of one of these variables is missing in a trajectory, or if its first
        transition does not leave its initial state.
    """
    self._checkTrajectories([X, *U])
    par = [self.ctbn.variable(nv) for nv in U]
    n = len(self.data)

    Txu = pyagrum.Tensor()
    Mxu = pyagrum.Tensor()
    current = pyagrum.Instantiation()

    X_from = self.ctbn.CIM(X).findVar(CIM.varI(X))
    X_to = self.ctbn.CIM(X).findVar(CIM.varJ(X))
    assert X_from is not None and X_to is not None

    Txu.add(X_from)
    Mxu.add(X_from)
    Mxu.add(X_to)
    for v in par:
      current.add(v)
      Txu.add(v)
      Mxu.add(v)

    Txu.fillWith(0)
    Mxu.fillWith(0)

    # looping over all possible instances
    current.setFirst()
    while not current.end():
      inst_par = {vname: current.todict(withLabels=True)[vname] for vname in U}
      self.setStatValues(X, inst_par, Txu, Mxu)
      current.inc()

    Mxu = Mxu.putFirst(X_to.name())
    return (_keepAlive(Txu / n, self.ctbn), _keepAlive(Mxu / n, self.ctbn))

  def computeAllCIMs(self):
    """
    Computes the CIMs of the variables in ``self.ctbn``. Conditioning is given by the graph of ``self.ctbn``.
    """
    for var in self.ctbn.variables():
      T, M = self.computeStats(var.name(), self.ctbn.parentNames(var.name()))
      self.ctbn.CIM(var.name())._pot = pyagrum.Tensor(
        computeCIMFromStats(var.name(), M.putFirst(CIM.varJ(var.name())), T)
      )

  def setStatsForTests(
    self, X: str, Y: str, inst_u: dict[str, str], Txu: pyagrum.Tensor, Txyu: pyagrum.Tensor, Mxyu: pyagrum.Tensor
  ):
    """
    Fills the tensors given. They are used for independence testing.

    Parameters
    ----------
    X : str
        Name of the variable.
    Y : str
        Name of a conditioning variable.
    inst_u : dict[str, str]
        Instance of conditioning variables.
    Txu : pyagrum.Tensor
        Tensor to fill. Contains the time spent in each state. Conditioned by variables in ``inst_u``.
    Txyu : pyagrum.Tensor
        Tensor to fill. Contains the time spent in each state. Conditioned by ``Y`` and variables in ``inst_u``.
    Mxyu : pyagrum.Tensor
        Tensor to fill. Contains the number of transitions from any pair of states. Conditioned by ``Y`` and variables in ``inst_u``.
    """

    def checkAllValues(curr, goal):
      for e in curr.keys():
        if curr[e] != goal[e]:
          return False
      return True

    def findNextValue(X, traj, start):
      for i in range(start + 1, len(traj)):
        if traj[i][1] == X:
          return traj[i][2]

    X_i = CIM.varI(X)
    X_j = CIM.varJ(X)
    data = self.data
    for i in range(len(data)):
      traj = data[i]
      horizon = traj[-1][0]  # the last rows give the states at the end of this trajectory
      prev_duration = 0.0
      duration = 0.0

      # store current values at duration
      u_values: dict[str, str | None] = dict()
      X_value = None
      Y_value = None

      # init (find initial values)
      for l in range(len(traj)):
        time, var, state = traj[l]
        if time != 0:
          break
        if var == X:
          X_value = state
        elif var == Y:
          Y_value = state
        elif var in inst_u:
          u_values[var] = state

      # loop over the transitions
      for l in range(len(traj)):
        time, var, state = traj[l]
        if time == 0:
          continue

        prev_duration = duration
        duration = time

        ########## begin check
        if checkAllValues(u_values, inst_u):
          # update T
          inst1 = u_values.copy()
          inst1[X_i] = X_value
          Txu[inst1] += duration - prev_duration

          inst2 = inst1.copy()
          inst2[Y] = Y_value
          Txyu[inst2] += duration - prev_duration

          # update M
          if time < horizon and var == X:
            nextv = findNextValue(X, traj, l)
            if nextv != X_value:
              inst3 = u_values.copy()
              inst3[X_i] = X_value
              inst3[X_j] = nextv
              inst3[Y] = Y_value
              Mxyu[inst3] += 1
        ########## end check

        if time < horizon and var == X:
          X_value = findNextValue(X, traj, l)
        elif time < horizon and var == Y:
          Y_value = findNextValue(Y, traj, l)
        elif time < horizon and var in inst_u:
          u_values[var] = findNextValue(var, traj, l)

  def computeStatsForTests(self, X: str, Y: str, U: list[str]) -> tuple[pyagrum.Tensor, pyagrum.Tensor, pyagrum.Tensor]:
    """
    Computes time spent and number of transitions values of ``X`` when conditioned by ``Y`` and ``U`` and
    returns them as `pyagrum.Tensor`. Used for independence testing: times and counts are totals over all the
    trajectories, since the counts are the degrees of freedom of the tests.

    Parameters
    ----------
    X : str
        Name of the variable.
    Y : str
        Name of a conditioning variable not in ``U``.
    U : list[str]
        List of conditioning variable's name.

    Returns
    -------
    tuple[pyagrum.Tensor, pyagrum.Tensor, pyagrum.Tensor]
        The resulting tensors.

    Raises
    ------
    pyagrum.InvalidArgument
        If the initial or the final state of one of these variables is missing in a trajectory, or if its first
        transition does not leave its initial state.
    """
    self._checkTrajectories([X, Y, *U])
    par = [self.ctbn.variable(nv) for nv in U]

    Txu = pyagrum.Tensor()
    Txyu = pyagrum.Tensor()
    Mxyu = pyagrum.Tensor()
    current = pyagrum.Instantiation()

    X_from = self.ctbn.CIM(X).findVar(CIM.varI(X))
    X_to = self.ctbn.CIM(X).findVar(CIM.varJ(X))
    assert X_from is not None and X_to is not None
    varY = self.ctbn.variable(Y)

    Txu.add(X_from)
    Txyu.add(X_from)
    Txyu.add(varY)
    Mxyu.add(varY)
    Mxyu.add(X_from)
    Mxyu.add(X_to)

    for v in par:
      current.add(v)
      Txu.add(v)
      Txyu.add(v)
      Mxyu.add(v)

    Txu.fillWith(0)
    Txyu.fillWith(0)
    Mxyu.fillWith(0)

    # looping over all possible instances
    current.setFirst()
    while not current.end():
      inst_par = {vname: current.todict(withLabels=True)[vname] for vname in U}
      self.setStatsForTests(X, Y, inst_par, Txu, Txyu, Mxyu)
      current.inc()

    Txu.putFirst(X_from.name())
    Txyu.putFirst(X_from.name())
    Mxyu = Mxyu.putFirst(X_to.name())
    return (_keepAlive(Txu, self.ctbn), _keepAlive(Txyu, self.ctbn), _keepAlive(Mxyu, self.ctbn))


class Stats:
  """
  Stores all tensors used for learning.

  Parameters
  ----------
  trajectory : Trajectory
      Samples used to find stats.
  X : str
      Name of the variable to study.
  Y : str
      Name of the variable used for conditioning variable ``X``.
  par : list[str]
      List of conditioning variables of ``X``.

  Attributes
  ----------
  Mxy : pyagrum.Tensor
      Tensor containing the number of transitions the variable ``X`` does from any
      of its states for any instance of its parents and variable``Y``.
  Mx : pyagrum.Tensor
      Tensor containing the number of transitions the variable ``X`` does from any
      of its states for any instance of its parents.
  Tx : pyagrum.Tensor
      Tensor containing the time spent by ``X`` to transition from a state to another for any instance of its parents.
  Txy : pyagrum.Tensor
      Tensor containing the time spent by ``X`` to transition from a state to another for any instance of its parents and of ``Y``.
  Qx : pyagrum.Tensor
      Conditional Intensity Matrix(CIM) of ``X``.
  QxY : pyagrum.Tensor
      Conditional Intensity Matrix(CIM) of ``X`` that includes the conditioning variable ``Y``.
  """

  def __init__(self, trajectory: Trajectory, X: str, Y: str, par: list[str]):
    self.Tx, self.Txy, self.Mxy = trajectory.computeStatsForTests(X, Y, par)
    self.Mx = _keepAlive(pyagrum.Tensor(self.Mxy).sumOut([Y]), self.Mxy)
    self.Qx = computeCIMFromStats(X, self.Mx, self.Tx)
    self.Qxy = computeCIMFromStats(X, self.Mxy, self.Txy)
