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
Deprecated for older pyAgrum
"""
from __future__ import annotations

import warnings
import functools


def deprecated_arg(newA: str, oldA: str, version: str):
  """
  Decorator of a function whose argument ``oldA`` is renamed ``newA``: the keyword argument ``oldA`` is still accepted,
  with a `DeprecationWarning` (ignored if ``newA`` is given too).

  Example
  -------
  @deprecated_arg(newA="x", oldA="old_x", version="3.5.1")
  def f(x: int):
    return 2 * x

  Parameters
  ----------
  newA : str
    the new name of the argument
  oldA : str
    the old name of the argument
  version : str
    the last tag without the deprecation (``deprecated after <version>``)
  """

  def deco(f):
    @functools.wraps(f)
    def wrapper(*args, **kwargs):
      if oldA in kwargs:
        old = kwargs.pop(oldA)
        if newA in kwargs:
          msg = f"argument '{oldA}' of {f.__name__} is deprecated after {version} and ignored, '{newA}' is used"
        else:
          msg = f"argument '{oldA}' of {f.__name__} is deprecated after {version}, use '{newA}' instead"
          kwargs[newA] = old
        warnings.warn(msg, DeprecationWarning, stacklevel=2)
      return f(*args, **kwargs)

    return wrapper

  return deco
