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









// CredalNet CPTs (vertices of the credal sets) <-> nested Python lists of floats
%typemap(out) const std::vector< std::vector< double > >& {
  $result = PyAgrumHelper::PyListFromNestedVector(*$1);
  if ($result == nullptr) SWIG_fail;
}
%typemap(out) const gum::NodeProperty< std::vector< std::vector< std::vector< double > > > >& {
  $result = PyAgrumHelper::PyDictFromNodePropertyNestedVector(*$1);
  if ($result == nullptr) SWIG_fail;
}
%typemap(in) const std::vector< std::vector< std::vector< double > > >& (std::vector< std::vector< std::vector< double > > > _tmp_cpt) {
  if (!PyAgrumHelper::NestedVectorFromPyObject($input, _tmp_cpt)) SWIG_fail;
  $1 = &_tmp_cpt;
}
%typemap(typecheck, precedence=SWIG_TYPECHECK_DOUBLE_ARRAY) const std::vector< std::vector< std::vector< double > > >& {
  $1 = (PySequence_Check($input) && !PyUnicode_Check($input)) ? 1 : 0;
}
%typemap(in) const std::vector< std::vector< double > >& (std::vector< std::vector< double > > _tmp_cpt) {
  if (!PyAgrumHelper::NestedVectorFromPyObject($input, _tmp_cpt)) SWIG_fail;
  $1 = &_tmp_cpt;
}
%typemap(typecheck, precedence=SWIG_TYPECHECK_DOUBLE_ARRAY) const std::vector< std::vector< double > >& {
  $1 = (PySequence_Check($input) && !PyUnicode_Check($input)) ? 1 : 0;
}

%define IMPROVE_CN_INFERENCE_API(classname)

%pythonappend gum::credal::classname<double>::classname %{
  self._model=credalNet
              %}
%extend gum::credal::classname<double> {
  %pythoncode %{
def setEvidence(self, evidces: dict[typing.Any, typing.Any] | list[pyagrum.Tensor]) -> None:
  """
  Erase all the evidences and apply addEvidence(key,value) for every pairs in evidces.
  If an element of ``evs`` raises an exception, the former evidence is already erased and the elements before it are kept.

  Parameters
  ----------
  evidces : dict[str,Union[int,str,list[float]]] or list[pyagrum.Tensor]
   a dict of "name:evidence" where name is a string (the name of the variable) and evidence is an integer (an index) or a string (a label) or a list of float (a likelihood).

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
     If one node does not belong to the Bayesian network
     If one id is not the id of a node

  """
  if isinstance(evidces, dict):
    self.eraseAllEvidence()
    for k,v in evidces.items():
      self.addEvidence(k,v)
    return
  elif isinstance(evidces, list): # should be a list of Tensor
    self.eraseAllEvidence()
    for p in evidces:
      self.addEvidence(p)
    return
  raise TypeError("Parameter must be a dict or a list, not %s"%(type(evidces)))
  If an element of ``evs`` raises an exception, the elements before it are already applied.

%}
}
%enddef

IMPROVE_CN_INFERENCE_API(CNLoopyPropagation)
IMPROVE_CN_INFERENCE_API(CNMonteCarloSampling)

// the public saveInference (deprecated) is defined in %pythoncode; the deprecated C++ method is called by
// pyagrumCNSaveInference only (without the deprecation warning of the compiler)
%ignore gum::credal::CNLoopyPropagation::saveInference;
%{
#include <agrum/CN/inference/CNLoopyPropagation.h>
#if defined(__GNUC__) || defined(__clang__)
#  pragma GCC diagnostic push
#  pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#elif defined(_MSC_VER)
#  pragma warning(push)
#  pragma warning(disable : 4996)
#endif
static void pyagrumCNSaveInference(gum::credal::CNLoopyPropagation< double >& ie, const std::string& path) {
  ie.saveInference(path);
}
#if defined(__GNUC__) || defined(__clang__)
#  pragma GCC diagnostic pop
#elif defined(_MSC_VER)
#  pragma warning(pop)
#endif
%}
%extend gum::credal::CNLoopyPropagation<double> {
  void _saveInference(const std::string& path) { pyagrumCNSaveInference(*self, path); }

  %pythoncode %{
def saveInference(self, path: str) -> None:
  """
  Saves the marginals (lower and upper probabilities) in a text file.

  The file written is ``path`` whose last 4 characters (an extension such as ``.txt``) are replaced by ``.res``:
  ``saveInference("out.txt")`` writes ``out.res``. If ``path`` ends with ``.evi``, this evidence file is copied at the
  beginning of the result file.

  Parameters
  ----------
  path : str
      The path giving the name of the result file (see above).

  Raises
  ------
  pyagrum.NotFound
      If the result file can not be written, or if the ``.evi`` file can not be read.

  Warnings
  --------
  ``saveInference`` is deprecated after 3.5.0, use `pyagrum.CNLoopyPropagation.marginalMin` and
  `pyagrum.CNLoopyPropagation.marginalMax` instead.
  """
  import warnings

  warnings.warn(
    "saveInference is deprecated after 3.5.0, use marginalMin and marginalMax instead", DeprecationWarning, stacklevel=2
  )
  self._saveInference(path)
%}
}
