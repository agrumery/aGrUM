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

import pyagrum
import pyagrum.bnmixture as BNM


class IMixtureLearner:
  def __init__(self):
    raise NotImplementedError("Learner interface should not be initialized !")

  _STATE_KEYS = (
    "algorithm",
    "order",
    "tabu_size",
    "nb_decrease",
    "score",
    "correction",
    "prior",
    "source",
    "prior_weight",
  )

  def updateState(self, learner: pyagrum.BNLearner, **kargs):
    """
    Updates a learner: it first copies the state of the reference learner (if it exists and is not ``learner``
    itself), then applies the settings given in parameters. A setting that is not given keeps the value of the
    reference learner, or the default value of `pyagrum.BNLearner` for the reference learner itself.

    Parameters
    ----------
    learner : pyagrum.BNLearner
        Learner to update.
    algorithm : str
        Algorithm to use: "Greedy Hill Climbing", "MIIC", "K2" or "Local Search with Tabu List".
    order : list[int | str]
        Order for K2 algorithm.
    tabu_size : int
        size for local search with tabu list (by default, ``pyagrum.config['learning', 'tabuListSize']``).
    nb_decrease : int
        decrease for local search with tabu list (by default, ``pyagrum.config['learning', 'tabuNbDecrease']``).
    score : str
        Type of score to use: AIC, BD, BDeu, BIC, fNML, K2 or Log2Likelihood.
    correction : str
        Correction to use: "MDL", "NML" or "No correction".
    prior : str
        Prior to use: "-" (no prior), "Dirichlet", "BDEU" or "Smoothing".
    source : str | pyagrum.BayesNet
        Source for dirichlet prior
    prior_weight : float
        Weight used for prior (by default, ``pyagrum.config['learning', 'priorWeight']``).

    Raises
    ------
    pyagrum.ArgumentError
        If a setting is unknown, or has an unknown value, or if K2 is used without an order.
    """
    unknown = sorted(set(kargs) - set(IMixtureLearner._STATE_KEYS))
    if unknown:
      raise pyagrum.ArgumentError(f"Unknown settings {unknown}. Use {list(IMixtureLearner._STATE_KEYS)}.")

    if self._ref_learner is not None and learner is not self._ref_learner:
      learner.copyState(self._ref_learner)

    if "algorithm" in kargs:
      zemethod = kargs["algorithm"]
      if zemethod == "Greedy Hill Climbing":
        learner.useGreedyHillClimbing()
      elif zemethod == "MIIC":
        learner.useMIIC()
      elif zemethod == "K2":
        if kargs.get("order", None) is None:
          raise pyagrum.ArgumentError("Tried to use K2 without an order")
        learner.useK2(kargs["order"])
      elif zemethod == "Local Search with Tabu List":
        learner.useLocalSearchWithTabuList(kargs.get("tabu_size"), kargs.get("nb_decrease"))
      else:
        raise pyagrum.ArgumentError(f"could not find the algorithm {zemethod}")

    if "score" in kargs:
      zescore = kargs["score"]
      if zescore == "K2":
        learner.useScoreK2()
      elif zescore == "AIC":
        learner.useScoreAIC()
      elif zescore == "BIC":
        learner.useScoreBIC()
      elif zescore == "BD":
        learner.useScoreBD()
      elif zescore == "BDeu":
        learner.useScoreBDeu()
      elif zescore == "Log2Likelihood":
        learner.useScoreLog2Likelihood()
      elif zescore == "fNML":
        learner.useScorefNML()
      else:
        raise pyagrum.ArgumentError(f"could not find a suitable score : {zescore}")

    if "correction" in kargs:
      zecorrec = kargs["correction"]
      if zecorrec == "MDL":
        learner.useMDLCorrection()
      elif zecorrec == "NML":
        learner.useNMLCorrection()
      elif zecorrec == "No correction":
        learner.useNoCorrection()
      else:
        raise pyagrum.ArgumentError(f"could not find a suitable correction : {zecorrec}")

    if "prior" in kargs:
      zeprior = kargs["prior"]
      if zeprior == "-":
        learner.useNoPrior()
      elif zeprior == "Dirichlet":
        if kargs.get("source", None) is None:
          raise pyagrum.ArgumentError("could not find source for dirichlet prior")
        if kargs.get("prior_weight", None) is not None:
          learner.useDirichletPrior(kargs["source"], kargs["prior_weight"])
        else:
          learner.useDirichletPrior(kargs["source"])
      elif zeprior == "BDEU":
        if kargs.get("prior_weight", None) is not None:
          learner.useBDeuPrior(kargs["prior_weight"])
        else:
          learner.useBDeuPrior()
      elif zeprior == "Smoothing":
        if kargs.get("prior_weight", None) is not None:
          learner.useSmoothingPrior(kargs["prior_weight"])
        else:
          learner.useSmoothingPrior()
      else:
        raise pyagrum.ArgumentError(f"Unknown prior '{zeprior}'. Use '-', 'Dirichlet', 'BDEU' or 'Smoothing'.")


class BNMLearner(IMixtureLearner):
  """
  Allows to learn mutiple BNs from a database. Learned BNs are given a weight and are stored in a BNMixture.

  Notes
  -----

  - How is memory handled? First, to reduce memory consumption, only one BNLearner is instancied at most at a given time. Their are more improvements if ``source`` contains files.
    In that case, dataframes are loaded one at a time to reduce memory consumption. Otherwise all DataFrames are stored together.

  - We create a reference learner using the source with maximum weight.

  Parameters
  ----------
  weights : list[float]
      Weights of each sample of the database.
  source : list[str] | list[pandas.DataFrame]
      Samples to learn from (csv format for now).
  states : list[dict], optional
      Settings of the learner of each database (see ``updateState``): the reference database starts from the default
      settings of `pyagrum.BNLearner`, the other ones from those of the reference.
  template : pyagrum.BayesNet, optional
          BN to use to find modalities.

  Raises
  ------
  pyagrum.ArgumentError
      If arguments don't have the same dimensions.
  """

  def __init__(self, weights, source, template=None, states=None):
    if len(source) != len(weights):
      raise pyagrum.ArgumentError(
        f"weights and source don't have the same dimensions : weights({len(weights)}) and source({len(source)})"
      )
    self._data = source.copy()
    self._weights = weights.copy()
    self._template = template
    self._states = states.copy() if states else [{}] * len(weights)
    self._ref_learner = None

  def add(self, source, weight, **kargs):
    """
    Adds a new BNLearner(its parameters) to the learner.
    """
    self._data.append(source)
    self._weights.append(weight)
    self._states.append(kargs)

  def learnBNM(self):
    """
    Learns the BNs from the database and return them stored in a BNMixture with corresponding weights.

    Returns
    -------
    BNM.BNMixture
        The learned BNMixture.
    """
    import pandas

    # finding heaviest source
    index, max_w = max(enumerate(self._weights), key=lambda x: x[1])
    if isinstance(self._data[index], str):
      datatmp = pandas.read_csv(self._data[index])
    elif isinstance(self._data[index], pandas.DataFrame):
      datatmp = self._data[index]
    else:
      raise pyagrum.ArgumentError(
        f"Source must be a file path (str) or a pandas.DataFrame, got {type(self._data[index]).__name__}"
      )

    # setting reference learner
    if self._template is None:
      self._ref_learner = pyagrum.BNLearner(datatmp)
    else:
      self._ref_learner = pyagrum.BNLearner(datatmp, self._template)
    self.updateState(self._ref_learner, **self._states[index])

    # create Mixture and learn reference BN
    bnm = BNM.BNMixture()
    refbn = self._ref_learner.learnBN()
    refname = "bn0"
    refbn.setProperty("name", refname)
    bnm.add(refname, refbn, w=max_w)

    # adding others BNs
    for i in range(len(self._data)):
      if i == index:
        continue

      # loading data
      if isinstance(self._data[i], str):
        datatmp = pandas.read_csv(self._data[i])
      elif isinstance(self._data[i], pandas.DataFrame):
        datatmp = self._data[i]
      else:
        raise pyagrum.ArgumentError(
          f"Source must be a file path (str) or a pandas.DataFrame, got {type(self._data[i]).__name__}"
        )

      # creating learner
      if self._template is None:
        learner = pyagrum.BNLearner(datatmp)
      else:
        learner = pyagrum.BNLearner(datatmp, self._template)

      self.updateState(learner, **self._states[i])
      bni = learner.learnBN()
      namei = f"bn{bnm.size()}"
      bni.setProperty("name", namei)
      bnm.add(namei, bni, w=self._weights[i])

    return bnm


class BNMBootstrapLearner(IMixtureLearner):
  """
  Allows to learn a BN and bootsrap-generated BNs. Learning a BN is not the only goal of this class. The purpose of bootstraping is to have an accuracy indicator about the
  BN learned from a given database.

  Notes
  -----

  - How is memory handled? First, to reduce memory consumption, only one BNLearner is instancied at most at a given time.

  - To keep one BNLearner at a time, we create a reference learner. To apply a method for the learning algorithm of all bootstraped BNs,
    "use" methods modify the reference learner. Then the other learners make use of ``BNLearner.copyState`` to update themself according to the reference learner.

  Parameters
  ----------
  source : str | pandas.DataFrame
      Database to learn from (csv format for now).
  template : pyagrum.BayesNet | Optional
      BN to use to find modalities.
  N : int
      Number of bootstrap BNs (100 by default, see `pyagrum.bnmixture.BNMBootstrapLearner.useIter`).

  Notes
  -----
  Each bootstrap BN is learned from the whole database with random record weights: ``n`` times a
  Dirichlet(1, ..., 1) vector (Bayesian bootstrap), whose means and variances are close to those of the counts of
  a resampling with replacement.
  """

  def __init__(self, source, template=None, N=100):
    import pandas

    # loading source
    if isinstance(source, str):
      self._data = pandas.read_csv(source)
    elif isinstance(source, pandas.DataFrame):
      self._data = source
    else:
      raise pyagrum.ArgumentError(
        f"Source must be a file path (str) or a pandas.DataFrame, got {type(source).__name__}"
      )

    # creating reference learner
    if template is None:
      self._ref_learner = pyagrum.BNLearner(self._data)
    else:
      self._ref_learner = pyagrum.BNLearner(self._data, template)
    self._template = template
    self._iter = N

  def learnBNM(self):
    """
    Learns a reference BN from the database. Then add bootstrap-generated BNs to a BootstrapMixture object.
    """
    learner = self._ref_learner
    n = self._data.shape[0]
    # reset record weights so consecutive calls produce identical reference BNs
    for j in range(n):
      learner.setRecordWeight(j, 1.0)

    refBN = learner.learnBN()
    refBN.setProperty("name", "bn0")
    bnm = BNM.BootstrapMixture("bn0", refBN)

    alpha = [1.0] * n  # Bayesian bootstrap (Rubin 1981)
    rng = pyagrum.randomNumpyGenerator()  # the draws follow the random generator of aGrUM (see initRandom)

    for i in range(self._iter):
      weights_i = rng.dirichlet(alpha) * n
      for j in range(n):
        learner.setRecordWeight(j, weights_i[j])

      bni = learner.learnBN()
      namei = f"bn{bnm.size() + 1}"
      bni.setProperty("name", namei)

      bnm.add(namei, bni)

    return bnm

  def useIter(self, N):
    """
    Set the number of bootstrap iterations used for learning.

    Parameters
    ----------
    N : int
        Number of iterations.
    """
    self._iter = N

  def useBDeuPrior(self, weight=None):
    self._ref_learner.useBDeuPrior(weight)

  def useDirichletPrior(self, source, weight=None):
    self._ref_learner.useDirichletPrior(source, weight)

  def useGreedyHillClimbing(self):
    self._ref_learner.useGreedyHillClimbing()

  def useK2(self, order):
    self._ref_learner.useK2(order)

  def useLocalSearchWithTabuList(self, tabu_size=None, nb_decrease=None):
    self._ref_learner.useLocalSearchWithTabuList(tabu_size, nb_decrease)

  def useMDLCorrection(self):
    self._ref_learner.useMDLCorrection()

  def useMIIC(self):
    self._ref_learner.useMIIC()

  def useNMLCorrection(self):
    self._ref_learner.useNMLCorrection()

  def useNoCorrection(self):
    self._ref_learner.useNoCorrection()

  def useNoPrior(self):
    self._ref_learner.useNoPrior()

  def useScoreAIC(self):
    self._ref_learner.useScoreAIC()

  def useScoreBD(self):
    self._ref_learner.useScoreBD()

  def useScoreBDeu(self):
    self._ref_learner.useScoreBDeu()

  def useScoreBIC(self):
    self._ref_learner.useScoreBIC()

  def useScorefNML(self):
    self._ref_learner.useScorefNML()

  def useScoreK2(self):
    self._ref_learner.useScoreK2()

  def useScoreLog2Likelihood(self):
    self._ref_learner.useScoreLog2Likelihood()

  def useSmoothingPrior(self, weight=None):
    self._ref_learner.useSmoothingPrior(weight)
