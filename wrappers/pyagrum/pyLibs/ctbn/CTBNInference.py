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
import os
from concurrent.futures import ProcessPoolExecutor
from itertools import repeat

import numpy as np
from numpy.random import Generator, default_rng
from scipy.linalg import expm

import pyagrum
from pyagrum.ctbn.CIM import CIM
from pyagrum.ctbn.CTBN import CTBN

"""
This file contains inference tools for CTBNs
"""


def _newTensor(var: pyagrum.DiscreteVariable) -> pyagrum.Tensor:
  # Tensor.add() returns None in SWIG annotation but returns self at runtime
  t = pyagrum.Tensor()
  t.add(var)
  return t


def _drawSeed() -> int:
  # the seeds of the trajectories come from the generator of pyAgrum (see initRandom)
  return pyagrum.randomValue(2**31 - 1)


def _checkNbTrajectories(nbTrajectories: int) -> None:
  if nbTrajectories < 1:
    raise pyagrum.InvalidArgument(f"the number of trajectories must be positive (got {nbTrajectories})")


def _sampleTrajectory(model: CTBN, timeHorizon: float, burnIn: int, seed: int) -> tuple[int, dict[str, np.ndarray]]:
  # run in a child process by ForwardSamplingInference.makeParallelInference: the posteriors are
  # given back as arrays (the tensors filled in the child are not shared with the parent)
  ie = ForwardSamplingInference(model)
  posteriors = {nod: _newTensor(model.variable(nod)) for nod in model.names()}
  nbEvents = ie.makeSample(posteriors, timeHorizon, burnIn, default_rng(seed))
  return nbEvents, {nod: posteriors[nod].toarray() for nod in model.names()}


class CTBNInference:
  """
  Class CtbnInference includes tools for inference calculation : exact inference through amalgamation
  and (forward) sampling inference.

  Parameters
  ----------
  model : CTBN
      The CTBN used for inference.
  """

  def __init__(self, model: CTBN):
    self._model = model

  def makeInference(self):
    raise NotImplementedError("Not yet implemented.")

  def posterior(self, name: str) -> pyagrum.Tensor:
    raise NotImplementedError("Not yet implemented.")


class SimpleInference(CTBNInference):
  """
  Exact inference using amalgamation to compute the Intensity Matrix corresponding to the CTBN
  (not efficient for models with great number of variables)

  Parameters
  ----------
  ctbn : CTBN
      The CTBN used for simple inference.
  """

  def __init__(self, ctbn: CTBN):
    super().__init__(ctbn)
    self._joint = None

  def setEvidence(self, evs=None):
    raise NotImplementedError("Not yet implemented.")

  def makeInference(self, t: float = 5000):
    """
    Compute exact inference at time ``t``. Distribution for initial state is uniform.

    Parameters
    ----------
    t : float
        Time to make inference calculation at.
    """
    q = CIM()
    # amalgamation
    for nod in self._model.nodes():
      q = q.amalgamate(self._model.CIM(nod))

    q.fromMatrix(expm(t * q.toMatrix()))
    # initial state distribution
    t0 = pyagrum.Tensor()
    for n in q.varNames:
      if n[-1] == "i":
        t0.add(q._pot.variable(n))
    t0.fillWith(1).normalize()

    self._joint = (t0 * q._pot).sumOut(list(t0.names))

  def posterior(self, v: str | int) -> pyagrum.Tensor:
    """
    Parameters
    ----------
    v : int | str
        Name or id of the variable.

    Returns
    -------
    pyagrum.Tensor
        The computed distribution of variable ``v`` using exact inference.
    """
    vj = CIM.varJ(self._model.variable(v).name())
    assert self._joint is not None
    t = _newTensor(self._model.variable(v))
    t.fillWith(self._joint.sumIn(vj), [vj])
    return t


class ForwardSamplingInference(CTBNInference):
  """
  Inference using forward sampling (slow convergence).

  Notes
  -----
  Sometimes samples are called trajectories. One sample is one trajectory.
  When making inference, the last sample is stored in the class as a trajectory.
  idtraj indicates the number of samplings done.

  Parameters
  ----------
  ctbn : CTBN
      The CTBN used for sampling.

  Attributes
  ----------
  idtraj : int
      Id of the sample.
  trajectory : list[tuple[float, str, str]]
      Contains the trajectory from the last sampling.

  Examples
  --------
  How to read a trajectory?
  A tuple ``(t, var, s)`` means that at time ``t`` the variable ``var`` transition from state ``s`` to another one.

  When storing many trajectories from different samples, a trajectory is identified by an id.
  """

  def __init__(self, ctbn: CTBN):
    self.trajectory = list()
    self.idtraj = 0
    super().__init__(ctbn)
    self._posteriors: dict[str, pyagrum.Tensor] = {
      nod: _newTensor(self._model.variable(nod)) for nod in self._model.names()
    }

  def makeSample(
    self,
    posteriors: dict[str, pyagrum.Tensor],
    timeHorizon: float = 5000,
    burnIn: int = 100,
    rng: Generator | None = None,
  ) -> int:
    """
    Fills posteriors using forward sampling.

    Parameters
    ----------
    posteriors : dict[str, pyagrum.Tensor]
        A dict containing a posterior for each variable of the CTBN.
    timeHorizon : float
        Duration of the sampling.
    burnIn : int
        Number of runs before starting the sampling (to ensure ergodicity).
    rng : numpy.random.Generator | None
        The generator used for the draws. By default, a generator seeded by the generator of pyAgrum
        (the sampling is then reproducible after `pyagrum.initRandom`).

    Returns
    -------
    int
        Number of runs.
    """

    def init(current):
      """
      Initializes posteriors and draw the initial values of each variable using uniform distribution (the time is
      counted after the burn-in only).

      Parameters
      ----------
      current : pyagrum.Instantiation
          An instance of the variables of the CTBN.
      """
      for nam in self._model.names():
        posteriors[nam].fillWith(0)

      # initial uniform distribution for each variable
      for nod in self._model.nodes():
        v = self._model.variable(nod)
        newval = int(rand.choice(v.domainSize()))
        current.chgVal(v.name(), newval)

    def getNextEvent(current: pyagrum.Instantiation, indice: pyagrum.Instantiation) -> tuple[int | None, float | None]:
      """
      Chooses the next variable to change value. The variable is chosen by drawing values of all of the variables transition
      time (i.e how much time does a variable stay in the same state). Those durations follow an exponential distribution.
      The variable with the shortest transition time is chosen.

      Parameters
      ----------
      current : pyagrum.Instantiation
          An instance of the variables in the CTBN.
      indice : pyagrum.Instantiation
          An instance of the variables in the CTBN plus their from_state/to_state corresponding variables.

      Returns
      -------
      tuple[int, float]
          The nodeId and transition time of the variable with the lowest transition time.
      """
      indice.setVals(current)
      # compute next variable event
      dt = None
      argmin = None
      for nod in self._model.nodes():
        v = self._model.variable(nod)
        indice.chgVal(CIM.varI(v.name()), indice.val(v))
        indice.chgVal(CIM.varJ(v.name()), indice.val(v))  # just the diagonal

        v_lambda = -self._model.CIM(nod)[indice]
        if v_lambda != 0:
          d = rand.exponential(1 / v_lambda)
          if dt is None or dt > d:
            dt = d
            argmin = nod

      return (argmin, dt)

    def sampleNextState(current: pyagrum.Instantiation, indice: pyagrum.Instantiation, nextEvt: str | int) -> str:
      """
      Draw the next state of the variable nextEvt, x' with probability q_xx' / q_x.
      ``current`` will contain the new value of ``nextEvt``.

      Parameters
      ----------
      current : pyagrum.Instantiation
          An instantiation of the variables in the ctbn to contain the new value of nextEvt.
      indice : pyagrum.Instantiation
          An instance of the variables in the ctbn plus their from_state/to_state corresponding variables.
      nextEvt : int | str
          Name of id of the next variable to change state.

      Returns
      -------
      str
          Name of the variable.
      """
      v = self._model.variable(nextEvt)
      indice.chgVal(CIM.varI(v.name()), indice.val(v))
      indice.chgVal(CIM.varJ(v.name()), indice.val(v))  # just the diagonal

      somme = -self._model.CIM(nextEvt)[indice]
      choices = []
      probas = []
      for j in range(v.domainSize()):
        if j != indice.val(v):  # not the diagonal
          choices.append(j)
          indice.chgVal(CIM.varJ(v.name()), j)
          probas.append(self._model.CIM(nextEvt)[indice] / somme)

      newval = int(rand.choice(choices, p=probas))
      current.chgVal(v.name(), newval)
      return v.name()

    # start
    current = self._model.completeInstantiation()
    rand = pyagrum.randomNumpyGenerator() if rng is None else rng
    nb_events = 0
    indice = self._model.fullInstantiation()
    init(current)  # initialize the starting value of each variable

    # BURNIN
    while nb_events < burnIn:
      # find next variable which will change its value
      nextEvt, dt = getNextEvent(current, indice)
      if nextEvt is None:  # absorbing state: no variable will ever change
        break
      # find the value of the variable which will change its value and let this variable update his value
      sampleNextState(current, indice, nextEvt)
      nb_events += 1  # an event means a variable changes its value

    # SAMPLING
    duration = 0.0
    for name in self._model.names():
      current_state = self._model.variable(name).label(current.val(self._model.variable(name)))
      self.trajectory.append((0, name, current_state))
    while True:
      nextEvt, dt = getNextEvent(current, indice)

      # if none of variables changes before the timeHorizon (or just doesn't change at all)
      if nextEvt is None or dt is None or duration + dt > timeHorizon:
        # update everyone for last event
        for name in self._model.names():
          posteriors[name][current] += timeHorizon - duration
          current_state = self._model.variable(name).label(current.val(self._model.variable(name)))
          self.trajectory.append((timeHorizon, name, current_state))
        break  # arriving at the timeHorizon, we quit the loop

      # update posteriors
      assert dt is not None and nextEvt is not None
      for name in self._model.names():
        posteriors[name][current] += dt
      duration += dt

      # add event to trajectory
      current_state = self._model.variable(nextEvt).label(current.val(self._model.variable(nextEvt)))
      self.trajectory.append((duration, self._model.name(nextEvt), current_state))

      sampleNextState(current, indice, nextEvt)
      nb_events += 1

    return nb_events

  def makeInference(self, timeHorizon: float = 5000, burnIn: int = 100) -> int:
    """
    Start a new sample and normalize resulting posteriors to get an aproximation of the inference.

    Parameters
    ----------
    timeHorizon : float
        Duration of the sampling.
    burnIn : int
        Number of runs before starting the sampling (to ensure ergodicity).

    Returns
    -------
    int
        Number of runs.
    """
    self.idtraj += 1
    self.trajectory = list()
    res = self.makeSample(self._posteriors, timeHorizon, burnIn)
    for nam in self._model.names():
      self._posteriors[nam].normalize()
    return res

  def makeParallelInference(self, nbTrajectories: int = 5, timeHorizon: float = 5000, burnIn: int = 100) -> list[int]:
    """
    Start ``nbTrajectories`` samplings in parallel processes and approximate the inference over all the samples.

    The result is the same as the one of ``averageInference`` with the same state of the random generator
    (see `pyagrum.initRandom`). Starting the processes has a cost: this method pays off for long samplings
    only. The trajectories are not kept (``trajectory`` is left unchanged).

    Parameters
    ----------
    nbTrajectories : int
        Number of samplings in parallel.
    timeHorizon : float
        Duration of each sampling.
    burnIn : int
        Number of runs before starting each sampling (to ensure ergodicity).

    Returns
    -------
    list[int]
        The number of runs of each sampling.

    Raises
    ------
    pyagrum.InvalidArgument
        If ``nbTrajectories`` is not positive.
    """
    _checkNbTrajectories(nbTrajectories)
    seeds = [_drawSeed() for _ in range(nbTrajectories)]
    with ProcessPoolExecutor(max_workers=min(nbTrajectories, os.cpu_count() or 1)) as executor:
      results = list(executor.map(_sampleTrajectory, repeat(self._model), repeat(timeHorizon), repeat(burnIn), seeds))

    for nam in self._model.names():
      self._posteriors[nam].fillWith(sum(posteriors[nam] for _, posteriors in results).tolist())
      self._posteriors[nam].normalize()
    return [nbEvents for nbEvents, _ in results]

  def averageInference(self, nbTrajectories: int = 5, timeHorizon: float = 5000, burnIn: int = 100):
    """
    Start ``nbTrajectories`` sampling and approximate the inference over all samples.

    Parameters
    ----------
    nbTrajectories: int
        Number of sampling in parallel.
    timeHorizon : float
        Duration of the sampling.
    burnIn : int
        Number of runs before starting the sampling (to ensure ergodicity).

    Raises
    ------
    pyagrum.InvalidArgument
        If ``nbTrajectories`` is not positive.
    """
    _checkNbTrajectories(nbTrajectories)
    posteriorsList = [
      {nod: _newTensor(self._model.variable(nod)) for nod in self._model.names()} for _ in range(nbTrajectories)
    ]

    for i, seed in enumerate([_drawSeed() for _ in range(nbTrajectories)]):
      self.makeSample(posteriorsList[i], timeHorizon, burnIn, default_rng(seed))

    for nam in self._model.names():
      self._posteriors[nam].fillWith(0)
      for i in range(nbTrajectories):
        self._posteriors[nam] += posteriorsList[i][nam]
      self._posteriors[nam].normalize()

  def posterior(self, name: str) -> pyagrum.Tensor:
    """
    Parameters
    ----------
    name : str
        Name of the variable.

    Returns
    -------
    pyagrum.Tensor
        The aproximate inference of a given variable.
    """
    p = pyagrum.Tensor(self._posteriors[name])
    p._model = self._model
    return p

  def writeTrajectoryCSV(self, filename: str, n: int = 1, timeHorizon=10, burnIn=100):
    """
    Makes ``n`` samples using Forward Sampling and saves trajectories into a csv file.
    Storing format : {IdSample, time, Var, state}

    Parameters
    ----------
    filename : str
        Name of the file to save trajectories in.
    n : int
        Number of sampling to run.
    timeHorizon : float
        Duration of the sampling.
    burnIn : int
        Number of preliminary iterations before starting.
    """
    data = dict()
    for i in range(n):
      self.makeInference(timeHorizon=timeHorizon, burnIn=burnIn)
      data[i] = self.trajectory

    with open(filename, "w", newline="") as csvfile:
      fieldnames = ["IdSample", "time", "var", "state"]
      writer = csv.DictWriter(csvfile, fieldnames=fieldnames)

      writer.writeheader()
      for i in range(len(data)):
        for tr in data[i]:
          writer.writerow({"IdSample": str(i), "time": str(tr[0]), "var": tr[1], "state": tr[2]})
