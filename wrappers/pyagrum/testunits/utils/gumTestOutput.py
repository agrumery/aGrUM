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
import contextlib
import dataclasses
import logging
import os
import re
import sys
import time
import unittest

PREFIX = "🍈  "

# only written in the log file: gumTest.py displays the records of the logger "pyAgrum" at the end, not this one
_details = logging.getLogger("pyAgrum.details")

_C_MODULE = "\033[36m"  # cyan   — module name (inside brackets)
_C_SUITE = "\033[32m"  # green  — SuiteName
_C_METHOD = "\033[33m"  # yellow — method_name
_C_ERROR = "\033[31m"  # red    — error count
_C_RESET = "\033[0m"

# Mapping of unittest trailing status strings to left-side emoji.
# Order matters: longer matches first.
_STATUS_SUFFIXES = [
  (" ... unexpected success", "💥"),
  (" ... expected failure", "✅"),
  (" ... ok", "✅"),
  (" ... FAIL", "💥"),
  (" ... ERROR", "🔴"),
]
_SKIPPED_RE = re.compile(r" \.\.\. skipped '.*'$")
# 'method (path.Suite.Class.method)', followed for a subtest by its parameters, e.g. "(example='x')"
_TEST_LINE_RE = re.compile(r"^(\S+)\s+\(([^)]+)\)(?:\s+(\(.*\)))?$")


def _reformat(name: str, module_map: dict[str, str]) -> str:
  """Reformat 'method (path.Suite.Class.method)' as '[mod] Suite➜method' (followed by the parameters of a subtest)."""
  m = _TEST_LINE_RE.match(name.strip())
  if not m:
    return name
  method, path, params = m.group(1), m.group(2), m.group(3)
  parts = path.split(".")
  suite = parts[1] if len(parts) > 1 else parts[0]
  mod_name = "main"
  for part in reversed(parts):
    mod = module_map.get(part, "")
    if mod:
      mod_name = mod
      break
  return f"[{_C_MODULE}{mod_name}{_C_RESET}] {_C_SUITE}{suite}{_C_RESET} ➜ {_C_METHOD}{method}{_C_RESET}" + (
    f" {params}" if params else ""
  )


def _format_test_line(line: str, module_map: dict[str, str]) -> str:
  """Replace trailing unittest status with a leading emoji and compact name."""
  for suffix, emoji in _STATUS_SUFFIXES:
    if line.endswith(suffix):
      return f"{emoji} {_reformat(line[: -len(suffix)], module_map)}"
  clean, n = _SKIPPED_RE.subn("", line)
  if n:
    return f"⏭  {_reformat(clean, module_map)}"
  return line


def notif(s: str = "") -> None:
  print(f"{PREFIX}{s}")


def warn(s: str) -> None:
  print(f"{PREFIX}⚠️  {s}")


def error(s: str) -> None:
  print(f"{PREFIX}💥 {s}")


@dataclasses.dataclass
class ModuleStats:
  tests: int = 0
  failed: int = 0
  time: float = 0.0  # in seconds


class ModuleAwareResult(unittest.TextTestResult):
  """TextTestResult that tracks the tests, the failures and the time per pyAgrum module."""

  def __init__(self, stream, descriptions, verbosity, module_map: dict[str, str]):
    super().__init__(stream, descriptions, verbosity)
    self._module_map = module_map
    self.module_stats: dict[str, ModuleStats] = collections.defaultdict(ModuleStats)
    self.passed = 0
    self._lastStop = time.monotonic()

  def getDescription(self, test) -> str:
    """Only the name of the test: the first line of its docstring goes to the log file (see startTest)."""
    return str(test)

  def startTest(self, test):
    doc = test.shortDescription()
    _details.debug(f"{test}: {doc}" if doc else str(test))
    super().startTest(test)

  def stopTest(self, test):
    super().stopTest(test)
    # since the end of the previous test: setUpClass is included
    now = time.monotonic()
    stats = self._stats(test)
    stats.tests += 1
    stats.time += now - self._lastStop
    self._lastStop = now

  def _stats(self, test) -> ModuleStats:
    return self.module_stats[self._module_map.get(type(test).__name__, "main")]

  def addSuccess(self, test):
    super().addSuccess(test)
    self.passed += 1

  def addFailure(self, test, err):
    super().addFailure(test, err)
    self._stats(test).failed += 1

  def addError(self, test, err):
    super().addError(test, err)
    self._stats(test).failed += 1

  def addSubTest(self, test, subtest, err):
    super().addSubTest(test, subtest, err)
    if err is not None:
      self._stats(test).failed += 1

  def addExpectedFailure(self, test, err):
    super().addExpectedFailure(test, err)
    self.passed += 1

  def addUnexpectedSuccess(self, test):
    super().addUnexpectedSuccess(test)
    self._stats(test).failed += 1


def _value(s: str) -> str:
  return f"{_C_SUITE}{s}{_C_RESET}"


def notif_module_stats(module_stats: dict[str, ModuleStats], column: str = "Module") -> None:
  """Print the table of the tests per module, slowest first (same form as ModuleTimingReporter.h in aGrUM)."""
  if not module_stats:
    return

  def row(name: str, stats: ModuleStats) -> None:
    failed = f" 💥 {_C_ERROR}{stats.failed} failed{_C_RESET}" if stats.failed > 0 else ""
    notif(f"║ {name:<12} ║{_value(f'{stats.tests:6}')} ║{_value(f'{stats.time:12.2f}')} ║{failed}")

  notif("╔════════════════════════════════════╗")
  notif(f"║{column + ' Timing Summary':^36}║")
  notif("╠══════════════╦═══════╦═════════════╣")
  notif(f"║ {column:<12} ║ Tests ║    Time (s) ║")
  notif("╠══════════════╬═══════╬═════════════╣")
  for mod, stats in sorted(module_stats.items(), key=lambda item: -item[1].time):
    row(mod, stats)
  notif("╠══════════════╬═══════╬═════════════╣")
  all_stats = module_stats.values()
  row("TOTAL", ModuleStats(*(sum(getattr(s, f) for s in all_stats) for f in ("tests", "failed", "time"))))
  notif("╚══════════════╩═══════╩═════════════╝")


def notif_result(run: int, passed: int, failed: int, skipped: int, tool: str = "unittest") -> None:
  """Print the counts of tests and the status, in the form of the last lines of doctest in aGrUM."""
  failures = f"{_C_ERROR}{failed} failed{_C_RESET}" if failed > 0 else f"{_value('0')} failed"
  notif("=" * 79)
  notif(
    f"[{tool}] test cases: {_value(str(run))} | {_value(str(passed))} passed | {failures} | {_value(str(skipped))} skipped"
  )
  (error if failed > 0 else notif)(f"[{tool}] Status: {'FAILURE' if failed > 0 else 'SUCCESS'}!")


class WarningsSummary(logging.Handler):
  """Count the distinct python warnings, in order to display them once at the end of the tests."""

  def __init__(self):
    super().__init__()
    self._counts = collections.Counter()

  def emit(self, record):
    self._counts[" ".join(record.getMessage().split())] += 1

  def display(self) -> None:
    notif(f" python warnings : {len(self._counts)} distinct")
    for message, count in self._counts.most_common():
      notif(f"{count:4} x {message}")


@contextlib.contextmanager
def stdoutToFile(stream):
  """Send the standard output, of python and of the native code (std::cout in aGrUM), to the open file `stream`."""
  sys.stdout.flush()
  saved = os.dup(1)
  os.dup2(stream.fileno(), 1)
  try:
    yield
  finally:
    sys.stdout.flush()
    os.dup2(saved, 1)
    os.close(saved)


class PrefixStream:
  """Stream wrapper that prepends PREFIX to every output line.

  Buffers partial writes so that lines built across multiple write()
  calls are prefixed once, at the newline boundary.
  """

  def __init__(self, module_map: dict[str, str] | None = None):
    # its own copy of the standard output: it still reaches the terminal during stdoutToFile
    self._stream = os.fdopen(
      os.dup(sys.stdout.fileno()), "w", encoding=sys.stdout.encoding, errors=sys.stdout.errors, buffering=1
    )
    self._buf = ""
    self._module_map = module_map or {}

  def write(self, s: str) -> None:
    self._buf += s
    while "\n" in self._buf:
      line, self._buf = self._buf.split("\n", 1)
      self._stream.write(f"{PREFIX}{_format_test_line(line, self._module_map)}\n")

  def flush(self) -> None:
    self._stream.flush()

  def close(self) -> None:
    """Write the unfinished line, if any, and close the copy of the standard output."""
    if self._buf:
      self.write("\n")
    self._stream.close()
