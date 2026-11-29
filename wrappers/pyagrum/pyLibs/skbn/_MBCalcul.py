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

import numpy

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


def _markovBlanketConfigurations(X, dictName, MarkovBlanket, target):
  """
  The distinct configurations of the Markov blanket of target among the rows of X: at most one per row, whatever the
  number of possible configurations. A posterior depends only on them, so it is computed once per configuration.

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
      tuple[list[str], list[tuple[str, ...]], numpy.ndarray]
          the names of the variables of the Markov blanket except target, the configurations (their values as strings,
          in the order of the names) and, for each row of X, the index of its configuration
  """
  names = [n for n in MarkovBlanket.names() if n != target]
  rows = numpy.asarray(X)
  if len(rows) == 0:
    return names, [], numpy.empty(0, dtype=int)
  # the values are read as strings, as chgVal does; a dict keeps the order of first appearance (no sort)
  index = {}
  inverse = [
    index.setdefault(key, len(index)) for key in map(tuple, rows[:, [dictName[n] for n in names]].astype(str).tolist())
  ]
  return names, list(index), numpy.array(inverse, dtype=int)


def _calcul_proba_for_nary_class(config, names, local_inst, MarkovBlanket, target):
  """
  Calculate the posterior distribution of variable target (given its Markov blanket)

  Parameters
  ----------
      config: sequence of str
          the values of the variables of the Markov blanket except target
      names: list[str]
          the names of these variables
      local_inst: pyagrum.Instantiation
          Instantiation of the Markov Blanket EXCEPT the target
      MarkovBlanket: pyagrum.BayesNet
          Markov Blanket to work on
      target: str
          Name of the target
  Returns
  -------
      proba:
          the probability distribution for target (None if the configuration has a null probability in the model)
  """
  for name, value in zip(names, config):
    local_inst.chgVal(name, str(value))

  p = MarkovBlanket.cpt(target).extract(local_inst)
  for i in MarkovBlanket.children(target):
    p *= MarkovBlanket.cpt(i).extract(local_inst)
  if p.sum() == 0:  # the configuration has a null probability in the model
    return None
  p.normalize()

  return p


def _calcul_proba_for_binary_class(config, names, label1, labels, Inst, MarkovBlanket, target):
  """
  Calculate the probability of having label1 to the binary variable y

  Parameters
  ----------
      config: sequence of str
          the values of the variables of the Markov blanket except target
      names: list[str]
          the names of these variables
      label1:
          the True value of y
      labels:
          the False values of y
      Inst: pyagrum.Instantiation
          Instantiation of the Markov Blanket
      MarkovBlanket: pyagrum.BayesNet
          Markov Blanket to work on
      target: str
          Name of the target
  Returns
  -------
      double
          probability of getting label1 to the variable y (None if the configuration has a null probability in the
          model)
  """
  for name, value in zip(names, config):
    Inst.chgVal(name, str(value))

  children = MarkovBlanket.children(target)

  def weight(label):
    # P(label | parents) times the likelihood of the children
    Inst.chgVal(target, str(label))
    res = MarkovBlanket.cpt(target).get(Inst)
    for n in children:
      res *= MarkovBlanket.cpt(n).get(Inst)
    return res

  res1 = weight(label1)
  res2 = sum(weight(label0) for label0 in labels)
  if res1 + res2 == 0:  # the configuration has a null probability in the model
    return None

  # normalize to have probabilities
  return res1 / (res1 + res2)
