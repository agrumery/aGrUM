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

import ast
import importlib.util
import inspect
import os
import re
import sys
import types
import warnings
from collections.abc import Callable, Iterable
from datetime import datetime
from pathlib import Path
from subprocess import PIPE, STDOUT, Popen, call
from subprocess import run as subprocess_run

import pyagrum as gum

from .ActBuilder import ActBuilder
from .check_dependencies import build_gum_dependencies_graph, check_gum_dependencies
from .configuration import cfg
from .utils import (
  critic,
  error,
  filterSources,
  notif,
  notif_group,
  notif_oneline,
  printutf8,
  recglob,
  reset_source_filter_match_count,
  source_filter_match_count,
  srcAgrum,
  srcCmakeAgrum,
  srcGeneratorAgrum,
  srcPyAgrum,
  srcPyIpynbAgrum,
  warn,
)


def _gumPath() -> str:
  return os.path.join(os.path.dirname(sys.argv[0]), f"{cfg.buildDir}/pyAgrum/{cfg.buildPath['Release']}/wrappers")


def _prefix(name: str) -> str:
  return " " * (4 * (name.count(".") - 1)) + "- "


class PyAgrumDocCoverage:
  def __init__(self, verbose: bool):
    self._verbose = verbose
    self.nb_class = 0
    self.nb_meth = 0
    self.nb_func = 0

    self.undoc_class = []
    self.undoc_func = []
    self.undoc_meth = []

    self.partial_doc_class = []
    self.partial_doc_func = []
    self.partial_doc_meth = []

    # preparecp the log file for missing documentations
    self.nodocfile = "nodoc.log"
    self.nodocfilebefore = "nodoc.before.log"
    if os.path.exists(self.nodocfile):
      if os.path.exists(self.nodocfilebefore):
        os.remove(self.nodocfilebefore)
      os.rename(self.nodocfile, self.nodocfilebefore)
    with open(self.nodocfile, "w") as f:
      # add the date to logfile
      f.write(datetime.now().strftime("%Y-%m-%d %H:%M:%S") + "\n")

  def lognodoc(self, msg: str):
    with open(self.nodocfile, "a") as f:
      f.write(msg + "\n")

  def notif_and_log(self, msg: str = "") -> None:
    notif(msg)
    self.lognodoc(msg)

  @staticmethod
  def _is_not_valid(msg: str) -> bool:
    # deprecated does not follow the rules of validity for documentation
    if msg.strip().startswith("Deprecated"):
      return False

    # msg les than 3 lines are not valid
    if msg.count("\n") < 3:
      return True

    return "'PyObject *'" in msg

  def _check_function_oc(self, name: str, func: types.FunctionType):
    res = "check"
    is_meth = name.count(".") > 1

    skipped = {
      "gum.Potential",
    }
    if name in skipped:
      if self._verbose:
        notif(_prefix(name) + name + " : skipped")
      return

    if is_meth:
      self.nb_meth += 1
    else:
      self.nb_func += 1

    if not hasattr(func, "__doc__") or func.__doc__ is None:
      if is_meth:
        self.undoc_meth.append(name)
      else:
        self.undoc_func.append(name)
      res = "no doc"
    else:
      if self._is_not_valid(func.__doc__):
        if is_meth:
          self.partial_doc_meth.append(name)
        else:
          self.partial_doc_func.append(name)

        res = "partial"

    if res != "check":
      self.lognodoc(name + " : " + res)
    if self._verbose:
      notif(_prefix(name) + name + " : " + res)

  def _check_class_doc(self, name: str, clas: type):
    res = "check"
    self.nb_class += 1

    if not hasattr(clas, "__doc__") or clas.__doc__ is None:
      self.undoc_class.append(name)
      res = "no doc"
    else:
      if self._is_not_valid(clas.__doc__):
        self.partial_doc_class.append(name)
        res = "partial"

    if res != "check":
      self.lognodoc(name + " : " + res)
    if self._verbose:
      notif(_prefix(name) + name + " : " + res)

  @staticmethod
  def _ignored_class(clas: type) -> bool:
    # the exceptions (GumException and all its descendants, not only its children)
    return issubclass(clas, gum.GumException)

  def _traversal(self, entities: Iterable[str], container: str):
    if _gumPath() not in sys.path:
      sys.path.insert(0, _gumPath())

    for entity in entities:
      if entity[0] != "_":
        complete_entity_name = container + "." + entity
        instance_entity = eval(complete_entity_name)
        if type(instance_entity) is types.FunctionType:
          self._check_function_oc(complete_entity_name, instance_entity)
        elif inspect.isclass(instance_entity) and not self._ignored_class(instance_entity):
          self._check_class_doc(complete_entity_name, instance_entity)
          self._traversal(dir(instance_entity), complete_entity_name)

  def check_missing_doc(self):
    if _gumPath() not in sys.path:
      sys.path.insert(0, _gumPath())

    DELIM: str = "\n    + "

    self.nb_class = 0
    self.nb_meth = 0
    self.nb_func = 0

    self.undoc_class = []
    self.undoc_func = []
    self.undoc_meth = []

    self.partial_doc_class = []
    self.partial_doc_func = []
    self.partial_doc_meth = []

    # the names loaded lazily from the split submodules (MRF, CN, ID, CM, PRM, KTBN) are not in dir(gum)
    self._traversal(sorted(set(dir(gum)) | set(gum._LAZY_SUBMODULE_ATTRS)), "gum")

    pc = 1.0 - (len(self.undoc_class) + len(self.partial_doc_class)) / (1.0 * self.nb_class)
    pm = 1.0 - (len(self.undoc_meth) + len(self.partial_doc_meth)) / (1.0 * self.nb_meth)
    pf = 1.0 - (len(self.undoc_func) + len(self.partial_doc_func)) / (1.0 * self.nb_func)

    tc = self.nb_class - (len(self.undoc_class) + len(self.partial_doc_class))
    tm = self.nb_meth - (len(self.undoc_meth) + len(self.partial_doc_meth))
    tf = self.nb_func - (len(self.undoc_func) + len(self.partial_doc_func))

    self.lognodoc("\n\n" + "=" * 50)
    self.notif_and_log(f"Documentation in [[pyAgrum {gum.__version__}]]")

    self.notif_and_log(f"  Classes   : coverage={(pc * 100.0):6.2f}% [[({tc}/{self.nb_class})]]")
    if self._verbose:
      self.notif_and_log("---------")
      self.notif_and_log("  - nbr of classes : " + str(self.nb_class))
      self.notif_and_log("  - nbr of partially documented classes : " + str(len(self.partial_doc_class)))
      self.notif_and_log(DELIM.join([""] + self.partial_doc_class))
      self.notif_and_log()
      self.notif_and_log("  - nbr of undocumented classes : " + str(len(self.undoc_class)))
      self.notif_and_log(DELIM.join([""] + self.undoc_class))

    self.notif_and_log(f"  Methods   : coverage={(pm * 100.0):6.2f}% [[({tm}/{self.nb_meth})]]")
    if self._verbose:
      self.notif_and_log("---------")
      self.notif_and_log("  - nbr of methods: " + str(self.nb_meth))
      self.notif_and_log("  - nbr of partially documented methods : " + str(len(self.partial_doc_meth)))
      self.notif_and_log(DELIM.join([""] + self.partial_doc_meth))
      self.notif_and_log()
      self.notif_and_log("  - nbr of undocumented methods : " + str(len(self.undoc_meth)))
      self.notif_and_log(DELIM.join([""] + self.undoc_meth))

    self.notif_and_log(f"  Functions : coverage={(pf * 100.0):6.2f}% [[({tf}/{self.nb_func})]]")
    if self._verbose:
      self.notif_and_log("-----------")
      self.notif_and_log("  - nbr of functions: " + str(self.nb_func))
      self.notif_and_log("  - nbr of partially documented functions : " + str(len(self.partial_doc_func)))
      self.notif_and_log(DELIM.join([""] + self.partial_doc_func))
      self.notif_and_log()
      self.notif_and_log("  - nbr of undocumented functions : " + str(len(self.undoc_func)))
      self.notif_and_log(DELIM.join([""] + self.undoc_func))
    self.lognodoc("=" * 50)

    return (
      len(self.undoc_class)
      + len(self.partial_doc_class)
      + len(self.undoc_meth)
      + len(self.partial_doc_meth)
      + len(self.undoc_func)
      + len(self.partial_doc_func)
    )


def missing_docs(show_funct: bool = False):
  return PyAgrumDocCoverage(verbose=show_funct).check_missing_doc()


def _count_loc(root: Path, suffixes: set[str]) -> int:
  total = 0
  for path in root.rglob("*"):
    if path.suffix in suffixes and path.is_file():
      try:
        total += sum(1 for _ in path.open(errors="replace"))
      except OSError:
        pass
  return total


def _html_stats(html_dir: Path) -> tuple[int, int]:
  if not html_dir.is_dir():
    return 0, 0
  pages = list(html_dir.rglob("*.html"))
  size = sum(p.stat().st_size for p in pages)
  return len(pages), size


def _fmt_size(nbytes: int) -> str:
  for unit in ("B", "KB", "MB", "GB"):
    if nbytes < 1024:
      return f"{nbytes:.0f} {unit}"
    nbytes //= 1024
  return f"{nbytes:.0f} TB"


def compute_project_stats():
  notif("[[Project statistics]]")

  cpp_suffixes = {".h", ".cpp"}
  swig_suffixes = {".i"}
  py_suffixes = {".py"}

  loc_src = _count_loc(Path("src/agrum"), cpp_suffixes)
  notif(f"  C++ source      (src/agrum/)              : [[{loc_src:>10,}]] lines")

  loc_tests = _count_loc(Path("src/testunits"), cpp_suffixes)
  notif(f"  C++ tests       (src/testunits/)           : [[{loc_tests:>10,}]] lines")

  loc_pyagrum = (
    _count_loc(Path("wrappers/pyagrum/swigsrc"), swig_suffixes)
    + _count_loc(Path("wrappers/swig"), swig_suffixes)
    + _count_loc(Path("wrappers/pyagrum/pyLibs"), py_suffixes)
    + _count_loc(Path("wrappers/pyagrum/extensions"), {".h"})
  )
  notif(f"  pyAgrum sources (swigsrc/+swig/+pyLibs/+extensions/) : [[{loc_pyagrum:>10,}]] lines")

  loc_pytests = _count_loc(Path("wrappers/pyagrum/testunits"), py_suffixes)
  notif(f"  pyAgrum tests   (pyagrum/testunits/)       : [[{loc_pytests:>10,}]] lines")

  act_script = sys.argv[0]
  doxy_dir = Path(cfg.buildDir, "aGrUM", "release", "docs", "html")
  sphinx_dir = Path(cfg.buildDir, "pyAgrum", "release", "wrappers", "pyagrum", "docs")

  to_build = []
  if not any(doxy_dir.rglob("*.html")):
    to_build.append(("aGrUM", doxy_dir))
  if not any(sphinx_dir.rglob("*.html")):
    to_build.append(("pyAgrum", sphinx_dir))

  if to_build:
    targets = " and ".join(f"[[{t}]]" for t, _ in to_build)
    notif(f"  Building {targets} documentation in parallel...")
    procs = [(t, Popen([act_script, "doc", t, "release"], stdout=PIPE, stderr=STDOUT)) for t, _ in to_build]
    for target, proc in procs:
      out, _ = proc.communicate()
      notif(f"  [[{target} doc]] output:")
      printutf8(out.decode(errors="replace"))

  doxy_pages, doxy_size = _html_stats(doxy_dir)
  if doxy_pages:
    notif(f"  Doxygen doc     (build/.../docs/html/)    : [[{doxy_pages:>6}]] pages  ({_fmt_size(doxy_size)})")
  else:
    notif("  Doxygen doc     : build failed or no output")

  sphinx_pages, sphinx_size = _html_stats(sphinx_dir)
  if sphinx_pages:
    notif(f"  Sphinx doc      (build/.../docs/)          : [[{sphinx_pages:>6}]] pages  ({_fmt_size(sphinx_size)})")
  else:
    notif("  Sphinx doc      : build failed or no output")

  nb_dir = Path("wrappers/pyagrum/doc/sphinx/notebooks")
  notebooks = list(nb_dir.glob("*.ipynb")) if nb_dir.is_dir() else []
  notif(f"  Tutorials       (sphinx/notebooks/)        : [[{len(notebooks):>6}]] notebooks")


class ActBuilderGuideline(ActBuilder):
  def __init__(self, current: dict[str, str | bool]):
    super().__init__(current)

  def check_consistency(self):
    return True

  def build(self):
    self.run_start()

    if self.current["stats"]:
      compute_project_stats()
    else:
      guideline(
        self.current,
        self.current["verbose"],
        self.current["correction"],
        self.current["dry_run"],
        self.current["guideline_check"],
        self.current["source"],
      )

    self.run_done()
    return True


_GUIDELINE_ALL_CHECKS: frozenset[str] = frozenset(
  {
    "cpp",
    "python",
    "lint",
    "header",
    "coverage",
    "deps",
    "tidy",
    "pyrefly",
    "pureheader",
    "guards",
    "inline",
    "pygum",
    "pyannot",
    "pytyping",
    "examples",
    "swigrefs",
  }
)
# tidy/inline need build/aGrUM/<mode>/compile_commands.json (act lib release aGrUM first);
# pygum needs wrappers/pyagrum/generated-files/*.cxx (act install pyAgrum first) -- all three
# skip themselves with a warning if their prerequisite build artifact is missing, but are left
# out of the default set since a plain `act guideline` shouldn't silently require a prior build.
# pytyping checks the *installed* pyagrum with mypy (act pipinstall pyAgrum first): same reason.
_GUIDELINE_DEFAULT_CHECKS: frozenset[str] = _GUIDELINE_ALL_CHECKS - {"tidy", "inline", "pygum", "pytyping"}


def _parse_checks(spec: str) -> frozenset[str]:
  """Parse a check specification like 'all-cpp' or 'cpp+pyrefly' into a set of check names."""
  known = _GUIDELINE_ALL_CHECKS | {"all"}
  tokens = re.split(r"([+\-])", spec.strip())
  result: set[str] = set()
  op = "+"
  for tok in tokens:
    if tok in ("+", "-"):
      op = tok
      continue
    if not tok:
      continue
    if tok not in known:
      critic(f"Unknown check '{tok}'. Valid checks : {', '.join(sorted(known))}")
    expanded = _GUIDELINE_ALL_CHECKS if tok == "all" else {tok}
    if op == "+":
      result |= expanded
    else:
      result -= expanded
  return frozenset(result)


def guideline(
  current: dict[str, str | bool],
  details: bool,
  correction: bool,
  dry_run: bool = False,
  checks: str | None = None,
  source: str | None = None,
) -> int:
  if current["build_graph"] or current["build_summary"]:
    notif("[[aGrUM guideline: dependency graphs only (--build_graph/--build_summary), all checks are off]]")
    build_gum_dependencies_graph(
      headers_map=current["build_graph"],
      summary=current["build_summary"],
      svg=current["svg"],
    )
    return 0

  active = _parse_checks(checks) if checks is not None else _GUIDELINE_DEFAULT_CHECKS
  corr = correction and not dry_run

  # (key, title, runner): the runner returns a list of (number of errors, kind of error)
  steps = [
    (
      "cpp",
      "a .cpp file for every .h file",
      lambda: [(_check_cpp_file_exists(details, corr, source), "missing cpp file")],
    ),
    (
      "header",
      "LGPL+MIT license headers",
      lambda: [
        (_check_LGPL_MIT_license_CPP(details, corr, source), "missing LGPL+MIT cpp licence"),
        (_check_LGPL_MIT_license_py(details, corr, source), "missing LGPL+MIT python licence"),
      ],
    ),
    ("coverage", "missing documentation in pyAgrum", lambda: [(_check_missing_docs(details), "missing documentation")]),
    (
      "deps",
      "dependencies between headers",
      lambda: [(check_gum_dependencies(details=details, correction=corr), "redundant dependency")],
    ),
    ("tidy", "clang-tidy fixes", lambda: [(_check_clang_tidy(details, corr, dry_run), "clang-tidy")]),
    ("cpp", "C++ format (clang-format)", lambda: [(_check_clang_format(details, corr, dry_run, source), "format")]),
    ("python", "Python format (ruff)", lambda: [(_check_ruff_format(details, corr, dry_run, source), "format")]),
    (
      "lint",
      "Python lint (ruff check, rules of ruff.toml)",
      lambda: [(_check_ruff_lint(details, corr, dry_run), "lint")],
    ),
    (
      "pyrefly",
      "pyrefly type annotations in pyLibs",
      lambda: [(_check_pyrefly(details, corr, dry_run), "pyrefly type (unrecorded in coverage)")],
    ),
    (
      "pureheader",
      "no function body in .h declaration headers",
      lambda: [(_check_pure_headers(details, source), "body in declaration header")],
    ),
    (
      "guards",
      "include protection of the headers (#pragma once, GUM_..._H guards)",
      lambda: [(_check_include_guards(details, corr, source), "missing include protection")],
    ),
    (
      "inline",
      "oversized functions in _inl.h files (readability-function-size)",
      lambda: [(_check_inline_size(details, dry_run), "oversized inline function")],
    ),
    (
      "pygum",
      "export tags of the symbols used by the leaf pyAgrum modules",
      lambda: [(_check_pygum_export(details, corr), "missing/wrong export tag")],
    ),
    (
      "pyannot",
      "type annotations of the generated SWIG .py files",
      lambda: [(_check_py_annotations(details), "invalid type annotation")],
    ),
    (
      "pytyping",
      "static typing of the user API of the installed pyagrum (mypy)",
      lambda: [(_check_py_typing(details, dry_run), "typing error")],
    ),
    (
      "examples",
      "an example for every documented member and function of pyAgrum",
      lambda: [(_check_examples(), "missing example or unimportable name")],
    ),
    (
      "swigrefs",
      "references returned by the SWIG wrappers keep their owner alive",
      lambda: [(_check_swig_references(details), "unprotected reference")],
    ),
  ]
  dim = "\033[2m" if cfg.C_END else ""
  bar = "━" * 72

  def line(icon: str, text: str, col: str = "") -> None:
    printutf8(f"\r\033[K{cfg.prefix_line}{icon + ' ' if icon else ''}{col}{text}{cfg.C_END}")

  def tag(idx: int, key: str) -> str:
    return f"[{idx:>2}/{len(steps)}] {key:<10}"

  active_checks_label = checks if checks is not None else "default"
  options = "".join(
    [
      " · detailed" if details else "",
      " · with correction" if corr else "",
      " · dry-run" if dry_run else "",
    ]
  )
  line("", bar, cfg.C_MSG)
  line("🧹", f"aGrUM guideline  [{active_checks_label}]{options}", cfg.C_MSG)
  line("", bar, cfg.C_MSG)
  if source:
    notif(f"[[--source]] filter: '{source}'")
    reset_source_filter_match_count()

  results: list[tuple[int, str, int]] = []  # (index, key, number of errors) for the checks that ran
  skipped: list[str] = []
  for idx, (key, title, runner) in enumerate(steps, start=1):
    if key not in active:
      skipped.append(key)
      # "⏭️" under the "🔎" of "┌─ 🔎", the [xx/nn] tags aligned
      line("   ⏭️", f"{tag(idx, key)} {title}", dim)
      continue

    # the frame characters are as wide as "┌─ 🔎", so every [xx/nn] tag is aligned
    line("┌─ 🔎", f"{tag(idx, key)} {cfg.C_END}{cfg.C_MSG}{title}", cfg.C_VALUE)
    with notif_group():  # every line printed by the check is marked by a vertical bar
      errs = [(nb, typ) for nb, typ in runner() if nb > 0]
    nb_errors = sum(nb for nb, _ in errs)
    results.append((idx, key, nb_errors))
    if nb_errors == 0:
      line("└────", f"{tag(idx, key)} ✅", cfg.C_VALUE)
    else:
      detail = ", ".join(f"{nb} {typ} error{'s' if nb > 1 else ''}" for nb, typ in errs)
      line("└────", f"{tag(idx, key)} ❌ {detail}", cfg.C_ERROR)

  if source and source_filter_match_count() == 0:
    warn(f"--source pattern '{source}' matched no file: no check actually inspected anything.")

  nbrError = sum(nb for _, _, nb in results)
  failed = [(idx, key, nb) for idx, key, nb in results if nb > 0]
  line("", bar, cfg.C_MSG)
  line("📋", "guideline summary", cfg.C_MSG)
  for idx, key, nb in results:
    if nb == 0:
      line("  ✅", f"{tag(idx, key)} OK", cfg.C_VALUE)
    else:
      line("  ❌", f"{tag(idx, key)} {nb} error{'s' if nb > 1 else ''}", cfg.C_ERROR)
  if skipped:
    skipped_keys = list(dict.fromkeys(skipped))
    line("  ⏭️", f"skipped: {', '.join(skipped_keys)}", dim)
    line("  💡", f"to run them: act guideline --check {'+'.join(skipped_keys)}  (or --check all)", dim)
  if failed:
    line(
      "💥",
      f"{nbrError} error{'s' if nbrError > 1 else ''} in {len(failed)} check{'s' if len(failed) > 1 else ''}"
      f" out of {len(results)}",
      cfg.C_ERROR,
    )
  else:
    line("🎉", f"all {len(results)} checks passed", cfg.C_VALUE)
  line("", bar, cfg.C_MSG)

  return nbrError


def _check_code_format(
  sources,
  tool_path,
  tool_name,
  check_cmd_fn,
  fix_cmd_fn,
  exceptions,
  details,
  correction,
  source=None,
  dry_run=False,
  fix_stderr_visible=False,
) -> int:
  sources = filterSources(sources, source)
  nbrError = 0
  if tool_path is None:
    warn(f"No correct [[{tool_name}]] tool has been found.")
    return 0
  if dry_run:
    for src in sources:
      if any(s in src for s in exceptions):
        continue
      notif(f"  {check_cmd_fn(tool_path, src)}")
    return 0
  with open(os.devnull, "w") as blackhole:
    for src in sources:
      if any(s in src for s in exceptions):
        continue
      if (
        call(
          check_cmd_fn(tool_path, src),
          shell=True,
          stderr=blackhole,
          stdout=blackhole,
        )
        == 1
      ):
        nbrError += 1
        if correction:
          if fix_stderr_visible:
            call(fix_cmd_fn(tool_path, src), shell=True)
          else:
            call(
              fix_cmd_fn(tool_path, src),
              shell=True,
              stderr=blackhole,
              stdout=blackhole,
            )
          notif(f"[[{src.split('/')[-1]}]] : [[(✓)]]")
        else:
          notif(f"err [[{src}]]")
      else:
        notif_oneline(f"[[{src.split('/')[-1]}]] OK")
  return nbrError


# a file that ruff would reformat: "Would reformat: <path>" (older ruff) or "--> <path>:<line>:<col>"
_RUFF_UNFORMATTED = re.compile(r"^(?:Would reformat: (?P<old>.+)|\s*--> (?P<new>.+?):\d+:\d+)$")


def _chunks(files: list[str], max_chars: int = 8000) -> Iterable[list[str]]:
  """Split the files in lists whose command line stays short (Windows limits it to 32767 characters)."""
  chunk, size = [], 0
  for f in files:
    if chunk and size + len(f) + 1 > max_chars:
      yield chunk
      chunk, size = [], 0
    chunk.append(f)
    size += len(f) + 1
  if chunk:
    yield chunk


def _check_ruff_format(details: bool, correction: bool, dry_run: bool = False, source: str | None = None) -> int:
  """Run `ruff format --check` on all the Python sources and notebooks at once (one process per file is 10 times slower).

  With correction, the files that ruff would reformat are formatted. Returns the number of such files.
  """
  if cfg.ruff is None:
    warn("No correct [[ruff]] tool has been found.")
    return 0
  exceptions = ("/apps/", "/notebooks-archives/", "/generated-files/", "Untitled*.ipynb", "wrappers/pyagrum/cmake")
  files = [f for f in filterSources(srcPyIpynbAgrum(), source) if not any(e in f for e in exceptions)]
  if dry_run:
    for chunk in _chunks(files):
      notif(f"  {cfg.ruff} format --check {' '.join(chunk)}")
    return 0

  unformatted: list[str] = []
  failures = 0  # calls of ruff whose files could not all be checked
  for chunk in _chunks(files):
    res = subprocess_run([cfg.ruff, "format", "--check", *chunk], capture_output=True, text=True)
    if res.returncode not in (0, 1):  # 2: ruff could not read or parse a file
      error(f"ruff format failed: {(res.stderr or res.stdout).strip()}")
      failures += 1
      continue
    found = [
      os.path.normpath(m["old"] or m["new"])
      for line in res.stdout.splitlines()
      if (m := _RUFF_UNFORMATTED.match(line.rstrip()))
    ]
    if res.returncode == 1 and not found:
      error(f"ruff format: unknown output, unformatted files not found in\n{res.stdout}")
      failures += 1
      continue
    unformatted += found

  if correction and unformatted:
    for chunk in _chunks(unformatted):
      subprocess_run([cfg.ruff, "format", *chunk], capture_output=True)
  for f in unformatted:
    notif(f"[[{f.split(os.sep)[-1]}]] : [[(✓)]]" if correction else f"err [[{f}]]")
  if details:
    notif(f"{len(files) - len(unformatted)} of {len(files)} files already formatted")
  return len(unformatted) + failures


def _check_ruff_lint(details: bool, correction: bool, dry_run: bool = False) -> int:
  """Run `ruff check` on the whole repository with the rules and exclusions of ruff.toml.

  With correction, the safe fixes of ruff are applied. Returns the number of remaining violations.
  """
  if cfg.ruff is None:
    warn("No [[ruff]] tool found. Skipping lint check.")
    return 0

  cmd = [cfg.ruff, "check", "--output-format", "concise", "--no-cache"]
  if correction:
    cmd.append("--fix")
  cmd.append(".")

  if dry_run:
    notif("  " + " ".join(cmd))
    return 0

  return _run_report_tool(cmd, lambda line: re.match(r"^\S+:(\d+|cell \d+):", line) is not None, details)


def _run_report_tool(cmd: list[str], is_error: Callable[[str], bool], details: bool) -> int:
  """Run a tool that reports one error per output line; return the number of errors (1 if the tool itself failed)."""
  result = subprocess_run(cmd, check=False, capture_output=True, text=True)
  errors = [line for line in result.stdout.splitlines() if is_error(line)]
  if result.returncode != 0 and not errors:  # crash or invocation error of the tool
    warn(result.stdout + result.stderr)
    return 1

  if details:
    for line in errors:
      notif(f"  err [[{line}]]")
  elif errors:
    notif("  (--verbose for the list of errors)")
  return len(errors)


_TIDY_PROGRESS_RE = re.compile(r"^\[(\d+)/(\d+)\].*? (\S+\.cpp)$")


def _run_tidy_cmd(cmd: str, details: bool) -> tuple[int, dict[str, int]]:
  nbrError = 0
  warnings_by_file: dict[str, int] = {}
  proc = Popen(cmd, shell=True, stdout=PIPE, stderr=STDOUT, text=True)
  for line in proc.stdout:
    line = line.rstrip()
    m_prog = _TIDY_PROGRESS_RE.match(line)
    m_warn = _TIDY_WARNING_RE.match(line)
    if m_prog:
      notif_oneline(f"[[{os.path.basename(m_prog.group(3))}]]")
    elif m_warn:
      nbrError += 1
      if details:
        fname = os.path.basename(m_warn.group(1))
        warnings_by_file[fname] = warnings_by_file.get(fname, 0) + 1
        notif(line)
  proc.wait()
  return nbrError, warnings_by_file


_TIDY_WARNING_RE = re.compile(r"^(.+?):\d+:\d+: warning:")


def _check_clang_tidy(details: bool, correction: bool, dry_run: bool = False) -> int:
  tool = cfg.run_clang_tidy
  if tool is None:
    warn("No [[run-clang-tidy]] tool found. Skipping tidy check.")
    return 0

  build_dir = os.path.join(cfg.buildDir, "aGrUM", cfg.buildPath["Release"])
  if not os.path.isfile(os.path.join(build_dir, "compile_commands.json")):
    warn(f"No [[compile_commands.json]] in {build_dir}. Run 'act lib release aGrUM' first.")
    return 0

  fix_flag = " -fix -format" if correction else ""
  cmd = f"{tool}{fix_flag} -config-file=.clang-tidy-fix -p {build_dir} 'src/agrum/(?!base/external)'"

  if dry_run:
    notif(f"  {cmd}")
    return 0

  nbrError, warnings_by_file = _run_tidy_cmd(cmd, details)

  if details:
    for fname, count in sorted(warnings_by_file.items()):
      notif(f"  err [[{fname}]] ({count} warning{'s' if count > 1 else ''})")
  elif nbrError > 0:
    notif(f"  {nbrError} clang-tidy warning{'s' if nbrError > 1 else ''}")

  return nbrError


def _check_inline_size(details: bool, dry_run: bool = False) -> int:
  tool = cfg.run_clang_tidy
  if tool is None:
    warn("No [[run-clang-tidy]] tool found. Skipping inline check.")
    return 0

  build_dir = os.path.join(cfg.buildDir, "aGrUM", cfg.buildPath["Release"])
  if not os.path.isfile(os.path.join(build_dir, "compile_commands.json")):
    warn(f"No [[compile_commands.json]] in {build_dir}. Run 'act lib release aGrUM' first.")
    return 0

  cmd = f"{tool} -config-file=.clang-tidy-inline -p {build_dir} 'src/agrum/(?!base/external)'"

  if dry_run:
    notif(f"  {cmd}")
    return 0

  nbrError, warnings_by_file = _run_tidy_cmd(cmd, details)

  if details:
    for fname, count in sorted(warnings_by_file.items()):
      notif(f"  err [[{fname}]] ({count} warning{'s' if count > 1 else ''})")
  elif nbrError > 0:
    notif(f"  {nbrError} oversized inline function{'s' if nbrError > 1 else ''}")

  return nbrError


def _check_clang_format(details: bool, correction: bool, dry_run: bool = False, source: str | None = None) -> int:
  return _check_code_format(
    sources=srcAgrum(),
    tool_path=cfg.clangformat,
    tool_name="clang-format",
    check_cmd_fn=lambda t, s: f"{t} {s} | cmp {s} -",
    fix_cmd_fn=lambda t, s: f"{t} -i {s}",
    # .dox files are Doxygen comments holding Markdown (tables, lists, code blocks): clang-format
    # would reflow them as C++ comments and break that Markdown (and the generated ones).
    exceptions={f"{os.sep}external{os.sep}", "Parser", "Scanner", "doctest", ".dox"},
    details=details,
    correction=correction,
    dry_run=dry_run,
    source=source,
    fix_stderr_visible=True,
  )


def _LGPL_MIT_atTop_CPP(filename: str, details: bool, correction: bool) -> int:
  before = licence = code = ""

  state = "before"  # before->inComment->after
  in_error = False

  with open(filename, encoding="UTF8") as origin:
    while line := origin.readline():
      if line.strip() == "":
        if state == "before":
          if before != "":
            before += line
        elif state == "inComment":
          licence += line
        else:
          code += line
        continue

      if state == "before":
        if line.startswith(("%feature", "/*!")):
          state = "after"
          code += line
        elif not line.startswith("/**"):
          if not in_error:
            in_error = True
            if details:
              notif(f"[[{filename}]] lines before the CPP license.")
          before += line
        else:
          licence += line
          state = "inComment"
      elif state == "inComment":
        licence += line
        if line.strip().endswith("*/"):
          state = "after"
      else:  # state == "after"
        code += line

    err = 0
    if licence.strip() != _template_cpp_license.strip():
      err = 1
      res = f"[[{filename:.<80}]] missing up-to-date LGPL+MIT license (1)"
      if correction:
        with open(filename, "w", encoding="UTF8") as dest:
          dest.write(before)
          dest.write(_template_cpp_license)
          dest.write(code)
        res = f"{res} [[(✓)]]"
      if details or correction:
        notif(res)
    elif in_error:
      # the license is not at the top of the file: no automatic correction (what precedes it is code to move below)
      err = 1
      if details or correction:
        notif(f"[[{filename:.<80}]] LGPL+MIT license not at the top of the file")

  return err


def _LGPL_MIT_atTop_py(filename: str, details: bool, correction: bool) -> int:
  # before -> (beforeLicence) -> inComment -> after
  # - before: lines that cannot be moved (shebang, encoding, docstring...), kept above the license
  # - beforeLicence: from the first import above the license to the license, moved below it on correction
  # - inComment: the license itself, closed by its second '####' line
  before = moved = licence = code = ""

  state = "before"
  in_error = False
  with open(filename) as origin:
    while line := origin.readline():
      if state == "before":
        if line.strip() == "":
          if before != "":
            before += line
        elif line.startswith(("import ", "from ")):
          state = "beforeLicence"
          moved += line
          if details:
            notif(f"[[{filename}]] imports before the license.")
        elif line.startswith("#!") and before == "":
          before += line  # a shebang has to stay on the first line
        elif line[0] != "#":
          if not in_error:
            in_error = True
            if details:
              notif(f"[[{filename}]] lines before the license.")
          before += line
        else:
          licence += line
          state = "inComment"
      elif state == "beforeLicence":
        if line.startswith("####"):
          licence += line
          state = "inComment"
        else:
          moved += line
      elif state == "inComment":
        if line.strip() != "" and line[0] != "#":
          state = "after"
          code += line
        else:
          licence += line
          if line.startswith("####") and licence != line:
            state = "after"  # end of the license: comments below belong to the code
      else:  # state == "after"
        code += line

  err = 0
  if not (moved == "" and licence + "\n" == _template_py_license and (code == "" or code.startswith("\n"))):
    err = 1
    res = f"[[{filename:.<80}]] missing up-to-date LGPL+MIT license (2)"
    if correction:
      with open(filename, "w") as dest:
        dest.write(before)
        dest.write(_template_py_license)
        body = [part.strip("\n") for part in (moved, code) if part.strip() != ""]
        if body:
          dest.write("\n\n".join(body) + "\n")
      res = f"{res} [[(✓)]]"
    notif(res)
  elif in_error:
    # the license is not at the top of the file: no automatic correction (what precedes it is code to move below)
    err = 1
    notif(f"[[{filename:.<80}]] LGPL+MIT license not at the top of the file")

  return err


def _LGPL_MIT_atTop_cmake(filename: str, details: bool, correction: bool) -> int:
  licence = code = ""

  state = "before"  # before->inComment->after
  with open(filename) as origin:
    while line := origin.readline():
      if line.strip() == "":
        if state == "before":
          pass
        elif state == "inComment":
          licence += line
        else:
          code += line
        continue

      if state == "before" and line[0] == "#":
        licence += line
        state = "inComment"
      elif state == "inComment":
        if line[0] != "#":
          state = "after"
          code += line
        else:
          licence += line
      else:  # state == "after"
        code += line

  err = 0
  if not (licence.startswith(_template_py_license) and licence[len(_template_py_license) :].strip("\n") == ""):
    err = 1
    res = f"[[{filename:.<80}]] missing up-to-date LGPL+MIT license (3"
    if correction:
      with open(filename, "w") as dest:
        dest.write(_template_py_license)
        dest.write(code)
      res = f"{res} [[(✓)]]"
    notif(res)

  return err


def _check_LGPL_MIT_license_CPP(details: bool, correction: bool, source: str | None = None) -> int:
  nbrError = 0

  exceptions = [
    f"{os.sep}mvsc{os.sep}",
    f"{os.sep}external{os.sep}",
    # the Parser/Scanner generated by CoCo/R (not the substring "Parser": it matches CSVParser, DBRowGeneratorParser)
    f"{os.sep}cocoR{os.sep}",
    "doctest",
  ]
  for gum_file in filterSources(srcAgrum(), source):
    if any(subs in gum_file for subs in exceptions):
      if details:
        notif(f"skip header test for [[{gum_file}]]")
      continue
    nbrError += _LGPL_MIT_atTop_CPP(gum_file, details, correction)
  for gum_file in filterSources(srcGeneratorAgrum(), source):
    if any(subs in gum_file for subs in exceptions):
      if details:
        notif(f"skip header test for [[{gum_file}]]")
      continue
    nbrError += _LGPL_MIT_atTop_CPP(gum_file, details, correction)

  return nbrError


def _check_LGPL_MIT_license_py(details: bool, correction: bool, source: str | None = None) -> int:
  nbrError = 0

  exceptions: list[str] = []  # files under another license (part of their path), none at the moment
  for pygum_file in filterSources(srcPyAgrum(), source):
    if details:
      notif_oneline(f"[[{pygum_file.split('/')[-1]}]]")
    if any(subs in pygum_file for subs in exceptions):
      continue
    nbrError += _LGPL_MIT_atTop_py(pygum_file, details, correction)

  for cmake_file in filterSources(srcCmakeAgrum(), source):
    if details:
      notif_oneline(f"[[{cmake_file.split('/')[-1]}]]")
    nbrError += _LGPL_MIT_atTop_cmake(cmake_file, details, correction)

  return nbrError


def _check_cpp_file_exists(details: bool, correction: bool, source: str | None = None) -> int:
  nbrError = 0

  exceptions = [
    f"{os.sep}mvsc{os.sep}",
    f"{os.sep}signal{os.sep}",
    f"{os.sep}external{os.sep}",
    f"multidim{os.sep}patterns{os.sep}",
    "agrum.h",
    "inline.h",
    "base.h",
    "bn.h",
    "cn.h",
    "id.h",
    "mrf.h",
    f"MN{os.sep}MarkovNet.h",
    f"MN{os.sep}inference{os.sep}ShaferShenoyMNInference.h",
  ]

  for header in filterSources(recglob(f"src{os.sep}agrum", "*.h"), source):
    if any(subs in header for subs in exceptions):
      if details:
        notif(f"skip {header}")
      continue

    subs = header[:-1]
    if subs.endswith("_tpl."):
      continue
    if subs.endswith("_inl."):
      continue
    cppfile = subs + "cpp"
    if not os.path.isfile(cppfile):
      nbrError += 1
      if correction:
        with open(cppfile, "w") as dest:
          dest.write(_template_cpp_license)
          dest.write(f'\n#include "{header[4:]}"\n')
        error("No cpp file for [[" + header + "h]] : [[added]]")
      else:
        error("No cpp file for [[" + header + "h]]")

  return nbrError


def _check_pyrefly(details: bool, correction: bool, dry_run: bool = False) -> int:
  pyrefly_cmd = "pyrefly check"

  if dry_run:
    notif(f"  {pyrefly_cmd} {cfg.pymodulesPath}")
    return 0

  probe = subprocess_run(
    "pyrefly --version",
    shell=True,
    check=False,
    capture_output=True,
  )
  if probe.returncode != 0:
    warn("[[pyrefly]] not installed in current Python environment. Skipping.")
    return 0

  result = subprocess_run(
    f"{pyrefly_cmd} {cfg.pymodulesPath}",
    shell=True,
    check=False,
    capture_output=True,
    text=True,
  )

  nbrError = 0

  # Summary goes to stderr: " INFO N errors (K suppressed)" followed by config notice lines
  match = re.search(r"INFO (\d+) error", result.stderr)
  if match:
    nbrError = int(match.group(1))

  suppressed_match = re.search(r"\((\d+) suppressed\)", result.stderr)
  suppressed = int(suppressed_match.group(1)) if suppressed_match else 0

  if nbrError == 0:
    # suppressed errors are deliberately silenced by ignore comments: only shown on request
    if suppressed and details:
      # pyrefly cannot list the suppressed errors: check again honouring only the (unused) pyright ignore
      # comments, so that the errors silenced by the `type`/`pyrefly` ignore comments are reported
      unsuppressed = subprocess_run(
        f"{pyrefly_cmd} {cfg.pymodulesPath} --enabled-ignores pyright --output-format min-text --summary=none",
        shell=True,
        check=False,
        capture_output=True,
        text=True,
      )
      errors = [
        line.removeprefix("ERROR ")
        for line in unsuppressed.stdout.splitlines() + unsuppressed.stderr.splitlines()
        if line.startswith("ERROR ")
      ]
      # pyrefly counts some suppressed errors twice (e.g. an unknown name in an assignment) but reports them
      # once: the number of distinct errors listed is the meaningful one
      notif(f"    [[{len(errors) or suppressed}]] suppressed")
      for error_line in errors:
        notif(f"      {error_line}")
  elif details:
    for line in result.stdout.splitlines():
      notif(line)

  return nbrError


# --- pureheader check: module-level compiled patterns ---

# Explicit INLINE-keyword body in a declaration header.
_PH_INLINE_BODY_RE = re.compile(r"\bINLINE\b.*\{")

# Method/function body: closing paren followed by optional C++ qualifiers
# (const, volatile, noexcept, noexcept(expr), override, final, -> trailing-return),
# then the opening brace.
_PH_METHOD_BODY_RE = re.compile(
  r"\)"  # closing paren of params
  r"\s*(?:const\s+)?"  # optional const
  r"(?:volatile\s+)?"  # optional volatile
  r"(?:noexcept\s*(?:\([^)]*\))?\s*)?"  # optional noexcept or noexcept(expr)
  r"(?:override\s+)?"  # optional override
  r"(?:final\s+)?"  # optional final
  r"(?:const\s+)?"  # optional trailing const (rare)
  r"(?:->[^{]*)?"  # optional trailing return type  -> T
  r"\{"
)

# Control-flow keywords that open a brace but are not function bodies.
_PH_CONTROL_FLOW_RE = re.compile(r"\b(?:if|for|while|switch|catch|else)\s*\(")

# GUM debug macros: constructor/destructor helpers that open a brace on their line.
_PH_GUM_MACRO_RE = re.compile(r"\b(?:GUM_CONSTRUCTOR|GUM_DESTRUCTOR|GUM_CONS_MOV|GUM_CONS_CPY)\b")

# consteval/constexpr function definition (any body, not just empty) — the C++
# standard requires the full definition to be visible in every TU that evaluates
# it at compile time, so unlike a plain INLINE method it cannot be moved to a
# *_inl.h/*_tpl.h file behind the GUM_NO_INLINE toggle; legitimate in headers.
_PH_CONSTEVAL_RE = re.compile(r"\b(?:consteval|constexpr)\b.*\)\s*[^{]*\{")

# requires-expression (C++20 concepts).
_PH_REQUIRES_RE = re.compile(r"\brequires\b")

# friend declaration or definition — inline friends in template classes are legitimate.
_PH_FRIEND_BODY_RE = re.compile(r"\bfriend\b.*\{")

# Empty-body pattern for multi-line consteval/constexpr continuation.
_PH_EMPTY_BODY_RE = re.compile(r"\{\s*\}$")

# Class/struct/namespace/enum opening — not a method body.
_PH_AGGREGATE_RE = re.compile(r"^(?:class|struct|namespace|enum)\b")

# Lambda: [ captures ]( params ) { — not a method body.
_PH_LAMBDA_RE = re.compile(r"\]\s*\(")

# Virtual base specifier — not a method body.
_PH_VIRTUAL_BASE_RE = re.compile(r"\b(?:public|protected|private)\s+virtual\b")

_PH_SKIP_DIRS = frozenset(
  [
    f"{os.sep}external{os.sep}",
    f"{os.sep}mvsc{os.sep}",
    f"{os.sep}cocoR{os.sep}",
    f"{os.sep}patterns{os.sep}",  # code-pattern fragments included via macros
  ]
)


def _strings_in_annotation(annotation: ast.AST | None):
  """Yield the strings of an annotation, nested ones included (``list["Tensor"]``), but the values of a Literal."""
  if annotation is None:
    return
  if isinstance(annotation, ast.Constant) and isinstance(annotation.value, str):
    yield annotation
  elif not (isinstance(annotation, ast.Subscript) and ast.unparse(annotation.value).split(".")[-1] == "Literal"):
    for child in ast.iter_child_nodes(annotation):
      yield from _strings_in_annotation(child)


def _check_py_annotations(details: bool) -> int:
  """Check the annotations of wrappers/pyagrum/generated-files/*.py: postponed, never quoted.

  Each proxy starts with ``from __future__ import annotations``: before Python 3.14, an annotation is
  otherwise evaluated at import, and a lazy name (``pyagrum.CredalNet``) makes a circular import.
  cmake/passForPyType.py unquotes the string annotations; one left is a C++ spelling not translated
  ("gum::Foo &"), which breaks typing.get_type_hints (sphinx-autodoc-typehints): add a rule there.
  """
  gen_dir = os.path.join("wrappers", "pyagrum", "generated-files")
  files = []
  if os.path.isdir(gen_dir):
    files = sorted(f for f in os.listdir(gen_dir) if f.endswith(".py") and ".backup" not in f)
  if not files:
    warn("No generated SWIG python files in wrappers/pyagrum/generated-files/. Run 'act install pyAgrum' first.")
    return 0

  nbrError = 0
  for filename in files:
    path = os.path.join(gen_dir, filename)
    with open(path, encoding="utf-8") as f:
      tree = ast.parse(f.read(), path)
    if not any(
      isinstance(n, ast.ImportFrom) and n.module == "__future__" and any(a.name == "annotations" for a in n.names)
      for n in tree.body
    ):
      nbrError += 1
      notif(f"  err [[{path}]] no 'from __future__ import annotations' (%pythonbegin of the module .i)")
    for node in ast.walk(tree):
      if not isinstance(node, (ast.FunctionDef, ast.AsyncFunctionDef)):
        continue
      args = node.args
      params = args.posonlyargs + args.args + args.kwonlyargs + [args.vararg, args.kwarg]
      annotations = [a.annotation for a in params if a is not None] + [node.returns]
      for annotation in (s for a in annotations for s in _strings_in_annotation(a)):
        nbrError += 1
        if details:
          notif(f"  err [[{path}:{annotation.lineno}]] {node.name}: quoted annotation {annotation.value!r}")
        else:
          notif(f"  err [[{path}:{annotation.lineno}]]")

  return nbrError


# never imported: only read by mypy
_PYTYPING_SAMPLE = os.path.join("acttools", "pyagrumUserAPITyping.py")


def _check_py_typing(details: bool, dry_run: bool = False) -> int:
  """Check with mypy the typing of the user entry points of the installed pyagrum.

  The sample file uses assert_type on the main entry points (fastBN, loadBN, getPosterior, fastMRF, ...)
  and `# type: ignore[...]` on expected errors (with --warn-unused-ignores). --follow-imports=silent: errors
  inside pyagrum itself are not reported, only the ones of the sample. Skipped if mypy is not installed.
  """
  cmd = [
    sys.executable,
    "-m",
    "mypy",
    "--follow-imports=silent",
    "--warn-unused-ignores",
    "--cache-dir",
    os.path.join(cfg.buildDir, "mypy_cache"),
    _PYTYPING_SAMPLE,
  ]

  if dry_run:
    notif("  " + " ".join(cmd))
    return 0

  if importlib.util.find_spec("mypy") is None:
    warn("[[mypy]] not installed in current Python environment. Skipping.")
    return 0

  return _run_report_tool(cmd, lambda line: ": error:" in line, details)


def _check_pure_headers(details: bool, source: str | None = None) -> int:
  """Check that *.h declaration headers contain no function/method bodies.

  Skips *_tpl.h, *_inl.h, *TestSuite.h, *Inline.h, and directories
  external/, mvsc/, cocoR/, patterns/.

  Flags:
    - INLINE ... {              explicit INLINE-keyword definitions
    - ) [qualifiers] [-> T] {   any function/method body (incl. trailing return type)

  Does NOT flag:
    - friend ... {              inline friends in template classes (legitimate)
    - consteval/constexpr ... {   function definitions (required to live in the header)
    - requires(...) {           C++20 concept constraints
    - GUM_CONSTRUCTOR/DESTRUCTOR/CONS_CPY/CONS_MOV lines
    - class/struct/namespace/enum openings
    - control-flow blocks (if/for/while/switch/catch)
    - lambdas ([captures](...) {)
  """
  nbrError = 0
  for header in filterSources(recglob(f"src{os.sep}agrum", "*.h"), source):
    basename = header.split(os.sep)[-1]
    if basename.endswith(("_tpl.h", "_inl.h", "Inline.h")):
      continue
    if "TestSuite" in basename:
      continue
    if any(exc in header for exc in _PH_SKIP_DIRS):
      continue

    violations: list[tuple[int, str]] = []
    with open(header, encoding="utf-8", errors="replace") as f:
      in_macro = False
      in_code_block = False
      prev_code_line = ""
      for lineno, line in enumerate(f, start=1):
        stripped = line.strip()

        # skip multi-line macro continuations
        if in_macro:
          if not stripped.endswith("\\"):
            in_macro = False
          continue

        # track @code/@endcode Doxygen blocks (may appear in non-comment context)
        if "@code" in stripped:
          in_code_block = True
        if "@endcode" in stripped:
          in_code_block = False
          continue
        if in_code_block:
          continue

        # skip preprocessor directives and comment lines
        if stripped.startswith(("#", "*", "//", "/*")):
          if stripped.startswith("#") and stripped.endswith("\\"):
            in_macro = True
          continue

        # skip C++20 requires-expressions
        if _PH_REQUIRES_RE.search(stripped):
          prev_code_line = stripped
          continue

        # skip consteval/constexpr function definitions (required in headers)
        if _PH_CONSTEVAL_RE.search(stripped):
          prev_code_line = stripped
          continue

        # skip multi-line consteval/constexpr continuation (empty {} on next line)
        if _PH_EMPTY_BODY_RE.search(stripped) and re.search(r"\b(?:consteval|constexpr)\b", prev_code_line):
          prev_code_line = stripped
          continue

        # skip inline friend definitions (legitimate C++ pattern in template classes)
        if _PH_FRIEND_BODY_RE.search(stripped):
          prev_code_line = stripped
          continue

        # --- violation detection ---
        if _PH_INLINE_BODY_RE.search(stripped):
          violations.append((lineno, stripped))

        elif _PH_METHOD_BODY_RE.search(stripped):
          # skip class/struct/namespace/enum openings
          if _PH_AGGREGATE_RE.match(stripped):
            prev_code_line = stripped
            continue
          # skip virtual base class specifiers (class Foo : public virtual Bar {)
          if _PH_VIRTUAL_BASE_RE.search(stripped):
            prev_code_line = stripped
            continue
          # skip control-flow blocks
          if _PH_CONTROL_FLOW_RE.search(stripped):
            prev_code_line = stripped
            continue
          # skip lambdas: [captures](...) {
          if stripped.startswith("[") or _PH_LAMBDA_RE.search(stripped):
            prev_code_line = stripped
            continue
          # skip GUM constructor/destructor macro lines
          if _PH_GUM_MACRO_RE.search(stripped):
            prev_code_line = stripped
            continue
          violations.append((lineno, stripped))

        prev_code_line = stripped

    if violations:
      nbrError += len(violations)
      if details:
        for lineno, text in violations:
          notif(f"  err [[{header}:{lineno}]] {text[:80]}")
      else:
        notif(f"  err [[{header}]] ({len(violations)} violation{'s' if len(violations) > 1 else ''})")

  return nbrError


# --- guards check: the include protection of the headers (CLAUDE.md, "Header file types and include protection")
_GUARDS_PRAGMA_RE = re.compile(r"^#\s*pragma\s+once\s*$", re.MULTILINE)
_GUARDS_IFNDEF_RE = re.compile(r"^#\s*ifndef\s+GUM_\w+", re.MULTILINE)
_GUARDS_END_OF_LICENSE_RE = re.compile(r"^ \*{10,}\*/\s*$")


def _check_include_guards(details: bool, correction: bool, source: str | None = None) -> int:
  """Check the include protection of the headers.

  - ``*TestSuite.h`` (src/testunits), ``*_inl.h`` and ``*_tpl.h`` (src/agrum): ``#pragma once`` (with correction, it is
    inserted after the license header);
  - the other ``*.h`` of src/agrum: a ``#ifndef GUM_..._H`` guard (no correction: the name of the guard is a choice).

  Skips the directories of the pureheader check (external/, mvsc/, cocoR/, patterns/) and the code-pattern fragments
  ``*Pattern*Header.h`` and ``*Pattern*Inline.h``, which are included several times on purpose.
  """
  headers = [
    *filterSources(recglob(f"src{os.sep}agrum", "*.h"), source),
    *filterSources(recglob(f"src{os.sep}testunits", "*TestSuite.h"), source),
  ]
  nbrError = 0
  for header in headers:
    basename = header.split(os.sep)[-1]
    if any(exc in header for exc in _PH_SKIP_DIRS):
      continue
    if "Pattern" in basename and basename.endswith(("Header.h", "Inline.h")):
      continue
    with open(header, encoding="utf-8", errors="replace") as f:
      text = f.read()
    if basename.endswith(("TestSuite.h", "_inl.h", "_tpl.h")):
      if _GUARDS_PRAGMA_RE.search(text):
        continue
      lines = text.splitlines(keepends=True)
      end = next((i for i, line in enumerate(lines) if _GUARDS_END_OF_LICENSE_RE.match(line)), None)
      if correction and end is not None:
        # after the license header and one blank line
        if end + 1 < len(lines) and lines[end + 1].strip() == "":
          lines[end + 2 : end + 2] = ["#pragma once\n"]
        else:
          lines[end + 1 : end + 1] = ["\n", "#pragma once\n"]
        with open(header, "w", encoding="utf-8") as f:
          f.write("".join(lines))
        notif(f"  [[{header}]] #pragma once inserted")
        continue
      nbrError += 1
      notif(f"  err [[{header}]] no #pragma once")
    elif not _GUARDS_IFNDEF_RE.search(text) and not _GUARDS_PRAGMA_RE.search(text):
      nbrError += 1
      notif(f"  err [[{header}]] no #ifndef GUM_..._H guard")
  return nbrError


# --- pygum check: export-tag completeness for every symbol a pyAgrum leaf module's
# SWIG wrap references across a binary boundary (see src/cmake/config.h.in and
# wrappers/pyagrum/CMakeLists.txt for the whole-archive/dllexport design).
#
# Two boundaries are checked:
#   - core <-> leaf: BASE/BN symbols (whole-archived into core _pyagrum, or genuine
#     libagrumBASE/libagrumBN under BUILD_SHARED_LIBS=ON) referenced by ANY leaf wrap
#     must carry their producer tag: GUM_SHARED_PUBLIC (BASE) or GUM_PUBLIC_BN (BN).
#   - leaf <-> libagrum<MOD>: under BUILD_SHARED_LIBS=ON each leaf extension links
#     its own module as a shared library, so the MOD symbols its wrap references
#     must carry GUM_PUBLIC_<MOD>. The legacy PYGUM_PUBLIC tag is reported as wrong.

_PYGUM_SKIP_DIRS = _PH_SKIP_DIRS  # external/, mvsc/, cocoR/, patterns/: vendored or
# generated code, not meant to be auto-tagged by this check.

_PYGUM_LEAF_MODULES = tuple(cfg.pyagrum_leaf_modules)

# Producer tag expected for a symbol declared in src/agrum/<dir>/ (module -> (dir, tag)).
_PYGUM_CORE_MODULES = {"BASE": ("base", "GUM_SHARED_PUBLIC"), "BN": ("BN", "GUM_PUBLIC_BN")}


def _pygum_module_tag(module: str) -> tuple[str, str]:
  """(source dir under src/agrum, expected export tag) for a module."""
  return _PYGUM_CORE_MODULES.get(module, (module, f"GUM_PUBLIC_{module}"))


# Class/struct definition opening its body on the same line, with an optional
# export tag (any *PUBLIC* macro, so that a wrong tag is reported as such) right
# after the keyword -- e.g. "class Foo {" or "struct GUM_PUBLIC_BN Foo : public Bar {".
# Forward declarations ("class Foo;", no "{" on the line) never match, which is
# intentional: only the real definition is a tagging candidate.
_PYGUM_CLASS_DECL_RE = re.compile(r"^\s*(?:class|struct)\s+(?:([A-Z_]*PUBLIC\w*)\s+)?([A-Za-z_]\w*)\b[^;{]*\{")

# GUM_MAKE_ERROR(TYPE, ...) invocation sites: the macro (exceptions.h) always
# expands to "class GUM_SHARED_PUBLIC TYPE : public SUPERCLASS { ... }", so every
# exception class it generates is always tagged -- no need to inspect the expansion.
_PYGUM_MAKE_ERROR_RE = re.compile(r"\bGUM_MAKE_ERROR\(\s*([A-Za-z_]\w*)")

# Bounded explicit instantiation, either the "extern template class ... <T>;" forward
# declaration (header) or the "template class ... <T>;" definition (cpp), tagged or
# not -- e.g. "extern template class GUM_PUBLIC_BN BayesNet< double >;" or
# "template class GUM_SHARED_PUBLIC gum::Set< int >;". This is the ONLY tagging a
# class template ever gets: its generic "template <...> class Foo {" declaration is
# deliberately left untagged (MSVC C4910: dllexport is incompatible with "extern
# template class" on a still-generic declaration, see GUM_NO_EXTERN_TEMPLATE_CLASS in
# config.h.in). A class template without any explicit instantiation is implicitly
# instantiated in every consumer and needs no tag at all.
_PYGUM_EXPLICIT_INST_RE = re.compile(
  r"^\s*(?:extern\s+)?template\s+class\s+(?:([A-Z_]*PUBLIC\w*)\s+)?(?:gum::)?(?:[a-z_]\w*::)*([A-Za-z_]\w*)\s*<"
)

# A gum::[ns::]Name reference in generated SWIG C++ code. Lowercase nested
# namespaces (gum::credal::, gum::learning::) are skipped; only the first
# identifier after them is captured -- good enough to check class-level tagging.
_PYGUM_REF_RE = re.compile(r"\bgum::(?:[a-z_]\w*::)*([A-Za-z_]\w*)")


class _PygumSymbol:
  """Every sighting of one class name in a module's sources."""

  def __init__(self) -> None:
    self.decls: list[tuple[str | None, str, int]] = []  # (tag, file, line) of definitions
    self.insts: list[tuple[str | None, str, int]] = []  # (tag, file, line) of explicit instantiations


def _pygum_declared_symbols(module: str) -> dict[str, _PygumSymbol]:
  """Maps class/struct name -> its definitions and explicit instantiations in
  src/agrum/<module dir>/. Free functions are not tracked: historically resolved by
  hand (a handful of cases), not worth a fragile declaration parser.

  Scans both *.h (definitions, GUM_MAKE_ERROR sites, extern template class) and
  *.cpp (the "template class ..." explicit instantiation definitions).
  """
  src_dir, expected = _pygum_module_tag(module)
  declared: dict[str, _PygumSymbol] = {}
  for mask in ("*.h", "*.cpp"):
    for path in recglob(os.path.join("src", "agrum", src_dir), mask):
      if any(exc in path for exc in _PYGUM_SKIP_DIRS):
        continue
      with open(path, encoding="utf-8", errors="replace") as f:
        for lineno, line in enumerate(f, start=1):
          m = _PYGUM_CLASS_DECL_RE.match(line)
          if m:
            declared.setdefault(m.group(2), _PygumSymbol()).decls.append((m.group(1), path, lineno))
            continue
          m = _PYGUM_MAKE_ERROR_RE.search(line)
          if m:
            declared.setdefault(m.group(1), _PygumSymbol()).decls.append((expected, path, lineno))
            continue
          m = _PYGUM_EXPLICIT_INST_RE.match(line)
          if m:
            declared.setdefault(m.group(2), _PygumSymbol()).insts.append((m.group(1), path, lineno))
  return declared


def _pygum_leaf_references() -> dict[str, dict[str, set[str]]] | None:
  """Maps leaf module (e.g. "MRF") -> {referenced gum::Name -> set of leaf modules},
  read from wrappers/pyagrum/generated-files/<mod>cppPYTHON_wrap.cxx. Returns None if
  none of the generated wrap files exist yet (no prior pyAgrum build/SWIG generation).
  """
  gen_dir = os.path.join("wrappers", "pyagrum", "generated-files")
  refs: dict[str, set[str]] = {}
  found_any = False
  per_module: dict[str, dict[str, set[str]]] = {}
  for mod in _PYGUM_LEAF_MODULES:
    wrap_file = os.path.join(gen_dir, f"{mod.lower()}cppPYTHON_wrap.cxx")
    if not os.path.isfile(wrap_file):
      continue
    found_any = True
    with open(wrap_file, encoding="utf-8", errors="replace") as f:
      content = f.read()
    names = {m.group(1) for m in _PYGUM_REF_RE.finditer(content)}
    per_module[mod] = {name: {mod} for name in names}
    for name in names:
      refs.setdefault(name, set()).add(mod)
  if not found_any:
    return None
  per_module["*"] = refs  # all leaf references, for the core (BASE/BN) boundary
  return per_module


def _pygum_violation(sym: _PygumSymbol, expected: str, lines_of) -> tuple[str | None, str, int, bool] | None:
  """None if sym is correctly exported, else (wrong tag or None, file, line, is_template)."""
  if sym.insts:
    for tag, path, lineno in sym.insts:
      if tag != expected:
        return tag, path, lineno, True
    return None
  for tag, _, _ in sym.decls:
    if tag == expected:
      return None
  tag, path, lineno = sym.decls[0]
  if _pygum_is_template_decl(lines_of(path), lineno):
    return None  # implicitly instantiated in every consumer: nothing to export
  return tag, path, lineno, False


def _pygum_is_template_decl(lines: list[str], lineno: int) -> bool:
  """True if the declaration at 1-based `lineno` is preceded (skipping blank/comment
  lines) by a `template <...>` line. Such a class must never be tagged at its generic
  declaration -- see _PYGUM_EXPLICIT_INST_RE -- only a bounded explicit instantiation
  can carry an export tag for it.
  """
  i = lineno - 2  # 0-based index of the line just above the declaration
  while i >= 0:
    stripped = lines[i].strip()
    if stripped == "" or stripped.startswith(("//", "/*", "*")):
      i -= 1
      continue
    return stripped.startswith("template") and "<" in stripped
  return False


def _check_pygum_export(details: bool, correction: bool) -> int:
  """Check that every class a leaf pyAgrum module's generated SWIG wrap references
  (via gum::Name) across a binary boundary carries its producer's export tag: BASE/BN
  symbols referenced by any leaf (GUM_SHARED_PUBLIC / GUM_PUBLIC_BN), and the leaf's
  own MOD symbols (GUM_PUBLIC_<MOD>, needed under BUILD_SHARED_LIBS=ON where the leaf
  links libagrum<MOD>). An untagged symbol is a latent MSVC (no
  CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS fallback) or -fvisibility=hidden regression that
  MinGW's --export-all-symbols would stay silent about.

  Heuristic, not a full C++ parser (see _pygum_declared_symbols/_PYGUM_REF_RE):
  only class/struct names are checked, single-line declarations only. Requires a
  prior 'act install pyAgrum' (or at least SWIG generation) so the generated wrap
  .cxx files exist -- skipped with a warning otherwise, same as the tidy/inline
  checks skip without compile_commands.json.

  --correction only ever edits a NON-template class's own declaration line (inserting
  or replacing its tag). A class template is never auto-fixed: its explicit
  instantiations have to be tagged by hand (tagging the generic declaration would
  reintroduce MSVC C4910, see _pygum_is_template_decl).
  """
  leaf_refs = _pygum_leaf_references()
  if leaf_refs is None:
    warn("No generated SWIG wrap files in wrappers/pyagrum/generated-files/. Run 'act install pyAgrum' first.")
    return 0

  file_cache: dict[str, list[str]] = {}

  def lines_of(path: str) -> list[str]:
    if path not in file_cache:
      with open(path, encoding="utf-8") as f:
        file_cache[path] = f.readlines()
    return file_cache[path]

  # (module whose sources are scanned, references to check against them)
  scopes = [(core, leaf_refs["*"]) for core in _PYGUM_CORE_MODULES]
  scopes += [(mod, leaf_refs[mod]) for mod in _PYGUM_LEAF_MODULES if mod in leaf_refs]

  violations: list[tuple[str, str, str | None, str, int, bool, list[str]]] = []
  for module, refs in scopes:
    expected = _pygum_module_tag(module)[1]
    declared = _pygum_declared_symbols(module)
    for name, users in refs.items():
      if name not in declared:
        continue
      v = _pygum_violation(declared[name], expected, lines_of)
      if v is not None:
        tag, path, lineno, is_template = v
        violations.append((name, expected, tag, path, lineno, is_template, sorted(users)))
  violations.sort(key=lambda v: (v[3], v[4]))

  for name, expected, tag, path, lineno, is_template, users in violations:
    found = f"tagged {tag}" if tag else "not tagged"
    res = f"  err [[{path}:{lineno}]] gum::{name} used by {'+'.join(m.lower() for m in users)}: {found}, expected {expected}"
    if is_template:
      res = f"{res} [[(template explicit instantiation -- tag it by hand, not auto-fixed)]]"
    elif correction:
      lines = lines_of(path)
      if tag:
        lines[lineno - 1] = re.sub(rf"\b{tag}\b", expected, lines[lineno - 1], count=1)
      else:
        lines[lineno - 1] = re.sub(r"^(\s*)(class|struct)\s+", rf"\1\2 {expected} ", lines[lineno - 1], count=1)
      with open(path, "w", encoding="utf-8") as f:
        f.writelines(lines)
      res = f"{res} [[(✓)]]"
    if details or correction or is_template:
      notif(res)

  return len(violations)


# --- swigrefs check ---
_SWIGREFS_FUNC_RE = re.compile(r"^SWIGINTERN PyObject \*_wrap_(\w+)\(PyObject \*self")
_SWIGREFS_ARG1_RE = re.compile(r"^\s+(.+?) \*arg1 = 0 ;")
_SWIGREFS_RESULT_RE = re.compile(r"^\s+result = \((.+?) \*\)(.*)$")
_SWIGREFS_NEWPTR_RE = re.compile(r"resultobj = SWIG_NewPointerObj\(SWIG_as_voidptr\(result\), \w+, (.+?)\s*\);")
# set by the typemaps SAFE_REFERENCE_RESULT / SAFE_CONST_POINTER_RESULT (wrappers/pyagrum/swigsrc/gum_typemaps.i)
_SWIGREFS_MARKERS = ('"_owner"', "resultobj = swig_obj[0];")
# wrappers returning a pointer obtained from their first argument that is not a reference to an object of it
_SWIGREFS_EXCEPTIONS = {
  # internal accessors to the implementation of a Tensor, not documented
  "MultiDimContainer_content",
  # member of the internal struct returned by mpe(), converted in Python
  "PairMPE_first_get",
}


def _swig_unprotected_references(wrap: Path) -> list[tuple[int, str, str]]:
  """(line, wrapper function, returned type) for each wrapper of `wrap` returning a non-owned proxy of an object
  obtained from its first argument (a reference or a pointer, not a new object) without the protecting typemaps."""
  found: list[tuple[int, str, str]] = []
  # state of the current wrapper function
  func: str | None = None
  start = 0
  arg1: str | None = None
  rtype: str | None = None
  non_owned = False
  protected = False

  def close() -> None:
    if func is not None and rtype is not None and non_owned and not protected:
      found.append((start, func, rtype))

  with open(wrap, encoding="utf-8", errors="replace") as f:
    for lineno, line in enumerate(f, start=1):
      m = _SWIGREFS_FUNC_RE.match(line)
      if m:
        close()
        func, start, arg1, rtype, non_owned, protected = m.group(1), lineno, None, None, False, False
        name = re.sub(r"__SWIG_\d+$", "", func)
        # constructors, clone() (a new object: ownership, not lifetime) and SWIG's own iterator
        if name.startswith(("new_", "SwigPyIterator_")) or name.endswith("_clone") or name in _SWIGREFS_EXCEPTIONS:
          func = None
        continue
      if func is None:
        continue
      if any(marker in line for marker in _SWIGREFS_MARKERS):
        protected = True
      m = _SWIGREFS_ARG1_RE.match(line)
      if m:
        arg1 = m.group(1)
        continue
      m = _SWIGREFS_RESULT_RE.match(line)
      if m and arg1 is not None and rtype is None and "arg1" in m.group(2) and "new " not in m.group(2):
        rtype = m.group(1).strip()
        continue
      if rtype is not None:
        m = _SWIGREFS_NEWPTR_RE.search(line)
        if m and "SWIG_POINTER_OWN" not in m.group(1):
          non_owned = True
  close()
  return found


def _check_swig_references(details: bool) -> int:
  """Check that every object returned by reference by a pyAgrum method keeps its owner alive.

  SWIG wraps a returned reference (or `const` pointer) in a proxy that does not own the C++ object: if nothing keeps
  the owner alive, `gum.BNLearner(f).useScoreBD().learnBN()` or `gum.fastBN("A->B").cpt("B").variable(1)` read a
  destroyed object. The typemaps SAFE_REFERENCE_RESULT / SAFE_CONST_POINTER_RESULT (swigsrc/gum_typemaps.i) return the
  caller itself, or a proxy keeping the caller alive (`_owner`), but only for the types listed there: this check
  reads the generated wrappers (wrappers/pyagrum/generated-files/*PYTHON_wrap.cxx, regenerated by each build of
  pyAgrum) and reports the wrappers returning such a proxy without them. Correction: add the type to the list in
  gum_typemaps.i (by hand). Returns the number of unprotected wrappers.
  """
  gen_dir = Path("wrappers", "pyagrum", "generated-files")
  wraps = sorted(gen_dir.glob("*PYTHON_wrap.cxx"))
  if not wraps:
    warn(f"No generated SWIG wrap files in {gen_dir}/. Run 'act install pyAgrum' first.")
    return 0
  nbr = 0
  for wrap in wraps:
    for lineno, func, rtype in _swig_unprotected_references(wrap):
      nbr += 1
      # always listed (details or not): each one needs a decision in gum_typemaps.i
      notif(f"  err [[{wrap}:{lineno}]] {func} returns a proxy of {rtype} without SAFE_REFERENCE_RESULT({rtype})")
  if details:
    notif(f"  {len(wraps)} generated wrap files read")
  return nbr


def _check_missing_docs(details: bool) -> int:
  return missing_docs(details)


def _check_examples() -> int:
  """Check that every documented member and function of pyAgrum has an example (doc/examples/<page name>.py).

  The pages are found as the documentation build finds them (pyagrum_apiinventory in the Sphinx sources), in the
  imported pyagrum: a documented name that it cannot import is an error (pyagrum older than the sources), unless a
  module out of pyagrum is missing (optional dependency). There is no correction: an example is written by hand. The
  examples themselves are run by ExamplesTestSuite. Returns the number of pages without example and of names that
  cannot be imported.
  """
  doc = Path("wrappers", "pyagrum", "doc")
  sphinx = str(doc / "sphinx")
  if sphinx not in sys.path:
    sys.path.append(sphinx)  # appended: no shadowing of an installed module
  import pyagrum_apiinventory as api  # noqa: PLC0415 (module of the Sphinx sources)

  excluded = {"_build", "site", "Web"}  # outputs of the documentation builds, inside the Sphinx sources
  with warnings.catch_warnings():
    # same filter as conf.py: pyagrum.lib.notebook warns when it is not imported from IPython
    warnings.filterwarnings(
      "ignore", message=r"\s*\*\* pyagrum\.lib\.notebook has to be imported", category=UserWarning
    )
    inventory = api.Inventory(api.scan(doc / "sphinx", lambda rel: rel.split("/")[0] in excluded))
  notif(f"  pages of [[pyagrum {gum.__version__}]] ({Path(gum.__file__).parent})")
  unimportable = 0
  for name in sorted(inventory.unavailable):
    try:
      api.resolve(name)
    except ModuleNotFoundError as e:
      if e.name and e.name.split(".")[0] != "pyagrum":
        warn(f"  [[{name}]] not checked: optional module [[{e.name}]] is missing")
        continue
      unimportable += 1
      notif(f"  err [[{name}]] cannot be imported (pyagrum older than the sources?): {e}")
    except (ImportError, AttributeError) as e:
      unimportable += 1
      notif(f"  err [[{name}]] cannot be imported (pyagrum older than the sources?): {e}")
  examples = {path.stem for path in (doc / "examples").glob("*.py")}
  missing = sorted(set(inventory.pageNames()) - examples)
  # always listed (details or not): each example is written by hand
  for name in missing:
    notif(f"  err [[{doc / 'examples' / name}.py]] missing")
  return len(missing) + unimportable


def get_template_license() -> tuple[str, str]:
  """
  Get the template license for python and c++ files
  """
  current_year = datetime.now().year

  template_license = f"""
  This file is part of the aGrUM/pyAgrum library.

  Copyright (c) 2005-{current_year} by
      - Pierre-Henri WUILLEMIN(_at_LIP6)
      - Christophe GONZALES(_at_AMU)

  The aGrUM/pyAgrum library is free software; you can redistribute it
  and/or modify it under the terms of either :

   - the GNU Lesser General Public License as published by
     the Free Software Foundation, either version 3 of the License,
     or (at your option) any later version,
   - the MIT license (MIT),
   - or both in dual license, as here.

  (see https://agrum.gitlab.io/articles/dual-licenses-lgplv3mit.html)

  This aGrUM/pyAgrum library is distributed in the hope that it will be
  useful, but WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
  INCLUDING BUT NOT LIMITED TO THE WARRANTIES MERCHANTABILITY or FITNESS
  FOR A PARTICULAR PURPOSE  AND NONINFRINGEMENT. IN NO EVENT SHALL THE
  AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
  LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE,
  ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR
  OTHER DEALINGS IN THE SOFTWARE.

  See LICENCES for more details.

  SPDX-FileCopyrightText: Copyright 2005-{current_year}
      - Pierre-Henri WUILLEMIN(_at_LIP6)
      - Christophe GONZALES(_at_AMU)
  SPDX-License-Identifier: LGPL-3.0-or-later OR MIT
  
  Contact  : info_at_agrum_dot_org
  homepage : http://agrum.gitlab.io
  gitlab   : https://gitlab.com/agrumery/agrum
      """
  width = max(len(line.rstrip()) for line in template_license.splitlines())

  template_py_license = "#" * (width + 4) + "\n"
  template_cpp_license = "/" + ("*" * (width + 4)) + "\n"

  for n, l in enumerate(template_license.splitlines()):
    if n == 0 and l.strip() == "":
      continue
    template_py_license += f"# {l.rstrip():{width}} #\n"
    template_cpp_license += f" * {l.rstrip():{width}} *\n"

  template_py_license += "#" * (width + 4) + "\n\n"
  template_cpp_license += " " + "*" * (width + 4) + "/\n\n"

  return template_py_license, template_cpp_license


_template_py_license, _template_cpp_license = get_template_license()
