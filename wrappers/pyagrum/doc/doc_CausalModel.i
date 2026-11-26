/****************************************************************************
 *   This file is part of the aGrUM/pyAgrum library.                        *
 *                                                                          *
 *   Copyright (c) 2005-2026 by                                             *
 *       - Pierre-Henri WUILLEMIN(_at_LIP6)                                 *
 *       - Christophe GONZALES(_at_AMU)                                     *
 *                                                                          *
 *   The aGrUM/pyAgrum library is free software; you can redistribute it    *
 *   and/or modify it under the terms of either :                           *
 *                                                                          *
 *    - the GNU Lesser General Public License as published by               *
 *      the Free Software Foundation, either version 3 of the License,      *
 *      or (at your option) any later version,                              *
 *    - the MIT license (MIT),                                              *
 *    - or both in dual license, as here.                                   *
 *                                                                          *
 *   (see https://agrum.gitlab.io/articles/dual-licenses-lgplv3mit.html)    *
 *                                                                          *
 *   This aGrUM/pyAgrum library is distributed in the hope that it will be  *
 *   useful, but WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,          *
 *   INCLUDING BUT NOT LIMITED TO THE WARRANTIES MERCHANTABILITY or FITNESS *
 *   FOR A PARTICULAR PURPOSE  AND NONINFRINGEMENT. IN NO EVENT SHALL THE   *
 *   AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER *
 *   LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE,        *
 *   ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR  *
 *   OTHER DEALINGS IN THE SOFTWARE.                                        *
 *                                                                          *
 *   See LICENCES for more details.                                         *
 *                                                                          *
 *   SPDX-FileCopyrightText: Copyright 2005-2026                            *
 *       - Pierre-Henri WUILLEMIN(_at_LIP6)                                 *
 *       - Christophe GONZALES(_at_AMU)                                     *
 *   SPDX-License-Identifier: LGPL-3.0-or-later OR MIT                      *
 *                                                                          *
 *   Contact  : info_at_agrum_dot_org                                       *
 *   homepage : http://agrum.gitlab.io                                      *
 *   gitlab   : https://gitlab.com/agrumery/agrum                           *
 *                                                                          *
 ****************************************************************************/


%feature("docstring") gum::CausalModel
"
A causal model pairing a causal DAG with an optional observational Bayesian network.

A CausalModel can be built either from a full BayesNet (CPTs available, the classic
use case) or from a plain named DAG (structure only, no CPTs -- see the third
constructor form below and :func:`hasObservationalBN`). It adds latent (hidden)
variables that represent unobserved common causes between observed variables.
The causal DAG includes both observed and latent nodes; when built from a BayesNet,
the observational BN contains only the observed ones.

Every structural operation (backdoor/frontdoor, existsArc, toDot, inducedCausalSubModel,
do-calculus identification via :func:`pyagrum.causalImpact`) works in both cases.
Anything that needs actual conditional probabilities (:meth:`observationalBN`,
:meth:`variable`, evaluating a :class:`pyagrum.CausalImpact`, :func:`pyagrum.counterfactual`)
raises :class:`pyagrum.OperationNotAllowed` when the model has no BayesNet.

CausalModel(bn) -> CausalModel
    Parameters:
        - **bn** (`pyagrum.BayesNet`) -- the observational Bayesian network.

CausalModel(bn, latents, assumeNonSpurious=False) -> CausalModel
    Parameters:
        - **bn** (`pyagrum.BayesNet`) -- the observational Bayesian network.
        - **latents** (*list of (str, list of str)*) -- description of latent
          variables. Each entry is a pair ``(name, children)`` where ``name``
          is the latent variable name and ``children`` is the list of observed
          variable names it affects.
        - **assumeNonSpurious** (*bool*) -- if True, existing arcs between the children
          of each latent variable are preserved. Default is False (arcs between
          affected children are removed as they are assumed to be explained by
          the latent confounder).

CausalModel(dag, latents=None, assumeNonSpurious=False) -> CausalModel
    Build a causal model from a plain (named) DAG, without any BayesNet.

    Parameters:
        - **dag** (`pyagrum.DAG`) -- a named DAG (every node must have a name).
        - **latents** (*list of (str, list of str)*, optional) -- same format as above.
        - **assumeNonSpurious** (*bool*) -- same meaning as above.

    :func:`hasObservationalBN` returns False on the resulting model.

CausalModel(cm, bn) -> CausalModel
    Build a causal model with the structure of ``cm`` (causal DAG, latent variables, spurious arcs)
    and the parameters of ``bn``, for instance parameters learned from data.

    Parameters:
        - **cm** (`pyagrum.CausalModel`) -- the causal model giving the structure (it may have no
          BayesNet).
        - **bn** (`pyagrum.BayesNet`) -- the new observational Bayesian network. Its DAG (node ids,
          names and arcs) must be the observed DAG of ``cm``, otherwise `pyagrum.InvalidArgument` is
          raised.
"

%feature("docstring") gum::CausalModel::addLatentVariable
"
Add a latent (hidden) variable to the causal model.

The latent variable is added as a common cause of the specified children.
By default, any existing arc between two affected children is removed, as
it is assumed to be explained by the new latent confounder.

Parameters
----------
name : str
    Name of the new latent variable.
children : list of str
    Names of the observed variables that are children of this latent variable.
assumeNonSpurious : bool, optional
    If True, preserve existing arcs between the specified children.
    Default is False.
"

%feature("docstring") gum::CausalModel::existsArc
"
Check whether an arc exists in the causal DAG.

Parameters
----------
x : int or str
    Tail of the arc (NodeId or variable name).
y : int or str
    Head of the arc (NodeId or variable name).

Returns
-------
bool
    True if the arc x→y exists in the causal DAG.
"

%feature("docstring") gum::CausalModel::assumeSpurious
"
Mark an arc of the observational Bayesian network as spurious.

A spurious arc x→y means the observed correlation between x and y is believed
to be explained by a latent common cause rather than a direct causal effect:
the arc stays in the observational Bayesian network and is removed from the
causal DAG.

Parameters
----------
x : int or str
    Tail of the arc (NodeId or variable name).
y : int or str
    Head of the arc (NodeId or variable name).

Raises
------
pyagrum.InvalidArgument
    If the arc x→y is not in the observational Bayesian network.
"

%feature("docstring") gum::CausalModel::assumeNonSpurious
"
Mark an arc of the observational Bayesian network as non-spurious (a genuine
causal effect): the arc is added to the causal DAG if it is not there.

Parameters
----------
x : int or str
    Tail of the arc (NodeId or variable name).
y : int or str
    Head of the arc (NodeId or variable name).

Raises
------
pyagrum.InvalidArgument
    If the arc x→y is not in the observational Bayesian network.
"

%feature("docstring") gum::CausalModel::isAssumedSpurious
"
Check whether the arc x→y is assumed spurious.

Parameters
----------
x : int or str
    Tail of the arc (NodeId or variable name).
y : int or str
    Head of the arc (NodeId or variable name).

Returns
-------
bool
    True if the arc x→y is in the observational Bayesian network and not in the
    causal DAG.
"

%feature("docstring") gum::CausalModel::backDoor
"
Find a backdoor adjustment set between cause and effect.

Returns a smallest valid backdoor adjustment set (ties broken by the node ids,
as `pyagrum.DoorCriteria.firstBackdoor`). A backdoor set Z
blocks all spurious (non-causal) paths between cause and effect while
leaving all directed causal paths open, enabling estimation of the causal
effect P(effect | do(cause)) via standard conditioning on Z.

Parameters
----------
cause : int or str
    The treatment variable (NodeId or variable name).
effect : int or str
    The outcome variable (NodeId or variable name).

Returns
-------
set of int or None
    A valid backdoor adjustment set as NodeIds, or ``None`` if no backdoor set
    exists. Note: an empty set is a *valid* backdoor (returned when X has no
    back-door paths); ``None`` means the causal effect cannot be identified via
    the backdoor criterion.

See Also
--------
pyagrum.DoorCriteria.enumerateBackdoorSets : enumerate all valid sets.
"

%feature("docstring") gum::CausalModel::frontDoor
"
Find a frontdoor adjustment set between cause and effect.

Returns a smallest valid frontdoor adjustment set (ties broken by the node ids,
as `pyagrum.DoorCriteria.firstFrontdoor`). A frontdoor set Z
intercepts all directed paths from cause to effect and enables estimation of
P(effect | do(cause)) even in the presence of unobserved confounders.

Parameters
----------
cause : int or str
    The treatment variable (NodeId or variable name).
effect : int or str
    The outcome variable (NodeId or variable name).

Returns
-------
set of int or None
    A valid frontdoor adjustment set as NodeIds, or ``None`` if no frontdoor
    set exists. Note: an empty set is a *valid* frontdoor in degenerate cases;
    ``None`` means the causal effect cannot be identified via the frontdoor
    criterion.

See Also
--------
pyagrum.DoorCriteria.enumerateFrontdoorSets : enumerate all valid sets.
"

%feature("docstring") gum::CausalModel::hasObservationalBN
"
Whether this model was built from a BayesNet (CPTs available).

Returns
-------
bool
    True if the model has an observational BayesNet (built with a BayesNet
    constructor); False if it was built from a plain DAG.

See Also
--------
pyagrum.CausalModel.observationalBN : raises if this is False.
"

%feature("docstring") gum::CausalModel::observationalBN
"
Return the observational Bayesian network underlying the causal model.

Warnings
--------
Do not use this BN for causal inference. It represents the observational
distribution only. Use :func:`pyagrum.causalImpact` for
interventional queries.

Returns
-------
pyagrum.BayesNet
    The observational BN (observed variables only).

Raises
------
pyagrum.OperationNotAllowed
    If the model has no observational BayesNet (built from a DAG) -- see
    :meth:`hasObservationalBN`.
"

%feature("docstring") gum::CausalModel::causalDAG
"
Return the full causal DAG, including latent variables.

Returns
-------
pyagrum.DAG
    The causal DAG (observed + latent nodes).
"

%feature("docstring") gum::CausalModel::names
"
Return the names of all variables in the causal model (observed and latent).

Returns
-------
set of str
    The set of all variable names.
"

%feature("docstring") gum::CausalModel::idFromName
"
Return the NodeId of a variable by name.

Parameters
----------
name : str
    The variable name.

Returns
-------
int
    The NodeId of the variable.

Raises
------
pyagrum.NotFound
    If no variable with that name exists in the causal model.
"

%feature("docstring") gum::CausalModel::nameFromId
"
Return the name of a variable by NodeId.

Parameters
----------
id : int
    The NodeId of the variable.

Returns
-------
str
    The variable name.

Raises
------
pyagrum.NotFound
    If no variable with that NodeId exists in the causal model.
"

%feature("docstring") gum::CausalModel::latentVariablesIds
"
Return the NodeIds of all latent (hidden) variables in the causal model.

Returns
-------
set of int
    NodeIds of latent variables.
"

%feature("docstring") gum::CausalModel::latentVariablesNames
"
Return the names of all latent (hidden) variables in the causal model.

Returns
-------
set of str
    Names of latent variables.
"

%feature("docstring") gum::CausalModel::parents
"
Return the parents of a variable in the causal DAG.

Parameters
----------
x : int or str
    The variable (NodeId or name).

Returns
-------
set of int
    NodeIds of the variable's parents in the causal DAG.
"

%feature("docstring") gum::CausalModel::children
"
Return the children of a variable in the causal DAG.

Parameters
----------
x : int or str
    The variable (NodeId or name).

Returns
-------
set of int
    NodeIds of the variable's children in the causal DAG.
"

%feature("docstring") gum::CausalModel::connectedComponents
"
Return the weakly connected components of the causal DAG (treating arcs as undirected).

Each node is mapped to the index of its component: 0, 1, ..., (number of components - 1), numbered in the order
in which the components are found.

Returns
-------
dict[int, int]
    mapping node id → index of its component

See Also
--------
connectedComponentsList : returns a dict[int, set[int]] grouping nodes by component
connectedComponentsCount : returns the number of components
"

%feature("docstring") gum::CausalModel::inducedCausalSubModel
"
Return the causal sub-model induced by a subset of observed nodes.

The sub-model is restricted to the specified nodes, preserving the relevant
portion of the causal DAG and latent structure.

Parameters
----------
cm : pyagrum.CausalModel
    The original causal model.
subset : set of int
    NodeIds of the observed variables to keep.

Returns
-------
pyagrum.CausalModel
    The induced causal sub-model.
"

%feature("docstring") gum::CausalModel::toDot
"
Return a Graphviz dot string representing the causal model.

The look is the one of the section ``causal`` of `pyagrum.config`: observed nodes
(``nodeBgColor``, ``nodeFgColor``), latent nodes (``latentBgColor``, ``latentFgColor``), whose
names are hidden unless ``showLatentNames`` is True, and the color of the arcs (``dot.arcColor``).

Parameters
----------
options : pyagrum.DotOptions, optional
    what is given to the drawing beyond the look of `pyagrum.config` (size, label, colors of some
    nodes, width of some arcs...).
SHOW_LATENT_NAMES : bool, optional
    Deprecated: use ``pyagrum.config['causal', 'showLatentNames']``.
    If True, display the names of latent nodes in the graph.
NODE_BG : str, optional
    Deprecated: use ``pyagrum.config['causal', 'nodeBgColor']``.
    Background colour for all the nodes (hex or CSS colour name).
NODE_FG : str, optional
    Deprecated: use ``pyagrum.config['causal', 'nodeFgColor']``.
    Text colour for all the nodes.
EDGE_COL : str, optional
    Deprecated: use ``pyagrum.config['dot', 'arcColor']``.
    Edge colour.

Returns
-------
str
    A dot-format string representation of the causal model.
"

%feature("docstring") gum::CausalModel::variable
"
Return the variable with the given id or name (observed variables only).

Parameters
----------
id_or_name : int | str
    the node id or name of the variable

Returns
-------
pyagrum.DiscreteVariable
    the discrete variable

Raises
------
pyagrum.NotFound
    if the id or name does not correspond to an observed variable in the model
pyagrum.OperationNotAllowed
    if the model has no observational BayesNet (built from a DAG).
"
