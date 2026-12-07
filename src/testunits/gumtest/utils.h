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


#ifndef TESTSUITE_UTILS_H
#define TESTSUITE_UTILS_H

#include <algorithm>
#include <atomic>
#include <clocale>
#include <filesystem>
#include <format>
#include <fstream>
#include <iostream>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

#include <agrum/base/core/configuration/configuration.h>
#include <agrum/base/core/threads/threads.h>
#include <agrum/base/multidim/tensor.h>

#include <doctest/doctest.h>

#define xstrfy(s) strfy(s)
#define strfy(x)  #x

#define GET_RESSOURCES_PATH(relpath) xstrfy(GUM_SRC_PATH) "/testunits/ressources/" relpath
#define XGET_RESSOURCES_PATH(x)      xstrfy(GUM_SRC_PATH) "/testunits/ressources/" xstrfy(x)

#define FASTVARDBL gum::fastVariable< double >

namespace gum_tests {
  // Scope of a test that reads or changes gum::Configuration: the configuration is saved on entry
  // and restored on exit, even if an assertion throws. It also starts from the defaults of the
  // schema, so that the test does not depend on an `agrum.ini` found in the working directory.
  struct ConfigurationGuard {
    ConfigurationGuard() {
      gum::Configuration::instance().push();
      gum::Configuration::instance().reset();
    }

    ~ConfigurationGuard() { gum::Configuration::instance().pop(); }

    ConfigurationGuard(const ConfigurationGuard&)            = delete;
    ConfigurationGuard& operator=(const ConfigurationGuard&) = delete;
  };

  // Scope of a test that runs under a global locale whose decimal separator is a comma (C++ global
  // locale and C locale): the previous locales are restored on exit, even if an assertion throws.
  // active() is false when no such locale is installed on the machine (the test is then skipped).
  struct DecimalCommaLocaleGuard {
    DecimalCommaLocaleGuard() : _previousCpp_(std::locale()) {
      if (const char* c = std::setlocale(LC_ALL, nullptr); c != nullptr) _previousC_ = c;
      for (const char* name: {"fr_FR.UTF-8", "de_DE.UTF-8", "fr_FR.utf8", "de_DE.utf8"}) {
        try {
          std::locale::global(std::locale(name));   // also sets the C locale
          _active_ = true;
          break;
        } catch (const std::runtime_error&) {}      // locale not installed
      }
    }

    ~DecimalCommaLocaleGuard() {
      std::locale::global(_previousCpp_);
      if (!_previousC_.empty()) std::setlocale(LC_ALL, _previousC_.c_str());
    }

    bool active() const { return _active_; }

    DecimalCommaLocaleGuard(const DecimalCommaLocaleGuard&)            = delete;
    DecimalCommaLocaleGuard& operator=(const DecimalCommaLocaleGuard&) = delete;

    private:
    std::locale _previousCpp_;
    std::string _previousC_;
    bool        _active_ = false;
  };

  // Scope of a test that changes the global number of threads (gum::setNumberOfThreads): the
  // number is restored on exit, even if an assertion throws.
  struct NumberOfThreadsGuard {
    NumberOfThreadsGuard() : _saved_(gum::getNumberOfThreads()) {}

    ~NumberOfThreadsGuard() { gum::setNumberOfThreads(_saved_); }

    NumberOfThreadsGuard(const NumberOfThreadsGuard&)            = delete;
    NumberOfThreadsGuard& operator=(const NumberOfThreadsGuard&) = delete;

    private:
    unsigned int _saved_;
  };

  inline const std::string waiter[]{"[*  ]", "[ * ]", "[  *]", "[ * ]"};
  inline const std::string backst = "\b\b\b\b\b";

  inline void begin_test_waiting() {
    std::cout << waiter[0];
    std::flush(std::cout);
  }

  inline void test_waiting(int s = -1) {
    static int ss = 0;

    if (s == -1) s = ss++;
    std::cout << backst << waiter[s % 4];
    std::flush(std::cout);
  }

  inline void end_test_waiting() {
    std::cout << backst;
    std::flush(std::cout);
  }

  inline std::string getTempFilePath(const std::string& suffix = "") {
    static std::atomic< int > counter{0};
    auto                      path = std::filesystem::temp_directory_path()
                                   / ("gum_test_" + std::to_string(++counter) + suffix);
    return path.string();
  }

  // A file of the temporary directory (see getTempFilePath), removed at the end of the scope.
  // Declare it before the streams that open it: they must be closed before the removal (Windows).
  struct TemporaryFile {
    explicit TemporaryFile(const std::string& suffix = "") : path(getTempFilePath(suffix)) {}

    ~TemporaryFile() {
      std::error_code ec;   // the file may not have been created
      std::filesystem::remove(path, ec);
    }

    TemporaryFile(const TemporaryFile&)            = delete;
    TemporaryFile& operator=(const TemporaryFile&) = delete;

    const std::string path;
  };

  // Replaces the first occurrence of marker in the file by replacement. Returns the position of the
  // replacement (line and column from 1, as the parsers of aGrUM report them), {0, 0} if marker is
  // not in the file.
  inline std::pair< std::size_t, std::size_t > replaceFirstInFile(const std::string& path,
                                                                  std::string_view   marker,
                                                                  std::string_view   replacement) {
    std::string text;
    {
      std::ifstream     in(path, std::ios::binary);
      std::stringstream content;
      content << in.rdbuf();
      text = content.str();
    }
    const auto pos = text.find(marker);
    if (pos == std::string::npos) return {0, 0};
    text.replace(pos, marker.size(), replacement);
    std::ofstream(path, std::ios::binary) << text;
    const auto lineStart = text.rfind('\n', pos);
    return {static_cast< std::size_t >(std::count(text.begin(), text.begin() + pos, '\n')) + 1,
            lineStart == std::string::npos ? pos + 1 : pos - lineStart};
  }

  // Checks that read has exactly the values of expected (its variables are matched by name). The
  // messages start with label.
  template < gum::GUM_Numeric GUM_SCALAR >
  void checkSameValues(const gum::Tensor< GUM_SCALAR >& expected,
                       const gum::Tensor< GUM_SCALAR >& read,
                       std::string_view                 label) {
    gum::Tensor< GUM_SCALAR > p(expected);
    p.fillWith(read);
    gum::Instantiation i(p);
    for (i.setFirst(); !i.end(); i.inc())
      CHECK_MESSAGE(
          p[i] == expected[i],
          std::format("{}({}) read {} instead of {}", label, i.toString(), p[i], expected[i]));
  }

  inline void str2file(const std::string& filename, const std::string& message) {
    std::ofstream outFile;
    outFile.open(filename);
    outFile << message << std::endl;
    outFile.close();
  }
}   // namespace gum_tests
#endif   // TESTSUITE_UTILS_H
