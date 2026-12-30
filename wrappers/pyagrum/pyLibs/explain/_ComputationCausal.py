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

import numpy as np

import pyagrum


class CausalComputation:
  @staticmethod
  def _outOfCoalition(tau: list[int], inter: list[int]) -> list[int]:
    # Returns the intersection of the parameter inter and the complement of the coalition tau.
    return [i for i in inter if i not in tau]

  @staticmethod
  def _doCalculus(bn: pyagrum.BayesNet, tau: list[int]) -> pyagrum.BayesNet:
    # Creates a new Bayesian Network by removing incoming arcs to the nodes in tau.
    doNetTemplate = pyagrum.BayesNet(bn)
    for i in tau:
      parents = doNetTemplate.parents(i)
      for j in parents:
        doNetTemplate.eraseArc(j, i)
    return doNetTemplate

  @staticmethod
  def _chgCpt(doNetTemplate: pyagrum.BayesNet, tau: list[int], alpha: list[int]) -> None:
    # Changes the conditional probability tables (CPTs) of the nodes in tau to reflect the values in alpha.
    for i, j in zip(tau, alpha):
      doNetTemplate.cpt(i).fillWith(0.0)
      doNetTemplate.cpt(i)[int(j)] = 1.0

  @staticmethod
  def _weight(evidces: dict[int, int], count: int, doLazy: pyagrum.LazyPropagation) -> float:
    # Returns the evidces probability in the mutilated network.
    # The signature must be : dict[int, int], int, **kwargs
    # The rows are distinct configurations: their count in the background is not a weight (the probability
    # already is), hence `count` is unused.
    doLazy.updateEvidence(evidces)
    return doLazy.evidenceProbability()

  @staticmethod
  def _intervenedRows(data: np.ndarray, tau: list[int], alpha: np.ndarray, columns: list[int]) -> np.ndarray:
    # Returns the distinct background rows restricted to columns (other columns set to 0), with the coalition tau
    # set to alpha: no row is discarded when alpha does not appear in the background.
    rows = np.zeros_like(data)
    rows[:, columns] = data[:, columns]
    rows[:, tau] = alpha
    return np.unique(rows, axis=0)
