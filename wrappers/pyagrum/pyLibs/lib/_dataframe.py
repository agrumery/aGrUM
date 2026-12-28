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
Reading of the dataframes (pandas, polars) by the learners without any CSV file.

A column is encoded by its distinct values (as text, by order of first appearance) and, for each row, the index of its
value (-1 for a missing value). The text of a value is the one that ``to_csv`` (``write_csv`` in polars) would write.
"""

from __future__ import annotations

import contextlib
import csv
import io
import os
import sys
import tempfile
from typing import Any

from pyagrum.pyagrumcpp import BayesNet, VarType_DISCRETIZED, _ColumnSource

_MISSING = "?"


def _isDataFrame(data: Any) -> bool:
  """whether data is a dataframe: any object that can be written as a CSV"""
  return hasattr(data, "to_csv") or hasattr(data, "write_csv")


def _isInstanceOf(data: Any, module: str) -> bool:
  # a dataframe of a module which is not imported cannot exist
  return module in sys.modules and isinstance(data, getattr(sys.modules[module], "DataFrame", ()))


def _firstFields(text: str) -> list[str]:
  return [row[0] for row in csv.reader(io.StringIO(text, newline=""))]


def _pandasTexts(values) -> list[str]:
  """the texts of a pandas.Series without missing value"""
  items = values.tolist()
  types = set(map(type, items))
  if types <= {str}:
    return items
  # for these types, to_csv writes str(value) (but a float32 is converted by tolist)
  if types in ({int}, {float}, {bool}) and values.dtype != "float32" and values.dtype != "float16":
    return [str(v) for v in items]
  return _firstFields(values.to_csv(index=False, header=False))


def _encodePandas(column) -> tuple[list[str], Any]:
  import numpy
  import pandas

  isObject = column.dtype == object
  try:
    codes, uniques = pandas.factorize(column)
    if isinstance(uniques, pandas.CategoricalIndex):
      uniques = uniques.categories.take(uniques.codes)
    elif column.dtype == "float16":  # factorized as float32
      uniques = uniques.to_numpy().astype(column.dtype)
    # equal values of different types (1, 1.0 and True) are the same value for factorize, but not the same text
    mixed = isObject and not all(type(v) is str for v in uniques) and len({type(v) for v in column[column.notna()]}) > 1
  except TypeError:  # values that cannot be hashed
    mixed = True

  if not mixed:
    labels = _pandasTexts(pandas.Series(uniques))
  else:
    present = column.notna().to_numpy()
    codes = numpy.full(len(column), -1)
    codes[present], labels = pandas.factorize(numpy.array(_pandasTexts(column[present]), dtype=object))
    labels = labels.tolist()
  return labels, numpy.ascontiguousarray(codes, dtype=numpy.int32)


def _encodePolars(column) -> tuple[list[str], Any]:
  import numpy
  import polars

  uniques = column.drop_nulls().unique(maintain_order=True)
  codes = column.replace_strict(uniques, range(len(uniques)), default=None, return_dtype=polars.Int32)
  if uniques.dtype == polars.String:
    labels = uniques.to_list()
  else:
    labels = _firstFields(uniques.to_frame().write_csv(include_header=False))
  return labels, numpy.ascontiguousarray(codes.fill_null(-1).to_numpy(), dtype=numpy.int32)


def _doubles(values) -> Any:
  """an array of numbers as float64: a float32 gives the number that its text represents (0.7, not 0.699999988)"""
  if values.dtype.kind == "f" and values.dtype.itemsize < 8:
    values = values.astype(str)
  return values.astype("float64", copy=False)


def _pandasNumbers(column) -> Any:
  """the numbers of a pandas.Series (NaN for a missing value), None if there are other values"""
  import numpy

  if not isinstance(column.dtype, numpy.dtype) or column.dtype.kind not in "fiuO":
    return None
  if column.dtype.kind == "O" and not set(map(type, column.tolist())) <= {int, float}:
    return None
  try:
    return _doubles(column.to_numpy())
  except OverflowError:  # a very large int
    return None


def _polarsNumbers(column) -> Any:
  """the numbers of a polars.Series (NaN for a missing value), None if there are other values"""
  import polars

  # NaN is not a missing value for polars
  if not column.dtype.is_numeric() or (column.dtype.is_float() and column.is_nan().any()):
    return None
  return _doubles((column if column.dtype.is_float() else column.cast(polars.Float64)).to_numpy())


def _numbers(column, variable) -> Any:
  """
  the column as a buffer of float64 (NaN for a missing value) if its values are mostly distinct and are all numbers
  in the domain of the discretized variable that reads them, else None: they are then read as texts
  """
  import numpy

  values = (_pandasNumbers if hasattr(column, "iloc") else _polarsNumbers)(column)
  if values is None or len(values) < 2:
    return None
  # repeated values are read faster as texts, each one only once: estimated on about 2000 rows
  sample = values[:: len(values) // 2000 + 1]
  if 2 * len(numpy.unique(sample)) <= len(sample):
    return None
  low, high = numpy.nanmin(values), numpy.nanmax(values)
  ticks = variable.ticks()
  # above 2^53, an int may be changed by its conversion
  if max(-low, high) > 2**53 or (not variable.isEmpirical() and (low < ticks[0] or high > ticks[-1])):
    return None
  return numpy.ascontiguousarray(values)


def _encode(data: Any, bn: Any = None) -> tuple[list[str], list[list[str]], list[Any]] | None:
  """
  the names, the labels and the values (codes: indexes of the labels) of the columns of data, None if data is not a
  known dataframe. If the variables are given by a Bayesian network, only their columns are read and the values of a
  column of numbers to discretize are its numbers, without labels
  """
  if _isInstanceOf(data, "pandas"):
    names = [str(name) for name in data.columns]
    series, encodeSeries = [data.iloc[:, i] for i in range(len(names))], _encodePandas
  elif _isInstanceOf(data, "polars") and hasattr(sys.modules["polars"].Series, "replace_strict"):
    names = data.columns
    series, encodeSeries = data.get_columns(), _encodePolars
  else:
    return None

  columns, discretized = list(zip(names, series)), {}
  if bn is not None:
    variables = {bn.variable(node).name(): bn.variable(node) for node in bn.nodes()}
    columns = [(name, column) for name, column in columns if name in variables]
    discretized = {name: var for name, var in variables.items() if var.varType() == VarType_DISCRETIZED}
  labels, values = [], []
  for name, column in columns:
    numbers = _numbers(column, discretized[name]) if name in discretized else None
    columnLabels, columnValues = encodeSeries(column) if numbers is None else ([], numbers)
    labels.append(columnLabels)
    values.append(columnValues)
  return [name for name, _ in columns], labels, values


@contextlib.contextmanager
def _dataSource(data: Any, model: Any = None):
  """
  what the constructor of a learner reads instead of the dataframe data: its encoded columns or, for an unknown
  dataframe, the name of a temporary CSV file (removed at the end of the with block). The model is the Bayesian
  network that gives the variables, if any (other values are ignored)
  """
  encoded = _encode(data, model if isinstance(model, BayesNet) else None)
  if encoded is not None:
    yield _ColumnSource(*encoded)
    return

  csvfile = tempfile.NamedTemporaryFile(delete=False, suffix=".csv")
  csvfile.close()
  try:
    if hasattr(data, "to_csv"):
      data.to_csv(csvfile.name, na_rep=_MISSING, index=False)
    else:
      data.write_csv(csvfile.name, null_value=_MISSING)
    yield csvfile.name
  finally:
    os.remove(csvfile.name)


def _textFrame(data: Any):
  """the pandas.DataFrame of the texts of the dataframe data ("?" for a missing value)"""
  import numpy
  import pandas

  encoded = _encode(data)
  if encoded is None:
    with _dataSource(data) as filename:
      return pandas.read_csv(filename, dtype=str, keep_default_na=False)

  names, labels, codes = encoded
  # the code -1 (missing value) is the last item
  columns = [numpy.array([*values, _MISSING], dtype=object)[code] for values, code in zip(labels, codes)]
  frame = pandas.DataFrame(dict(enumerate(columns)))
  frame.columns = names
  return frame
