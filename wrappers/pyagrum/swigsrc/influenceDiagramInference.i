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








%define IMPROVE_LIMID_INFERENCE_API(classname)
%feature("shadow") gum::classname<double>::setEvidence %{
@_deprecated_arg(newA="evs", oldA="evidces", version="3.5.1")
def setEvidence(self, evs: dict[typing.Any, typing.Any] | list[pyagrum.Tensor]) -> None:
    """
    Erase all the evidences and apply addEvidence(key,value) for every pairs in evs.

    If an element of ``evs`` raises an exception, the former evidence is already erased and the elements before it are kept.

    Parameters
    ----------
    evs : dict[str,Union[int,str,list[float]]] or list[pyagrum.Tensor]
      a dict of "name:evidence" where name is a string (the name of the variable) and evidence is an integer (an index) or a string (a label) or a list of float (a likelihood), or a list of likelihoods, each a `pyagrum.Tensor` with one variable.

    Raises
    ------
      pyagrum.InvalidArgument
        If one value is not a value for the node
      pyagrum.InvalidArgument
        If the size of a value is different from the domain side of the node
      pyagrum.InvalidArgument
        If one value has a negative or non-finite value, or is a vector of 0s
      pyagrum.NotFound
        If one name is not the name of a node
      pyagrum.UndefinedElement
        If one id is not the id of a node

    Warnings
    --------
    The keyword argument ``evidces`` is deprecated after 3.5.1, use ``evs`` instead.
    """
    if not isinstance(evs, (dict, list)):
        raise TypeError("setEvidence parameter must be a dict or a list, not %s"%(type(evs)))
    self.eraseAllEvidence()
    if isinstance(evs, dict):
        for k,v in evs.items():
            self.addEvidence(k,v)
    else: # should be a list of Tensor
        for p in evs:
            self.addEvidence(p)
%}

%feature("shadow") gum::classname<double>::updateEvidence %{
@_deprecated_arg(newA="evs", oldA="evidces", version="3.5.1")
def updateEvidence(self, evs: dict[typing.Any, typing.Any] | list[pyagrum.Tensor]) -> None:
    """
    Apply chgEvidence(key,value) for every pairs in evs (or addEvidence).

    If an element of ``evs`` raises an exception, the elements before it are already applied.

    Parameters
    ----------
    evs : dict[str,Union[int,str,list[float]]] or list[pyagrum.Tensor]
      a dict of "name:evidence" where name is a string (the name of the variable) and evidence is an integer (an index) or a string (a label) or a list of float (a likelihood), or a list of likelihoods, each a `pyagrum.Tensor` with one variable.

    Raises
    ------
      pyagrum.InvalidArgument
        If one value is not a value for the node
      pyagrum.InvalidArgument
        If the size of a value is different from the domain side of the node
      pyagrum.InvalidArgument
        If one value has a negative or non-finite value, or is a vector of 0s
      pyagrum.NotFound
        If one name is not the name of a node
      pyagrum.UndefinedElement
        If one id is not the id of a node

    Warnings
    --------
    The keyword argument ``evidces`` is deprecated after 3.5.1, use ``evs`` instead.
    """
    if not isinstance(evs, (dict, list)):
        raise TypeError("updateEvidence parameter must be a dict or a list, not %s"%(type(evs)))

    if isinstance(evs, dict):
        for k,v in evs.items():
            if self.hasEvidence(k):
                self.chgEvidence(k,v)
            else:
                self.addEvidence(k,v)
    else: # should be a list of Tensor
        for p in evs:
            if self.hasEvidence(p.variable(0).name()):
                self.chgEvidence(p)
            else:
                self.addEvidence(p)
%}

// a single method taking a list of names and/or ids (in the order of the decisions)
%ignore gum::classname<double>::addNoForgettingAssumption(const std::vector< NodeId >& ids);
%ignore gum::classname<double>::addNoForgettingAssumption(const std::vector< std::string >& names);
%extend gum::classname<double> {
    void addNoForgettingAssumption(PyObject* nodes) {
      std::vector< std::string > order;
      PyAgrumHelper::populateStrVectorFromPySequenceOfIntOrString(order,
                                                                 nodes,
                                                                 self->influenceDiagram().variableNodeMap());
      self->addNoForgettingAssumption(order);
    }
}
// these void class extensions are rewritten by "shadow" declarations
%extend gum::classname<double> {
    void setEvidence(PyObject *evidces) {}
    void updateEvidence(PyObject *evidces) {}

    const gum::NodeSet& hardEvidenceNodes() {
      return self->hardEvidenceNodes();
    }
    const gum::NodeSet& softEvidenceNodes() {
      return self->softEvidenceNodes();
    }
}

%pythonappend gum::classname<double>::classname %{
   self._model=infDiag
%}

%enddef

IMPROVE_LIMID_INFERENCE_API(ShaferShenoyLIMIDInference)
