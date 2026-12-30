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




%module(package="pyagrum", docstring="pyagrum module", directors="1") pyagrumcpp

// the annotations of the %pythoncode functions use typing: SWIG >= 4.4 imports it in the proxy, SWIG 4.3 does not
// postponed annotations (else evaluated at import before Python 3.14, never quoted), aliased: no public name
%pythonbegin %{
from __future__ import annotations as _annotations

import typing

from pyagrum.deprecated import deprecated_arg as _deprecated_arg
%}

/////////////////////////////////
/////// Documentation ///////////
/////////////////////////////////
%include "docs.i"

// 302 : Identifier 'name' redefined (ignored).
// 315 : Nothing known about 'identifier'.
// 317 : Specialization of non-template
// 320 : Explicit template instantiation ignored.
// 325 : Nested class not currently supported (Database ignored)
// 327 : extern template effectively ignored
// 401 : not wrapped class
// 503 : DAG is not a correct name (still correctly wrapped ... ???)
// 509 : Overloaded method effectively ignore
#pragma SWIG nowarn=302,315,317,320,325,327,401,503,509

// ignore constexpr constructor redefinition
%ignorewarn("302") SetIteratorSafe;
%ignorewarn("302") SetIterator;
%ignorewarn("302") ListIteratorSafe;
%ignorewarn("302") ListIterator;
%ignorewarn("302") ListConstIteratorSafe;
%ignorewarn("302") ListConstIterator;

%feature("python:annotations", "c");  // Turn on function annotations and variable annotations globally
%feature("python:annotations:novar"); // Turn off variable annotations globally

/////////////////////////////////
/////// STL + numpy setup ///////
/////////////////////////////////
%include "std_vector.i"
%include "std_string.i"
%include "std_string_view.i"
%include "std_pair.i"
%{
#include "extensions/helpers.h"

/* numpy import helper: import_array1 must live in an int-returning function.
   Older SWIG inlines %init code directly into PyObject* PyInit_*(), which
   would make "return -1" a type error.  The wrapper below fixes that. */
static int _pyagrum_import_numpy(void) {
    import_array1(-1);
    return 0;
}
%}

%init %{
  _pyagrum_import_numpy();
%}

/////////////////////////////////
/////// Pythonification /////////
/////////////////////////////////
%include "exceptions.i"
%include "pythonize.i"
%include "gum_typemaps.i"


/////////////////////////////////
/////// BASE submodule //////////
/////////////////////////////////
%include "pgm.i"

%include "variables.i"
%include "instantiation.i"

%pythoncode %{ import numpy %}
%include "tensor.i"
%include "approximationScheme.i"

%include "graphs.i"
%include "graphAlgorithms.i"
%include "fastSyntax.i"

/* %rename of the configuration: before the declaration of its class */
%include "configurationPython.i"
/* documentation of the options of the toDot() */
%include "dotPython.i"

/* extraction of the API for all wrappers */
%include "aGrUM_wrap_BASE.i"

%include "gum_functions_BASE.i"

/////////////////////////////////
/////// BN submodule ////////////
/////////////////////////////////

%{
#include "extensions/PythonBNListener.h"
#include "extensions/PythonMRFListener.h"
#include "extensions/PythonLoadListener.h"
#include "extensions/PythonApproximationListener.h"
#include "extensions/PythonDatabaseGeneratorListener.h"
%}

%include "extensions/PythonBNListener.h"
%include "extensions/PythonMRFListener.h"
// internal copy (std::vector of listeners), not for Python
%ignore PythonLoadListener::PythonLoadListener(const PythonLoadListener&);
%include "extensions/PythonLoadListener.h"
%pythoncode %{
_PythonLoadListener_swiginit = PythonLoadListener.__init__


def _PythonLoadListener_init(self, *args):
  # the loading functions create their PythonLoadListener in C++: only a creation from Python warns
  import warnings

  warnings.warn(
    "PythonLoadListener is deprecated after 3.4.0 (an internal helper of pyAgrum): give the functions to the loading "
    "functions instead",
    DeprecationWarning,
    stacklevel=2,
  )
  _PythonLoadListener_swiginit(self, *args)


_PythonLoadListener_init.__doc__ = _PythonLoadListener_swiginit.__doc__
PythonLoadListener.__init__ = _PythonLoadListener_init
%}
%include "extensions/PythonApproximationListener.h"
%pythoncode %{
_PythonApproximationListener_swiginit = PythonApproximationListener.__init__


def _PythonApproximationListener_init(self, algo):
  # an approximation algorithm (inference, learner, distance...) is given as it is
  if hasattr(algo, "_asIApproximationSchemeConfiguration"):
    algo = algo._asIApproximationSchemeConfiguration()
  _PythonApproximationListener_swiginit(self, algo)


_PythonApproximationListener_init.__doc__ = _PythonApproximationListener_swiginit.__doc__
PythonApproximationListener.__init__ = _PythonApproximationListener_init
%}
%include "extensions/PythonDatabaseGeneratorListener.h"

// before bayesnet.i: its %ignore of MarkovBlanket::nodes would also remove this %extend
ADD_NODES_METHODS_TO_GRAPHCLASS(gum::MarkovBlanket);
ADD_DI_METHOD_TO_GRAPHCLASS(gum::MarkovBlanket);
%extend gum::MarkovBlanket {
  gum::NodeSet parents(std::string_view name) const { return self->parents(name); }
  gum::NodeSet children(std::string_view name) const { return self->children(name); }
}
// the names of the nodes of a Markov blanket: those of its DAG (the names of the variables of the model)
ADD_NODE_NAME_CONVERSIONS_FROM(gum::MarkovBlanket, self->dag())
%ignore gum::MarkovBlanket::arcs const;
%ignore gum::MarkovBlanket::parents const;
%ignore gum::MarkovBlanket::children const;

%include "bayesnet.i"
%include "inference.i"
%include "bndistance.i"
%include "structuralMetrics.i"
%include "BNDatabaseGenerator.i"

%include "learning.i"

/* extraction of the API for all wrappers */
%include "aGrUM_wrap_BN.i"

%include "gum_functions_BN.i"
