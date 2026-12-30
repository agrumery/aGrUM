.. _jgum-bgum-format:

JGUM / BGUM Format Reference
==============================

The **jgum** (JSON) and **bgum** (binary) formats are the native serialization formats for pyAgrum graphical models. They are the recommended formats for saving and loading models when interoperability with other tools is not required.

- **jgum** is a human-readable JSON text format, easy to inspect and debug.
- **bgum** is the binary equivalent encoded as `MessagePack <https://msgpack.org/>`_, which is more compact and faster to read/write. Both formats carry exactly the same information.

All four model types — :class:`~pyagrum.BayesNet`, :class:`~pyagrum.InfluenceDiagram`, :class:`~pyagrum.MarkovRandomField` and :class:`~pyagrum.CredalNet` — are supported. The format is identified by a ``"type"`` field in the JSON root (``"BN"``, ``"ID"``, ``"MRF"`` or ``"CN"``), so attempting to load a file with a mismatched type raises an error.

The ``"GumJsonVersion"`` field gives the version of the format: ``"1.1"`` when every variable is written in fast syntax, ``"2.0"`` when at least one variable is written as a JSON object (see `Variables`_). The files of versions 1.x and 2.x (or without this field) are read, a JSON object in a file of version 1.x is refused; a file of another major version is refused. pyAgrum 3.4 or older reads only the files of version 1.x.

.. note::
   The ``"properties"`` section carries metadata automatically managed by pyAgrum:
   ``software`` (library version), ``creation`` (ISO timestamp of first write),
   and ``lastModification`` (ISO timestamp of last write).
   User-defined properties set via ``setProperty()`` are also persisted.

.. seealso::
   :ref:`json-format` in the BN I/O guide for a usage-oriented overview.


Variables
---------

A variable is written in :ref:`fast syntax <quick-specification-of-randomly-parameterized-graphical-models>`
(``"A{Yes|Maybe|No}"``, ``"B[1,5,10,100]"``) when the fast syntax reads this string back exactly: same class, same
name, same domain in the same order, and an empty description. Otherwise, it is written as a JSON object which names
its class:

.. code-block:: json

   {"name": "L", "type": "labelized", "description": "", "labels": ["10", "9"]}
   {"name": "R", "type": "range", "description": "", "min": 3, "max": 7}
   {"name": "I", "type": "integer", "description": "", "values": [1, 5, 9]}
   {"name": "N", "type": "numerical", "description": "", "values": [0.5, 1.25, 3.0]}
   {"name": "D", "type": "discretized", "description": "", "ticks": [1.5, 2.5, 5], "empirical": true}

For instance, ``"L{10|9}"`` would be read back as a :class:`~pyagrum.RangeVariable` from 9 to 10, and
a variable with a description cannot be written in fast syntax.

``name``, ``type``
  The name of the variable, and its class: ``labelized`` (:class:`~pyagrum.LabelizedVariable`), ``range``
  (:class:`~pyagrum.RangeVariable`), ``integer`` (:class:`~pyagrum.IntegerVariable`), ``numerical``
  (:class:`~pyagrum.NumericalDiscreteVariable`) or ``discretized`` (:class:`~pyagrum.DiscretizedVariable`).

``labels`` / ``min``, ``max`` / ``values`` / ``ticks``
  The domain, according to the class: the labels in their order; the bounds (integers); the values (integers for
  ``integer``, numbers for ``numerical``) or the ticks, strictly increasing (they are not sorted when read).

``description``, ``empirical`` *(optional)*
  The description of the variable (empty if absent) and, for ``discretized``, whether the variable is empirical
  (``false`` if absent).

A document with at least one variable written as an object is of version ``"2.0"``. The examples below, whose
variables are all written in fast syntax, are of version ``"1.1"``.


Bayesian Network (``"BN"``)
----------------------------

Structure
~~~~~~~~~

.. code-block:: json

   {
     "type": "BN",
     "GumJsonVersion": "1.1",
     "nodes": [
       "A{Yes|Maybe|No}",
       "B[1,5,10,100]",
       "C[2]"
     ],
     "parents": {
       "A": [],
       "B": ["A"],
       "C": ["A", "B"]
     },
     "cpt": {
       "A": [0.3, 0.5, 0.2],
       "B": [0.8, 0.1, 0.05, 0.05, 0.6, 0.2, 0.1, 0.1, 0.4, 0.3, 0.2, 0.1],
       "C": [0.9, 0.1, 0.3, 0.7, 0.6, 0.4, 0.2, 0.8, 0.7, 0.3, 0.1, 0.9, 0.5, 0.5, 0.4, 0.6, 0.8, 0.2, 0.3, 0.7, 0.6, 0.4, 0.5, 0.5]
     },
     "properties": {
       "software": "aGrUM 1.2.3",
       "creation": "2026-04-20T10:00:00",
       "lastModification": "2026-04-20T10:00:00"
     }
   }

Fields
~~~~~~

``nodes``
  Array of the variables (see `Variables`_).
  Always present, even for an empty network.

``parents``
  Object mapping each variable name to an ordered list of its parent names.
  The order matches the CPT axis order (axis 0 is the variable itself, axes 1... are its parents).
  Always present, even for variables with no parents (empty array).

``cpt``
  Object mapping each variable name to a flat array of conditional probability values.
  Values are listed in the order produced by iterating over the joint instantiation
  of the variable and its parents (same order as :meth:`~pyagrum.Tensor.fillWith`).
  Always present, even for an empty network (empty object).
  For aggregators (forall, exists, count, min, max, sum, median, and, or,
  amplitude) and ICI models (Noisy-Or, Noisy-And, Logit), the entry is a
  compact **object** instead of a flat array — see `Aggregators and ICI
  models`_ below.


``properties`` *(optional)*
  Key/value pairs of string metadata. Absent if no properties have been set.

Python usage
~~~~~~~~~~~~

.. code-block:: python

   import pyagrum as gum

   bn = gum.fastBN("A{Yes|Maybe|No}->B[1,5,10,100]->C<-A")

   # save / load via file
   gum.saveBN(bn, "model.jgum")          # JSON text
   gum.saveBN(bn, "model.bgum")          # MessagePack binary
   bn2 = gum.loadBN("model.jgum")

   # save / load as a string (useful for in-memory serialization)
   s = bn.saveGUMstring()
   bn3 = gum.BayesNet()
   bn3.loadGUMstring(s)

   # pickle uses jgum internally
   import pickle
   data = pickle.dumps(bn)
   bn4 = pickle.loads(data)


Aggregators and ICI models
~~~~~~~~~~~~~~~~~~~~~~~~~~~

Nodes built with :meth:`~pyagrum.BayesNet.addAND`, :meth:`~pyagrum.BayesNet.addOR`,
:meth:`~pyagrum.BayesNet.addAMPLITUDE`, :meth:`~pyagrum.BayesNet.addCOUNT`,
:meth:`~pyagrum.BayesNet.addEXISTS`, :meth:`~pyagrum.BayesNet.addFORALL`,
:meth:`~pyagrum.BayesNet.addMAX`, :meth:`~pyagrum.BayesNet.addMEDIAN`,
:meth:`~pyagrum.BayesNet.addMIN`, :meth:`~pyagrum.BayesNet.addSUM`,
:meth:`~pyagrum.BayesNet.addNoisyOR`, :meth:`~pyagrum.BayesNet.addNoisyAND`, or
:meth:`~pyagrum.BayesNet.addLogit` have no stored probability table — their CPT is
entirely determined by a type and a few parameters. Serializing them as a dense
array would be wasteful (and lose the symbolic type on reload), so their ``cpt``
entry is a small JSON object instead:

.. code-block:: json

   {
     "cpt": {
       "D": {"kind": "aggregator", "name": "forall", "value": 1},
       "S": {"kind": "aggregator", "name": "sum"},
       "E": {
         "kind": "ici",
         "name": "MultiDimNoisyORCompound",
         "externalWeight": 0.1,
         "causalWeights": {"B": 0.3, "C": 0.7}
       }
     }
   }

``kind: "aggregator"``
  ``name`` is one of ``and``, ``or``, ``amplitude``, ``count``, ``exists``, ``forall``,
  ``max``, ``median``, ``min``, ``sum``. ``value`` is present only for ``count``,
  ``exists`` and ``forall`` (the parent value being tested/counted).

``kind: "ici"``
  ``name`` is the ICI implementation name — ``MultiDimNoisyORCompound``,
  ``MultiDimNoisyORNet``, ``MultiDimNoisyAND``, or ``MultiDimLogit``.
  ``externalWeight`` is the leak probability. ``causalWeights`` maps each parent's
  name to its causal weight (set via :meth:`~pyagrum.BayesNet.addWeightedArc`);
  it is independent of parent order.

Loading a file predating this feature — where every ``cpt`` entry is a flat
array — still works unchanged: the array/object distinction is enough to tell
the two encodings apart, with no version negotiation required.

.. code-block:: python

   import pyagrum as gum

   bn = gum.BayesNet()
   b1 = bn.add(gum.RangeVariable("B1", "", 2))
   b2 = bn.add(gum.RangeVariable("B2", "", 2))
   e = bn.addNoisyOR(gum.RangeVariable("E", "", 2), 0.1)
   bn.addWeightedArc(b1, e, 0.3)
   bn.addWeightedArc(b2, e, 0.7)

   gum.saveBN(bn, "model.jgum")
   bn2 = gum.loadBN("model.jgum")
   assert bn == bn2


Influence Diagram (``"ID"``)
-----------------------------

ID Structure
~~~~~~~~~~~~

.. code-block:: json

   {
     "type": "ID",
     "GumJsonVersion": "1.1",
     "chance":   ["A[2]", "C[2]"],
     "utility":  ["U[1]"],
     "decision": ["D[2]"],
     "parents": {
       "A": [],
       "C": ["A", "D"],
       "U": ["C"],
       "D": ["A"]
     },
     "cpt": {
       "A": [0.4, 0.6],
       "C": [0.9, 0.1, 0.3, 0.7, 0.8, 0.2, 0.5, 0.5]
     },
     "reward": {
       "U": [10.0, -5.0, 3.0, 8.0]
     },
     "properties": {}
   }

ID Fields
~~~~~~~~~

``chance`` / ``utility`` / ``decision``
  Three arrays of variables (see `Variables`_), one per node type. A utility variable, with one state, is written
  ``"U[1]"`` (or ``"U"``).
  All three sections are always present, even if empty.

``parents``
  Same structure as for BN.  For chance nodes the order matches the CPT axis order;
  for decision nodes it lists informational predecessors from the DAG.

``cpt``
  Conditional probability tables for **chance** nodes only (same encoding as BN).

``reward``
  Utility tables for **utility** nodes: flat arrays of numeric values iterated
  over the joint instantiation of the utility variable and its parents.

``properties`` *(optional)*
  Key/value pairs of string metadata.

ID Python usage
~~~~~~~~~~~~~~~

.. code-block:: python

   import pyagrum as gum

   id_ = gum.fastID("A->C->*D->$U;A->$U")

   gum.saveID(id_, "model.jgum")
   id2 = gum.loadID("model.jgum")

   s = id_.saveGUMstring()
   id3 = gum.InfluenceDiagram()
   id3.loadGUMstring(s)


Markov Random Field (``"MRF"``)
--------------------------------

MRF Structure
~~~~~~~~~~~~~

.. code-block:: json

   {
     "type": "MRF",
     "GumJsonVersion": "1.1",
     "nodes": ["A[2]", "B[2]", "C[2]"],
     "factors": [
       {"vars": ["A", "B"], "values": [0.5, 0.2, 0.3, 0.8]},
       {"vars": ["B", "C"], "values": [0.9, 0.1, 0.4, 0.6]}
     ],
     "properties": {}
   }

MRF Fields
~~~~~~~~~~

``nodes``
  Array of the variables (see `Variables`_).
  Always present, even for an empty MRF.

``factors``
  Array of factor objects, each with:

  - ``vars``: ordered list of variable names involved in the factor.
  - ``values``: flat array of factor values iterated over the joint instantiation
    of those variables (same order as :meth:`~pyagrum.Tensor.fillWith`).

  Always present, even when there are no factors (empty array).
  Unary factors (a single variable in ``vars``) are valid and encode node potentials.

``properties`` *(optional)*
  Key/value pairs of string metadata.

MRF Python usage
~~~~~~~~~~~~~~~~

.. code-block:: python

   import pyagrum as gum

   mrf = gum.fastMRF("A--B--C;D--A")

   gum.saveMRF(mrf, "model.jgum")
   mrf2 = gum.loadMRF("model.jgum")

   s = mrf.saveGUMstring()
   mrf3 = gum.MarkovRandomField()
   mrf3.loadGUMstring(s)


Credal Network (``"CN"``)
--------------------------

CN Structure
~~~~~~~~~~~~

.. code-block:: json

   {
     "type": "CN",
     "GumJsonVersion": "1.1",
     "nodes": ["A[3]", "C[3]"],
     "parents": {"A": [], "C": ["A"]},
     "credalSets": {
       "A": [{"min": [0.2, 0.3, 0.1], "max": [0.4, 0.5, 0.3]}],
       "C": [
         {"vertices": [[0.2, 0.3, 0.5], [0.4, 0.4, 0.2]]},
         {"min": [0.1, 0.2, 0.3], "max": [0.5, 0.6, 0.7]},
         {"A": [[2, -1, 0]], "b": [0], "Aeq": [], "beq": []}
       ]
     },
     "properties": {}
   }

CN Fields
~~~~~~~~~

``nodes``, ``parents``, ``properties``
  As for a Bayesian network (see `Fields`_): the graph of the credal network.

``credalSets``
  For each variable, the array of its credal sets, one per row of its CPT (in the order of the rows of the CPT, as
  for ``cpt`` in a Bayesian network). Each credal set is either:

  - ``{"vertices": [...]}``: its vertices, each one a distribution over the values of the variable;
  - ``{"min": [...], "max": [...]}``: the lower and upper probabilities of the values of the variable;
  - ``{"A": [...], "b": [...], "Aeq": [...], "beq": []}``: the linear constraints ``A x <= b`` and ``Aeq x = beq`` on
    the probabilities ``x`` of the values of the variable (one row per constraint, one column per value).

  A credal set is written as it was given (:meth:`~pyagrum.CredalNet.credalSetSpecification`): by its vertices
  (:meth:`~pyagrum.CredalNet.setVertices`), its intervals (the constructors, :meth:`~pyagrum.CredalNet.setInterval`...)
  or its linear constraints (:meth:`~pyagrum.CredalNet.setLinearConstraints`).

``cpt`` *(optional)*
  The CPTs of the original Bayesian network (:meth:`~pyagrum.CredalNet.srcBN`), as for a Bayesian network, for the
  variables whose CPT is not the one of the lower probabilities (:meth:`~pyagrum.CredalNet.minBN`): after
  :meth:`~pyagrum.CredalNet.contaminate` or :func:`~pyagrum.credalNetFromBN` for instance. The inferences do not use
  them.

``perturbations`` *(optional)*
  ``{"min": 0.1, "max": 0.3, "mean": 0.2}``: the perturbations (:meth:`~pyagrum.CredalNet.perturbationMin`,
  :meth:`~pyagrum.CredalNet.perturbationMax` and :meth:`~pyagrum.CredalNet.perturbationMean`) of a credal network
  obtained by :meth:`~pyagrum.CredalNet.contaminate` or :meth:`~pyagrum.CredalNet.learnImpreciseDirichletModel`; 0
  without this section.

CN Python usage
~~~~~~~~~~~~~~~

.. code-block:: python

   import pyagrum as gum

   cn = gum.credalNetFromBN(gum.fastBN("A->B"), margin=0.1)

   gum.saveCN(cn, "model.jgum")
   cn2 = gum.loadCN("model.jgum")

   s = cn.saveGUMstring()
   cn3 = gum.CredalNet()
   cn3.loadGUMstring(s)


Binary format (BGUM)
--------------------

The bgum format encodes the same JSON object using
`MessagePack <https://msgpack.org/>`_ (via ``json::to_msgpack`` from the
`nlohmann/json <https://json.nlohmann.me/>`_ library).  The file layout is:

- 8 bytes: little-endian ``uint64_t`` giving the byte length *N* of the payload.
- *N* bytes: the raw MessagePack payload.

The bgum format is not human-readable but is more compact and faster to
parse for large models.  The ``"type"`` check and all semantic rules are
identical to jgum.

.. code-block:: python

   import pyagrum as gum

   bn = gum.fastBN("A->B->C")
   gum.saveBN(bn, "model.bgum")   # binary write
   bn2 = gum.loadBN("model.bgum") # binary read
   assert bn == bn2
