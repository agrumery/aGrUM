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
import inspect
import logging
import os
import sys
import sysconfig
import tempfile
import unittest

from numpy import ndarray


def addTests(ts, cl):
  """
  adding test methods (which names begin by 'test')of class cl in testsuite ts

  Parameters
  ----------
  ts
    the test suite
  cl
    the test class t odd
  """
  for met, _ in inspect.getmembers(cl):
    if met[0:4] == "test":
      ts.addTest(cl(met))


class _DeprecationsAtCaller:
  """an assertWarns context: every DeprecationWarning caught must designate the file of the test (a deprecation
  warning attributed to pyAgrum, without or with a wrong stacklevel, is hidden by Python, even in a notebook)"""

  def __init__(self, test, context, filename):
    self._test = test
    self._context = context
    self._filename = filename

  def __enter__(self):
    return self._context.__enter__()

  def __exit__(self, exc_type, exc_value, tb):
    result = self._context.__exit__(exc_type, exc_value, tb)
    if exc_type is None:
      for w in self._context.warnings:  # all the warnings caught, whatever the category expected
        if issubclass(w.category, DeprecationWarning) and not _isThirdParty(w.filename):
          self._test.assertEqual(
            w.filename, self._filename, f"the DeprecationWarning '{w.message}' does not designate the call of the user"
          )
    return result


def _isThirdParty(filename: str) -> bool:
  """True if the file belongs to an installed package other than pyagrum (numpy, pandas, sklearn...): its
  DeprecationWarnings depend on its version and are not checked"""
  import pyagrum

  path = os.path.realpath(filename)
  if path.startswith(os.path.realpath(os.path.dirname(pyagrum.__file__)) + os.sep):
    return False
  libs = {os.path.realpath(sysconfig.get_paths()[k]) for k in ("purelib", "platlib")}
  return any(path.startswith(lib + os.sep) for lib in libs)


class pyAgrumTestCase(unittest.TestCase):
  def __init__(self, *args, **kwargs):
    super().__init__(*args, **kwargs)
    self.log = logging.getLogger("pyAgrum")
    self.nbLoopForApproximatedTest = 10

  @staticmethod
  def _contextFormOnly(args):
    # in the callable form, unittest calls pyAgrum: the file of the test cannot be checked
    if args:
      raise TypeError("pyAgrumTestCase: use assertWarns and assertWarnsRegex as context managers (with ...)")

  def assertWarns(self, expected_warning, *args, **kwargs):
    self._contextFormOnly(args)
    context = super().assertWarns(expected_warning, **kwargs)
    return _DeprecationsAtCaller(self, context, sys._getframe(1).f_code.co_filename)

  def assertWarnsRegex(self, expected_warning, expected_regex, *args, **kwargs):
    self._contextFormOnly(args)
    context = super().assertWarnsRegex(expected_warning, expected_regex, **kwargs)
    return _DeprecationsAtCaller(self, context, sys._getframe(1).f_code.co_filename)

  @staticmethod
  def agrumSrcDir(s: str) -> str:
    return f"{os.path.dirname(__file__)}/resources/{s}"

  @contextlib.contextmanager
  def assertLeavesNoTemporaryFile(self):
    """the with block creates its temporary files (tempfile) in a fresh folder, which it must leave empty"""
    with tempfile.TemporaryDirectory() as folder:
      saved = tempfile.tempdir
      tempfile.tempdir = folder
      try:
        yield
      finally:
        tempfile.tempdir = saved
      self.assertEqual(os.listdir(folder), [])

  def assertListsAlmostEqual(self, seq1, seq2, places=7, delta=None):
    sequence = (tuple, list, ndarray)
    if len(seq1) != len(seq2):
      raise AssertionError(f"{seq1} != {seq2}")
    for i, j in zip(seq1, seq2):
      if isinstance(i, sequence) and isinstance(j, sequence):
        self.assertListsAlmostEqual(i, j, delta)
      else:
        if delta is None:
          self.assertAlmostEqual(i, j, places=places)
        else:
          self.assertAlmostEqual(i, j, delta=delta)
