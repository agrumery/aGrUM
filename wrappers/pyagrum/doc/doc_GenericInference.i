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

%define ADD_GENERIC_INFERENCE_DOC(classname...)

%feature("docstring") gum::classname::BN
"
Returns
-------
pyagrum.IBayesNet
  A constant reference over the IBayesNet referenced by this class.

Raises
------
  pyagrum.UndefinedElement
    If no Bayes net has been assigned to the inference.
"

%feature("docstring") gum::classname::H
"
Parameters
----------
X : int
  a node Id
nodeName : str
  a node name

Returns
-------
float
  the computed Shanon's entropy of a node given the observation
"

%feature("docstring") gum::classname::I
"
Parameters
----------
X : int | str
   a node Id or a node name
Y : int | str
   another node Id or node name

      Returns
      -------
float
   the Mutual Information of X and Y given the observation
"

%feature("docstring") gum::classname::VI
"
Parameters
----------
X : int | str
   a node Id or a node name
Y : int | str
   another node Id or node name

      Returns
      -------
float
   variation of information between X and Y
"

%feature("docstring") gum::classname::addAllTargets
"
Add all the nodes as targets.
"

%feature("docstring") gum::classname::addEvidence
"
Adds a new evidence on a node (might be soft or hard).

The sampling inferences (Gibbs, Monte Carlo, Weighted, Importance and their loopy versions) accept only hard evidence.

Parameters
----------
id : int
  a node Id
nodeName : str
  a node name
val :
  (int) a node value
val :
  (str) the label of the node value
vals : list[float]
  a list of values

Raises
------
  pyagrum.InvalidArgument
    If the node already has an evidence
  pyagrum.InvalidArgument
    If val is not a value for the node
  pyagrum.InvalidArgument
    If the size of vals is different from the domain side of the node
  pyagrum.InvalidArgument
    If a value of vals is negative or not finite, or if vals is a vector of 0s (the evidence is not added)
  pyagrum.FatalError
    If the evidence is soft and the inference is a sampling one (the evidence is not added)
  pyagrum.UndefinedElement
    If the node does not belong to the Bayesian network
"

%feature("docstring") gum::classname::addJointTarget
"
Add a set of nodes as a new joint target.

The joint posterior of these nodes, and of any subset of them, is then given by ``jointPosterior``. A set
included in an existing joint target is not added (its posterior is computed from that joint target), and a set
including existing joint targets replaces them. The marginal targets are not changed.

Parameters
----------
targets : set[int | str]
  the ids or the names of the nodes

Raises
------
pyagrum.InvalidArgument
  If the argument is not a set
pyagrum.UndefinedElement
  If some node(s) do not belong to the model
"

%feature("docstring") gum::classname::addTarget
"
Add a marginal target to the list of targets.

Parameters
----------
target : int
  a node Id
nodeName : str
  a node name

Raises
------
pyagrum.UndefinedElement
  If target is not a NodeId in the Bayes net
"

%feature("docstring") gum::classname::chgEvidence
"
Change the value of an already existing evidence on a node (might be soft or hard).

The sampling inferences (Gibbs, Monte Carlo, Weighted, Importance and their loopy versions) accept only hard evidence.

Parameters
----------
id : int
  a node Id
nodeName : str
  a node name
val : int | str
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
pyagrum.InvalidArgument
  If a value of vals is negative or not finite, or if vals is a vector of 0s (the evidence is not changed)
pyagrum.FatalError
  If the evidence is soft and the inference is a sampling one (the evidence is not changed)
pyagrum.UndefinedElement
  If the node does not belong to the Bayesian network
"

%feature("docstring") gum::classname::eraseAllEvidence
"
Removes all the evidence entered into the network.
"

%feature("docstring") gum::classname::invalidateTensors
"
Tells the inference that the values of tensors of its model changed in place.

The inference is notified of the changes of the structure of its model and of the evidence, but not of the values
modified in place (for instance by ``bn.cpt('A').fillWith(...)``): it may keep results computed from the former
values. After this call, the next inference uses the current values.
"

%feature("docstring") gum::classname::eraseAllJointTargets
"
Clear all previously defined joint targets.
"

%feature("docstring") gum::classname::eraseAllMarginalTargets
"
Clear all the previously defined marginal targets.
"

%feature("docstring") gum::classname::eraseAllTargets
"
Clear all previously defined targets (marginal and joint targets).

As a result, no posterior can be computed (since we can only compute the posteriors of the marginal or joint targets that have been added by the user).
"

%feature("docstring") gum::classname::eraseEvidence
"
Remove the evidence, if any, corresponding to the node Id or name.

Parameters
----------
id : int
  a node Id
nodeName : str
  a node name

Raises
------
pyagrum.NotFound
  If nodeName is not the name of a node (an unknown node Id is not an error: nothing is removed)
"

%feature("docstring") gum::classname::eraseJointTarget
"
Remove, if existing, the joint target.

Parameters
----------
list
  a list of names or Ids of nodes

Raises
------
pyagrum.NotFound
  If one of the node does not belong to the Bayesian network
pyagrum.UndefinedElement
  If node Id is not in the Bayesian network
"

%feature("docstring") gum::classname::eraseTarget
"
Remove, if existing, the marginal target.

Parameters
----------
target : int
  a node Id
nodeName : str
  a node name

Raises
------
pyagrum.NotFound
  If one of the node does not belong to the Bayesian network
pyagrum.UndefinedElement
  If node Id is not in the Bayesian network
"

%feature("docstring") gum::classname::setTargets
"
Remove all the targets and add the ones in parameter. Every target is checked first: a refused call keeps the former
targets.

Parameters
----------
targets : Iterable[int | str]
  the ids or names of the targets

Raises
------
TypeError
  If targets is a single name or id instead of an iterable.
pyagrum.NotFound
  If a name is not the name of a node of the model.
pyagrum.UndefinedElement
  If an id is not the id of a node of the model.
"

%feature("docstring") gum::classname::evidenceImpact
"
Create a `pyagrum.Tensor` for P(target|evs) (for all instanciation of target and evs)

Parameters
----------
target : int | str
  the id or the name of the target
evs : set[int | str] | list[int | str]
  the ids or names of the nodes of evidence

Warnings
--------
if some evs are d-separated, they are not included in the Tensor.

Returns
-------
pyagrum.Tensor
  a Tensor for P(targets|evs)
"

%feature("docstring") gum::classname::evidenceJointImpact
"
Create a `pyagrum.Tensor` for P(joint targets|evs) (for all instanciation of targets and evs)

Parameters
----------
targets : list[int | str]
  a list of node Ids or node names
evs : set[int | str] | list[int | str]
  the ids or names of the nodes of evidence

Returns
-------
pyagrum.Tensor
  a Tensor for P(target|evs)

Raises
------
pyagrum.IncompatibleEvidence
  If some evidene entered into the Bayes net are incompatible (their joint proba = 0)
"

%feature("docstring") gum::classname::evidenceProbability
"
Returns
-------
float
  the probability of evidence

Raises
------
pyagrum.IncompatibleEvidence
  If the evidence is impossible (its probability is 0)
"

%feature("docstring") gum::classname::hardEvidenceNodes
"
Returns
-------
set
  the set of nodes with hard evidence
"

%feature("docstring") gum::classname::hasEvidence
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
  If nodeName is not the name of a node (an unknown node Id is not an error: the result is False)
"

%feature("docstring") gum::classname::hasHardEvidence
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
  If nodeName is not the name of a node (an unknown node Id is not an error: the result is False)
"

%feature("docstring") gum::classname::hasSoftEvidence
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
  If nodeName is not the name of a node (an unknown node Id is not an error: the result is False)
"

%feature("docstring") gum::classname::isJointTarget
"
Parameters
----------
list
  a list of nodes ids or names.

Returns
-------
bool
  True if target is a joint target.

Raises
------
pyagrum.NotFound
  If the node does not belong to the Bayesian network
pyagrum.UndefinedElement
  If node Id is not in the Bayesian network
"

%feature("docstring") gum::classname::isTarget
"
Parameters
----------
variable : int
 a node Id
nodeName : str
  a node name

Returns
-------
bool
  True if variable is a (marginal) target

Raises
------
pyagrum.NotFound
  If the node does not belong to the Bayesian network
pyagrum.UndefinedElement
  If node Id is not in the Bayesian network
"

%feature("docstring") gum::classname::joinTree
"
Returns
-------
pyagrum.CliqueGraph
  a copy of the current join tree: later changes of the inference (evidence, targets...) do not modify it
"

%feature("docstring") gum::classname::jointPosterior
"
Compute the joint posterior of a set of nodes.

Parameters
----------
list :
  the list of nodes whose posterior joint probability is wanted


Warnings
--------
The order of the variables given by the list here or when the jointTarget is declared can not be assumed to be used by the Tensor.

Returns
-------
pyagrum.Tensor
  a const ref to the posterior joint probability of the set of nodes.

Raises
------
pyagrum.UndefinedElement
  If an element of nodes is not in targets
"

%feature("docstring") gum::classname::jointTargets
"
Returns
-------
list
  the list of target sets
"

%feature("docstring") gum::classname::junctionTree
"
Returns
-------
pyagrum.CliqueGraph
  a copy of the current junction tree: later changes of the inference (evidence, targets...) do not modify it
"

%feature("docstring") gum::classname::makeInference
"
Perform the heavy computations needed to compute the targets' posteriors

In a Junction tree propagation scheme, for instance, the heavy computations are those of the messages sent in the JT.
This is precisely what makeInference should compute. Later, the computations of the posteriors can be done 'lightly' by multiplying and projecting those messages.
"

%feature("docstring") gum::classname::nbrEvidence
"
Returns
-------
int
  the number of evidence entered into the Bayesian network
"

%feature("docstring") gum::classname::nbrHardEvidence
"
Returns
-------
int
  the number of hard evidence entered into the Bayesian network
"

%feature("docstring") gum::classname::nbrJointTargets
"
Returns
-------
int
  the number of joint targets
"

%feature("docstring") gum::classname::nbrSoftEvidence
"
Returns
-------
int
  the number of soft evidence entered into the Bayesian network
"

%feature("docstring") gum::classname::nbrTargets
"
Returns
-------
int
  the number of marginal targets
"

%feature("docstring") gum::classname::posterior
"
Computes and returns the posterior of a node.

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

Raises
------
pyagrum.UndefinedElement
  If an element of nodes is not in targets
"

%feature("docstring") gum::classname::softEvidenceNodes
"
Returns
-------
set
  the set of nodes with soft evidence
"

%feature("docstring") gum::classname::targets
"
Returns
-------
list
  the list of marginal targets
"

%feature("docstring") gum::classname::burnIn
"
Returns
-------
int
  the number of steps of the chain done before the sampling: no stopping criterion is checked during the burn-in,
  and neither its steps nor its time are counted
"

%feature("docstring") gum::classname::isDrawnAtRandom
"
Returns
-------
bool
  True if variables are drawn at random
"

%feature("docstring") gum::classname::nbrDrawnVar
"
Returns
-------
int
  the number of variable drawn at each iteration
"

%feature("docstring") gum::classname::setBurnIn
"
Parameters
----------
b : int
  the number of steps of the chain done before the sampling: no stopping criterion is checked during the burn-in,
  and neither its steps nor its time are counted
"

%feature("docstring") gum::classname::setDrawnAtRandom
"
Parameters
----------
_atRandom : bool
  indicates if variables should be drawn at random
"

%feature("docstring") gum::classname::setNbrDrawnVar
"
Parameters
----------
_nbr : int
  the number of variables to be drawn at each iteration
"

%feature("docstring") gum::classname::currentPosterior
"
Returns the current estimation of the posterior of a node (for instance during the inference, in a listener). It is
the evidence for an observed node. Unlike ``posterior``, this method does not start the inference and accepts a node
which is not a target.

Parameters
----------
id : int
  the node Id of the node for which we need a posterior probability
name : str
  the node name of the node for which we need a posterior probability

Returns
-------
pyagrum.Tensor
  a const ref to the current posterior probability of the node

Raises
------
pyagrum.NotFound
  If the node does not belong to the Bayesian network, or if it is not observed and no estimation exists yet
  (inference not started)
"

%feature("docstring") gum::classname::setVirtualLBPSize
"
Sets the size of the virtual sample given by the loopy belief propagation. The result of a previous inference is then
outdated.

Parameters
----------
vlbpsize : float
  the size of the virtual LBP

Raises
------
pyagrum.OutOfBounds
  If vlbpsize is not a finite and strictly positive number.
"

%feature("docstring") gum::classname::virtualLBPSize
"
Returns
-------
float
  the size of the virtual LBP. By default, it is ``pyagrum.config['loopySampling', 'virtualLBPSize']`` (5000).
"

%feature("docstring") gum::classname::setFindBarrenNodesType
"
sets how we determine barren nodes

Barren nodes are unnecessary for probability inference, so they can be safely discarded in this case (type = FIND_BARREN_NODES). This speeds-up inference. However, there are some cases in which we do not want to remove barren nodes, typically when we want to answer queries such as Most Probable Explanations (MPE).

0 = FIND_NO_BARREN_NODES
1 = FIND_BARREN_NODES

Parameters
----------
type : int
  the finder type

Raises
------
pyagrum.InvalidArgument
  If type is not implemented
"

%enddef


ADD_GENERIC_INFERENCE_DOC(LazyPropagation<double>)
ADD_GENERIC_INFERENCE_DOC(ShaferShenoyInference<double>)
ADD_GENERIC_INFERENCE_DOC(ShaferShenoyMRFInference<double>)
ADD_GENERIC_INFERENCE_DOC(VariableElimination<double>)
ADD_GENERIC_INFERENCE_DOC(GibbsSampling<double>)
ADD_GENERIC_INFERENCE_DOC(ImportanceSampling<double>)
ADD_GENERIC_INFERENCE_DOC(WeightedSampling<double>)
ADD_GENERIC_INFERENCE_DOC(MonteCarloSampling<double>)
ADD_GENERIC_INFERENCE_DOC(LoopyBeliefPropagation<double>)
ADD_GENERIC_INFERENCE_DOC(LoopySamplingInference<double,gum::GibbsSampling>)
ADD_GENERIC_INFERENCE_DOC(LoopySamplingInference<double,gum::ImportanceSampling>)
ADD_GENERIC_INFERENCE_DOC(LoopySamplingInference<double,gum::WeightedSampling>)
ADD_GENERIC_INFERENCE_DOC(LoopySamplingInference<double,gum::MonteCarloSampling>)


%define ADD_GENERIC_PARALLELIZED_INFERENCE_DOC(classname...)

%feature("docstring") gum::classname::setNumberOfThreads
"
If the argument nb is different from 0, this number of threads will be used during inferences, hence overriding aGrUM's default number of threads.
If, on the contrary, nb is equal to 0, the parallelized inference engine will comply with aGrUM's default number of threads.

Parameters
----------
nb : int
    the number of threads to be used by ShaferShenoyMRFInference
"

%feature("docstring") gum::classname::getNumberOfThreads
"
returns the number of threads used by LazyPropagation during inferences.

Returns
-------
int
    the number of threads used by LazyPropagation during inferences
"

%feature("docstring") gum::classname::isGumNumberOfThreadsOverriden
"
Indicates whether LazyPropagation currently overrides aGrUM's default number of threads (see method setNumberOfThreads).

Returns
-------
bool
    A Boolean indicating whether LazyPropagation currently overrides aGrUM's default number of threads
"

%feature("docstring") gum::classname::setMaxMemory
"
Sets an upper bound on the memory used by the inference.

The bound applies to the tables computed during the inference (a rough estimate based on their sizes). If the
inference needs more, it raises ``MemoryError``.

The bound is checked only for large models: when the cliques of the junction tree contain more than 10^6 values
in all. A smaller inference needs less than about 8 megabytes for its cliques and is performed without checking it.

Parameters
----------
megabytes : float
  the upper bound in megabytes (1 megabyte = 1024*1024 bytes). 0 (the default) means no limit.
"

%feature("docstring") gum::classname::maxMemory
"
Gives the upper bound on the memory used by the inference (see method setMaxMemory).

Returns
-------
float
  the upper bound in megabytes. 0 means no limit.
"

%enddef

ADD_GENERIC_PARALLELIZED_INFERENCE_DOC(LazyPropagation<double>)
ADD_GENERIC_PARALLELIZED_INFERENCE_DOC(ShaferShenoyInference<double>)
ADD_GENERIC_PARALLELIZED_INFERENCE_DOC(VariableElimination<double>)
ADD_GENERIC_PARALLELIZED_INFERENCE_DOC(ShaferShenoyMRFInference<double>)
