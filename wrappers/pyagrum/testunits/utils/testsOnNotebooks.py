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

import collections
import concurrent.futures
import glob
import logging
import os
import random
import re
import sys
import tempfile
import time
import traceback
import warnings

import nbformat
from nbconvert.preprocessors.execute import CellExecutionError, ExecutePreprocessor

from .gumTestOutput import ModuleStats, notif, notif_module_stats, notif_result

warnings.filterwarnings("ignore", category=RuntimeWarning)

os.environ["PYDEVD_DISABLE_FILE_VALIDATION"] = "1"

# Width reserved for the notebook name in the live display.
_NB_NAME_WIDTH = 44

# Loggers that are noisy during headless notebook execution.
_NOISY_LOGGERS = ("nbconvert", "jupyter_client", "jupyter_core", "traitlets")


def _dllCell(dll_dirs: list[str]) -> str:
  """The first cell of a tested notebook on Windows: the DLLs of the build are not found from PATH (see gumTest.py)."""
  return f"import os\nfor _dir in {dll_dirs!r}:\n  os.add_dll_directory(_dir)"


def processNotebook(
  notebook_filename: str, wrappers_path: str | None = None, dll_dirs: list[str] | None = None
) -> tuple[int, str, float]:
  """Runs a notebook; with wrappers_path (a local build), its kernel imports the pyAgrum of this build instead of the
  installed one."""
  # Silence noisy loggers — we are in a worker subprocess.
  for name in _NOISY_LOGGERS:
    logging.getLogger(name).setLevel(logging.CRITICAL)
  if wrappers_path is not None:
    # the kernel inherits the environment of this worker: pyAgrum is found in the build from the start of the kernel,
    # also if an IPython startup file imports it before the first cell
    os.environ["PYTHONPATH"] = os.pathsep.join(p for p in (wrappers_path, os.environ.get("PYTHONPATH")) if p)

  err = 0
  MAX_KERNEL_RETRIES = 3
  starttime = time.time()
  try:
    for attempt in range(MAX_KERNEL_RETRIES):
      try:
        ep = ExecutePreprocessor(timeout=5000, kernel_name="python3")
        ep.log_output = False
        with open(notebook_filename, encoding="utf-8") as f:
          nb = nbformat.read(f, as_version=4)
        if dll_dirs:
          nb["cells"].insert(
            0,
            nbformat.from_dict(
              {
                "outputs": [],
                "execution_count": 1,
                "metadata": {"collapsed": False, "editable": True, "deletable": True},
                "cell_type": "code",
                "source": _dllCell(dll_dirs),
              }
            ),
          )
        # Redirect fds 1 and 2 to /dev/null so kernel subprocess warnings
        # (e.g. IPKernelApp TCP encryption) don't pollute the display.
        _devnull_fd = os.open(os.devnull, os.O_WRONLY)
        _saved_fds = os.dup(1), os.dup(2)
        os.dup2(_devnull_fd, 1)
        os.dup2(_devnull_fd, 2)
        os.close(_devnull_fd)
        try:
          ep.preprocess(nb, {"metadata": {"path": "../doc/sphinx/notebooks/"}})
        finally:
          os.dup2(_saved_fds[0], 1)
          os.dup2(_saved_fds[1], 2)
          os.close(_saved_fds[0])
          os.close(_saved_fds[1])
        break
      except RuntimeError as e:
        if str(e) in {"Kernel died before replying to kernel_info", "Kernel didn't respond in 60 seconds"}:
          if attempt < MAX_KERNEL_RETRIES - 1:
            time.sleep(random.randint(5, 10) / 10.0)
          else:
            raise CellExecutionError(traceback=str(e.__traceback__), ename=str(e), evalue="")
        else:
          raise CellExecutionError(traceback=str(e.__traceback__), ename=str(e), evalue="")
  except CellExecutionError:
    err = 1
    errorfilename = "../../../" + time.strftime("%Y%m%d_%H%M_") + os.path.basename(notebook_filename) + ".log"
    with open(errorfilename, "w") as errfn:
      traceback.print_exc(file=errfn)

  duration = time.time() - starttime
  return err, os.path.basename(notebook_filename), duration


def _theme(name: str) -> str:
  """The theme of a notebook: 'Learning' for '35-Learning_ParametricEM.ipynb', 'BoW' for 'BoW-c5pxxx-smoking.ipynb'."""
  return re.match(r"(?:\d+-)?([^-_.]*)", name).group(1)


def _nb_line(icon: str, dur_str: str, name: str) -> str:
  """Format one notebook status line for the live display."""
  return f"  {icon} [{dur_str}] {name[:_NB_NAME_WIDTH]:{_NB_NAME_WIDTH}}"


def runNotebooks(
  lonb: list[str] = None, name_filter: str = None, wrappers_path: str | None = None, dll_dirs: list[str] | None = None
):
  """Runs the notebooks; wrappers_path and dll_dirs: see processNotebook (None: the installed pyAgrum)."""
  # 80-Applications_ipywidgets.ipynb requires ipywidgets and a live kernel display;
  # it cannot run headlessly under nbconvert.
  excludes = {"80-Applications_ipywidgets.ipynb"}

  if lonb is None:
    lonb = sorted(
      [
        filename
        for filename in glob.glob("../doc/sphinx/notebooks/*.ipynb")
        if os.path.basename(filename) not in excludes
        and (name_filter is None or name_filter in os.path.basename(filename))
      ]
    )
  else:
    includes = set(lonb)
    lonb = sorted(
      [
        filename
        for filename in glob.glob("../doc/sphinx/notebooks/*.ipynb")
        if (bn := os.path.basename(filename)) not in excludes and bn in includes
      ]
    )

  start_time = time.time()

  # Closure state: results keyed by future id to avoid re-calling f.result() in callbacks.
  _results: dict[int, tuple[int, str, float]] = {}
  _display_count = 0

  _SEP = "─" * (_NB_NAME_WIDTH + 16)
  futures = []

  def done(fn):
    nonlocal _display_count
    _results[id(fn)] = fn.result()

    # Move cursor up to overwrite previous block (separator + one line per
    # future + separator = 2 + len(futures) lines), then erase to end.
    if _display_count > 0:
      sys.stdout.write(f"\033[{2 + len(futures)}A\033[J")
      sys.stdout.flush()
    _display_count += 1

    print(_SEP)
    for f in futures:
      if id(f) in _results:
        e, name, dur = _results[id(f)]
        icon = "💥" if e else "✅"
        print(_nb_line(icon, f"{dur:7.2f}s", name))
      elif f.running():
        print(_nb_line("⏳", " ...... ", os.path.basename(f.filename)))
      else:
        print(_nb_line("💤", "        ", os.path.basename(f.filename)))
    print(_SEP)

  # the kernels (started by the workers, which inherit this environment) ignore the IPython profiles of the user: a
  # startup file importing pyagrum or gnb would hide a missing import in a notebook (as on the CI)
  previous_ipythondir = os.environ.get("IPYTHONDIR")
  with tempfile.TemporaryDirectory(prefix="pyagrum_nb_ipython_") as ipythondir:
    os.environ["IPYTHONDIR"] = ipythondir
    try:
      with concurrent.futures.ProcessPoolExecutor() as executor:
        for notebook_filename in lonb:
          fut = executor.submit(processNotebook, notebook_filename, wrappers_path, dll_dirs)
          fut.add_done_callback(done)
          fut.filename = notebook_filename
          futures.append(fut)
        concurrent.futures.wait(futures)
    finally:
      if previous_ipythondir is None:
        del os.environ["IPYTHONDIR"]
      else:
        os.environ["IPYTHONDIR"] = previous_ipythondir

  theme_stats = collections.defaultdict(ModuleStats)
  for f in futures:
    e, name, d = _results[id(f)]
    stats = theme_stats[_theme(name)]
    stats.tests += 1
    stats.failed += e
    stats.time += d
  errs = sum(stats.failed for stats in theme_stats.values())

  notif()
  notif_module_stats(theme_stats, "Notebooks")
  notif(f"Duration (notebooks run in parallel): {time.time() - start_time:.2f}s")
  notif_result(len(lonb), len(lonb) - errs, errs, 0, "notebooks")
  return errs


if __name__ == "__main__":
  runNotebooks()
  sys.exit(0)
