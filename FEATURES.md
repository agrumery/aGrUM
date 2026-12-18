# aGrUM/pyAgrum features

What aGrUM (C++) and pyAgrum (Python) implement, for each class of graphical models and each fundamental notion: how
to build a model, the file formats, and the algorithms. Unless stated otherwise, a feature is available in C++ and in
Python. See the [pyAgrum documentation](https://pyagrum.readthedocs.io/) for the API.

## Contents

- Fundamental notions: [Variables](#variables), [Tensors](#tensors), [Graphs](#graphs), [Databases and statistics](#databases-and-statistics)
- Graphical models: [Bayesian networks](#bayesian-networks), [Influence diagrams](#influence-diagrams),
  [Markov random fields](#markov-random-fields), [Credal networks](#credal-networks), [Causal models](#causal-models),
  [Dynamic Bayesian networks](#dynamic-bayesian-networks-k-tbn), [Continuous-time Bayesian networks](#continuous-time-bayesian-networks-ctbn),
  [Conditional linear Gaussian models](#conditional-linear-gaussian-models-clg), [Mixtures of Bayesian networks](#mixtures-of-bayesian-networks),
  [Probabilistic relational models](#probabilistic-relational-models-prm), [Factored MDPs](#factored-markov-decision-processes-fmdp)
- [Python tools](#python-tools)

---

## Variables

- Discrete variables: labelized, range, integer, numerical, discretized (from ticks, optionally empirical).
- Fast syntax to create any kind of variable from a compact description (`a[10]`, `a{x|y|z}`, `a[0,1,5,10]`...).
- Discretization of tabular data (Python): uniform, quantile, k-means, NML, CAIM and MDLP (supervised), expert ticks.

## Tensors

- Multi-dimensional tables indexed by discrete variables (CPTs, factors, posteriors, utilities): combination,
  marginalization (sum, max, min, product), conditioning, normalization, argmax/argmin, entropy, KL divergence...
- Dense, sparse and decision-diagram (function graph) implementations.
- Deterministic and ICI CPTs: aggregators (and, or, count, exists, forall, min, max, median, sum, amplitude), noisy-OR,
  noisy-AND, logit.
- Schedules of tensor operations, executed sequentially or in parallel.

## Graphs

- Classes: directed graph, DAG, undirected graph, mixed graph, PDAG, chain graph, CPDAG, MPDAG, marked graph, MAG, PAG,
  clique graph / junction tree.
- Build: fast syntax (`A->B<-C`, `A-B`, `A o-> B`), complete graphs; I/O: GUM format (jgum/bgum), pickle, DOT export.
- Paths and orders: topological order, cycle detection (incremental for DAGs), directed/undirected/mixed paths,
  ancestors, descendants, anteriors, connected and chain components, Markov blanket.
- Separation: d-separation (DAG, PDAG, CPDAG, MPDAG), c-separation (chain graphs), m-separation (MAG), Bayes-Ball
  (d-connected and requisite nodes), moral and moralized ancestral graphs.
- Chordality and elimination: chordality test, lexicographic BFS, maximum cardinality search, perfect elimination
  ordering, degeneracy ordering.
- Triangulation: default (simplicial-based) heuristic, given elimination order, partial-order constrained (influence
  diagrams), incremental; junction trees, binary join trees, minimum spanning forest (Prim).
- Equivalence classes: CPDAG of a DAG, consistent DAG extension, Meek rules (R1-R4), MPDAG from background knowledge,
  MAG/PAG tests, representative MAG of a PAG.

## Databases and statistics

- Learning databases from CSV files, SQL sources (ODBC, C++) and pandas DataFrames, with missing values.
- Contingency tables (multithreaded), chi2 and G2 independence tests, kNML penalty.
- Priors: none, smoothing (Laplace), K2, BDeu, Dirichlet from a database or a Bayesian network.

---

## Bayesian networks

- Build: from scratch, fast syntax, random generation (Markov chain over DAGs, bounded parents or induced width), BN
  fragments, mutilation by interventions and observations.
- I/O: BIF, BIFXML, DSL, XDSL, NET (Hugin), UAI, O3PRM, GUM (jgum/bgum), pickle; CNF encodings (C++).
- Exact inference: lazy propagation, Shafer-Shenoy, variable elimination (posteriors, joint posteriors, evidence impact,
  soft and hard evidence); MPE by lazy propagation; probability of evidence by lazy propagation and Shafer-Shenoy,
  also as a logarithm.
- Approximate inference: loopy belief propagation; Gibbs, Monte Carlo, weighted and importance sampling, each optionally
  initialised by loopy belief propagation; quantum sampling, with Grover amplification for evidence (qBN, Python).
- Parameter learning: maximum likelihood, EM with missing values, priors.
- Structure learning:
  - score-based: greedy hill climbing, extended greedy hill climbing, local search with tabu list, K2, greedy
    thick-thinning; scores AIC, BIC, BD, BDeu, K2, fNML, log-likelihood;
  - constraint-based: MIIC, PC (stable), FCI (PAG with latent variables);
  - constraints: forbidden/mandatory arcs, possible edges, max indegree, slice order, total order, no parents/children,
    initial DAG.
- Sampling of databases from a BN (CSV, pandas).
- Tools: distances between BNs (KL, Hellinger, Bhattacharyya, Jensen-Shannon; exact or by sampling), structural metrics
  (precision, recall, F-score, SHD, SID), information theory (entropy, mutual information, variation of information),
  essential graph.
- Classification (Python): scikit-learn compatible classifier, learned as naive Bayes, TAN, Chow-Liu tree or with any
  structure learning algorithm.

## Influence diagrams

- Build: from scratch, fast syntax (`*D` decision, `$U` utility), random generation (with random utility tables).
- I/O: BIFXML, GUM (jgum/bgum), pickle.
- Inference (Shafer-Shenoy on a junction tree, optimal policies, MEU mean and variance, posterior utilities):
  - classical influence diagram, under the no-forgetting assumption;
  - LIMID by single policy update (exact for soluble LIMIDs);
  - non-soluble LIMID by iterated single policy updating.

## Markov random fields

- Build: from scratch, fast syntax (`A--B--C`), from a Bayesian network (moralization).
- I/O: UAI, GUM (jgum/bgum), pickle.
- Inference: Shafer-Shenoy (exact: posteriors, joint posteriors, evidence impact, probability of evidence, also as a
  logarithm).
- Display as an undirected graph or as a factor graph.

## Credal networks

- Build: from lower/upper Bayesian networks, from intervals, from a BN with count-based perturbation, from counts
  (imprecise Dirichlet model); approximate binarization.
- I/O: lower/upper Bayesian networks; evidence, query and modal files; inference results (marginals, expectations,
  vertices).
- Inference: loopy propagation (L2U, binary networks), Monte Carlo sampling of vertices; lower/upper marginals and
  expectations.

## Causal models

- Build: causal DAG with latent variables, from a Bayesian network.
- Identification: backdoor and frontdoor criteria (check, enumerate, find adjustment sets), do-calculus (ID and IDC
  algorithms); identified formulas in LaTeX.
- Inference: causal impact P(y | do(x), z), counterfactuals (twin network).
- Causal effect estimation from data (Python): ACE, CACE, ICE, LATE with automatic adjustment identification (RCT,
  backdoor, generalized frontdoor, instrumental variable) and estimators: CausalBN, difference in means, S/T/X-learners,
  propensity score stratification, IPW, simple and generalized plug-in, Wald, Wald IPW, normalized Wald IPW, TSLS, or a
  user-provided estimator.

## Dynamic Bayesian networks (k-TBN)

- Build: k-order template with temporal and atemporal variables, unrolling, random generation.
- I/O: GUM (jgum/bgum).
- Inference: Murphy's interface algorithm generalized to order k.
- Learning from trajectories: all the BN structure learning algorithms at a fixed order, or with automatic selection of
  the order (BIC, AIC, fNML); sampling of trajectory databases.

## Continuous-time Bayesian networks (CTBN)

Python only.

- Build: conditional intensity matrices, random generation.
- I/O: trajectories from CSV files.
- Inference: exact by amalgamation, forward sampling.
- Learning: CTPC (continuous-time PC) with Fisher-F/chi2 independence tests, CIM estimation.

## Conditional linear Gaussian models (CLG)

Python only.

- Build: Gaussian variables and linear arcs, random generation.
- I/O: SEM (structural equation model) text format.
- Inference: variable elimination on canonical forms, forward sampling.
- Learning: PC with independence tests bounding the FWER (Rademacher averages).

## Mixtures of Bayesian networks

Python only.

- Build: weighted mixtures, bootstrap mixtures.
- I/O: GUM (jgum/bgum).
- Inference: weighted posteriors; reference posteriors with bootstrap intervals.
- Learning: from several weighted databases, or by Bayesian bootstrap of one database.

## Probabilistic relational models (PRM)

C++ only, except the Bayesian networks to/from O3PRM and the exploration of a PRM (Python).

- Build: types, classes, interfaces, attributes (CPTs or formulas), aggregates, reference slots, systems; random
  generation.
- I/O: O3PRM language, O3PRMR query language, Bayesian networks to/from O3PRM.
- Inference (C++): grounded inference (any BN algorithm), structured variable elimination (SVE, SVED), structured
  inference with pattern mining (gSpan), structured Bayes-Ball.

## Factored Markov decision processes (FMDP)

C++ only.

- Build: actions, transitions and rewards as decision diagrams or trees.
- I/O: `.dat` format; simulators (generic, Taxi, Factory).
- Planning: SPUDD (decision diagrams), SVI (decision trees), adaptive R-max.
- Learning: SDyna framework (SPITI, SPIMDDI, R-max, random exploration), incremental induction (ITI, IMDDI) with chi2,
  G-test or least-square tests.

---

## Python tools

- Notebook display of every model, of inference results, of tensors and of junction trees; image export.
- Explainability: Shapley values (marginal, conditional, causal), Shall values, independence tests of the non-arcs,
  entropy/mutual information graphs, generalized Markov blankets.
- Evaluation: ROC and precision-recall curves of a BN used as a classifier, log-likelihood of a database, graphical
  comparison of two BNs.
