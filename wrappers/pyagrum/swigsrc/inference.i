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








%include "extensions/InformationTheory.h"
%{
#include "extensions/InformationTheory.h"
%}

%define IMPROVE_INFERENCE_API(classname...)
%feature("shadow") gum::classname::setEvidence %{
@_deprecated_arg(newA="evs", oldA="evidces", version="3.5.1")
def setEvidence(self, evs: dict[typing.Any, typing.Any] | list[Tensor]) -> None:
    """
    Erase all the evidences and apply addEvidence(key,value) for every pairs in evs.

    If an element of ``evs`` raises an exception, the former evidence is already erased and the elements before it are kept.

    Parameters
    ----------
    evs : dict[str,Union[int,str,list[float]]] or list[pyagrum.Tensor]
      a dict of "name:evidence" where name is a string (the name of the variable) and evidence is an integer (an index) or a string (a label) or a list of float (a likelihood).

    Raises
    ------
    pyagrum.InvalidArgument
        If one value is not a value for the node
    pyagrum.InvalidArgument
        If the size of a value is different from the domain side of the node
    pyagrum.InvalidArgument
        If one value has a negative or non-finite value, or is a vector of 0s
    pyagrum.FatalError
        If one value is soft and the inference is a sampling one (Gibbs, Monte Carlo, Weighted, Importance and
        their loopy versions)
    pyagrum.NotFound
        If one name is not the name of a node
    pyagrum.UndefinedElement
        If one id is not the id of a node

    Warnings
    --------
    The keyword argument ``evidces`` is deprecated after 3.5.1, use ``evs`` instead.
    """
    if isinstance(evs, dict):
      self.eraseAllEvidence()
      for k,v in evs.items():
        self.addEvidence(k,v)
      return
    elif isinstance(evs, list): # should be a list of Tensor
      self.eraseAllEvidence()
      for p in evs:
        self.addEvidence(p)
      return
    raise TypeError("Parameter must be a dict or a list, not %s"%(type(evs)))
%}

%feature("shadow") gum::classname::updateEvidence %{
@_deprecated_arg(newA="evs", oldA="evidces", version="3.5.1")
def updateEvidence(self, evs: dict[typing.Any, typing.Any] | list[Tensor]) -> None:
    """
    Apply chgEvidence(key,value) for every pairs in evs (or addEvidence).

    If an element of ``evs`` raises an exception, the elements before it are already applied.

    Parameters
    ----------
    evs : dict[str,Union[int,str,list[float]]] or list[pyagrum.Tensor]
      a dict of "name:evidence" where name is a string (the name of the variable) and evidence is an integer (an index) or a string (a label) or a list of float (a likelihood).

    Raises
    ------
      pyagrum.InvalidArgument
        If one value is not a value for the node
      pyagrum.InvalidArgument
        If the size of a value is different from the domain side of the node
      pyagrum.InvalidArgument
        If one value has a negative or non-finite value, or is a vector of 0s
      pyagrum.FatalError
        If one value is soft and the inference is a sampling one (Gibbs, Monte Carlo, Weighted, Importance and
        their loopy versions)
      pyagrum.NotFound
        If one name is not the name of a node
      pyagrum.UndefinedElement
        If one id is not the id of a node

    Warnings
    --------
    The keyword argument ``evidces`` is deprecated after 3.5.1, use ``evs`` instead.
    """
    if isinstance(evs, dict):
      for k,v in evs.items():
          if self.hasEvidence(k):
              self.chgEvidence(k,v)
          else:
              self.addEvidence(k,v)
      return
    elif isinstance(evs, list): # should be a list of Tensor
      for p in evs:
          k=p.variable(0).name()
          if self.hasEvidence(k):
              self.chgEvidence(p)
          else:
              self.addEvidence(p)
      return

    raise TypeError("Parameter must be a dict or a list, not %s"%(type(evs)))
%}

%ignore gum::classname::evidenceImpact(NodeId target, const NodeSet& evs);
%ignore gum::classname::evidenceImpact(const std::string& target, const std::vector<std::string>& evs);

// these void class extensions are rewritten by "shadow" declarations
%extend gum::classname {
    void setEvidence(PyObject *evidces) {}
    void updateEvidence(PyObject *evidces) {}

    void setTargets(PyObject* targets) {
      PyAgrumHelper::setTargetsFromPyObject(*self, self->BN(), targets);
    }

    const gum::NodeSet& hardEvidenceNodes() {
      return self->hardEvidenceNodes();
    }
    const gum::NodeSet& softEvidenceNodes() {
      return self->softEvidenceNodes();
    }
    const gum::NodeSet& targets() const {
      return self->targets();
    }

    Tensor<double> evidenceImpact(PyObject* target,PyObject *evs) {
      gum::NodeId itarget=PyAgrumHelper::nodeIdFromNameOrIndex(target,self->BN().variableNodeMap());
      gum::NodeSet soe;
      PyAgrumHelper::populateNodeSetFromPySequenceOfIntOrString(soe,evs,self->BN().variableNodeMap());
      return self->evidenceImpact(itarget,soe);
    }
}
%enddef

IMPROVE_INFERENCE_API(LazyPropagation<double>)
IMPROVE_INFERENCE_API(ShaferShenoyInference<double>)
IMPROVE_INFERENCE_API(VariableElimination<double>)
IMPROVE_INFERENCE_API(GibbsSampling<double>)
IMPROVE_INFERENCE_API(ImportanceSampling<double>)
IMPROVE_INFERENCE_API(WeightedSampling<double>)
IMPROVE_INFERENCE_API(MonteCarloSampling<double>)
IMPROVE_INFERENCE_API(LoopyBeliefPropagation<double>)
IMPROVE_INFERENCE_API(LoopySamplingInference<double,gum::GibbsSampling>)
IMPROVE_INFERENCE_API(LoopySamplingInference<double,gum::ImportanceSampling>)
IMPROVE_INFERENCE_API(LoopySamplingInference<double,gum::WeightedSampling>)
IMPROVE_INFERENCE_API(LoopySamplingInference<double,gum::MonteCarloSampling>)

// makeInference_ (protected in C++) was exposed by mistake until 3.4.0
%define DEPRECATED_MAKE_INFERENCE_(classname...)
%extend gum::classname {
%pythoncode {
def makeInference_(self) -> None:
  """
  Performs the inference: use ``makeInference`` instead.

  Warnings
  --------
  Deprecated after 3.4.0: internal step of the inference, use ``makeInference`` instead.
  """
  import warnings

  warnings.warn("makeInference_ is deprecated after 3.4.0, use makeInference instead", DeprecationWarning, stacklevel=2)
  self.makeInference()
}
}
%enddef
DEPRECATED_MAKE_INFERENCE_(LoopySamplingInference<double,gum::GibbsSampling>)
DEPRECATED_MAKE_INFERENCE_(LoopySamplingInference<double,gum::ImportanceSampling>)
DEPRECATED_MAKE_INFERENCE_(LoopySamplingInference<double,gum::WeightedSampling>)
DEPRECATED_MAKE_INFERENCE_(LoopySamplingInference<double,gum::MonteCarloSampling>)

%define IMPROVE_JOINT_INFERENCE_API(classname)
%ignore classname::evidenceJointImpact(const NodeSet& target, const NodeSet& evs);
%ignore classname::jointMutualInformation(const NodeSet &targets);
%extend classname {
    double jointMutualInformation(PyObject* targets) {
      gum::NodeSet sot;
      PyAgrumHelper::populateNodeSetFromPySequenceOfIntOrString(sot,targets,self->BN().variableNodeMap());
      return self->jointMutualInformation(sot);
    }
    Tensor<double> evidenceJointImpact(PyObject* targets,PyObject *evs) {
      gum::NodeSet sot;
      gum::NodeSet soe;
      PyAgrumHelper::populateNodeSetFromPySequenceOfIntOrString(sot,targets,self->BN().variableNodeMap());
      PyAgrumHelper::populateNodeSetFromPySequenceOfIntOrString(soe,evs,self->BN().variableNodeMap());
      return self->evidenceJointImpact(sot,soe);
    }
    Tensor<double> jointPosterior(PyObject *targets) {
      if (! PyAnySet_Check(targets)) {
        GUM_ERROR(gum::InvalidArgument,"The argument must be a set")
      }
      gum::NodeSet nodeset;
      PyAgrumHelper::populateNodeSetFromPySequenceOfIntOrString(nodeset,targets,self->BN().variableNodeMap());
      return self->jointPosterior(nodeset);
    };

    void addJointTarget( PyObject* targets ) {
      if (! PyAnySet_Check(targets)) {
        GUM_ERROR(gum::InvalidArgument,"The argument must be a set")
      }
      gum::NodeSet nodeset;
      PyAgrumHelper::populateNodeSetFromPySequenceOfIntOrString(nodeset,targets,self->BN().variableNodeMap());

      self->gum::JointTargetedInference<double>::addJointTarget(nodeset);
    }
    void eraseJointTarget( PyObject* targets ) {
      if (! PyAnySet_Check(targets)) {
        GUM_ERROR(gum::InvalidArgument,"The argument must be a set")
      }
      gum::NodeSet nodeset;
      PyAgrumHelper::populateNodeSetFromPySequenceOfIntOrString(nodeset,targets,self->BN().variableNodeMap());
      self->gum::JointTargetedInference<double>::eraseJointTarget(nodeset);
    }

    bool isJointTarget( PyObject* targets ) {
      if (! PyAnySet_Check(targets)) {
        GUM_ERROR(gum::InvalidArgument,"The argument must be a set")
      }
      gum::NodeSet nodeset;
      PyAgrumHelper::populateNodeSetFromPySequenceOfIntOrString(nodeset,targets,self->BN().variableNodeMap());
      return self->gum::JointTargetedInference<double>::isJointTarget(nodeset);
    }

    const gum::Set< gum::NodeSet >& jointTargets() const {
      return self->JointTargetedInference<double>::jointTargets();
    }
}
%enddef
IMPROVE_JOINT_INFERENCE_API(gum::LazyPropagation<double>)
IMPROVE_JOINT_INFERENCE_API(gum::ShaferShenoyInference<double>)
IMPROVE_JOINT_INFERENCE_API(gum::VariableElimination<double>)


// create a reference to python BN into python inference
%define IMPROVE_EXACT_INFERENCE_API(classname)
%pythonappend gum::classname<double>::classname %{
  self._model=args[0]
%}
%enddef
IMPROVE_EXACT_INFERENCE_API(LazyPropagation)
IMPROVE_EXACT_INFERENCE_API(ShaferShenoyInference)
IMPROVE_EXACT_INFERENCE_API(VariableElimination)


// The relevant tensors finder type is deprecated after 3.4.0 (the d-separation analysis is always
// Bayes-Ball): the C++ constructors taking it and setRelevantTensorsFinderType are not wrapped.
// In Python, both types are ints: an old call classname(bn, type, ...) emits the DeprecationWarning
// and drops type, so that it is not taken for a FindBarrenNodesType. nbargs is the number of
// arguments of the new complete signature (bn, barren_type[, use_binary_join_tree]).
%define DEPRECATED_RELEVANT_TENSORS_FINDER_TYPE(classname, nbargs)
%ignore gum::classname<double>::classname(const IBayesNet< double >*, RelevantTensorsFinderType);
%ignore gum::classname<double>::classname(const IBayesNet< double >*, RelevantTensorsFinderType, FindBarrenNodesType);
%ignore gum::classname<double>::classname(const IBayesNet< double >*, RelevantTensorsFinderType, FindBarrenNodesType, bool);
%ignore gum::classname<double>::setRelevantTensorsFinderType;
%pythonprepend gum::classname<double>::classname %{
  if len(args) > 1:
    import warnings

    old_call = (len(args) > nbargs  # one argument more than the new signature
                or (len(args) == 3 and not isinstance(args[2], bool))  # a type, not a bool, in 3rd
                or args[1] not in (0, 1))  # a finder type that is not a barren nodes type
    if old_call:
      warnings.warn("the relevant tensors finder type (second argument) is deprecated after 3.4.0: "
                    "the d-separation analysis is always Bayes-Ball, the type is ignored",
                    DeprecationWarning, stacklevel=2)
      args = (args[0],) + args[2:]
    elif len(args) == 2:
      warnings.warn("the second argument is read as the barren nodes type (the relevant tensors "
                    "finder type is deprecated after 3.4.0): use setFindBarrenNodesType to avoid "
                    "this warning", DeprecationWarning, stacklevel=2)
%}
%extend gum::classname<double> {
%pythoncode {
def setRelevantTensorsFinderType(self, rel_type: int) -> None:
  """
  Does nothing: the nodes d-separated from the targets given the evidence are always removed
  (Bayes-Ball) before the inference.

  Parameters
  ----------
  rel_type : int
    ignored

  Warnings
  --------
  Deprecated after 3.4.0: the d-separation analysis is always Bayes-Ball.
  """
  import warnings

  warnings.warn("setRelevantTensorsFinderType is deprecated after 3.4.0: the d-separation analysis is "
                "always Bayes-Ball, the type is ignored", DeprecationWarning, stacklevel=2)
}
}
%enddef
DEPRECATED_RELEVANT_TENSORS_FINDER_TYPE(LazyPropagation, 3)
DEPRECATED_RELEVANT_TENSORS_FINDER_TYPE(ShaferShenoyInference, 3)
DEPRECATED_RELEVANT_TENSORS_FINDER_TYPE(VariableElimination, 2)


%define IMPROVE_APPROX_INFERENCE_API(constructor,classname...)
%pythonappend gum::classname::constructor %{
  self._model=bn  #BN
%}
%enddef
IMPROVE_APPROX_INFERENCE_API(GibbsSampling,GibbsSampling<double>)
IMPROVE_APPROX_INFERENCE_API(ImportanceSampling,ImportanceSampling<double>)
IMPROVE_APPROX_INFERENCE_API(WeightedSampling,WeightedSampling<double>)
IMPROVE_APPROX_INFERENCE_API(MonteCarloSampling,MonteCarloSampling<double>)
IMPROVE_APPROX_INFERENCE_API(LoopyBeliefPropagation,LoopyBeliefPropagation<double>)
IMPROVE_APPROX_INFERENCE_API(LoopySamplingInference,LoopySamplingInference<double,gum::GibbsSampling>)
IMPROVE_APPROX_INFERENCE_API(LoopySamplingInference,LoopySamplingInference<double,gum::ImportanceSampling>)
IMPROVE_APPROX_INFERENCE_API(LoopySamplingInference,LoopySamplingInference<double,gum::WeightedSampling>)
IMPROVE_APPROX_INFERENCE_API(LoopySamplingInference,LoopySamplingInference<double,gum::MonteCarloSampling>)
