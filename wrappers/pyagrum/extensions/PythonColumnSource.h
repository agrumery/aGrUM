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

#ifndef PYTHON_COLUMN_SOURCE_H
#define PYTHON_COLUMN_SOURCE_H

/** @file
 * @brief The columns of a dataframe, encoded in Python, as a source of data for the learners
 */

#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include <agrum/base/database/DBInitializerFromColumns.h>

#include "helpers.h"
#include "PythonBuffer.h"

/// the codes of the columns are read in the buffers of Python (no copy), kept until the destruction
class PythonColumnSource: public gum::learning::DBInitializerFromColumns {
  public:
  /// @param names the names of the columns (a sequence of str)
  /// @param labels for each column, its distinct values (a sequence of str)
  /// @param codes for each column, a contiguous buffer of int32: the index in labels of the value
  /// of each row, or -1 for a missing value; or a contiguous buffer of float64: the value of each
  /// row, or NaN for a missing value (there is no label then)
  PythonColumnSource(PyObject* names, PyObject* labels, PyObject* codes) :
      PythonColumnSource(names, labels, buffers(codes)) {}

  private:
  using Buffers = std::vector< std::unique_ptr< PythonBuffer > >;

  PythonColumnSource(PyObject* names, PyObject* labels, Buffers buffers) :
      gum::learning::DBInitializerFromColumns(strings(names), columns(labels, buffers)),
      buffers_(std::move(buffers)) {}

  template < typename ACTION >
  static void forEach(PyObject* seq, ACTION action) {
    PyAgrumHelper::PyOwnedRef iter(PyObject_GetIter(seq));
    if (iter.get() == nullptr) throw PythonErrorAlreadySet();
    while (PyObject* next = PyIter_Next(iter.get())) {
      PyAgrumHelper::PyOwnedRef item(next);
      action(item.get());
    }
    if (PyErr_Occurred()) throw PythonErrorAlreadySet();
  }

  static Buffers buffers(PyObject* codes) {
    Buffers res;
    forEach(codes,
            [&res](PyObject* item) { res.push_back(std::make_unique< PythonBuffer >(item)); });
    return res;
  }

  static std::vector< std::string > strings(PyObject* seq) {
    std::vector< std::string > res;
    forEach(seq, [&res](PyObject* item) {
      Py_ssize_t  size = 0;
      const char* str  = PyUnicode_AsUTF8AndSize(item, &size);
      if (str == nullptr) throw PythonErrorAlreadySet();   // not a str, or not encodable
      res.emplace_back(str, static_cast< std::size_t >(size));
    });
    return res;
  }

  static std::vector< gum::learning::DBColumn > columns(PyObject* labels, const Buffers& buffers) {
    std::vector< gum::learning::DBColumn > res;
    forEach(labels, [&](PyObject* item) {
      if (res.size() == buffers.size())
        GUM_ERROR(gum::SizeError, "there are more lists of labels than buffers of codes")
      const auto& buffer = *buffers[res.size()];
      if (buffer.isDouble) res.push_back({strings(item), {}, buffer.numbers()});
      else res.push_back({strings(item), buffer.codes()});
    });
    if (res.size() != buffers.size())
      GUM_ERROR(gum::SizeError, "there are fewer lists of labels than buffers of codes")
    return res;
  }

  Buffers buffers_;
};

#endif   // PYTHON_COLUMN_SOURCE_H
