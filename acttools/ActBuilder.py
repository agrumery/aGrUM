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

import multiprocessing
import os
import platform
from subprocess import PIPE, STDOUT, Popen

from .configuration import cfg
from .utils import error, notif, notif_live, warn

_MSVC_FLAGS: dict[str, str] = {
  "mvsc22": '-G "Visual Studio 17 2022" -A x64',
  "mvsc22_32": '-G "Visual Studio 17 2022" -A Win32',
  "mvsc19": '-G "Visual Studio 16 2019" -A x64',
  "mvsc19_32": '-G "Visual Studio 16 2019" -A Win32',
  "mvsc17": '-G "Visual Studio 15 2017 Win64"',
  "mvsc17_32": '-G "Visual Studio 15 2017"',
  "mvsc15": '-G "Visual Studio 14 2015 Win64"',
  "mvsc15_32": '-G "Visual Studio 14 2015"',
  "mingw64": '-G "MinGW Makefiles"',
}


def cmake_compiler_flags(current: dict) -> str:
  """Return the cmake flags for the compiler specified in current."""
  compiler = current["compiler"]
  if compiler in _MSVC_FLAGS:
    return " " + _MSVC_FLAGS[compiler]
  if compiler == "clang":
    base = os.path.join(current["clangpath"], "clang") if current["clangpath"] else "clang"
    return f" -DCMAKE_C_COMPILER={base} -DCMAKE_CXX_COMPILER={base}++"
  # gcc (default)
  base = os.path.join(current["gccpath"], "g") if current["gccpath"] else "g"
  return f" -DCMAKE_C_COMPILER={base}cc -DCMAKE_CXX_COMPILER={base}++"


class ActBuilder:
  def __init__(self, current: dict[str, str | bool]):
    self.current = current

  def warn(self, msg: str) -> None:
    """
    notif a message like : "{BuilderName}:{STARTED|DONE|FAILED|...}" where msg is one of these keywords.
    Parameters
    ----------
    msg : str
      containt {STARTED|DONE|FAILED|...}
    """
    builder_name = self.__class__.__name__[10:]
    if builder_name.startswith("ActBuilder"):  # as it should
      builder_name = builder_name[10:]
    notif(f"{builder_name} ⌛ [[{msg}]]", cfg.prefix_line)

  def run_start(self, subaction: str = ""):
    self.warn(f"{subaction} ⏳                    ")

  def run_done(self, subaction: str = ""):
    self.warn(f"{subaction} ✅                         ")

  def run_failed(self, subaction: str = ""):
    self.warn(f"{subaction} ❌                       ")

  def check_consistency(self):
    raise NotImplementedError()

  def run(self):
    raise NotImplementedError()

  def execFromLine(
    self,
    cmd: str,
    *,
    silent: bool = False,
    checkRC: bool = True,
    bufferized: bool = True,
    live: bool = False,
  ) -> int:
    """Run cmd and notif its output, line by line or, if live, as it comes (progress bars)."""
    if self.current["dry_run"]:
      notif(cmd)
      return 0
    if not bufferized:
      process = Popen(cmd, shell=True)
      return process.wait()

    process = Popen(cmd, shell=True, stdout=PIPE, stderr=STDOUT)

    if live and not silent:
      notif_live(iter(lambda: os.read(process.stdout.fileno(), 4096), b""))
    elif not silent:
      while True:
        line = process.stdout.readline()
        if not line:  # EOF: process has exited and all output has been read
          break
        try:
          response = line.decode().rstrip()
        except UnicodeDecodeError:
          response = line.decode("utf-8", errors="replace").rstrip()
        if response:
          notif(response, cfg.prefix_line)

    process.stdout.close()
    return_code = process.wait()

    if checkRC and return_code > 0:
      error(f"Received error {return_code} with command [[{cmd}]]")
    return return_code

  def check_compiler_and_maker(self) -> bool:
    if platform.system() == "Windows":
      if self.current["compiler"] in ["clang", "gcc"]:
        error(f"{self.current['compiler']} forbidden : clang or gcc only configured for non-windows system.")
        return False
    else:
      if self.current["compiler"] not in ["clang", "gcc"]:
        error(f"{self.current['compiler']} forbidden : only clang or gcc for non-windows system.")
        return False

    if self.current["compiler"] in {"clang", "gcc", "mingw64"}:
      if cfg.make is None:
        error("Make not found")
        return False
    else:
      if cfg.msbuild is None:
        error("MsBuild not found")
        return False

    if self.current["mode"].lower() not in {"release", "debug"}:
      warn(f"Mode [[{self.current['mode']}]] not supported. Using 'release' as default.")
      self.current["mode"] = "Release"
    elif self.current["mode"].lower() == "debug":
      self.current["mode"] = "Debug"
    else:
      self.current["mode"] = "Release"

    self.current["jobs"] = self.check_nbr_of_jobs()
    notif(f"Using [[{self.current['jobs']}]] jobs for building.")

    return True

  def check_nbr_of_jobs(self) -> str:
    """
    Check the number of jobs to run based on the job parameter.
    If error, return a default value based on the number of available processors.
    """
    jobrequest = self.current["jobs"]
    # number of jobs
    nbrProc = multiprocessing.cpu_count()
    if nbrProc == 1:
      return "1"
    else:
      if jobrequest == "except1":
        return str(nbrProc - 1)
      elif jobrequest == "half":
        return str(int(nbrProc / 2))  # >=1
      elif jobrequest == "halfexcept1":
        if nbrProc <= 3:
          return "1"
        else:
          return str(int(nbrProc / 2) - 1)
      elif jobrequest == "all":
        return str(nbrProc)
      else:
        try:
          nbrJob = int(jobrequest)
          nbrJob = max(nbrJob, 1)
          if nbrJob > nbrProc:
            return str(nbrProc)
          else:
            return str(nbrJob)
        except ValueError:
          notif(f"Option '-j {jobrequest}' is invalid. Using '-j halfexcept1'.")
          self.current["jobs"] = "halfexcept1"
          return self.check_nbr_of_jobs()

  def conclude(self, tc: int = 0, tm: int = 0, tp: int = 0):
    MINTIME = 0.01
    if tc < MINTIME and tm < MINTIME and tp < MINTIME:
      warn("No build time to report.")
    else:
      notif("┏─────────┳──────────────┓")
      if tc > MINTIME:
        notif(f"┃ cmake   ┃ ⏱️ [[{tc:8.2f}]]s ┃")
      if tm > MINTIME:
        notif(f"┃ make    ┃ ⏱️ [[{tm:8.2f}]]s ┃")
      if tp > MINTIME:
        notif(f"┃ post    ┃ ⏱️ [[{tp:8.2f}]]s ┃")
      notif("┗─────────┻──────────────┛")

  def conclude_doc(self, html_dir: str, elapsed: float, compilation: float | None = None):
    """
    Print a summary of a documentation build: compilation time (if any), generation time, number of html pages,
    number of files and total size of the generated documentation.

    Parameters
    ----------
    html_dir : str
      The folder containing the generated documentation.
    elapsed : float
      The generation time (in seconds).
    compilation : float | None
      The time (in seconds) of the compilation done before the generation, if any.
    """
    if self.current["dry_run"]:
      return
    if not os.path.isdir(html_dir):
      warn(f"No documentation found in [[{html_dir}]].")
      return

    nb_files = nb_html = size = 0
    for root, _, files in os.walk(html_dir):
      for f in files:
        nb_files += 1
        if f.endswith(".html"):
          nb_html += 1
        size += os.path.getsize(os.path.join(root, f))

    human_size = float(size)
    for unit in ("B", "KB", "MB", "GB"):
      if human_size < 1024 or unit == "GB":
        break
      human_size /= 1024

    notif(f"Documentation in [[{os.path.abspath(html_dir)}]]")
    notif("┏────────────┳──────────────┓")
    if compilation is not None:
      notif(f"┃ compile    ┃ {compilation:11.2f}s ┃")
    notif(f"┃ generation ┃ {elapsed:11.2f}s ┃")
    notif(f"┃ html pages ┃ {nb_html:12d} ┃")
    notif(f"┃ files      ┃ {nb_files:12d} ┃")
    notif(f"┃ total size ┃ {human_size:9.1f} {unit:<2} ┃")
    notif("┗────────────┻──────────────┛")
