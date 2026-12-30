############################################################################
#   This file is part of the aGrUM/pyAgrum library.                        #
#                                                                          #
#   Copyright (c) 2005-2026 by                                             #
#       - Pierre-Henri WUILLEMIN(_at_LIP6)                                 #
#       - Christophe GONZALES(_at_AMU)                                     #
#                                                                          #
#   The aGrUM/pyAgrum library is free software; you can redistribute it    #
#   and/or modify it under the terms of either :                           #
#                                                                          #
#    - the GNU Lesser General Public License as published by               #
#      the Free Software Foundation, either version 3 of the License,      #
#      or (at your option) any later version,                              #
#    - the MIT license (MIT),                                              #
#    - or both in dual license, as here.                                   #
#                                                                          #
#   (see https://agrum.gitlab.io/articles/dual-licenses-lgplv3mit.html)    #
#                                                                          #
#   This aGrUM/pyAgrum library is distributed in the hope that it will be  #
#   useful, but WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,          #
#   INCLUDING BUT NOT LIMITED TO THE WARRANTIES MERCHANTABILITY or FITNESS #
#   FOR A PARTICULAR PURPOSE  AND NONINFRINGEMENT. IN NO EVENT SHALL THE   #
#   AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER #
#   LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE,        #
#   ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR  #
#   OTHER DEALINGS IN THE SOFTWARE.                                        #
#                                                                          #
#   See LICENCES for more details.                                         #
#                                                                          #
#   SPDX-FileCopyrightText: Copyright 2005-2026                            #
#       - Pierre-Henri WUILLEMIN(_at_LIP6)                                 #
#       - Christophe GONZALES(_at_AMU)                                     #
#   SPDX-License-Identifier: LGPL-3.0-or-later OR MIT                      #
#                                                                          #
#   Contact  : info_at_agrum_dot_org                                       #
#   homepage : http://agrum.gitlab.io                                      #
#   gitlab   : https://gitlab.com/agrumery/agrum                           #
#                                                                          #
############################################################################

import importlib
import platform
import sys
from importlib.util import find_spec
from sys import platform as os_platform

from .gumTestOutput import ModuleAwareResult, PrefixStream, Timer, error, notif, notif_module_stats, stdoutToFile, warn

if __name__ == "__main__":
  print(
    "[pyAgrum] Please use 'act test pyAgrum release {installed|local} -m <selector>[+<selector>…]' (selector: all, all-mod1-mod2…, nb or <module>) -t {all|test_suite_name|Examples:<glob>}'",
    end="\n",
  )
  sys.exit(0)


def runTests(test_module: str, test_suite: str, log) -> int:
  # the paths of the tests and of the local pyAgrum are set by gumTest.go()
  if test_suite != "":
    notif(f"Test Suite : {test_suite}")
  else:
    notif(f"Modules : {test_module if test_module != '' else 'all'}")

  import pyagrum as gum

  # to replay a run: this value as core.randomSeed in the file pyagrum.ini of the current directory
  notif(f"random seed: {gum.randomGeneratorSeed()}")

  # the optional dependencies of the suites: (package name, module to look for)
  _found = {
    package: find_spec(module) is not None
    for package, module in (
      ("pandas", "pandas"),
      ("scikit-learn", "sklearn"),
      ("qiskit", "qiskit"),
      ("qiskit-aer", "qiskit_aer"),
    )
  }

  import unittest

  def _missing(dependencies: tuple[str, ...]) -> list[str]:
    """The missing packages among the dependencies of a suite."""
    return [package for package in dependencies if not _found[package]]

  def _try_import(name: str, dependencies: tuple[str, ...], msg: str = "") -> object:
    """Import `tests.<name>` if its dependencies are installed, else log a warning and return None."""
    if _missing(dependencies):
      if msg:
        log.warning(msg)
      return None
    return importlib.import_module(f".{name}", package="tests")

  _pd = ("pandas",)
  _pd_sk = ("pandas", "scikit-learn")
  _qk = ("qiskit", "qiskit-aer")

  tl = []
  module_map: dict[str, str] = {}

  def _reg(suite_mod, mod_name: str) -> None:
    """Append suite to tl and register all test case classes in module_map."""
    if suite_mod is None:
      return
    tl.append(suite_mod.ts)
    for test in suite_mod.ts:
      module_map[type(test).__name__] = mod_name

  # (suite_name, dependencies [, warning_msg])
  SUITE_ENTRIES: dict[str, list] = {
    "main": [
      ("AggregatorsForBNTestSuite", ()),
      ("AllIncrementalInferenceTestSuite", ()),
      ("BayesNetTestSuite", ()),
      ("BayesNetFragmentTestSuite", ()),
      ("BNDatabaseGeneratorTestSuite", ()),
      ("BNDistanceTestSuite", ()),
      ("BNLearnerTestSuite", _pd, "[pyAgrum] BNLearnerTestSuite needs pandas"),
      ("BNListenerTestSuite", ()),
      ("ChainingTestSuite", ()),
      ("ConfigTestSuite", ()),
      ("CredalNetTestSuite", ()),
      ("DiscreteTypeProcessorTestSuite", _pd, "[pyAgrum] pyagrum.lib.discreteTypeProcessor needs pandas"),
      ("DocstringReferencesTestSuite", ()),
      ("DotOptionsTestSuite", ()),
      ("EssentialGraphTestSuite", ()),
      ("EvidenceTestSuite", ()),
      ("ExamplesTestSuite", ()),
      ("ExceptionNamesTestSuite", ()),
      ("ExceptionTracebackTestSuite", ()),
      ("GraphAlgorithmsTestSuite", ()),
      ("GraphTestSuite", ()),
      ("GumFormatTestSuite", ()),
      ("GumVariableFormatTestSuite", ()),
      ("ICIModelsForBNTestSuite", ()),
      ("ImageTestSuite", ()),
      ("ImportTestSuite", ()),
      ("InferenceSummaryTestSuite", ()),
      ("InfluenceDiagramTestSuite", ()),
      ("InformationTheoryTestSuite", ()),
      ("InstantiationTestSuite", ()),
      ("JTInferenceTestSuite", ()),
      ("JunctionTreeTestSuite", ()),
      ("KTBNTestSuite", ()),
      ("KTBNVariableTestSuite", ()),
      ("KTBNCPTUnrollTestSuite", ()),
      ("KTBNPersistenceTestSuite", ()),
      ("KTBNInferenceTestSuite", ()),
      ("KTBNGeneratorTestSuite", ()),
      ("KTBNDatabaseGeneratorTestSuite", ()),
      ("KTBNLearnerTestSuite", ()),
      ("KTBNAdaptiveLearnerTestSuite", ()),
      ("LazyPropagationTestSuite", ()),
      ("LoopyBeliefPropagationTestSuite", ()),
      ("MarkovBlanketTestSuite", ()),
      ("MarkovRandomFieldTestSuite", ()),
      ("PicklerTestSuite", ()),
      ("PRMexplorerTestSuite", ()),
      ("ProgressBarTestSuite", ()),
      ("PyAgrumTestCaseTestSuite", ()),
      ("RandomGeneratorTestSuite", ()),
      ("SamplingTestSuite", ()),
      ("ScienceTestSuite", ()),
      ("StructuralMetricsTestSuite", ()),
      ("TensorTestSuite", ()),
      ("TypeAliasesTestSuite", ()),
      ("VariablesTestSuite", ()),
      ("WorkaroundTestSuite", ()),
    ],
    "causaleffect": [
      ("CausalEffectEstimationTestSuite", _pd, "[pyAgrum] CausalEffectEstimationTestSuite needs pandas"),
    ],
    "causal": [
      ("CausalDSepTestSuite", _pd, "[pyAgrum] Causal*TestSuite needs pandas"),
      ("CausalImpactTestSuite", _pd),
      ("CausalModelTestSuite", _pd),
      ("CausalNonRegressionTestSuite", _pd),
    ],
    "skbn": [
      ("BNClassifierTestSuite", _pd_sk, "[pyAgrum] pyagrum.lib.classifier needs pandas and scikit-learn"),
      ("BNClassifierFitTestSuite", _pd_sk, "[pyAgrum] pyagrum.lib.classifier needs pandas and scikit-learn"),
      ("BNClassifierPredictTestSuite", _pd_sk, "[pyAgrum] pyagrum.lib.classifier needs pandas and scikit-learn"),
      ("BNClassifierErrorTestSuite", _pd_sk, "[pyAgrum] pyagrum.lib.classifier needs pandas and scikit-learn"),
      ("BNClassifierPickleTestSuite", _pd_sk, "[pyAgrum] pyagrum.lib.classifier needs pandas and scikit-learn"),
      (
        "BNClassifierFromTrainedModelTestSuite",
        _pd_sk,
        "[pyAgrum] pyagrum.lib.classifier needs pandas and scikit-learn",
      ),
      ("BNClassifierSklearnAPITestSuite", _pd_sk, "[pyAgrum] pyagrum.lib.classifier needs pandas and scikit-learn"),
      ("BNClassifierQualityTestSuite", _pd_sk, "[pyAgrum] pyagrum.lib.classifier needs pandas and scikit-learn"),
      ("BNClassifierModelTestSuite", _pd_sk, "[pyAgrum] pyagrum.lib.classifier needs pandas and scikit-learn"),
      ("SkbnTestSuite", _pd_sk),
    ],
    "qbn": [
      ("QBNTestSuite", _qk, "[pyAgrum] pyagrum.qbn needs qiskit and qiskit-aer"),
    ],
    "ctbn": [
      ("CtbnCimTestSuite", ()),
      ("CtbnModelTestSuite", ()),
      ("CtbnTrajectoryTestSuite", ()),
      ("CtbnIndependenceTestSuite", ()),
      ("CtbnLearnerTestSuite", ()),
      ("CtbnInferenceTestSuite", ()),
    ],
    "clg": [
      ("CLGLearningTestSuite", _pd, "[pyAgrum] CLG*TestSuite needs pandas"),
      ("CLGModelTestSuite", _pd),
      ("CLGSamplingTestSuite", _pd),
      ("CLGRandomTestSuite", _pd),
      ("CLGCanonicalFormTestSuite", _pd),
      ("CLGInferenceTestSuite", _pd),
      ("CLGSEMTestSuite", _pd),
    ],
    "bnmixture": [
      ("MixtureModelTestSuite", ()),
      ("MixtureInferenceTestSuite", ()),
      ("MixtureLearningTestSuite", _pd),
    ],
    "explain": [
      ("ExplainCausalTestSuite", _pd, "[pyAgrum] ExplainCausalTestSuite needs pandas"),
      ("ShapCausalTestSuite", _pd, "[pyAgrum] Shapley(s) needs pandas"),
      ("ShapConditionalTestSuite", _pd),
      ("ShapCustomCacheTestSuite", _pd),
      ("ShapMarginalTestSuite", _pd),
      ("ShallCausalTestSuite", _pd),
      ("ShallConditionalTestSuite", _pd),
      ("ShallMarginalTestSuite", _pd),
    ],
  }
  MODULE_SUITES: dict[str, list] = {
    mod: [_try_import(e[0], e[1], e[2] if len(e) > 2 else "") for e in entries]
    for mod, entries in SUITE_ENTRIES.items()
  }

  # reverse maps: suite module name → category name, suite module name → suite module
  _suite_to_module: dict[str, str] = {}
  _suite_by_name: dict[str, object] = {}
  for _mod_name, _suites in MODULE_SUITES.items():
    for _suite in _suites:
      if _suite is not None:
        _key = _suite.__name__.split(".")[-1]
        _suite_to_module[_key] = _mod_name
        _suite_by_name[_key] = _suite

  if test_suite != "":
    # "Suite:pattern": the suite module selects its own tests with select(pattern) (e.g. "Examples:pyagrum.clg.*")
    test_suite, with_pattern, pattern = test_suite.partition(":")
    _key = test_suite + "TestSuite"
    dependencies = {e[0]: e[1] for entries in SUITE_ENTRIES.values() for e in entries}
    if _key not in dependencies:
      error(f"Unknown test suite '{test_suite}' ({_key} is not listed in testsOnPython.py)")
      return 1
    if missing := _missing(dependencies[_key]):
      error(f"Test suite '{test_suite}' not run: missing {', '.join(missing)}")
      return 1
    suite_mod = _suite_by_name[_key]
    if with_pattern:
      if not hasattr(suite_mod, "select"):
        error(f"Test suite '{test_suite}' takes no pattern ('{test_suite}:{pattern}')")
        return 1
      suite_mod.select(pattern)
    mod_name = _suite_to_module.get(_key, "main")
    _reg(suite_mod, mod_name)
  else:
    # test_module: "+"-separated selectors, a module runs if one of them selects it:
    # "" or "all" (every module), "all-mod1-mod2" (every module except the listed ones), or a module
    selectors = test_module.split("+")

    def selects(selector: str, module: str) -> bool:
      if selector in {"", "all"}:
        return True
      if selector.startswith("all-"):
        return module not in selector.split("-")[1:]
      return selector == module

    def wants(module: str) -> bool:
      return any(selects(selector, module) for selector in selectors)

    for mod_name, suites in MODULE_SUITES.items():
      if wants(mod_name):
        log.info(f"testing '{mod_name}'")
        for suite in suites:
          _reg(suite, mod_name)

  tests = unittest.TestSuite(tl)

  notif()
  notif("========================")
  notif("PyAgrum Test Unit Module")
  notif("========================")
  notif()
  notif("using python unittest")
  notif()
  notif(f"pyAgrum on Python {platform.python_version()} - {os_platform}")
  notif(f"pyAgrum path : {gum.__file__}")
  notif()

  stream = PrefixStream(module_map)
  try:
    runner = unittest.TextTestRunner(stream=stream, verbosity=2)

    result = ModuleAwareResult(runner.stream, runner.descriptions, runner.verbosity, module_map)

    # what the tests and aGrUM write on the standard output only goes to the log file
    with Timer() as t, stdoutToFile(log.handlers[0].stream):
      tests(result)

    result.printErrors()
  finally:
    stream.close()  # its own copy of the standard output, not closed by the garbage collector without a warning
  notif(result.separator2)

  failed, errored = map(len, (result.failures, result.errors))
  errs = failed + errored

  runner = None

  import gc

  gc.collect()
  gum.statsObj()  # reporting on objects in debug mode

  notif("## Profiling : %5.0f ms ##" % (1000.0 * t.elapsed))
  notif_module_stats(result.module_stats)
  if result.testsRun == 0:
    error(f"No test matched (module='{test_module or 'all'}', suite='{test_suite or 'all'}')")
    return 1
  (error if errs > 0 else notif)(f"Failed {errs} of {result.testsRun} tests")
  if result.skipped:
    warn(f"Skipped {len(result.skipped)} tests or subtests (see the ⏭ lines)")
  notif(f"Success rate: {int((result.testsRun - errs) * 100 / result.testsRun)}%")
  notif()
  notif(f"pyAgrum on Python {platform.python_version()} - {os_platform}")
  notif(f"pyAgrum path : {gum.__file__}")
  notif()

  return errs
