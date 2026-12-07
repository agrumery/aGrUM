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

import unittest
import warnings

from .pyAgrumTestSuite import addTests, pyAgrumTestCase

# a deprecation warning attributed to another file (as with a wrong stacklevel in pyAgrum)
_ELSEWHERE = compile(
  "import warnings\nwarnings.warn('deprecated elsewhere', DeprecationWarning)", "elsewhere.py", "exec"
)


class PyAgrumTestCaseTestCase(pyAgrumTestCase):
  """the checks added by pyAgrumTestCase to assertWarns and assertWarnsRegex"""

  def testDeprecationAtTheCaller(self):
    with self.assertWarns(DeprecationWarning):
      warnings.warn("deprecated here", DeprecationWarning)

  def testDeprecationElsewhereFails(self):
    with self.assertRaises(AssertionError), self.assertWarns(DeprecationWarning):
      exec(_ELSEWHERE)

  def testSecondDeprecationElsewhereFails(self):
    with self.assertRaises(AssertionError), self.assertWarns(DeprecationWarning):
      warnings.warn("deprecated here", DeprecationWarning)
      exec(_ELSEWHERE)

  def testDeprecationElsewhereUnderAnotherCategoryFails(self):
    with self.assertRaises(AssertionError), self.assertWarnsRegex(UserWarning, "user"):
      warnings.warn("user", UserWarning)
      exec(_ELSEWHERE)

  def testCallableFormRefused(self):
    called = []
    with self.assertRaises(TypeError):
      self.assertWarns(DeprecationWarning, called.append, 1)
    with self.assertRaises(TypeError):
      self.assertWarnsRegex(DeprecationWarning, "x", called.append, 1)
    self.assertEqual(called, [])


ts = unittest.TestSuite()
addTests(ts, PyAgrumTestCaseTestCase)
