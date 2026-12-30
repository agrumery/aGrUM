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

%define ADD_CNINFERENCE_DOC(classname...)

%feature("docstring") gum::credal::classname::dynamicExpectationMax
"
Get the upper dynamic expectation of a given variable prefix.

The variables ``temp_0``, ..., ``temp_T`` form the dynamic variable ``temp`` only if their steps are exactly 0, ..., T;
otherwise, and for any other numerical variable, the name of the variable gives its single expectation.

Parameters
----------
varName : str
    the variable name prefix which upper expectation we want.

Returns
-------
tuple[float, ...]
    the upper expectation of the variable at each time step (a single value for a variable which is not dynamic).

Raises
------
pyagrum.NotFound
    If there is no expectation for this name (unknown name, or variable which is not numerical).
pyagrum.OperationNotAllowed
    If the results are not up to date (see ``makeInference``).
"

%feature("docstring") gum::credal::classname::dynamicExpectationMin
"
Get the lower dynamic expectation of a given variable prefix.

The variables ``temp_0``, ..., ``temp_T`` form the dynamic variable ``temp`` only if their steps are exactly 0, ..., T;
otherwise, and for any other numerical variable, the name of the variable gives its single expectation.

Parameters
----------
varName : str
    the variable name prefix which lower expectation we want.

Returns
-------
tuple[float, ...]
    the lower expectation of the variable at each time step (a single value for a variable which is not dynamic).

Raises
------
pyagrum.NotFound
    If there is no expectation for this name (unknown name, or variable which is not numerical).
pyagrum.OperationNotAllowed
    If the results are not up to date (see ``makeInference``).
"

%feature("docstring") gum::credal::classname::eraseAllEvidence
"
Erase all inference related data to perform another one.

You need to insert evidence again if needed but modalities are kept. You can insert new ones by using the appropriate method which will delete the old ones.
"

%feature("docstring") gum::credal::classname::invalidateTensors
"
Tells the inference that the credal sets of its credal net changed.

The inference is not notified of the changes of its credal net (``setVertices``, ``setInterval``,
``setLinearConstraints``, ``contaminate``...). After this call, its results are out of date and the
next ``makeInference`` uses the current credal sets; the evidence is kept.

Warnings
--------
The variables and the arcs of the credal net must be the same: if they changed, or if another credal net was loaded
in it, create a new inference.
"

%feature("docstring") gum::credal::classname::chgEvidence
"
Change the value of an already existing evidence on a node (might be soft or hard).

Parameters
----------
id : int
    a node Id
nodeName : str
    a node name
val : int | str
    a node value or the label of the node value
vals : list of float
    a likelihood

Raises
------
pyagrum.InvalidArgument
    If the node does not already have an evidence
pyagrum.InvalidArgument
    If val is not a value for the node
pyagrum.InvalidArgument
    If the size of vals is different from the domain size of the node
pyagrum.InvalidArgument
    If a value of vals is negative or not finite, or if vals is a vector of 0s (the evidence is not changed)
pyagrum.UndefinedElement
    If the node Id does not belong to the credal network
pyagrum.NotFound
    If nodeName is not the name of a node
"

%feature("docstring") gum::credal::classname::eraseEvidence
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

%feature("docstring") gum::credal::classname::hasEvidence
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

%feature("docstring") gum::credal::classname::nbrEvidence
"
Returns
-------
int
    the number of nodes with an evidence
"

%feature("docstring") gum::credal::classname::insertEvidenceFile
"
Insert evidence from file.

Parameters
----------
path : str
    the path to the evidence file.

Raises
------
pyagrum.GumIOError
    If the file can not be opened.
pyagrum.InvalidArgument
    If a value of the file is not a number.
"

%feature("docstring") gum::credal::classname::expectationMin
"
Get the lower bound of the expectation of a numerical variable.

The expectation of a variable is the sum of the numerical values of its states (the middle of the interval for a
`pyagrum.DiscretizedVariable`) weighted by their probabilities. Its bounds are computed for every numerical
variable during ``makeInference``.

Parameters
----------
id : int
    the node id of the variable.
varName : str
    the name of the variable.

Returns
-------
float
    the lower bound of the expectation of the variable (after ``makeInference``).

Raises
------
pyagrum.OperationNotAllowed
    If the results are not up to date (see ``makeInference``).
pyagrum.ArgumentError
    If the variable is not numerical (a `pyagrum.LabelizedVariable`).
"

%feature("docstring") gum::credal::classname::expectationMax
"
Get the upper bound of the expectation of a numerical variable.

The expectation of a variable is the sum of the numerical values of its states (the middle of the interval for a
`pyagrum.DiscretizedVariable`) weighted by their probabilities. Its bounds are computed for every numerical
variable during ``makeInference``.

Parameters
----------
id : int
    the node id of the variable.
varName : str
    the name of the variable.

Returns
-------
float
    the upper bound of the expectation of the variable (after ``makeInference``).

Raises
------
pyagrum.OperationNotAllowed
    If the results are not up to date (see ``makeInference``).
pyagrum.ArgumentError
    If the variable is not numerical (a `pyagrum.LabelizedVariable`).
"

%feature("docstring") gum::credal::classname::makeInference
"
Starts the inference.

The results (bounds of the posteriors and of the expectations, vertices) are those of the last inference. A change of
the evidence makes them out of date: reading them raises `pyagrum.OperationNotAllowed` and the next inference starts
again from scratch. With the same evidence, a new inference of `pyagrum.CNMonteCarloSampling` adds its samples to the
former ones.

Raises
------
pyagrum.IncompatibleEvidence
    If the evidence is impossible.
pyagrum.OperationNotAllowed
    If an evidence is soft, for `pyagrum.CNLoopyPropagation` and `pyagrum.CNGL2U`.

Notes
-----
Unlike the inferences in Bayes nets, reading a result never launches the inference: a credal inference may be costly.
"

%feature("docstring") gum::credal::classname::posteriorMax
"
Get the upper bounds of the posterior of a variable.

Parameters
----------
id : int
    the node id of the variable.
varName : str
    the name of the variable.

Returns
-------
pyagrum.Tensor
    a tensor over the variable, with the upper bound of the probability of each of its values (after ``makeInference``).

Raises
------
pyagrum.OperationNotAllowed
    If the results are not up to date (see ``makeInference``).
pyagrum.NotFound
    If the node does not belong to the credal network.
"

%feature("docstring") gum::credal::classname::setNumberOfThreads
"
Set the number of threads used by the inference.

Parameters
----------
nb : int
    the number of threads; 0 makes the engine use aGrUM's default number of threads again.
"

%feature("docstring") gum::credal::classname::getNumberOfThreads
"
Get the number of threads used by the inference.

Returns
-------
int
    the number of threads used by the inference.
"

%feature("docstring") gum::credal::classname::isGumNumberOfThreadsOverriden
"
Indicates whether the engine overrides aGrUM's default number of threads (see `pyagrum.CNMonteCarloSampling.setNumberOfThreads`).

Returns
-------
bool
    True if a number of threads was given to the engine.
"

%feature("docstring") gum::credal::classname::posteriorVertices
"
Get the vertices of the credal set of the posterior of a variable, found by the inference.

Each vertex is a posterior of the variable. `pyagrum.CNMonteCarloSampling` keeps the posteriors of the sampled Bayes
nets that reach a bound (up to 1e-6, the key ``epsilonStandard`` of the section ``core`` of `pyagrum.config`);
`pyagrum.CNLoopyPropagation` (binary variables) gives the two vertices of the bounds.

Warnings
--------
With `pyagrum.CNMonteCarloSampling` and a variable of 3 states or more, these vertices describe only a part of the
credal set: a posterior which is a vertex of the credal set but reaches no bound is not kept. The part is small when each
bound is reached by a single sample, as usual for a variable with several parents: about 2 vertices per state. The bounds
(``posteriorMin``, ``posteriorMax``) and the expectations use every sample, and must not be computed from the vertices.

Parameters
----------
id : int
    the node id of the variable.
varName : str
    the name of the variable.

Returns
-------
list[pyagrum.Tensor]
    one tensor over the variable per vertex (after ``makeInference``).

Raises
------
pyagrum.OperationNotAllowed
    If the vertices are not stored (see `pyagrum.CNMonteCarloSampling.storeVertices`), if the results are not up
    to date (see ``makeInference``), or for a variable that is not binary with `pyagrum.CNGL2U`.
pyagrum.NotFound
    If the node does not belong to the credal network.
"

%feature("docstring") gum::credal::classname::storeVertices
"
Store or not the vertices of the credal sets of the posteriors during the next inferences, or tell if they are stored.
The bounds of the posteriors and the expectations are the same in both cases. With `pyagrum.CNMonteCarloSampling`, the
stored vertices describe only a part of the credal set (see ``posteriorVertices``).

Parameters
----------
value : bool
    True to store the vertices (it erases the vertices already stored), False otherwise. Without argument, the
    method returns the current setting.

Returns
-------
bool | None
    without argument, True if the vertices are stored.
"

%feature("docstring") gum::credal::classname::saveVertices
"
Save the vertices of the credal sets of the posteriors in a file: for each variable, its name then one line per vertex.

Parameters
----------
path : str
    the path to the file.

Raises
------
pyagrum.OperationNotAllowed
    If the vertices are not stored (see ``storeVertices``) or if the results are not up to date (see
    ``makeInference``).
pyagrum.IOError
    If the file cannot be written.
"

%feature("docstring") gum::credal::classname::posteriorBounds
"
Get the lower and upper bounds of the posterior of a variable.

Parameters
----------
id : int
    the node id of the variable.
name : str
    the name of the variable.

Returns
-------
tuple[pyagrum.Tensor, pyagrum.Tensor]
    the lower bounds and the upper bounds of the probability of each value of the variable (after ``makeInference``),
    as given by ``posteriorMin`` and ``posteriorMax``.

Raises
------
pyagrum.OperationNotAllowed
    If the results are not up to date (see ``makeInference``).
pyagrum.NotFound
    If the node does not belong to the credal network.
"

%feature("docstring") gum::credal::classname::posteriorMin
"
Get the lower bounds of the posterior of a variable.

Parameters
----------
id : int
    the node id of the variable.
varName : str
    the name of the variable.

Returns
-------
pyagrum.Tensor
    a tensor over the variable, with the lower bound of the probability of each of its values (after ``makeInference``).

Raises
------
pyagrum.OperationNotAllowed
    If the results are not up to date (see ``makeInference``).
pyagrum.NotFound
    If the node does not belong to the credal network.
"

%feature("docstring") gum::credal::classname::inferenceType
"
Returns
-------
int
    the inference type
"

%feature("docstring") gum::credal::classname::credalNet
"
Return the credal network used by this inference engine.

Returns
-------
pyagrum.CredalNet
    the credal network
"

%feature("docstring") gum::credal::classname::addEvidence
"
Add evidence for a variable in the credal network.

Parameters
----------
id_or_name : int | str
    the node id or name
val_or_label : int | str
    the value index or label for the evidence

Raises
------
pyagrum.InvalidArgument
    If the variable already has an evidence, if the index is not in its domain, or if a soft evidence does not have one
    value per state or has only null values.
pyagrum.NotFound
    If no variable has this name, or if the label is not a value of the variable.
pyagrum.UndefinedElement
    If the id is not the id of a node.

Notes
-----
The evidence is on a variable of the credal network (of ``srcBN()``). With `pyagrum.CNLoopyPropagation` and
`pyagrum.CNGL2U`, a soft evidence makes ``makeInference`` raise `pyagrum.OperationNotAllowed`. A tensor given as
evidence must be over a single variable, with the domain size of the variable of the credal network of the same name
(`pyagrum.InvalidArgument` otherwise).
"

%feature("docstring") gum::credal::classname::engineName
"
Returns
-------
str
    the name of the inference algorithm (the name of its class, e.g. ``CNMonteCarloSampling``)
"

%feature("docstring") gum::credal::classname::posteriorsToString
"
The lower and upper posterior probabilities of every state of every variable, one line per state:
``P(X=x|e) = [min, max]``.

Returns
-------
str
    the bounds of the posterior probabilities

Raises
------
pyagrum.OperationNotAllowed
    If the results are not up to date (see ``makeInference``).
"
%enddef

ADD_CNINFERENCE_DOC(CNMonteCarloSampling<double>)
ADD_CNINFERENCE_DOC(CNLoopyPropagation<double>)
ADD_CNINFERENCE_DOC(CNGL2U<double>)

%feature("docstring") gum::credal::CNMonteCarloSampling<double>::setRepetitiveIndependence
"
Choose whether the time slices of a dynamic credal network share their tables: the transition is then ill-known, but the
same at every time step. By default, each time slice has its own table.

A change of this option puts the results out of date (see ``makeInference``). The other inference engines do not have
this option.

Parameters
----------
flag : bool
    True if repetitive independence is to be used, false otherwise. Only useful with dynamic networks.

Raises
------
pyagrum.InvalidArgument
    If ``flag`` is True and the credal network is not dynamic (the option is not changed).
"

%feature("docstring") gum::credal::CNMonteCarloSampling<double>::repetitiveIndependence
"
Returns
-------
bool
    True if repetitive independence is used (see ``setRepetitiveIndependence``), false otherwise.
"
