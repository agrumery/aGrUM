ShaferShenoyMRFInference is the propagation of :cite:`shafer1990probability`, described in
`pyagrum.ShaferShenoyInference` and `pyagrum.LazyPropagation`, applied to the factors of a Markov random field: since
the messages only multiply and sum out factors, they need no conditional probability.

What differs from the Bayesian networks: the junction tree is a triangulation of the undirected graph of the Markov
random field itself (with the joint targets made cliques and the observed variables removed); there is no barren node
and no d-separation pruning, each factor goes to a clique containing its variables, and the factors of a clique are
multiplied into one table as in `pyagrum.ShaferShenoyInference`. The posteriors are normalized, so that the partition
function :math:`Z = \sum_x \prod_f \phi_f(x_f)` is not needed for them; ``evidenceProbability`` returns
:math:`Z_e / Z`, where :math:`Z_e` is the same sum weighted by the likelihoods of the evidence (the non-null value
of a hard evidence counted once, as in `pyagrum.LazyPropagation`), :math:`Z` being computed once by a propagation
without evidence.

Unlike CPTs, factors are not normalized: on a large or strongly weighted Markov random field, the products of
factors and messages leave the range of floating-point numbers (overflow to infinity, or underflow to 0 that would
pass for incompatible evidence). Two kinds of tables are therefore multiplied by a power of 2, which is exact in
floating point and leaves the normalized posteriors unchanged:

- every message, whose maximum is brought into :math:`[0.5, 1)`, the exponent of this power of 2 being kept;
- the table of a clique, the product of its factors, only when the exponent of its maximum exceeds half the range of
  exponents (otherwise the next products could leave the range); if this product has already overflowed or
  underflowed, the factors of the clique are multiplied again, the result of each product being scaled.

Usual clique tables are thus exactly the products of their factors, and the cost of this scaling is negligible.

:math:`Z_e` itself is computed as a logarithm, from the messages sent toward a root :math:`r` of each connected
component of the junction tree, the scales being added back. Let :math:`B_r` be the mass (sum of all the entries) of
the table of :math:`r` times the messages that :math:`r` receives, :math:`s_c` the exponent of the power of 2 that
divided the table of clique :math:`c` (0 for a usual table), and :math:`e_{c \to p}` the exponent of the power of
2 that multiplied the message from :math:`c` toward the root, :math:`2^{-e_{c \to p}}`. Then

.. math:: \log_2 Z_e = \sum_{r} \Big( \log_2 B_r + \sum_{c} s_c + \sum_{c \to p} e_{c \to p} \Big)
   + \sum_f \log_2 \phi_f(e_f) ,

the inner sums running over the cliques and the messages of the component of :math:`r`, the last one over the
factors whose variables are all observed. Indeed, without scaling, :math:`B_r` would be the mass of the component, and
each scaling of a clique table or of a message divides it by a known factor. The scale of a clique table whose
factors were multiplied again with scaled products is not known: the term of this clique is then computed from its
factors themselves, as :math:`\log_2 B_c - \log_2 M_{c \to p}`, :math:`B_c` being the mass of the product of these
factors with the messages that :math:`c` receives from the cliques farther from the root, and :math:`M_{c \to p}` the
mass of its message. The masses are themselves computed with the same scaling when needed. ``evidenceProbability``
returns :math:`2^{\log_2 Z_e - \log_2 Z}`, which is representable whenever the probability of the evidence is, even if
:math:`Z_e` and :math:`Z` are not.

Limitation of the implementation: every factor must be finite. With an impossible evidence, ``evidenceProbability``
returns 0 and ``evidenceLog2Probability`` returns :math:`-\infty`, while the posteriors raise ``IncompatibleEvidence``;
both functions raise it when the partition function :math:`Z` itself is null. An impossible evidence costs two
propagations, the second one with every product scaled, and the products stay scaled until the evidence or the factors
change. The factors of equal size are multiplied in an order that depends on where they are stored in memory: two
identical inferences, even in the same program, may give posteriors that differ in the last bits (relative differences
of the order of :math:`10^{-16}`).
