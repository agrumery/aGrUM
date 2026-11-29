# aGrUM Changelog

## Changelog for next version

- pyAgrum

    - Bug fixes: a method returning the object itself (`BNLearner`, `KTBNLearner`, `KTBNAdaptiveLearner`,
      `KTBNGenerator`, `Tensor`, `Instantiation`, `LabelizedVariable`, `DiscretizedVariable`) returns the calling
      Python object, so that a chain can start from a temporary object: `gum.BNLearner(f).useScoreBIC().learnBN()`
      crashed (segmentation fault) and `gum.KTBNGenerator(3, 2).setGuaranteeOrder(True).generate()` never returned.
      An object returned by reference keeps its owner alive (attribute `_owner`): the variables of a `Tensor` or of an
      `Instantiation`, the model of an inference (`BN()`, `MRF()`, `influenceDiagram()`, `ktbn()`, `CN()`), the model
      of a `BNDatabaseGenerator` or of a `CredalNet`... `gum.fastBN("A->B").cpt("B").variable(1)`
      crashed (segmentation fault). An `Instantiation` built on a `Tensor` keeps it alive.
    - Bug fixes: `eraseAllTargets()` of `LazyPropagation`, `ShaferShenoyInference` and `VariableElimination` erases
      the joint targets too. `VariableElimination` gets `eraseAllJointTargets()`, `eraseAllMarginalTargets()` and
      `nbrJointTargets()`, like the other exact inferences. The documentation of `addJointTarget()` is corrected
      (a set of ids or names; the marginal targets are not changed).
    - Bug fixes: `BNClassifier`: after `fit`, `predict` gives classes of the type of `classes_` (it gave floats for
      integer classes) and the columns of `predict_proba` follow `classes_` (wrong order for numerical strings such as
      "9" and "10"). `fromTrainedModel` without `variableList` uses the order of the variables in the Bayesian network,
      as documented (the order was arbitrary and changed between two runs). Unpickling a classifier with float classes
      raises `ValueError` (its predictions were wrong). `fromTrainedModel` with `targetModality` on a target with more
      than 2 labels gives a binary classifier, as documented (2 columns in `predict_proba`, `threshold` used, classes
      False and True). Hence the ROC and PR curves of `pyagrum.lib.bn2roc` on such a target are those of the given label
      (the probability of the second label was always used).
    - Bug fixes: `hasEvidence()` without argument (does at least one node have evidence?), documented but missing in all
      the inferences, is available, also in `CLGVariableElimination`.
    - Bug fixes: `setMaxMemory()` of `LazyPropagation`, `ShaferShenoyInference`, `VariableElimination` and
      `ShaferShenoyMRFInference` takes a number of megabytes, possibly a float (an int was required, and documented as
      gigabytes while used as megabytes); `maxMemory()` gives it. Exceeding the limit, or the memory of the computer,
      raises `MemoryError` (it raised a generic `Exception`). The limit is checked only for large models (more than
      10^6 values in the cliques of the junction tree).
    - Bug fixes: the nodes can be given by their names, as documented: `BNLearner.useK2()` (ids, names or both),
      `DAG.minimalCondSet()`, `InfluenceDiagram.isIndependent()` and `minimalCondSet()` (ids, names or both, as in a
      Bayesian network), `qBNMC.getProbability()` and `multiQubitRotation()`, `Instantiation.reorder()` (a list of
      variables, names or both; what is not in the instantiation is ignored).
    - Bug fixes: `ShaferShenoyLIMIDInference.addNoForgettingAssumption()` takes the decision nodes as ids, names or
      both (a list of ids raised `TypeError`).
    - Bug fixes: the nodes can be given by ids, names or both in `BNLearner.setTotalOrder()` (only names were accepted,
      unlike `setSliceOrder()`), `BNLearner.setPossibleEdges()` (only ids were accepted) and
      `CredalNet.fillConstraint()`/`fillConstraints()` (only ids; also in C++). `setTargets()` of the inferences takes
      any iterable of ids or names, such as a list or a tuple (only a set was accepted).
    - Bug fixes: an argument of a wrong type (a node id instead of a name, a float as a value...) given to
      `causalImpact`, `CausalImpact`, `counterfactual`, `counterfactualModel` or `Counterfactual` raises
      `InvalidArgument` (it terminated Python).
    - Bug fixes: `BayesNet.contextualize()` and `Counterfactual()` take named arguments, optional for
      `contextualize()`, whose dicts accept node ids as documented. `Counterfactual()` takes `on` and `whatif` as ids,
      names or both, also with a `profile`. `CliqueGraph.eraseEdge(n1, n2)`, as documented, besides an `Edge`.
    - Bug fixes: `mutualInformation()`, `correctedMutualInformation()`, `chi2()`, `G2()` and `logLikelihood()` of `BNLearner`
      take the named argument `knowing`, and ids, names or both. The projections of `Tensor` (`sumIn`, `sumOut`, `maxOut`...) take any iterable of names (a list
      was required, so that `p.sumIn(q.names)` failed). `useScorefNML()` of `KTBNLearner` and `KTBNAdaptiveLearner`
      returns the learner (it returned None).
    - Bug fixes: `CausalEffectEstimation`: an instrument whose name has several letters is accepted by the
      instrumental variable estimators (`KeyError`). Each `fit*` method checks the chosen adjustment and raises
      `MisspecifiedAdjustmentError` without adjustment, and with the unknown one except for `fitCausalBNEstimator`
      (`AssertionError`, or `RCTError` for the backdoor learners). With an empty backdoor set, `fitDM` is accepted and
      the backdoor learners raise a `ValueError` that points to it (both estimators were refused).
      `useUnknownAdjustment()` forgets the covariates, the instrument, the mediators and the fitted estimator, and
      `useIVAdjustment()` the mediators. The constraints are documented in a table. Without covariate,
      `fitWaldIPW` and `fitNormalizedWaldIPW` raise a `ValueError` that points to `fitWald` (same estimate), and
      `fitGeneralizedPlugIn` one that points to `fitSimplePlugIn` (an internal scikit-learn error before).
    - Bug fixes: `str` of a `ctbn.CIM` gives its tensor only, without any address; its `repr` starts with
      `(pyagrum.ctbn.CIM@0x...)`, as the other classes do (both named the internal `Tensor`).
    - Bug fixes: the variables of the tensor given by `PRMexplorer.cpf()` have the names of the attribute and of its
      parents (they were named after their type and an address). This tensor is a copy: changing it does not change the
      PRM.
    - `KTBNAdaptiveLearner` documents the methods shared with `KTBNLearner` (structural constraints, algorithms,
      scores, corrections); `KTBNInference.addObservations` and `FastSyntax` are documented.
    - Deprecations: `KTBNModality` and `PythonLoadListener`, internal helpers exposed by mistake, are deprecated after
      3.4.0 (give a modality as an int or a str; give the functions to the loading functions). `makeInference_()` of the
      `Loopy*Sampling` classes, exposed by mistake, is deprecated after 3.4.0: it calls `makeInference()` (it raised
      `DuplicateElement` after an inference).
    - `JunctionTreeGenerator.eliminationOrder` and `binaryJoinTree` accept a `MarkovRandomField`, as `junctionTree`
      did (`TypeError`). For a Bayesian network or a Markov random field, the partial order may give the nodes by their
      names (ids only before).
    - Bug fixes: `loadBN`, `BayesNet.loadO3PRM` and `PRMexplorer.load` read an O3PRM file given by its name only (in
      the current directory): it was not found (`FatalError`). A missing O3PRM file raises `GumIOError`, as for the
      other formats (`FatalError` before).
    - Bug fixes: `mutilateBN` reads a value given by its index (`{"B": [1]}` or `{"B": 1}`, `SizeError` or a wrong
      value before), uses all the labels of a list of possible values (only the first one before), normalizes the CPT
      of a soft intervention given as a 0/1 likelihood, and accepts the ids of the variables as keys for the
      interventions. Invalid values raise `ValueError`. A soft intervention on a child of a hard value keeps its
      distribution (it was replaced by the CPT of the child at this value, or an error was raised if the child had other
      parents). `mutilateBN` relies on the C++ `BNMutilation`.
    - `BNClassifier`: the id of a node of `bn_` (and of `possibleSkeleton`, and in `constraints`) is the position of
      its column: the column `i` of `X` for `fit` (the target has the id `X.shape[1]`), the column `j` of `data`, the
      target included, for `fitFromTabular`. Before, the target had the id 0 and the column `i` the id `i+1`.
    - Bug fixes: `BNClassifier`: a constant column, removed, shifted the ids of the next columns (`possibleSkeleton`
      was applied to the wrong variables); its id is now unused. A data whose columns are all constant raises
      `ValueError` (the classifier predicted the prior of the target). The docstring of `fit` no longer describes the
      parameters `data` and `targetName`, and its error message names `fitFromTabular`.
    - Bug fixes: `BNClassifier`: rows with a null probability in the model (a Bayesian network given to
      `fromTrainedModel` with null parameters) make `predict` and `predict_proba` raise `IncompatibleEvidence`, which
      gives their indices once every row is computed (`ZeroDivisionError`, or a null distribution and the first class
      without warning, before). `fromTrainedModel` refuses a `targetModality` which is not a label of the target
      (`ValueError`, it failed at the first prediction), and its error messages are in English.
    - Bug fixes: `DiscreteTypeProcessor`: a constant column given a discretization method (`quantile`, `NML`, `CAIM`,
      `MDLP`...) is removed with a warning, as without parameters and as `audit` says ("Constant"); it raised a
      misleading error ("gave only 1 bin") or a numpy error.
    - Bug fixes: `CausalEffectEstimation`: an estimator is kept only once it is fitted; a refused adjustment or a
      failing fit (`fitCustomEstimator`, `fitCausalBNEstimator`...) keeps the former one (an unfitted estimator was
      kept).
    - Bug fixes: `pyagrum.lib.notebook.getJT(jt, size, model)` labels the cliques by the names of the variables of
      `model`, by their ids without model (it always raised `AttributeError`: a junction tree does not know its model).
      `getCliqueGraph` takes `size` into account.
    - Bug fixes: `DiscreteTypeProcessor.audit` gives the parameter of the discretization under the key `param` for all
      the variables (`nbBins` for the default parameters before) and no longer changes the settings of the processor.
      The key `nbBins` is deprecated after 3.4.0.
    - Bug fixes: `loadBN`, `loadID`, `loadMRF` and the `loadGUM` methods raise `GumIOError` for a missing jgum or bgum
      file, as documented and as for the other formats (`FatalError` before). The documentation of `loadBN`, `loadID`
      and `loadMRF` lists the errors they raise. `loadMRF(..., verbose=True)` no longer gives an empty warning.
    - Bug fixes: a soft evidence refused by a sampling inference (Gibbs, Monte Carlo, Weighted, Importance and their loopy
      versions) is no longer stored (`hasEvidence` was True after the `FatalError`, and `chgEvidence` replaced the hard
      evidence), as for an evidence refused by `ShaferShenoyLIMIDInference` (soft evidence on a decision node). The
      documentation of the evidence methods says so.
    - Bug fixes: `junctionTree()` and `joinTree()` of the exact inferences (`LazyPropagation`, `ShaferShenoyInference`,
      `VariableElimination`, `ShaferShenoyMRFInference`, `ShaferShenoyLIMIDInference`) give a copy of the tree: the
      inference rebuilds its tree (new evidence, new target...), and the tree given before followed these changes or
      crashed (segmentation fault). `VariableElimination.junctionTree()` takes the node by its id or its name.
      Likewise, `KTBNInference.windowJunctionTree()` gives a copy (the window, compiled again when the targets or the
      observations change the needed variables, changed the tree given before).
    - Documentation: `saveBN`, `saveID`, `loadMRF` and `saveMRF` refer to `availableBNExts`, `availableIDExts` and
      `availableMRFExts` (they cited functions that do not exist), and `save*` list the errors they raise. The parameter
      `level` of `MarkovBlanket` is documented, and so is the scope of `allowArcAdditions`, `allowArcDeletions` and
      `allowArcReversals` of the KTBN learners (Extended Greedy Hill Climbing and Local Search with Tabu List only).
    - Deprecations: `Instantiation.isMutable()` is deprecated after 3.4.0 (it gave True for a slave, which is not
      independently mutable): use the new `Instantiation.isSlave()`.
    - Deprecations: `setRelevantTensorsFinderType()` of `LazyPropagation`, `ShaferShenoyInference` and
      `VariableElimination`, and their second constructor argument (the finder type), are deprecated after 3.4.0 and
      ignored: the nodes d-separated from the targets given the evidence are always removed (Bayes-Ball).
    - Bug fixes: a string that cannot be encoded in UTF-8 (a lone surrogate such as `"\udc80"`) given as a name raises
      `UnicodeEncodeError` (it crashed). An int too large for a C long given as a node id or a value
      (`Instantiation.fromdict()`, the node sets, the BNLearner constraints, `KTBNDatabaseGenerator.drawSamples()`...)
      raises `OverflowError` (it could crash).
    - Documentation: `connectedComponents()` and `chainComponents()` map each node to the index of its component (not
      to a root node), and `connectedComponentsList()` is keyed by these indices. `DiGraph.completeGraph(n)` has an arc
      i->j for every i<j. The family of a node of a `MarkovRandomField` is the node alone. `randomBN(domain_size=...)`
      gives a maximum domain size. The parameters of `addWeightedArc` (tail, head) and of the kernel arcs of
      `KTBNAdaptiveLearner` (tailBase, lag, headBase) are documented in their order. `CNLoopyPropagation.saveInference`
      writes a `.res` file. `MeekRules` and the deprecated `PAG.toMixedGraph` describe what they do.
    - Bug fixes: a `BNClassifier` learnt on a constant column could be pickled but not unpickled (issue #213): a
      constant column cannot be a variable (see aGrUM below). The audit of `DiscreteTypeProcessor` gives it the type
      `"Constant"`; `discretizedTemplate` and `BNClassifier.fit` remove it with a `UserWarning` (unless its domain is
      given by `setDiscretizationParameters`), and the predictions ignore it. `qBNMC` no longer needs its own check
      of the variables with a single state.
    - `BNClassifier`: the key `"MaxIndegree"` of `constraints` bounds the number of parents of a node
      (`BNLearner.setMaxIndegree`), hence the size of the CPTs; it is checked by `fit`. `learnBN` and
      `learnParameters` raise `SizeError` for a CPT larger than `pyagrum.config['learning', 'maxCPTSize']` (see
      aGrUM): MIIC on the data of the notebook on classifiers gave 13 parents to a node (a CPT of 49 GB).

- aGrUM

    - Bug fixes: a variable with fewer than 2 states (a constant, not a random variable) is refused with
      `OperationNotAllowed` by `BayesNet::add`, `MarkovRandomField::add`, `InfluenceDiagram::addChanceNode` and
      `addDecisionNode` whatever their arguments (only the fast syntax refused it); a utility node keeps exactly one
      state. Hence learning on a constant column raises `OperationNotAllowed` when the BN is created (`learnBN`,
      `learnParameters`...). Such a BN could be saved in the GUM format but not read back.
      `KTBNLearner` (and `KTBNAdaptiveLearner`) built from the CSV files read the domains of the variables from every
      trajectory (they came from the first trajectory only, so that an atemporal variable, constant within a
      trajectory, could not take several values: `UnknownLabelInDatabase`).
    - Bug fixes: the errors of the BIF, DSL, NET, UAI and FMDP dat readers give the message of the exception, not only
      its type (`Operation not allowed`); the UAI readers ask for at least 2 states per variable (the message said
      "greater than 2").
    - Bug fixes: `LazyPropagation::mpe()` and `mpeLog2Posterior()` returned an empty instantiation (and
      `mpeLog2Posterior()` raised `InvalidArgument`) as soon as a target was declared; the targets of the user are
      restored exactly afterwards (also if an exception is raised).
      `ShaferShenoyMRFInference::addJointTarget` ignored a set included in a factor or a clique: it is listed by
      `jointTargets()` and `isJointTarget()`, as in a Bayesian network.
      `BNLearner::EMenableEpsilon()` (resp. `EMenableMinEpsilonRate()`) disables the other EM stopping criterion, as
      documented and as `EMsetEpsilon()` (resp. `EMsetMinEpsilonRate()`) does: EM checks only one of them, and with
      both enabled the log-likelihood difference criterion was compared to the log-likelihood itself.
      `MCBNDistance` and `GibbsBNdistance` stopped on epsilon at the first check if no sample had `Q>0` yet, even if
      the supports of the two BNs overlap: the error is now 1/(number of iterations) until such a sample is drawn.
      `currentPosterior` of the sampling inferences gives the evidence for an observed node, as `posterior` does (it
      raised `NotFound`).
      `ExactBNdistance` gives exactly 0 for identical BNs (`bhattacharya` and `jsd` gave rounding residues, possibly
      negative); `bhattacharya` is more precise for close BNs. `Tensor::entropy()`, hence `H` of an observed node, and
      `MCBNDistance` and `GibbsBNdistance` of identical BNs give 0 instead of -0.
      `ShaferShenoyMRFInference` gave NaN posteriors (or raised `IncompatibleEvidence` without any evidence) for an
      MRF with a few hundred factors: the mass carried by the messages overflowed or underflowed. The messages are
      scaled by powers of 2 (exact, the posteriors are unchanged otherwise) and `evidenceProbability()` is computed
      from the logarithms of the masses of the cliques and separators of the calibrated junction tree.
      `evidenceProbability()` is slower: it computes the mass of every clique and separator.
    - Bug fixes: the maximum number of iterations of an approximation scheme is checked at every iteration, as the
      maximum time (it was checked at the start of a period only: 1200 iterations for `maxIter` = 1000 and
      `periodSize` = 300). For `GibbsSampling` and `GibbsBNdistance`, whose periods started after `burnIn()` counted
      iterations, a `maxIter` smaller than `burnIn()` gave `burnIn()` samples: it now gives `maxIter` samples (noisier
      results).
    - Bug fixes: the burn-in of `GibbsSampling`, `LoopyGibbsSampling` and `GibbsBNdistance` is done before the sampling,
      without any stopping criterion; all the criteria (epsilon, rate, iterations, time) start after it. It was done
      twice: the epsilon and rate criteria also waited for `burnIn()` more samples, and the time of the burn-in was
      counted in `maxTime`.
    - Deprecations: the configuration key `approximation.burnIn` is deprecated after 3.4.0 and has no effect: only the
      sections `gibbs` and `gibbsKL` have a burn-in.
    - Deprecations: `ApproximationScheme::remainingBurnIn()` is deprecated after 3.4.0 (it is always 0).
    - Deprecations: `LazyPropagation`, `ShaferShenoyInference` and `VariableElimination` always remove the nodes
      d-separated from the targets given the evidence with Bayes-Ball before building their junction tree:
      `setRelevantTensorsFinderType()`, the constructors taking a `RelevantTensorsFinderType` and this type are
      deprecated after 3.4.0 and ignored (`DSEP_BAYESBALL_NODES` and `DSEP_BAYESBALL_TENSORS` were the same analysis,
      `DSEP_KOLLER_FRIEDMAN_2009` kept more nodes, `FIND_ALL` none). `dSeparationAlgorithm` is deprecated after 3.4.0:
      use `BayesBall`, or `graph::dConnected` for the d-connected nodes. Its hard evidence reached from a child no
      longer lets the ball reach its parents (Koller and Friedman 2009, algorithm 3.1).
    - Bug fixes: `ShaferShenoyMRFInference::evidenceProbability()` no longer gives `nan` (overflow) or raises
      `IncompatibleEvidence` (underflow) when the product of the factors of a clique is out of range: the tensors of
      the cliques are kept in the floating-point range by powers of 2. The destructor of `LeafAggregator` (FMDP
      learning) no longer reads deleted pairs, `coco_string_create` clamps the substring to the string, and the
      self-assignment of a `GraphChange` is safe.
    - Bug fixes: `ShaferShenoyLIMIDInference< float >` compiles (some computations were done with `double`).
    - `ancestors` and `descendants` of `DiGraph` (and `DAG`, `MixedGraph`, `PDAG`), `EssentialGraph` and `MarkovBlanket`,
      `parents` and `children` of `MarkovBlanket`, take the name of a node (`NotFound` if no node has this name).
      `Instantiation::reorder` takes the names of the variables.
    - Bug fixes: for a node of the Bayesian network which is not installed in a `BayesNetFragment`, `isInstalledNode` and
      `existsArc` by name give false (they raised `NotFound`), and `exists` by name gives false (it gave true).
    - Bug fixes: `chi2`, `G2`, `mutualInformation`, `correctedMutualInformation` and `logLikelihood` of `BNLearner` name the
      column given twice in `DuplicateElement`, and ignore the repetitions in the conditioning set; so do `score`
      (which raised `DuplicateElement` on a repeated conditioning variable), `rawPseudoCount` and `pseudoCount` (whose
      message did not name the column).
    - Bug fixes: `BNLearner::useDirichletPrior(bn)` finds the variables of the prior Bayesian network by their names
      (they were read with the ids of the learner: a prior whose variables were added in another order, as
      `fastBN("A->C<-B")` for the columns A, B, C, gave a wrong prior without any message). A column which is not a
      variable of the prior raises `NotFound`, a variable without the labels of its column `InvalidArgument`. A copy of a
      `BNLearner` keeps its prior Bayesian network.
      `useScorefNML()` of the KTBN learners returns the learner, as the other `useXXX`.
    - Bug fixes: `KTBNAdaptiveLearner::state()` shows the possible edges as `A--B`, as `BNLearner` does (it showed them
      as arcs).
    - `LoopySamplingInference::makeInference_()` is protected, as in the other inferences: use `makeInference()`.
    - Bug fixes: `SimplicialSet` finds the quasi-simplicial nodes (an integer division left their list always empty),
      and `DefaultTriangulation` passes its ratio and threshold to its elimination strategy (they were ignored). With
      the default ratio (0.99), a quasi-simplicial node has at least 21 neighbours: the triangulations of the usual
      networks do not change.
    - Bug fixes: `O3prmReader::readFile` reads a file given by its name only (in the current directory), and throws
      `IOError` for a missing file (an error was counted). `O3prmBNReader::proceed` throws `IOError` for a missing file,
      as documented.
    - Bug fixes: `GumBNReader`, `GumIDReader` and `GumMRFReader::proceed` throw `IOError` for a missing file (an error
      was counted), as the other readers. The XML readers (`BIFXMLBNReader`, `XDSLBNReader`, `BIFXMLIDReader`) say
      `No such file ...` for a missing file, as the other readers (the message came from the XML parser).
    - Bug fixes: `BayesNet::add(var, content)` and `InfluenceDiagram::addChanceNode(var, content)`/`addUtilityNode`
      own the content even if the variable is refused: the aggregators (`addAND`, `addMAX`...), `addNoisyOR`,
      `addNoisyAND` and `addLogit` leaked it for a refused variable (fewer than 2 states, name already used).
    - `BNMutilation` computes the Bayesian network modified by interventions and observations, and the evidence to
      enter into it (used by `pyagrum.mutilateBN`).
    - Bug fixes: a `BNLearner` built on a template Bayesian network whose ids are not 0..n-1 (they are not the
      columns of the database) gives the same results as with contiguous ids: `chi2`, `G2`, `logLikelihood`,
      `rawPseudoCount` and `pseudoCount` raised `UndefinedElement`, `mutualInformation` and
      `correctedMutualInformation` read the wrong columns (wrong values in silence), MIIC, PC and FCI raised
      `NotFound`, `learnParameters(dag)` refused the dag (`MissingVariableInDatabase`), `domainSize(id)` and `state()`
      read the wrong columns. `RecordCounter` checks the types of the variables of the counted ids (it checked the
      first columns).
    - Bug fixes: the debug builds report the memory leaks again (every deleted object was counted as a leak), and their
      programs no longer crash at exit (the counters were destroyed before some static objects of aGrUM).
    - Bug fixes: `GraphicalModelInference::onEvidenceAdded_` and `onEvidenceChanged_` are fired before the evidence is
      stored or changed: an inference that refuses an evidence (sampling with a soft evidence, LIMID with a soft evidence
      on a decision node or an evidence on a utility node) leaves the evidence unchanged.
    - `VariableElimination::junctionTree` takes the name of a node (`NotFound` if no node has this name).
    - Bug fixes: `maxNonOneParam()` of `IBayesNet` and `IMarkovRandomField` ignores the CPTs and factors whose
      parameters are all 1: it gave 1 as soon as one of them was. It gives 1 only if all the parameters are 1.
    - Bug fixes: the CMake targets and the pkg-config file of the shared libraries give `AGRUM_BUILD_SHARED_LIBS` to
      their clients: with MSVC, a program using the shared libraries did not link (LNK2019, issue #212).
    - Bug fixes: the BIF, NET, DSL, UAI (BN and MRF), FMDP dat and O3PRM readers no longer print an exception
      raised while reading: it is an error of the reader (its type and its message), counted once (`proceed()`
      counted one more error, two for a fatal error of the UAI readers). These errors are available after such an
      exception (the BIF and NET readers gave none). The DSL reader goes on after a refused variable (`NotFound`
      stopped it) and warns for a CPT with too few values (the missing ones are 0; it read past the values) or too
      many. `ErrorsContainer::addException(const Exception&, filename)` adds such an error.
    - A learned Bayesian network whose CPT would have more than `learning.maxCPTSize` parameters (new configuration
      key, 1250000000 = 10 GB of doubles, read when the learner is created) raises `SizeError` before the
      allocation (`learnBN`, `learnParameters`), naming the node and its number of parents: the process was killed
      by the system. `DAG2BNLearner::createBN` is no longer static: `DAG2BNLearner().createBN(...)`.
    - Bug fixes: memory leaks: `MultipleInferenceEngine` (credal networks) frees the data of its threads in its
      destructor and before a new inference (only `eraseAllEvidence()` did); `BIFXMLBNReader` and `BIFXMLIDReader`
      leaked a refused variable, `O3prmBNReader` the PRM of a missing file, `ActionSet::operator=` its former actions.
      The move constructor of `ASTtree` moves its type. The debug builds count correctly the `AVLTreeNode`,
      `ASTtree`, `Dirichlet`, approximation schemes, BN generators, estimators and `ExactBNdistance` objects.
    - Bug fixes: the CMake package of an installed aGrUM always looks for `Threads` (`find_dependency`), and for
      OpenMP when aGrUM uses it: the targets always link `Threads::Threads`, and a client of an aGrUM built with
      OpenMP threads failed at `find_package(aGrUM)`.
    - `act`: `--build-dir FOLDER` builds in another folder at the root of aGrUM (default `build`, not saved as a
      default), so that two builds of the same sources do not interact. `act test release aGrUM -m client` installs
      aGrUM in the build folder, then compiles and runs a client program (`src/testunits/installedClient`) against
      it. `act guideline --check guards` (a default check) checks the include protections (`#pragma once` for the
      test suites, `_inl.h` and `_tpl.h`, `GUM_..._H` guards otherwise); `--check header` checks every file except
      those generated by CoCo/R (the files whose name contains "Parser" or "Scanner" were skipped).

## Changelog for 3.4.0

- pyAgrum

    - **Python 3.11 to 3.15 are supported; Python 3.10 is no longer supported** (stable ABI `cp311`). The wheels carry
      the platform they were built for (macOS 14.0 for the released macOS wheels, manylinux tag of the build image).
    - **New module `pyagrum.graph`** (`import pyagrum.graph as gg`): one function per graph algorithm whatever the kind
      of graph (`topologicalOrder`, `ancestors`, `isChordal`, `lexBFS`, `cpdag`, `meekClosure`, `orientAsDAG`,
      `separation`...), nodes by id or by name. New graph classes `MarkedGraph`, `MAG`, `CPDAG`, `MPDAG` and
      `ChainGraph` (see aGrUM), with `fastMarkedGraph` and `fastPAG`; the marks of a `PAG` are `pyagrum.EdgeMark`
      values. New notebook `03-Tutorial_graphs`.
    - **Ids and names of the nodes**: new `namesFromIds` and `idsFromNames` for the graphs, `BayesNet`,
      `BayesNetFragment`, `InfluenceDiagram`, `MarkovRandomField`, `CausalModel` and `MarkovBlanket`: a node, or a
      container of nodes (list, tuple, set, frozenset, dict, nested), converted in a container of the same type
      (`dag.namesFromIds(dag.arcs())` is a set of pairs of names).
      `MPDAG.fromCPDAG` accepts the imposed arcs by names. `CausalModel.nameFromId` raises `NotFound` for an unknown id.
    - **Graphs saved and pickled in the GUM format**: `saveGUM`/`saveGUMstring` for the graphs, new `loadGraph`,
      `saveGraph`, `graphFromGUMString` and `availableGraphExts` (the isolated nodes, names and marks are kept;
      `CPDAG`, `MPDAG`, `MAG`, `EssentialGraph` can be pickled). For the graphs and the models, the format of `saveGUM`/
      `loadGUM` is given by the extension (`.jgum` text, `.bgum` binary). Reading a graph pickled by pyAgrum 3.3.2 or
      before is deprecated after 3.3.2.
    - **Fast syntax**: names between single quotes in every fast syntax (`fastBN("'Visit Asia'{yes|no}->'X-ray'")`),
      new `checkFastSyntax`, `quoteFastName` and `fastNameNeedsQuotes`; `toFast()` of the models is computed in C++.
      Behaviour changes: a malformed fast description raises `InvalidArgument` in every fast syntax; `toFast()` quotes
      the names that need it, **and the files saved by pyAgrum write such names quoted (pyAgrum 3.3.2 or older reads
      them with the quotes in the name)**.
    - **Reproducible random draws**: one generator for all the modules, reached by `initRandom`, and the same draws on
      every platform for a given seed. The seed at start is the new key `core.randomSeed` (by default the clock:
      `import pyagrum` no longer calls `initRandom(0)`). New `randomGeneratorSeed`, `randomShuffle`, `randomGamma`,
      `RandomGeneratorGuard` and `randomNumpyGenerator` (now used by `pyagrum.clg`, `pyagrum.bnmixture` and
      `pyagrum.explain`). The random CPTs are drawn from a Dirichlet of parameter 1; `fastBN(..., uniform=True)` gives
      uniform CPTs.
    - **Configuration reorganized** in lowerCamelCase keys with sections by subject (`notebook.tensor_visible_digits`
      → `tensor.visibleDigits`, `ctbn.graph_size` → `ctbn.graphSize`...); the former names are deprecated after 3.3.2
      and still work. Keys are displayed as declared; `print(pyagrum.config)` shows the configuration in 3 columns
      read one after the other (`repr` of a customized configuration and the files written by `save()` keep one key
      per line).
    - **Approximation schemes**: a parameter changed after a computation (`setMaxIter`, `setEpsilon`...) is taken into
      account by the next one (approximate inferences, credal inferences, distances); new `enable*`/`disable*`/
      `isEnabled*` for the inferences and `BNLearner`; `compute(lazy=False)` for the distances; new
      `invalidateTensors()` for the inferences when the CPTs are changed in place.
    - **Learning**: new `BNLearner.useScorefNML` (also in `skbn` and `bnmixture`); the AIC score is Akaike's criterion
      (learned structures may change); the stopping criteria of `BNLearner` apply to the structure learning only (EM is
      configured by its `EM*` methods); `skbn.BNClassifier` with `learningMethod="TAN"` learns a selective TAN (new
      parameter `TANSignificance`); `DiscreteTypeProcessor`: MDLP and CAIM accept non-binary classes, NML is faster.
    - **Causality**: `counterfactual` computes the exact posterior in the twin network of Balke and Pearl (it lost the
      dependences between parentless variables; causal models with latent variables are refused);
      `CausalModel.backDoor`/`frontDoor` return a smallest adjustment set; new constructor `CausalModel(cm, bn)`.
    - `addStructureListener` returns the new listener; the listener classes are documented.
    - `pyagrum.qBNSampling` no longer depends on `qiskit-ibm-runtime`.
    - Removed `BayesNet.changeTensor` (use `bn.cpt(node).fillWith(tensor)`). Deprecated after 3.3.2: the `seed` of
      `clg.ForwardSampling.makeSample`, the `profile` of `counterfactualModel`, `Counterfactual.impact`,
      `CLGLearner.Pearson_coeff`, the keyword `filename` of `CLGLearner`, `KTBNInference.logObservationProbability` (use
      `log2ObservationProbability`).

- aGrUM

    - **Graph classes**: `PDAG` follows the literature (only directed cycles and double connections forbidden); new
      `ChainGraph` (LWF c-separation, moralization; these methods of `PDAG` are deprecated after 3.3.2), `MarkedGraph`
      (edges with marks, base class of `PAG`, which is no longer an `UndiGraph`), and the immutable classes `CPDAG`,
      `MPDAG` and `MAG` (`fromDAG`, `fromPAG`, m-separation). `EssentialGraph` is a `CPDAG`, keeps the names of its
      nodes, no longer depends on its model, and `learnEssentialGraph` always gives the CPDAG of the learned DAG;
      `EssentialGraph::idFromName` returns `std::optional` (`None` in pyAgrum), as for the other graphs. New
      constructor `DAG(const DiGraph&)`. Same DOT look for all the PDAG-like classes.
    - **Graph algorithms** (`gum::graph::`): `lexBFS`, `maximumCardinalitySearch`, `isChordal`,
      `degeneracyOrdering`, `cpdag` (linear time), `consistentExtension`, `meekClosure` (Wienöbst et al. 2021),
      `orientAsDAG` (small CPTs, exact Clique-Picking up to `graph.orientAsDAGExactMaxSize` nodes), `separation`,
      `ancestors`/`descendants`/`anteriors`, `isAncestral`, `isMaximal`, `representativeGraph`... New concept
      `GUM_MarkedGraphable`. FCI orients through the representative MAG of the learned PAG
      (`PAG::toMixedGraph` deprecated after 3.3.2); MIIC, PC and FCI orient their DAG by `orientAsDAG`.
    - **GUM format for the graphs** (jgum/bgum): `graphToGUMString`, `saveGraphGUM`, `loadGraphGUM<G>`... The GUM
      format is version 1.1 (`GumJsonVersion`, one constant for all the writers): the variables of the models are
      written in the fast syntax with quoted names when needed (a file of version 1.0 is read as before); the readers
      of the graphs, BN, ID and MRF refuse a file of another major version.
    - **Random generator**: one generator for all the shared modules, initialized from `core.randomSeed` (clock by
      default), draws computed from `std::mt19937` only (the same seed gives the same values on every platform; the
      values drawn for a given seed changed once). New `RandomGeneratorGuard`, `randomShuffle`, `randomGamma`. The
      random CPTs are drawn from a Dirichlet(1). `GUM_RANDOMSEED` and `act --fixed_seed` are removed.
    - **Fast syntax**: quoted names and shared analysis of the descriptions (`base/core/fastSyntax.h`,
      `fastModel.h`, `fastSyntaxCheck.h`); new `toFast()` of the models.
    - **Behaviour changes**: `ShaferShenoyLIMIDInference` makes the no-forgetting assumption for a totally ordered
      influence diagram (and checks the solubility of a LIMID against all the remaining decisions); the KL divergences
      of the distances are infinite when the supports differ; `GibbsSampling` defaults aligned with the other
      samplers (more precise, longer); `gibbsKL`/`mcKL` stop at epsilon 1e-5 (1e-10 was never reached);
      `ScoreAIC` applies its penalty in nats; `IBNLearner` stopping criteria concern the structure learning only;
      `dSeparation`/`cSeparation` of a node with itself raise `InvalidArgument`;
      `CausalModel::backDoor`/`frontDoor` return a smallest set; the atemporal names of the KTBN learners are a
      `std::set<std::string>`.
    - `invalidateTensors()` for the inferences; `ApproximationScheme` setters call the hook
      `onApproximationSchemeChanged_()`; `BNdistance::compute(bool lazy)`.
    - New constructor `CausalModel(structure, observationalBN)`; `KTBNInference::log2ObservationProbability`;
      `prm::ClusteredLayerGenerator::setClusterRatio` is effective. `ScoreMDL` and `useScoreMDL` are deprecated
      after 3.3.2 (use `ScoreBIC`).
    - Removed `CredalNet::intervalToCredalWithFiles`, `BayesNet::changeTensor` and
      `IBNLearner::setCurrentApproximationScheme`.
    - `act guideline`: new check `examples`. CI: auto-cancelled redundant pipelines, retries only on infrastructure
      failures, a documentation stage, every `act` step checked, wheels tested in throwaway venvs.

- Bug fixes (aGrUM and pyAgrum), thanks to @ldesreumaux for issues #206 to #210

    - **Structure learning**: `MeekRules::propagateToDAG` could leave the Markov equivalence class (#207) and
      `MeekRules::choices()` gave inconsistent choices (it now returns a `std::vector<Arc>` by value); the maximum
      indegree is enforced by PC, FCI and MIIC (#208, new key `learning.errorOnExceededMaxIndegree`); significance
      thresholds outside ]0,1[ are refused (#209); structural constraints no longer hide unshielded colliders (#206);
      degrees of freedom of the chi2 and G2 tests (#210); several fixes in FCI (mandatory arcs, Possible-D-Sep, rule
      R5) and MIIC (reversed mandatory arc, kNML with a prior, orientation of the triples); `learnParameters` used the
      score of the last structure learning; `EMHistory` could be shorter than `EMnbrIterations`.
    - **Graphs**: d-, c- and m-separation with nodes of Y in Z or nodes outside the graph; `topologicalOrder` on a
      cycle separated from the roots; fast descriptions (line breaks, blank chains, ids, invalid names); binary GUM
      files (endianness, size check, 256 MB limit, signed ids, duplicate keys); listeners of the graphs (exports, marks).
    - **Sampling inferences**: explicit targets, change of evidence, deterministic CPTs in Gibbs, early stop (Wilson
      interval, effective size of weighted samples), impossible evidence (infinite loop, now `IncompatibleEvidence`,
      new key `sampling.maxConsecutiveRejections`); log2-likelihood of `BNDatabaseGenerator.drawSamples` with evidence.
    - **Distances and information theory**: Jensen-Shannon, Hellinger and Bhattacharya distances when the supports
      differ, rate criterion; `InformationTheory` kept the joint targets and computed the variation of information
      correctly.
    - **Credal networks**: `CNMonteCarloSampling` (wrong bounds, dependence on the number of threads, stopping
      criteria of the user ignored); `CNLoopyPropagation` (epsilon never reached, early stop with evidence, new
      sections `CNLoopy` and `CNMontecarlo` of the configuration, impossible evidence, modalities);
      `approximatedBinarization`.
    - **pyAgrum libraries**: `ctbn` (CTPC tests, parallel and forward sampling, trajectories, `CIM.fromMatrix`),
      `clg` (independence test of `CLGLearner` with a controlled error rate, Meek's rule 3, `SEM` parsing, null
      standard deviations, `logLikelihood` in log space, sample variances), `bnmixture` (posterior with evidence,
      settings of the learners, Bayesian bootstrap, weighted quantiles, new `arcConfidence`), causal effect estimation
      (X-learner, TSLS, `fitCausalBNEstimator`), `CausalShapValues`/`CausalShallValues`, `causalImpact` with `knowing`,
      `skbn.BNClassifier` (pickling unfitted, TAN with one feature), `DiscreteTypeProcessor` (MDLP, elbow, NML), graphs
      of inferences (`nodeColor`, temporary images, factor graphs), `animApproximationScheme`, `PRMexplorer`,
      `CredalNet.setCPT`.
    - **Python bindings**: models, variables, CPTs, distances, `BNDatabaseGenerator` and causal objects keep their
      owners alive (crashes on temporary objects); exceptions in Python listeners no longer leave Python in a broken
      state; invalid UTF-8 raises `UnicodeDecodeError`; invalid arguments no longer leave a pending Python error; a
      list of non-strings where names are expected raises `TypeError` (`variables([0, 2])`); temporary files of
      `pyagrum.lib.image` are removed.

- Optimizations (aGrUM and pyAgrum)

    - `MPDAG.contains` 50 to 75 times faster, copy of a `MarkovRandomField` linear in the number of factors, closures
      of the graph algorithms 1.1 to 1.8 times faster, `CNMonteCarloSampling` with evidence 20 to 30 % faster,
      `GibbsSampling` with hard evidence up to 30 % faster.

## Changelog for 3.3.2

- pyAgrum

    - `parents`, `children`, `family`, `descendants`, `ancestors` (BN, ID) and `neighbours` (MRF) are the C++ methods:
      `parents`/`children` also accept a set of ids or a list of names, and a wrong argument (e.g. a float or a
      negative id) raises `TypeError` instead of `pyagrum.InvalidArgument` (or of being silently accepted).
    - `PAG.addNodes` returns a set of ids, as for the other graphs (it returned a list).
    - `generateSample` (overloaded on `name_out`), `mutilateBN`, `MEU` and `meanVar` are annotated.
    - Bug fixes: memory corruption in `BNDatabaseGenerator.varOrder()` for node ids above 256, reference counting in
      `PRMexplorer`, memory leaks in `Tensor.argmin/argmax`, `MEU`/`meanVar` and when parsing Python sequences.
      `BNLearner.useK2`/`setSliceOrder` with a wrong argument raise `TypeError` (instead of `SystemError`).

- aGrUM

    - Leaf modules (CM, CN, ID, PRM): explicit template instantiations tagged `GUM_PUBLIC_<MODULE>` for shared builds.
    - `DAGmodel` (BN, ID, CausalModel): `parents`, `children`, `family`, `ancestors` and `descendants` of a missing
      node id raise `NotFound` (they returned an empty set, or `{id}` for `family`).
    - Removed `gum::learning::SimpleMiic` (legacy, unused since `Miic` replaced it).

## Changelog for 3.3.1

- pyAgrum

    - **Static typing**: pyAgrum is marked as typed (`py.typed`), the entry points written in Python are annotated and
      the remaining C++ types in the annotations are translated (sets of node ids are now `set[int]`).
    - `CredalNet` CPT accessors and `ShaferShenoyLIMIDInference.reversePartialOrder()` return Python lists instead of
      unusable SWIG objects.
    - Fixed `NameError` in `loadMRF`/`saveMRF`/`loadID`/`saveID` for an unknown extension, and missing imports in two
      tutorials.

- aGrUM

    - `act guideline`: clearer output and new checks `lint` (ruff), `pyannot` and `pytyping` (mypy).
    - `ruff.toml` selects its rules explicitly; the whole repository is clean for them.

## Changelog for 3.3.0

- pyAgrum

    - **Configuration in C++**: `pyagrum.config` is now the C++ `gum::Configuration` (`PyAgrumConfiguration` and
      `pyagrum/config.py` removed), with the same API and the same `defaults.ini` / `pyagrum.ini` files.
    - **Renamed configuration keys**: the `default_` prefix is dropped and the keys of the look of the graphs
      (`notebook`, `factorgraph`, `dynamicBN`, `influenceDiagram`, `credalnet`, `causal`) are now lowerCamelCase keys
      defined in aGrUM. The old names are deprecated (still accepted, with a `DeprecationWarning`).
    - **Graphs drawn by aGrUM**: the raw `toDot()` of graphs and models now gives the look displayed in notebooks, and
      accepts a new `pyagrum.DotOptions` (size, layout, labels, colors of nodes and arcs). Font colors can be `adaptive`
      (black or white according to the background, the new default). Graphs given by the user are shown as they are.
      Code parsing the text of a `toDot()` may have to be adapted.
    - `pyagrum.lib._colors` renamed `pyagrum.lib.dotstyle` (deprecated relay kept); `hex2rgb` deprecated (use
      `color2rgb`); `CausalModel.toDot()` arguments `SHOW_LATENT_NAMES`, `NODE_BG`, `NODE_FG`, `EDGE_COL` deprecated.
    - `skbn.BNClassifier`: `priorWeight` now defaults to the configuration.
    - Fixed `proba2hex` (invalid colors) and `CLGInference2dot` (without evidence). pyAgrum requires `pydot>=2`.
    - **Exceptions**: all the aGrUM exceptions are now exported by `pyagrum` (`FactoryError`, `NotImplementedYet`,
      `IncompatibleEvidence`, `LearningError`, ...). `TypeError` and `IOError` are renamed `GumTypeError` and
      `GumIOError` so that `from pyagrum import *` no longer shadows the Python builtins. `pyagrum.IOError` is deprecated
      (use `GumIOError`), as `pyagrum.SyntaxError`: syntax errors are raised as the builtin `SyntaxError` (the aGrUM
      class is no longer wrapped). A few checks of Python arguments (e.g. `setEvidence` or `setTargets` with a wrong
      type) and `del pyagrum.config[...]` now raise the builtin `TypeError` or `SyntaxError` instead of the aGrUM ones.

- aGrUM

    - **New: `gum::Configuration`**: thread-safe, typed and documented configuration singleton (defaults embedded in
      the library from several sources, `agrum.ini` read at start-up, domains of validity, hooks, `push`/`pop`,
      `save`/`load`).
    - **Defaults from the configuration**: approximation schemes, sampling/Gibbs/LBP inferences, KL distances, learners
      (new key `learning.BNLearnerPreferredAlgo`), jgum writers and the text display of tensors read their defaults from
      the configuration. The corresponding macros (`DEFAULT_EPSILON`, `GIBBSKL_DEFAULT_*`, `GUM_CHI_EPSILON`, ...) are
      removed.
    - **Numerical tolerances**: `core.epsilonCoarse`, `epsilonStandard` and `epsilonFine` replace hard-coded literals
      (some tolerances change slightly, e.g. in `IBayesNet::check()` and `AlmostDifferent`).
    - **New `gum::dot`** (`DotStyle`, `DotWriter`, `DotOptions`, colors): all the `toDot()` share the same writer, read
      the configuration and accept `DotOptions`; new `CredalNet::toDot()`; several malformed dot outputs fixed.
    - `KTBNLearner` and `KTBNAdaptiveLearner` gain `usePC()`, `useFCI()` and `useGreedyThickThinning()`.
    - Fixed the copy/move of `IBNLearner` and `BNLearner::copyState()`, which lost some options.
    - `GibbsBNdistance` now draws the variables at random by default (`gibbsKL.drawnAtRandom`).
    - **Much faster reading of models with clang and MSVC** (BIF, DSL, NET, UAI, O3PRM...): e.g. a large BIF file from
      8 s to 0.1 s with clang.
    - **Aggregators `min`, `max`, `median`, `amplitude`, `sum` on values**: they worked on the indices of the
      parents, which was wrong for ranges not starting at 0 and for parents with different domains. They now work on
      the values of the parents and give the closest value of the aggregator (saturated at both bounds). `sum` and
      `amplitude` need numerical variables (use `count` to count the true parents), `min`, `max` and `median` accept
      labelized variables (order of the labels) or numerical ones, but not both: an incompatible variable is rejected
      with `TypeError` (`GumTypeError` in pyAgrum). The decomposition of aggregators now gives the right domains to the
      intermediate nodes (#198, #201). The aggregators derive from `MultiDimFoldAggregator` (`count`, `exists`,
      `forall`, `and`, `or`: `neutralElt_()` and `fold_()` on the indices of the parents) or from
      `MultiDimValueAggregator` (`min`, `max`, `median`, `amplitude`, `sum`: `buildValue_()` on their values).
    - O3PRM: the error of a system that cannot be instantiated gives the reason (e.g. an unassigned reference slot or a
      parent refused by an aggregator) instead of an unknown error.

- Bug fixes (aGrUM and pyAgrum), thanks to @jschueller for issues #181 to #205

    - `ImportanceSampling`: the weight of a sample kept only the ratio of the last node (#181).
    - Hybrid samplers (`LoopySamplingInference`, `Loopy*Sampling` in pyAgrum): they stopped too early, while the LBP
      prior still outweighed the samples, and the prior was weighted in the wrong units with weighted samplers (#181).
    - `LoopyBeliefPropagation`: the error of a sweep was never reset, so LBP stopped after two sweeps (#182).
    - `ShaferShenoyLIMIDInference`: the optimal policy of a decision now keeps its decision parents (#183), and the
      variance of `MEU()` includes the covariances between utilities (#188, thanks to Mathias Alerini, Equinor).
    - `StructuredPlaner`: action-dependent rewards are taken into account (#184); `FMDPSimulator` and the planners no
      longer crash on a variable without transition for an action, which now keeps its value (#187).
    - `ShaferShenoyMRFInference::jointPosterior(wanted, declared)` returned the joint of the declared target, not of
      the wanted one (#185).
    - `MultiDimFunctionGraphManager`: `setSon` and `eraseNode` left inconsistent parent links (#186).
    - `MultiDimNoisyORCompound`: a causal weight lower than the leak (invalid model, giving probabilities outside
      [0,1]) is now rejected with `OutOfBounds` (#190).
    - `evidenceProbability()` (`LazyPropagation`, `ShaferShenoyInference`, `ShaferShenoyMRFInference`) ignored the
      connected components without target; the MRF one returned Z(e) instead of P(e) (#191, #193).
    - `evidenceImpact`, `evidenceJointImpact` and `jointMutualInformation` (BN and MRF) no longer replace the targets
      and the evidence of the user (#192).
    - `GibbsSampling`: the chain could freeze on a starting state of null probability; it now starts from a state of
      positive probability (or raises `IncompatibleEvidence`/`OperationNotAllowed`) (#189); exactly `burnIn()`
      transitions are done and `burnIn(0)` is allowed (#194).
    - `MeekRules`: rule R4 was not Meek's R4, so some compelled edges stayed undirected (#195, thanks to
      @ldesreumaux).
    - `MultiDimNoisyORCompound`, `MultiDimNoisyORNet`, `MultiDimNoisyAND`: weights outside [0,1] or NaN (and a null
      leak for `NoisyAND`, also through its setter) are rejected (#205). `BayesNet::addArc` and `addWeightedArc` no
      longer leave an arc in the graph when the CPT refuses it.
    - PRM: the CPT of a cast descendant (`setAsCastDescendant`) ignored the label map (#199).
    - `qBNSampling`: `qBNRejection` reused stale operators after `setEvidence`/`useFragmentBN` (#197); the quantum
      registers are created in the order of the qubit map (#200); the binarized parent states follow the CPT order
      (#204); a variable with a single state is rejected with `OperationNotAllowed` instead of crashing (#203).

## Changelog for 3.2.1

- pyAgrum

    - Fixed broken notebook thumbnails (notebooks 22, 67, 80) and added an I/O summary table image to notebook 91.
    - Expected scikit-learn warnings are now silenced in the pyAgrum tests.

- aGrUM

    - Fixed missing exported symbols (`GUM_PUBLIC` tagging) in several `BASE`, `BN` and `PRM` classes.
    - `GUM_NO_EXTERN_TEMPLATE_CLASS` is now a public configuration macro.
    - Removed nested duplicate visibility macros.

## Changelog for 3.2.0

- pyAgrum

    - **New: KTBN (k-order dynamic Bayesian networks)** (thanks to Seth Aguila and Anis Khacef): learn, generate
      and run inference on dynamic Bayesian networks with more than one time slice of memory. Inference (filtering
      and smoothing) works over any time window with interventions AND observations, and the memory order K itself
      can be learned from data instead of being fixed by hand.
      Replaces `pyagrum.lib.dynamicBN` (now deprecated), with new notebooks.
    - **Lighter, faster import**: pyAgrum's Python modules (`markov_random_field`, `influence_diagram`,
      `credal_net`, `causal_model`, `prm`, `ktbn`) are now loaded only when needed instead of all at once.
    - Cleaner error messages (internal technical details no longer shown).
    - Minor notebook fixes.
    - **CausalModel from a DAG**: `CausalModel` can now be built from a plain `DAG`, without a `BayesNet`
      (`hasObservationalBN()`); structural queries work either way, CPT-dependent ones raise
      `OperationNotAllowed`. `connectedComponents()` return type aligned with other graphical models.
  
- aGrUM

    - **New: KTBN (k-order dynamic Bayesian networks)** (thanks to Seth Aguila and Anis Khacef): C++ engine behind
      the pyAgrum feature above -- construction, inference over an arbitrary time window (filtering and smoothing),
      automatic learning of the memory order K, and random generation.
    - Windows build reliability improvements (several linking/build fixes).
    - New CI job testing pyAgrum wheels against a conda-forge-like environment on Windows.
    - **CausalModel decoupled from BayesNet**: new DAG-only constructor; `observationalBN()` now optional
      (`hasObservationalBN()` guard); fixes `inducedCausalSubModel` silently building a BN with
      uninitialized CPTs. `connectedComponents()` now returns `NodeProperty<NodeId>`, like `DAGmodel`/`DiGraph`.
    - **BUILD_SHARED_LIBS=ON support**: per-module shared libraries for pyAgrum on conda-forge, with
      `GUM_PUBLIC_<MODULE>` visibility tagging across all modules and numerous accompanying Windows
      link/build fixes.
    - Documentation improvements and typo fixes.

## Changelog for 3.1.0

- pyAgrum

    - **fastGraph**:
        - Added `fastDiGraph()`, `fastUndiGraph()`, `fastMixedGraph()`, `fastDAG()`, and `fastPDAG()`. `fastGraph(desc)` is preserved as a single entry point that guesses the returned graph type from `desc`.
        - The dot-like syntax now accepts non-numeric tokens as node names (not only unsigned ints); malformed or
          type-incompatible descriptions raise `pyagrum.InvalidArc` / `pyagrum.InvalidEdge`
          instead of a generic error.
    - **Configuration**:
        - `defaults.ini` now carries typed metadata (`### type :: doc` comments) with validation; added `config.typed`
          accessor and key-deprecation support.
        - Boolean values are canonicalized to `True`/`False` at set time.
        - Deprecated `asBool`/`asInt`/`asFloat` accessors.
        - The configuration reference documentation is now generated from `defaults.ini`.
    - **Native GUM Format (jgum / bgum)**:
        - `saveGUM()` for `BayesNet`, `InfluenceDiagram`, and `MarkovRandomField` gains an `indent` parameter,
          defaulting to `core.default_jgumIndent`.
        - Aggregator and ICI model nodes are now serialized compactly instead of as dense CPTs.
    - **MCBNDistance**:
        - Wrapped the new `MCBNDistance` C++ class.
        - Fixed `animApproximationScheme` flicker by consolidating it into `utils.py`.
    - **Documentation**: several improvements.
    - **Misc**:
        - Refreshed `pydot>=2` requirement.

- aGrUM

    - **MCBNDistance**:
        - Added `MCBNDistance`, an independent Monte Carlo estimator of the KL divergence between two Bayesian networks. For a large BN, MCBNDistance is often faster and more accurate than the `GibbsBNDistance` estimator.
    - **Native GUM Format (jgum / bgum)**:
        - Aggregator and ICI model nodes are now serialized compactly instead of as dense CPTs.
        - Hardened aggregator/ICI serialization: `gum::Exception` on malformed input, O(N) writer,
          `std::optional` aggregator `value()`, private `addAggregator`/`addICIModel`, deduplicated aggregator dispatch.
    - **fastGraph**:
        - Replaced the ad hoc Python `fastGraph` parser with a generic C++ template,
          `gum::fastGraph<GRAPH_TYPE>(std::string_view)`, building a `DiGraph`, `UndiGraph`,
          `MixedGraph`, `DAG`, or `PDAG` from a dot-like textual description; node tokens can now be names (not only
          unsigned-int ids) and are preserved when the built graph feeds `moralGraph()`. Malformed or type-incompatible
          descriptions throw `InvalidArc`/`InvalidEdge` instead of being silently misread.
    - **StructuralMetrics**:
        - Guarded `precision`/`recall`/`f_score` against 0/0 division.
    - **PRM fixes**:
        - Fixed PRM test suites broken since the `internalGraph()` rename and the CxxTest-to-doctest migration.
        - Fixed `PRMInstance::_addReferingInstance_` storing the target attribute's safe name instead of the slot
          chain's own name, which broke SVED/StructuredBayesBall name resolution.
        - Promoted PRM to an independent CMake module (`PRM_DEPS=BN`) instead of folding it into
          `BN_DIRS`.
    - **Testing infrastructure**:
        - optimization, bug fixes to the new doctest infrastructure.
    - **Build & Tooling**:
        - `act guideline` gains a `--source` glob filter to restrict checks to matching files.
        - Added `gum_cppnb`, a standalone C++ notebook tool auto-installed by `act install aGrUM`, with BN/MRF/ID/CM
          tutorials.
        - Finalized the BN+BNLEARNING merge: dropped the redundant BN/learning glob entry
        - Required `swig>=4.3` (thanks to Julien Schueller).
        - Simplified CMake threading logic: `GUM_THREADS` cache variable (`stl`/`omp`) replaces the previous
          flag-assembly logic (thanks to Julien Schueller).

## Changelog for 3.0.0

This major release brings three headline changes: the causal module is promoted from pure Python to a first-class C++
module (`CM`), structure learning is extended with PC, FCI (with PAG output), GreedyThickThinning, and triangle
deletions in GreedyHillClimbing, and a new native GUM serialization format (`jgum` / `bgum`) is introduced for all
graphical models. It also consolidates widespread API modernisation (C++20 `std::format`, `string_view`, `optional_ref`,
`std::optional`, `concepts`) and several breaking renames detailed below.

- pyAgrum

    - **Breaking API**:
        - Graph path-finding functions `undirectedPath`, `directedPath`, `directedUnorientedPath`,
          `mixedOrientedPath`, `mixedUnorientedPath` now return `None` instead of raising `NotFound` (or returning `[]`)
          when no path exists.
        - Causal module renames: `CausalModel.observedBN()` → `observationalBN()`;
          `CausalModel.addLatentVariable(..., keepArcs=...)` parameter `keepArcs` renamed to
          `assumeNonSpurious`; `CausalModel.backDoor()`/`frontDoor()` return `None` instead of raising when no valid set
          exists (`set()` when the empty set is valid); `DoorCriteria`'s `EnumerationOptions`
          removed (options `excluded_nodes`, `max_cardinality`, `only_minimal`, `stopAtFirst` are now direct keyword
          parameters, all methods now static); `CausalImpact` direct access to `result` removed (use
          `impact()`); `Counterfactual.getResult()` renamed `impact()`; `DSeparation` renamed `Separation`.
        - `NodeId` and `NameOrId` type aliases removed from `pyagrum.ctbn` and `pyagrum.clg` (use `int` and
          `int | str`).
        - `_gum_add_properties_while_getstate_` removed; pickle metadata now handled by `updateMetaData()`
          (pickled objects from earlier versions may not unpickle correctly).
        - `BNClassifier` now requires a `DiscreteTypeProcessor` constructor parameter; `createBNClassifier`
          signature changed accordingly; binary prediction dispatch and `predict_proba` updated; `model()`
          method added (returns a copy of the underlying BN).
    - **Causal Module**:
        - Added SWIG Python bindings for the C++ causal module (`CausalModel`, `CausalFormula`,
          `DoorCriteria`, `Counterfactual`, ...).
        - Refactored `causalEffectEstimation` as a top-level subpackage.
        - Fixed type references in docstrings (`pyagrum.causal.CausalModel` → `pyagrum.CausalModel`) and restructured
          the causality section in the Sphinx documentation.
        - Updated causality notebooks; added `causal2graph` utility for causal graph visualization; added AST printing
          for `CausalImpact` results.
    - **Structure Learning (FCI / PAG)**:
        - Added SWIG bindings for `PAG` (Partial Ancestral Graph) and the FCI (Fast Causal Inference)
          algorithm.
        - Exposed `BNLearner.setAlgorithmFCI()`, `fciExhaustiveSepSet()` / `setFCIExhaustiveSepSet()`.
        - Added documentation and test suite for PAG/FCI.
    - **Native GUM Format (jgum / bgum)**:
        - Added `saveGUM()`, `loadGUM()`, `saveGUMstring()`, `loadGUMstring()` to `BayesNet`,
          `InfluenceDiagram`, and `MarkovRandomField`.
        - Added SWIG type mapping for `optional<vector<NodeId>>`.
        - Added `GumFormatTestSuite` covering jgum/bgum round-trips and string serialization.
        - Added Sphinx page `jgum-bgum-format.rst` and notebook *91-Tools-LoadAndSaveGraphicalModels*
          illustrating all I/O formats.
    - **qBNSampling** (experimental, thanks to Tibor Dubois, Thierry Rioual, Mehmet Gunes):
        - New `pyagrum.qBNSampling` module: quantum circuit encoding of Bayesian Networks and rejection-sampling
          inference.
    - **CLG (Conditional Linear Gaussian)**:
        - Added `CLG.asDiscreteBN()` to convert a CLG model to a discretized BN.
        - Added `CLG.__eq__`, `__getstate__`, `__setstate__` (pickle support).
        - New `CLGModelTestSuite` and extended `CLGInference`/`SEM`/`Sampling`/`Random` test suites.
        - `randomCLG` gains `max_parents` and `ratio_arc` parameters; `GaussianVariable` sigma guard added (thanks to
          Ima Bernada).
    - **BNClassifier & skbn** (thanks to Lou Toubiana):
        - Added `model()` method returning a copy of the underlying BN; full coverage
          `BNClassifierTestSuite`.
        - Refactored `skbn` for full sklearn API compliance: `ClassifierMixin` placed before
          `BaseEstimator` in MRO, fitted attributes renamed to the trailing-underscore convention (`bn_`,
          `threshold_`, `target_`, ...), `validate_data()` used for input validation in `fit`, `predict`, and
          `predict_proba`.
        - `fit(X, y)` signature is now positional and strictly sklearn-compliant; the old
          `fit(X=None, y=None, data=None, targetName=None)` form is removed.
        - Fixed pandas 2.x compatibility (`X` cast to `object` dtype before processing in `fit`) and suppressed a
          spurious sklearn `'X does not have valid feature names'` warning in `predict` /
          `predict_proba`.
    - **StructuralMetrics**:
        - Exposed `StructuralMetrics` (formerly `StructuralComparator`) with SHD, tp/fp/fn/tn accessors and SID
          (Structural Intervention Distance) for BN comparison.
        - Updated `GraphicalBNComparator` to delegate to `StructuralMetrics`; added `structuralFScore`.
    - **Tensor & Numpy**:
        - `Tensor` methods `random()`, `randomDistribution()`, `randomCPT()`, `noising()` now return `self`
          for chaining.
        - Added Python bindings for `mean()`, `variance()`, `stdDev()`, `isNumerical()`.
        - Numpy interop: new `as_nparray()`, `toarray()`, and `fillWith(ndarray)` methods; optimized
          `Tensor` numpy access with zero-copy `__getitem__` and `memcpy`-based `__setitem__` (`numpy >=
          1.7` required).
    - **Graph API**:
        - Exposed `nameFromId()`, `idFromName()`, `setName()`, `hasName()` on all graph types (`DiGraph`,
          `DAG`, `MixedGraph`, ...).
        - Added `connectedComponents()` (returns `dict[int, int]`), `connectedComponentsList()`, and
          `connectedComponentsCount()`.
        - Fixed missing `descendants()` / `ancestors()` on `DiGraph`; `NodeSet`, `ArcSet`, `EdgeSet` now use dedicated
          typemaps.
    - **Documentation**:
        - Added sentinel typedefs to replace `-> object` with precise Python return type annotations in generated
          bindings.
        - Added `%feature(docstring)` entries for all 2174 methods; docstrings follow NumPy format (100% docstring
          coverage).
    - **Performance & Infrastructure**:
        - Introduced `PYTHONIZED_MARGINALS` macro and global numpy import for generated inference code.
        - Lazy-import of `pandas` via `TYPE_CHECKING` (~240 ms saved on import time).
        - Added `-fvisibility=hidden`: `_pyagrum.so` reduced from 16.8 MB to 12.9 MB (−23 %).
        - Added full type annotations to all pyLibs (`lib/`, `clg/`, `skbn/`, `bnmixture/`, `ctbn/`,
          `causalEffectEstimation/`); added inference type aliases `BNInference`, `MRFInference`,
          `CNInference`; replaced `mypy` with **pyrefly** in `act guideline`, fixing all type errors across pyLibs;
          added `MatrixLike`/`ArrayLike` type aliases to `__init__.in.py`.
        - `BNMixture`: manifest-based `saveBNM`/`loadBNM`, `loadRetroCompatibleBNM` for backward compatibility; fixed
          `saveBNM`/`loadBNM` on Windows (colons in BN names).
        - `explain` (ShAP / SHALL): API improvements, causal SHAP fix, binary BN test resources added; fixed
          uninitialized array in `_labelToPos` (`np.empty` → `np.zeros`).
        - Rewritten `ipython.py`, new `jt2graph.py`, fixed `prepareDot` fontcolor; fixed `html2image`
          issues in notebook contexts and improved export cropping.
        - `act install`: support no-make mode via `cmake --install`; `--only` flag (alias for `--build
          no-make`). `act test pyAgrum`: persistent `--test_build_path` option. Fixed `fastPrototype`
          docstring separator; removed useless `newFactory` methods.

- aGrUM

    - **Breaking API**:
        - Graph path-finding functions `directedPath`, `directedUnorientedPath`, `undirectedPath`,
          `mixedOrientedPath`, `mixedUnorientedPath` now return
          `std::optional<std::vector<NodeId>>` (`nullopt` when no path exists), for `DiGraph`, `UndiGraph`,
          `MixedGraph`, `PDAG`, `CliqueGraph`, and all `GUM_DiGraphable`/`GUM_UndiGraphable`/
          `GUM_MixedGraphable` graphs.
        - Causal module renames: `CausalModel::observedBN()` → `observationalBN()`;
          `CausalModel::addLatentVariable(..., keepArcs=...)` parameter `keepArcs` renamed to
          `assumeNonSpurious`; `CausalModel::backDoor()`/`frontDoor()` return type `NodeSet` →
          `std::optional<NodeSet>` (`nullopt` = no valid set, `{}` = empty set is valid); `DoorCriteria`'s
          `EnumerationOptions` struct removed (options are now direct parameters, all methods now
          `static`), `DoorCriteria::nodesOnDirectedPaths(dag, X, Y)` return type `NodeSet` →
          `std::optional<NodeSet>`; `CausalImpact` direct access to `result` removed (use `impact()`);
          `Counterfactual<GUM_ELEMENT>` template parameter renamed from `GUM_SCALAR`, `getResult()` renamed
          `impact()`; `DSeparation` (in `CM/tools/`) renamed `Separation`.
        - `HashTable<Key,Val>::tryGet(key)` and related methods (`tryFirst`, `trySecond`, `tryPos`) now return
          `optional_ref<Val>` / `optional_ref<const Val>` instead of `Val*` / `const Val*`
          (`nullptr` if absent). `gum::optional_ref<T>` behaves like `std::optional` for references (C++26 feature
          backported); callers using `if (auto* p = table.tryGet(key))` must switch to
          `if (auto ref = table.tryGet(key))`.
        - `Signaler1<A>`, `Signaler2<A,B>`, `Signaler3<A,B,C>`, ... removed; use variadic `Signaler<A>`,
          `Signaler<A,B>`, `Signaler<A,B,C>`, ... instead.
        - Widespread `string_view` migration: `const std::string&` parameters replaced by
          `std::string_view` across the public API (BayesNet, variables, I/O readers, learning, ...); passing
          `std::string` or string literals remains compatible.
        - I/O writers' `write()` no longer `const`: `BNWriter<GUM_SCALAR>::write()` (and all subclass writers, including
          `GumBNWriter`) now takes the BN by non-`const` reference, to allow writers to call `bn.updateMetaData()`
          before serialization; `CredalNet::saveBNsMinMax()` is similarly affected.
        - New base class `DiscreteGraphicalModel`: `IBayesNet` and `IMarkovRandomField` now inherit from it, which
          factors five variable-map accessors (`variable`, `variableNodeMap`, `nodeId`,
          `idFromName`, `existsInModel`) previously duplicated in each interface; direct subclasses must no longer
          define those accessors themselves.
        - `DiscreteVariable::closestLabel` is now virtual (ABI change: recompilation required for any code linking
          against aGrUM as a shared library).
        - `DAGmodel::dag()` and `UGmodel::graph()` now return value copies (with node names propagated), not `const`
          references; use `internalDag()` / `internalGraph()` for the O (1) stable `const`
          reference when graph mutation through the model API is not needed.
        - `StructuralComparator` renamed `StructuralMetrics` (update all include paths and type names accordingly).
    - **Structure Learning**:
        - Added the `FCI` (Fast Causal Inference) algorithm producing a `PAG` (Partial Ancestral Graph)
          from data; integrated into `IBNLearner`/`BNLearner` (`setAlgorithmFCI`); fixed `possibleDSep`
          criterion (Zhang 2008); added exhaustive sepset mode (`setFCIExhaustiveSepSet`); enforced background knowledge
          in orientation rules (R1/R2/R9/R10).
        - Added the `PC` constraint-based structure learning algorithm, integrated into
          `IBNLearner`/`BNLearner` alongside Miic.
        - Added the `GreedyThickThinning` score-based structure learning algorithm, integrated into
          `IBNLearner`/`BNLearner`.
        - Extended `GreedyHillClimbing` with arc-triangle deletion operations:
          `GraphChangesSelector4DiGraph` now supports `applyArcDeletion`, `applyArcReversal`,
          `applyTriangleDeletion`; `LocalSearchWithTabuList` updated; `totalOrder` constraint added.
        - Independence tests refactoring: extracted `CachedContingencyCounter` base class from Chi2 and G2
          implementations; `IndependenceTest::statistics()` made pure virtual (overridden in
          `IndepTestChi2` and `IndepTestG2`); added silent-cell df correction in Chi2/G2 tests; fixed G2 df for sampling
          zeros; new `Chi2TestSuite`.
        - `ConstraintBasedLearning` refactoring: extracted `ConstraintBasedLearning` base class from Miic; extracted
          `CIBasedLearning` base class adding scorer-agnostic API (`learnPDAG`/`learnDAG`/`learnBN`); CMI types and
          comparators moved to Miic;
          `setMutualInformation()` injector added; `applyStructuralConstraints_` factored into
          `ConstraintBasedLearning`; renamed `scores_and_tests/` directory to `scores/`.
    - **Causal Module (CM) Development** (thanks to SCALNYX):
        - Promoted the causal module from pure Python to a first-class C++ module.
        - Introduced `CausalModel` and `CausalFormula`.
        - Developed an Abstract Syntax Tree (AST) for do-calculus, including LaTeX export and evaluation.
        - Added the `DoorCriteria` class for backdoor and frontdoor set enumeration.
        - Implemented ID/IDC algorithms and formula introspection.
        - Added `counterfactual` and `counterfactualModel` functions with associated tests.
    - **Native GUM Format (jgum / bgum)**:
        - Added `GumBNReader`/`GumBNWriter`, `GumIDReader`/`GumIDWriter`, `GumMRFReader`/`GumMRFWriter`
          supporting both JSON (`.jgum`) and binary (`.bgum`) serialization.
        - All GUM readers support `proceedFromString()` and a no-filename constructor for in-memory round-trips.
        - Extracted `_readVector_`/`_writeVector_` helpers to `GumBinaryIO.h`.
        - Fixed empty-BN jgum serialization; fixed binary writers to open files with `ios::binary`; fixed
          `IDReader::proceed()` return type (`void` → `Size`).
    - **Modeling & Core API**:
        - Added optional node name support to `NodeGraphPart`: `nameFromId()`, `idFromName()`,
          `setName()`, `hasName()`; names propagated to `toDot()` output (format: `id:name`);
          `checkConsistency()` made public, `friend` declarations for test suites removed;
          `GraphicalModel::_nameNodes_()` propagates node names to returned graphs (`moralGraph()`,
          `moralizedAncestralGraph()`, `EssentialGraph::pdag()` / `skeleton()`, `MarkovBlanket::dag()`).
        - Introduced `DiscreteGraphicalModel` to factorize variable management across `IBayesNet` and
          `IMarkovRandomField`.
        - Added `connectedComponents()` to `DAGmodel` and `UGmodel`, with C++ and Python tests for BN, ID, MRF; added
          `descendants()` and `ancestors()` to `MarkovBlanket` and `EssentialGraph`.
        - Replaced nullable pointers with `optional_ref<T>` and implemented `std::optional` in various interfaces; added
          a `data()` method to `MultiDimArray` for contiguous buffer access.
        - Made `DiscreteVariable::closestLabel(double)` virtual; added `DiscreteVariable::isNumerical()`
          (returns `true` iff `varType != LABELIZED`).
        - Added `Tensor::mean()`, `variance()`, `stdDev()` (fixes variance computation: was `E[X²]`, now
          `E[(X−μ)²]`); added `isCloseToZero()` / `isCloseToOne()` helpers used in these methods;
          `Tensor::toString` now uses Unicode box-drawing characters (│ ║ ─) for table borders.
        - `StructuralMetrics` (formerly `StructuralComparator`): added SHD metrics with tp/fp/fn/tn accessors; added SID
          (Structural Intervention Distance) for DAG-vs-DAG and `BayesNet` overload; name-based alignment for BN
          compare/SID.
        - `BIFXMLBNReader` improvements (thanks to Omi Johnson): added `std::istream` constructor for in-memory parsing;
          now reads the network `NAME` property from BIF/XML files.
        - C++20 graph concepts: added `GUM_DiGraphable`, `GUM_UndiGraphable`, `GUM_MixedGraphable` concepts for
          graph-agnostic programming; added generic path/reachability/cycle algorithms operating on any
          concept-satisfying graph type; added generic moralization and separation algorithms (`DAG`/`PDAG`
          methods now delegate); added generic `BayesBall` algorithm (`dSeparated` and
          `BayesBall::requisiteNodes` delegate); promoted `minimalCondSet`, `markovBlanket`, `areConnected`
          to the generic graph layer.
        - `CN` module: fixed critical bugs (invalid `delete[]` on `strtok` pointer, `setCPT` const-ref signature,
          `insertEvidenceFile` override placement, operator precedence in `LrsWrapper` guards); fixed naming convention
          violations (protected attributes renamed to trailing-underscore convention).
    - **Code Quality & Static Analysis**:
        - Replaced `std::stringstream` with `std::format` across all modules; added `override` specifier to all virtual
          method overrides; added `[[nodiscard]]` to `clone()` and factory methods; normalized include guards to the
          `GUM_SOMETHING_H` convention; added parent `#include` in `_inl.h`/`_tpl.h`
          files for IDE LSP support.
        - Integrated `clang-tidy` into `act guideline` (`check tidy` / `--correction` applies fixes); a DeepSeek
          static-analysis audit fixed all CRIT/HIGH/MED/LOW issues across the codebase;
          `clang-format` applied to C++ test suites and BN learning sources; fixed `noexcept` on
          `IndepTestChi2`/`G2` moves and braced-init returns.
        - Portability: fixed `int2Pow` to use `uint64_t` for portable 64-bit shift on Windows; fixed GCC 16 warnings
          (`-Warray-bounds` pragmas, `gum::Size` casts for signed/unsigned comparisons); fixed GCC
          `optimize` pragma guard against Clang in `BNLearner`; fixed `-Wextra-semi` and `extern template`
          SWIG warnings; fixed Windows compilation issues (binary writers, CI uninstall).
        - Learning: `MeekRules` improvements; fixed `propagateToCPDAG` (restored edges-before-arcs insertion order in
          PDAG); fixed `ArcDeletion` bug in `GraphChangesSelector4DiGraph`; `BayesBall`
          (`_bayesBall_`) replaced the `exists+insert+[]` pattern with `getWithDefault`, plus 9 deterministic tests.
        - Migrated the test framework from CxxTest to **doctest** (updated from 2.4.12 to 2.5.2, suppressed
          `-Wc2y-extensions`); replaced `GUM_CHECK_*` macros with `CHECK_*` across all test suites; replaced deprecated
          `tmpnam` with a `getTempFilePath` helper across all test suites; added `LpInterface`/`LrsWrapper` tests and
          marginal sanity checks; removed improper `try/catch`
          logic, replacing it with explicit existence checks; optimized Coco/R parser performance; fixed various MSVC
          compilation issues and name lookup errors (notably regarding `gum::Arc`).
        - Added move constructors and move assignment operators across the class hierarchy; fixed GUM debug macros and
          the atexit table.
        - CMake: removed uninstall target and obsolete policies; `AVLTree` move `operator=` no longer
          `noexcept` (contains `GUM_ERROR`).
    - **Build & Tooling**:
        - `act`: `--stats` flag for project stats; `--consolidate` split; `cm.h` and `base/io` added to the dependency
          map; `act guideline` gains `--dry-run`, `--check` with `+/-` syntax, non-persistent
          `--verbose`.

# Older changelogs

- [Changelogs for `2.*.*`](changelogs/changelogs.2.md)
- [Changelogs for `1.*.*`](changelogs/changelogs.1.md)
- [Changelogs for `0.*.*`](changelogs/changelogs.0.md)
