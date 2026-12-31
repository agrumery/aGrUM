############################################################################
#   This file is part of the aGrUM/pyAgrum library.                        #
#                                                                          #
#   Copyright (c) 2005-2026 by                                             #
#       - Pierre-Henri WUILLEMIN(_at_LIP6)                                 #
#       - Christophe GONZALES(_at_AMU)                                     #
#                                                                          #
#   The aGrUM/pyAgrum library is free software; you can redistribute it    #
#   and/or modify it under the terms of either :                           #
#                                                                          #
#    - the GNU Lesser General Public License as published by               #
#      the Free Software Foundation, either version 3 of the License,      #
#      or (at your option) any later version,                              #
#    - the MIT license (MIT),                                              #
#    - or both in dual license, as here.                                   #
#                                                                          #
#   (see https://agrum.gitlab.io/articles/dual-licenses-lgplv3mit.html)    #
#                                                                          #
#   This aGrUM/pyAgrum library is distributed in the hope that it will be  #
#   useful, but WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,          #
#   INCLUDING BUT NOT LIMITED TO THE WARRANTIES MERCHANTABILITY or FITNESS #
#   FOR A PARTICULAR PURPOSE  AND NONINFRINGEMENT. IN NO EVENT SHALL THE   #
#   AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER #
#   LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE,        #
#   ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR  #
#   OTHER DEALINGS IN THE SOFTWARE.                                        #
#                                                                          #
#   See LICENCES for more details.                                         #
#                                                                          #
#   SPDX-FileCopyrightText: Copyright 2005-2026                            #
#       - Pierre-Henri WUILLEMIN(_at_LIP6)                                 #
#       - Christophe GONZALES(_at_AMU)                                     #
#   SPDX-License-Identifier: LGPL-3.0-or-later OR MIT                      #
#                                                                          #
#   Contact  : info_at_agrum_dot_org                                       #
#   homepage : http://agrum.gitlab.io                                      #
#   gitlab   : https://gitlab.com/agrumery/agrum                           #
#                                                                          #
############################################################################


from __future__ import annotations

import collections
import copy
import io
import warnings

import numpy
import pandas
import sklearn

import pyagrum as gum
from pyagrum.lib.discreteTypeProcessor import (
  DiscreteTypeProcessor,
  _integer_variable,
  _thresholdAndRatio,
  check_canonical_int,
  check_int,
)

from ._learningMethods import _fitChowLiu as BN_fitChowLiu
from ._learningMethods import _fitNaiveBayes as BN_fitNaiveBayes
from ._learningMethods import _fitStandard as BN_fitStandard
from ._learningMethods import _fitTAN as BN_fitTAN
from ._MBCalcul import (
  _raiseNullProbabilityRows,
  _targetWeights,
  compileMarkovBlanket,
)
from ._utils import _CalculateThreshold as CThreshold
from ._utils import _createDataFrameFromNDArrays as DataFrameFromArrays
from ._utils import _DFNames as DFNames
from ._utils import _ImplementPrior as IPrior


def createBNClassifier(
  *,
  learningMethod="MIIC",
  prior=None,
  scoringType="BIC",
  constraints=None,
  priorWeight=None,
  possibleSkeleton=None,
  DirichletCsv=None,
  TANSignificance=None,
  discretizationStrategy="quantile",
  discretizationNbBins=5,
  discretizationThreshold=None,
  discretizationRatio=None,
  usePR=False,
  beta=1,
  significant_digit=10,
):
  """
  Convenience factory that creates a BNClassifier with a DiscreteTypeProcessor built from
  simple discretization parameters (strategy, bins, threshold).

  For per-variable discretization control, create a DiscreteTypeProcessor directly and
  pass it to BNClassifier(type_processor, ...) instead.

  Parameters
  ----------
  learningMethod : str, default="MIIC"
      Possible values: Chow-Liu, NaiveBayes, TAN, MIIC, MIICMDL, MIICNML, GHC, Tabu.
  prior : str, optional
      Possible values: Smoothing, BDeu, Dirichlet, NoPrior.
  scoringType : str, default="BIC"
      Ignored for fixed-structure algorithms (Chow-Liu, TAN, NaiveBayes).
  constraints : dict, optional
      Constraints on the structure (see `pyagrum.skbn.BNClassifier`): keys "PossibleEdges", "MandatoryArcs",
      "ForbiddenArcs" and "MaxIndegree" (the maximal number of parents of a node).
  priorWeight : float, optional
      Weight of the prior. By default (None), ``pyagrum.config['learning', 'priorWeight']`` is used when the classifier is fitted.
  possibleSkeleton : pyagrum.UndiGraph, optional
      The possible skeleton of the Bayesian network. Its nodes are the ids of the nodes: the positions of the
      columns (see `pyagrum.skbn.BNClassifier`).
  DirichletCsv : str, optional
  TANSignificance : float, optional
      Level, in ]0,1], of the independence tests of the TAN classifier. By default (None),
      ``pyagrum.config['skbn', 'tanSignificance']`` is used when the classifier is fitted.
  discretizationStrategy : str, default="quantile"
      Possible values: quantile, uniform, kmeans, NML, CAIM, MDLP.
  discretizationNbBins : int, default=5
  discretizationThreshold : int, optional
      A numerical variable is discretized only if it has more distinct values than this number. By default (None),
      ``pyagrum.config['learning', 'discretizationThreshold']`` is used, unless ``discretizationRatio`` is given.
  discretizationRatio : float, optional
      In ]0,1]. If given (instead of ``discretizationThreshold``), a numerical variable is discretized only if the
      proportion of distinct values among its samples is greater than this number.
  usePR : bool, default=False
  beta : float, default=1
  significant_digit : int, default=10
  """

  discretizationThreshold, discretizationRatio = _thresholdAndRatio(discretizationThreshold, discretizationRatio)
  type_processor = DiscreteTypeProcessor(
    defaultDiscretizationMethod=discretizationStrategy,
    defaultNumberOfBins=discretizationNbBins,
    discretizationThreshold=discretizationThreshold,
    discretizationRatio=discretizationRatio,
  )
  return BNClassifier(
    type_processor=type_processor,
    learningMethod=learningMethod,
    prior=prior,
    scoringType=scoringType,
    constraints=constraints,
    priorWeight=priorWeight,
    possibleSkeleton=possibleSkeleton,
    DirichletCsv=DirichletCsv,
    TANSignificance=TANSignificance,
    usePR=usePR,
    beta=beta,
    significant_digit=significant_digit,
  )


def _checkTANSignificance(significance):
  if not 0 < significance <= 1:
    raise ValueError(f"TANSignificance must be in ]0,1] (got {significance})")


def _bestTypedVal(v: gum.DiscreteVariable, idx: int) -> str | int | float:
  match v.varType():
    case gum.VarType_DISCRETIZED | gum.VarType_LABELIZED:
      return v.label(idx)
    case gum.VarType_INTEGER | gum.VarType_RANGE:
      return int(v.numerical(idx))
    case gum.VarType_NUMERICAL:
      return float(v.numerical(idx))
    case _:
      raise gum.NotFound("This type of variable does not exist yet.")


class BNClassifier(sklearn.base.ClassifierMixin, sklearn.base.BaseEstimator):
  """
  Represents a (scikit-learn compliant) classifier which uses a BN to classify. A BNClassifier is build using

   - a Bayesian network,
   - a database and a learning algorithm and parameters
   - the use of DiscreteTypeProcessor to discretize with different algorithms some variables.

  The classifier can be used to predict the class of new data.

  The id of a node of the Bayesian network (``bn_``, ``possibleSkeleton``, the ids in ``constraints``) is the
  position of its column in the data given by the user:

   - `pyagrum.skbn.BNClassifier.fit`: the column ``i`` of ``X`` has the id ``i``, the target the id ``X.shape[1]``;
   - `pyagrum.skbn.BNClassifier.fitFromTabular`: the column ``j`` of ``data``, the target included, has the id ``j``.

  A constant column is not a variable (it is removed, with a warning): its id is unused, the other ids do not move.
  The ids of ``bn_`` are therefore not necessarily contiguous.

  Parameters
  ----------
            type_processor: pyagrum.lib.discreteTypeProcessor.DiscreteTypeProcessor
                The processor which gives the type of each variable and discretizes the continuous ones (see
                ``createBNClassifier(...)`` to build one from simple discretization parameters).

            learningMethod: str
                A string designating which learning algorithm we want to use. Possible values are: Chow-Liu,
                NaiveBayes, TAN, MIIC, MIICMDL, MIICNML, GHC, Tabu.
                GHC designates Greedy Hill Climbing.
                MIIC designates Multivariate Information based Inductive Causation; MIICMDL and MIICNML use MIIC with
                the MDL or the NML correction.
                TAN designates Tree-augmented NaiveBayes
                Tabu designates Tabu list searching

            prior: str
                A string designating the type of prior we want to use. Possible values are Smoothing,
                BDeu, Dirichlet and NoPrior .
                Note: if using Dirichlet smoothing DirichletCsv cannot be set to none
                By default (when prior is None) : a smoothing(0.01) is applied.

            scoringType: str
                A string designating the scoring method we want to use. Since scoring is used while constructing the
                network and not when learning its parameters, the scoring will be ignored if using a learning algorithm
                with a fixed network structure such as Chow-Liu, TAN or NaiveBayes.
                possible values are:  AIC, BIC, BD, BDeu, fNML, K2, Log2
                AIC means Akaike information criterion
                BIC means Bayesian Information criterion
                BD means Bayesian-Dirichlet scoring
                BDeu means Bayesian-Dirichlet equivalent uniform
                fNML means factorized normalized maximum likelihood
                Log2 means log2 likelihood ratio test

            constraints: dict()
                A dictionary designating the constraints that we want to put on the structure of the Bayesian network.
                Ignored if using a learning algorithm where the structure is fixed such as TAN or NaiveBayes.
                the keys of the dictionary should be the strings "PossibleEdges" , "MandatoryArcs", "ForbiddenArcs"
                and "MaxIndegree".
                The format of the values should be a tuple of strings (tail,head) which designates the string arc from
                tail to head. For example if we put the value ("x0"."y") in MandatoryArcs the network will surely have
                an arc going from x0 to y. The value of MaxIndegree is the maximal number of parents of a node (an
                int >= 1, see `pyagrum.BNLearner.setMaxIndegree`): it bounds the size of the CPTs.

                Note: PossibleEdge allows between nodes x and y allows for either (x,y) or (y,x) (or none of them)
                to be added to the Bayesian network, while the others are not symmetric. A node can also be given by
                its id (the position of its column, see the ids of the nodes in `pyagrum.skbn.BNClassifier`).

            priorWeight: double
                The weight used for a prior. If None, ``pyagrum.config['learning', 'priorWeight']`` is used.

            possibleSkeleton: pyagrum.UndiGraph
                An undirected graph that serves as a possible skeleton for the Bayesian network. Its nodes are the
                ids of the nodes (the positions of the columns, see `pyagrum.skbn.BNClassifier`).

            DirichletCsv: str
                the file name of the csv file we want to use for the dirichlet prior. Will be ignored if prior is not
                set to Dirichlet.

            TANSignificance: float
                The level, in ]0,1], of the independence tests of the TAN classifier: a feature is kept if its
                dependence on the class is significant, an edge between two features is a candidate for the tree if
                their dependence given the class is significant (selective TAN). With 1, every feature and every edge
                is kept (TAN of Friedman et al.). The dropped features stay in the network as isolated nodes; if no
                feature is kept, a warning is emitted and the classifier predicts the prior of the class. If None,
                ``pyagrum.config['skbn', 'tanSignificance']`` is used when the classifier is fitted. Ignored by the
                other learning methods.

            usePR: bool
                indicates if the threshold to choose is Precision-Recall curve's threshold or ROC's threshold by
                default.
                ROC curves should be used when there are roughly equal numbers of observations for each class.
                Precision-Recall curves should be used when there is a moderate to large class imbalance especially for
                the target's class.

            beta: float
                if you choose the Precision-Recall curve's threshold, the F-beta score is maximized. By default, beta=1
                to have the F1 score. A value inferior of 1 will give more weight to precision. A value superior of 1
                will give more weight to recall. For example, beta = 0.5 makes precision twice as important as recall,
                while beta = 2 does the opposite.

            significant_digit:
                number of significant digits when computing probabilities
  """

  def __init__(
    self,
    *,
    type_processor,
    learningMethod="MIIC",
    prior=None,
    scoringType="BIC",
    constraints=None,
    priorWeight=None,
    possibleSkeleton=None,
    DirichletCsv=None,
    TANSignificance=None,
    usePR=False,
    beta=1,
    significant_digit=10,
  ):
    """
    Parameters
    ----------
            type_processor: pyagrum.lib.discreteTypeProcessor.DiscreteTypeProcessor
                The processor which gives the type of each variable and discretizes the continuous ones (see
                ``createBNClassifier(...)`` to build one from simple discretization parameters).

            learningMethod: str
                A string designating which learning algorithm we want to use. Possible values are: Chow-Liu,
                NaiveBayes, TAN, MIIC, MIICMDL, MIICNML, GHC, Tabu.
                GHC designates Greedy Hill Climbing.
                MIIC designates Multivariate Information based Inductive Causation; MIICMDL and MIICNML use MIIC with
                the MDL or the NML correction.
                TAN designates Tree-augmented NaiveBayes
                Tabu designates Tabu list searching

            prior: str
                A string designating the type of prior we want to use. Possible values are Smoothing, BDeu ,
                Dirichlet and NoPrior.
                Note: if using Dirichlet smoothing DirichletCsv cannot be set to none

            scoringType: str
                A string designating the type of scoring we want to use. Since scoring is used while constructing the
                network and not when learning its parameters, the scoring will be ignored if using a learning algorithm
                with a fixed network structure such as Chow-Liu, TAN or NaiveBayes.
                possible values are:  AIC, BIC, BD, BDeu, fNML, K2, Log2
                AIC means Akaike information criterion
                BIC means Bayesian Information criterion
                BD means Bayesian-Dirichlet scoring
                BDeu means Bayesian-Dirichlet equivalent uniform
                fNML means factorized normalized maximum likelihood
                Log2 means log2 likelihood ratio test

            constraints: dict()
                A dictionary designating the constraints that we want to put on the structure of the Bayesian network.
                Ignored if using a learning algorithm where the structure is fixed such as TAN or NaiveBayes.
                the keys of the dictionary should be the strings "PossibleEdges" , "MandatoryArcs", "ForbiddenArcs"
                and "MaxIndegree".
                The format of the values should be a tuple of strings (tail,head) which designates the string arc from
                tail to head. For example if we put the value ("x0"."y") in MandatoryArcs the network will surely have
                an arc going from x0 to y. The value of MaxIndegree is the maximal number of parents of a node (an
                int >= 1, see `pyagrum.BNLearner.setMaxIndegree`): it bounds the size of the CPTs.
                Note: PossibleEdges allows for both (tail,head) and (head,tail) to be added to the Bayesian network,
                while the others are not symmetric. A node can also be given by its id (the position of its column,
                see the ids of the nodes in `pyagrum.skbn.BNClassifier`).

            priorWeight: double
                The weight used for a prior. If None, ``pyagrum.config['learning', 'priorWeight']`` is used.

            possibleSkeleton: pyagrum.UndiGraph
                An undirected graph that serves as a possible skeleton for the Bayesian network. Its nodes are the
                ids of the nodes (the positions of the columns, see `pyagrum.skbn.BNClassifier`).

            DirichletCsv: str
                the file name of the csv file we want to use for the dirichlet prior. Will be ignored if prior is not
                set to Dirichlet.

            TANSignificance: float
                The level, in ]0,1], of the independence tests of the TAN classifier: a feature is kept if its
                dependence on the class is significant, an edge between two features is a candidate for the tree if
                their dependence given the class is significant (selective TAN). With 1, every feature and every edge
                is kept (TAN of Friedman et al.). The dropped features stay in the network as isolated nodes; if no
                feature is kept, a warning is emitted and the classifier predicts the prior of the class. If None,
                ``pyagrum.config['skbn', 'tanSignificance']`` is used when the classifier is fitted. Ignored by the
                other learning methods.

            usePR: bool
                indicates if the threshold to choose is Precision-Recall curve's threshold or ROC's threshold by
                default.
                ROC curves should be used when there are roughly equal numbers of observations for each class.
                Precision-Recall curves should be used when there is a moderate to large class imbalance especially for
                the target's class.

            beta: float
                if you choose the Precision-Recall curve's threshold, the F-beta score is maximized. By default, beta=1
                to have the F1 score. A value inferior of 1 will give more weight to precision. A value superior of 1
                will give more weight to recall. For example, beta = 0.5 makes precision twice as important as recall,
                while beta = 2 does the opposite.

            significant_digit:
                number of significant digits when computing probabilities
    """

    # The method of learning used
    self.learningMethod = learningMethod

    self.usePR = usePR
    self.beta = beta

    # the type of prior used
    self.prior = prior

    # the weight used for the a prior
    self.priorWeight = priorWeight

    # the type of scoring used
    self.scoringType = scoringType

    # the constraints forced onto the structure of the Bayesian network
    self.constraints = constraints

    self.possibleSkeleton = possibleSkeleton

    self.DirichletCsv = DirichletCsv

    # checked when the classifier is fitted (scikit-learn estimators do not raise in __init__ or set_params)
    self.TANSignificance = TANSignificance

    self.significant_digit = significant_digit

    self.type_processor = type_processor

  def fit(
    self,
    X,
    y,
  ):
    """
    Fits the model to the training data provided. To fit from a CSV file or a DataFrame which contains the target,
    use `pyagrum.skbn.BNClassifier.fitFromTabular`.

    A constant column cannot be a random variable (a random variable needs at least 2 states): it is not a variable
    of the classifier, with a ``UserWarning``, and its values are ignored by the predictions (see
    `pyagrum.lib.discreteTypeProcessor.DiscreteTypeProcessor.audit`).

    Parameters
    ----------
    X : {array-like, sparse matrix} of shape (n_samples, n_features)
        Training data.
    y : array-like of shape (n_samples)
        Target values.

    Returns
    -------
    self
        Fitted BNClassifier instance.

    Raises
    ------
    ValueError
        If X or y is None, if all the columns of X are constant (no feature can be learned), or if a column named by an
        integer (``"1"``, renamed ``"X1"``) gets the name of another column.

    Notes
    -----
    The column ``i`` of ``X`` is the node of id ``i`` of ``bn_``, and the target the node of id ``X.shape[1]`` (see the
    ids of the nodes in `pyagrum.skbn.BNClassifier`).
    """
    return self._fit(X, y, None)

  def _fit(self, X, y, targetId):
    """
    fit(X, y), targetId being the position of the target among the columns of the data given to fitFromTabular (None
    for fit: the target is after the columns of X). The id of a variable is its position in these columns.
    """
    # The threshold used for predicting the class. THe algorithm calculates the probability of a certain class, the
    # classifier designates it as that class only if the probability is higher than the threshold.
    # The ROC curve is used to calculate the optimal threshold
    self.threshold_ = 0.5

    # the name of the target variable, and the one of its column in the data (None if it has no name)
    self.target_ = "y"
    self._targetColumn = None

    if X is not None and y is None:
      raise ValueError("requires y to be passed, but the target y is None")
    if X is None or y is None:
      raise ValueError(
        "fit() requires both X and y. To fit from a CSV or DataFrame, use fitFromTabular(data, targetName)."
      )

    # boolean that tells us whether this classifier is obtained from an already trained model (using the function
    # fromTrainedModel) or not
    self.fromModel_ = False
    variableNames = None
    type_processor_ = copy.deepcopy(self.type_processor)
    type_processor_.clear()

    if isinstance(y, pandas.DataFrame):  # type(y) == pandas.DataFrame:
      self._targetColumn = y.columns.tolist()[0]
      self.target_ = "Y" if check_int(self._targetColumn) else self._targetColumn
    elif type(y) is pandas.core.series.Series:
      self._targetColumn = y.name
      if y.name is not None:
        self.target_ = y.name if isinstance(y.name, str) or not check_int(y.name) else "Y"
    else:
      self.target_ = "y"

    if isinstance(X, pandas.DataFrame):
      variableNames = [f"X{x}" if check_int(x) else x for x in X.columns]
      renamed = list(zip(X.columns, variableNames))
      if self._targetColumn is not None:
        renamed.append((self._targetColumn, self.target_))
      count = collections.Counter(name for _, name in renamed)
      for column, name in renamed:
        if column != name and count[name] > 1:
          raise ValueError(
            f"The column '{column}' is renamed '{name}', which is already the name of another column: rename one of them."
          )
      X = X.astype(object)

    # verifies the shape of the two arrays
    X, y = sklearn.utils.validation.validate_data(self, X, y, dtype=None, accept_sparse=False)
    X = X.astype(object)

    d = X.shape[1]

    if variableNames is None:
      variableNames = ["x" + str(i) for i in range(d)]

    # dict(str:int)
    # The keys of this dictionary are the names of the variables. The value associated to each name is
    # the index of the variable.
    self.variableNameIndexDictionary_ = dict()

    for i in range(d):
      self.variableNameIndexDictionary_[variableNames[i]] = i

    sklearn.utils.multiclass.check_classification_targets(y)

    # the type of the target variable
    self.targetType_ = y.dtype

    self.classes_ = numpy.unique(y)

    if len(self.classes_) == 1:
      raise ValueError("There is only 1 class for Y in the data provided")
    if len(self.classes_) > 10:
      warnings.warn(
        f"A classifier with too many possible values for Y (here : {self.classes_})"
        "in the data provided is not meaningfull ("
        "please use regression methods instead)."
      )

    # Used to stock the Bayesian network learned
    self.bn_ = gum.BayesNet("Template")

    if all(map(check_canonical_int, self.classes_)):
      var = _integer_variable(self.target_, self.classes_)
    else:
      var = gum.LabelizedVariable(self.target_, "", [str(v) for v in self.classes_])
    self.bn_.add(var, d if targetId is None else targetId)  # after the columns of X, or its column in the data

    # a constant column cannot be a variable: it is removed (with a warning), but it keeps its index in X
    variables = type_processor_._createVariables({variableNames[i]: X[:, i] for i in range(d)}, y, self.classes_)
    if len(variables) == 0:
      raise ValueError("No feature can be learned: all the columns of X are constant.")
    variableNames = [var.name() for var in variables]
    Xv = X[:, [self.variableNameIndexDictionary_[name] for name in variableNames]]
    # the id of a variable is its position in the columns given by the user, even when a constant column is removed
    # (the ids of possibleSkeleton): the column i of X, or of the data given to fitFromTabular without its target
    for var in variables:
      i = self.variableNameIndexDictionary_[var.name()]
      self.bn_.add(var, i if targetId is None or i < targetId else i + 1)

    data = DataFrameFromArrays(X, y, self.target_, self.variableNameIndexDictionary_)

    # An object used to stock the learner object from pyagrum
    self.learner_ = gum.BNLearner(data, self.bn_)

    IPrior(self.prior, self.learner_, self.priorWeight, self.DirichletCsv)

    if self.learningMethod == "NaiveBayes":
      self.bn_ = BN_fitNaiveBayes(Xv, y, self.bn_, self.learner_, variableNames, self.target_, self.constraints)
    elif self.learningMethod == "TAN":
      significance = (
        self.TANSignificance if self.TANSignificance is not None else gum.config.typed["skbn", "tanSignificance"]
      )
      _checkTANSignificance(significance)
      self.bn_ = BN_fitTAN(Xv, y, self.bn_, self.learner_, variableNames, self.target_, significance)
    elif self.learningMethod == "Chow-Liu":
      self.bn_ = BN_fitChowLiu(Xv, y, self.bn_, self.learner_, variableNames, self.target_)
    else:
      self.bn_ = BN_fitStandard(
        X, y, self.learner_, self.learningMethod, self.possibleSkeleton, self.scoringType, self.constraints
      )

    self.label_ = self.bn_.variableFromName(self.target_).labels()[1]

    self.MarkovBlanket_ = compileMarkovBlanket(self.bn_, self.target_)

    if len(self.classes_) == 2:
      if self.MarkovBlanket_.size() <= 1:
        self.threshold_ = 0.5
      else:
        probabilities = self._binaryProbabilities(X, self.variableNameIndexDictionary_)
        # not always classes_[1]: "10" < "9" in classes_, but not in the labels of an integer variable
        positive = self.classes_[self._labelsOfClasses().index(self.label_)]
        self.threshold_ = CThreshold(probabilities, y == positive, self.usePR, self.beta)
    return self

  def fitFromTabular(self, data, targetName):
    """
    Convenience wrapper around fit() for loading training data from a CSV file or
    a pandas DataFrame directly.

    Parameters
    ----------
    data : str or pandas.DataFrame
        Either the path to a CSV file or a pandas DataFrame containing both
        the features and the target column. A CSV file is read as by ``pandas.read_csv(data)``, which guesses the
        types: ``"01"`` or ``"+1"`` gives the integer 1, ``"NA"`` or an empty cell a missing value. To keep the
        labels as written, give the DataFrame ``pandas.read_csv(data, dtype=str, keep_default_na=False)``.
    targetName : str
        Name of the column in data that contains the target values.

    Returns
    -------
    self
        Fitted BNClassifier instance.

    Raises
    ------
    ValueError
        If data is None, targetName is None, data is neither a str nor a DataFrame, or all the columns of data
        but the target are constant.

    Warns
    -----
    UserWarning
        If a column of data is constant: it cannot be a variable and is removed (see
        `pyagrum.skbn.BNClassifier.fit`).

    Notes
    -----
    The column ``j`` of ``data``, the target included, is the node of id ``j`` of ``bn_`` (see the ids of the nodes
    in `pyagrum.skbn.BNClassifier`).
    """
    if data is None:
      raise ValueError("Data must be specified.")
    elif targetName is None:
      raise ValueError("targetName must be specified.")

    self.fromModel_ = False

    if isinstance(data, str):
      X, y = self.XYfromCSV(data, True, targetName)
      columns = pandas.read_csv(data, nrows=0).columns.tolist()
    elif isinstance(data, pandas.DataFrame):
      y = data[targetName]
      X = data.drop(targetName, axis=1)
      columns = data.columns.tolist()
    else:
      raise ValueError("data must be a csv filename or a pandas.DataFrame.")

    # the id of a variable is its column in data, the target included
    return self._fit(X, y, columns.index(targetName))

  def fromTrainedModel(
    self, bn, targetAttribute, targetModality="", copy=False, threshold=0.5, variableList=None, dtype=str
  ):
    """
    Creates a BN classifier from an already trained pyAgrum Bayesian network.

    Parameters
    ----------
    bn : pyagrum.BayesNet
        The Bayesian network we want to use for this classifier
    targetAttribute : str
        the attribute that will be the target in this classifier
    targetModality : str
        If this is a binary classifier we have to specify which modality we are looking at if the target
        attribute has more than 2 possible values
        if !="", a binary classifier is created (targetModality against all the other modalities). If the target has
        more than 2 modalities, its classes are False and True (True for targetModality), whatever dtype.
        if =="", a classifier is created that can be non-binary depending on the number of modalities
        for targetAttribute. If binary, the second one is taken as targetModality.
    copy : bool
        Indicates whether we want to put a copy of bn in the classifier, or bn itself.
    threshold : float
        The classification threshold. If the probability that the target modality is true is larger than this
        threshold we predict that modality
    variableList : list[str]
        A list of strings. variableList[i] is the name of the variable that has the index i. We use this information
        when calling predict to know which column corresponds to which variable.
        If this list is set to none, then we use the order in which the variables were added to the network.
    dtype : type
        The type of the classes: str (default), int, numpy.int32 or numpy.int64. With str, ``predict`` gives strings
        even if the labels of the target are numbers: use an integer type to compare them with integers (for instance
        in ``score``). If targetModality is given and dtype is str, ``predict`` gives booleans (True for targetModality).

    Raises
    ------
    ValueError
        If targetAttribute is not a variable of bn, targetModality is not a label of it, variableList does not give
        the other variables of bn, or dtype is not supported (or cannot represent the labels of the target).
    """

    self.fromModel_ = True

    # the set of the names of all the variables in the Bayesian network
    namesSet = set(bn.names())

    # The target specified must be a variable in the Bayesian network
    if targetAttribute not in namesSet:
      raise ValueError("the target variable does not appear in the Bayesian network")

    self.target_ = targetAttribute

    self.learner_ = None

    if copy:
      self.bn_ = gum.BayesNet(bn)
    else:
      self.bn_ = bn

    self.threshold_ = threshold

    self.MarkovBlanket_ = compileMarkovBlanket(self.bn_, self.target_)

    self.variableNameIndexDictionary_ = dict()
    # if the user specified an order for the variables then we use this order
    if variableList is not None:
      if len(namesSet) - 1 != len(variableList):
        raise ValueError("variableList should include all variables in the Bayesian network except the target")

      for i, name in enumerate(variableList):
        if name not in namesSet:
          raise ValueError("variableList includes a name that does not appear in the Bayesian network")
        self.variableNameIndexDictionary_[name] = i

    else:
      # bn.names() is a set: its order is not the one of the variables in the Bayesian network
      names = [bn.variable(i).name() for i in sorted(bn.nodes())]
      non_target_names = [n for n in names if n != self.target_]
      self.variableNameIndexDictionary_ = {name: i for i, name in enumerate(non_target_names)}

    target_labels = bn.variable(self.target_).labels()
    if targetModality != "" and targetModality not in target_labels:
      raise ValueError(
        f"targetModality '{targetModality}' is not a label of '{self.target_}' (labels: {list(target_labels)})."
      )
    self.label_ = targetModality

    if dtype not in (str, int, numpy.int32, numpy.int64):
      raise ValueError(f"dtype={dtype} is not supported by fromTrainedModel: use str (default) or int.")

    raw_classes = numpy.array(
      [self.bn_.variable(self.target_).label(i) for i in range(self.bn_.variable(self.target_).domainSize())]
    )
    try:
      self.classes_ = raw_classes.astype(dtype)
    except (ValueError, TypeError):
      raise ValueError(
        f"The classes cannot be converted to {dtype}: the labels of the target are {raw_classes.tolist()}."
      )

    # targetModality against all the other modalities: binary classifier
    if self.label_ != "" and len(self.classes_) > 2:
      self.classes_ = numpy.array([False, True])

    self.targetType_ = self.classes_.dtype

    self.n_features_in_ = len(self.variableNameIndexDictionary_)

  def changeVariableName(self, oldName, newName):
    """
    Changes the name of a variable inside the Bayesian network

    Parameters
    ----------
          oldName: str
              the old name of the variable
          newName: str
              the new name of the variable
    """
    if oldName == self.target_:
      self.bn_.changeVariableName(oldName, newName)
      self.target_ = newName
      self.MarkovBlanket_.changeVariableName(oldName, newName)
      return

    if oldName not in self.variableNameIndexDictionary_:
      raise ValueError("The oldName you have specified is not a name of a variable in the Bayesian network")
    index = self.variableNameIndexDictionary_.pop(oldName)

    self.variableNameIndexDictionary_[newName] = index

    self.bn_.changeVariableName(oldName, newName)

    if oldName in self.MarkovBlanket_.names():
      self.MarkovBlanket_.changeVariableName(oldName, newName)

  def model(self) -> gum.BayesNet:
    """
    Returns a copy of the Bayesian network used by this classifier.

    Returns
    -------
    pyagrum.BayesNet
      A copy of the underlying Bayesian network.
    """
    return gum.BayesNet(self.bn_)

  # ------------------method Markov Blanket and predict---------------------

  def _variableName(self, column):
    """The name in bn_ of a column of the data: fit renames the integers (``"1"`` is ``"X1"``, the target ``"Y"``)"""
    if getattr(self, "fromModel_", False) or not check_int(column) or self.bn_.exists(str(column)):
      return column
    if str(column) == str(getattr(self, "_targetColumn", None)):
      return self.target_
    renamed = f"X{column}"
    return renamed if renamed in self.variableNameIndexDictionary_ else column

  def _targetIn(self, columns):
    """The column of the target among columns (target_ if there is none)"""
    if self.target_ in columns:
      return self.target_
    return next((c for c in columns if self._variableName(c) == self.target_), self.target_)

  def _prepare_X(self, X: pandas.DataFrame | numpy.ndarray | str) -> tuple[numpy.ndarray, dict]:
    """Convert input X to a numpy array and build the column-name-to-index dict."""
    if isinstance(X, str):
      X, _ = self.XYfromCSV(X)

    if isinstance(X, pandas.DataFrame):
      dictName = {self._variableName(name): i for name, i in DFNames(X).items()}
      vals = X.to_numpy()
      named = True
    else:
      dictName = self.variableNameIndexDictionary_
      vals = numpy.asarray(X)
      named = False

    if self.fromModel_:
      # For named input (DataFrame/CSV), column mapping via dictName handles any layout,
      # so extra or differently-ordered columns are fine — skip sklearn's feature count check.
      # For unnamed input (ndarray), no column mapping is possible, so enforce feature count.
      if not named and vals.shape[1] != self.n_features_in_:
        raise ValueError(
          f"X has {vals.shape[1]} features, but {self.__class__.__name__} "
          f"is expecting {self.n_features_in_} features as input."
        )
      vals = vals.astype(str)
    else:
      with warnings.catch_warnings():
        # BNClassifier handles feature-name mapping via dictName independently of sklearn's tracking,
        # so mismatches between fit-time and predict-time feature name presence are harmless.
        warnings.filterwarnings("ignore", message="X does not have valid feature names", category=UserWarning)
        warnings.filterwarnings("ignore", message="X has feature names, but", category=UserWarning)
        vals = sklearn.utils.validation.validate_data(self, vals, dtype=None, reset=False)

    return vals, dictName

  def predict(self, X):
    """
    Predicts the most likely class for each row of input data, with bn's Markov Blanket

    Parameters
    ----------
    X : str or {array-like, sparse matrix} of shape (n_samples, n_features)
        test data, can be either dataFrame, matrix or name of a csv file

    Returns
    -------
    array-like of shape (n_samples,)
        Predicted classes

    Raises
    ------
    pyagrum.IncompatibleEvidence
        If rows of X have a null probability in the model (for instance a Bayesian network given to
        `pyagrum.skbn.BNClassifier.fromTrainedModel` with null parameters): every row is computed, the error gives
        the indices of these rows.
    """
    sklearn.utils.validation.check_is_fitted(self)

    X, dictName = self._prepare_X(X)

    if len(self.classes_) == 2 and self.label_:
      returned_list = self._binary_predict(X, dictName)
    else:
      returned_list = self._nary_predict(X, dictName)

    if not self.fromModel_:
      indices = {label: i for i, label in enumerate(self._labelsOfClasses())}
      returned_list = self.classes_[[indices[label] for label in returned_list]]
    else:
      returned_list = numpy.array(returned_list)
      if numpy.issubdtype(self.targetType_, numpy.number):
        returned_list = returned_list.astype(self.targetType_)
      elif self.label_ != "":
        returned_list = returned_list == self.label_

    return returned_list

  def _labelsOfClasses(self) -> list[str]:
    """
    Returns the labels of the target variable in the order of ``classes_`` (for a fitted classifier): the labels of the
    variable may be in another order (the classes "10" and "9" are sorted as strings, the labels as numbers).
    """
    if self.bn_.variable(self.target_).varType() in (gum.VarType_RANGE, gum.VarType_INTEGER):
      return [str(int(c)) for c in self.classes_]
    return [str(c) for c in self.classes_]

  @property
  def _other_labels(self) -> list[str]:
    var = self.bn_.variable(self.target_)
    return [var.label(i) for i in range(var.domainSize()) if var.label(i) != self.label_]

  def _nary_predict(self, X, dictName) -> list[str]:
    """
    For a classifier, predicts the most likely class for each row of input data, with bn's Markov Blanket

    Parameters
    ----------
    X: {array-like, sparse matrix} of shape (n_samples, n_features) or str
            test data, can be either dataFrame, matrix or name of a csv file
      the data
    dictName: Dict[str,int]
      dictionary of the name of a variable and his column in the database

    Returns
    -------
    array-like of shape (n_samples,)
      the list of predictions as label names.
    """
    var = self.MarkovBlanket_.variable(self.target_)
    # the first most probable label, for each row
    return [var.label(int(i)) for i in numpy.argmax(self._posteriors(X, dictName), axis=1)]

  def _binary_predict(self, X, dictName) -> list[str]:
    """
    For a binary classifier, predicts the most likely class for each row of input data, with bn's Markov Blanket

    Parameters
    ----------
    X: {array-like, sparse matrix} of shape (n_samples, n_features) or str
            test data, can be either dataFrame, matrix or name of a csv file
      the datas
    dictName: Dict[str,int]
      dictionary of the name of a variable and his column in the database

    Returns
    -------
    array-like of shape (n_samples,)
      the list of predictions
    """
    label0 = self._other_labels[0]
    label1 = self.label_
    return [label1 if res >= self.threshold_ else label0 for res in self._binaryProbabilities(X, dictName)]

  def _posteriors(self, X, dictName) -> numpy.ndarray:
    """
    The posterior of the target for each row of X (in the order of the labels of the target). Raises
    IncompatibleEvidence (once every row is computed) if rows have a null probability in the model.
    """
    weights = _targetWeights(X, dictName, self.MarkovBlanket_, self.target_)
    total = weights.sum(axis=1, keepdims=True)
    null_rows = numpy.flatnonzero(total == 0).tolist()
    if null_rows:
      _raiseNullProbabilityRows(self.target_, null_rows)
    return weights / total

  def _binaryProbabilities(self, X, dictName) -> list[float]:
    """
    P(target = label_ | Markov blanket) for each row of X, rounded to ``significant_digit``. Raises IncompatibleEvidence
    (once every row is computed) if rows have a null probability in the model.
    """
    column = self._posteriors(X, dictName)[:, self.MarkovBlanket_.variable(self.target_).index(self.label_)]
    # round, not numpy.round: not the same last digit
    return [round(p, self.significant_digit) for p in column.tolist()]

  # ------------------interaction with sklearn, pour ROC et Precision-Recall ---------------------

  def predict_proba(self, X):
    """
    Predicts the probability of classes for each row of input data, with bn's Markov Blanket.

    Warnings
    ---------
    For binary classifiers, the raw posterior P(target=label1 | evidence) is piecewise-linearly recalibrated so that argmax(predict_proba(X)) always
    matches predict(X), regardless of the decision threshold.
    The mapping is: p → 0.5·p/t if p < t, else 0.5 + 0.5·(p - t)/(1 - t), where t = ``self.threshold_``. When t = 0.5 the transformation is the identity.


    Parameters
    ----------
    X: str or {array-like, sparse matrix} of shape (n_samples, n_features) or str
            test data, can be either dataFrame, matrix or name of a csv file

    Returns
    -------
    array-like of shape (n_samples,)
      Predicted probability for each classes

    Raises
    ------
    pyagrum.IncompatibleEvidence
        If rows of X have a null probability in the model: every row is computed, the error gives the indices of
        these rows (see `pyagrum.skbn.BNClassifier.predict`).
    """
    sklearn.utils.validation.check_is_fitted(self)

    vals, dictName = self._prepare_X(X)

    if len(self.classes_) == 2 and self.label_:
      returned_list = []
      for res in self._binaryProbabilities(vals, dictName):
        if self.threshold_ != 0.5:
          res_cal = (
            (0.5 + 0.5 * (res - self.threshold_) / (1 - self.threshold_))
            if res >= self.threshold_
            else (0.5 * res / self.threshold_)
          )
        else:
          res_cal = res
        returned_list.append([1 - res_cal, res_cal])
      probas = numpy.array(returned_list)
    else:
      probas = self._posteriors(vals, dictName)
    if not self.fromModel_:
      # the columns follow classes_
      if len(self.classes_) == 2:
        columns = self._other_labels + [self.label_]
      else:
        columns = list(self.bn_.variable(self.target_).labels())
      probas = probas[:, [columns.index(label) for label in self._labelsOfClasses()]]

    return probas

  # ------------------ BNClassifier compatible from pyagrum to sklearn ---------------------

  def XYfromCSV(self, filename, with_labels=True, target=None):
    """
    Reads the data from a csv file and separates it into an X matrix and a y column vector.

    Parameters
    ----------
    filename: str
        the name of the csv file
    with_labels: bool
        tells us whether the csv includes the labels themselves or their indexes. With indexes (``False``), each
        index is replaced by the label of the variable of the model, and the values get the types they would have in
        the same csv written with the labels (labels ``0`` and ``1`` give integers).
    target: str or None
        The name of the column that will be put in the dataframe y. If target is None, we use the target that is
        already specified in the classifier

    Returns
    -------
    Tuple(pandas.DataFrame,pandas.Series)
        Matrix X containing the data, column-vector containing the class for each data vector in X
    """
    if getattr(self, "fromModel_", False) or not with_labels:
      # labels (or indices) kept as written: "" or "NA" is a label, "01" is not 1
      dataframe = pandas.read_csv(filename, dtype="str", keep_default_na=False)
    else:
      dataframe = pandas.read_csv(filename)
    return self._XYfromDataFrame(dataframe, with_labels, target)

  def _XYfromDataFrame(self, dataframe, with_labels, target):
    """XYfromCSV, dataframe being the content of the file"""
    if not with_labels:
      # indices of labels translated into labels; a constant column left out by fit is not a variable of bn_
      for name in dataframe.columns:
        if self.bn_.exists(self._variableName(name)):
          variable = self.bn_.variableFromName(self._variableName(name))
          dataframe[name] = dataframe[name].map(lambda i, v=variable: v.label(int(i)))
      if not getattr(self, "fromModel_", False):
        # the types guessed by pandas for the same CSV written with the labels (labels 0 and 1 give integers)
        dataframe = pandas.read_csv(io.StringIO(dataframe.to_csv(index=False)))

    if target is None:
      target = self._targetIn(dataframe.columns)
    y = dataframe[target]
    X = dataframe.drop(target, axis=1)

    if getattr(self, "fromModel_", False):
      y = y.astype("str")
      if self.label_:
        y = y == self.label_

    return X, y

  def preparedData(self, X=None, y=None, data=None):
    """
    Given an X and a y (or a data source : filename or pandas.DataFrame),
    returns a pandas.Dataframe with the prepared (especially discretized) values of the base

    Parameters
    ----------
        X: {array-like, sparse matrix} of shape (n_samples, n_features)
            training data. Warning: Raises ValueError if either filename or targetname is not None. Raises ValueError
            if y is None.
        y: array-like of shape (n_samples)
            Target values. Warning: Raises ValueError if either filename or targetname is not None. Raises ValueError
            if X is None
        data: Union[str,pandas.DataFrame]
            specifies the csv file or the DataFrame where the data values are located. Warning: Raises ValueError
            if either X or y is not None.

    Returns
    -------
      pandas.Dataframe
    """
    if self.variableNameIndexDictionary_ is None:
      raise ValueError("First, you need to fit a model !")

    targetName = self.target_
    if data is None:
      if X is None or y is None:
        raise ValueError(
          "This function should be used either as preparedData(X,y) or preparedData(data=...). You have not "
          "entered a csv file name and not specified the X and y matrices that should be used"
        )
    else:
      if targetName is None:
        raise ValueError(
          "This function should be used either as preparedData(X,y) or preparedData(data=...). The name of the "
          "target must be specified if using this function with a csv file."
        )
      if X is not None or y is not None:
        raise ValueError(
          "This function should be used either as preparedData(X,y) or preparedData(data=...). You have entered "
          "a data source and the X and y matrices at the same time."
        )

      if isinstance(data, str):
        X, y = self.XYfromCSV(data)
      else:  # pandas.DataFrame
        targetName = self._targetIn(data.columns)
        y = data[targetName]
        X = data.drop(targetName, axis=1)

    reverse = {v: k for k, v in self.variableNameIndexDictionary_.items()}
    if isinstance(X, pandas.DataFrame):
      X = X.rename(columns=self._variableName).rename(columns=reverse)
    varY = self.bn_.variable(self.target_)
    # the columns removed at fit (constant) are not variables of the classifier
    names = self.bn_.names()
    indices = [k for k in range(len(reverse)) if reverse[k] in names]
    columns = [reverse[k] for k in indices] + [self.target_]
    is_df = isinstance(X, pandas.DataFrame)

    rows = []
    for n in range(len(X)):
      ligne = []
      for k in indices:
        val = X[reverse[k]][n] if is_df else X[n][k]
        var = self.bn_.variable(reverse[k])
        ligne.append(_bestTypedVal(var, var[str(val)]))
      ligne.append(_bestTypedVal(varY, varY[str(y[n])]))
      rows.append(ligne)

    return pandas.DataFrame(rows, columns=columns)

  def __getstate__(self):
    """
    Returns the state of the object (used for pickling)

    Warnings
    --------
    This method is used for pickling and should not be called directly.
    Note that the "learning side" of the BNClassifier is not in the state which focus on the classifier itself.

    An estimator that is not fitted yet is pickled as is (parameters only, as any scikit-learn estimator).

    Returns
    -------
    the state as a dictionary.
    """
    if not hasattr(self, "bn_"):  # not fitted
      return dict(self.__dict__)
    return {
      "bn": self.bn_,
      "target": self.target_,
      "targetColumn": getattr(self, "_targetColumn", None),
      "targetType": self.targetType_,
      "label": self.label_,
      "fromModel": self.fromModel_,
      "threshold": self.threshold_,
      "variableNameIndexDictionary": self.variableNameIndexDictionary_,
      "params": self.get_params(),
      "discretizer": getattr(self, "type_processor", None),
      "classes": self.classes_,
      "n_features_in": self.n_features_in_,
    }

  def __setstate__(self, state):
    """
    Sets the state of the object (used for pickling)

    Warnings
    --------
    This method is used for pickling and should not be called directly.
    Note that the "learning side" of the BNClassifier is not in the state which focus on the classifier itself.

    Parameters
    ----------
    state : dict
      the state of the object as a dictionary

    Returns
    -------
      self
    """
    if "bn" not in state:  # not fitted (see __getstate__)
      self.__dict__.update(state)
      return self
    self.__init__(type_processor=DiscreteTypeProcessor())
    try:
      self.fromTrainedModel(bn=state["bn"], targetAttribute=state["target"], targetModality=state["label"], copy=False)
    except ValueError as e:
      # pyAgrum <= 3.4 pickled the labels "0.0" and "1.0" of a float target as the numbers 0 and 1
      raise ValueError(
        f"The classifier cannot be restored: the labels of its target '{state['target']}' were changed when it was "
        "pickled (a classifier with float classes pickled by pyAgrum <= 3.4). Fit it again."
      ) from e

    self.targetType_ = state["targetType"]
    self._targetColumn = state.get("targetColumn")  # absent before pyAgrum 3.6

    self.fromModel_ = state["fromModel"]
    self.threshold_ = state["threshold"]
    self.variableNameIndexDictionary_ = state["variableNameIndexDictionary"]
    self.set_params(**state["params"])

    if state["discretizer"] is not None:
      self.type_processor = state["discretizer"]

    self.classes_ = state["classes"]
    self.n_features_in_ = state["n_features_in"]

    return self

  def showROC_PR(self, data, *, beta=1, save_fig=False, show_progress=None, bgcolor=None):
    """
    Use the `pyagrum.lib.bn2roc` tools to create ROC and Precision-Recall curve

    Parameters
    ----------
    data: str | dataframe
        a csv filename or a DataFrame
    beta : float
        the value of beta for the F-beta score
    save_fig : bool
        whether the graph should be saved
    show_progress : bool
        ignored, deprecated after 3.5.1: there is no progress bar any more
    bgcolor: str
        HTML background color for the figure (default: None if transparent)
    """
    from pyagrum.lib import bn2roc

    bn2roc._checkShowProgress(show_progress, "BNClassifier.showROC_PR")
    bn2roc.showROC_PR(
      self.bn_,
      data,
      self.target_,
      self.label_,
      beta=beta,
      significant_digits=self.significant_digit,
      save_fig=save_fig,
      bgcolor=bgcolor,
    )
