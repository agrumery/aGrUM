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

"""
This module implements the forward sampling algorithm for CLG
"""

from __future__ import annotations

import warnings
from typing import Any

import numpy as np
import pandas as pd

import pyagrum

from .CLG import CLG


class ForwardSampling:
  def __init__(self, model: CLG) -> None:
    self._model = model
    self._id2samples: dict[int, Any] = {}

  def makeSample(self, N: int, seed: int | None = None) -> ForwardSampling:
    """
    Make N samples using forward sampling.

    Parameters
    ----------
    N : int
      Amount of samples.
    seed : int
      Seed for the random number generator (deprecated).

    Returns
    -------
    ForwardSampling
      the object itself.

    Warnings
    --------
    The argument ``seed`` is deprecated after 3.3.2: the samples are drawn with the random generator of aGrUM,
    use `pyagrum.initRandom` (or `pyagrum.RandomGeneratorGuard`) to make them reproducible.
    """
    if seed is None:
      nprng = pyagrum.randomNumpyGenerator()  # the draws follow the random generator of aGrUM (see initRandom)
    else:
      warnings.warn(
        "ForwardSampling.makeSample(seed=...) is deprecated after 3.3.2, use pyagrum.initRandom "
        "(or pyagrum.RandomGeneratorGuard) instead",
        DeprecationWarning,
        stacklevel=2,
      )
      nprng = np.random.default_rng(seed)
    self._id2samples = {}

    for node in self._model.topologicalOrder():
      v = self._model.variable(node)
      mu = v.mu()
      for parent in self._model.parents(node):
        mu += self._model.coefArc(parent, node) * self._id2samples[parent]
      self._id2samples[node] = nprng.normal(mu, v.sigma(), N)

    return self

  def toarray(self, val: int | str | None = None) -> np.ndarray:
    """
    Return the samples of variable <val>.

    Parameters
    ----------
    val : int | str | None
      Name or id of the variable.

    Returns
    -------
    np.ndarray
      If val is given: 1-D array of N samples for that variable.
      If val is None: 2-D array of shape (N, nb_variables) where columns
      follow the insertion order of variables (same as :meth:`CLG.nodes`).
      Use :meth:`topandas` for named column access.
    """
    if val is None:
      return np.stack([self._id2samples[node] for node in self._model.nodes()]).T
    else:
      return self._id2samples[self._model.nameOrId(val)]

  def mean_sample(self, val: int | str | None) -> float | dict[str, float]:
    """
    Figure out the mean of variable <val> in the samples

    Parameters
    ----------
    val : int | str | None
      Name or id of the variable.

    Returns
    -------
    float
      The mean of variable <val>'s samples or all the means as a dict if <val> is None.
    """
    if val is None:
      return {self._model.variable(k).name(): self._id2samples[k].mean() for k in self._model.topologicalOrder()}
    else:
      return self._id2samples[self._model.nameOrId(val)].mean()

  def variance_sample(self, val: int | str | None) -> float | dict[str, float]:
    """
    Figure out the variance of variable <val> in the samples (unbiased estimate, divided by N-1 for N samples, as
    ``covariance_sample``).

    Parameters
    ----------
    val : int | str | None
      Name or id of the variable.

    Returns
    -------
    float
      The variance of variable <val>'s samples or all the variances as a dict if <val> is None.
    """
    if val is None:
      return {self._model.variable(k).name(): self._id2samples[k].var(ddof=1) for k in self._model.topologicalOrder()}
    else:
      return self._id2samples[self._model.nameOrId(val)].var(ddof=1)

  def stddev_sample(self, val: int | str | None) -> float | dict[str, float]:
    """
    Figure out the standard deviation of variable <val> in the samples (square root of ``variance_sample``).

    Parameters
    ----------
    val : int | str
      Name or id of the variable.

    Returns
    -------
    float
      The standard deviation of variable <val>'s samples or all the standard deviations as a dict if <val> is None.
    """
    if val is None:
      return {self._model.variable(k).name(): self._id2samples[k].std(ddof=1) for k in self._model.topologicalOrder()}
    else:
      return self._id2samples[self._model.nameOrId(val)].std(ddof=1)

  def covariance_sample(self, vals: list[int | str] | None = None) -> np.ndarray:
    """
    Computes the covariance between variables in <vals> (unbiased estimate, divided by N-1 for N samples).

    Parameters
    ----------
    vals : list[int | str], optional
      List of names or ids of the variables.

    Returns
    -------
    np.ndarray
      The covariance between variables in <vals> (rows in the order of <vals>) or all the covariances if <vals> is
      None (rows in the order of the ids of the model, ``nodes()``).
    """
    if vals is None:
      samples = [self._id2samples[k] for k in self._model.nodes()]
    else:
      samples = [self._id2samples[self._model.nameOrId(k)] for k in vals]

    return np.cov(samples)

  def topandas(self) -> pd.DataFrame:
    """
    Convert the samples to pandas dataframe.

    Returns
    -------
    pandas.DataFrame
      The samples, one column per variable (named after it), one row per sample.
    """
    return pd.DataFrame({self._model.name(node): self._id2samples[node] for node in self._model.nodes()})

  def tocsv(self, sample_name: str) -> None:
    """
    Convert the samples to csv.

    Parameters
    ----------
    sample_name : str
      Name of the new csv file.
    """
    self.topandas().to_csv(sample_name, index=False, sep=",")
