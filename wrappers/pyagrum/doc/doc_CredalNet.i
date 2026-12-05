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

CredalNet(src_min_num,src_max_den) -> CredalNet

Parameters
----------
src_min_num : str or pyagrum.BayesNet
            The path to a BayesNet or the BN itself which contains lower probabilities.
src_max_den : str or pyagrum.BayesNet
            The (optional) path to a BayesNet or the BN itself which contains upper probabilities.

Raises
------
pyagrum.FatalError
  If a file has errors (syntax...): the message gives the errors of the BIF reader.
"

%feature("docstring") gum::credal::CredalNet::addArc
"
Adds an arc between two nodes

Parameters
----------
tail :
    the id of the tail node
head : int
    the id of the head node

Raises
------
pyagrum.InvalidDirectedCircle
    If any (directed) cycle is created by this arc
pyagrum.InvalidNode
    If head or tail does not belong to the graph nodes
pyagrum.DuplicateElement
    If one of the arc already exists
"

%feature("docstring") gum::credal::CredalNet::addNodeWithId
"
Adds a discrete node into the network.

Parameters
----------
name : str
    The name of the discrete variable to be added
card : int
    The cardinality of the variable

Returns
-------
int
    the id of the variable in the network

Raises
------
pyagrum.DuplicateLabel
    If a node with the label already exists.
"

%feature("docstring") gum::credal::CredalNet::approximatedBinarization
"
Approximate binarization.

Each bit has a lower and upper probability which is the lowest - resp. highest - over all vertices of the credal set. Enlarge the original credal sets and may induce huge imprecision.

Warnings
--------
Enlarge the original credal sets and therefore induce huge imprecision by propagation. Not recommended, use `pyagrum.CNMonteCarloSampling` instead.
"

%feature("docstring") gum::credal::CredalNet::bnToCredal
"
Perturbates the BayesNet provided as input for this CredalNet by generating intervals instead of point probabilities and then computes each vertex of each credal set.

Parameters
----------
beta : float
    The beta used to perturbate the network
oneNet : bool
    used as a flag. Set to True if one BayesNet if provided with counts, to False if two BayesNet are provided; one with probabilities (the lower net) and one with denominators over the first modalities (the upper net)
keepZeroes : bool
    used as a flag as whether or not - respectively True or False - we keep zeroes as zeroes. Default is False, i.e. zeroes are not kept
"

%feature("docstring") gum::credal::CredalNet::computeBinaryCPTMinMax
"
Used with binary networks to speed-up L2U inference.

Store the lower and upper probabilities of each node X over the 'True' modality.
"

%feature("docstring") gum::credal::CredalNet::credalNet_currentCpt
"
The credal sets of the nodes, up to date (after ``bnToCredal`` or ``intervalToCredal``...).

Returns
-------
dict[int, list[list[list[float]]]]
    for each node id, for each instantiation of its parents (by index), the vertices of its credal set (one list of
    probabilities per vertex)
"

%feature("docstring") gum::credal::CredalNet::credalNet_srcCpt
"
The credal sets of the nodes, as given when the credal net was built or set.

Returns
-------
dict[int, list[list[list[float]]]]
    for each node id, for each instantiation of its parents (by index), the vertices of its credal set (one list of
    probabilities per vertex)
"

%feature("docstring") gum::credal::CredalNet::currentNodeType
"
Parameters
----------
id : int
    the id of the node

Returns
-------
int
    the type of the node, one of ``CredalNet.NodeType_Precise`` (a single distribution for each configuration of
    the parents), ``CredalNet.NodeType_Vacuous`` (the credal sets contain every distribution),
    ``CredalNet.NodeType_Credal`` (any other credal set) and ``CredalNet.NodeType_Indic`` (indicator node added by
    the binarization), in the binarized network if any, in the original network otherwise.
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

%feature("docstring") gum::credal::CredalNet::current_bn
"
Returns
-------
pyagrum.BayesNet
    the current Bayesian network (the binarized one if any, the original one otherwise), used for its graph only:
    its CPTs do not matter.
"

%feature("docstring") gum::credal::CredalNet::domainSize
"
Parameters
----------
id : int
    The id of the node

Returns
-------
int
    The cardinality of the node
"

%feature("docstring") gum::credal::CredalNet::epsilonMax
"
Returns
-------
float
    a constant reference to the highest perturbation of the BayesNet provided as input for this CredalNet.
"

%feature("docstring") gum::credal::CredalNet::epsilonMean
"
Returns
-------
float
    a constant reference to the average perturbation of the BayesNet provided as input for this CredalNet.
"

%feature("docstring") gum::credal::CredalNet::epsilonMin
"
Returns
-------
float
    a constant reference to the lowest perturbation of the BayesNet provided as input for this CredalNet.
"

%feature("docstring") gum::credal::CredalNet::fillConstraint
"
Set the interval constraints of a credal set of a given node (from an instantiation index)

Parameters
----------
id : int | str
    The id or the name of the node
entry : int
    The index of the instantiation excluding the given node (only the parents are used to compute the index of the credal set)
ins : pyagrum.Instantiation
    The Instantiation
lower : list[float]
    The lower value for each probability in correct order
upper : list[float]
    The upper value for each probability in correct order

Warnings
--------
You need to call intervalToCredal when done filling all constraints.

Warnings
--------
DOES change the BayesNet (s) associated to this credal net !
"

%feature("docstring") gum::credal::CredalNet::fillConstraints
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

Warnings
--------
You need to call intervalToCredal when done filling all constraints.

Warnings
--------
DOES change the BayesNet (s) associated to this credal net !
"

%feature("docstring") gum::credal::CredalNet::get_binaryCPT_max
"
The upper probabilities of the value 1 of each binary node.

Returns
-------
list[list[float]]
    for each node, the upper probabilities P(X=1 | pa(X)=j), one per instantiation j of its parents (empty before the
    computation of the binary credal net)
"

%feature("docstring") gum::credal::CredalNet::get_binaryCPT_min
"
The lower probabilities of the value 1 of each binary node.

Returns
-------
list[list[float]]
    for each node, the lower probabilities P(X=1 | pa(X)=j), one per instantiation j of its parents (empty before the
    computation of the binary credal net)
"

%feature("docstring") gum::credal::CredalNet::hasComputedBinaryCPTMinMax
"
Returns
-------
bool
    True if ``computeBinaryCPTMinMax()`` has been called for this credal net (required by
    `pyagrum.CNLoopyPropagation`).
"

%feature("docstring") gum::credal::CredalNet::idmLearning
"
Learns parameters from a BayesNet storing counts of events.

Use this method when using a single BayesNet storing counts of events. IDM model if s > 0, standard point probability if s = 0 (default value if none precised).

Parameters
----------
s : int
    the IDM parameter.
keepZeroes : bool
    used as a flag as whether or not - respectively True or False - we keep zeroes as zeroes. Default is False, i.e. zeroes are not kept.
"

%feature("docstring") gum::credal::CredalNet::instantiation
"
Get an Instantiation from a node id, useful to fill the constraints of the network.

bnet accessors / shortcuts.

Parameters
----------
id : int
    the id of the node we want an instantiation from

Returns
-------
pyagrum.Instantiation
    the instantiation
"

%feature("docstring") gum::credal::CredalNet::intervalToCredal
"
Computes the vertices of each credal set according to their interval definition (uses lrs).

Use this method when using two BayesNet, one with lower probabilities and one with upper probabilities.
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

Does not compute the parameters but keeps the smoothed counts only. Call ``idmLearning`` to compute the probabilities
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
"

%feature("docstring") gum::credal::CredalNet::nodeType
"
Parameters
----------
id : int
    the id of the node

Returns
-------
int
    the type of the node in the original network, one of ``CredalNet.NodeType_Precise`` (a single distribution for
    each configuration of the parents), ``CredalNet.NodeType_Vacuous`` (the credal sets contain every distribution)
    and ``CredalNet.NodeType_Credal`` (any other credal set).
"

%feature("docstring") gum::credal::CredalNet::saveBNsMinMax
"
If this CredalNet was built over a perturbed BayesNet, one can save the intervals as two BayesNet.

to call after bnToCredal(GUM_SCALAR beta) save a BN with lower probabilities and a BN with upper ones

Parameters
----------
min_path : str
    the path to save the BayesNet which contains the lower probabilities of each node X.
max_path : str
    the path to save the BayesNet which contains the upper probabilities of each node X.
"

%feature("docstring") gum::credal::CredalNet::setCPT
"
Set the vertices of one credal set of a given node.

The credal set is selected either by its index or by an instantiation of the parents.

Parameters
----------
id : int
    the id of the node
entry : int
    the index of the instantiation of the parents (from 0 to K - 1, the node itself excluded)
ins : pyagrum.Instantiation
    an instantiation (only the parents matter to find the credal set)
cpt : list[list[float]]
    the vertices of the credal set: one list of probabilities (one per value of the node) per vertex

Warnings
--------
Does not change the BayesNet(s) associated to this credal net.
"

%feature("docstring") gum::credal::CredalNet::setCPTs
"
Set the vertices of the credal sets (all of the conditionals) of a given node.

Parameters
----------
id : int
    the id of the node
cpt : list[list[list[float]]]
    for each instantiation of the parents (by index), the vertices of its credal set (one list of probabilities per
    vertex)

Warnings
--------
Does not change the BayesNet(s) associated to this credal net.
"

%feature("docstring") gum::credal::CredalNet::src_bn
"
Returns
-------
pyagrum.BayesNet
    Returns a constant reference to the original BayesNet (used as a DAG, it's CPTs does not matter).
"

%feature("docstring") gum::credal::CredalNet<double>::hasComputedBinaryCPTMinMax
"
Check whether the binary CPT min/max values have been computed.

Returns
-------
bool
    True if binary CPT min/max have been computed (via the dedicated computation method)
"
