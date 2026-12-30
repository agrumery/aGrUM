/****************************************************************************
 *   This file is part of the aGrUM/pyAgrum library.                        *
 *                                                                          *
 *   Copyright (c) 2005-2026 by                                             *
 *       - Pierre-Henri WUILLEMIN(_at_LIP6)                                 *
 *       - Christophe GONZALES(_at_AMU)                                     *
 *                                                                          *
 *   The aGrUM/pyAgrum library is free software; you can redistribute it    *
 *   and/or modify it under the terms of either :                           *
 *                                                                          *
 *    - the GNU Lesser General Public License as published by               *
 *      the Free Software Foundation, either version 3 of the License,      *
 *      or (at your option) any later version,                              *
 *    - the MIT license (MIT),                                              *
 *    - or both in dual license, as here.                                   *
 *                                                                          *
 *   (see https://agrum.gitlab.io/articles/dual-licenses-lgplv3mit.html)    *
 *                                                                          *
 *   This aGrUM/pyAgrum library is distributed in the hope that it will be  *
 *   useful, but WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,          *
 *   INCLUDING BUT NOT LIMITED TO THE WARRANTIES MERCHANTABILITY or FITNESS *
 *   FOR A PARTICULAR PURPOSE  AND NONINFRINGEMENT. IN NO EVENT SHALL THE   *
 *   AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER *
 *   LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE,        *
 *   ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR  *
 *   OTHER DEALINGS IN THE SOFTWARE.                                        *
 *                                                                          *
 *   See LICENCES for more details.                                         *
 *                                                                          *
 *   SPDX-FileCopyrightText: Copyright 2005-2026                            *
 *       - Pierre-Henri WUILLEMIN(_at_LIP6)                                 *
 *       - Christophe GONZALES(_at_AMU)                                     *
 *   SPDX-License-Identifier: LGPL-3.0-or-later OR MIT                      *
 *                                                                          *
 *   Contact  : info_at_agrum_dot_org                                       *
 *   homepage : http://agrum.gitlab.io                                      *
 *   gitlab   : https://gitlab.com/agrumery/agrum                           *
 *                                                                          *
 ****************************************************************************/




%module(package="pyagrum.markov_random_field", docstring="pyagrum.markov_random_field module") mrfcpp

// the annotations of the %pythoncode functions use typing: SWIG >= 4.4 imports it in the proxy, SWIG 4.3 does not
// postponed annotations (else evaluated at import before Python 3.14, never quoted), aliased: no public name
%pythonbegin %{
from __future__ import annotations as _annotations

import typing

from pyagrum.deprecated import deprecated_arg as _deprecated_arg
%}

// %import only carries typemap/type declarations into this module's own
// generated .cxx, not raw %{ %} code blocks -- PyAgrumHelper and the
// PyAgrumSetOf*/PyAgrumList*/... sentinel typedefs (used by typemaps
// declared in pyagrum.i) must be re-declared here too.
%{
#include "extensions/helpers.h"
#include "extensions/pyagrumSentinelTypes.h"
#include "extensions/pyagrumExceptionHandling.h"
#include "extensions/PythonLoadListener.h"
%}

%import "pyagrum.i"

/////////////////////////////////
/////// MRF submodule ///////////
/////////////////////////////////
%include "markovRandomField.i"
%include "MRFinference.i"

/* extraction of the API for all wrappers */
%include "aGrUM_wrap_MRF.i"
// after_templates MUST come after aGrUM_wrap_MRF.i: %extend on template
// specializations (gum::MarkovRandomField<double>) requires prior %template.
%include "markovRandomField_after_templates.i"

%include "gum_functions_MRF.i"
