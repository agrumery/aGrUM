# aGrUM Changelog

## Changelog for 3.6.0 (future)

- pyAgrum

    - New features

        - **Variables**: `DiscretizedVariable.indexes(values)`, the indices of an array of numbers, computed all at once.
        - **Databases**: `BNDatabaseGenerator.setVarOrder` accepts node ids as well as names (for instance the result
          of `varOrder()`).
        - **Exact inference**: messages of `LazyPropagation`, `ShaferShenoyInference` and `VariableElimination` scaled
          by powers of 2, exponents of the scaled messages of `ShaferShenoyMRFInference` kept: P(e) may be far below
          the smallest float.
        - **Exact inference**: `evidenceLog2Probability()` of `LazyPropagation`, `ShaferShenoyInference` and
          `ShaferShenoyMRFInference` gives log2 P(e), finite even below the smallest float.
        - **Credal networks**: notebooks `24-Models_credalNetworks` (the model, its construction, learning, inference
          and I/O) and `27-Models_dynamicCredalNetworks` (dynamic credal networks, formerly the notebook 24).
        - **Credal networks**: `expectationMin` and `expectationMax` of `CNMonteCarloSampling` and
          `CNLoopyPropagation`: bounds of the expectation of every numerical variable (values of its states, middles
          of the intervals of a `DiscretizedVariable`), computed by `makeInference` without any setting.
        - **Credal networks**: `storeVertices`, `posteriorVertices` (a list of `Tensor`, one per vertex of the credal
          set of the posterior) and `saveVertices` of `CNMonteCarloSampling` and `CNLoopyPropagation`.
        - **Credal networks**: `setNumberOfThreads`, `getNumberOfThreads` and `isGumNumberOfThreadsOverriden` of
          `CNMonteCarloSampling` and `CNLoopyPropagation`.
        - **Inference**: `str` and `repr` of every inference engine (BN, MRF, ID, KTBN, credal networks) give a summary
          (name, number of nodes, of evidence, of targets, state) instead of the SWIG proxy; `engineName()` of every
          engine.
        - **k-TBN**: `KTBNInference.observations`, `interventions` (dict: node, value) and `targets` (set of names),
          with their numbers (`nbrObservations`, `nbrInterventions`, `nbrTargets`).
        - **Credal networks**: `posteriorsToString` of `CNMonteCarloSampling` and `CNLoopyPropagation` (the bounds of
          every state); `verticesToString` of `CredalNet`.
        - **Credal networks**: `hasEvidence`, `nbrEvidence`, `chgEvidence`, `eraseEvidence` and `updateEvidence` of
          `CNMonteCarloSampling` and `CNLoopyPropagation`, as for the inferences of a Bayes net.
        - **Credal networks**: `posteriorBounds` of `CNMonteCarloSampling` and `CNLoopyPropagation`: the tuple
          (`posteriorMin`, `posteriorMax`) of a variable.
        - **Credal networks**: `invalidateTensors` of `CNMonteCarloSampling` and `CNLoopyPropagation`, as for the
          inferences of a Bayes net: after a change of the credal sets of the credal network, the next inference uses
          the new ones.
        - **Credal networks**: `size`, `nodes`, `names`, `variable`, `idFromName` and `exists` of `CredalNet` (its
          variables, those of `srcBN()`).
        - **Credal networks**: new inference `CNGL2U` (generalized loopy 2U): a loopy propagation on an
          equivalent binary network; `controlledCN` and `binarizedCN` (its networks), `bitPosterior` (the bounds of the
          posterior of a bit of a variable).
        - **Credal networks**: `credalNetFromBN(bn, margin=...)` and `credalNetFromBN(bn, contamination=...)`: a
          credal network around a Bayes net (its `srcBN()`), ready for the inferences (`CredalNet.fromBNWithMargin`,
          `CredalNet.fromBNWithContamination`); copy of a `CredalNet` (`CredalNet(cn)`).
        - **Credal networks**: `CredalNet.setLinearConstraints(node, entry, A, b, Aeq, beq)`: a credal set given by
          linear constraints `A x <= b`, `Aeq x = beq` on the probabilities of the values of the node (lists or numpy
          arrays) or written as text (`["2*P(c0) <= P(c1)", "0.1 <= P(c2) <= 0.5"]`), its vertices computed;
          `setVertices` accepts the name of the node.
        - **Credal networks**: `CredalNet.minBN` and `maxBN`: the lower and upper probabilities as Bayes nets (not
          normalized), saved by any function which saves a Bayes net; for a credal set given by its vertices, the
          envelope of its vertices.
        - **Credal networks**: `CredalNet(file_min, file_max)` reads bif, jgum and bgum files (format given by the
          extension, `InvalidArgument` for another one).
        - **Credal networks**: GUM format (jgum/bgum, type `"CN"`) for `CredalNet`: the graph, and for each row of a
          CPT its credal set as it was given (vertices, intervals or linear constraints); `saveGUM`, `loadGUM`,
          `saveGUMstring`, `loadGUMstring`, pickle; `loadCN`, `saveCN` and `availableCNExts`. The CPTs of `srcBN()`
          and the perturbations are kept by the format, pickle, `copy.copy` and `copy.deepcopy`.
        - **Credal networks**: `CredalNet.credalSetSpecification` (vertices, intervals or linear constraints:
          `CredalNet.CredalSetSpecification_*`), `linearConstraints` (the rows `(A, b, Aeq, beq)`),
          `linearConstraintsToString` (the constraints written with the labels, as accepted by
          `setLinearConstraints`: `"0.1 <= P(low) <= 0.5"`, `P("very high")`) and `checkCredalSets`.
        - **Credal networks**: `CredalNet.setVertices`, `setInterval`, `setLinearConstraints`,
          `credalSetSpecification`, `linearConstraints` and `linearConstraintsToString`: a row of a CPT given by the
          values of the parents (`cn.setInterval("C", {"A": "yes"}, lower, upper)`, every parent given).

    - Behaviour changes

        - **Credal networks**: `CNLoopyPropagation` works on the variables of the credal network, whatever their number of
          states, with one interval of probability per state (extension of the algorithm A/R+): no more binarization. On a
          network without undirected cycle, its bounds contain the exact ones (they were wrong for a variable with more than
          two states). It accepts only hard evidence (`OperationNotAllowed` by `makeInference` otherwise) and gives the
          expectations and the vertices of every variable.
        - **Credal networks**: the error of `CNLoopyPropagation` (`epsilon`, `history`) measures the changes of the
          messages instead of those of the posteriors.
        - **Credal networks**: `approximatedBinarization` of `CredalNet` deprecated after 3.5.1 and without effect, as
          `NodeType_Indic` (never given by `nodeType`);
          `current_bn`, `credalNet_currentCpt` and
          `currentNodeType` deprecated after 3.5.1, use `srcBN`, `srcCredalSets` and `nodeType`;
          `computeBinaryCPTMinMax`, `hasComputedBinaryCPTMinMax`, `get_binaryCPT_min` and `get_binaryCPT_max`
          deprecated after 3.5.1, without replacement (the bounds of a binary credal network only).
        - **Exact inference**: `evidenceProbability` of `LazyPropagation`, `ShaferShenoyInference` and
          `ShaferShenoyMRFInference` returns 0 for an impossible evidence (it raised `IncompatibleEvidence`).
        - **Credal networks**: `CNMonteCarloSampling` skips the sampled Bayes nets in which the evidence is impossible
          (such a Bayes net usually raised `IncompatibleEvidence`); it raises only if the evidence is impossible in all.
        - **Learning**: `BNLearner(DataFrame)` and `BNClassifier` keep the values of a pandas or polars DataFrame as they
          are: spaces are no longer trimmed (`" a"` is not `"a"`); `None` and `NaN` are missing values whatever the
          `missingSymbols` (they were the label `"?"` when `"?"` was not one of them).
        - **Learning**: `BNLearner`, a column of at most 25 distinct real numbers (configuration key
          `learning.discretizationThreshold`) gives a `NumericalDiscreteVariable`, used as any discrete variable (it was
          continuous, hence refused by the learning); `KTBNLearner` and `KTBNAdaptiveLearner` too.
        - **Classifiers**: no progress bar any more in `showROC_PR`, `showROC` and `showPR`: their argument `show_progress`
          is deprecated and ignored.
        - **Classifiers**: in the figures of `showROC_PR`, one threshold is written above the curve and the other one below:
          they no longer overlap.
        - **Learning**: `DiscreteTypeProcessor` and `createBNClassifier`, the default `discretizationThreshold` is
          the configuration key `learning.discretizationThreshold` (25, unchanged); a proportion of distinct values is
          given by the new argument `discretizationRatio` (a `discretizationThreshold` less than 1 is deprecated).
          These two attributes are checked when they are set, and setting one of them removes the other.
        - **Credal networks**: `insertModalsFile` deprecated after 3.5.1 (the expectations use the values of the
          numerical variables); it raises `NotFound` for an unknown variable and `InvalidArgument` for a wrong number of
          values (they were ignored).
        - **Credal networks**: `marginalMin` and `marginalMax` of `CNMonteCarloSampling` and `CNLoopyPropagation`
          deprecated after 3.5.1, use `posteriorMin` and `posteriorMax` (the vocabulary of the inferences in Bayes nets).
        - **Credal networks**: names deprecated after 3.5.1: `CredalNet.src_bn` and `credalNet_srcCpt`, use `srcBN`
          and `srcCredalSets`; `dynamicExpMin`, `dynamicExpMax` and `CN` of `CNMonteCarloSampling` and
          `CNLoopyPropagation`, use `dynamicExpectationMin`, `dynamicExpectationMax` and `credalNet`.
        - **Credal networks**: `setRepetitiveInd` deprecated after 3.5.1: use `setRepetitiveIndependence` of
          `CNMonteCarloSampling` (`repetitiveIndependence` added); without effect for `CNLoopyPropagation`, which never
          used this option.
        - **Credal networks**: names of `CredalNet` deprecated after 3.5.1 (they described the implementation):
          `setCPT`, `setCPTs`, `fillConstraint`, `fillConstraints`, `bnToCredal`, `idmLearning`, `epsilonMin`,
          `epsilonMax`, `epsilonMean` and `instantiation`, use `setVertices`, `setAllVertices`, `setInterval`,
          `setAllIntervals`, `contaminate`, `learnImpreciseDirichletModel`, `perturbationMin`, `perturbationMax`,
          `perturbationMean` and `cptInstantiation` (a single row of a CPT for `setVertices`, `setInterval` and
          `setLinearConstraints`, all the rows for `setAllVertices` and `setAllIntervals`).
        - **Credal networks**: `CredalNet.saveBNsMinMax` deprecated after 3.5.1, save `minBN` and `maxBN` (or use
          `saveGUM`); `setVertices`, `setAllVertices` and `setLinearConstraints` set the envelope of the vertices in
          `minBN` and `maxBN`.
        - **Credal networks**: the vertices of a credal set given by intervals (constructors, `setInterval`,
          `setAllIntervals`, `contaminate`...) are computed when they are needed: `intervalToCredal` deprecated after
          3.5.1, without replacement; `setInterval` and `setAllIntervals` raise `CPTError` (a lower bound above its
          upper bound) or `InvalidArgument` (no distribution) at once; such intervals given to a constructor raise at
          the construction of an inference (`checkCredalSets`). Each credal set keeps how it was given (vertices,
          intervals or linear constraints): the vertices given by `setVertices`, `setAllVertices` and
          `setLinearConstraints` are kept (they were replaced by the vertices of their envelope, a larger credal set),
          and replace the vertices already set (they raised `DuplicateElement`).
        - **Credal networks**: a row out of the CPT raises `OutOfBounds` for the methods which set a credal set, as for the
          ones which read it (`setCPT` and `fillConstraint` raised `SizeError`).
        - **Credal networks**: `addArc`, `setAllVertices`, `cptInstantiation`, `domainSize` and `nodeType` of `CredalNet`
          accept the names of the nodes.
        - **Credal networks**: the results of `CNMonteCarloSampling` and `CNLoopyPropagation` (bounds, expectations,
          vertices) raise `OperationNotAllowed` before `makeInference` and after a change of the evidence (they gave
          the initial bounds 1 and 0); unlike the inferences in Bayes nets, the inference is not launched by a getter.
        - **Credal networks**: `str` of a `CredalNet` is a one-line summary (numbers of nodes, arcs, vertices); all its
          vertices are given by `verticesToString`.
        - **Inference**: the parameter of `setEvidence` and `updateEvidence` is `evs` for every engine (BN, MRF, ID,
          credal networks, `qBNRejection`, `CLGVariableElimination`), as in `showInference`; the keyword arguments
          `evidces` and `evidence` (`qBNRejection`, `CLGVariableElimination`) are deprecated after 3.5.1.
        - **Deprecations and removals**: the keyword argument `paramDiscretizationMethod` of
          `DiscreteTypeProcessor.setDiscretizationParameters` (deprecated in 2.0.0) is removed, use `parameters`; the
          message of a deprecated argument says `deprecated after <version>`.

    - Bug fixes

        - **Learning**: `BNLearner(source, bn)`, the numbers of the discretized variables were read with 7 digits: large
          numbers (dates in seconds) were counted in a wrong interval, close ticks raised `DuplicateElement`.
        - **Learning**: `BNLearner` and the k-TBN learners, a column of integers not written in the usual way (`01`, `007`,
          `-0`: codes) keeps its labels; the constructor raised `OperationNotAllowed`.
        - **Classifiers**: no more `IncompatibleEvidence` in the predictions of `BNClassifier` when the target has so many
          children (hundreds) that the likelihood of a row is below the smallest float.
        - **Instantiation**: `add` and `addVarsFromModel` keep the added variables alive: a temporary variable or model led
          to a crash, or to the name of another variable.
        - **Instantiation**: `fromdict` accepts the integers of numpy as positions, and names the value in the message for a
          negative one.
        - **Graphical models**: a variable or a name not found in a model is named in the message of the `NotFound` (no
          longer `No element with the key <0x...>`), which tells when the variable is the one of another model.
        - **Evidence**: `updateEvidence` with a list of `Tensor` always raised a `TypeError` for the inferences on Bayesian
          networks; `setEvidence` and `updateEvidence` of the inferences on Markov random fields and influence diagrams
          accept a list of `Tensor`, as documented by their signature.
        - **Credal networks**: false vertices (negative values, values above 1) for a credal set given by intervals or
          linear constraints, mostly from 8 states (integer overflow, no error raised); the vertices of intervals are
          now enumerated directly: exact, each given once.
        - **Credal networks**: `CNMonteCarloSampling`, a change of the repetitive independence after an inference was
          ignored by the results already computed; refused for a network that is not dynamic (`InvalidArgument`), the
          option stayed set, then `makeInference` dropped it with a message only.
        - **Credal networks**: `CredalNet(bn_min, bn_max)` and `CredalNet(file_min, file_max)` match the variables by
          name: with another order of the nodes or of the parents, the upper bounds of a variable were used for another
          one; networks with different variables, labels or parents raise `InvalidArgument` (late or no error before).
        - **Credal networks**: `saveVertices` raises `OperationNotAllowed` when the vertices are not stored (it wrote an empty
          file), `CNLoopyPropagation.saveInference` before `makeInference` (it wrote the bounds 1 and 0); the latter
          replaces an extension of any length by `.res`.
        - **Credal networks**: inferences on a credal network whose nodes have not the ids 0 to n-1 (built from a Bayes net
          with erased nodes) raised `NotFound`. On a credal network without any node: `InvalidArgument`.
        - **Credal networks**: `CredalNet(file)`, the credal sets of a node given in the file by an aggregator or a
          noisy-OR could not be changed (`OperationNotAllowed`).
        - **Credal networks**: `CNLoopyPropagation` reads the bounds of a binary node over all the vertices of its
          credal sets (only the first two were read).
        - **Exact inference**: no more `IncompatibleEvidence` for a possible evidence of very small probability
          (posteriors, `mpe`, `mpeLog2Posterior`, `CNMonteCarloSampling`, `BNMixtureInference.posterior`).
        - **Markov random fields**: `ShaferShenoyMRFInference`, P(e) or posteriors read a freed tensor after a change of
          evidence when a clique held only a soft evidence (unchanged, or erased since).
        - **Markov random fields**: `ShaferShenoyMRFInference`, the posterior of a variable without factor nor evidence
          raised `OperationNotAllowed` (now uniform).
        - **Exact inference**: P(e) of `LazyPropagation`, `ShaferShenoyInference` and `ShaferShenoyMRFInference` with a
          hard evidence of value v != 1 (`[0, 0.5]`): v counted once, as a likelihood (it was counted once per factor).
        - **Exact inference**: after an underflow, the scaled products kept a normal maximum but lost their small cells
          (below 2^-1074 without scaling): `IncompatibleEvidence` possible for a possible evidence.
        - **Exact inference**: posteriors of `LazyPropagation`, `ShaferShenoyInference` and `VariableElimination` were
          NaN when a product of likelihoods > 1 overflowed in a clique; such a product is now scaled.
        - **Tensors**: `maxIn` and `maxOut` returned 2.2e-308 instead of the maximum when all the values were negative.
        - **Exact inference**: with several threads, an exception raised during the inference (memory shortage for
          instance) blocked it forever instead of reaching the caller.
        - **Learning**: with `BNLearner(DataFrame)`, a value containing `#` truncated or removed its row, and a value
          containing a quote raised a `SyntaxError`.
        - **Learning**: `learnParameters` with a continuous variable raises `GumTypeError` with its name (it was
          `RuntimeError: C++ Bad Cast`); a column of dates (`2020-01-01`) or of texts such as `1-2` is no longer taken as
          continuous; a column containing `-` no longer prevents `BNLearner` from being created.
        - **Learning**: numbers too large for an `int` or a `float` (`12345678901`, `1e300`) no longer prevent
          `BNLearner` from being created (`stoi: out of range`).
        - **k-TBN**: `KTBNLearner` crashed with a column of real numbers; with too many distinct values, it now raises
          `GumTypeError` with the name of the variable.
        - **Learning**: `DiscreteTypeProcessor` with a proportion of distinct values: `audit` ignored it (every numerical
          column was continuous), and it was also applied to the columns of texts.
        - **Credal networks**: expectations of a variable whose name contains `_` (`my_var` looked for the values of
          `my`) and of decreasing values given by `insertModalsFile` (the lower bound stayed at the largest value).
        - **Credal networks**: `CNLoopyPropagation` stored the vertices only for the variables with expectations.
        - **Credal networks**: an inference after a change of the evidence kept the bounds of the former inference
          (`CNMonteCarloSampling`) or was not done (`CNLoopyPropagation`).
        - **Credal networks**: `intervalToCredal` raised `FatalError` when the lower bounds of a row of a CPT
          summed to one (one network out of two for `CredalNet(bn, bnmax)` with `bnmax` above `bn`): the credal set is
          this distribution; intervals that contain no distribution raise `InvalidArgument` (instead of `FatalError`),
          and the next computations of vertices no longer fail.
        - **Credal networks**: `setInterval(node, entry, lower, upper)` wrote the intervals of a row `entry` > 0
          at a wrong place of the CPT (from the position `entry`, over the row 0).
        - **Credal networks**: `CNLoopyPropagation` gave wrong bounds with evidence, even on a polytree, where L2U is
          exact: the message from a node with several parents to one of them read the wrong rows of its CPT, and a
          message was not sent again when only the messages from the other neighbours of the node had changed.
        - **Credal networks**: `CNLoopyPropagation` stopped too early with the default order of the messages, when an
          iteration changed messages but no posterior.
        - **Credal networks**: the computation of vertices from intervals or linear constraints read outside a buffer
          of lrs: same vertices, but a few milliseconds or several minutes for the same network.
        - **Credal networks**: a change of a binarized `CredalNet` was ignored by the inferences, a second
          binarization lost its bits and `current_bn` could read a freed network: the inferences no longer change
          the `CredalNet`.
        - **Credal networks**: crash of `CNLoopyPropagation` when used again after a refused soft evidence.
        - **Credal networks**: dynamic expectations: a variable such as `X_5000000` crashed the inference, a missing
          step was given as 0; the variables `X_t` form `X` only if their steps are exactly 0, ..., T (otherwise each
          keeps its name). For `CNLoopyPropagation` on a network that is not binary, they used the bits (wrong values,
          internal names) and ignored the modalities of `insertModalsFile`.
        - **Credal networks**: the expectations of `CNMonteCarloSampling` with `storeVertices(True)` were computed
          before the vertices of the threads were merged (lower bound = greatest value, upper bound = smallest);
          they use every sample, and no longer depend on `storeVertices`.
        - **Credal networks**: `makeInference` of `CNMonteCarloSampling` with `storeVertices(True)` could block with
          variables of 3 states or more (lrs used by several threads); lrs no longer closes the standard input.
        - **Credal networks**: `storeVertices(True)` with variables of 4 states or more could end the program (too many
          digits for lrs, `exit(1)`): lrs has 2295 digits instead of 108, beyond them `FatalError` is raised.
        - **Credal networks**: with the same seed, the vertices kept by `CNMonteCarloSampling` could depend on the run
          and on the number of threads (exact comparison with the bounds, a tolerance is used now).
        - **Credal networks**: checks at the definition of a `CredalNet`: a vertex with a value outside [0, 1] (or
          NaN) raises `CPTError`; a NaN bound of an interval or a coefficient that is not finite in
          `setLinearConstraints` raises `InvalidArgument` (a NaN made the computation of the vertices loop for ever);
          the bounds of an interval outside [0, 1] are brought back into [0, 1] (an infinite bound gave "no
          solution"); `contaminate` refuses a beta outside [0, 1] and, as `learnImpreciseDirichletModel` (which refuses
          a row without count), changes nothing when it raises; `addEvidence` and `chgEvidence` refuse a tensor over
          several variables or with another domain size (crash or wrong evidence).
        - **BayesNetFragment**: a fragment keeps its Bayes net alive (crash when the Bayes net was deleted first).
        - **Listeners**: the destruction of a model no longer calls the functions `whenArcDeleted` and
          `whenEdgeDeleted` of a listener kept by the user (`NameError` ignored at the end of a script).

    - Optimizations

        - **Credal networks**: the time to give the credal sets of a node row by row (`setAllVertices`, `setVertices`,
          `setInterval`, `setLinearConstraints`, reading of a GUM file) is linear in the number of rows, no longer
          quadratic: with 19683 rows, `setAllVertices` in 18 ms instead of 4.8 s, `loadGUMstring` in 46 ms instead of
          5.9 s.
        - **Credal networks**: `CNLoopyPropagation` no longer computes again a message whose inputs did not change: up to
          twice faster for a node with many parents (12 binary parents: 4 ms instead of 8 ms).
        - **Exact inference**: `evidenceProbability` and `evidenceLog2Probability` of `LazyPropagation`,
          `ShaferShenoyInference` and `ShaferShenoyMRFInference` compute only the messages toward the roots: P(e) alone
          25 to 43 % faster; P(e) then all the posteriors: unchanged (BN), 15 to 23 % faster (MRF).
        - **Exact inference**: without evidence, `evidenceLog2Probability` and `evidenceProbability` of
          `LazyPropagation` and `ShaferShenoyInference` return 0 and 1 without propagation (as the MRF inference):
          `CNMonteCarloSampling` without evidence about 3 % faster.
        - **Learning**: `BNLearner(DataFrame)` and `BNClassifier.fit` no longer write any temporary CSV file:
          for 200 000 rows and 37 columns, `BNLearner(DataFrame)` takes 0.12 s instead of 0.96 s (integers), 0.24 s instead
          of 0.80 s (strings), 0.05 s instead of 0.75 s (categories).
        - **Learning**: `BNLearner(DataFrame, bn)`, the real numbers discretized by the variables of `bn` are no longer
          converted to texts: 0.1 s instead of 3.3 s for 200 000 rows and 37 columns of distinct values;
          `BNClassifier.fit` on these data: 5.6 s instead of 9.3 s (MIIC). The columns that are not variables of `bn` are
          no longer read: 0.01 s instead of 1.9 s if `bn` has 2 of these 37 columns.
        - **Core**: the tables indexed by strings are no longer slow for strings of 8 characters that begin alike (`node_100`,
          `20200101`): `BNLearner` on 20 000 distinct dates 0.01 s instead of 0.96 s, `idFromName` up to 6 times faster.
        - **Learning**: `BNLearner`, the time to read a column is no longer quadratic in its number of distinct texts:
          0.02 s instead of 16 s for 40 000 distinct texts.
        - **Learning**: `BNLearner(csv, bn)`, the texts discretized by the variables of `bn` are read 2 times faster: 0.19 s
          instead of 0.40 s for 200 000 rows and 10 columns of distinct real numbers.
        - **Classifiers**: the probabilities of `BNClassifier` are computed for all the rows at once (same values): for
          100 000 rows, `predict` and `predict_proba` are 4 to 7 times faster, `fit` with a binary target 2 times faster.
        - **Classifiers**: the real numbers given to `BNClassifier` are discretized without any text: for 100 000
          rows and 20 columns of distinct values, `predict` takes 0.05 s instead of 1.0 s and `fit` (NaiveBayes, binary
          target) 0.7 s instead of 2.2 s.
        - **Classifiers**: `DiscreteTypeProcessor` computes the distinct values of a column only once: its variables are
          created 2 to 3 times faster (0.08 s instead of 0.25 s for 200 000 rows and 10 columns of distinct real numbers).

- aGrUM

    - New features

        - **Variables**: `DiscretizedVariable::indexes`, the indices of a set of numbers.
        - **Graphs**: `Arc` and `Edge` accepted by `std::format`, with the options of a string (`{:>8}`).
        - **Exact inference**: messages of the 3 exact BN inferences scaled by powers of 2 (exponents kept), exponents
          of the scaled messages of `ShaferShenoyMRFInference` kept.
        - **Exact inference**: `evidenceLog2Probability()`, declared in `EvidenceInference` and `EvidenceMRFInference`
          (default: log2 of `evidenceProbability()`), computed in the log domain by LP, SS and the MRF inference.
        - **Tensors**: scaling by powers of 2 (`tensorScaling.h`); **schedules**: post-processing of the result of
          an operation (`setResultPostProcessing`).
        - **Learning**: `BNLearner` built from any `IDBInitializer`; `DBInitializerFromColumns` and
          `DatabaseTable::insertColumns`: data already in memory, as columns encoded by a dictionary.
        - **Learning**: a `DBColumn` may hold numbers instead of labels; `DBTranslator::translateNumber`, without
          any text for a discretized variable.
        - **Credal networks**: expectations of every numerical variable (`DiscreteVariable::numerical`), computed by
          the inference engines without any setting.
        - **Credal networks**: `InferenceEngine::posteriorVertices` (by id or name): the vertices of the credal set
          of the posterior as `Tensor`s; it raises `OperationNotAllowed` when the vertices are not stored.
        - **Inference**: `engineName()` and a one-line `toString()` (name, nodes, evidence, targets, state) of every
          engine (`GraphicalModelInference`, `credal::InferenceEngine`, `KTBNInference`).
        - **k-TBN**: `KTBNInference::observations`, `interventions`, `targets` and their numbers (`nbrObservations`,
          `nbrInterventions`, `nbrTargets`).
        - **Credal networks**: `InferenceEngine::queries()` and `posteriorsToString()`; `CredalNet::verticesToString()`.
        - **Credal networks**: `InferenceEngine::hasEvidence`, `nbrEvidence`, `chgEvidence` and `eraseEvidence` (by id
          or name), as in `GraphicalModelInference`.
        - **Credal networks**: `InferenceEngine::posteriorBounds` (by id or name): the pair (`posteriorMin`,
          `posteriorMax`).
        - **Credal networks**: `InferenceEngine::invalidateTensors`, as in `GraphicalModelInference`: after a change of
          the credal sets of the credal network (referenced, not copied), the next inference reads them again.
        - **Credal networks**: `CredalNet::size`, `nodes`, `names`, `variable`, `idFromName`, `exists` (the variables
          of `srcBN()`).
        - **Credal networks**: `CNGL2U`, the algorithm GL2U (exact binarization of a credal network by control
          nodes, then loopy propagation), with `controlledCN`, `binarizedCN` and `bitPosterior`; `credal::BinarizedNet`,
          `credal::IntervalMessage` and `credal::IntervalCPT` (messages with one interval of probability per state).
        - **Credal networks**: `CredalNet::fromBNWithMargin(bn, delta)` ([max(0, p - delta), min(1, p + delta)]) and
          `CredalNet::fromBNWithContamination(bn, epsilon)` (epsilon-contamination), credal sets computed; `srcBN()`
          is `bn`.
        - **Credal networks**: `CredalNet::setLinearConstraints(id, entry, A, b, Aeq, beq)` (by id or name, entry index
          or `Instantiation`): a credal set given by linear constraints on the probabilities of the node, its vertices
          computed by lrs (`LpInterface`); `CredalNet::setVertices` by name.
        - **Credal networks**: `CredalNet(file_min, file_max)` reads bif, jgum and bgum files (`BIFReader` or
          `GumBNReader` chosen by the extension, `InvalidArgument` for another one).
        - **Credal networks**: `GumCNWriter` and `GumCNReader`: GUM format (jgum/bgum, type `"CN"`) for credal
          networks: the graph, and for each row of a CPT its credal set as it was given (vertices, intervals or
          linear constraints); the CPTs of `srcBN()` that are not the lower bounds and the perturbations.
        - **Credal networks**: `CredalNet::credalSetSpecification` (`CredalSetSpecification`), `linearConstraints`
          (`LinearConstraints`), `linearConstraintsToString` (with the labels of the variable), for a row given by its
          index or an `Instantiation`, and `checkCredalSets` (called by the constructor of `InferenceEngine`).

    - Behaviour changes

        - **Credal networks**: `CNLoopyPropagation` works on the variables of the credal network, whatever their number of
          states, with one interval of probability per state (extension of the algorithm A/R+): no more binarization. On a
          network without undirected cycle, its bounds contain the exact ones (they were wrong for a variable with more than
          two states). It accepts only hard evidence (`OperationNotAllowed` by `makeInference` otherwise) and gives the
          expectations and the vertices of every variable.
        - **Credal networks**: the error of `CNLoopyPropagation` (`epsilon`, `history`) measures the changes of the
          messages instead of those of the posteriors.
        - **Credal networks**: `approximatedBinarization` of `CredalNet` deprecated after 3.5.1 and without effect, as
          `NodeType_Indic` (never given by `nodeType`);
          `current_bn`, `credalNet_currentCpt` and
          `currentNodeType` deprecated after 3.5.1, use `srcBN`, `srcCredalSets` and `nodeType`;
          `computeBinaryCPTMinMax`, `hasComputedBinaryCPTMinMax`, `get_binaryCPT_min` and `get_binaryCPT_max`
          deprecated after 3.5.1, without replacement (the bounds of a binary credal network only).
        - **Exact inference**: `evidenceProbability` of `LazyPropagation`, `ShaferShenoyInference` and
          `ShaferShenoyMRFInference` returns 0 for an impossible evidence (it raised `IncompatibleEvidence`).
        - **Credal networks**: `CNMonteCarloSampling` skips the sampled Bayes nets in which the evidence is impossible
          (such a Bayes net usually raised `IncompatibleEvidence`); it raises only if the evidence is impossible in all.
        - **Learning**: `BNLearner`, a column of at most 25 distinct real numbers (configuration key
          `learning.discretizationThreshold`) gives a `NumericalDiscreteVariable` (it was continuous, hence refused by the
          learning); `KTBNLearner` and `KTBNAdaptiveLearner` too.
        - **Learning**: `DatabaseTable::betterTranslators` is deprecated, use `inducedTranslators`.
        - **Learning**: `DBCell::bestType` and `DBCell::bestDBCell` are deprecated after 3.5.1, use
          `inducedTypeFromString` and `inducedCellFromString`.
        - **Credal networks**: `insertModals` and `insertModalsFile` deprecated after 3.5.1 (the expectations use the
          values of the numerical variables); they raise `NotFound` for an unknown variable and `InvalidArgument` for a
          wrong number of modalities (they were ignored), nothing is changed then; `expectationMin` and
          `expectationMax` raise `ArgumentError` for a variable that is not numerical (they read a missing entry).
        - **Credal networks**: `InferenceEngine::marginalMin` and `marginalMax` deprecated after 3.5.1, use
          `posteriorMin` and `posteriorMax`.
        - **Credal networks**: names deprecated after 3.5.1: `CredalNet::src_bn` and `credalNet_srcCpt`, use `srcBN`
          and `srcCredalSets`; `InferenceEngine::dynamicExpMin` and
          `dynamicExpMax`, use `dynamicExpectationMin` and `dynamicExpectationMax`.
        - **Credal networks**: `InferenceEngine::setRepetitiveInd` and `repetitiveInd` deprecated after 3.5.1, use
          `setRepetitiveIndependence` and `repetitiveIndependence` of `CNMonteCarloSampling`; without effect for the
          other inferences, which never used this option.
        - **Credal networks**: names of `CredalNet` deprecated after 3.5.1 (they described the implementation):
          `setCPT`, `setCPTs`, `fillConstraint`, `fillConstraints`, `bnToCredal`, `idmLearning`, `epsilonMin`,
          `epsilonMax`, `epsilonMean` and `instantiation`, use `setVertices`, `setAllVertices`, `setInterval`,
          `setAllIntervals`, `contaminate`, `learnImpreciseDirichletModel`, `perturbationMin`, `perturbationMax`,
          `perturbationMean` and `cptInstantiation` (a single row of a CPT for `setVertices`, `setInterval` and
          `setLinearConstraints`, all the rows for `setAllVertices` and `setAllIntervals`).
        - **Credal networks**: `InferenceEngine::vertices` deprecated after 3.5.1, use `posteriorVertices`.
        - **Credal networks**: `CredalNet::toString()` and `InferenceEngine::toString()` are one-line summaries; their
          former content is given by `verticesToString()` and `posteriorsToString()` (names of the states instead of
          their indices, `OperationNotAllowed` when the results are out of date).
        - **Credal networks**: the getters of the results of `InferenceEngine` (bounds, expectations, vertices,
          `save*`) raise `OperationNotAllowed` before `makeInference` and after a change of the evidence.
        - **Credal networks**: `InferenceEngine` always uses the ids and names of `srcBN()`; `expectationMin` and
          `expectationMax` return by value.
        - **Credal networks**: the vertices of a credal set given by intervals (constructors, `setInterval`,
          `setAllIntervals`, `contaminate`...) are computed when they are needed: `intervalToCredal` deprecated after
          3.5.1, without replacement; `setInterval` and `setAllIntervals` raise `CPTError` (a lower bound above its
          upper bound) or `InvalidArgument` (no distribution) at once; such intervals given to a constructor raise at
          the construction of an inference (`checkCredalSets`). Each credal set keeps how it was given (vertices,
          intervals or linear constraints): the vertices given by `setVertices`, `setAllVertices` and
          `setLinearConstraints` are kept (they were replaced by the vertices of their envelope, a larger credal set),
          and replace the vertices already set (they raised `DuplicateElement`).
        - **Credal networks**: a row out of the CPT raises `OutOfBounds` for the methods which set a credal set, as for the
          ones which read it (`setCPT` and `fillConstraint` raised `SizeError`).
        - **Credal networks**: `addArc`, `setAllVertices`, `cptInstantiation`, `domainSize` and `nodeType` of `CredalNet`
          accept the names of the nodes.

    - Bug fixes

        - **Graphical models**: a variable or a name not found in a model is named in the message of the `NotFound` (no
          longer `No element with the key <0x...>`), which tells when the variable is the one of another model.
        - **Credal networks**: false vertices (negative values, values above 1) for a credal set given by intervals or
          linear constraints, mostly from 8 states (integer overflow, no error raised); the vertices of intervals are
          now enumerated directly: exact, each given once.
        - **Credal networks**: `CNMonteCarloSampling`, a change of the repetitive independence after an inference was
          ignored by the results already computed; refused for a network that is not dynamic (`InvalidArgument`), the
          option stayed set, then `makeInference` dropped it with a message only.
        - **Credal networks**: `CredalNet(bn_min, bn_max)` and `CredalNet(file_min, file_max)` match the variables by
          name: with another order of the nodes or of the parents, the upper bounds of a variable were used for another
          one; networks with different variables, labels or parents raise `InvalidArgument` (late or no error before).
        - **Credal networks**: `saveVertices` raises `OperationNotAllowed` when the vertices are not stored (it wrote an empty
          file), `CNLoopyPropagation.saveInference` before `makeInference` (it wrote the bounds 1 and 0); the latter
          replaces an extension of any length by `.res`.
        - **Credal networks**: inferences on a credal network whose nodes have not the ids 0 to n-1 (built from a Bayes net
          with erased nodes) raised `NotFound`. On a credal network without any node: `InvalidArgument`.
        - **Credal networks**: `VarMod2BNsMap::setCurrentSample` (`storeBNOpt(true)`) read outside a vector and did not keep
          the whole sample; `computeBinaryCPTMinMax` wrote outside a vector when the ids are not 0 to n-1.
        - **Credal networks**: `CredalNet(file)`, the credal sets of a node given in the file by an aggregator or a
          noisy-OR could not be changed (`OperationNotAllowed`).
        - **Credal networks**: `CNLoopyPropagation` reads the bounds of a binary node over all the vertices of its
          credal sets (only the first two were read).
        - **Exact inference**: no more `IncompatibleEvidence` when P(e) underflows (posteriors, MPE, CN sampling).
        - **Markov random fields**: `ShaferShenoyMRFInference`, P(e) or posteriors read a freed tensor after a change of
          evidence when a clique held only a soft evidence (unchanged, or erased since).
        - **Markov random fields**: `ShaferShenoyMRFInference`, the posterior of a variable without factor nor evidence
          raised `OperationNotAllowed` (now uniform).
        - **Exact inference**: P(e) of `LazyPropagation`, `ShaferShenoyInference` and `ShaferShenoyMRFInference` with a
          hard evidence of value v != 1 (`[0, 0.5]`): v counted once, as a likelihood (it was counted once per factor).
        - **Exact inference**: after an underflow, the scaled products kept a normal maximum but lost their small cells
          (below 2^-1074 without scaling): `IncompatibleEvidence` possible for a possible evidence.
        - **Exact inference**: posteriors of `LazyPropagation`, `ShaferShenoyInference` and `VariableElimination` were
          NaN when a product of likelihoods > 1 overflowed in a clique; such a product is now scaled.
        - **Tensors**: `maxIn` and `maxOut` returned 2.2e-308 instead of the maximum when all the values were negative.
        - **Schedules**: `SchedulerParallel::execute` blocked forever when an operation raised; the exception now
          reaches the caller.
        - **Learning**: `learnParameters` with a continuous variable raises `TypeError` with its name (it was
          `std::bad_cast`), `KTBNLearner` too (it crashed); `DBCell::isReal` no longer accepts `-`, `2020-01-01` nor `1-2`.
        - **Variables**: `index` of the numerical variables read only the beginning of a text: `2,5`, `2-3` or `2kg` were
          read as 2, even by `BNLearner` for a `DiscretizedVariable`, and `2.7` as 2 by `RangeVariable` and
          `IntegerVariable`; they now raise an error. `DiscretizedVariable< float >` accepts very small numbers (`1e-40`).
        - **Learning**: the real numbers of a database, and of `ContinuousVariable`, are read and written with a `.` whatever the
          locale of the program (`0.5` was not a number after `setlocale(LC_ALL, "fr_FR.UTF-8")`). As everywhere else,
          `1e-400`, `inf` and `0x10` are no longer numbers there, nor for `isNumerical`.
        - **Learning**: `BNLearner(data, bn)`, a `RangeVariable` or an `IntegerVariable` of `bn` accepts `1.0` for 1, as `index`: a
          pandas column of integers with missing values raised an error.
        - **PRM**: the name of a class with several parameters (`Printer<lambda=0.4,t=4>`) could change from one run to the
          next, and the same parameters could give two classes: the parameters are now sorted by name.
        - **Learning**: numbers too large for an `int` or a `float` no longer raise `std::out_of_range` in `BNLearner`
          nor in `DBCell` (`TypeError`, or the number stays a string).
        - **Learning**: `DBTranslator4DiscretizedVariable` reads the ticks and the numbers as doubles (they were floats).
        - **Learning**: `DBTranslator4DiscretizedVariable` ignored `isEmpirical` when it was built without missing symbols
          or from a `DiscretizedVariable< T >`; `DBCell::isReal` accepts `1e+16`.
        - **Credal networks**: a copy of a `CredalNet` (copy constructor or operator generated by the compiler)
          shared the binarized network of the original: freed twice. Copy and move are now defined (deep copy).
        - **Credal networks**: expectations of a variable whose name contains `_` (`my_var` looked for the
          modalities of `my`) and of decreasing modalities (the lower bound stayed at the largest modality).
        - **Credal networks**: `CNLoopyPropagation` stored the vertices only for the variables with expectations.
        - **Credal networks**: an inference after a change of the evidence kept the bounds of the former inference
          (`CNMonteCarloSampling`) or was not done (`CNLoopyPropagation`).
        - **Credal networks**: `intervalToCredal` raised `FatalError` when the lower bounds of a row of a CPT
          summed to one (one network out of two for `CredalNet(bn, bnmax)` with `bnmax` above `bn`): the credal set is
          this distribution; intervals that contain no distribution raise `InvalidArgument` (instead of `FatalError`),
          and the next computations of vertices no longer fail.
        - **Credal networks**: `setInterval(node, entry, lower, upper)` wrote the intervals of a row `entry` > 0
          at a wrong place of the CPT (from the position `entry`, over the row 0).
        - **Credal networks**: `CNLoopyPropagation` gave wrong bounds with evidence, even on a polytree, where L2U is
          exact: the message from a node with several parents to one of them read the wrong rows of its CPT, and a
          message was not sent again when only the messages from the other neighbours of the node had changed.
        - **Credal networks**: `CNLoopyPropagation` stopped too early with the default order of the messages, when an
          iteration changed messages but no posterior.
        - **Credal networks**: the computation of vertices from intervals or linear constraints (`LRSWrapper`) read
          outside a buffer of lrs (row 0 of its data never set): same vertices, but a few milliseconds or several
          minutes for the same network.
        - **Credal networks**: a change of a binarized `CredalNet` was ignored by the inferences, and a second
          binarization lost its bits: the inferences no longer change the `CredalNet`.
        - **Credal networks**: `CNLoopyPropagation` freed its messages twice when used again after a refused soft
          evidence.
        - **Credal networks**: `InferenceEngine::dynamicExpectations_` wrote outside a vector for a step greater than
          the number of steps (`X_5000000`) and gave 0 for a missing step: the variables `X_t` form `X` only if their
          steps are exactly 0, ..., T. The expectations of `CNLoopyPropagation` on a network that is not binary use the
          variables of `srcBN()`, with their values or the modalities of `insertModals`.
        - **Credal networks**: `CNMonteCarloSampling` with `storeVertices(true)` computed the expectations before
          merging the vertices of the threads (`expFusion_` before `verticesFusion_`).
        - **Credal networks**: checks at the definition of a `CredalNet`: vertices in [0, 1] (`CPTError`), NaN bounds
          and coefficients that are not finite refused (`InvalidArgument`), interval bounds clamped in [0, 1];
          `contaminate` (beta in [0, 1]) and `learnImpreciseDirichletModel` (a row without count refused) compute
          every bound before writing; `InferenceEngine::tensorEvidence_` checks the dimension and the domain size.
        - **Core**: `Rational::continuedFracFirst` raises `InvalidArgument` for a number that is not finite (its loop
          never stopped on NaN).
        - **Graphs**: the destruction of a graph no longer fires `onArcDeleted` and `onEdgeDeleted` (it never fired
          `onNodeDeleted`); `clear`, `clearArcs` and `clearEdges` still do.
        - **Core**: `gum::replace` did not end when the new text contained the replaced one, or when the replaced text was
          empty.
        - **PRM**: two instances of a class whose parameters differ only after the 6th digit no longer share the same
          subclass (the second one had the parameters of the first).

    - Optimizations

        - **Credal networks**: the time to give the credal sets of a node row by row (`setAllVertices`, `setVertices`,
          `setInterval`, `setLinearConstraints`, reading of a GUM file) is linear in the number of rows, no longer
          quadratic: with 19683 rows, `setAllVertices` in 18 ms instead of 4.8 s, `loadGUMstring` in 46 ms instead of
          5.9 s.
        - **Credal networks**: `CNLoopyPropagation` no longer computes again a message whose inputs did not change: up to
          twice faster for a node with many parents (12 binary parents: 4 ms instead of 8 ms).
        - **Markov random fields**: `ShaferShenoyMRFInference::evidenceProbability` 12 to 39 % faster (messages
          toward a root per component, exponents kept, instead of the calibrated junction tree).
        - **Exact inference**: `evidenceProbability` and `evidenceLog2Probability` of `LazyPropagation`,
          `ShaferShenoyInference` and `ShaferShenoyMRFInference` compute only the messages toward the roots: P(e) alone
          25 to 43 % faster; P(e) then all the posteriors: unchanged (BN), 15 to 23 % faster (MRF).
        - **Exact inference**: without evidence, `evidenceLog2Probability` and `evidenceProbability` of
          `LazyPropagation` and `ShaferShenoyInference` return 0 and 1 without propagation (as the MRF inference):
          `CNMonteCarloSampling` without evidence about 3 % faster.

## Changelog for 3.5.1

- pyAgrum

    - Behaviour changes

        - **Variables**: new `RangeVariable(name, desc, n)`; `LabelizedVariable(name, desc, n)` deprecated after 3.5.0
          (returns a `RangeVariable`; empty variable: `[]`, not `0`); `labels=` is its only keyword argument.
        - **Deprecations and removals**: `CNLoopyPropagation.saveInference` deprecated after 3.5.0 (`marginalMin`,
          `marginalMax`); removed (deprecated in 3.2 or before): `pyagrum.causal`, `lib.discretizer`, `lib.dynamicBN`
          (`pyagrum.ktbn`), `config.asInt/asFloat/asBool` (`config.typed`), `title` of `FlowLayout.add*`.
        - **LIMID**: `ShaferShenoyLIMIDInference.setImplicitNoForgetting(False)`; a non soluble LIMID is solved (local
          maximum, see `isSolvable`) instead of raising `FatalError`.
        - **CTBN**: `ctbn.Learner.learnCTBN` accepts any discrete variables.

    - Bug fixes

        - **Files**: values written and read back exactly in every text format, whatever the locale (6 digits or `float`
          before); an integer beyond `int` (written so in UAI) was read as 2147483647 without error.
        - **Temporary CSV files** of `BNLearner(DataFrame)`, `bn2roc` and `BNClassifier.fit` removed even on error;
          `BNLearner.state()` gives `"<DataFrame>"` as `"Filename"`.
        - **ROC and PR curves (`bn2roc`)**: data with one class raise `ValueError` (NaN rates before);
          `with_labels=False`, polars DataFrames and the labels `""` and `"NA"` (read as NaN) are handled.
        - **`BNClassifier`, `DiscreteTypeProcessor`**: `XYfromCSV(with_labels=False)` raised `TypeError`; `"+1"`,
          `"01"`, `""`, `"²"` are labels, not integers; strings of consecutive integers give a `RangeVariable`.
        - **Configuration**: the warning of a deprecated key designates the call of the user (or its `import pyagrum`);
          under `-W error`, neither the `ValueError` of the call nor the next notices are lost.
        - **Inference**: `posteriorUtility`/`meanVar` of a LIMID decision could come from a previous inference;
          `Loopy*Sampling.setVirtualLBPSize` refuses a size <= 0, infinite or NaN, and outdates the inference.
        - **Explanation, causality**: SHALL values leave out the rows with a missing value and no longer hide errors;
          the random learners of `causalEffectEstimation` given by name follow `pyagrum.initRandom`.

- aGrUM

    - Behaviour changes

        - **Variables**: new `RangeVariable(name, desc, n)` (`0..n-1`), used by the UAI readers, `CredalNet` and
          `KTBNGenerator`; `LabelizedVariable(name, desc, nbrLabel)` deprecated after 3.5.0.
        - **Deprecations**: after 3.5.0, `gum::getUniqueFileName` (predictable name, file not created: use
          `std::filesystem::temp_directory_path()`) and `CNLoopyPropagation::saveInference` (use `saveMarginals`).
        - **LIMID**: `setImplicitNoForgetting(false)`; a non soluble LIMID is solved by iterated single policy updating
          (local maximum) instead of raising `FatalError`; a diagram without decision is soluble.
        - **Exact numbers in files**: writers (bif, net, dsl, uai, bifxml, xdsl, o3prm, CN `save*`) give the shortest
          exact decimal; `BayesNetFactory`, `PRMFactory`, `fmdpFactory` take `double` instead of `float`.
        - **`Formula`** (CPTs of o3prm too): the unary minus binds less tightly than `^`: `-2^2` gives -4 (4 before).

    - Bug fixes

        - **Reading numbers**: independent of the locale (BIFXML looped, `fastPrototype` ticks, CN modal files);
          `1e-12` in o3prm; subnormals under libc++; `1e400`, or a size or an index beyond `int` (read as INT_MAX),
          is an error.
        - **`Formula`**: `"1-0.1"` was refused ("too many inputs"): the signs are operators, not parts of the numbers.
        - **Inference**: `posteriorUtility`/`meanVar` of a LIMID decision could come from a previous inference or SPU
          pass; Gibbs found no compatible first sample in about one run out of 1000 (evidence of a few percent);
          `LoopySamplingInference::setVirtualLBPSize` refuses a size <= 0, infinite or NaN, and outdates the inference.
        - **Credal networks**: `CredalNet(file_min, file_max)` ignored the errors of the BIF reader (`FatalError`);
          query and modal files: blank lines, any blank, CRLF, a modality not an integer refused, query kept on error.
        - **PRM**: an aggregate refused by its type is a `TypeError` of its class (no leak); gSpan `DFSCode`: `==`
          compared each edge code with itself, assignment kept deleted edge codes (double free).
        - **Variables and databases**: `DiscretizedVariable<float> == DiscretizedVariable<double>` was undefined
          behaviour; `BNDatabaseGenerator` failed with one variable and looped with an empty `csvSeparator`.

## Changelog for 3.5.0

Started as a bug-fix release, 3.5.0 brings several significant changes, none of them with a large impact
on existing code.

- pyAgrum

    - New features and behaviour changes

        - **Nodes by ids, names or both** in more methods (`BNLearner.useK2`, `setTotalOrder`, `knowing` of statistics,
          `Counterfactual`, `qBNMC`); `setTargets`, `Tensor` projections, `useK2`, `setSliceOrder` take any iterable.
        - **Exact inferences**: `VariableElimination` gets the methods of the other exact inferences; the nodes
          d-separated from the targets are always removed (see deprecations).
        - **BNClassifier**: the id of a node is the position of its column; constant columns are removed with a
          warning; new constraint `"MaxIndegree"`; `DiscreteTypeProcessor.audit` gives `param` for every variable.
        - **Learning**: `learnBN`/`learnParameters` raise `SizeError` for a CPT larger than
          `pyagrum.config['learning', 'maxCPTSize']` (10 GB, the process was killed by the system).
        - **mutilateBN** now relies on the C++ `BNMutilation`.
        - **causal2graph**: `causalImpact2dot` and `notebook.{get,show}CausalImpactGraph` draw a causal impact on its
          causal model (interventions, observations, impact, variables of the formula); `CausalImpact.formulaNames()`.
        - Deprecated after 3.4.0: `BayesNet.contextualize()` (use `mutilateBN`), `KTBNModality`, `PythonLoadListener`,
          `Instantiation.isMutable()`, `setRelevantTensorsFinderType()` (and the finder argument), `nbBins` of `audit`.
        - **Progress bars** (`generateSample`, ROC/PR functions, `computeScores`): `pyagrum.lib.progress.ProgressBar`,
          without `tqdm`; in a notebook, one output updated in place (a saved notebook shows only the final state).
        - **Names and labels of the variables**: an empty name, or an ASCII control character (`\n`, `\t`...) in a name
          or a label, raises `InvalidArgument` (see aGrUM).

    - Bug fixes

        - **No more crashes on chained calls and returned references**: a method returning the object returns the
          calling Python object, an object returned by reference keeps its owner alive; bad strings or ints raise.
        - **Exact inferences**: `eraseAllTargets()` erases the joint targets; `setMaxMemory()` in megabytes;
          `junctionTree()`/`joinTree()` give a copy; the barren nodes type is no longer read as the finder type.
        - **Pickling, `copy.deepcopy`, `saveGUM`** of BNs, IDs, MRFs, BN mixtures and CTBNs keep the variables (see
          aGrUM): a `BNClassifier` with float classes is restored exactly.
        - **BNClassifier**: unpickling with a constant column (#213); `predict`/`predict_proba` follow `classes_`;
          `fromTrainedModel` (order of the variables, binary target); null-probability rows raise.
        - **mutilateBN**: values by index or by labels, normalized soft interventions, ids as keys; invalid values
          (also NaN or infinite) raise `ValueError`.
        - **CausalEffectEstimation**: instruments with long names, adjustments checked by every `fit*`, clearer
          errors; a `TypeError` raised by the `fit` of an IV estimator is no longer hidden by a retry.
        - **KTBNDatabaseGenerator**: a negative length in `drawSamples` raises `OverflowError` (the CSV file was
          written endlessly).
        - **setTargets** of the inferences: every target is checked first, a refused call keeps the former targets
          (they were half replaced); 3 times faster (20 names: 0.96 µs instead of 2.99 µs).
        - **Evidence**: a refused evidence is not stored; a negative, NaN or infinite value is refused by every
          inference (`InvalidArgument`).
        - **causalImpact, counterfactual**: in `values` and `profile`, an int is an index and a str a label, as for the
          evidence (`1` was read as the label `"1"`); an unknown label raises instead of being ignored.
        - **BNLearner statistics**: a string given as `knowing` is one column (`"AB"` conditioned on `A` and `B`),
          `knowing=0` is the column 0 (it was ignored).
        - **DiscreteTypeProcessor**: a cut point rounded onto another edge is dropped (no `DuplicateElement`);
          `"expert"` ticks kept as given; `quantile` gives a dominant value its own bin, with a `UserWarning`.
        - **animApproximationScheme**: in a notebook, the final curve is no longer shown twice at the end of the cell.
        - **Memory leaks**: `+=`, `-=`, `*=`, `/=` of `Tensor` and `Instantiation`, `clone()`, structure listeners,
          `PRMexplorer` (a new `load()` replaces the PRM); CTBN tensors keep their variables (`computeCIMFromStats`).
        - Smaller fixes: missing files raise `GumIOError` for every format, `str` of a `ctbn.CIM`,
          `PRMexplorer.cpf()`, `getJT`, `JunctionTreeGenerator` with an MRF, documentation of several classes.

    - Optimizations

        - **BNLearner with a Dirichlet prior from a database**: the prior file is read once per `useDirichletPrior`
          instead of once per statistic or score (`chi2` on alarm: 124 µs instead of 7.2 ms).
        - **BNLearner with a Dirichlet prior from a BN**: the pseudo-counts already computed are reused during a
          learning (`learnBN` on alarm: -10% with BIC, -31% with BD).
        - **Strings given to pyAgrum**: read without an intermediate bytes object (`Instantiation.fromdict` with 40
          strings: 1.30 µs instead of 1.78 µs); a name with an embedded `\0` is no longer cut at it.
        - **BNClassifier**: `predict`/`predict_proba` compute one posterior per distinct configuration of the Markov
          blanket (10,000 rows: 4 ms instead of 53 ms on asia, 14 ms instead of 156 ms on alarm; same results).

- aGrUM

    - New features and behaviour changes

        - **Variables with fewer than 2 states are refused** by the models (except utility nodes): learning on a
          constant column raises `OperationNotAllowed`.
        - **Names and labels of the variables**: an empty name, or an ASCII control character in a name or a label,
          raises `InvalidArgument` (empty label accepted); such names gave unreadable or silently changed files.
        - **Duplicate values raise `DuplicateElement`**: integer, numerical and discretized variables (`{5,1,9,1}` gave
          4 states), `addTick`, the fast syntax (`A[5,1,9,1]`, `A{x|y|x}`).
        - **Variables created by the fast syntax have an empty description** (it was their name), as with the
          constructors, readers, learners, generators (KTBN, CTBN), `DiscreteTypeProcessor` and `BNClassifier`.
        - **Names of nodes** accepted by `ancestors`/`descendants`, `EssentialGraph`, `MarkovBlanket`,
          `VariableElimination::junctionTree`, `Instantiation::reorder`.
        - **New `BNMutilation`**: the Bayesian network modified by interventions and observations
          (`BayesNet::contextualize` deprecated after 3.4.0).
        - **Exact inferences**: Bayes-Ball pruning always (`RelevantTensorsFinderType`, `dSeparationAlgorithm` and
          `BayesBall::relevantTensors` deprecated after 3.4.0).
        - **Approximation schemes**: the burn-in of Gibbs is done once, before every stopping criterion
          (`approximation.burnIn` and `remainingBurnIn()` deprecated after 3.4.0).
        - **Learning**: new key `learning.maxCPTSize`; the min diff and min rate criteria of EM can be enabled
          together, `EMHistory()` gives the absolute differences of the log-likelihood whatever the criterion.
        - **Evidence**: values checked by `checkEvidenceValues` (an evidence of 0s raises `InvalidArgument`, it was
          `FatalError`); an unknown node id given to `eraseEvidence`/`has*Evidence` is documented as not an error.
        - **Containers**: `Set` is a `std::ranges::forward_range`.
        - **Build**: `act`: `--build-dir`, `test -m client` (a program compiled against the installed aGrUM),
          `guideline --check guards`.

    - Bug fixes

        - **GUM format (jgum, bgum): variables read back exactly** (`{10|9}`, `{1|2}`, labels with `|` or `:`,
          description), written as JSON objects when needed (version 2.0, refused by aGrUM <= 3.4).

        - **Readers**: an exception raised while reading is one error of the reader, with its message; a missing
          file throws `IOError` for every reader; the DSL reader goes on after a refused variable.
        - **UAI format of the Bayesian networks**: the last variable of a scope varies fastest and the functions
          follow the preamble (CPTs with 2 parents or more were permuted: old aGrUM UAI files are read differently).
        - **Exact inferences**: `mpe()` with targets or with a binary join tree, MRF joint targets, MRF messages
          scaled (no more NaN on large MRFs), `ShaferShenoyLIMIDInference<float>`, evidence hooks.
        - **Evidence**: NaN and infinite values were accepted (inferences, `BNMutilation`, KTBN); the credal
          inferences did not check the evidence at all (size, values, unknown variable).
        - **Approximation schemes**: `maxIter` checked at every iteration; `MCBNDistance` and `GibbsBNdistance` no
          longer stop at the first check; `ExactBNdistance` and `entropy` give exactly 0.
        - **Learning**: templates with non-contiguous ids, `useDirichletPrior(bn)` by names, repeated columns, EM
          min diff criterion on a decrease, `KTBNLearner` domains from every trajectory; MIIC keeps its exceptions.
        - **Memory**: leaks (readers, aggregators, credal threads, MIIC, CNF writer, O3PRMR, parsers, `TaxiSimulator`,
          `jointMutualInformation`), reads beyond the scanners' buffer, double delete of a scheme listener.
        - **O3PRMR**: a command outside any request block (`O3prmrInterpreter::interpretLine`) was ignored; copying a
          session copies its commands (they were shared).
        - Smaller fixes: `BayesNetFragment` by name, `SimplicialSet`, `maxNonOneParam()`; CMake package with
          `AGRUM_BUILD_SHARED_LIBS` (#212); `act doc --build-dir`; pyLibs copied by every build of pyAgrum.
        - **Build of pyAgrum**: an incremental build keeps the symbols of the core newly used by a module (the trimmed
          core was scanned: `ImportError`).

    - Optimizations

        - **Exact inferences**: `LazyPropagation::mpe()` keeps the junction tree: a posterior after `mpe()` costs
          75% of a full inference instead of 107%.
        - **Learning**: `BNLearner` moved without copy (2 µs instead of 120 µs); Dirichlet prior: CSV read once
          (`chi2` on alarm: 124 µs instead of 7.2 ms), BN posteriors reused (`learnBN` on alarm: -10% to -31%).
        - **Tensor**: moves are `noexcept`, a growing `std::vector< Tensor >` moves its tensors instead of copying
          them (2000 `push_back` of 1000-entry tensors: 0.67 ms instead of 1.66 ms).
        - **act**: the build directories are no longer walked to know whether cmake must run (16 ms instead of 371 ms
          for each `act lib`/`test` of pyAgrum) or for `--force-swig`.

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
