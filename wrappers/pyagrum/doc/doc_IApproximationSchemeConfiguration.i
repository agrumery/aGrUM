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







%feature("docstring") gum::IApproximationSchemeConfiguration::burnIn
"
Returns
-------
int
    the number of steps of the chain done before the sampling: no stopping criterion is checked during the burn-in,
    and neither its steps nor its time are counted
"

%feature("docstring") gum::IApproximationSchemeConfiguration::currentTime
"
Returns
-------
float
    get the current running time in second (float)
"

%feature("docstring") gum::IApproximationSchemeConfiguration::epsilon
"
Returns
-------
float
    the value of epsilon
"

%feature("docstring") gum::IApproximationSchemeConfiguration::history
"
The error at the start of each period of the last run: one value every ``periodSize()`` iterations, recorded
only when the verbosity is enabled (see ``setVerbosity()``).

Returns
-------
tuple[float, ...]
    the error at the start of each period

Raises
------
pyagrum.OperationNotAllowed
    If the scheme did not performed or if verbosity is set to false
"

%feature("docstring") gum::IApproximationSchemeConfiguration::maxIter
"
Returns
-------
int
    the criterion on number of iterations
"

%feature("docstring") gum::IApproximationSchemeConfiguration::maxTime
"
Returns
-------
float
    the timeout(in seconds)
"

%feature("docstring") gum::IApproximationSchemeConfiguration::messageApproximationScheme
"
Returns
-------
str
    the approximation scheme message
"

%feature("docstring") gum::IApproximationSchemeConfiguration::minEpsilonRate
"
Returns
-------
float
    the value of the minimal epsilon rate
"

%feature("docstring") gum::IApproximationSchemeConfiguration::nbrIterations
"
Returns
-------
int
    the number of iterations
"

%feature("docstring") gum::IApproximationSchemeConfiguration::periodSize
"
Returns
-------
int
    the number of iterations between two checks of the stopping criteria (and between two values of
    ``history()``)
"

%feature("docstring") gum::IApproximationSchemeConfiguration::setBurnIn
"
Parameters
----------
b : int
    the number of steps of the chain done before the sampling: no stopping criterion is checked during the burn-in,
    and neither its steps nor its time are counted
"

%feature("docstring") gum::IApproximationSchemeConfiguration::setEpsilon
"
Parameters
----------
eps : float
    the epsilon we want to use

Raises
------
pyagrum.OutOfBounds
    If eps<0
"


%feature("docstring") gum::IApproximationSchemeConfiguration::setMaxIter
"
Parameters
----------
max : int
    the maximum number of iteration

Raises
------
pyagrum.OutOfBounds
    If max <= 1
"

%feature("docstring") gum::IApproximationSchemeConfiguration::setMaxTime
"
Parameters
----------
timeout : float
    stopping criterion on timeout (in seconds)

Raises
------
pyagrum.OutOfBounds
    If timeout<=0.0
"

%feature("docstring") gum::IApproximationSchemeConfiguration::setMinEpsilonRate
"
Parameters
----------
rate : float
    the minimal epsilon rate
"

%feature("docstring") gum::IApproximationSchemeConfiguration::setPeriodSize
"
Parameters
----------
p : int
    the number of iterations between two checks of the stopping criteria (and between two values of
    ``history()``)

Raises
------
pyagrum.OutOfBounds
    If p<1
"


%feature("docstring") gum::IApproximationSchemeConfiguration::setVerbosity
"
Parameters
----------
v : bool
        if True, the error at the start of each period is recorded (see ``history()``)
"

%feature("docstring") gum::IApproximationSchemeConfiguration::verbosity
"
Returns
-------
bool
    True if the verbosity is enabled
"

%feature("docstring") gum::IApproximationSchemeConfiguration::disableEpsilon
"
Disable epsilon as a stopping criterion.
"

%feature("docstring") gum::IApproximationSchemeConfiguration::enableEpsilon
"
Enable epsilon as a stopping criterion.
"

%feature("docstring") gum::IApproximationSchemeConfiguration::isEnabledEpsilon
"
Returns
-------
bool
  True if epsilon is used as a stopping criterion.
"

%feature("docstring") gum::IApproximationSchemeConfiguration::disableMinEpsilonRate
"
Disable a min epsilon rate as a stopping criterion.
"

%feature("docstring") gum::IApproximationSchemeConfiguration::enableMinEpsilonRate
"
Enable a min epsilon rate as a stopping criterion.
"

%feature("docstring") gum::IApproximationSchemeConfiguration::isEnabledMinEpsilonRate
"
Returns
-------
bool
  True if epsilon rate is used as a stopping criterion
"

%feature("docstring") gum::IApproximationSchemeConfiguration::disableMaxIter
"
Disable max iterations as a stopping criterion.
"

%feature("docstring") gum::IApproximationSchemeConfiguration::enableMaxIter
"
Enable max iterations as a stopping criterion.
"

%feature("docstring") gum::IApproximationSchemeConfiguration::isEnabledMaxIter
"
Returns
-------
bool
  True if max iterations is used as a stopping criterion
"

%feature("docstring") gum::IApproximationSchemeConfiguration::disableMaxTime
"
Disable max time as a stopping criterion.
"

%feature("docstring") gum::IApproximationSchemeConfiguration::enableMaxTime
"
Enable max time as a stopping criterion.
"

%feature("docstring") gum::IApproximationSchemeConfiguration::isEnabledMaxTime
"
Returns
-------
bool
  True if max time is used as a stopping criterion
"
