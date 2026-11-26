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







%pythoncode %{
import warnings

def availableBNExts() -> str:
  """ Give the list of all formats known by pyAgrum to save a Bayesian network.

  :return: a string which lists all suffixes for supported BN file formats.
  """
  return "bif|dsl|net|bifxml|o3prm|uai|xdsl|pkl|jgum|bgum"


def loadBN(
  filename: str,
  listeners: list[typing.Callable[[int], typing.Any]] | None = None,
  verbose: bool = False,
  **opts,
) -> BayesNet:
  """load a BN from a file with optional listeners and arguments

  Parameters
  ----------
  filename: str
      the name of the input file
  listeners: list[object]
      list of functions to execute when listening
  verbose: bool
      whether to print or not warning messages
  system: str
      (for O3PRM) name of the system to flatten in a BN
  classpath: list[str]
      (for O3PRM) list of folders containing classes

  Returns
  -------
  pyagrum.BayesNet
      a BN from a file using one of the `pyagrum.availableBNExts` suffixes.

  Raises
  ------
  pyagrum.GumIOError
      If the file is not found (``FileNotFoundError`` for a ``.pkl`` file), or if the content of a ``.bifxml`` or
      ``.xdsl`` file is not valid.
  pyagrum.FatalError
      If the content of the file is not valid (other formats).
  pyagrum.InvalidArgument
      If the extension is unknown, if a ``.o3prm`` file is loaded without ``import pyagrum.prm``, or if a listener is
      not callable.

  Notes
  -----
      Listeners could be added in order to monitor its loading.

      pkl suffix is used to load a pickled BN. In this case, listeners and options are ignored.

      jgum/bgum suffixes use the native aGrUM JSON/binary format and also ignore listeners.
  """
  bn = BayesNet()

  warns = ""
  extension = filename.split('.')[-1].upper()
  if extension == "BIF":
    warns = bn.loadBIF(filename, listeners)
  elif extension == "BIFXML":
    warns = bn.loadBIFXML(filename, listeners)
  elif extension == "DSL":
    warns = bn.loadDSL(filename, listeners)
  elif extension == "XDSL":
    warns = bn.loadXDSL(filename, listeners)
  elif extension == "NET":
    warns = bn.loadNET(filename, listeners)
  elif extension == "O3PRM":
    if not hasattr(bn, "loadO3PRM"):
      raise InvalidArgument("loading a .o3prm file requires 'import pyagrum.prm' first")
    warns = bn.loadO3PRM(filename, opts.get('system', ''),
                         opts.get('classpath', ''), listeners)
  elif extension == "UAI":
    warns = bn.loadUAI(filename, listeners)
  elif extension == "JGUM":
    bn.loadGUM(filename)
  elif extension == "BGUM":
    bn.loadGUM(filename, binary=True)
  elif extension == "PKL":
    bn = _gum_pickle_load(filename)
  else:
    raise InvalidArgument("extension " + filename.split('.')
    [-1] + " unknown. Please use among " + availableBNExts())

  if verbose:
    if len(warns) > 0:
      warnings.warn(warns)

  _gum_set_name_property(bn, filename)
  return bn



def saveBN(bn: BayesNet, filename: str, allowModificationWhenSaving: bool | None = None) -> None:
  """
  save a BN into a file using the format corresponding to one of the `pyagrum.availableBNExts` suffixes.

  Parameters
  ----------
  bn : pyagrum.BayesNet
    the BN to save
  filename : str
    the name of the output file
  allowModificationWhenSaving: bool
      whether syntax errors in the BN should throw a FatalError or can be corrected. If None, ``pyagrum.config["core","allowModificationWhenSaving"]`` is used.

  Raises
  ------
  pyagrum.InvalidArgument
      If the extension is unknown, or if a ``.o3prm`` file is saved without ``import pyagrum.prm``.

  Notes
  -----
      pkl suffix is used to save a BN using pickle. In this case, options are ignored.

      jgum/bgum suffixes use the native aGrUM JSON/binary format and also ignore ``allowModificationWhenSaving``.

  Warnings
  --------
  In the ``.jgum``, ``.bgum``, ``.bifxml`` and ``.pkl`` files, a variable whose name needs quotes (see
  `pyagrum.quoteFastName`) is written with a quoted name (``'X-ray'[3]``): pyAgrum 3.3.2 or older reads it with the
  quotes in the name.
  """
  # None: the writers use pyagrum.config["core","allowModificationWhenSaving"]
  allow = () if allowModificationWhenSaving is None else (allowModificationWhenSaving,)

  extension = filename.split('.')[-1].upper()

  if extension == "BIF":
    bn.saveBIF(filename, *allow)
  elif extension == "BIFXML":
    bn.saveBIFXML(filename, *allow)
  elif extension == "DSL":
    bn.saveDSL(filename, *allow)
  elif extension == "XDSL":
    bn.saveXDSL(filename, *allow)
  elif extension == "NET":
    bn.saveNET(filename, *allow)
  elif extension == "UAI":
    bn.saveUAI(filename, *allow)
  elif extension == "O3PRM":
    if not hasattr(bn, "saveO3PRM"):
      raise InvalidArgument("saving a .o3prm file requires 'import pyagrum.prm' first")
    bn.saveO3PRM(filename, *allow)
  elif extension == "JGUM":
    bn.saveGUM(filename)
  elif extension == "BGUM":
    bn.saveGUM(filename, binary=True)
  elif extension == "PKL":
    _gum_pickle_save(bn, filename)
  else:
    raise InvalidArgument("[pyAgrum] extension " + filename.split('.')
    [-1] + " unknown. Please use among " + availableBNExts())

def fastBN(structure: str, domain: int | str = "[2]", *, uniform: bool = False) -> BayesNet:
  """
  Create a Bayesian network with a dot-like syntax which specifies:
      - the structure 'a->b->c;b->d<-e;',
      - the type of the variables with different syntax (cf documentation),
      - names possibly between single quotes (``"'Visit Asia'->X"``).

  The conditional probability tables are drawn at random, or uniform with ``uniform=True``.

  Parameters
  ----------
  structure : str
          the string containing the specification
  domain : int or str
          the default domain size (int) or domain specification (str) for variables (default is "[2]"
  uniform : bool
          if True, every conditional probability table is uniform (no value is improbable, whatever the random
          generator), instead of random

  Returns
  -------
  pyagrum.BayesNet
          the resulting bayesian network
  """
  bn = BayesNet.fastPrototype(structure, domain)
  if uniform:
    for node in bn.nodes():
      bn.cpt(node).fillWith(1).normalizeAsCPT()
  return bn


if typing.TYPE_CHECKING:
  # optional dependency, only needed to annotate generateSample
  import pandas


@typing.overload
def generateSample(
  bn: BayesNet,
  n: int = 1,
  name_out: None = None,
  show_progress: bool = False,
  with_labels: bool = True,
  random_order: bool = True,
) -> "tuple[pandas.DataFrame, float]": ...
@typing.overload
def generateSample(
  bn: BayesNet,
  n: int,
  name_out: str,
  show_progress: bool = False,
  with_labels: bool = True,
  random_order: bool = True,
) -> float: ...
@typing.overload
def generateSample(
  bn: BayesNet,
  n: int = 1,
  *,
  name_out: str,
  show_progress: bool = False,
  with_labels: bool = True,
  random_order: bool = True,
) -> float: ...
def generateSample(
  bn: BayesNet,
  n: int = 1,
  name_out: str | None = None,
  show_progress: bool = False,
  with_labels: bool = True,
  random_order: bool = True,
) -> "float | tuple[pandas.DataFrame, float]":
  """
  generate a CSV file of samples from a bn.

  Parameters
  ----------
  bn: pyagrum.BayesNet
    the Bayes Net from which the sample is generated
  n: int
    the number of samples
  name_out: str
    the name for the output csv filename. If name_out is None, a pandas.DataFrame is generated
  show_progress: bool
    if True, show a progress bar. Default is False
  with_labels: bool
    if True, use the labels of the modalities of variables in the csv. If False, use their ids. Default is True
  random_order: bool
    if True, the columns in the csv are randomized sorted. Default is True

  Returns
  -------
  float|tuple[pandas.DataFrame,float]
    the log2-likelihood of the generated base or if name_out is None, the couple (generated pandas.DataFrame,log2-likelihood)
  """
  genere = BNDatabaseGenerator(bn)
  if show_progress:
    from tqdm import tqdm
    pbar = tqdm(total=100, desc=name_out, bar_format='{desc}: {percentage:3.0f}%|{bar}|', ncols=60)
    listen = PythonDatabaseGeneratorListener(genere)

    def whenStep(x, y):
      pbar.update(1)

    def whenStop(msg):
      pbar.close()

    listen.setWhenProgress(whenStep)
    listen.setWhenStop(whenStop)

  if random_order:
    genere.setRandomVarOrder()
  ll = genere.drawSamples(n)

  if name_out is not None:
    genere.toCSV(name_out, with_labels)

  if show_progress:
    print(f"Log2-Likelihood : {ll}")

  if name_out is not None:
    return ll
  else:
    return genere.to_pandas(with_labels), ll


def randomBN(*, n: int = 5, names: list[str] | None = None, ratio_arc: float = 1.2, domain_size: int = 2) -> BayesNet:
  """
  Creates a random BN using the (forced) keyword parameters. This function use :class:`pyagrum.BNGenerator` but the random
  variables will be named w.r.t. a topological order.

  Parameters
  ----------
  n : int
      number of nodes
  names: list[str]
      list of names
  ratio_arc: float
      number of arcs = n * ratio_arc
  domain_size: int
      the maximum domain size of the variables: each variable has a random domain size between 2 and
      ``domain_size``.

  Returns
  -------
  pyagrum.BayesNet
      the random Bayesian network

  Raises
  ------
  pyagrum.ArgumentError
      If the BN would have less than 4 nodes (given by ``n`` or by ``names``).

  Warnings
  --------
  This function has only keyword parameters (no positional).
  """
  nbr = n if names is None else len(names)
  if nbr <= 3:
    raise ArgumentError("A BN can not be randomly generated from less than 4 nodes.")

  gen = BNGenerator()
  bn = gen.generate(nbr, int(nbr * ratio_arc), domain_size)

  if names is not None:
    # try to find very rare name
    for i in bn.nodes():
      bn.changeVariableName(i, f"__{i}{i}__{i}{i}__")
    for i, nod in enumerate(bn.topologicalOrder()):
      bn.changeVariableName(nod, names[i])

  return bn


def _mutilationDistribution(var: DiscreteVariable, value: typing.Any) -> tuple[list[float], int | None]:
  """
  The distribution (or likelihood) given for ``var`` in `pyagrum.mutilateBN`, and the index of its value if this
  value is hard (None otherwise).
  """
  import math
  import numbers

  n = var.domainSize()
  if isinstance(value, (str, numbers.Integral)):  # a single value
    value = [value]
  value = list(value)

  if len(value) == 0:  # soft: equiprobability
    return [1 / n] * n, None

  if len(value) == n and all(isinstance(v, numbers.Real) and not isinstance(v, str) for v in value):
    if any(v < 0 for v in value):
      raise ValueError(f"The distribution given for '{var.name()}' has a negative value: {value}.")
    is_likelihood = all(v in (0, 1) for v in value)
    if not is_likelihood and not math.isclose(sum(value), 1):
      raise ValueError(
        f"The values given for '{var.name()}' are neither a distribution (sum = 1) nor a 0/1 likelihood: {value}."
      )
    if sum(value) == 0:
      raise ValueError(f"The likelihood given for '{var.name()}' is null: {value}.")
    ones = [i for i, v in enumerate(value) if v == 1]
    return value, (ones[0] if len(ones) == 1 and sum(value) == 1 else None)

  # a set of possible values, given by their labels or their indices
  indices = set()
  for v in value:
    if isinstance(v, str):
      if v not in var.labels():
        raise ValueError(f"'{v}' is not a label of '{var.name()}' (labels: {var.labels()}).")
      indices.add(var.labels().index(v))
    elif isinstance(v, numbers.Integral):
      if not 0 <= v < n:
        raise ValueError(f"{v} is not the index of a value of '{var.name()}' (domain size: {n}).")
      indices.add(int(v))
    else:
      raise ValueError(
        f"The values given for '{var.name()}' are neither labels, nor indices, nor a distribution of size {n}: {value}."
      )
  return [1 if i in indices else 0 for i in range(n)], (next(iter(indices)) if len(indices) == 1 else None)


def mutilateBN(
  bn: BayesNet,
  intervention: dict[str | int, typing.Any] | None = None,
  observation: dict[str | int, typing.Any] | None = None,
) -> tuple[BayesNet, dict[str, list[float]]]:
  """
  Modify the bayesian network bn to reflect the effect of interventions and/or observations on a set of variables.
  Due to the causal nature of interventions, we suppose the given bn to have a causal interpretation.
  Warning: experimental use of evidence definition

  For each variable (given by its name or its id), the intervention or the observation can be HARD (a single value)
  or SOFT, and is given as:

    - a value: a label (str) or the index of a value (int), alone or in a list of one element (``["1"]``, ``[1]``,
      ``"1"`` or ``1``), HARD;
    - an empty list: equiprobability is assumed, SOFT;
    - a list of as many numbers as values: a distribution (sum = 1, HARD if it is ``[0, ..., 1, ..., 0]``) or a 0/1
      likelihood (``[1, ..., 1, 0]``, SOFT): a list of the size of the domain is always read this way;
    - a list of several labels or indices: the values that could happen (likelihood 1 for them, 0 for the others),
      SOFT.

  A hard intervention removes the variable; a hard observation removes its arcs towards its children, whose
  CPTs are taken at the observed value. A soft intervention replaces the CPT of the variable by the (normalized)
  distribution.

  Parameters
  ----------
  bn : pyagrum.BayesNet
    A bayesian network
  intervention : dict[str | int, Any]
    set of variables on which we intervene to force the value
  observation : dict[str | int, Any]
    set of variables whose value is observed

  Returns
  -------
  inter_bn : new bayesian network reflecting the interventions and observations (pyagrum.BayesNet)
  evidence : dictionary of all evidences for future inferences (dict)

  Raises
  ------
  ValueError
    If a variable is both an intervention and an observation, or if the values given for a variable are not valid
    (unknown label, index out of the domain, negative value, list of the size of the domain which is neither a
    distribution nor a 0/1 likelihood).
  """
  if intervention is None:
    intervention = dict()

  if observation is None:
    observation = dict()

  # the variables by their names
  intervention = {bn.variable(var).name(): value for var, value in intervention.items()}
  observation = {bn.variable(var).name(): value for var, value in observation.items()}

  # Check that a variable is not an intervention and an observation
  if len(set(intervention).intersection(set(observation))) > 0:
    raise ValueError("A variable can't be an intervention and an observation")

  inter_bn = BayesNet(bn)
  evidence = dict()  # Track the new distribution to update
  list_hard = dict()  # Track the hard values

  ## Delete relations
  for typeSet, toModify in (("intervention", intervention), ("observation", observation)):
    for var, value in toModify.items():
      var_id = bn.idFromName(var)

      # Delete relations from parents for interventions
      if typeSet == "intervention":
        for par in bn.parents(var_id):
          inter_bn.eraseArc(par, var_id)

      # Determine the new distributions
      evidence[var], hard = _mutilationDistribution(bn.variable(var_id), value)

      # If hard values
      if hard is not None:
        # Track the new values
        list_hard[var] = bn.variable(var_id).label(hard)

        # Delete relation toward children
        for chi in bn.children(var_id):
          inter_bn.eraseArc(var_id, chi)

  ## Update the distributions
  for var in list(evidence):
    # Update variable if intervention
    if var in intervention:
      total = sum(evidence[var])
      inter_bn.cpt(var).fillWith([v / total for v in evidence[var]])

    # Update children if hard evidence
    if var in list_hard:
      for chi in bn.children(var):
        inter_bn.cpt(chi)[:] = bn.cpt(chi)[list_hard]

      # If intervention, remove var
      if var in intervention:
        inter_bn.erase(var)
        del evidence[var]

  return (inter_bn, evidence)


def getPosterior(
  # quoted: MarkovRandomField lives in a lazily imported submodule
  model: "BayesNet | pyagrum.MarkovRandomField",
  *,
  target: str | int,
  evs: dict[typing.Any, typing.Any] | None = None,
) -> Tensor:
  """
  Compute the posterior of a single target (variable) in a BN given evidence


  getPosterior uses a VariableElimination inference.
  If more than one target is needed with the same set of evidence or if the same
  target is needed with more than one set of evidence, this function is not
  relevant since it creates a new inference engine every time it is called.

  Parameters
  ----------
  bn : pyagrum.BayesNet or pyagrum.MarkovRandomField
    The probabilistic Graphical Model
  target: string or int
    variable name or id (forced keyword argument)
  evs:  dict[name|id:val, name|id : list[ val1, val2 ], ...]. (optional forced keyword argument)
    the (hard and soft) evidence

  Returns
  -------
    posterior (pyagrum.Tensor or other)
  """
  # local annotation: never evaluated at runtime
  inf: VariableElimination | pyagrum.ShaferShenoyMRFInference
  if isinstance(model, pyagrum.BayesNet):
    inf = pyagrum.VariableElimination(model)
  else:
    # lazy import: MarkovRandomField only lives in the pyagrum.markov_random_field extension,
    # keep the common BayesNet-only case free of it
    import pyagrum.markov_random_field as _mrf
    if isinstance(model, _mrf.MarkovRandomField):
      inf = _mrf.ShaferShenoyMRFInference(model)
    else:
      raise InvalidArgument("Argument model should be a PGM (BayesNet or MarkovRandomField")

  if evs is not None:
    inf.setEvidence(evs)
  inf.addTarget(target)
  inf.makeInference()
  # creating a new Tensor from posterior(will disappear with ie)
  posterior = pyagrum.Tensor(inf.posterior(target))
  # the Tensor holds raw pointers to the variables owned by the model: keep the model alive as long as the
  # Tensor is (otherwise gum.getPosterior(gum.fastBN(...), target=...) returns a dangling Tensor)
  posterior._model = model  # type: ignore[attr-defined]  # dynamic attribute, keeps the model alive
  return posterior

%}
