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

#ifndef PYTHON_BUFFER_H
#define PYTHON_BUFFER_H

/** @file
 * @brief The items of a one-dimensional Python buffer (a numpy.ndarray...) read without any copy
 */

#include <cstdint>
#include <span>
#include <string_view>

#include "helpers.h"

/// a contiguous buffer of int32 or float64, kept until the destruction
struct PythonBuffer {
  Py_buffer view;
  bool      isDouble;

  explicit PythonBuffer(PyObject* obj) {
    // PyBUF_ND without PyBUF_STRIDES: refused (BufferError) if not contiguous
    if (PyObject_GetBuffer(obj, &view, PyBUF_ND | PyBUF_FORMAT) != 0) throw PythonErrorAlreadySet();
    const std::string_view format(view.format == nullptr ? "B" : view.format);
    const bool             isInt32 = view.itemsize == 4 && (format == "i" || format == "l");
    isDouble                       = view.itemsize == 8 && format == "d";
    if (view.ndim != 1 || !(isInt32 || isDouble)) {
      PyBuffer_Release(&view);
      PyErr_SetString(PyExc_TypeError, "a one-dimensional buffer of int32 or float64 is expected");
      throw PythonErrorAlreadySet();
    }
  }

  ~PythonBuffer() { PyBuffer_Release(&view); }

  PythonBuffer(const PythonBuffer&)            = delete;
  PythonBuffer& operator=(const PythonBuffer&) = delete;

  std::span< const std::int32_t > codes() const {
    return {static_cast< const std::int32_t* >(view.buf), static_cast< std::size_t >(view.len / 4)};
  }

  std::span< const double > numbers() const {
    return {static_cast< const double* >(view.buf), static_cast< std::size_t >(view.len / 8)};
  }
};

#endif   // PYTHON_BUFFER_H
