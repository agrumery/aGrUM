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
The purpose of this module is to provide tools for mapping a causal impact on its causal model in dot language in
order to be displayed/saved as image.
"""

from __future__ import annotations

import os
import sys
import warnings

import pydot as dot

import pyagrum
import pyagrum.lib.dotstyle as gds
from pyagrum.lib import proba_histogram


def _asSet(nodes: str | set[str] | None) -> set[str]:
  if nodes is None:
    return set()
  if isinstance(nodes, str):
    return {nodes}
  return set(nodes)


def _nodesByName(graph: dot.Dot) -> dict[str, dot.Node]:
  return {n.get_name().strip('"'): n for n in graph.get_nodes()}


def _setImage(node: dot.Node, filename: str, bgcol: str, fgcol: str) -> None:
  node.set("shape", "rectangle")
  node.set("image", f'"{filename}"')
  node.set("label", '""')
  node.set("fillcolor", f'"{bgcol}"')
  node.set("fontcolor", f'"{fgcol}"')
  node.set("color", '"#000000"')


def _setColors(node: dot.Node, bgcol: str, fgcol: str) -> None:
  node.set("fillcolor", f'"{bgcol}"')
  node.set("fontcolor", f'"{fgcol}"')


def _stacklevelOutsidePyagrum() -> int:
  # the stacklevel, for a warnings.warn in the caller of this function, of the first frame outside the package pyagrum
  # (the code of the user, whether it called causalImpact2dot or a function of pyagrum.lib.notebook)
  root = os.path.dirname(os.path.dirname(os.path.abspath(__file__))) + os.sep
  level, frame = 1, sys._getframe(1)
  while frame is not None and os.path.abspath(frame.f_code.co_filename).startswith(root):
    level += 1
    frame = frame.f_back
  return level


def _sliceFreeVariables(impact: pyagrum.Tensor, target: str, free: list[str], values: dict):
  # the impact for the value given in values (or else the first label) of each variable left free by the formula, with
  # a warning if it changes with this value; returns the sliced impact and the label of each free variable
  fixedAt = {}
  for name in free:
    var = impact.variable(name)
    value = values.get(name, 0)
    label = var.label(value) if isinstance(value, int) else value
    chosen = impact.extract({name: value})
    if any((impact.extract({name: i}) - chosen).abs().max() > 1e-9 for i in range(var.domainSize())):
      warnings.warn(
        f"causalImpact2dot: the impact on {target} changes with {name}, although the formula holds for every value of "
        f"{name} if the data follow the causal model: the data contradict the causal model ({name}={label} is shown)",
        UserWarning,
        stacklevel=_stacklevelOutsidePyagrum(),
      )
    impact = chosen
    fixedAt[name] = label
  return impact, fixedAt


def causalImpact2dot(
  cm: pyagrum.CausalModel,
  on: str | set[str],
  doing: str | set[str],
  knowing: str | set[str] | None = None,
  values: dict[str, str | int] | None = None,
  size: float | str | None = None,
) -> dot.Dot:
  """
  Create a pydot representation of a causal impact P(on | do(doing), knowing) drawn on its causal model.

  - the impacted variable shows the histogram of P(on | do(doing), knowing),
  - each variable under intervention shows its value (a Dirac histogram) with the colors of the keys
    ``causal.interventionBgColor`` and ``causal.interventionFgColor``,
  - each observed variable shows its value with the colors of an evidence (keys ``notebook.evidenceBgColor`` and
    ``notebook.evidenceFgColor``),
  - the other variables used by the formula of the do-calculus (adjustment set, mediators...) have the colors of the
    keys ``causal.formulaBgColor`` and ``causal.formulaFgColor``,
  - the other variables (latent ones included) keep the look of `pyagrum.CausalModel.toDot`.

  A formula may keep free a variable which is neither in ``on``, ``doing`` nor ``knowing`` (``z`` in the napkin
  w->z->x->y, w<->x, w<->y: P(y | do(x)) = P(y | do(x), do(z)) for every value of ``z``). The histogram of ``on`` is
  then computed for the value of this variable given in ``values``, or for its first label; the tooltip of its node
  gives this value.

  Parameters
  ----------
  cm : pyagrum.CausalModel
    the causal model
  on : str | set[str]
    the impacted variable (only one)
  doing : str | set[str]
    the variables under intervention
  knowing : str | set[str], optional
    the observed variables
  values : dict[str, str | int]
    the value (label, or index of the label) of each variable of ``doing`` and ``knowing``, and possibly of the
    variables left free by the formula
  size : float | str, optional
    the size of the rendered graph (the key ``causal.graphSize`` if None)

  Returns
  -------
  pydot.Dot
    the graph of the causal impact

  Raises
  ------
  pyagrum.InvalidArgument
    if ``on`` is not exactly one variable, or if ``values`` does not give a value to each variable of ``doing`` and
    ``knowing``, or gives a value to another variable which is not left free by the formula
  pyagrum.OutOfBounds
    if a value is an unknown label or an index out of the domain of its variable (`pyagrum.NotFound` for an unknown
    label of a range variable, as for the evidence)

  Warns
  -----
  UserWarning
    if the impact changes with the value of a variable left free by the formula: the formula holds for every value
    of this variable if the data follow the causal model (Verma constraint), so the data contradict the causal model.

  Warnings
  --------
  The images of the nodes are written in a temporary directory, removed when the returned graph is
  deleted: render the graph (or its dot text) while the graph is alive.
  """
  on = _asSet(on)
  doing = _asSet(doing)
  knowing = _asSet(knowing)
  values = {} if values is None else dict(values)

  if len(on) != 1:
    raise pyagrum.InvalidArgument(f"causalImpact2dot: exactly one impacted variable is needed (on={sorted(on)})")
  if not doing | knowing <= set(values) or on & set(values):
    raise pyagrum.InvalidArgument(
      "causalImpact2dot: values must give a value to each variable of doing and knowing, and none to on "
      f"(doing and knowing: {sorted(doing | knowing)}, values: {sorted(values)})"
    )

  bn = cm.observationalBN()
  query = {name: values[name] for name in doing | knowing}
  formula, impact, _ = pyagrum.causalImpact(cm, on=on, doing=doing, knowing=knowing, values=query)
  (target,) = on

  # the dimensions of the impact other than on: the variables left free by the formula
  free = [name for name in impact.names if name != target] if formula.isIdentified() else []
  if not set(values) - doing - knowing <= set(free):
    raise pyagrum.InvalidArgument(
      "causalImpact2dot: values gives a value to variables which are neither in doing, knowing nor left free by the "
      f"formula: {sorted(set(values) - doing - knowing - set(free))}"
    )
  fixedAt = {}
  if free:
    impact, fixedAt = _sliceFreeVariables(impact, target, free, values)

  temp_dir = gds.inferenceTemporaryDirectory()
  graph = gds.dotFromAgrum(cm.toDot())
  nodes = _nodesByName(graph)

  def dirac(name: str, bgcol: str, fgcol: str) -> None:
    p = pyagrum.Tensor().add(bn.variable(name)).fillWith(0)
    p[{name: values[name]}] = 1
    filename = gds.inferenceImageFilename(temp_dir, name)
    proba_histogram.saveFigProba(p, filename, bgcolor=bgcol)
    _setImage(nodes[name], filename, bgcol, fgcol)

  for name in doing:
    dirac(name, pyagrum.config["causal", "interventionBgColor"], gds.configFgColor("causal", "interventionFgColor"))
  for name in knowing:
    dirac(name, pyagrum.config["notebook", "evidenceBgColor"], pyagrum.config["notebook", "evidenceFgColor"])

  bgcol = pyagrum.config["notebook", "figureFaceColor"]
  if formula.isIdentified():
    filename = gds.inferenceImageFilename(temp_dir, target)
    proba_histogram.saveFigProba(impact, filename, bgcolor=bgcol)
    _setImage(nodes[target], filename, bgcol, gds.contrastFgColor(bgcol))
  else:
    _setColors(nodes[target], bgcol, gds.contrastFgColor(bgcol))
    nodes[target].set("tooltip", '"not identifiable"')

  for name in set(formula.formulaNames()) - on - doing - knowing:
    _setColors(nodes[name], pyagrum.config["causal", "formulaBgColor"], gds.configFgColor("causal", "formulaFgColor"))
  for name, label in fixedAt.items():
    tooltip = f"impact computed for {name}={label}".replace("\\", "\\\\").replace('"', '\\"')
    nodes[name].set("tooltip", f'"{tooltip}"')

  return gds.inferenceDotGraph(graph, size, temp_dir, sizeKey=("causal", "graphSize"))
