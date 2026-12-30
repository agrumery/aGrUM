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

import math

from numpy import argsort, array, clip, concatenate, cumsum, diff

import pyagrum
import pyagrum.bnmixture as BNM


def _log2(x: float) -> float:
  # binary logarithm, -inf for 0
  return math.log2(x) if x > 0 else -math.inf


def _log2EvidenceProbability(ie) -> float:
  # log2 P(e) of an inference engine, -inf if the evidence is impossible in its BN. Computed in the log domain when
  # the engine can: P(e) may be below the smallest float
  try:
    if hasattr(ie, "evidenceLog2Probability"):
      return ie.evidenceLog2Probability()
    return _log2(ie.evidenceProbability())
  except pyagrum.IncompatibleEvidence:
    return -math.inf


def _weightedQuantile(values, weights, q: float) -> float:
  """
  Weighted quantile of level ``q`` (Akinshin 2023, section 6): definition 7 of Hyndman and Fan where the sample size
  is Kish's effective size n* = (sum w)^2 / sum w^2, and each sorted value gets n* times the overlap of its interval of
  cumulated normalized weights with [(h-1)/n*, h/n*], h = (n*-1) q + 1. Equal weights give definition 7; the result
  does not depend on the scale of the weights; a zero weight changes nothing.
  """
  order = argsort(values, kind="stable")
  sorted_values = values[order]
  w = weights[order]
  n_eff = w.sum() ** 2 / (w**2).sum()
  t = concatenate(([0.0], cumsum(w / w.sum())))
  h = (n_eff - 1) * q + 1
  cdf = clip(t * n_eff - h + 1, 0, 1)
  return float(diff(cdf) @ sorted_values)


class IMixtureInference:
  """
  Interface class for inference on Mixture models.
  """

  def __init__(self):
    self._inferences = {}
    raise NotImplementedError("Interface should not be initialized !")

  def setEvidence(self, evs) -> None:
    """
    Erases all the evidences and apply addEvidence(key,value) for every pairs in ``evs``. Does this for every BN in the model, excluding reference BN.

    Parameters
    ----------
    evs : dict
        A dict of evidences.
    """
    for ie in self._inferences.values():
      ie.setEvidence(evs)

  def makeInference(self) -> None:
    """
    Compute inference for all BNs in the model, excluding reference BN.
    """
    for ie in self._inferences.values():
      ie.makeInference()

  def _posteriors(self, name: str) -> dict[str, pyagrum.Tensor]:
    """
    Parameters
    ----------
    name : str
        Name of the variable.

    Returns
    -------
    list[pyagrum.Tensor]
        List of (not normalized) posteriors of variable ``name`` for each BN in the model, excluding reference BN.
    """
    return {bn_name: pyagrum.Tensor(ie.posterior(name)) for bn_name, ie in self._inferences.items()}


class BNMixtureInference(IMixtureInference):
  """
  Class used for inference on BNMixtures.

  Parameters
  ----------
  bnm : BNM.BNMixture
      Model used.
  engine : Optional
      Inference tool used to compute inference. You shuold give the class and not an initialized object. Example : ``engine=pyagrum.LazyPropagation`` is ok
      but not engine=pyagrum.LazyPropagation(bnm).
  """

  def __init__(self, bnm: BNM.BNMixture, engine=pyagrum.LazyPropagation):
    """
    Parameters
    ----------
    bnm : BNM.BNMixture
      Model used.
    engine : Optional
      Inference tool used to compute inference. You shuold give the class and not an initialized object. Example : ``engine=pyagrum.LazyPropagation`` is ok
      but not engine=pyagrum.LazyPropagation(bnm).
    """
    self._bnm = bnm
    self._engine = engine
    self._inferences = {name: self._engine(self._bnm.BN(name)) for name in self._bnm.names()}

  def posterior(self, name: str) -> pyagrum.Tensor:
    """
    Parameters
    ----------
    name : str
        Variable to compute posterior for.

    Returns
    -------
    pyagrum.Tensor
        The posterior of a variable in the mixture: the mean of the posteriors of the BNs, each one weighted by its
        weight times the probability it gives to the evidence (the weights alone without evidence).

    Raises
    ------
    pyagrum.InvalidArgument
        If the mixture was empty when this inference object was created, or if there is evidence and the inference
        engine does not compute the probability of the evidence (as `pyagrum.VariableElimination`).
    pyagrum.IncompatibleEvidence
        If the evidence is impossible in every BN of the mixture.
    """
    if not self._inferences:
      raise pyagrum.InvalidArgument("Cannot compute posterior: the mixture is empty.")

    # P(x | e) = sum_i w_i P_i(e) P_i(x | e) / sum_i w_i P_i(e)
    weights = {bn_name: self._bnm.weight(bn_name) for bn_name in self._inferences}
    if any(ie.nbrEvidence() > 0 for ie in self._inferences.values()):
      # w_i P_i(e) in the log domain: P_i(e) may be below the smallest float (many observations), only the ratios
      # of the weights matter
      log2_weights = {}
      for bn_name, ie in self._inferences.items():
        if not hasattr(ie, "evidenceProbability"):
          raise pyagrum.InvalidArgument(
            f"Cannot compute the posterior of the mixture: {type(ie).__name__} does not compute the probability of "
            "the evidence."
          )
        if weights[bn_name] == 0:  # its probability of the evidence is not needed
          log2_weights[bn_name] = -math.inf
          continue
        log2_weights[bn_name] = _log2(weights[bn_name]) + _log2EvidenceProbability(ie)
      highest = max(log2_weights.values())
      if highest == -math.inf:
        raise pyagrum.IncompatibleEvidence("The evidence is impossible in every BN of the mixture.")
      weights = {bn_name: 2.0 ** (log2_weight - highest) for bn_name, log2_weight in log2_weights.items()}

    ret = pyagrum.Tensor().fillWith(0)
    for bn_name, ie in self._inferences.items():
      if weights[bn_name] > 0:
        ret += pyagrum.Tensor(ie.posterior(name)).toVarsIn(self._bnm) * weights[bn_name]

    return ret.normalize()


class BootstrapMixtureInference(IMixtureInference):
  """
  Class used for inference on BootstrapMixture objects. The main difference with BNMixtureInference is that the returned posterior is not a mean of all posteriors in the BNs but only
  the one of the reference BN. The other BNs are used to estimate parameters such as max, min and quantile values.

  Parameters
  ----------
  bnm : BNM.BootstrapMixture
      Model used.
  engine : Optional
      Inference tool used to compute inference. You shold give the class and not an initialized object. Example : ``engine=pyagrum.LazyPropagation`` is ok
      but not engine=pyagrum.LazyPropagation(bnm).
  """

  def __init__(self, bnm: BNM.BootstrapMixture, engine=pyagrum.LazyPropagation):
    self._bnm = bnm
    self._engine = engine
    self._ref_inference = self._engine(pyagrum.BayesNet(self._bnm.refBN))
    self._inferences = {name: self._engine(self._bnm.BN(name)) for name in self._bnm.names()}

  def setEvidence(self, evs) -> None:
    """
    Erases all the evidences and apply addEvidence(key,value) for every pairs in ``evs``. Does this for every BN in the model, including reference BN.

    Parameters
    ----------
    evs : dict
        A dict of evidences.
    """
    self._ref_inference.setEvidence(evs)
    super().setEvidence(evs)

  def makeInference(self) -> None:
    """
    Compute inference for all BNs (including reference BN) in the model.
    """
    self._ref_inference.makeInference()
    super().makeInference()

  def posterior(self, name: str) -> pyagrum.Tensor:
    """
    Parameters
    ----------
    name : str
        Variable to compute posterior for.

    Returns
    -------
    pyagrum.Tensor
        The posterior of variable ``name`` in the reference BN.
    """
    ref_post = self._ref_inference.posterior(name)
    return ref_post.normalize()

  def quantiles(self, name: str) -> tuple[pyagrum.Tensor, pyagrum.Tensor]:
    """
    Parameters
    ----------
    name : str
        Variable to compute quantiles for.

    Returns
    -------
    tuple[pyagrum.Tensor, pyagrum.Tensor]
        Two tensors to store the quantile values. Each tensor stores the quantile for each state of the variable.
        The values considered are those of the BNs in the Mixture (excluding reference BN), weighted by the weights
        of the BNs: weighted quantiles of :cite:`akinshin2023weighted`, equal to the usual (unweighted) quantiles
        when all the weights are equal, and unchanged when the weights are normalized.

    Raises
    ------
    pyagrum.SizeError
        If the mixture doesn't contain any BN.
    pyagrum.InvalidArgument
        If all the weights are zero.
    """
    if self._bnm.size() == 0:
      raise pyagrum.SizeError("The mixture doesn't contain any BN, can't compute quantiles")
    weights = {nam: self._bnm.weight(nam) for nam in self._inferences}
    if sum(weights.values()) == 0:
      raise pyagrum.InvalidArgument("Cannot compute quantiles: all weights are zero.")
    q1 = pyagrum.config.typed["bnmixture", "leftQuantile"]
    q2 = pyagrum.config.typed["bnmixture", "rightQuantile"]
    var = self._bnm.variable(name)

    # init tensors to return
    ret1 = pyagrum.Tensor()
    ret1.add(var)
    ret1.fillWith(0)
    ret2 = pyagrum.Tensor()
    ret2.add(var)
    ret2.fillWith(0)
    I = pyagrum.Instantiation()
    I.add(var)

    # normalize posteriors
    posteriors = self._posteriors(name)
    for nam in posteriors:
      posteriors[nam] = posteriors[nam].toVarsIn(self._bnm).normalize()

    # set quantile values
    w = array([weights[nam] for nam in posteriors], dtype=float)
    I.setFirst()
    while not I.end():
      values = array([posteriors[nam].get(I) for nam in posteriors])
      v1 = _weightedQuantile(values, w, q1)
      v2 = _weightedQuantile(values, w, q2)
      ret1.set(I, v1)
      ret2.set(I, v2)
      I.inc()

    return (ret1, ret2)
