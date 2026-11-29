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





%ignore *::useK2(const Sequence< NodeId >&);
%ignore *::useK2(const std::vector< NodeId >&);
%ignore *::setForbiddenArcs;
%ignore *::setPossibleEdges(const EdgeSet&);
%ignore *::setTotalOrder(const std::vector< std::string >&);
%ignore *::setTotalOrder(const Sequence< NodeId >&);
%ignore *::setMandatoryArcs;
%ignore gum::learning::BNLearner::state() const;
%ignore gum::learning::BNLearner::EM();
%ignore gum::learning::DAG2BNLearner::approximationScheme();




%pythonprepend gum::learning::BNLearner<double>::BNLearner %{
  if type(args[0]) is not str:
    if hasattr(args[0],"to_csv") or hasattr(args[0],"write_csv"):
        import tempfile
        csvfile = tempfile.NamedTemporaryFile(delete=False)
        tmpfilename = csvfile.name
        csvfilename = tmpfilename + ".csv"
        csvfile.close()

        if hasattr(args[0],"to_csv"):
          args[0].to_csv(csvfilename,na_rep="?",index=False)
        else:
          args[0].write_csv(csvfilename,null_value="?")

        self.__init__(csvfilename,*args[1:])
        return
    else:
      raise TypeError("first argument must be a string or a DataFrame")
%}

// Renamed so that the public methods (added in %pythoncode below) keep named arguments and default their
// optional parameters to None: the library then uses the keys of the section "learning" of
// pyagrum.config (see the section learning of the configuration), while an explicit value is used as is.
%rename(_useEM) gum::learning::BNLearner::useEM;
%rename(_useEMWithRateCriterion) gum::learning::BNLearner::useEMWithRateCriterion;
%rename(_useEMWithDiffCriterion) gum::learning::BNLearner::useEMWithDiffCriterion;
%rename(_useBDeuPrior) gum::learning::BNLearner::useBDeuPrior;
%rename(_useSmoothingPrior) gum::learning::BNLearner::useSmoothingPrior;
%rename(_useDirichletPrior) gum::learning::BNLearner::useDirichletPrior;
%rename(_useLocalSearchWithTabuList) gum::learning::BNLearner::useLocalSearchWithTabuList;

// The methods returning `*this` return the calling Python object through SAFE_REFERENCE_RESULT (gum_typemaps.i).
// These two return void in C++: the Python wrapper returns self so that they can be chained too.
%pythonappend gum::learning::BNLearner<double>::setNumberOfThreads %{
        return self
%}
%pythonappend gum::learning::BNLearner<double>::copyState %{
        return self
%}

// the public functions (with the named argument knowing) are defined in %pythoncode, on top of
// the _functions below: a column is an id or a name, knowing is a column, an iterable of columns
// or None
%ignore gum::learning::BNLearner< double >::logLikelihood;
%ignore gum::learning::IBNLearner::logLikelihood;
%ignore gum::learning::BNLearner< double >::mutualInformation;
%ignore gum::learning::BNLearner< double >::correctedMutualInformation;
%ignore gum::learning::IBNLearner::mutualInformation;
%ignore gum::learning::IBNLearner::correctedMutualInformation;

%extend gum::learning::BNLearner< double > {
  PyAgrumTupleFF *_chi2(PyObject* col1, PyObject* col2, PyObject* knowing) {
    const auto res = $self->chi2(PyAgrumHelper::nodeIdFromNameOrIndex(col1, *$self),
                                 PyAgrumHelper::nodeIdFromNameOrIndex(col2, *$self),
                                 PyAgrumHelper::nodeIdVectorFromPySequenceOfIntOrString(knowing, *$self));
    return Py_BuildValue("(dd)", res.first, res.second);
  }

  PyAgrumTupleFF *_G2(PyObject* col1, PyObject* col2, PyObject* knowing) {
    const auto res = $self->G2(PyAgrumHelper::nodeIdFromNameOrIndex(col1, *$self),
                               PyAgrumHelper::nodeIdFromNameOrIndex(col2, *$self),
                               PyAgrumHelper::nodeIdVectorFromPySequenceOfIntOrString(knowing, *$self));
    return Py_BuildValue("(dd)", res.first, res.second);
  }

  double _logLikelihood(PyObject* cols, PyObject* knowing) {
    return $self->logLikelihood(PyAgrumHelper::nodeIdVectorFromPySequenceOfIntOrString(cols, *$self),
                                PyAgrumHelper::nodeIdVectorFromPySequenceOfIntOrString(knowing, *$self));
  }

  double _mutualInformation(PyObject* col1, PyObject* col2, PyObject* knowing) {
    return $self->mutualInformation(PyAgrumHelper::nodeIdFromNameOrIndex(col1, *$self),
                                    PyAgrumHelper::nodeIdFromNameOrIndex(col2, *$self),
                                    PyAgrumHelper::nodeIdVectorFromPySequenceOfIntOrString(knowing, *$self));
  }

  double _correctedMutualInformation(PyObject* col1, PyObject* col2, PyObject* knowing) {
    return $self->correctedMutualInformation(
        PyAgrumHelper::nodeIdFromNameOrIndex(col1, *$self),
        PyAgrumHelper::nodeIdFromNameOrIndex(col2, *$self),
        PyAgrumHelper::nodeIdVectorFromPySequenceOfIntOrString(knowing, *$self));
  }

  bool _EM_warning() const {
    return $self->isUsingEM() &&
      ($self->EMStateApproximationScheme() == gum::learning::BNLearner< double >::ApproximationSchemeSTATE::Stopped);
  }

  gum::learning::BNLearner< double >& setSliceOrder(PyObject * l) {
    gum::NodeProperty< gum::Size > ranks;

    if (PyList_Check(l) == 0) {
      PyErr_SetString(PyExc_TypeError,
                      "arg must be a list (of lists of int or string)");
      throw PythonErrorAlreadySet();
    }

    const Py_ssize_t nbRows = PyList_Size(l);
    for (Py_ssize_t i = 0; i < nbRows; i++) {
      PyObject* rows = PyList_GetItem(l, i);   // borrowed
      if (PyList_Check(rows) == 0) {
        PyErr_SetString(PyExc_TypeError,
                        "arg must be a list of lists (of int or string)");
        throw PythonErrorAlreadySet();
      }

      const Py_ssize_t nbNodes = PyList_Size(rows);
      for (Py_ssize_t j = 0; j < nbNodes; j++) {
        PyObject* row = PyList_GetItem(rows, j);   // borrowed
        if (PyLong_Check(row) != 0) {
          const long id = PyAgrumHelper::longFromPyObject(row);
          ranks.insert(gum::NodeId(id), i);
          continue;
        }
        std::string n=PyAgrumHelper::stringFromPyObject(row);
        if (n!="") {
          ranks.insert($self->idFromName(n),i);
          continue;
        }

        PyErr_SetString(PyExc_TypeError,
                        "arg must be a list of lists of int or string");
        throw PythonErrorAlreadySet();
      }
    }
    $self->setSliceOrder(ranks);
    return  *$self;
  }

  // the nodes may be given by ids or names (an iterable, but not a string)
  gum::learning::BNLearner< double >& setTotalOrder(PyObject * l) {
    if (PyAgrumHelper::stringFromPyObject(l) != "") {
      PyErr_SetString(PyExc_TypeError, "arg must be a list of int or string, not a string");
      throw PythonErrorAlreadySet();
    }
    PyAgrumHelper::PyOwnedRef iter(PyObject_GetIter(l));
    if (iter.get() == nullptr) throw PythonErrorAlreadySet();   // TypeError: not iterable
    gum::Sequence< gum::NodeId > order;
    while (PyObject* next = PyIter_Next(iter.get())) {
      PyAgrumHelper::PyOwnedRef item(next);
      if (PyLong_Check(item.get()) != 0) {
        const long id = PyAgrumHelper::longFromPyObject(item.get());
        order.insert(gum::NodeId(id));
        continue;
      }
      const std::string name = PyAgrumHelper::stringFromPyObject(item.get());
      if (name == "") {
        PyErr_SetString(PyExc_TypeError, "arg must be a list of int or string");
        throw PythonErrorAlreadySet();
      }
      order.insert($self->idFromName(name));
    }
    if (PyErr_Occurred()) throw PythonErrorAlreadySet();   // the iteration raised
    $self->setTotalOrder(order);
    return *$self;
  }

  gum::learning::BNLearner< double >& useK2(PyObject * l) {
    std::vector< gum::NodeId > v;

    if (PyList_Check(l) == 0) {
      PyErr_SetString(PyExc_TypeError, "arg must be a list");
      throw PythonErrorAlreadySet();
    }

    const Py_ssize_t size = PyList_Size(l);
    for (Py_ssize_t i = 0; i < size; i++) {
      PyObject* row = PyList_GetItem(l, i);   // borrowed
      if (PyLong_Check(row) != 0) {
        const long id = PyAgrumHelper::longFromPyObject(row);
        v.push_back(gum::NodeId(id));
        continue;
      }
      const std::string name = PyAgrumHelper::stringFromPyObject(row);
      if (name == "") {
        PyErr_SetString(PyExc_TypeError, "arg must be a list of int or string");
        throw PythonErrorAlreadySet();
      }
      v.push_back($self->idFromName(name));
    }

    $self->useK2(v);
    return *$self;
  }

  std::vector<gum::Arc> latentVariables() {
    return self->latentVariables();
  }

  PyAgrumDictState* state() {
    return PyAgrumHelper::PyDictFrom(
        self->state(),
        [](const auto& tuple) { return PyAgrumHelper::PyStr(std::get<0>(tuple)); },
        [](const auto& tuple) {
          return Py_BuildValue("(ss)", std::get<1>(tuple).c_str(), std::get<2>(tuple).c_str());
        });
  }

  void setPossibleEdges(PyObject * soe) {
    gum::EdgeSet set;
    PyAgrumHelper::fillEdgeSetFromPyObject(set, soe, *$self);
    $self->setPossibleEdges(set);
  }

%pythoncode {
def pseudoCount(self,vars):
    """ access to pseudo-count (priors taken into account)

    Parameters
    ----------
    vars : list[str]
      a list of name of vars to add in the pseudo_count

    Returns
    -------
    a Tensor containing this pseudo-counts

    Raises
    ------
    pyagrum.DuplicateElement
      if a variable is given twice in ``vars``
    """
    lv=[i if type(i) is str else self.nameFromId(i) for i in vars]
    counts=self.rawPseudoCount(lv)
    p=pyagrum.Tensor()
    for name in lv:
        p.add(pyagrum.RangeVariable(name,name,0,self.domainSize(name)-1))
    p.fillWith(counts)
    return p

def fitParameters(self, bn, take_into_account_score=True):
  """
  Fit the parameters of a BayesNet in place using this learner's database.

  When the database contains missing values and EM has been selected (`pyagrum.BNLearner.useEM`,
  `pyagrum.BNLearner.useEMWithRateCriterion` or `pyagrum.BNLearner.useEMWithDiffCriterion`), the CPTs
  are learnt using the EM algorithm. EM first initializes the CPTs: a CPT of bn that contains only zeroes
  is estimated from the database without taking into account the missing values, any other CPT is used
  as is. Then each CPT is randomly perturbed: ``new_CPT = (1-alpha) * CPT + alpha * random_CPT``, where
  alpha is the noise factor set by `pyagrum.BNLearner.useEM`.

  Parameters
  ----------
  bn : pyagrum.BayesNet
      the network whose CPTs will be filled (structure must match the database variables)
  take_into_account_score : bool
      if True, include the implicit prior of the structure-learning score (e.g. K2) in parameter learning,
      but only if the learner has already used its score, i.e. after a structure learning
      (e.g. `pyagrum.BNLearner.learnBN`) or a call to `pyagrum.BNLearner.score`

  Returns
  -------
  pyagrum.BNLearner
      self
  """
  if not set(self.names()).issuperset(bn.names()):
    raise Exception(f"Some variables are in the BN but not in the data : {bn.names()-set(self.names())}")

  tmp=self.learnParameters(bn,take_into_account_score)
  for n in tmp.names():
    bn.cpt(bn.idFromName(n)).fillWith(tmp.cpt(n))
  return self

def useEM(self, epsilon: float, noise: float | None = None) -> "pyagrum.BNLearner":
  """
  Sets whether we use EM for parameter learning or not, depending on the value of epsilon.

  When epsilon is equal to 0.0, EM is forbidden, else EM is used for parameter learning
  whenever the database contains missing values. In this case, its stopping criterion
  is a threshold on the log-likelihood evolution rate, i.e., if llc and llo refer to
  the log-likelihoods at the current and previous EM steps respectively, EM will stop
  when (llc - llo) / llc drops below epsilon. If you wish to be more specific on which
  stopping criterion to use, you may prefer exploiting methods ``useEMWithRateCriterion()``
  or ``useEMWithDiffCriterion()``.

  Parameters
  ----------
  epsilon : float
    if epsilon>0 then EM is used and stops whenever the relative difference between two
    consecutive log-likelihoods (log-likelihood evolution rate) drops below epsilon.

    if epsilon=0.0 then EM is not used. But if you wish to forbid the use of EM, prefer
    executing Method ``forbidEM()`` rather than useEM(0.0) as it is more unequivocal.
  noise : float, optional
    During EM's initialization, the CPTs are randomly perturbed using the following formula:
    new_CPT = (1-noise) * CPT + noise * random_CPT. Parameter noise must belong
    to interval [0,1]. By default, noise is given by ``pyagrum.config['learning', 'emNoise']`` (0.1).

  Returns
  -------
  pyagrum.BNLearner
    the BNLearner itself, so that we can chain useXXX() methods.

  Raises
  ------
  pyagrum.OutOfBounds
    if ``epsilon`` is strictly negative or if ``noise`` does not belong to interval [0,1].
  """
  if noise is None:
    self._useEM(epsilon)
  else:
    self._useEM(epsilon, noise)
  return self

def useEMWithRateCriterion(self, epsilon: float, noise: float | None = None) -> "pyagrum.BNLearner":
  """
  Enforces that EM with the log-likelihood min evolution rate stopping criterion will be
  used for parameter learning when the dataset contains missing values.

  Parameters
  ----------
  epsilon : float
    epsilon sets the approximation stopping criterion: EM stops whenever the absolute
    value of the relative difference between two consecutive log-likelihoods drops below
    epsilon (the min difference criterion is disabled). Note that epsilon should be strictly
    positive.
  noise : float, optional
    During EM's initialization, the CPTs are randomly perturbed using the following formula:
    new_CPT = (1-noise) * CPT + noise * random_CPT. Parameter noise must belong
    to interval [0,1]. By default, noise is given by ``pyagrum.config['learning', 'emNoise']`` (0.1).

  Returns
  -------
  pyagrum.BNLearner
    the BNLearner itself, so that we can chain useXXX() methods.

  Raises
  ------
  pyagrum.OutOfBounds
    if ``epsilon`` is not strictly positive or if ``noise`` does not belong to interval [0,1].
  """
  if noise is None:
    self._useEMWithRateCriterion(epsilon)
  else:
    self._useEMWithRateCriterion(epsilon, noise)
  return self

def useEMWithDiffCriterion(self, epsilon: float, noise: float | None = None) -> "pyagrum.BNLearner":
  """
  Enforces that EM with the log-likelihood min difference criterion will be used for
  parameter learning whenever the dataset contains missing values.

  Parameters
  ----------
  epsilon : float
    epsilon sets the approximation stopping criterion: EM stops whenever the
    difference between two consecutive log-likelihoods drops below
    epsilon (the min evolution rate criterion is disabled). Note that epsilon should be
    strictly positive.
  noise : float, optional
    During EM's initialization, the CPTs are randomly perturbed using the following formula:
    new_CPT = (1-noise) * CPT + noise * random_CPT. Parameter noise must belong
    to interval [0,1]. By default, noise is given by ``pyagrum.config['learning', 'emNoise']`` (0.1).

  Returns
  -------
  pyagrum.BNLearner
    the BNLearner itself, so that we can chain useXXX() methods.

  Raises
  ------
  pyagrum.OutOfBounds
    if ``epsilon`` is not strictly positive or if ``noise`` does not belong to interval [0,1].
  """
  if noise is None:
    self._useEMWithDiffCriterion(epsilon)
  else:
    self._useEMWithDiffCriterion(epsilon, noise)
  return self

def useBDeuPrior(self, weight: float | None = None) -> "pyagrum.BNLearner":
  """
  The BDeu prior adds weight to all the cells of the counting tables.
  In other words, it adds weight rows in the database with equally probable
  values.

  Parameters
  ----------
  weight : float, optional
    the prior weight, which must not be negative. By default, it is ``pyagrum.config['learning', 'priorWeight']`` (1.0).

  Returns
  -------
  pyagrum.BNLearner
    the BNLearner itself, so that we can chain useXXX() methods.

  Raises
  ------
  pyagrum.OutOfBounds
    if ``weight`` is negative.
  """
  if weight is None:
    self._useBDeuPrior()
  else:
    self._useBDeuPrior(weight)
  return self

def useSmoothingPrior(self, weight: float | None = None) -> "pyagrum.BNLearner":
  """
  Use the prior smoothing.

  Parameters
  ----------
  weight : float, optional
    the weight of the smoothing, which must not be negative. By default, it is
    ``pyagrum.config['learning', 'priorWeight']`` (1.0).

  Returns
  -------
  pyagrum.BNLearner
    the BNLearner itself, so that we can chain useXXX() methods.

  Raises
  ------
  pyagrum.OutOfBounds
    if ``weight`` is negative.
  """
  if weight is None:
    self._useSmoothingPrior()
  else:
    self._useSmoothingPrior(weight)
  return self

def useDirichletPrior(self, source, weight: float | None = None) -> "pyagrum.BNLearner":
  """
  Use the Dirichlet prior.

  Parameters
  ----------
  source : str|pyagrum.BayesNet
    the Dirichlet related source (filename of a database or a Bayesian network). The variables of a
    Bayesian network are found by their names: each column of the database must be one of them, with
    the same labels in the same order.
  weight : float, optional
    the weight of the prior (the 'size' of the corresponding 'virtual database'), which must not be negative.
    By default, it is ``pyagrum.config['learning', 'priorWeight']`` (1.0).

  Returns
  -------
  pyagrum.BNLearner
    the BNLearner itself, so that we can chain useXXX() methods.

  Raises
  ------
  pyagrum.OutOfBounds
    if ``weight`` is negative.
  pyagrum.NotFound
    if a column of the database is not a variable of the Bayesian network.
  pyagrum.InvalidArgument
    if a variable of the Bayesian network does not have the labels of its column.
  """
  if weight is None:
    self._useDirichletPrior(source)
  else:
    self._useDirichletPrior(source, weight)
  return self

def useLocalSearchWithTabuList(self, tabu_size: int | None = None, nb_decrease: int | None = None) -> "pyagrum.BNLearner":
  """
  Indicate that we wish to use a local search with tabu list

  Parameters
  ----------
  tabu_size : int, optional
    The size of the tabu list. By default, it is ``pyagrum.config['learning', 'tabuListSize']`` (100).
  nb_decrease : int, optional
    The max number of changes decreasing the score consecutively that we allow to apply.
    By default, it is ``pyagrum.config['learning', 'tabuNbDecrease']`` (2).

  Returns
  -------
  pyagrum.BNLearner
    the BNLearner itself, so that we can chain useXXX() methods.
  """
  if tabu_size is None:
    if nb_decrease is None:
      self._useLocalSearchWithTabuList()
    else:
      self._useLocalSearchWithTabuList(pyagrum.config.typed["learning", "tabuListSize"], nb_decrease)
  elif nb_decrease is None:
    self._useLocalSearchWithTabuList(tabu_size)
  else:
    self._useLocalSearchWithTabuList(tabu_size, nb_decrease)
  return self
  }
}


%define WARN_IF_MAX_INDEGREE_EXCEEDED(methodname)
%pythonappend methodname %{
  if self.maxIndegreeExceeded():
      import warnings
      warnings.warn("the learned DAG has a node with more parents than the maximum indegree (a constraint-based "
                    "algorithm does not remove the edges kept by its independence tests to satisfy it)", UserWarning, stacklevel=2)
%}
%enddef
// learnDAG is a method of IBNLearner brought in BNLearner by a using declaration
WARN_IF_MAX_INDEGREE_EXCEEDED(gum::learning::IBNLearner::learnDAG);
WARN_IF_MAX_INDEGREE_EXCEEDED(gum::learning::BNLearner<double>::learnBN);

%pythonappend gum::learning::BNLearner<double>::learnParameters %{
  if self._EM_warning():
      import warnings
      warnings.warn("\nthe learnParameters's EM algorithm has completed prematurely due to a likelihood divergence\n", UserWarning)
%}

%extend gum::learning::BNLearner< double > {
%pythoncode {
def chi2(self, col1: int | str, col2: int | str, knowing: int | str | list[int | str] | None = None) -> tuple[float, float]:
  """
  Compute the chi2 statistic and p-value of two columns of the database, given a list of other columns.

  A small p-value rejects the independence of the two columns given ``knowing``.

  Parameters
  ----------
  col1 : int | str
    the id or the name of the first column
  col2 : int | str
    the id or the name of the second column
  knowing : int | str | list[int | str], optional
    the id or the name of a conditioning column, or a list of them (a repetition is ignored)

  Returns
  -------
  tuple[float, float]
    the chi2 statistic and the associated p-value

  Raises
  ------
  pyagrum.MissingVariableInDatabase
    if a name is not a column of the database
  pyagrum.DuplicateElement
    if ``col1`` is ``col2``, or if one of them is in ``knowing``
  """
  return self._chi2(col1, col2, knowing)

def G2(self, col1: int | str, col2: int | str, knowing: int | str | list[int | str] | None = None) -> tuple[float, float]:
  """
  Compute the G2 statistic and p-value of two columns of the database, given a list of other columns.

  A small p-value rejects the independence of the two columns given ``knowing``.

  Parameters
  ----------
  col1 : int | str
    the id or the name of the first column
  col2 : int | str
    the id or the name of the second column
  knowing : int | str | list[int | str], optional
    the id or the name of a conditioning column, or a list of them (a repetition is ignored)

  Returns
  -------
  tuple[float, float]
    the G2 statistic and the associated p-value

  Raises
  ------
  pyagrum.MissingVariableInDatabase
    if a name is not a column of the database
  pyagrum.DuplicateElement
    if ``col1`` is ``col2``, or if one of them is in ``knowing``
  """
  return self._G2(col1, col2, knowing)

def logLikelihood(self, cols: int | str | list[int | str], knowing: int | str | list[int | str] | None = None) -> float:
  """
  Compute the log-likelihood of some columns of the database, given a list of other columns.

  Parameters
  ----------
  cols : int | str | list[int | str]
    the id or the name of a column of interest, or a list of them
  knowing : int | str | list[int | str], optional
    the id or the name of a conditioning column, or a list of them (a repetition is ignored)

  Returns
  -------
  float
    the log-likelihood (base 2)

  Raises
  ------
  pyagrum.MissingVariableInDatabase
    if a name is not a column of the database
  pyagrum.DuplicateElement
    if a column is given twice in ``cols``, or both in ``cols`` and ``knowing``
  """
  return self._logLikelihood(cols, knowing)

def mutualInformation(self, col1: int | str, col2: int | str, knowing: int | str | list[int | str] | None = None) -> float:
  """
  Compute the (log2) mutual information between two columns, given a list of other columns.

  Warnings
  --------
  This function gives the 'raw' mutual information. If you want a version taking into account correction and prior, use
  `pyagrum.BNLearner.correctedMutualInformation`

  Parameters
  ----------
  col1 : int | str
    the id or the name of the first column
  col2 : int | str
    the id or the name of the second column
  knowing : int | str | list[int | str], optional
    the id or the name of a conditioning column, or a list of them (a repetition is ignored)

  Returns
  -------
  float
    the log2 mutual information

  Raises
  ------
  pyagrum.MissingVariableInDatabase
    if a name is not a column of the database
  pyagrum.DuplicateElement
    if ``col1`` is ``col2``, or if one of them is in ``knowing``
  """
  return self._mutualInformation(col1, col2, knowing)

def correctedMutualInformation(self, col1: int | str, col2: int | str, knowing: int | str | list[int | str] | None = None) -> float:
  """
  Compute the corrected (log2) mutual information between two columns, given a list of other columns.

  The correction is the one chosen with ``useMDLCorrection``, ``useNMLCorrection`` or ``useNoCorrection``.

  Warnings
  --------
  This function takes into account correction and prior. If you want the 'raw' mutual information, use
  `pyagrum.BNLearner.mutualInformation`

  Parameters
  ----------
  col1 : int | str
    the id or the name of the first column
  col2 : int | str
    the id or the name of the second column
  knowing : int | str | list[int | str], optional
    the id or the name of a conditioning column, or a list of them (a repetition is ignored)

  Returns
  -------
  float
    the corrected log2 mutual information (possibly negative, because of the correction)

  Raises
  ------
  pyagrum.MissingVariableInDatabase
    if a name is not a column of the database
  pyagrum.DuplicateElement
    if ``col1`` is ``col2``, or if one of them is in ``knowing``
  """
  return self._correctedMutualInformation(col1, col2, knowing)

}
}
