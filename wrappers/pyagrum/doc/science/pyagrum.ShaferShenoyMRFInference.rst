ShaferShenoyMRFInference is the propagation of :cite:`shafer1990probability`, described in
`pyagrum.ShaferShenoyInference` and `pyagrum.LazyPropagation`, applied to the factors of a Markov random field: since
the messages only multiply and sum out factors, they need no conditional probability.

What differs from the Bayesian networks: the junction tree is a triangulation of the undirected graph of the Markov
random field itself (with the joint targets made cliques and the observed variables removed); there is no barren node
and no d-separation pruning, each factor goes to a clique containing its variables, and the factors of a clique are
multiplied into one table as in `pyagrum.ShaferShenoyInference`. The posteriors are normalized, so that the partition
function :math:`Z = \sum_x \prod_f \phi_f(x_f)` is not needed for them; ``evidenceProbability`` returns
:math:`Z_e / Z`, where :math:`Z_e` is the same sum restricted by the evidence, :math:`Z` being computed once by a
propagation without evidence.

Unlike CPTs, factors are not normalized: on a large or strongly weighted Markov random field, the products of
factors and messages leave the range of floating-point numbers (overflow to infinity, or underflow to 0 that would
pass for incompatible evidence). Two kinds of tables are therefore multiplied by a power of 2, which is exact in
floating point and leaves the normalized posteriors unchanged:

- every message, whose maximum is brought into :math:`[0.5, 1)`;
- the table of a clique, the product of its factors, only when the exponent of its maximum exceeds half the range of
  exponents (otherwise the next products could leave the range); if this product has already overflowed or
  underflowed, the factors of the clique are multiplied again, the result of each product being scaled.

Usual clique tables are thus exactly the products of their factors, and the cost of this scaling is negligible.

:math:`Z_e` itself is computed as a logarithm from the calibrated junction tree. Let :math:`B_c` be the mass (sum of
all the entries) of the table of clique :math:`c`, multiplied back by its own scale, times the messages that :math:`c`
receives, and :math:`M_s` the mass of the product of the two messages through separator :math:`s`. Then

.. math:: \ln Z_e = \sum_c \ln B_c - \sum_s \ln M_s + \sum_f \ln \phi_f(e_f) ,

the last sum running over the factors whose variables are all observed (a consequence of the clique tree invariant,
:cite:`koller2009probabilistic`, section 10.2.3, Proposition 10.3, p. 361). Indeed, without scaling, in a connected
component of the junction tree, every :math:`B_c` and every :math:`M_s` would be equal to the mass of this component,
and a tree has one clique more than separators. The scale of the message from :math:`c` to :math:`d` appears once in
:math:`B_d` and once in the :math:`M_s` of their separator, hence the scales of the messages cancel out. The masses
are themselves computed with the same scaling when needed. ``evidenceProbability`` returns
:math:`\exp(\ln Z_e - \ln Z)`, which is representable whenever the probability of the evidence is, even if
:math:`Z_e` and :math:`Z` are not.

Limitation of the implementation: every factor must be finite; a clique whose table is exactly 0 for every
configuration compatible with the evidence raises ``IncompatibleEvidence``.
