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

import contextlib
import importlib.util
import io
import os
import tempfile
import unittest
from unittest import mock

import pyagrum as gum
import pyagrum.lib.progress as progress
from pyagrum.lib.progress import ProgressBar

from .pyAgrumTestSuite import addTests, pyAgrumTestCase


class _Terminal(io.StringIO):
  """A standard error that is a terminal."""

  def isatty(self):
    return True


class ProgressBarTestCase(pyAgrumTestCase):
  def testTotalMustBePositive(self):
    with self.assertRaises(ValueError):
      ProgressBar(0)

  def testPercentage(self):
    with contextlib.redirect_stderr(io.StringIO()):
      bar = ProgressBar(200, "x")
      bar.update(50)
      self.assertEqual(bar.percentage(), 25)
      bar.set(150)
      self.assertEqual(bar.percentage(), 75)
      bar.set(1000)  # beyond the total
      self.assertEqual(bar.percentage(), 100)

  def testNotATerminalShowsOnlyTheFinalState(self):
    err = io.StringIO()
    with contextlib.redirect_stderr(err):
      bar = ProgressBar(1000, "data.csv")
      for _ in range(1000):
        bar.update()
      bar.close("done")
      bar.close("again")  # does nothing
    self.assertEqual(err.getvalue(), f"data.csv: 100%|{'█' * 30}|\ndone\n")

  def testTerminalRewritesTheLineOnlyWhenThePercentageChanges(self):
    err = _Terminal()
    with contextlib.redirect_stderr(err):
      bar = ProgressBar(1000, "data.csv")
      for _ in range(1000):
        bar.update()
      bar.close()
    text = err.getvalue()
    self.assertEqual(text.count("\r"), 102)  # 0%, 1%, ..., 100%, then the final line (with its end of line)
    self.assertTrue(text.endswith(f"\rdata.csv: 100%|{'█' * 30}|\n"))

  @unittest.skipUnless(importlib.util.find_spec("IPython"), "IPython is not installed")
  def testNotebookKeepsASingleOutputUpdatedInPlace(self):
    handle = mock.Mock()
    with (
      mock.patch.object(progress, "_inNotebook", return_value=True),
      mock.patch("IPython.display.display", return_value=handle) as display,
    ):
      bar = ProgressBar(1000, "<data>")
      for _ in range(1000):
        bar.update()
      bar.close("done")
    display.assert_called_once()
    self.assertEqual(handle.update.call_count, 101)  # 1%, ..., 100%, then the final state with its message
    bundle = handle.update.call_args.args[0]
    self.assertEqual(bundle["text/plain"], f"<data>: 100%|{'█' * 30}|\ndone")
    self.assertIn("&lt;data&gt;", bundle["text/html"])  # escaped
    self.assertIn("100%", bundle["text/html"])

  def testGenerateSampleShowsItsProgress(self):
    bn = gum.fastBN("A->B->C")
    err = io.StringIO()
    with tempfile.TemporaryDirectory() as tmp, contextlib.redirect_stderr(err):
      ll = gum.generateSample(bn, 100, os.path.join(tmp, "sample.csv"), show_progress=True)
    self.assertIn("100%", err.getvalue())
    self.assertIn(f"Log2-Likelihood : {ll}", err.getvalue())


ts = unittest.TestSuite()
addTests(ts, ProgressBarTestCase)
