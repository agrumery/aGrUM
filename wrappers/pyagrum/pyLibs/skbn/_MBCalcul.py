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


def _calcul_proba_for_nary_class(row, local_inst, dictName, MarkovBlanket, target):
  """
  Calculate the posterior distribution of variable target (given its Markov blanket)

  Parameters
  ----------
      row: numpyArray shape: (n features)
          test data
      local_inst: pyagrum.Tensor
          Instantiation of the Markov Blanket EXCEPT the target
      dictName: dict[str : int]
          dictionary of the name of a variable and his column in the data base
      MarkovBlanket: pyagrum.BayesNet
          Markov Blanket to work on
      target: str
          Name of the target
  Returns
  -------
      proba:
          the probability distribution for target (None if the row has a null probability in the model)
  """
  # create Instantiation with Markov Blanket's variables
  for n in MarkovBlanket.names():
    if n == target:
      continue
    local_inst.chgVal(n, str(row[dictName.get(n)]))

  p = MarkovBlanket.cpt(target).extract(local_inst)
  for i in MarkovBlanket.children(target):
    p *= MarkovBlanket.cpt(i).extract(local_inst)
  if p.sum() == 0:  # the row has a null probability in the model
    return None
  p.normalize()

  return p


def _calcul_most_probable_for_nary_class(row, local_inst, dictName, MarkovBlanket, target):
  """
  Calculate the most probable class for variable target

  Parameters
  ----------
      row: numpyArray shape: (n features)
          test data
      local_inst: pyagrum.Tensor
          Instantiation of the Markov Blanket EXCEPT the target
      dictName: dict[str : int]
          dictionary of the name of a variable and his column in the data base
      MarkovBlanket: pyagrum.BayesNet
          Markov Blanket to work on
      target: str
          Name of the target
  Returns
  -------
      tuple[int,proba]:
          the value and the probability of the most probable class (None if the row has a null probability in the model)
  """
  p = _calcul_proba_for_nary_class(row, local_inst, dictName, MarkovBlanket, target)
  if p is None:  # the row has a null probability in the model
    return None
  return p.argmax(), p.max()


def _calcul_proba_for_binary_class(row, label1, labels, Inst, dictName, MarkovBlanket, target):
  """
  Calculate the probability of having label1 to the binary variable y

  Parameters
  ----------
      row: numpyArray shape: (n features)
          test data
      label1:
          the True value of y
      labels:
          the False values of y
      Inst: Tensor
          Instantiation of the Markov Blanket
      dictName: dict[str : int]
          dictionary of the name of a variable and his column in the data base
      MarkovBlanket: pyagrum.BayesNet
          Markov Blanket to work on
      target: str
          Name of the target
  Returns
  -------
      double
          probability of getting label1 to the variable y (None if the row has a null probability in the model)
  """

  # create Instantiation with Markov Blanket's variables
  for n in MarkovBlanket.names():
    if n == target:
      continue
    Inst.chgVal(n, str(row[dictName.get(n)]))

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
  if res1 + res2 == 0:  # the row has a null probability in the model
    return None

  # normalize to have probabilities
  return res1 / (res1 + res2)
