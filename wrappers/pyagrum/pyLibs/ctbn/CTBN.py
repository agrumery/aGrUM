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

import json

import pyagrum
import pyagrum.ctbn
from pyagrum.ctbn.CIM import CIM
from pyagrum.pyagrumcpp import _variableFromGumJson, _variableToGumJson

"""
This file contains the CTBN class.
CTBN : Continous-Time Bayesian Network
"""


class CTBN:
  """
  This class is used to represent a CTBN.
  A CTBN is : a set of random variables, a CIM for each one of them and a `pyagrum.DiGraph` to represent dependency relations.

  Attributes
  ----------
  _graph : pyagrum.DiGraph
      Graph representing dependency relations between variables. Node names are registered via setName/idFromName.
  _cim : dict[int, CIM]
      Dict containing a CIM for each nodeId(the integer given to a variable).
  _id2var : dict[int, pyagrum.DiscreteVariable]
      Dict containing the variable associated to a node id.
  """

  _graph: pyagrum.DiGraph
  _cim: dict[int, CIM]
  _id2var: dict[int, pyagrum.DiscreteVariable]

  def __init__(self):
    self._graph = pyagrum.DiGraph()
    self._cim = {}
    self._id2var = {}

  def add(self, var: pyagrum.DiscreteVariable) -> int:
    """
    Add a new variable to the Ctbn.

    Parameters
    ----------
    var : pyagrum.DiscreteVariable
        The variable to add to the CTBN.

    Returns
    -------
    int
        The id given to the variable.

    Raises
    ------
    NameError
        If a variable with the same name already exists.
    ValueError
        If the variable is None.
    """
    if var is None:
      raise ValueError("The var cannot be None.")
    if var.name() == "" or not CIM.isParent(var):
      raise NameError(f"The name '{var.name()}' is not correct.")
    if self._graph.idFromName(var.name()) is not None:
      raise NameError(f"A variable with the same name ({var.name()}) already exists in this CTBN.")

    # link variable to its name and int
    n = self._graph.addNode()
    self._graph.setName(n, var.name())
    self._id2var[n] = var

    # add leaving and starting states in the CIM
    v_i = var.clone()
    v_i.setName(CIM.varI(var.name()))
    v_j = var.clone()
    v_j.setName(CIM.varJ(var.name()))
    self._cim[n] = CIM().add(v_j).add(v_i)

    return n

  def _nameOrId(self, val: str | int) -> int:
    """
    Returns
    -------
    int
        The id of a variable.

    Raises
    ------
    pyagrum.NotFound
        If the variable's name isn't in the CTBN.
    """
    if isinstance(val, int):
      if val not in self._id2var.keys():
        raise pyagrum.NotFound("the variable isn't in the ctbn")
      return val
    else:
      nid = self._graph.idFromName(val)
      if nid is None:
        raise pyagrum.NotFound("the variable isn't in the ctbn")
      return nid

  def addArc(self, val1: str | int, val2: str | int) -> tuple[int, int]:
    """
    Adds an arc ``val1`` -> ``val2``.

    Parameters
    ----------
    val1 : int | str
        The name or id of the first variable.
    val2 : int | str
        The name or id of the second variable.

    Returns
    -------
    tuple[int, int]
        The created arc (``val1``, ``val2``).

    Raises
    ------
    pyagrum.NotFound
        If one the variables is not in the CTBN.
    """
    n1 = self._nameOrId(val1)
    n2 = self._nameOrId(val2)
    self._graph.addArc(n1, n2)

    # adding n1 as a parent of n2 in the CIM
    self._cim[n2].add(self._id2var[n1])

    return (n1, n2)

  def eraseArc(self, val1: str | int, val2: str | int) -> None:
    """
    Erases an arc from the graph.

    Parameters
    ----------
    val1 : int | str
        The name or id of the first variable.
    val2 : int | str
        The name or id of the second variable.

    Raises
    ------
    pyagrum.NotFound
        If a variable isn't in the CIM.
    pyagrum.InvalidArgument
        If a variable isn't a parent in the CIM.
    """
    n1 = self._nameOrId(val1)
    n2 = self._nameOrId(val2)
    self._graph.eraseArc(n1, n2)
    self._cim[n2].remove(self._id2var[n1])

  def name(self, node: int) -> str:
    """
    Parameters
    ----------
    node : int
        The id of the variable.

    Returns
    -------
    str
        The variable's name linked to the int.

    Raises
    ------
    pyagrum.NotFound
        If the variable is not found in the CTBN.
    """
    if node not in self._id2var.keys():
      raise pyagrum.NotFound("The node isn't in the ctbn")
    return self._id2var[node].name()

  def node(self, name: str) -> int:
    """
    Parameters
    ----------
    name : str
        The name of the variable.

    Returns
    -------
    int
        The id of the variable.

    Raises
    ------
    pyagrum.NotFound
        If the variable is not found in the CTBN.
    """
    nid = self._graph.idFromName(name)
    if nid is None:
      raise pyagrum.NotFound("the variable isn't in the ctbn")
    return nid

  def labels(self, val: str | int) -> tuple:
    """
    Parameters
    ----------
    val : int | str
        The name or id of the variable.

    Returns
    -------
    tuple
        A tuple containing the labels of the variable.

    Raises
    ------
    pyagrum.NotFound
        If the variable is not found in the CTBN.
    """
    return self._id2var[self._nameOrId(val)].labels()

  def variable(self, val: str | int) -> pyagrum.DiscreteVariable:
    """
    Parameters
    ----------
    val : int | str
        The name or id of the variable.

    Returns
    -------
    pyagrum.DiscreteVariable
        The corresponding variable.

    Raises
    ------
    pyagrum.NotFound
        If the variable is not found in the CTBN.
    """
    return self._id2var[self._nameOrId(val)]

  def variables(self) -> list[pyagrum.DiscreteVariable]:
    """
    Returns
    -------
    list[pyagrum.DiscreteVariable]
        The list of variables in the CTBN.
    """
    return [self.variable(i) for i in self.nodes()]

  def nodes(self) -> list[int]:
    """
    Returns
    -------
    list[int]
        The list of variables id in the CTBN.
    """
    return list(self._id2var.keys())

  def names(self) -> list[str]:
    """
    Returns
    -------
    list[str]
        The list of variables name in the CTBN.
    """
    return [self._graph.nameFromId(n) for n in self.nodes()]

  def arcs(self) -> set[tuple[int, int]]:
    """
    Returns
    -------
    set[tuple[int, int]]
        The set of arcs as a set of couple of NodeIds in the CTBN.
    """
    return self._graph.arcs()

  def parents(self, val: str | int) -> set[int]:
    """
    Parameters
    ----------
    val : int | str
        The variable's name or id.

    Returns
    -------
    set[int]
        A set containing the id of the variable's parents in the CTBN.

    Raises
    ------
    pyagrum.NotFound
        If the variable isn't found in the CTBN.
    """
    return set(self._graph.parents(self._nameOrId(val)))

  def parentNames(self, val: str | int) -> list[str]:
    """
    Parameters
    ----------
    val : int | str
        The variable's name or id.

    Returns
    -------
    list[str]
        A list containing the names of the variable's parents.

    Raises
    ------
    pyagrum.NotFound
        If the variable isn't in the CTBN.
    """
    return [self.name(n) for n in self.parents(val)]

  def children(self, val: str | int) -> set[int]:
    """
    Parameters
    ----------
    val : int | str
        The variable's name or id.

    Returns
    -------
    set[int]
        A set containing the ids of the variable's children.

    Raises
    ------
    pyagrum.NotFound
        If the variable isn't in the CTBN.
    """
    return set(self._graph.children(self._nameOrId(val)))

  def childrenNames(self, val: str | int) -> list[str]:
    """
    Parameters
    ----------
    val : int | str
        The variable's name or id.

    Returns
    -------
    list[str]
        A list containing the names of a variable's children.

    Raises
    ------
    pyagrum.NotFound
        If the variable isn't in the CTBN.
    """
    return [self.name(n) for n in self.children(val)]

  def CIM(self, val: str | int) -> CIM:
    """
    Parameters
    ----------
    val : int | str
        The variable's name or id.

    Returns
    -------
    CIM
        The variable's CIM.

    Raises
    ------
    pyagrum.NotFound
        If the variable isn't in the CTBN.
    """
    return self._cim[self._nameOrId(val)]

  def completeInstantiation(self) -> pyagrum.Instantiation:
    """
    Returns
    -------
    pyagrum.Instantiation
        An instantiation of the variables in the CTBN.
    """
    res = pyagrum.Instantiation()
    for nod in self.nodes():
      res.add(self.variable(nod))
    return res

  def fullInstantiation(self) -> pyagrum.Instantiation:
    """
    Returns
    -------
    pyagrum.Instatiation
        An instantiation of the variables in the CTBN including the corresponding
        starting and ending (i.e from/to variables) variables.
    """
    res = pyagrum.Instantiation()
    for nod in self.nodes():
      res.add(self.variable(nod))
      res.add(self.CIM(nod).variable(0))  # v_i
      res.add(self.CIM(nod).variable(1))  # v_j
    return res

  def toDot(self) -> str:
    """
    Create a display of the graph representating the CTBN.

    Returns
    -------
    str
        A display of the graph.
    """

    # the look comes from the configuration: the section ctbn for the nodes, the theme for the arcs
    import pyagrum.lib.dotstyle as gds

    arcColor = pyagrum.config["dot", "arcColor"]
    chaine = f"""
        digraph  "ctbn" {{
        bgcolor=transparent;
        rankdir="{pyagrum.config["dot", "graphRankDir"]}";
        layout="{pyagrum.config["dot", "graphLayout"]}";
        graph [label=""];
        node [style=filled fillcolor="{pyagrum.config["ctbn", "nodeBgColor"]}" fontcolor="{gds.configFgColor("ctbn", "nodeFgColor")}" color="{arcColor}"];
        edge [color="{arcColor}"];

        """

    # Add the name of the variables
    for nomVar in self.names():
      chaine += '  "' + str(nomVar) + '"' + ";\n"
    chaine += " "

    # Adding arcs
    for arc in list(self._graph.arcs()):
      num1 = arc[0]
      num2 = arc[1]
      nom1 = self.name(num1)
      nom2 = self.name(num2)
      chaine += '  "' + str(nom1) + '"->"' + str(nom2) + '"' + ";\n"

    chaine = chaine[:-1]
    chaine += "}"
    return chaine

  def equals(self, ctbn: CTBN) -> bool:
    """
    Tests the topologic equality with another CTBN.

    Parameters
    ----------
    ctbn : CTBN
        CTBN to test equality with.

    Returns
    -------
    bool
        True if they are equal, False if not.
    """

    names1 = self.names()
    names2 = ctbn.names()

    arcs1 = self.arcs()
    arcs2 = ctbn.arcs()

    # Checks the number of nodes
    if len(names1) != len(names2):
      return False

    # Checks the number of arcs
    if len(arcs1) != len(arcs2):
      return False

    # Checks if all nodes from current CTBN are in the other one
    for name in names1:
      if name not in names2:
        return False

    # Checks if all arcs from current CTBN are in the other one
    for arc in arcs1:
      if not ctbn._graph.existsArc(
        ctbn._graph.idFromName(self._id2var[arc[0]].name()), ctbn._graph.idFromName(self._id2var[arc[1]].name())
      ):
        return False

    return True

  def _compareCIM(self, ctbn: CTBN) -> float:
    """
    Compute the relative equality of the CIMs with another CTBN's CIMs.

    Parameters
    ----------
    ctbn : CTBN
        CTBN to compare with.

    Returns
    -------
    float
        The difference between the Cims.
    """
    selfCIMList = [self.CIM(i) for i in self.nodes()]
    PCIM = selfCIMList.pop(0)
    for cim in selfCIMList:
      PCIM = PCIM.amalgamate(cim)

    ctbnCIMList = [ctbn.CIM(i) for i in ctbn.nodes()]
    QCIM = ctbnCIMList.pop(0)
    for cim in ctbnCIMList:
      QCIM = QCIM.amalgamate(cim)

    P = PCIM._pot
    Q = QCIM._pot

    P1 = pyagrum.Tensor(P)

    P1.fillWith(Q)

    diff = (P - P1).sq().max()

    return diff

  def __getstate__(self):
    state = {
      # a variable as in the GUM format: its fast syntax, or a JSON object if the fast syntax is not read back exactly
      "nodes": [json.loads(_variableToGumJson(self.variable(i))) for i in self.nodes()],
      # 0 and 1 is the node itself (#i and #j)
      "parents": {self.variable(i).name(): list(self.CIM(i).varNames)[2:] for i in self.nodes()},
      "cim": {self.variable(i).name(): self.CIM(i)._pot[:].flatten().tolist() for i in self.nodes()},
    }
    return state

  def __setstate__(self, state):
    self.__init__()
    for node in state["nodes"]:  # a fast syntax string (also the former pickles) or a JSON object
      self.add(_variableFromGumJson(json.dumps(node)))
    for node, parents in state["parents"].items():
      for parent in parents:
        self.addArc(parent, node)
    for node, cim in state["cim"].items():
      self.CIM(node)._pot.fillWith(cim)
    return self
