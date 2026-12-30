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

import codecs
import fnmatch
import os
import re
import sys
from collections.abc import Iterator
from contextlib import contextmanager
from itertools import chain
from pathlib import Path

try:
  from icecream import ic

  ic.configureOutput(includeContext=True, contextAbsPath=True)
  ic.configureOutput(prefix="🍋 🐞 ➤  ")
except ImportError:

  def ic(*a):
    return None if not a else a[0] if len(a) == 1 else a


from .configuration import cfg


def about():
  printutf8(
    f"{cfg.C_END}{cfg.C_WARNING}aGrUM{cfg.C_END}"
    + f" compilation tool {cfg.C_VALUE}{cfg.act_version}{cfg.C_END}"
    + f" for {cfg.C_WARNING}aGrUM/pyAgrum {cfg.C_VALUE}{cfg.gum_version}{cfg.C_END}"
  )
  printutf8(f"(c) 2010-2025 {cfg.C_MSG}aGrUM Team{cfg.C_END}", end="\n\n")


def setifyString(s: str) -> set[str]:
  # special case for accepting agrum instead of 'aGrUM'
  return {
    "aGrUM" if x.lower() == "agrum" else "pyAgrum" if x.lower() == "pyagrum" else x
    for x in s.split("+")
    if x.strip() != ""
  }


def safe_cd(current: dict[str, str | bool], folder: str):
  if folder != ".." and not os.path.exists(folder):
    os.mkdir(folder)
    if current["dry_run"]:
      notif(f"  (mkdir {folder})")
  notif(f"cd {folder}")
  os.chdir(folder)


# a build directory of act: a folder at the root of aGrUM whose name starts with one of these prefixes (ignored by git,
# skipped by the source scans)
_BUILD_DIR_PREFIXES = ("build", "cmake-build")


def set_build_dir(folder: str) -> None:
  """Set the build directory of act (--build-dir): the name of a folder at the root of aGrUM starting with build or
  cmake-build."""
  if "/" in folder or "\\" in folder or not folder.startswith(_BUILD_DIR_PREFIXES):
    critic(
      f"--build-dir [[{folder}]] must be the name of a folder at the root of aGrUM starting with build or cmake-build"
    )
  cfg.buildDir = folder


def cd_build_dir(current: dict[str, str | bool]) -> None:
  """cd (from the root of aGrUM) into the build directory, created if needed."""
  os.makedirs(cfg.buildDir, exist_ok=True)
  safe_cd(current, cfg.buildDir)


def is_in_build_dir(path: str, root: str = ".") -> bool:
  """True if path (in root, the root of aGrUM) is in a build directory (see set_build_dir)."""
  parts = Path(os.path.relpath(path, root)).parts
  return bool(parts) and parts[0].startswith(_BUILD_DIR_PREFIXES)


def walk_sources(root: str, masks: tuple[str, ...]) -> Iterator[str]:
  """
  The files of the sources of aGrUM (root is its root) whose name matches one of the masks: the build directories
  (see is_in_build_dir) are not walked, nor the hidden files and directories (as glob).
  """
  for dirpath, dirnames, filenames in os.walk(root):
    dirnames[:] = [
      d
      for d in dirnames
      if not d.startswith(".") and not (dirpath == root and is_in_build_dir(os.path.join(root, d), root))
    ]
    for name in filenames:
      if not name.startswith(".") and any(fnmatch.fnmatch(name, mask) for mask in masks):
        yield os.path.join(dirpath, name)


def printutf8(s: str, end="\n"):
  """
  Print a string in utf-8 encoding, handling potential encoding issues.
  """
  try:
    print(s, end=end)
  except UnicodeEncodeError:
    try:
      print(s.encode("utf-8"), end=end)
    except UnicodeEncodeError:
      try:
        print(s.encode("utf-8", "replace"), end=end)
      except UnicodeEncodeError:
        print(s.encode("utf-8", "ignore"), end=end)


_OPEN_MARKER_RE = re.compile(r"\[\[(?!\[)")


def colFormat(v: str, col: str) -> str:
  # When the interpolated value itself starts with a bracket (e.g. a list repr
  # like "['BN']"), a plain left-to-right "[[".replace() grabs the leftmost two
  # "[" of a "[[[" run, leaving the stray extra "[" colored as part of the
  # value instead of staying in the surrounding base color. The negative
  # lookahead forces the match onto the pair closest to the value (rightmost
  # of the run), so any extra bracket stays uncolored, matching how the
  # closing "]]" side already behaves (leftmost pair, extra "]" stays
  # uncolored after the reset).
  v = _OPEN_MARKER_RE.sub(cfg.C_VALUE, v)
  v = v.replace("]]", col)
  return col + v


def trace(current: dict[str, str | bool], cde: str):
  if current["dry_run"] or current["verbose"]:
    notif(cde, cfg.prefix_trace)


_group_marks: list[str] = []  # marks of the nested output groups opened by notif_group


def _line_prefix() -> str:
  return cfg.prefix_line + "".join(_group_marks)


@contextmanager
def notif_group(mark: str = "│ ") -> Iterator[None]:
  """Within the block, every line of notif/warn/error/critic without explicit prefix carries mark after the act prefix."""
  _group_marks.append(mark)
  try:
    yield
  finally:
    _group_marks.pop()


def notif_oneline(s: str, pref: str | None = None):
  if pref is None:
    pref = _line_prefix()

  printutf8(f"\r\033[K{pref}{colFormat(s, cfg.C_MSG)}{cfg.C_END}", end="\r")


def notif(s: str = "", pref: str | None = None):
  if pref is None:
    pref = _line_prefix()

  printutf8(f"\r\033[K{pref}{colFormat(s, cfg.C_MSG)}{cfg.C_END}")


def _colDoctestSummary(line: str) -> str:
  """The numbers of the last lines of doctest marked as values, the number of failures (if any) as an error."""
  if not line.startswith(("[doctest] test cases:", "[doctest] assertions:")):
    return line
  line = re.sub(r"\b(?!0 )(\d+ failed)", rf"{cfg.C_ERROR}\1{cfg.C_MSG}", line)
  return re.sub(r"\b(\d+)(?= +\|| passed| skipped|(?<=\b0) failed)", r"[[\1]]", line)


def notif_live(chunks: Iterator[bytes]):
  """notif the lines of an output as it comes, without waiting for the end of the lines (progress bars)."""
  decoder = codecs.getincrementaldecoder("utf-8")(errors="replace")
  pending = ""  # received, not yet displayed
  opened = False  # the beginning of the current line is already displayed
  for chunk in chain(chunks, [b"\n"]):
    *lines, pending = (pending + decoder.decode(chunk)).split("\n")
    for line in lines:
      if opened:
        printutf8(f"{colFormat(line.rstrip(), cfg.C_MSG)}{cfg.C_END}")
      elif line.strip():
        notif(_colDoctestSummary(line.rstrip()), cfg.prefix_line)
      opened = False
    if not opened and pending.startswith("["):  # a line of doctest is displayed whole
      continue
    # a [[...]] marker cut by the end of the chunk waits for its other half
    if pending.strip() and not pending.endswith("[") and pending.rfind("[[") <= pending.rfind("]]"):
      start = "" if opened else f"\r\033[K{cfg.prefix_line}"
      printutf8(f"{start}{colFormat(pending, cfg.C_MSG)}{cfg.C_END}", end="")
      sys.stdout.flush()
      pending = ""
      opened = True


def warn(s: str, pref: str | None = None):
  if pref is None:
    pref = _line_prefix()

  printutf8(f"{pref}⚠️  {colFormat(s, cfg.C_WARNING)}{cfg.C_END}")


def error(s: str, pref: str | None = None):
  if pref is None:
    pref = _line_prefix()

  printutf8(f"{pref}💥 {colFormat(s, cfg.C_ERROR)}{cfg.C_END}")


def critic(s: str, pref: str | None = None, rc: int = 1):
  if pref is None:
    pref = _line_prefix()

  error(s, pref)
  printutf8(f"{pref}{colFormat('Stopped.', cfg.C_MSG)}{cfg.C_END}\n\n")

  sys.exit(rc)


def cross_platform_rel_path(x: str, y: str) -> str:
  return os.path.relpath(x, y).replace("\\", "/")


def recglob(path: str, mask: str) -> Iterator[str]:
  yield from (str(p) for p in Path(path).glob(f"**/{mask}") if p.is_file())


_source_filter_match_count = 0


def reset_source_filter_match_count() -> None:
  global _source_filter_match_count
  _source_filter_match_count = 0


def source_filter_match_count() -> int:
  return _source_filter_match_count


def filterSources(paths: Iterator[str], pattern: str | None) -> Iterator[str]:
  global _source_filter_match_count
  if not pattern:
    yield from paths
    return
  for p in paths:
    if fnmatch.fnmatch(p.replace(os.sep, "/"), pattern):
      _source_filter_match_count += 1
      yield p


def _notHidden(paths: Iterator[str]) -> Iterator[str]:
  """The paths outside hidden directories (tool caches such as .ipynb_checkpoints or .virtual_documents)."""
  yield from (p for p in paths if not any(part.startswith(".") for part in Path(p).parts[:-1]))


def srcPyNotebooks() -> Iterator[str]:
  yield from _notHidden(recglob("wrappers/pyagrum/doc/sphinx/notebooks/", "*.ipynb"))


# one short example per documented member: formatted, but without license header
_DOC_EXAMPLES = Path("wrappers/pyagrum/doc/examples")


def srcPyAgrum() -> Iterator[str]:
  for path in ("wrappers/pyagrum/testunits", "wrappers/pyagrum/cmake", "wrappers/pyagrum/pyLibs", "acttools"):
    yield from recglob(path, "*.py")
  yield from (
    f for f in _notHidden(recglob("wrappers/pyagrum/doc", "*.py")) if not Path(f).is_relative_to(_DOC_EXAMPLES)
  )
  yield "act"


def srcPyIpynbAgrum() -> Iterator[str]:
  yield from srcPyNotebooks()
  yield from srcPyAgrum()
  yield from _notHidden(recglob(str(_DOC_EXAMPLES), "*.py"))


def srcCmakeAgrum() -> Iterator[str]:
  for f in recglob(".", "CMakeLists.txt"):
    if not is_in_build_dir(f):
      yield f


def srcAgrum() -> Iterator[str]:
  yield from recglob("src/", "*.h")
  yield from recglob("src/", "*.cpp")
  yield from recglob("src/docs", "*.dox")
  yield from recglob("src/testunits", "*TestSuite.h")
  # hand-written C++ headers used by the Python wrapper (SWIG %{ %} includes,
  # e.g. pyagrumExceptionHandling.h) -- not under src/, so not covered by the
  # globs above, but still real C++ code subject to the same style checks.
  yield from recglob("wrappers/pyagrum/extensions", "*.h")


def srcGeneratorAgrum() -> Iterator[str]:
  yield from recglob("wrappers/", "*.i")
  yield from recglob("src/", "*.atg")
