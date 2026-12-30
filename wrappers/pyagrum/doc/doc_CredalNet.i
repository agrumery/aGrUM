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







%feature("docstring") gum::credal::CredalNet
"
Constructor used to create a CredalNet (step by step or with two BayesNet)

CredalNet() -> CredalNet
    default constructor

CredalNet(cn) -> CredalNet
    copy constructor (a credal network built around a Bayes net: `pyagrum.credalNetFromBN`)

CredalNet(src_min_num,src_max_den) -> CredalNet

Parameters
----------
src_min_num : str or pyagrum.BayesNet
            The path to a BayesNet or the BN itself which contains lower probabilities.
src_max_den : str or pyagrum.BayesNet
            The (optional) path to a BayesNet or the BN itself which contains upper probabilities.

Notes
-----
A file is read according to its extension (case ignored): ``.bif``, ``.jgum`` (GUM text format) or ``.bgum``
(GUM binary format).

The two networks must have the same variables (same names, same labels in the same order) with the same parents. They are
matched by the names of the variables: the order of the nodes and of the parents does not matter.

Raises
------
pyagrum.InvalidArgument
  If the extension of a file is not bif, jgum or bgum, or if the two networks do not have the same variables, labels
  and parents.
pyagrum.FatalError
  If a file has errors (syntax...): the message gives the errors of its reader.
"

%feature("docstring") gum::credal::CredalNet::addArc
"
Adds an arc between two nodes

Parameters
----------
tail : int | str
    the id or the name of the tail node
head : int | str
    the id or the name of the head node (both given by an id, or both by a name)

Raises
------
pyagrum.InvalidDirectedCycle
    If any (directed) cycle is created by this arc
pyagrum.InvalidNode
    If head or tail does not belong to the graph nodes
pyagrum.NotFound
    If no variable has this name.
pyagrum.DuplicateElement
    If one of the arc already exists
"

%feature("docstring") gum::credal::CredalNet::contaminate
"
Perturbates the BayesNet provided as input for this CredalNet by generating intervals instead of point probabilities and then computes each vertex of each credal set.

For each configuration of the parents, observed N times, each probability p becomes the interval [(1 - eps) p, (1 - eps) p + eps]
with eps = beta ** ln(N + 1): the more cases, the less imprecision. ``beta`` is not the imprecision itself.

N must be a number of cases. Without counts (the same Bayesian network of probabilities given twice, or alone), N is read in
the probabilities and eps has no meaning: use `pyagrum.credalNetFromBN` and its argument ``contamination`` instead.

Parameters
----------
beta : float
    The beta used to perturbate the network, in [0, 1]
oneNet : bool
    True if the CredalNet was built from one Bayesian network of counts, False if it was built from two Bayesian networks: the
    probabilities, then the numbers of cases (N is read at the first value of the variable, for each configuration of the parents)
keepZeroes : bool
    used as a flag as whether or not - respectively True or False - we keep zeroes as zeroes. Default is False, i.e. zeroes are not kept

Raises
------
pyagrum.InvalidArgument
    If beta is not in [0, 1].
pyagrum.CPTError
    If a row of the Bayesian network does not sum to one (``oneNet`` False). Nothing is changed when an error is raised.
"

%feature("docstring") gum::credal::CredalNet::srcCredalSets
"
The credal sets of the nodes, as given when the credal net was built or set.

The list of vertices of a credal set is empty if its intervals contain no distribution, for instance if it was never
given: `pyagrum.CredalNet.checkCredalSets` raises an exception in this case.

Returns
-------
dict[int, list[list[list[float]]]]
    for each node id, for each instantiation of its parents (by index), the vertices of its credal set (one list of
    probabilities per vertex)
"

%feature("docstring") gum::credal::CredalNet::verticesToString
"
The vertices of the credal sets of every configuration of the parents of every variable, one configuration per
line (``str`` of a credal network is only a summary).

Returns
-------
str
    the vertices of the credal sets of the credal network
"

%feature("docstring") gum::credal::CredalNet::toDot
"
Parameters
----------
options : pyagrum.DotOptions, optional
    what is given to the drawing beyond the look of `pyagrum.config` (section ``credalnet``):
    size, label, colors of some nodes, width of some arcs...

Returns
-------
str
    a friendly display of the graph of the credal network in DOT format (the nodes are heptagons)
"

%feature("docstring") gum::credal::CredalNet::fromBNWithMargin
"
Create a credal network around a Bayes net: each probability p of its CPTs becomes the interval
[max(0, p - delta), min(1, p + delta)]. The credal sets are computed. See also `pyagrum.credalNetFromBN`.

Parameters
----------
bn : pyagrum.BayesNet
    the Bayes net
delta : float
    the margin, in [0, 1]

Returns
-------
pyagrum.CredalNet
    the credal network

Raises
------
pyagrum.InvalidArgument
    If delta is not in [0, 1].
"

%feature("docstring") gum::credal::CredalNet::fromBNWithContamination
"
Create the epsilon-contamination of a Bayes net: each distribution P of its CPTs becomes the set of the
(1 - epsilon) P + epsilon Q for any distribution Q, i.e. each probability p becomes the interval
[(1 - epsilon) p, (1 - epsilon) p + epsilon]. The credal sets are computed. See also `pyagrum.credalNetFromBN`.

Parameters
----------
bn : pyagrum.BayesNet
    the Bayes net
epsilon : float
    the contamination, in [0, 1]

Returns
-------
pyagrum.CredalNet
    the credal network

Raises
------
pyagrum.InvalidArgument
    If epsilon is not in [0, 1].
"

%feature("docstring") gum::credal::CredalNet::size
"
Returns
-------
int
    the number of variables of the credal network (those of ``srcBN()``).
"

%feature("docstring") gum::credal::CredalNet::nodes
"
Returns
-------
set[int]
    the node ids of the variables of the credal network (those of ``srcBN()``).
"

%feature("docstring") gum::credal::CredalNet::names
"
Returns
-------
set[str]
    the names of the variables of the credal network (those of ``srcBN()``).
"

%feature("docstring") gum::credal::CredalNet::variable
"
Parameters
----------
id : int
    the node id of the variable.
name : str
    the name of the variable.

Returns
-------
pyagrum.DiscreteVariable
    the variable of the credal network (of ``srcBN()``).

Raises
------
pyagrum.NotFound
    If the variable does not belong to the credal network.
"

%feature("docstring") gum::credal::CredalNet::idFromName
"
Parameters
----------
name : str
    the name of a variable.

Returns
-------
int
    the node id of the variable (in ``srcBN()``).

Raises
------
pyagrum.NotFound
    If no variable of the credal network has this name.
"

%feature("docstring") gum::credal::CredalNet::exists
"
Parameters
----------
id : int
    a node id.
name : str
    a name of variable.

Returns
-------
bool
    True if the credal network (``srcBN()``) has this node or a variable with this name.
"

%feature("docstring") gum::credal::CredalNet::domainSize
"
Parameters
----------
id : int | str
    The id or the name of the node

Returns
-------
int
    The cardinality of the node

Raises
------
pyagrum.NotFound
    If no variable has this name.
"

%feature("docstring") gum::credal::CredalNet::perturbationMax
"
Returns
-------
float
    a constant reference to the highest perturbation of the BayesNet provided as input for this CredalNet.
"

%feature("docstring") gum::credal::CredalNet::perturbationMean
"
Returns
-------
float
    a constant reference to the average perturbation of the BayesNet provided as input for this CredalNet.
"

%feature("docstring") gum::credal::CredalNet::perturbationMin
"
Returns
-------
float
    a constant reference to the lowest perturbation of the BayesNet provided as input for this CredalNet.
"

%feature("docstring") gum::credal::CredalNet::setInterval
"
Set the interval constraints of a credal set of a given node

Parameters
----------
id : int | str
    The id or the name of the node
entry : int | pyagrum.Instantiation | dict[str, int | str]
    the index of the instantiation of the parents (from 0 to K - 1, the node itself excluded), an instantiation
    of the node and its parents (the value of the node is ignored), or the values of the parents
    (``{name: label or index}``, every parent given)
lower : list[float]
    The lower value for each probability in correct order
upper : list[float]
    The upper value for each probability in correct order

Raises
------
pyagrum.CPTError
    If a lower bound is greater than its upper bound.
pyagrum.InvalidArgument
    If the intervals of a credal set contain no probability distribution, if a bound is NaN, or if ``entry`` is a
    dict which does not give exactly the parents.
pyagrum.NotFound
    If no variable has this name (the node, or a key of ``entry``).
pyagrum.OutOfBounds
    If ``entry`` is an index which is not between 0 and K - 1.
pyagrum.OperationNotAllowed
    If ``entry`` is an instantiation whose variables are not exactly the node and its parents.
pyagrum.SizeError
    If there is not one lower and one upper bound per value of the node.

Notes
-----
A bound outside [0, 1] is brought back into [0, 1]: the credal set is the same.

Warnings
--------
DOES change the BayesNet (s) associated to this credal net !
"

%feature("docstring") gum::credal::CredalNet::setAllIntervals
"
Set the interval constraints of the credal sets of a given node (all instantiations)

Parameters
----------
id : int | str
    The id or the name of the node
lower : list[float]
    The lower value for each probability in correct order
upper : list[float]
    The upper value for each probability in correct order

Raises
------
pyagrum.CPTError
    If a lower bound is greater than its upper bound.
pyagrum.InvalidArgument
    If the intervals of a credal set contain no probability distribution, or if a bound is NaN.
pyagrum.NotFound
    If no variable has this name.
pyagrum.SizeError
    If there is not one lower and one upper bound per value of the CPT.

Notes
-----
A bound outside [0, 1] is brought back into [0, 1]: the credal set is the same.

Warnings
--------
DOES change the BayesNet (s) associated to this credal net !
"

%feature("docstring") gum::credal::CredalNet::learnImpreciseDirichletModel
"
Learns parameters from a BayesNet storing counts of events.

Use this method when using a single BayesNet storing counts of events. IDM model if s > 0, standard point probability if s = 0 (default value if none precised).

Parameters
----------
s : int
    the IDM parameter.
keepZeroes : bool
    used as a flag as whether or not - respectively True or False - we keep zeroes as zeroes. Default is False, i.e. zeroes are not kept.

Raises
------
pyagrum.InvalidArgument
    If a row has no count (with s = 0, or keepZeroes): its probabilities are not defined. Nothing is changed when an
    error is raised.
"

%feature("docstring") gum::credal::CredalNet::cptInstantiation
"
Get an Instantiation of the CPT of a node, useful to fill the constraints of the network.

bnet accessors / shortcuts.

Parameters
----------
id : int | str
    the id or the name of the node we want an instantiation from

Returns
-------
pyagrum.Instantiation
    the instantiation

Raises
------
pyagrum.NotFound
    If no variable has this name.
"

%feature("docstring") gum::credal::CredalNet::checkCredalSets
"
Check that every credal set contains a probability distribution.

The vertices of a credal set given by intervals are computed when they are needed; a credal set whose intervals
contain no distribution has none. The construction of an inference checks the credal sets.

Raises
------
pyagrum.CPTError
    If a lower bound is greater than its upper bound.
pyagrum.InvalidArgument
    If the intervals of a credal set contain no probability distribution, or if a bound is NaN.

Notes
-----
A bound outside [0, 1] is brought back into [0, 1]: the credal set is the same.
"

%feature("docstring") gum::credal::CredalNet::credalSetSpecification
"
How a credal set of a node was given; its vertices are deduced from it.

Parameters
----------
node : int | str
    the id or the name of the node
entry : int | pyagrum.Instantiation | dict[str, int | str]
    the index of the instantiation of the parents (from 0 to K - 1, the node itself excluded), an instantiation
    of the node and its parents (the value of the node is ignored), or the values of the parents
    (``{name: label or index}``, every parent given)

Returns
-------
int
    one of ``CredalNet.CredalSetSpecification_Vertices`` (`pyagrum.CredalNet.setVertices`,
    `pyagrum.CredalNet.setAllVertices`), ``CredalNet.CredalSetSpecification_Intervals`` (the constructors,
    `pyagrum.CredalNet.setInterval`, `pyagrum.CredalNet.setAllIntervals`, `pyagrum.CredalNet.contaminate`,
    `pyagrum.CredalNet.learnImpreciseDirichletModel`) and ``CredalNet.CredalSetSpecification_LinearConstraints``
    (`pyagrum.CredalNet.setLinearConstraints`)

Raises
------
pyagrum.NotFound
    If no variable has this name (the node, or a key of ``entry``).
pyagrum.InvalidArgument
    If ``entry`` is a dict which does not give exactly the parents.
pyagrum.OutOfBounds
    If ``entry`` is an index which is not between 0 and K - 1.
pyagrum.OperationNotAllowed
    If ``entry`` is an instantiation whose variables are not exactly the node and its parents.
"

%feature("docstring") gum::credal::CredalNet::linearConstraintsToString
"
The linear constraints of a credal set, written with the labels of the variable.

The text of each constraint is accepted by `pyagrum.CredalNet.setLinearConstraints`: the terms with a negative
coefficient go to the other side, two constraints bounding the same expression are chained
(``0.1 <= P(low) <= 0.5``), a label which is not a Python name is quoted (``P(\"very high\")``).

Parameters
----------
node : int | str
    the id or the name of the node
entry : int | pyagrum.Instantiation | dict[str, int | str]
    the index of the instantiation of the parents (from 0 to K - 1, the node itself excluded), an instantiation
    of the node and its parents (the value of the node is ignored), or the values of the parents
    (``{name: label or index}``, every parent given)

Returns
-------
tuple[str, ...]
    one string per constraint

Raises
------
pyagrum.NotFound
    If no variable has this name (the node, or a key of ``entry``).
pyagrum.InvalidArgument
    If ``entry`` is a dict which does not give exactly the parents.
pyagrum.OutOfBounds
    If ``entry`` is an index which is not between 0 and K - 1.
pyagrum.OperationNotAllowed
    If this credal set is not given by linear constraints, or if ``entry`` is an instantiation whose variables are not
    exactly the node and its parents.
"

%feature("docstring") gum::credal::CredalNet::isSeparatelySpecified
"
Returns
-------
bool
    True if this CredalNet is separately and interval specified, False otherwise.
"

%feature("docstring") gum::credal::CredalNet::lagrangeNormalization
"
Laplace smoothing of the counts of a BayesNet storing counts of events, such that no probability is 0.

Use this method when using a single BayesNet storing counts of events: for each configuration of the parents where a
count is 0, 1 is added to all the counts of the configuration (the other configurations are unchanged). This call is
irreversible and modifies the counts stored by the original network.

Does not compute the parameters but keeps the smoothed counts only. Call ``learnImpreciseDirichletModel`` to compute the probabilities
(with any parameter value).

Raises
------
pyagrum.OperationNotAllowed
    If the network contains probabilities instead of counts.
"

%feature("docstring") gum::credal::CredalNet::addVariable
"
Parameters
----------
name : str
    the name of the new variable
card: int
    the domainSize of the new variable

Returns
-------
int
    the id of the new node

Raises
------
pyagrum.DuplicateLabel
    If a variable of the network already has this name.
pyagrum.InvalidArgument
    If the name is empty.
pyagrum.OperationNotAllowed
    If the variable has less than 2 values.
"

%feature("docstring") gum::credal::CredalNet::nodeType
"
Parameters
----------
id : int | str
    the id or the name of the node

Returns
-------
int
    the type of the node, one of ``CredalNet.NodeType_Precise`` (a single distribution for
    each configuration of the parents), ``CredalNet.NodeType_Vacuous`` (the credal sets contain every distribution)
    and ``CredalNet.NodeType_Credal`` (any other credal set).

Raises
------
pyagrum.NotFound
    If no variable has this name.
"

%feature("docstring") gum::credal::CredalNet::setVertices
"
Set the vertices of one credal set of a given node.

The credal set is selected by its index, by an instantiation or by the values of the parents.
The vertices already set for this credal set are replaced.

Parameters
----------
id : int | str
    the id or the name of the node
entry : int | pyagrum.Instantiation | dict[str, int | str]
    the index of the instantiation of the parents (from 0 to K - 1, the node itself excluded), an instantiation
    of the node and its parents (the value of the node is ignored), or the values of the parents
    (``{name: label or index}``, every parent given)
cpt : list[list[float]]
    the vertices of the credal set: one list of probabilities (one per value of the node) per vertex

Raises
------
pyagrum.NotFound
    If no variable has this name (the node, or a key of ``entry``).
pyagrum.InvalidArgument
    If ``entry`` is a dict which does not give exactly the parents.
pyagrum.CPTError
    If a vertex is not a probability distribution (a value outside [0, 1], or a sum different from 1).
pyagrum.OutOfBounds
    If ``entry`` is an index which is not between 0 and K - 1.
pyagrum.OperationNotAllowed
    If ``entry`` is an instantiation whose variables are not exactly the node and its parents.
pyagrum.SizeError
    If there is no vertex, or not one probability per value of the node in a vertex.

Warnings
--------
`pyagrum.CredalNet.minBN` and `pyagrum.CredalNet.maxBN` get the envelope of the vertices (the minimum and the
maximum of each probability), which contains more distributions than the credal set.
"

%feature("docstring") gum::credal::CredalNet::setAllVertices
"
Set the vertices of the credal sets (all of the conditionals) of a given node.

The vertices already set for this node are replaced.

Parameters
----------
id : int | str
    the id or the name of the node
cpt : list[list[list[float]]]
    for each instantiation of the parents (by index), the vertices of its credal set (one list of probabilities per
    vertex)

Raises
------
pyagrum.NotFound
    If no variable has this name.
pyagrum.CPTError
    If a vertex is not a probability distribution (a value outside [0, 1], or a sum different from 1).
pyagrum.SizeError
    If there is not one credal set per instantiation of the parents, with at least one vertex, and one probability per
    value of the node in each vertex.

Warnings
--------
`pyagrum.CredalNet.minBN` and `pyagrum.CredalNet.maxBN` get the envelope of the vertices (the minimum and the
maximum of each probability), which contains more distributions than the credal set.
"

%feature("docstring") gum::credal::CredalNet::srcBN
"
Returns
-------
pyagrum.BayesNet
    the original Bayesian network (its variables are those of the credal network), used for its graph only: its CPTs
    do not matter.
"

%feature("docstring") gum::credal::CredalNet::minBN
"
The lower probabilities of the credal sets, as a Bayesian network whose CPTs are not normalized: it can be saved by
the functions which save a Bayesian network (`pyagrum.saveBN`...).

A credal set given by intervals (`pyagrum.CredalNet.setInterval`, `pyagrum.CredalNet.setAllIntervals` or the
constructors) gives its lower bounds. A credal set given by its vertices (`pyagrum.CredalNet.setVertices`,
`pyagrum.CredalNet.setAllVertices`, `pyagrum.CredalNet.setLinearConstraints`) gives the minimum of each probability over its
vertices: the lower bound of its envelope, which contains more distributions than the credal set itself.

Returns
-------
pyagrum.BayesNet
    the Bayesian network of the lower probabilities
"

%feature("docstring") gum::credal::CredalNet::maxBN
"
The upper probabilities of the credal sets, as a Bayesian network whose CPTs are not normalized: it can be saved by
the functions which save a Bayesian network (`pyagrum.saveBN`...).

Same as `pyagrum.CredalNet.minBN` with the upper bounds (the maximum of each probability over the vertices for a
credal set given by its vertices).

Returns
-------
pyagrum.BayesNet
    the Bayesian network of the upper probabilities
"

%feature("docstring") gum::credal::CredalNet::loadGUM
"
Load a credal network from a jgum (JSON) or bgum (binary/msgpack) file: it replaces the credal network.

Parameters
----------
name : str
    the file's path (extension: ``.jgum`` for JSON, ``.bgum`` for binary)
binary : bool, optional
    True to read a bgum (msgpack) file, False to read a jgum (JSON) file. By default, the format is given by the
    extension (binary for an unknown extension).

Raises
------
pyagrum.InvalidArgument
    If binary contradicts the extension (``.jgum`` or ``.bgum``).
pyagrum.GumIOError
    If the file is not found.
pyagrum.FatalError
    If the content of the file is not valid: the credal network is then unchanged.

See Also
--------
:ref:`jgum-bgum-format` : complete format reference
"

%feature("docstring") gum::credal::CredalNet::loadGUMstring
"
Load a credal network from a jgum string: it replaces the credal network.

Parameters
----------
content : str
    a JSON string in jgum format

Raises
------
pyagrum.FatalError
    If the string is not valid jgum JSON or its type is not ``\"CN\"``: the credal network is then unchanged.

See Also
--------
:ref:`jgum-bgum-format` : complete format reference
"
