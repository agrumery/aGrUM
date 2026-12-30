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

// the public insertModalsFile (deprecated) is defined in %pythoncode; the deprecated C++ method is called by
// pyagrumCNInsertModalsFile only (without the deprecation warning of the compiler)
%{
#include <agrum/CN/inference/inferenceEngine.h>
#if defined(__GNUC__) || defined(__clang__)
#  pragma GCC diagnostic push
#  pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#elif defined(_MSC_VER)
#  pragma warning(push)
#  pragma warning(disable : 4996)
#endif
static void pyagrumCNInsertModalsFile(gum::credal::InferenceEngine< double >& ie, const std::string& path) {
  ie.insertModalsFile(path);
}
#if defined(__GNUC__) || defined(__clang__)
#  pragma GCC diagnostic pop
#elif defined(_MSC_VER)
#  pragma warning(pop)
#endif
%}

%define IMPROVE_CN_INFERENCE_API(classname)

%pythonappend gum::credal::classname<double>::classname %{
  self._model=credalNet
              %}
%extend gum::credal::classname<double> {
  // a Python list of (copied) tensors, one per vertex
  PyAgrumListOfTensor* posteriorVertices(const gum::NodeId id) const {
    return PyAgrumHelper::PyListFrom(self->posteriorVertices(id), [](const gum::Tensor< double >& t) {
      return SWIG_NewPointerObj(SWIG_as_voidptr(new gum::Tensor< double >(t)), SWIGTYPE_p_gum__TensorT_double_t,
                                SWIG_POINTER_OWN);
    });
  }
  PyAgrumListOfTensor* posteriorVertices(const std::string& varName) const {
    return PyAgrumHelper::PyListFrom(self->posteriorVertices(varName), [](const gum::Tensor< double >& t) {
      return SWIG_NewPointerObj(SWIG_as_voidptr(new gum::Tensor< double >(t)), SWIGTYPE_p_gum__TensorT_double_t,
                                SWIG_POINTER_OWN);
    });
  }

  %pythoncode %{
@_deprecated_arg(newA="evs", oldA="evidces", version="3.5.1")
def setEvidence(self, evs: dict[typing.Any, typing.Any] | list[pyagrum.Tensor]) -> None:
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

def updateEvidence(self, evs: dict[typing.Any, typing.Any] | list[pyagrum.Tensor]) -> None:
  """
  Apply chgEvidence(key,value) for every pairs in evs whose node already has an evidence, addEvidence(key,value) for
  the others. The other evidence is kept.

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
  pyagrum.NotFound
     If one name is not the name of a node
  pyagrum.UndefinedElement
     If one id is not the id of a node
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
      if self.hasEvidence(p.variable(0).name()):
        self.chgEvidence(p)
      else:
        self.addEvidence(p)
    return
  raise TypeError("updateEvidence parameter must be a dict or a list, not %s"%(type(evs)))
%}
}
%enddef

// the names deprecated after 3.5.1, for the engines that had them
%define DEPRECATED_CN_INFERENCE_API(classname)
%extend gum::credal::classname<double> {
  void _insertModalsFile(const std::string& path) { pyagrumCNInsertModalsFile(*self, path); }

  %pythoncode %{
def marginalMin(self, node: int | str) -> pyagrum.Tensor:
  """
  Get the lower bounds of the posterior of a variable.

  Parameters
  ----------
  node : int | str
      the node id or the name of the variable.

  Returns
  -------
  pyagrum.Tensor
      a tensor over the variable, with the lower bound of the probability of each of its values (after
      ``makeInference``).

  Warnings
  --------
  ``marginalMin`` is deprecated after 3.5.1, use `pyagrum.CNMonteCarloSampling.posteriorMin` instead.
  """
  import warnings

  warnings.warn("marginalMin is deprecated after 3.5.1, use posteriorMin instead", DeprecationWarning, stacklevel=2)
  return self.posteriorMin(node)

def marginalMax(self, node: int | str) -> pyagrum.Tensor:
  """
  Get the upper bounds of the posterior of a variable.

  Parameters
  ----------
  node : int | str
      the node id or the name of the variable.

  Returns
  -------
  pyagrum.Tensor
      a tensor over the variable, with the upper bound of the probability of each of its values (after
      ``makeInference``).

  Warnings
  --------
  ``marginalMax`` is deprecated after 3.5.1, use `pyagrum.CNMonteCarloSampling.posteriorMax` instead.
  """
  import warnings

  warnings.warn("marginalMax is deprecated after 3.5.1, use posteriorMax instead", DeprecationWarning, stacklevel=2)
  return self.posteriorMax(node)

def dynamicExpMin(self, varName: str) -> tuple[float, ...]:
  """
  Get the lower dynamic expectation of a given variable prefix.

  Parameters
  ----------
  varName : str
      the variable name prefix which lower expectation we want.

  Returns
  -------
  tuple[float, ...]
      the lower expectation of the variable at each time step.

  Warnings
  --------
  ``dynamicExpMin`` is deprecated after 3.5.1, use `pyagrum.CNMonteCarloSampling.dynamicExpectationMin` instead.
  """
  import warnings

  warnings.warn(
    "dynamicExpMin is deprecated after 3.5.1, use dynamicExpectationMin instead", DeprecationWarning, stacklevel=2
  )
  return self.dynamicExpectationMin(varName)

def dynamicExpMax(self, varName: str) -> tuple[float, ...]:
  """
  Get the upper dynamic expectation of a given variable prefix.

  Parameters
  ----------
  varName : str
      the variable name prefix which upper expectation we want.

  Returns
  -------
  tuple[float, ...]
      the upper expectation of the variable at each time step.

  Warnings
  --------
  ``dynamicExpMax`` is deprecated after 3.5.1, use `pyagrum.CNMonteCarloSampling.dynamicExpectationMax` instead.
  """
  import warnings

  warnings.warn(
    "dynamicExpMax is deprecated after 3.5.1, use dynamicExpectationMax instead", DeprecationWarning, stacklevel=2
  )
  return self.dynamicExpectationMax(varName)

def CN(self) -> pyagrum.CredalNet:
  """
  Return the credal network used by this inference engine.

  Returns
  -------
  pyagrum.CredalNet
      the credal network

  Warnings
  --------
  ``CN`` is deprecated after 3.5.1, use `pyagrum.CNMonteCarloSampling.credalNet` instead.
  """
  import warnings

  warnings.warn("CN is deprecated after 3.5.1, use credalNet instead", DeprecationWarning, stacklevel=2)
  return self.credalNet()

def insertModalsFile(self, path: str) -> None:
  """
  Gives numerical values to the states of variables, read from a file, to compute the bounds of their expectations.

  Each line of the file is the name of a variable followed by the value of each of its states. These values replace
  the values of a numerical variable.

  Parameters
  ----------
  path : str
      The path to the file.

  Raises
  ------
  pyagrum.OperationNotAllowed
      If the file can not be read.
  pyagrum.NotFound
      If a name is neither a variable nor the prefix ``X`` of the variables ``X_0``, ``X_1``... of a dynamic credal
      network (nothing is changed).
  pyagrum.InvalidArgument
      If the number of values is not the number of states of the variable (nothing is changed).

  Warnings
  --------
  ``insertModalsFile`` is deprecated after 3.5.1: the expectations use the values of the numerical variables
  (`pyagrum.RangeVariable`, `pyagrum.IntegerVariable`, `pyagrum.NumericalDiscreteVariable`,
  `pyagrum.DiscretizedVariable`).
  """
  import warnings

  warnings.warn(
    "insertModalsFile is deprecated after 3.5.1, the expectations use the values of the numerical variables",
    DeprecationWarning,
    stacklevel=2,
  )
  self._insertModalsFile(path)
%}
}
%enddef

IMPROVE_CN_INFERENCE_API(CNLoopyPropagation)
IMPROVE_CN_INFERENCE_API(CNMonteCarloSampling)
IMPROVE_CN_INFERENCE_API(CNGL2U)
DEPRECATED_CN_INFERENCE_API(CNLoopyPropagation)
DEPRECATED_CN_INFERENCE_API(CNMonteCarloSampling)

// the deprecated setRepetitiveInd is defined in %pythoncode (with a DeprecationWarning)
%ignore gum::credal::CNMonteCarloSampling::setRepetitiveInd;
%ignore gum::credal::CNMonteCarloSampling::repetitiveInd;
%extend gum::credal::CNMonteCarloSampling<double> {
  %pythoncode %{
def setRepetitiveInd(self, flag: bool) -> None:
  """
  Parameters
  ----------
  flag : bool
      True if repetitive independence is to be used, false otherwise. Only useful with dynamic networks.

  Raises
  ------
  pyagrum.InvalidArgument
      If ``flag`` is True and the credal network is not dynamic.

  Warnings
  --------
  ``setRepetitiveInd`` is deprecated after 3.5.1, use `pyagrum.CNMonteCarloSampling.setRepetitiveIndependence`
  instead.
  """
  import warnings

  warnings.warn(
    "setRepetitiveInd is deprecated after 3.5.1, use setRepetitiveIndependence instead",
    DeprecationWarning,
    stacklevel=2,
  )
  self.setRepetitiveIndependence(flag)
%}
}
%extend gum::credal::CNLoopyPropagation<double> {
  %pythoncode %{
def setRepetitiveInd(self, flag: bool) -> None:
  """
  This method has no effect: `pyagrum.CNLoopyPropagation` does not use the repetitive independence.

  Parameters
  ----------
  flag : bool
      ignored

  Warnings
  --------
  ``setRepetitiveInd`` is deprecated after 3.5.1: only `pyagrum.CNMonteCarloSampling` uses the repetitive independence
  (see `pyagrum.CNMonteCarloSampling.setRepetitiveIndependence`).
  """
  import warnings

  warnings.warn(
    "setRepetitiveInd is deprecated after 3.5.1: it has no effect on CNLoopyPropagation, use CNMonteCarloSampling",
    DeprecationWarning,
    stacklevel=2,
  )
%}
}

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

  The file written is ``path`` whose extension is replaced by ``.res``: ``saveInference("out.txt")`` writes
  ``out.res``. If ``path`` ends with ``.evi``, this evidence file is copied at the
  beginning of the result file.

  Parameters
  ----------
  path : str
      The path giving the name of the result file (see above).

  Raises
  ------
  pyagrum.OperationNotAllowed
      If the results are not up to date (see ``makeInference``).
  pyagrum.NotFound
      If the result file can not be written, or if the ``.evi`` file can not be read.

  Warnings
  --------
  ``saveInference`` is deprecated after 3.5.0, use `pyagrum.CNLoopyPropagation.posteriorMin` and
  `pyagrum.CNLoopyPropagation.posteriorMax` instead.
  """
  import warnings

  warnings.warn(
    "saveInference is deprecated after 3.5.0, use posteriorMin and posteriorMax instead", DeprecationWarning, stacklevel=2
  )
  self._saveInference(path)
%}
}

// the deprecated members of CredalNet are defined in %pythoncode (with a DeprecationWarning)
%ignore gum::credal::CredalNet::src_bn;
%ignore gum::credal::CredalNet::current_bn;
%ignore gum::credal::CredalNet::credalNet_srcCpt;
%ignore gum::credal::CredalNet::credalNet_currentCpt;
%ignore gum::credal::CredalNet::get_binaryCPT_min;
%ignore gum::credal::CredalNet::get_binaryCPT_max;
%ignore gum::credal::CredalNet::computeBinaryCPTMinMax;
%ignore gum::credal::CredalNet::hasComputedBinaryCPTMinMax;
%ignore gum::credal::CredalNet::saveBNsMinMax;
%ignore gum::credal::CredalNet::setCPTs;
%ignore gum::credal::CredalNet::setCPT;
%ignore gum::credal::CredalNet::fillConstraints;
%ignore gum::credal::CredalNet::fillConstraint;
%ignore gum::credal::CredalNet::instantiation;
%ignore gum::credal::CredalNet::bnToCredal;
%ignore gum::credal::CredalNet::intervalToCredal;
%ignore gum::credal::CredalNet::idmLearning;
%ignore gum::credal::CredalNet::approximatedBinarization;
%ignore gum::credal::CredalNet::currentNodeType;
%ignore gum::credal::CredalNet::NodeType::Indic;
%ignore gum::credal::CredalNet::epsilonMin;
%ignore gum::credal::CredalNet::epsilonMax;
%ignore gum::credal::CredalNet::epsilonMean;
// the linear constraints of a credal set: a tuple (A, b, Aeq, beq) in Python (%pythoncode)
// the struct only: the value CredalSetSpecification::LinearConstraints has the same name
%rename("$ignore", %$isclass) gum::credal::CredalNet::LinearConstraints;
%ignore gum::credal::CredalNet::linearConstraints;
// the public setLinearConstraints (%pythoncode) accepts any sequence of numbers (numpy arrays...)
%rename(_setLinearConstraints) gum::credal::CredalNet::setLinearConstraints;
// the row of a credal set may be given in Python by the values of the parents (a dict)
%pythonprepend gum::credal::CredalNet<double>::setVertices %{
  args = _cnEntryArgs(self, args)
%}
%pythonprepend gum::credal::CredalNet<double>::setInterval %{
  args = _cnEntryArgs(self, args)
%}
%pythonprepend gum::credal::CredalNet<double>::credalSetSpecification %{
  args = _cnEntryArgs(self, args)
%}
%pythonprepend gum::credal::CredalNet<double>::linearConstraintsToString %{
  args = _cnEntryArgs(self, args)
%}
%pythoncode %{
def _cnEntry(cn, node, entry):
  """The row of a credal set of node: an int, or an instantiation of its CPT (built from a dict {parent: value})."""
  if not isinstance(entry, dict):
    return entry.__index__() if hasattr(entry, "__index__") else entry  # an integer of numpy is not an int
  bn = cn.srcBN()
  id = bn.idFromName(node) if isinstance(node, str) else node
  for name in entry:
    bn.idFromName(name)  # NotFound if no variable has this name
  parents = sorted(bn.variable(p).name() for p in bn.parents(id))
  if sorted(entry) != parents:
    raise pyagrum.InvalidArgument(
      f"the credal sets of '{bn.variable(id).name()}' are given by the values of its parents {parents}, "
      f"not {sorted(entry)}"
    )
  return cn.cptInstantiation(id).fromdict(entry)

def _cnEntryArgs(cn, args):
  """args (node, entry, ...) with the entry converted by _cnEntry."""
  if len(args) > 1:
    return (args[0], _cnEntry(cn, args[0], args[1]), *args[2:])
  return args

def _linearConstraintsFromText(labels, constraints):
  """The rows (A, b, Aeq, beq) of linear constraints written with P(label), for a variable with these labels."""
  import ast

  n = len(labels)

  def notLinear(text):
    return pyagrum.ArgumentError(f"'{text}' is not a linear constraint on the probabilities P(label)")

  def isNumber(node):
    return isinstance(node, ast.Constant) and type(node.value) in (int, float)

  def isSigned(node):
    return isinstance(node, ast.UnaryOp) and isinstance(node.op, (ast.UAdd, ast.USub))

  def index(node, text):
    if isinstance(node, ast.Constant) and isinstance(node.value, str):
      label = node.value
    else:
      # the label as it is written (-1, 0.10, True...), before the value read by Python
      label = ast.get_source_segment(text.strip(), node)
      if label not in labels:
        if isinstance(node, ast.Name):
          label = node.id
        elif isNumber(node):
          label = str(node.value)
        elif isSigned(node) and isNumber(node.operand):
          label = str(-node.operand.value if isinstance(node.op, ast.USub) else node.operand.value)
        else:
          raise pyagrum.ArgumentError(f"'{text}': P(...) expects the label of a value")
    if label not in labels:
      raise pyagrum.NotFound(f"'{text}': '{label}' is not a label of the variable ({', '.join(labels)})")
    return labels.index(label)

  def linear(node, text):
    # a linear expression as (coefficients of the probabilities, constant)
    if isNumber(node):
      try:
        return [0.0] * n, float(node.value)
      except OverflowError:
        raise pyagrum.ArgumentError(f"'{text}': a number is too large") from None
    if isSigned(node):
      coefs, cst = linear(node.operand, text)
      sign = -1.0 if isinstance(node.op, ast.USub) else 1.0
      return [sign * c for c in coefs], sign * cst
    if isinstance(node, ast.Call) and isinstance(node.func, ast.Name) and node.func.id == "P":
      if len(node.args) != 1 or node.keywords:
        raise pyagrum.ArgumentError(f"'{text}': P(...) expects one label")
      coefs = [0.0] * n
      coefs[index(node.args[0], text)] = 1.0
      return coefs, 0.0
    if isinstance(node, ast.BinOp):
      lc, lk = linear(node.left, text)
      rc, rk = linear(node.right, text)
      if isinstance(node.op, (ast.Add, ast.Sub)):
        s = 1.0 if isinstance(node.op, ast.Add) else -1.0
        return [x + s * y for x, y in zip(lc, rc)], lk + s * rk
      if isinstance(node.op, ast.Mult) and not any(lc):
        return [lk * y for y in rc], lk * rk
      if isinstance(node.op, ast.Mult) and not any(rc):
        return [rk * x for x in lc], rk * lk
      if isinstance(node.op, ast.Div) and not any(rc) and rk != 0:
        return [x / rk for x in lc], lk / rk
    raise notLinear(text)

  A, b, Aeq, beq = [], [], [], []
  for text in constraints:
    try:
      tree = ast.parse(text.strip(), mode="eval").body
      if not isinstance(tree, ast.Compare):
        raise pyagrum.ArgumentError(f"'{text}' is not a constraint: use <=, >= or ==")
      sides = [linear(side, text) for side in [tree.left, *tree.comparators]]
    except (SyntaxError, ValueError):  # ValueError: a null character, for some versions of Python
      raise notLinear(text) from None
    except (RecursionError, MemoryError):
      raise pyagrum.ArgumentError(f"'{text[:40]}...': the constraint is too long or too nested") from None
    # a chained comparison (0.1 <= P(a) <= 0.5) gives one row per comparison
    for (lc, lk), op, (rc, rk) in zip(sides, tree.ops, sides[1:]):
      diff = [x - y for x, y in zip(lc, rc)]
      if isinstance(op, ast.LtE):
        A.append(diff)
        b.append(rk - lk)
      elif isinstance(op, ast.GtE):
        A.append([-d for d in diff])
        b.append(lk - rk)
      elif isinstance(op, ast.Eq):
        Aeq.append(diff)
        beq.append(rk - lk)
      else:
        raise pyagrum.ArgumentError(f"'{text}': only <=, >= and == are allowed")
  # x + 0.0 turns the -0.0 given by the negations into 0.0
  A, Aeq = ([[x + 0.0 for x in row] for row in rows] for rows in (A, Aeq))
  return A, [x + 0.0 for x in b], Aeq, [x + 0.0 for x in beq]
%}
%{
#include <agrum/CN/io/GUM/GumCNReader.h>
#include <agrum/CN/io/GUM/GumCNWriter.h>
%}
// the bounds of the binary nodes (deprecated, defined in %pythoncode): the deprecated C++ methods are called by
// these functions only (without the deprecation warning of the compiler)
%{
#if defined(__GNUC__) || defined(__clang__)
#  pragma GCC diagnostic push
#  pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#elif defined(_MSC_VER)
#  pragma warning(push)
#  pragma warning(disable : 4996)
#endif
static void pyagrumCNComputeBinaryCPTMinMax(gum::credal::CredalNet< double >& cn) { cn.computeBinaryCPTMinMax(); }

static bool pyagrumCNHasComputedBinaryCPTMinMax(const gum::credal::CredalNet< double >& cn) {
  return cn.hasComputedBinaryCPTMinMax();
}

static const std::vector< std::vector< double > >& pyagrumCNBinaryCPT(const gum::credal::CredalNet< double >& cn,
                                                                       bool                                   lower) {
  return lower ? cn.get_binaryCPT_min() : cn.get_binaryCPT_max();
}
#if defined(__GNUC__) || defined(__clang__)
#  pragma GCC diagnostic pop
#elif defined(_MSC_VER)
#  pragma warning(pop)
#endif
%}
// the linear constraints of a credal set as a tuple of lists (A, b, Aeq, beq)
%{
static PyObject* pyagrumCNLinearConstraints(const gum::credal::CredalNet< double >::LinearConstraints& constraints) {
  const auto vector = [](const std::vector< double >& v) {
    PyObject* list = PyList_New(static_cast< Py_ssize_t >(v.size()));
    for (std::size_t i = 0; i < v.size(); ++i)
      PyList_SetItem(list, static_cast< Py_ssize_t >(i), PyFloat_FromDouble(v[i]));
    return list;
  };
  const auto matrix = [&vector](const std::vector< std::vector< double > >& m) {
    PyObject* list = PyList_New(static_cast< Py_ssize_t >(m.size()));
    for (std::size_t i = 0; i < m.size(); ++i)
      PyList_SetItem(list, static_cast< Py_ssize_t >(i), vector(m[i]));
    return list;
  };
  PyObject* res = PyTuple_New(4);   // PyTuple_SetItem steals the references
  PyTuple_SetItem(res, 0, matrix(constraints.A));
  PyTuple_SetItem(res, 1, vector(constraints.b));
  PyTuple_SetItem(res, 2, matrix(constraints.Aeq));
  PyTuple_SetItem(res, 3, vector(constraints.beq));
  return res;
}
%}
%extend gum::credal::CredalNet<double> {
  void _computeBinaryCPTMinMax() { pyagrumCNComputeBinaryCPTMinMax(*self); }
  bool _hasComputedBinaryCPTMinMax() const { return pyagrumCNHasComputedBinaryCPTMinMax(*self); }
  const std::vector< std::vector< double > >& _binaryCPT(bool lower) const { return pyagrumCNBinaryCPT(*self, lower); }

  // the linear constraints of a credal set as a tuple of lists (A, b, Aeq, beq), for linearConstraints (%pythoncode)
  PyObject* _linearConstraints(gum::NodeId id, gum::Idx entry) const {
    return pyagrumCNLinearConstraints(self->linearConstraints(id, entry));
  }
  PyObject* _linearConstraints(gum::NodeId id, const gum::Instantiation& ins) const {
    return pyagrumCNLinearConstraints(self->linearConstraints(id, ins));
  }
}

// saveGUM and saveGUMstring (%pythoncode below) keep named arguments and default indent to None
%extend gum::credal::CredalNet<double> {
  void loadGUM(std::string name, PyObject* binary=nullptr) {
    std::stringstream stream;
    gum::credal::GumCNReader< double > reader(self, name, PyAgrumHelper::isBinaryGUMFile(name, binary));
    auto nbErr = reader.proceed();
    reader.showElegantErrorsAndWarnings(stream);
    if (nbErr > 0) {
      reader.showErrorCounts(stream);
      GUM_ERROR(gum::FatalError, stream.str())
    }
  }

  void _saveGUM(std::string name, PyObject* binary=nullptr, int indent=gum::defaultJgumIndent()) {
    gum::credal::GumCNWriter< double > writer(PyAgrumHelper::isBinaryGUMFile(name, binary), indent);
    writer.write(name, *self);
  }

  std::string _saveGUMstring(int indent=gum::defaultJgumIndent()) {
    gum::credal::GumCNWriter< double > writer(false, indent);
    return writer.toString(*self);
  }

  void loadGUMstring(const std::string& content) {
    std::stringstream stream;
    gum::credal::GumCNReader< double > reader(self);
    auto nbErr = reader.proceedFromString(content);
    reader.showElegantErrorsAndWarnings(stream);
    if (nbErr > 0) {
      reader.showErrorCounts(stream);
      GUM_ERROR(gum::FatalError, stream.str())
    }
  }
}
%extend gum::credal::CredalNet<double> {
  %pythoncode %{
def setLinearConstraints(
  self,
  node: int | str,
  entry: int | pyagrum.Instantiation | dict[str, int | str],
  A: typing.Sequence[typing.Sequence[float]] | typing.Sequence[str] | str | None = None,
  b: typing.Sequence[float] | None = None,
  Aeq: typing.Sequence[typing.Sequence[float]] | None = None,
  beq: typing.Sequence[float] | None = None,
) -> None:
  """
  Set one credal set of a given node from linear constraints on its probabilities.

  The credal set of the node X given an instantiation of its parents is the set of the vectors x of probabilities of
  the values of X (positive, summing to 1) such that ``A x <= b`` and ``Aeq x = beq``. Its vertices are computed
  and set as by `pyagrum.CredalNet.setVertices`. The vertices already set for this credal set are replaced.

  The vertices are computed with fractions: each coefficient of the constraints is first rounded to a fraction, within
  ``pyagrum.config['core','epsilonStandard']`` (1e-6 by default). A bound close to this value is distorted, a smaller
  one may become 0. `pyagrum.CredalNet.setInterval` and `pyagrum.CredalNet.setAllIntervals` do not round their bounds.

  The constraints can also be written as text, ``A`` being then a list of strings such as ``"2*P(c0) <= P(c1)"``:
  ``P(label)`` is the probability of a value of X, the label being written as it is (``P(-1)``, ``P(0.10)``) or between
  quotes, needed if it is not a Python expression (``P("a b")``, ``P("]0;1]")``). The probabilities are combined by
  ``+``, ``-``, ``*`` and ``/`` with numbers and parentheses, compared by ``<=``, ``>=`` or ``==`` (chained
  comparisons such as ``"0.1 <= P(c0) <= 0.5"`` are allowed).

  Parameters
  ----------
  node : int | str
      the id or the name of the node X
  entry : int | pyagrum.Instantiation | dict[str, int | str]
      the index of the instantiation of the parents (from 0 to K - 1, the node itself excluded), an instantiation
      of the node and its parents (the value of the node is ignored), or the values of the parents
      (``{name: label or index}``, every parent given)
  A : list[list[float]] | list[str] | str | None
      the coefficients of the inequalities: one row per inequality, one column per value of X (in the order of its
      values); a numpy array is accepted. Or the constraints written as text (a string for a single one): ``b``,
      ``Aeq`` and ``beq`` are then not given
  b : list[float] | None
      the right hand sides of the inequalities (one per row of ``A``)
  Aeq : list[list[float]] | None
      the coefficients of the equalities (same layout as ``A``)
  beq : list[float] | None
      the right hand sides of the equalities (one per row of ``Aeq``)

  Raises
  ------
  pyagrum.InvalidArgument
      If the sizes of ``A``, ``b``, ``Aeq`` and ``beq`` do not match, if the constraints have no solution, or if
      ``entry`` is a dict which does not give exactly the parents.
  pyagrum.OutOfBounds
      If ``entry`` is an index which is not between 0 and K - 1.
  pyagrum.OperationNotAllowed
      If ``entry`` is an instantiation whose variables are not exactly the node and its parents.
  pyagrum.ArgumentError
      If a constraint written as text is not a linear constraint on the probabilities, or if ``b``, ``Aeq`` or
      ``beq`` is given with such constraints.
  pyagrum.NotFound
      If no variable has this name (the node, or a key of ``entry``), or if a constraint written as text uses a label
      which is not a value of X.

  Warnings
  --------
  `pyagrum.CredalNet.minBN` and `pyagrum.CredalNet.maxBN` get the envelope of the vertices (the minimum and the
  maximum of each probability), which contains more distributions than the credal set.
  """
  if isinstance(A, str):
    A = [A]
  if A is not None and len(A) > 0 and all(isinstance(c, str) for c in A):
    if b is not None or Aeq is not None or beq is not None:
      raise pyagrum.ArgumentError("setLinearConstraints: b, Aeq and beq are not given with constraints written as text")
    A, b, Aeq, beq = _linearConstraintsFromText(list(self.variable(node).labels()), A)

  def rows(m):
    return [] if m is None else [[float(c) for c in row] for row in m]

  def values(v):
    return [] if v is None else [float(x) for x in v]

  self._setLinearConstraints(node, _cnEntry(self, node, entry), rows(A), values(b), rows(Aeq), values(beq))

def linearConstraints(
  self, node: int | str, entry: int | pyagrum.Instantiation | dict[str, int | str]
) -> tuple[list[list[float]], list[float], list[list[float]], list[float]]:
  """
  The linear constraints given by `pyagrum.CredalNet.setLinearConstraints` for a credal set of a node.

  Parameters
  ----------
  node : int | str
      the id or the name of the node X
  entry : int | pyagrum.Instantiation | dict[str, int | str]
      the index of the instantiation of the parents (from 0 to K - 1, the node itself excluded), an instantiation
      of the node and its parents (the value of the node is ignored), or the values of the parents
      (``{name: label or index}``, every parent given)

  Returns
  -------
  tuple[list[list[float]], list[float], list[list[float]], list[float]]
      the rows ``(A, b, Aeq, beq)`` of the constraints ``A x <= b`` and ``Aeq x = beq`` (those written as text are
      given as rows)

  Raises
  ------
  pyagrum.NotFound
      If no variable has this name (the node, or a key of ``entry``).
  pyagrum.OutOfBounds
      If ``entry`` is an index which is not between 0 and K - 1.
  pyagrum.InvalidArgument
      If ``entry`` is a dict which does not give exactly the parents.
  pyagrum.OperationNotAllowed
      If this credal set is not given by linear constraints (see `pyagrum.CredalNet.credalSetSpecification`), or if
      ``entry`` is an instantiation whose variables are not exactly the node and its parents.
  """
  id = self.idFromName(node) if isinstance(node, str) else node
  return self._linearConstraints(id, _cnEntry(self, id, entry))

def saveBNsMinMax(self, min_path: str, max_path: str) -> None:
  """
  Save `pyagrum.CredalNet.minBN` and `pyagrum.CredalNet.maxBN` in two BIF files.

  Parameters
  ----------
  min_path : str
      the path of the file of the lower probabilities
  max_path : str
      the path of the file of the upper probabilities

  Warnings
  --------
  ``saveBNsMinMax`` is deprecated after 3.5.1: save `pyagrum.CredalNet.minBN` and `pyagrum.CredalNet.maxBN`, or the
  credal network with `pyagrum.CredalNet.saveGUM`, instead. The credal sets given by their vertices are written as their
  envelopes, which contain more distributions.
  """
  import warnings

  warnings.warn(
    "saveBNsMinMax is deprecated after 3.5.1, save minBN() and maxBN(), or saveGUM, instead",
    DeprecationWarning,
    stacklevel=2,
  )
  self.minBN().saveBIF(min_path)
  self.maxBN().saveBIF(max_path)

def src_bn(self) -> pyagrum.BayesNet:
  """
  Returns
  -------
  pyagrum.BayesNet
      the original Bayesian network (its variables are those of the credal network), used for its graph only: its
      CPTs do not matter.

  Warnings
  --------
  ``src_bn`` is deprecated after 3.5.1, use `pyagrum.CredalNet.srcBN` instead.
  """
  import warnings

  warnings.warn("src_bn is deprecated after 3.5.1, use srcBN instead", DeprecationWarning, stacklevel=2)
  return self.srcBN()

def current_bn(self) -> pyagrum.BayesNet:
  """
  Returns
  -------
  pyagrum.BayesNet
      the Bayesian network of the credal network (``srcBN()``): the binarization is internal to
      `pyagrum.CNGL2U`.

  Warnings
  --------
  ``current_bn`` is deprecated after 3.5.1, use `pyagrum.CredalNet.srcBN` instead.
  """
  import warnings

  warnings.warn(
    "current_bn is deprecated after 3.5.1, use srcBN instead (the binarization is internal to CNGL2U)",
    DeprecationWarning,
    stacklevel=2,
  )
  return self.srcBN()

def credalNet_srcCpt(self) -> dict[int, list[list[list[float]]]]:
  """
  The credal sets of the nodes, as given when the credal net was built or set.

  Returns
  -------
  dict[int, list[list[list[float]]]]
      for each node id, for each instantiation of its parents (by index), the vertices of its credal set (one list
      of probabilities per vertex)

  Warnings
  --------
  ``credalNet_srcCpt`` is deprecated after 3.5.1, use `pyagrum.CredalNet.srcCredalSets` instead.
  """
  import warnings

  warnings.warn(
    "credalNet_srcCpt is deprecated after 3.5.1, use srcCredalSets instead", DeprecationWarning, stacklevel=2
  )
  return self.srcCredalSets()

def credalNet_currentCpt(self) -> dict[int, list[list[list[float]]]]:
  """
  The credal sets of the nodes (``srcCredalSets()``): the binarization is internal to `pyagrum.CNGL2U`.

  Returns
  -------
  dict[int, list[list[list[float]]]]
      for each node id, for each instantiation of its parents (by index), the vertices of its credal set (one list
      of probabilities per vertex)

  Warnings
  --------
  ``credalNet_currentCpt`` is deprecated after 3.5.1, use `pyagrum.CredalNet.srcCredalSets` instead.
  """
  import warnings

  warnings.warn(
    "credalNet_currentCpt is deprecated after 3.5.1, use srcCredalSets instead (the binarization is internal to "
    "CNGL2U)",
    DeprecationWarning,
    stacklevel=2,
  )
  return self.srcCredalSets()

def computeBinaryCPTMinMax(self) -> None:
  """
  Store the lower and upper probabilities of the value 1 of each node of a binary credal network, nothing if a
  variable is not binary (see `pyagrum.CredalNet.get_binaryCPT_min`).

  Warnings
  --------
  ``computeBinaryCPTMinMax`` is deprecated after 3.5.1: `pyagrum.CNLoopyPropagation` computes the bounds of the
  binary nodes itself.
  """
  import warnings

  warnings.warn(
    "computeBinaryCPTMinMax is deprecated after 3.5.1, CNLoopyPropagation computes the bounds of the binary nodes itself",
    DeprecationWarning,
    stacklevel=2,
  )
  self._computeBinaryCPTMinMax()

def hasComputedBinaryCPTMinMax(self) -> bool:
  """
  Whether the lower and upper probabilities of the value 1 of the binary nodes are stored.

  Returns
  -------
  bool
      True after `pyagrum.CredalNet.computeBinaryCPTMinMax`

  Warnings
  --------
  ``hasComputedBinaryCPTMinMax`` is deprecated after 3.5.1: `pyagrum.CNLoopyPropagation` computes the bounds of the
  binary nodes itself.
  """
  import warnings

  warnings.warn(
    "hasComputedBinaryCPTMinMax is deprecated after 3.5.1, CNLoopyPropagation computes the bounds of the binary nodes "
    "itself",
    DeprecationWarning,
    stacklevel=2,
  )
  return self._hasComputedBinaryCPTMinMax()

def get_binaryCPT_min(self) -> list[list[float]]:
  """
  The lower probabilities of the value 1 of each binary node.

  Returns
  -------
  list[list[float]]
      for each node, the lower probabilities P(X=1 | pa(X)=j), one per instantiation j of its parents (empty before
      `pyagrum.CredalNet.computeBinaryCPTMinMax`, or if a variable is not binary)

  Warnings
  --------
  ``get_binaryCPT_min`` is deprecated after 3.5.1: `pyagrum.CNLoopyPropagation` computes the bounds of the binary
  nodes itself.
  """
  import warnings

  warnings.warn(
    "get_binaryCPT_min is deprecated after 3.5.1, CNLoopyPropagation computes the bounds of the binary nodes itself",
    DeprecationWarning,
    stacklevel=2,
  )
  return self._binaryCPT(True)

def get_binaryCPT_max(self) -> list[list[float]]:
  """
  The upper probabilities of the value 1 of each binary node.

  Returns
  -------
  list[list[float]]
      for each node, the upper probabilities P(X=1 | pa(X)=j), one per instantiation j of its parents (empty before
      `pyagrum.CredalNet.computeBinaryCPTMinMax`, or if a variable is not binary)

  Warnings
  --------
  ``get_binaryCPT_max`` is deprecated after 3.5.1: `pyagrum.CNLoopyPropagation` computes the bounds of the binary
  nodes itself.
  """
  import warnings

  warnings.warn(
    "get_binaryCPT_max is deprecated after 3.5.1, CNLoopyPropagation computes the bounds of the binary nodes itself",
    DeprecationWarning,
    stacklevel=2,
  )
  return self._binaryCPT(False)

def setCPTs(self, *args) -> None:
  """
  Set the vertices of the credal sets of a node, for all the instantiations of its parents.

  Warnings
  --------
  ``setCPTs`` is deprecated after 3.5.1, use `pyagrum.CredalNet.setAllVertices` instead.
  """
  import warnings

  warnings.warn("setCPTs is deprecated after 3.5.1, use setAllVertices instead", DeprecationWarning, stacklevel=2)
  self.setAllVertices(*args)

def setCPT(self, *args) -> None:
  """
  Set the vertices of the credal set of a node given an instantiation of its parents.

  Warnings
  --------
  ``setCPT`` is deprecated after 3.5.1, use `pyagrum.CredalNet.setVertices` instead.
  """
  import warnings

  warnings.warn("setCPT is deprecated after 3.5.1, use setVertices instead", DeprecationWarning, stacklevel=2)
  self.setVertices(*args)

def fillConstraints(self, *args) -> None:
  """
  Set the lower and upper probabilities of a node, for all the instantiations of its parents.

  Warnings
  --------
  ``fillConstraints`` is deprecated after 3.5.1, use `pyagrum.CredalNet.setAllIntervals` instead.
  """
  import warnings

  warnings.warn("fillConstraints is deprecated after 3.5.1, use setAllIntervals instead", DeprecationWarning, stacklevel=2)
  self.setAllIntervals(*args)

def fillConstraint(self, *args) -> None:
  """
  Set the lower and upper probabilities of a node given an instantiation of its parents.

  Warnings
  --------
  ``fillConstraint`` is deprecated after 3.5.1, use `pyagrum.CredalNet.setInterval` instead.
  """
  import warnings

  warnings.warn("fillConstraint is deprecated after 3.5.1, use setInterval instead", DeprecationWarning, stacklevel=2)
  self.setInterval(*args)

def instantiation(self, *args) -> pyagrum.Instantiation:
  """
  An instantiation of the variables of the CPT of a node.

  Warnings
  --------
  ``instantiation`` is deprecated after 3.5.1, use `pyagrum.CredalNet.cptInstantiation` instead.
  """
  import warnings

  warnings.warn("instantiation is deprecated after 3.5.1, use cptInstantiation instead", DeprecationWarning, stacklevel=2)
  return self.cptInstantiation(*args)

def bnToCredal(self, *args) -> None:
  """
  Perturb the CPTs of the Bayesian network to build the credal sets.

  Warnings
  --------
  ``bnToCredal`` is deprecated after 3.5.1, use `pyagrum.CredalNet.contaminate` instead.
  """
  import warnings

  warnings.warn("bnToCredal is deprecated after 3.5.1, use contaminate instead", DeprecationWarning, stacklevel=2)
  self.contaminate(*args)

def intervalToCredal(self) -> None:
  """
  Check the credal sets, as `pyagrum.CredalNet.checkCredalSets`.

  Warnings
  --------
  ``intervalToCredal`` is deprecated after 3.5.1: the vertices are computed when they are needed.
  """
  import warnings

  warnings.warn(
    "intervalToCredal is deprecated after 3.5.1, the vertices are computed when they are needed",
    DeprecationWarning,
    stacklevel=2,
  )
  self.checkCredalSets()

def idmLearning(self, *args) -> None:
  """
  Compute the credal sets from counts by the imprecise Dirichlet model.

  Warnings
  --------
  ``idmLearning`` is deprecated after 3.5.1, use `pyagrum.CredalNet.learnImpreciseDirichletModel` instead.
  """
  import warnings

  warnings.warn("idmLearning is deprecated after 3.5.1, use learnImpreciseDirichletModel instead", DeprecationWarning, stacklevel=2)
  self.learnImpreciseDirichletModel(*args)

def approximatedBinarization(self) -> None:
  """
  Does nothing: `pyagrum.CNLoopyPropagation` does not need a binary network, and `pyagrum.CNGL2U` binarizes the credal
  network itself (see `pyagrum.CNGL2U.binarizedCN`).

  Warnings
  --------
  ``approximatedBinarization`` is deprecated after 3.5.1 and does nothing.
  """
  import warnings

  warnings.warn(
    "approximatedBinarization is deprecated after 3.5.1 and does nothing, CNGL2U binarizes the credal net "
    "itself",
    DeprecationWarning,
    stacklevel=2,
  )

def currentNodeType(self, *args) -> int:
  """
  The type of a node (``nodeType``): the binarization is internal to `pyagrum.CNGL2U`.

  Warnings
  --------
  ``currentNodeType`` is deprecated after 3.5.1, use `pyagrum.CredalNet.nodeType` instead.
  """
  import warnings

  warnings.warn(
    "currentNodeType is deprecated after 3.5.1, use nodeType instead (the binarization is internal to "
    "CNGL2U)",
    DeprecationWarning,
    stacklevel=2,
  )
  return self.nodeType(*args)

class _DeprecatedNodeTypeIndic:
  # a class attribute whose reading warns (CredalNet.NodeType_Indic is read on the class)
  def __get__(self, obj, owner=None) -> int:
    import warnings

    warnings.warn(
      "NodeType_Indic is deprecated after 3.5.1, no network has indicator nodes any more",
      DeprecationWarning,
      stacklevel=2,
    )
    return 3

NodeType_Indic = _DeprecatedNodeTypeIndic()
"""
The type of the indicator nodes of a binarized network: `pyagrum.CredalNet.nodeType` never returns it.

Warnings
--------
``NodeType_Indic`` is deprecated after 3.5.1: no network has indicator nodes any more.
"""

def epsilonMin(self) -> float:
  """
  The lowest perturbation of the Bayesian network, set by `pyagrum.CredalNet.contaminate` or
  `pyagrum.CredalNet.learnImpreciseDirichletModel`.

  Warnings
  --------
  ``epsilonMin`` is deprecated after 3.5.1, use `pyagrum.CredalNet.perturbationMin` instead.
  """
  import warnings

  warnings.warn("epsilonMin is deprecated after 3.5.1, use perturbationMin instead", DeprecationWarning, stacklevel=2)
  return self.perturbationMin()

def epsilonMax(self) -> float:
  """
  The highest perturbation of the Bayesian network, set by `pyagrum.CredalNet.contaminate` or
  `pyagrum.CredalNet.learnImpreciseDirichletModel`.

  Warnings
  --------
  ``epsilonMax`` is deprecated after 3.5.1, use `pyagrum.CredalNet.perturbationMax` instead.
  """
  import warnings

  warnings.warn("epsilonMax is deprecated after 3.5.1, use perturbationMax instead", DeprecationWarning, stacklevel=2)
  return self.perturbationMax()

def epsilonMean(self) -> float:
  """
  The average perturbation of the Bayesian network, set by `pyagrum.CredalNet.contaminate` or
  `pyagrum.CredalNet.learnImpreciseDirichletModel`.

  Warnings
  --------
  ``epsilonMean`` is deprecated after 3.5.1, use `pyagrum.CredalNet.perturbationMean` instead.
  """
  import warnings

  warnings.warn("epsilonMean is deprecated after 3.5.1, use perturbationMean instead", DeprecationWarning, stacklevel=2)
  return self.perturbationMean()

def saveGUM(self, name: str, binary: bool | None = None, indent: int | None = None) -> None:
  """
  Save the credal network as a .jgum (text) or .bgum (binary) file.

  The credal set of each row of a CPT is written as it was given: by its vertices, its lower and upper probabilities
  or its linear constraints (see `pyagrum.CredalNet.credalSetSpecification`).

  Parameters
  ----------
  name : str
    the name of the file
  binary : bool, optional
    True for the msgpack-based .bgum binary format, False for the JSON-based .jgum text format. By default, the
    format is given by the extension of name (binary for an unknown extension).
  indent : int, optional
    JSON indentation for the .jgum text format (ignored for the binary format): -1 for the most compact output,
    N>=0 to pretty-print with N spaces. Defaults to ``pyagrum.config["core","jgumIndent"]``.

  Raises
  ------
  pyagrum.InvalidArgument
    If binary contradicts the extension (``.jgum`` or ``.bgum``) of name.

  See Also
  --------
  :ref:`jgum-bgum-format` : complete format reference
  """
  if indent is None:
    self._saveGUM(name, binary)
  else:
    self._saveGUM(name, binary, indent)

def saveGUMstring(self, indent: int | None = None) -> str:
  """
  Save the credal network as a jgum string.

  Parameters
  ----------
  indent : int, optional
    JSON indentation: -1 for the most compact output, N>=0 to pretty-print with N spaces. Defaults to
    ``pyagrum.config["core","jgumIndent"]``.

  Returns
  -------
  str
    the jgum string

  See Also
  --------
  :ref:`jgum-bgum-format` : complete format reference
  """
  if indent is None:
    return self._saveGUMstring()
  return self._saveGUMstring(indent)

def __copy__(self):
  return CredalNet(self)

def __deepcopy__(self, memo):
  return CredalNet(self)

def __getstate__(self):
  return self.saveGUMstring()

def __setstate__(self, state):
  self.__init__()
  self.loadGUMstring(state)
  return self
%}
}
