CNLoopyPropagation is Pearl's propagation with intervals of probabilities. It extends the algorithm A/R+
:cite:`darocha2003inference`, defined for polytrees, to any graph. With binary variables only, its messages are those
of L2U :cite:`ide2008approximate`, the loopy version of 2U :cite:`fagiuoli19982u`. It requires a separately specified
credal network.

**The messages.** A message is a set of distributions over the states of one variable, given by one interval per
state: :math:`C(l, h) = \{p : l_i \leq p_i \leq h_i,\ \sum_i p_i = 1\}`. Each bound is computed over all the choices
of a distribution in the messages received and of a vertex in each credal set.

- The message :math:`\pi` of :math:`X` with the parents :math:`U_1, \ldots, U_n` bounds
  :math:`\sum_u P(x \mid u) \prod_i \pi_i(u_i)`. This expression is linear in each :math:`\pi_i`: its extreme values are
  reached at vertices of the sets :math:`C(l, h)`, which are enumerated.
- The message :math:`\lambda` of :math:`X` to :math:`U_i` bounds, for each :math:`u_i`, the likelihood
  :math:`\sum_x \lambda(x) \sum_{u_j, j \neq i} P(x \mid u) \prod_{j \neq i} \pi_j(u_j)`, normalized.
- The posterior bounds the distributions proportional to :math:`\pi(x) \lambda(x)`, where :math:`\lambda` is the
  product of the messages of the children. For the state :math:`x`, the upper bound takes the highest
  :math:`\lambda(x)` and the lowest :math:`\lambda` of the other states, and conversely for the lower bound.

With more than 65536 combinations of vertices, the parents are eliminated one after the other: the bounds are then
wider, never narrower.

**The guarantee.** If the graph has no undirected cycle, the bounds contain the exact lower and upper posteriors. With
binary variables and positive probabilities, they are equal to them. With more states, they may be wider, because an
interval per state is a larger set than the one it comes from. With cycles, the bounds are approximate, neither inner nor
outer, as those of a loopy belief propagation (see `pyagrum.LoopyBeliefPropagation`).

Only hard evidence is accepted.

**The expectations.** For a variable with the numerical values :math:`v_1, \ldots, v_n`, the propagation only gives an
interval :math:`[l_i, u_i]` for each :math:`P(X = v_i \mid e)`. The bounds of the expectation are the extreme ones over all the distributions within these intervals:

.. math::

   \underline{E}(X \mid e) = \min \Big\{ \sum_i p_i v_i \;:\; l_i \leq p_i \leq u_i,\ \sum_i p_i = 1 \Big\},

and :math:`\overline{E}(X \mid e)` is the maximum. A greedy distribution of the probability mass solves this linear
program (a continuous knapsack). For :math:`\underline{E}`, the values are sorted in increasing order, and the mass
1 is given in three steps, each one in this order and as long as some mass remains:

1. each value :math:`v_i` receives its lower bound :math:`l_i`;
2. each value receives as much as possible, up to its upper bound :math:`u_i`: the smallest values are served first;
3. the mass still remaining goes to the smallest value.

:math:`\overline{E}` is obtained in the same way with the values in decreasing order. The bounds being approximate,
it may happen that no distribution lies within them. If :math:`\sum_i l_i > 1`, the first step runs out of mass: the
last values in the order receive less than their lower bound. If :math:`\sum_i u_i < 1`, the third step gives the
missing mass to the first value. In both cases the result is pessimistic for :math:`\underline{E}` and optimistic for
:math:`\overline{E}`, so that :math:`\underline{E} \leq \overline{E}` always holds. The dependence between the
probabilities of the states is lost in the intervals: this expectation may be wider than the one computed on the
distributions themselves, as in `pyagrum.CNMonteCarloSampling`.

**Initialization and schedule.** The messages :math:`\pi` are first propagated in a topological order, and the messages
:math:`\lambda` are uniform, so that without evidence the first values are the forward bounds. By default
(``nodeToNeighbours``), only the nodes that received a new message send messages at the next iteration; the other orders
send messages along all the arcs, in a fixed (``ordered``) or a new random (``randomOrder``) order at each iteration.

**The stopping criterion.** After each iteration, :math:`\varepsilon = s / (1 + s)`, where :math:`s` is the sum of the
changes of the bounds of all the messages. The propagation stops when no node has a new message to send
(``nodeToNeighbours``), or with the criteria of the approximation scheme: :math:`\varepsilon` at most ``epsilon``
(:math:`10^{-8}` by default), relative change of :math:`\varepsilon` between two iterations below ``minEpsilonRate``
(:math:`10^{-10}`), ``maxIter`` (100) iterations; these defaults are the keys of the section ``CNLoopy`` of
`pyagrum.config`, and there is no time limit by default. Without undirected cycle, the messages are then sent once from
the leaves to a root and back, so that the guarantee does not depend on ``epsilon``; it is lost only when ``maxIter`` or
``maxTime`` stops the propagation. With cycles, the convergence is not proved.
