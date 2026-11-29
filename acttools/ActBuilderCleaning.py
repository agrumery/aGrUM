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

import errno
import glob
import os
import shutil
import time

from .ActBuilder import ActBuilder, warn
from .configuration import cfg
from .utils import notif


class ActBuilderCleaning(ActBuilder):
  def __init__(self, current: dict[str, str | bool]):
    super().__init__(current)

  def check_consistency(self):
    return True

  def _rmtree_or_empty(self, path: str) -> None:
    try:
      shutil.rmtree(path)
    except OSError as e:
      if e.errno != errno.EBUSY:
        raise
      # path is an active mount point (e.g. a Docker bind mount) -- the directory
      # itself can never be rmdir'd from inside its own mount namespace; clear its
      # contents instead.
      for entry in os.scandir(path):
        if entry.is_dir(follow_symlinks=False):
          shutil.rmtree(entry.path)
        else:
          os.remove(entry.path)

  def rectouch(self, suf: str) -> int:
    n = 0
    now = time.time()
    for fichier in glob.glob(os.path.join(".", "**", f"*.{suf}"), recursive=True):
      if not self.current["dry_run"]:
        os.utime(fichier, (now, now))
      notif(f"  + touched : {fichier}")
      n += 1
    return n

  def build(self) -> bool:
    ops = 0
    self.run_start()
    # for all files beginning with cmake-build or build-conda
    for pattern in ("cmake-build-*", "build-conda*"):
      for fichier in glob.glob(os.path.join(".", pattern)):
        if os.path.isdir(fichier):
          notif(f"Removing {fichier}")
          if not self.current["dry_run"]:
            self._rmtree_or_empty(fichier)
          ops += 1
    if os.path.isdir(cfg.buildDir):
      notif(f"Removing {cfg.buildDir}")
      if not self.current["dry_run"]:
        self._rmtree_or_empty(cfg.buildDir)
      ops += 1
    if self.current["action"] == "purge":
      self.run_start("purging atg files")
      ops += self.rectouch("atg")
      self.run_start("purging swig-generated files")
      ops += self.rectouch("i")

    if ops > 0:
      self.run_done(f"{ops} files/folders cleaned")
    else:
      warn("nothing to do")
      self.run_failed()
    # find all atg files and touch them

    return True
