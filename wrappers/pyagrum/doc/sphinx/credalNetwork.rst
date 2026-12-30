Credal Network
==============

Credal networks are probabilistic graphical models based on imprecise probability. Credal networks can be regarded as an extension of Bayesian networks, where credal sets replace probability mass functions in the specification of the local models for the network variables given their parents. As a Bayesian network defines a joint probability mass function over its variables, a credal network defines a joint credal set (`from Wikipedia <https://en.wikipedia.org/wiki/Credal_network>`_).

**Tutorial**

* `Tutorial on Credal Networks <notebooks/24-Models_credalNetworks.ipynb>`_
* `Tutorial on Dynamic Credal Networks <notebooks/27-Models_dynamicCredalNetworks.ipynb>`_

**Reference**

CN Model
--------

.. pyagrum-class:: pyagrum.CredalNet

.. pyagrum-functions::

   pyagrum.credalNetFromBN

CN Inference
------------

.. pyagrum-class:: pyagrum.CNMonteCarloSampling

.. pyagrum-class:: pyagrum.CNLoopyPropagation
			:exclude-members: asIApproximationSchemeConfiguration

.. pyagrum-class:: pyagrum.CNGL2U
			:exclude-members: asIApproximationSchemeConfiguration
