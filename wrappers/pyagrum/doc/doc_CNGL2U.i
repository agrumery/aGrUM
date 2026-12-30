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







%feature("docstring") gum::credal::CNGL2U
"
Class used for inferences in credal networks with the algorithm GL2U (generalized loopy 2U).

CNGL2U(cn) -> CNGL2U
    Parameters:
      - **cn** (`pyagrum.CredalNet`) -- a Credal network

The credal network is transformed into an equivalent network with binary variables only (see
`pyagrum.CNGL2U.controlledCN` and `pyagrum.CNGL2U.binarizedCN`), on which a loopy propagation is done; ``cn`` is not
changed. The bounds are approximate, even if the graph of ``cn`` has no cycle. A variable with more than two states
needs one propagation per state. Only hard evidence is accepted.

The binary network is exponential in the number of parents of a variable, and in the number of states of a queried
variable: `pyagrum.CNLoopyPropagation` is much faster.

The stopping criteria are those of each propagation. Their default values are the keys of the section ``CNLoopy`` of
`pyagrum.config`, as for `pyagrum.CNLoopyPropagation`; there is no time limit by default.

The credal network is read when the inference is built: after a change of ``cn``, call ``invalidateTensors()``.

An impossible evidence makes ``makeInference()`` raise `pyagrum.IncompatibleEvidence`. As the propagation is
approximate, this may also happen with a possible evidence.

Raises
------
pyagrum.OperationNotAllowed
    If the credal network is not separately specified.
"

%feature("docstring") gum::credal::CNGL2U::controlledCN
"
The credal network with its control nodes, equivalent to the credal network of the inference.

For a variable ``X`` whose credal sets are not all precise, the control node ``X-c`` has one state per vertex of the
credal sets of ``X``. It takes the parents of ``X`` and is its only parent: given a state of ``X-c``, the distribution
of ``X`` is this vertex.

Returns
-------
pyagrum.CredalNet
    a new credal network, built from the credal network of the inference (when the inference was built, or at its
    last ``invalidateTensors``).
"

%feature("docstring") gum::credal::CNGL2U::binarizedCN
"
The binary credal network of the propagation.

A variable ``X`` of ``controlledCN()`` with more than two states is encoded by binary variables, its bits (named
``X-b0``, ``X-b1``...: the index of the state of ``X`` is the sum of ``bit_b * 2**b``). A binary variable is kept as it
is.

Returns
-------
pyagrum.CredalNet
    a new credal network, built from the credal network of the inference (when the inference was built, or at its
    last ``invalidateTensors``).
"

%feature("docstring") gum::credal::CNGL2U::bitPosterior
"
Get the lower and upper bounds of the posterior of a bit of a variable.

Parameters
----------
id : int
    the node id of the variable.
name : str
    the name of the variable.
bit : int
    the bit (0 for the lowest one, see `pyagrum.CNGL2U.binarizedCN`).

Returns
-------
tuple[pyagrum.Tensor, pyagrum.Tensor]
    the lower bounds and the upper bounds of the probability of each value of the bit, over the variable of the
    bit in ``binarizedCN()`` (``X-b0``...); for a binary variable, the bit 0 is the variable itself, as given by
    ``posteriorBounds``.

Raises
------
pyagrum.OperationNotAllowed
    If the results are not up to date (see ``makeInference``).
pyagrum.NotFound
    If the variable does not belong to the credal network.
pyagrum.OutOfBounds
    If the variable has not this bit.
"
