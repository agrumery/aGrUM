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

// the static constructors of CredalNet from a Bayes net, wrapped by credalNetFromBN (keyword-only arguments)
%pythoncode %{
def credalNetFromBN(bn: pyagrum.BayesNet, *, margin: float | None = None,
                    contamination: float | None = None) -> CredalNet:
  """
  Create a credal network around a Bayes net: each probability of its CPTs becomes an interval, with a margin or by
  contamination. Exactly one of ``margin`` and ``contamination`` must be given.

  With ``margin`` = :math:`\\delta`, each probability :math:`p` becomes :math:`[\\max(0, p - \\delta), \\min(1, p +
  \\delta)]`: each probability is known up to :math:`\\delta`.

  With ``contamination`` = :math:`\\varepsilon`, each distribution :math:`P` becomes the set of the
  :math:`(1 - \\varepsilon) P + \\varepsilon Q` for any distribution :math:`Q`, i.e. each probability :math:`p` becomes
  :math:`[(1 - \\varepsilon) p, (1 - \\varepsilon) p + \\varepsilon]`: the Bayes net is wrong with probability
  :math:`\\varepsilon`.

  The credal sets are computed: the credal network is ready for the inferences. Its `pyagrum.CredalNet.srcBN` is ``bn``.

  Parameters
  ----------
  bn : pyagrum.BayesNet
      the Bayes net
  margin : float
      the margin :math:`\\delta` around each probability, in [0, 1]
  contamination : float
      the contamination :math:`\\varepsilon`, in [0, 1]

  Returns
  -------
  pyagrum.CredalNet
      the credal network

  Raises
  ------
  TypeError
      If neither or both of ``margin`` and ``contamination`` are given.
  pyagrum.InvalidArgument
      If the margin or the contamination is not in [0, 1].
  """
  if (margin is None) == (contamination is None):
    raise TypeError("credalNetFromBN: exactly one of margin and contamination must be given")
  if margin is not None:
    return CredalNet.fromBNWithMargin(bn, margin)
  return CredalNet.fromBNWithContamination(bn, contamination)
%}


%pythoncode %{
# _gum_pickle_load/_gum_pickle_save are defined once in core pyagrum (gum_functions_BASE.i)
from pyagrum import InvalidArgument, _gum_pickle_load, _gum_pickle_save

def availableCNExts() -> str:
  """
  Give the list of all formats known by pyAgrum to save a credal network.

  Returns
  -------
  str
    a string which lists all suffixes for supported credal network file formats.
  """
  return "jgum|bgum|pkl"


def loadCN(filename: str) -> CredalNet:
  """
  Read a `pyagrum.CredalNet` from a file.

  Parameters
  ----------
  filename : str
    the name of the input file

  Returns
  -------
  pyagrum.CredalNet
    the credal network

  Raises
  ------
  pyagrum.GumIOError
    If the file is not found (``FileNotFoundError`` for a ``.pkl`` file).
  pyagrum.FatalError
    If the content of a ``.jgum`` or ``.bgum`` file is not valid.
  pyagrum.InvalidArgument
    If the extension is unknown.

  Notes
  -----
  jgum/bgum suffixes use the native aGrUM JSON/binary format; pkl suffix is used to load a pickled credal network.
  A credal network given by two Bayes nets (lower and upper probabilities) is read by `pyagrum.CredalNet`.
  """
  extension = filename.split(".")[-1].upper()

  if extension == "JGUM":
    cn = CredalNet()
    cn.loadGUM(filename)
  elif extension == "BGUM":
    cn = CredalNet()
    cn.loadGUM(filename, binary=True)
  elif extension == "PKL":
    cn = _gum_pickle_load(filename)
  else:
    raise InvalidArgument("extension " + filename.split(".")[-1] + " unknown. Please use among " + availableCNExts())
  return cn


def saveCN(cn: CredalNet, filename: str) -> None:
  """
  Save a credal network into a file using the format corresponding to one of the `pyagrum.availableCNExts` suffixes.

  Parameters
  ----------
  cn : pyagrum.CredalNet
    the credal network to save
  filename : str
    the name of the output file

  Raises
  ------
  pyagrum.InvalidArgument
    If the extension is unknown.

  Notes
  -----
  jgum/bgum suffixes use the native aGrUM JSON/binary format; pkl suffix is used to save a credal network using
  pickle.
  """
  extension = filename.split(".")[-1].upper()

  if extension == "JGUM":
    cn.saveGUM(filename)
  elif extension == "BGUM":
    cn.saveGUM(filename, binary=True)
  elif extension == "PKL":
    _gum_pickle_save(cn, filename)
  else:
    raise InvalidArgument("extension " + filename.split(".")[-1] + " unknown. Please use among " + availableCNExts())
%}
