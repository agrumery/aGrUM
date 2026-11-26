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







%feature("docstring") gum::ShaferShenoyLIMIDInference
"
This inference solves the model as a LIMID (limited memory influence diagram), where a decision only knows its
parents. When a directed path goes through all the decisions (a classical influence diagram), the no-forgetting
assumption is made: each decision also knows what the previous decisions knew. Another order of the decisions can be
given by `pyagrum.ShaferShenoyLIMIDInference.addNoForgettingAssumption`.
"

%feature("docstring") gum::ShaferShenoyLIMIDInference::eraseAllEvidence
"
Removes all the evidence entered into the diagram.
"

%feature("docstring") gum::ShaferShenoyLIMIDInference::invalidateTensors
"
Tells the inference that the values of tensors of its model changed in place.

The inference is notified of the changes of the structure of its model and of the evidence, but not of the values
modified in place (for instance by ``diag.cpt('A').fillWith(...)``): it may keep results computed from the former
values. After this call, the next inference uses the current values.
"

%feature("docstring") gum::ShaferShenoyLIMIDInference::optimalDecision
"
Returns best choice for decision variable given in parameter ( based upon MEU criteria )

Parameters
----------
decisionId : int,str
    the id or name of the decision variable

Raises
------
  pyagrum.OperationNotAllowed
    If no inference have yet been made
pyagrum.InvalidNode
    If node given in parmaeter is not a decision node
"

%feature("docstring") gum::ShaferShenoyLIMIDInference::MEU
"
Returns maximum expected utility obtained from inference.

Raises
------
pyagrum.OperationNotAllowed
    If no inference have yet been made
"

%feature("docstring") gum::ShaferShenoyLIMIDInference::influenceDiagram
"
Returns a constant reference over the InfluenceDiagram on which this class work.

Returns
-------
pyagrum.InfluenceDiagram
    the InfluenceDiagram on which this class work
"

%feature("docstring") gum::ShaferShenoyLIMIDInference::insertEvidence
"
Insert new evidence in the graph.

Parameters
----------
evidenceList : list
    a list of tensors as evidences

Warnings
--------
If an evidence already w.r.t. a given node and a new evidence w.r.t. this node is onserted, the old evidence is removed

Raises
------
pyagrum.OperationNotAllowed
    If an evidence is over more than one variable
"


%feature("docstring") gum::ShaferShenoyLIMIDInference::makeInference
"
Makes the inference.
"


%feature("docstring") gum::ShaferShenoyLIMIDInference::addEvidence
"
Adds a new evidence on a node (might be soft or hard).

Parameters
----------
id : int
  a node Id
nodeName : int
  a node name
val :
  (int) a node value
val :
  (str) the label of the node value
vals : list
  a list of values

Raises
------
  pyagrum.InvalidArgument
    If the node already has an evidence
  pyagrum.InvalidArgument
    If val is not a value for the node
  pyagrum.InvalidArgument
    If the size of vals is different from the domain side of the node
  pyagrum.FatalError
    If vals is a vector of 0s
  pyagrum.UndefinedElement
    If the node does not belong to the Bayesian network
"


%feature("docstring") gum::ShaferShenoyLIMIDInference::chgEvidence
"
Change the value of an already existing evidence on a node (might be soft or hard).

Parameters
----------
id : int
  a node Id
nodeName : int
  a node name
val : int|str
  a node value or the label of the node value
vals : list of float
  a list of values

Raises
------
pyagrum.InvalidArgument
  If the node does not already have an evidence
pyagrum.InvalidArgument
  If val is not a value for the node
pyagrum.InvalidArgument
  If the size of vals is different from the domain side of the node
pyagrum.FatalError
  If vals is a vector of 0s
pyagrum.UndefinedElement
  If the node does not belong to the Bayesian network
"

%feature("docstring") gum::ShaferShenoyLIMIDInference::eraseAllEvidence
"
Remove all evidence.
"



%feature("docstring") gum::ShaferShenoyLIMIDInference::eraseEvidence
"
Remove the evidence, if any, corresponding to the node Id or name.

Parameters
----------
id : int
  a node Id
nodeName : int
  a node name

Raises
------
pyagrum.NotFound
  If the node does not belong to the Bayesian network
"


%feature("docstring") gum::ShaferShenoyLIMIDInference::hardEvidenceNodes
"
Returns
-------
set
  the set of nodes with hard evidence
"


%feature("docstring") gum::ShaferShenoyLIMIDInference::hasEvidence
"
Indicates whether a node has received evidence or, without argument, whether at least one node has.

Parameters
----------
id : int, optional
  a node Id
nodeName : str, optional
  a node name

Returns
-------
bool
  True if the node (or at least one node, without argument) has received evidence

Raises
------
pyagrum.NotFound
  If the node does not belong to the Bayesian network
"

%feature("docstring") gum::ShaferShenoyLIMIDInference::hasHardEvidence
"
Parameters
----------
id : int
  a node Id
nodeName : str
  a node name

Returns
-------
bool
  True if node has received a hard evidence

Raises
------
pyagrum.NotFound
  If the node does not belong to the Bayesian network
"

%feature("docstring") gum::ShaferShenoyLIMIDInference::hasSoftEvidence
"
Parameters
----------
id : int
  a node Id
nodeName : str
  a node name

Returns
-------
bool
  True if node has received a soft evidence

Raises
------
pyagrum.NotFound
  If the node does not belong to the Bayesian network
"


%feature("docstring") gum::ShaferShenoyLIMIDInference::isSolvable
"
Check whether the influence diagram is soluble: then the strategy found is optimal.

A diagram with the no-forgetting assumption (given, or made because the decisions are totally ordered) is soluble. For
a LIMID, the decisions must be orderable so that each one is extremal once the previous ones are solved (its utility
descendants are d-separated from the families of the remaining decisions given its own family). The inference refuses
a diagram that is not soluble.

Returns
-------
bool
  True if the influence diagram is soluble
"


%feature("docstring") gum::ShaferShenoyLIMIDInference::junctionTree
"
Returns
-------
pyagrum.CliqueGraph
  a copy of the current junction tree
"

%feature("docstring") gum::ShaferShenoyLIMIDInference::makeInference
"
Perform the heavy computations needed to compute the optimal decisions.
"

%feature("docstring") gum::ShaferShenoyLIMIDInference::makeInference
"
Perform the heavy computations needed to compute the optimal decisions.
"


%feature("docstring") gum::ShaferShenoyLIMIDInference::meanVar
"
Parameters
----------
id : int
  a node Id
nodeName : str
  a node name

Returns
-------
dict[str, float]
  a dictionary with the mean and variance of the node (after the inference)
"


%feature("docstring") gum::ShaferShenoyLIMIDInference::nbrEvidence
"
Returns
-------
int
  the number of evidence entered into the Bayesian network
"

%feature("docstring") gum::ShaferShenoyLIMIDInference::nbrHardEvidence
"
Returns
-------
int
  the number of hard evidence entered into the Bayesian network
"

%feature("docstring") gum::ShaferShenoyLIMIDInference::nbrSoftEvidence
"
Returns
-------
int
  the number of soft evidence entered into the Bayesian network
"

%feature("docstring") gum::ShaferShenoyLIMIDInference::posterior
"
Returns the posterior of a chance or a decision node (after optimisation).

Parameters
----------
var : int
  the node Id of the node for which we need a posterior probability
nodeName : str
  the node name of the node for which we need a posterior probability

Returns
-------
pyagrum.Tensor
  a const ref to the posterior probability of the node
"

%feature("docstring") gum::ShaferShenoyLIMIDInference::posteriorUtility
"
Returns the posterior utiliyt of a utility node (after optimisation) depending on decision nodes, if any.

Parameters
----------
var : int
  the node Id of the node for which we need a posterior probability
nodeName : str
  the node name of the node for which we need a posterior probability

Returns
-------
pyagrum.Tensor
  a const ref to the posterior utility of the utility node

"

%feature("docstring") gum::ShaferShenoyLIMIDInference::reducedGraph
"
Returns the DAG build to solve the influence diagram.

Returns
-------
pyagrum.DAG
  a copy of the reduced graph

"

%feature("docstring") gum::ShaferShenoyLIMIDInference::reducedLIMID
"
Returns the (reduced) LIMID build to solve the influence diagram.

Returns
-------
pyagrum.InfluenceDiagram
  a copy of the reduced influence Diagram (LIMID)

"

%feature("docstring") gum::ShaferShenoyLIMIDInference::addNoForgettingAssumption
"
Add a no-forgetting assumption for a list of decision variables.

The no-forgetting assumption means that each decision node has access to all variables observed before it in the decision order.

Parameters
----------
nodes : list[int | str]
    every decision node (id or name), in the order of the decisions

Raises
------
pyagrum.NotFound
    if a node is not in the influence diagram
pyagrum.GumTypeError
    if a node is not a decision node
pyagrum.SizeError
    if some decision nodes are missing
"

%feature("docstring") gum::ShaferShenoyLIMIDInference::clear
"
Clear all evidence and reset the inference engine to its initial state.
"

%feature("docstring") gum::ShaferShenoyLIMIDInference::hasNoForgettingAssumption
"
Check whether a no-forgetting order has been given by `pyagrum.ShaferShenoyLIMIDInference.addNoForgettingAssumption`.

The assumption made because the decisions are totally ordered is not reported here.

Returns
-------
bool
    True if a no-forgetting order has been given
"

%feature("docstring") gum::ShaferShenoyLIMIDInference::reversePartialOrder
"
Return the reversed partial order of decision nodes used internally.

Returns
-------
list[set[int]]
    the reversed partial order as a list of node id sets
"

%feature("docstring") gum::ShaferShenoyLIMIDInference::softEvidenceNodes
"
Return the set of nodes with soft (likelihood) evidence.

Returns
-------
set[int]
    the set of node ids with soft evidence
"
