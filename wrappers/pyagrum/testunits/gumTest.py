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

import argparse
import logging
import os
import platform
import sys
import warnings
from pathlib import Path
from sys import platform as os_platform

_thisdir = os.path.dirname(os.path.abspath(__file__))
if _thisdir not in sys.path:
  sys.path.insert(0, _thisdir)
from utils.gumTestOutput import WarningsSummary, error, notif  # noqa: E402 (after the sys.path setup)

# List of modules to test (empty string means all modules) - Keep this list up to date with the modules.
# This list is used to check the validity of the '-m <module>' argument and to display the list of available modules with '-m list' or '-m show'
# Note : the tool 'act' uses this variable to know which modules to test when the user asks for 'act -m <module>'.
PYAGRUM_TEST_MODULES = {"", "main", "skbn", "qbn", "causal", "causaleffect", "clg", "ctbn", "bnmixture", "explain"}
MODULES_USAGE = "<selector>[+<selector>…] with selector in all, all-mod1[-mod2…], nb (the notebooks) or a module"


def unknown_test_modules(spec: str) -> set[str]:
  """The names of '-m <spec>' that are not modules (also used by act).

  spec is a '+'-separated list of selectors: 'all' (or '': every module), 'all-mod1-mod2' (every module except the
  listed ones), 'nb' (the notebooks) or a module.
  """
  unknown = set()
  for selector in spec.split("+"):
    if selector in {"", "all", "nb"}:
      continue
    names = selector.split("-")[1:] if selector.startswith("all-") else [selector]
    unknown |= set(names) - (PYAGRUM_TEST_MODULES - {""})
  return unknown


def go():
  cwd = os.getcwd()
  FORMAT = "[%(name)s] %(asctime)s | %(levelname)s | %(filename)s:%(lineno)d | %(funcName)s | %(message)s"

  os.chdir(Path(__file__).resolve().parent)

  test_modules = PYAGRUM_TEST_MODULES

  parser = argparse.ArgumentParser(prog="gumTest.py", add_help=False)
  parser.add_argument("mode", nargs="?", default="release", choices=["debug", "release"], type=str.lower)
  parser.add_argument("test_build_path", nargs="?", default="local", choices=["installed", "local"], type=str.lower)
  parser.add_argument("-m", dest="module", default="")
  parser.add_argument("-t", dest="suite", default="all")
  parser.add_argument("--build-dir", dest="build_dir", default="build")  # the build directory of act
  args, _ = parser.parse_known_args(sys.argv[1:])

  mod = args.mode
  islocal = args.test_build_path != "installed"
  test_suite = "" if args.suite == "all" else args.suite

  m = args.module
  if m in {"list", "show"}:
    notif(f"Available modules: {sorted(test_modules - {'', 'main'})}")
    notif(f"(-m {MODULES_USAGE})")
    sys.exit(0)
  elif unknown_test_modules(m):
    error(f"[-m] unknown value '{m}'. Expected: list, show or {MODULES_USAGE} in {sorted(test_modules - {'', 'main'})}")
    sys.exit(1)
  selectors = m.split("+")
  testNotebooks = "nb" in selectors
  test_module = "+".join(selector for selector in selectors if selector != "nb")
  notebooksOnly = testNotebooks and test_module == ""

  # in the root of aGrUM for the default build directory, in the build directory otherwise
  logdir = "/../../.." if args.build_dir == "build" else "/../.."
  logfilename = cwd + logdir + "/pyAgrumTests.log"
  notif(f"log : {logfilename}")

  log = logging.getLogger("pyAgrum")
  log.setLevel(logging.DEBUG)  # better to have too much log than not enough
  fh = logging.FileHandler(logfilename, mode="w", encoding="utf-8", delay=False)
  fh.setFormatter(logging.Formatter(FORMAT))
  log.addHandler(fh)
  log.propagate = False

  # the python warnings go to the log file, only a summary of them is displayed at the end of the tests
  if not sys.warnoptions:
    warnings.simplefilter("default")  # as unittest.TextTestRunner.run, which is not used here (see runTests)
    # expected here, at the first import of this module whatever the test: no IPython in the tests
    warnings.filterwarnings(
      "ignore", message=r"\s*\*\* pyagrum\.lib\.notebook has to be imported", category=UserWarning
    )
    # the tests use the backend Agg (see MPLBACKEND below), whose figures cannot be shown
    warnings.filterwarnings("ignore", message="FigureCanvasAgg is non-interactive", category=UserWarning)
    # pydot (4.0.1, the last version) uses the old names of the functions of pyparsing
    warnings.filterwarnings("ignore", category=DeprecationWarning, module=r"pydot\.dot_parser")
  logging.captureWarnings(True)
  pywarnings = logging.getLogger("py.warnings")
  pywarnings.addHandler(fh)
  warningsSummary = WarningsSummary()
  pywarnings.addHandler(warningsSummary)
  pywarnings.propagate = False

  log.info("Mode detected : " + mod)
  log.info("Testing notebooks : " + str(testNotebooks))

  sys.path.insert(0, os.path.join(os.getcwd(), "tests"))
  sys.path.insert(0, os.getcwd())

  libagrum = None  # the tested pyAgrum: the installed one, or the one of a local build
  dll_dirs = []
  if islocal:
    build_dir = os.path.abspath(f"../../../{args.build_dir}/pyAgrum/{mod}")
    libagrum = os.path.join(build_dir, "wrappers")
    sys.path.insert(0, libagrum)  # to force using local pyAgrum for the tests (and not installed one)

    if os_platform == "win32":
      # Since Python 3.8, the Windows loader no longer searches PATH for a .pyd's
      # dependent DLLs -- only os.add_dll_directory() and the .pyd's own directory.
      # Under BUILD_SHARED_LIBS=ON, agrumBASE/agrumBN/agrum<MODULE>.dll (MinGW:
      # libagrumBASE/libagrumBN/... -- "lib" prefix is CMake's MinGW default) do
      # not land next to the wrap targets' .pyd in the build tree (MSVC: shared
      # Release/ dir; MinGW: per-module CMake binary dir). A submodule .pyd in a
      # subpackage (e.g. credal_net/_cncpp.pyd) also can't see the MinGW runtime
      # DLLs (libgomp-1/libstdc++-6/...) copied next to the top-level .pyd, one
      # directory up -- only its own directory is searched by default. Register
      # every directory under the build tree that holds any .dll.
      for dirpath, _, filenames in os.walk(build_dir):
        if any(f.lower().endswith(".dll") for f in filenames):
          os.add_dll_directory(dirpath)
          dll_dirs.append(dirpath)

  os.environ["MPLBACKEND"] = "Agg"  # no window opened by the tests (plt.show would wait until it is closed)

  import pyagrum as gum

  total_errs = 0

  log.info(f"on Python {platform.python_version()} - {os_platform}")
  log.info(f"path : {gum.__file__}")

  notif("*****************")
  notif("Python Test Suite")
  notif("*****************")

  from utils import testsOnPython

  if not notebooksOnly:
    total_errs += testsOnPython.runTests(test_module=test_module, test_suite=test_suite, log=log)

  if testNotebooks:
    log.info("Tests on notebooks")
    notif()
    notif("*******************")
    notif("Notebook Test Suite")
    notif("*******************")
    from utils.testsOnNotebooks import runNotebooks

    os.environ.pop("MPLBACKEND", None)  # inherited by the kernels, which choose their own backend (inline)
    try:
      # the kernels of the notebooks import the same pyAgrum as the tests
      total_errs += runNotebooks(
        name_filter=test_suite if test_suite else None, wrappers_path=libagrum, dll_dirs=dll_dirs
      )
    except Exception as e:
      log.warning(f"Error in NotebookTestSuite : {e}")
      total_errs += 1
      error("Error in NotebookTestSuite")

  os.chdir(cwd)
  notif("-" * 70)
  notif(" log file ")
  notif("-" * 70)
  # errors="replace": the standard output of the tests is redirected to this file, in another encoding
  with open(logfilename, encoding="utf-8", errors="replace") as logfile:
    for f in logfile:
      if "[pyAgrum]" in f:
        notif(f.rstrip())
  notif("-" * 70)
  warningsSummary.display()
  notif("-" * 70)

  notif()
  (error if total_errs > 0 else notif)(f"Errors : {total_errs}")

  sys.exit(total_errs)


if __name__ == "__main__":
  go()
  sys.exit(0)
