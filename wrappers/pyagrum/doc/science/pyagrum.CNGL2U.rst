CNGL2U implements the generalized loopy 2U :cite:`antonucci2010generalized`: a credal network with any number of states
per variable is transformed into an equivalent binary network, on which L2U :cite:`ide2008approximate` is applied (here
`pyagrum.CNLoopyPropagation`, whose messages are those of L2U on a binary network).

**The control nodes.** A variable :math:`X` whose credal sets are not all precise receives a control node :math:`X_c`,
with one state per vertex of these credal sets. The parents of :math:`X` become those of :math:`X_c`, and :math:`X_c` is
the only parent of :math:`X`. Given its parents :math:`u`, :math:`X_c` may have any distribution over the vertices of
:math:`K(X \mid u)`; given :math:`X_c`, the distribution of :math:`X` is this vertex. The distributions over the initial
variables are the same as before.

**The binarization.** A variable with :math:`d > 2` states is replaced by :math:`\lceil \log_2 d \rceil` bits. The parents
of a bit are all the bits of the parents of the variable, and its own lower bits. Each credal set is the interval between
the lowest and the highest probability of the bit. In general, this interval represents more distributions than the
initial credal set. Here the credal sets are either precise or free over a set of vertices, and nothing is added: the
binary network is equivalent to the initial one :cite:`antonucci2010generalized`.

**Reading a posterior.** The bounds of a binary variable are read on its bit. For a variable with more states, the bits do
not give the bounds of a state directly. The variable is encoded again by one binary variable per state,
:math:`\tilde{Y}_1, \ldots, \tilde{Y}_d`, with

.. math::

   P(\tilde{Y}_i = 1 \mid \tilde{y}_1 = \ldots = \tilde{y}_{i-1} = 0) = \frac{P(y_i)}{1 - \sum_{j < i} P(y_j)},

and 0 when a previous one is 1. One propagation is done for each state, placed first in this order.

**The approximation.** The bits of a variable form a clique and share their parents: the binary network has cycles, even if
the initial network is a polytree. The bounds are then approximate, neither inner nor outer. They come from separate
propagations: the lower bounds of the states of a variable may sum to more than 1, or the upper ones to less. The
expectations are those of the closest distributions, as in `pyagrum.CNLoopyPropagation`.

**Cost.** The control node of :math:`X` has one state per vertex and per configuration of the parents. The number of
configurations of the parents of a bit is exponential in the number of bits. A variable with :math:`d` states needs
:math:`d` propagations, on a network where its children have :math:`d` more binary parents. On a polytree,
`pyagrum.CNLoopyPropagation` is faster and its bounds are guaranteed.
