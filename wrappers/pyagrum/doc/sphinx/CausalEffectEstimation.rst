.. _causal-effect-estimation:

Causal Effect Estimation
^^^^^^^^^^^^^^^^^^^^^^^^

The Neyman-Rubin Potential Outcomes Framework is an approach for estimating
causal effects (also known as treatment effects) in causal inference. It defines
causality through the potential outcomes :math:`Y` of a binary intervention :math:`T`.
The causal effect, defined as the difference between these potential outcomes,
is the core focus of this framework. :cite:t:`rubin2005causal`

However, since only one of the potential outcomes is observed—either the unit receives
the intervention or it does not—the difference in *potential* outcomes is unobservable.
This is known as the "Fundamental Problem of Causal Inference".

Recent advancements have developed improved statistical estimators for causal effects,
each associated with specific causal assumptions. This module integrates these
advancements with foundational causal identification through Bayesian networks.
:cite:t:`pearl1995causal`
It provides a pipeline for detecting suitable adjustment sets and applying the
appropriate estimators to achieve accurate causal effect estimations.

Adjustments and estimators
--------------------------

An estimator is fitted after an adjustment has been chosen, either by ``identifyAdjustmentSet`` or by one of the
``use*Adjustment`` methods (these do not check the adjustment against the causal graph). Each ``fit*`` method checks
that its estimator suits the chosen adjustment:

.. list-table::
   :header-rows: 1
   :widths: 22 40 38

   * - Adjustment
     - Accepted estimators
     - Other estimators raise
   * - none chosen
     - none
     - ``MisspecifiedAdjustmentError``
   * - ``useUnknownAdjustment``
     - ``fitCausalBNEstimator``
     - ``MisspecifiedAdjustmentError``
   * - ``useRCTAdjustment``, no covariate
     - ``fitDM``, ``fitCausalBNEstimator``
     - ``RCTError``
   * - ``useRCTAdjustment``, covariates
     - ``fitDM`` (covariates ignored), ``fitSLearner``, ``fitTLearner``, ``fitXLearner``, ``fitPStratification``,
       ``fitIPW``, ``fitCausalBNEstimator``
     - ``RCTError``
   * - ``useBackdoorAdjustment``, empty set
     - ``fitDM``, ``fitCausalBNEstimator``
     - ``ValueError`` for the 5 backdoor learners, ``BackdoorError`` otherwise
   * - ``useBackdoorAdjustment``, non-empty set
     - ``fitSLearner``, ``fitTLearner``, ``fitXLearner``, ``fitPStratification``, ``fitIPW``, ``fitCausalBNEstimator``
     - ``BackdoorError``
   * - ``useFrontdoorAdjustment``
     - ``fitSimplePlugIn`` (covariates ignored), ``fitGeneralizedPlugIn`` (at least one covariate),
       ``fitCausalBNEstimator``
     - ``ValueError`` for ``fitGeneralizedPlugIn`` without covariate, ``FrontdoorError`` otherwise
   * - ``useIVAdjustment``
     - ``fitWald`` (no covariate), ``fitWaldIPW`` and ``fitNormalizedWaldIPW`` (at least one covariate), ``fitTSLS``,
       ``fitCausalBNEstimator``
     - ``ValueError`` for ``fitWaldIPW`` and ``fitNormalizedWaldIPW`` without covariate, ``IVError`` otherwise

Without covariate, the probability of the instrument does not depend on the individual: ``fitWaldIPW`` and
``fitNormalizedWaldIPW`` would then give the same estimate as ``fitWald``. Likewise, ``fitGeneralizedPlugIn`` would
estimate the same quantity as ``fitSimplePlugIn``. The error message names the estimator to use instead.
``fitCustomEstimator`` accepts any adjustment but the unknown one, without further check. All these exceptions derive
from ``ValueError``. The instrument of ``useIVAdjustment`` is the name of a single variable. Choosing an adjustment
forgets the previous one and the fitted estimator: an estimator is fitted again before ``estimateCausalEffect``.

.. pyagrum-class:: pyagrum.causalEffectEstimation.CausalEffectEstimation

.. bibliography::
    :filter: docname in docnames
