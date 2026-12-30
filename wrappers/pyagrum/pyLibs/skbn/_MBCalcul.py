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

import contextlib

import numpy
import pandas

import pyagrum

from ._utils import _listIdtoName as listIdtoName


def compileMarkovBlanket(bn, target) -> pyagrum.BayesNet:
  """
  Create a Bayesian network with the children, their parents and the parents of the node target

  Parameters
  ----------
      bn: pyagrum.BayesNet
          Bayesian network to work on
      target : int | str
          Name or id of the target
  Returns
  -------
      MarkovBlanket: pyagrum.BayesNet
          Markov Blanket from bn
  """
  mb = pyagrum.BayesNet("MarkovBlanket")

  # add target to Markov Blanket
  mb.add(bn.variable(target))

  # list of target's children
  children = listIdtoName(bn, list(bn.children(target)))

  # list of target's parents
  parents = listIdtoName(bn, list(bn.parents(target)))

  for c in children:
    # list of c's parents
    parents_child = listIdtoName(bn, list(bn.parents(c)))

    # if c is not already in Markov Blanket
    if c not in mb.names():
      # add c in Markov Blanket
      mb.add(bn.variable(c))

      # create arc between target and his child c
      mb.addArc(target, c)

    # add c's parents in Markov Blanket
    for pc in parents_child:
      # if pc is a target's parent
      if pc in mb.names():
        if pc != target:
          mb.addArc(pc, c)
        continue

      # add pc in Markov Blanket
      mb.add(bn.variable(pc))

      # if pc is not a children, his cpt doesn't matter (use for predict)
      if pc not in children:
        mb.cpt(pc).fillWith(1).normalize()
      else:
        mb.addArc(target, pc)

      # create arc between c and his parent pc
      mb.addArc(pc, c)

  for p in parents:
    # if p is not already in Markov Blanket
    if p in mb.names():
      # create arc between target and his parent p
      mb.addArc(p, target)
      continue

    # add p in Markov Blanket
    mb.add(bn.variable(p))

    # cpt doesn't matter for parents
    mb.cpt(p).fillWith(1).normalize()

    # create arc between target and his parent p
    mb.addArc(p, target)

  # update cpt for target and his children
  mb.cpt(target).fillWith(bn.cpt(target))
  for i in children:
    mb.cpt(i).fillWith(bn.cpt(i))

  return mb


def _raiseNullProbabilityRows(target, rows):
  """
  Raises IncompatibleEvidence for the rows (their indices) whose values of the Markov blanket of target have a null
  probability in the model: the posterior of target is not defined for them. Called once every row is computed.
  """
  shown = ", ".join(map(str, rows[:10])) + (", ..." if len(rows) > 10 else "")
  raise pyagrum.IncompatibleEvidence(
    f"{len(rows)} row(s) have a null probability in the model (the posterior of '{target}' is not defined): "
    f"rows {shown}"
  )


def _indices(column, variable):
  """
  The indices (numpy.ndarray) of the values of a column in the domain of a variable: the ones of the values written as
  strings. The numbers read by a discretized variable are not written.
  """
  if variable.varType() == pyagrum.VarType_DISCRETIZED:
    # not float32: 0.1 is written "0.1", which is another float64
    isNumerical = column.dtype.kind in "iu" or column.dtype == numpy.float64
    if isNumerical or (column.dtype == object and set(map(type, column.tolist())) <= {int, float}):
      with contextlib.suppress(OverflowError):  # a very large int
        return variable.indexes(column)

  # each distinct value is looked up once
  codes, values = pandas.factorize(column.astype(str))
  return numpy.array([variable.index(v) for v in values.tolist()], dtype=int)[codes]


def _targetWeights(X, dictName, MarkovBlanket, target):
  """
  For each row of X and each label of target, P(label | parents) times the likelihood of the children: the posterior of
  target up to a constant.

  Parameters
  ----------
      X: numpy.ndarray shape: (n_samples, n_features)
          test data
      dictName: dict[str : int]
          dictionary of the name of a variable and his column in the data base
      MarkovBlanket: pyagrum.BayesNet
          Markov Blanket to work on
      target: str
          Name of the target
  Returns
  -------
      numpy.ndarray shape: (n_samples, number of labels of target)
          the weights (a row of zeros if the values have a null probability in the model)
  """
  rows = numpy.asarray(X)
  size = MarkovBlanket.variable(target).domainSize()

  # the indices, in each CPT, of the values of the rows
  indices = {target: numpy.arange(size)[None, :]}
  for name in MarkovBlanket.names():
    if name != target:
      indices[name] = _indices(rows[:, dictName[name]], MarkovBlanket.variable(name))[:, None]

  weights = numpy.ones((len(rows), size))
  for node in [target, *MarkovBlanket.children(target)]:
    cpt = MarkovBlanket.cpt(node)
    weights *= cpt.toarray()[tuple(indices[name] for name in reversed(cpt.names))]
    highest = weights.max(axis=1, keepdims=True)
    if len(rows) > 0 and highest.min() < 2.0**-300:  # many children: scaled by powers of 2 (exact), never down to 0
      weights = numpy.ldexp(weights, -numpy.frexp(highest)[1])
  return weights
