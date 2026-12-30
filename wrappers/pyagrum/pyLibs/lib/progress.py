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

"""
A progress bar without dependency, for a notebook as well as for a terminal.
"""

from __future__ import annotations

import html
import sys

_WIDTH = 30  # number of characters of the bar in text mode


def _inNotebook() -> bool:
  """True if the code runs in a Jupyter kernel (notebook, JupyterLab, nbconvert...)."""
  try:
    from IPython import get_ipython  # pylint: disable=import-outside-toplevel
  except ImportError:
    return False
  shell = get_ipython()
  return shell is not None and hasattr(shell, "kernel")


class ProgressBar:
  """
  A progress bar for the long computations of pyAgrum, without dependency.

  In a notebook, the bar is a single output, updated in place: once the cell has run, the notebook keeps only its
  final state (also in the documentation and when the notebook is printed). In a terminal, the bar is a line of text
  rewritten on the standard error (only its final state if the standard error is not a terminal).

  Parameters
  ----------
  total : int
    the value of a complete progress (100 for a progress given in percent)
  desc : str
    the text shown before the bar

  Examples
  --------
  >>> bar = ProgressBar(100, "learning")
  >>> for i in range(100):
  ...   bar.update()
  >>> bar.close("done")
  """

  def __init__(self, total: int, desc: str = ""):
    if total <= 0:
      raise ValueError(f"the total of a progress bar must be positive (not {total})")
    self._total = total
    self._desc = desc
    self._value = 0
    self._shown = -1  # last percentage shown
    self._closed = False
    self._handle = None
    self._notebook = _inNotebook()
    self._show()

  def percentage(self) -> int:
    """
    Returns
    -------
    int
      the current progress, in percent (between 0 and 100)
    """
    return min(100, max(0, int(100 * self._value / self._total)))

  def update(self, n: int = 1) -> None:
    """
    Adds a step to the progress.

    Parameters
    ----------
    n : int
      the size of the step (1 by default)
    """
    self.set(self._value + n)

  def set(self, value: int) -> None:
    """
    Sets the current progress.

    Parameters
    ----------
    value : int
      the current progress, between 0 and the total of the bar
    """
    self._value = value
    if not self._closed and self.percentage() != self._shown:
      self._show()

  def close(self, message: str | None = None) -> None:
    """
    Completes the bar (100%) and ends it, with an optional message on the next line. Further calls do nothing.

    Parameters
    ----------
    message : str | None
      a text shown below the bar (a result, for instance)
    """
    if self._closed:
      return
    self._value = self._total
    self._show(message, final=True)
    self._closed = True

  def _text(self, message: str | None) -> str:
    p = self.percentage()
    filled = _WIDTH * p // 100
    text = f"{self._desc}: " if self._desc else ""
    text += f"{p:3d}%|{'█' * filled}{' ' * (_WIDTH - filled)}|"
    return text if message is None else f"{text}\n{message}"

  def _html(self, message: str | None) -> str:
    p = self.percentage()
    # print-color-adjust: the background of the bar is printed too
    bar = (
      '<span style="display:inline-block;width:12em;height:0.8em;border:1px solid #999;vertical-align:middle;">'
      f'<span style="display:block;height:100%;width:{p}%;background:#5b8;'
      '-webkit-print-color-adjust:exact;print-color-adjust:exact;"></span></span>'
    )
    desc = f"{html.escape(self._desc)}&nbsp;" if self._desc else ""
    after = "" if message is None else f"<br>{html.escape(message)}"
    return f'<div style="font-family:monospace;">{desc}{bar}&nbsp;{p:3d}%{after}</div>'

  def _show(self, message: str | None = None, final: bool = False) -> None:
    self._shown = self.percentage()
    if self._notebook:
      from IPython.display import display  # pylint: disable=import-outside-toplevel

      bundle = {"text/plain": self._text(message), "text/html": self._html(message)}
      if self._handle is None:
        self._handle = display(bundle, raw=True, display_id=True)
      else:
        self._handle.update(bundle, raw=True)
    elif sys.stderr.isatty():
      sys.stderr.write("\r" + self._text(message) + ("\n" if final else ""))
      sys.stderr.flush()
    elif final:
      sys.stderr.write(self._text(message) + "\n")
      sys.stderr.flush()
