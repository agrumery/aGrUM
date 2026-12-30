A credal network :cite:`cozman2000credal` replaces each conditional probability table of a Bayesian network by
credal sets: for each variable :math:`X_i` and each configuration :math:`\pi_i` of its parents, a closed convex set
:math:`K(X_i \mid \pi_i)` of distributions, given in pyAgrum by its vertices. The local sets are separately specified
(one per parent configuration) and the network represents their **strong extension**

.. math::

   K(X) = \mathrm{CH}\left\{ P : P(x) = \prod_i P_i(x_i \mid \pi_i),\ P_i(\cdot \mid \pi_i) \in K(X_i \mid \pi_i) \right\},

the convex hull of the joint distributions of all the Bayesian networks whose conditional distributions are taken in
the local sets. An inference computes, for each value :math:`x` of a variable, the lower and upper posteriors
:math:`\min_{P \in K} P(x \mid e)` and :math:`\max_{P \in K} P(x \mid e)`; they are reached on combinations of
vertices of the local sets :cite:`cozman2000credal`, which is what `pyagrum.CNMonteCarloSampling` exploits.

**Building the credal sets.** Each local set is given by its vertices, by intervals or by linear constraints, and
keeps this specification; the inferences use its vertices, deduced from it.

- From lower and upper probabilities :math:`l_k \leq p_k \leq u_k` (two Bayesian networks, ``setInterval``): the
  vertices of :math:`\{p : l \leq p \leq u, \sum_k p_k = 1\}` are enumerated (lrs) when they are needed; an empty
  set is reported by ``checkCredalSets``, called by the construction of an inference.
- From linear constraints :math:`A p \leq b`, :math:`A_{eq} p = b_{eq}` (``setLinearConstraints``): the vertices of
  the polytope intersected with the simplex.
- From a Bayesian network of counts, ``learnImpreciseDirichletModel(s)`` applies the imprecise Dirichlet model
  :cite:`walley1996inferences`: with :math:`n_k` the count of the value :math:`k` for a parent configuration and
  :math:`N = \sum_k n_k`, the set is :math:`p_k \in [n_k/(N+s),\, (n_k+s)/(N+s)]`, whose vertices are
  :math:`(n + s\,e_k)/(N+s)`. In pyAgrum :math:`s` is an integer and :math:`s = 0` (the default) gives the precise
  frequencies. With ``keepZeroes``, a value never observed keeps a null probability, and a configuration where a
  single value was observed stays precise. ``lagrangeNormalization`` adds 1 to all the counts of the configurations
  that contain a zero.
- ``contaminate(beta, ...)`` makes a Bayesian network imprecise as in :cite:`hourbracq2013dynamic`: each distribution
  :math:`p` becomes :math:`p_k \in [(1-\varepsilon)\,p_k,\ (1-\varepsilon)\,p_k + \varepsilon]` (a linear-vacuous
  mixture, whose vertices put the mass :math:`\varepsilon` on one value), with
  :math:`\varepsilon = \beta^{\ln(N+1)}` where :math:`N` is the number of cases observed for the parent
  configuration: the more data, the less imprecision; :math:`\beta = 0` keeps the network precise, :math:`\beta = 1`
  or :math:`N = 0` makes the distribution vacuous. ``perturbationMin``, ``perturbationMax`` and ``perturbationMean``
  summarize the :math:`\varepsilon` used.

**Choosing an inference.** The exact lower and upper posteriors are hard to compute in general; the
three inferences approximate them with different guarantees:

- `pyagrum.CNMonteCarloSampling` gives an **inner approximation**: its intervals always lie inside the exact ones and
  widen with the number of samples, without reaching them in a known time. It accepts any structure, variables with
  any number of values, soft evidence, and dynamic networks (with or without repetitive independence). Each sample is
  an exact inference in a Bayesian network, and the number of combinations of vertices to explore grows with the
  number of local sets and of their vertices.
- `pyagrum.CNLoopyPropagation` is fast: an iteration sends interval messages along the arcs, at a cost exponential only
  in the number of parents of a node. Without undirected cycle, it gives an **outer approximation**: its intervals
  contain the exact ones, and are equal to them with binary variables and positive probabilities. With cycles, its bounds
  are approximate, neither inner nor outer. Only hard evidence is accepted.
- `pyagrum.CNGL2U` is a loopy propagation on an equivalent binary network :cite:`antonucci2010generalized`. This network
  has cycles, so its bounds are approximate, neither inner nor outer, and it is slower. Only hard evidence is accepted.

They can be used together: an interval found by sampling is included in the exact one, so the bounds of a propagation
that are narrower than it reveal its error.
