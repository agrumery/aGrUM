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

#pragma once


#include <algorithm>
#include <atomic>
#include <clocale>
#include <filesystem>
#include <fstream>
#include <limits>
#include <sstream>
#include <string>
#include <thread>
#include <variant>
#include <vector>

#include <agrum/base/core/configuration/configuration.h>
#include <agrum/base/core/threads/threads.h>

#include <agrum/base/core/utils_string.h>
#include <testunits/gumtest/AgrumTestSuite.h>
#include <testunits/gumtest/utils.h>

namespace gum_tests {

  struct ConfigurationTestSuite {
    public:
    static std::string defaults() {
      return R"ini(# free comment
[main]
### int :: a number
number = 4
### float :: a real
real = 1e-6
### bool :: a flag
Flag = False
### on|off|auto :: a mode
mode = auto
### str :: a text
text = \text{do}(
undocumented = whatever

[other]
### str :: a color
Color = #FF7F64
)ini";
    }

    static inline std::atomic< unsigned int > seenThreads{0};

    static std::string tempFile(const std::string& name) {
      return std::string(GET_RESSOURCES_PATH("outputs/configuration_")) + name + ".ini";
    }

    static std::string readFile(const std::string& filename) {
      std::ifstream     f(filename);
      std::stringstream s;
      s << f.rdbuf();
      return s.str();
    }
  };

  GUM_TEST(ConfigurationGetAndDocumentation) {
    gum::Configuration c(ConfigurationTestSuite::defaults());

    CHECK_EQ(c.get("main", "number"), "4");
    CHECK_EQ(c.get("main", "text"), "\\text{do}(");
    CHECK_EQ(c.get("other", "color"), "#FF7F64");

    CHECK_EQ(c.doc("main", "number"), "int :: a number");
    CHECK_EQ(c.doc("main", "real"), "float :: a real");
    CHECK_EQ(c.doc("main", "flag"), "bool :: a flag");
    CHECK_EQ(c.doc("main", "mode"), "on|off|auto :: a mode");
    CHECK_EQ(c.doc("main", "undocumented"), "str :: (undocumented)");

    CHECK_EQ(c.sections(), std::vector< std::string >({"main", "other"}));
    CHECK_EQ(c.schema().size(), std::size_t(7));
    CHECK_EQ(c.schema().front().key, "number");
    CHECK_EQ(c.schema().front().defaultValue, "4");
  }

  GUM_TEST(ConfigurationCaseSensitivity) {
    gum::Configuration c(ConfigurationTestSuite::defaults());

    // keys are not case-sensitive ...
    CHECK_EQ(c.get("main", "FLAG"), "False");
    CHECK_EQ(c.get("other", "COLOR"), c.get("other", "color"));
    CHECK(c.has("main", "Number"));
    c.set("main", "NUMBER", "5");
    CHECK_EQ(c.get("main", "number"), "5");

    // ... and they are displayed as declared
    CHECK_NE(c.toString().find("Flag = False"), std::string::npos);
    CHECK_EQ(c.grep("flag"), c.grep("FLAG"));
    CHECK_NE(c.grep("flag").find("Flag"), std::string::npos);

    // ... but sections are
    CHECK(!c.has("Main", "number"));
    CHECK_THROWS_AS(c.get("Main", "number"), const gum::SyntaxError&);
  }

  GUM_TEST(ConfigurationReadOnlyStructure) {
    gum::Configuration c(ConfigurationTestSuite::defaults());

    CHECK_THROWS_AS(c.get("nosection", "number"), const gum::SyntaxError&);
    CHECK_THROWS_AS(c.get("main", "nokey"), const gum::SyntaxError&);
    CHECK_THROWS_AS(c.set("nosection", "number", "1"), const gum::SyntaxError&);
    CHECK_THROWS_AS(c.set("main", "nokey", "1"), const gum::SyntaxError&);
    CHECK_THROWS_AS(c.doc("main", "nokey"), const gum::SyntaxError&);
    CHECK(!c.has("main", "nokey"));
  }

  GUM_TEST(ConfigurationTypeValidationAndCanonicalForm) {
    gum::Configuration c(ConfigurationTestSuite::defaults());

    CHECK_THROWS_AS(c.set("main", "number", "abc"), const gum::InvalidArgument&);
    CHECK_THROWS_AS(c.set("main", "number", "1.5"), const gum::InvalidArgument&);
    CHECK_THROWS_AS(c.set("main", "real", "abc"), const gum::InvalidArgument&);
    CHECK_THROWS_AS(c.set("main", "flag", "maybe"), const gum::InvalidArgument&);
    CHECK_THROWS_AS(c.set("main", "mode", "other"), const gum::InvalidArgument&);
    CHECK_EQ(c.get("main", "number"), "4");   // a refused value changes nothing

    c.set("main", "number", "-12");
    CHECK_EQ(c.get("main", "number"), "-12");
    c.set("main", "number", "+7");
    CHECK_EQ(c.typed< std::int64_t >("main", "number"), 7);

    for (const auto* yes: {"true", "TRUE", "1", "on", "Yes"}) {
      c.set("main", "flag", yes);
      CHECK_EQ(c.get("main", "flag"), "True");
    }
    for (const auto* no: {"false", "FALSE", "0", "Off", "no"}) {
      c.set("main", "flag", no);
      CHECK_EQ(c.get("main", "flag"), "False");
    }

    c.set("main", "mode", "ON");
    CHECK_EQ(c.get("main", "mode"), "on");   // casing of the declaration

    c.set("main", "text", "anything goes");
    CHECK_EQ(c.get("main", "text"), "anything goes");
  }

  GUM_TEST(ConfigurationTyped) {
    gum::Configuration c(ConfigurationTestSuite::defaults());

    CHECK_EQ(c.typed< std::int64_t >("main", "number"), 4);
    CHECK_EQ(c.typed< double >("main", "number"), 4.0);   // an int is a valid float
    CHECK_EQ(c.typed< double >("main", "real"), 1e-6);
    CHECK_EQ(c.typed< bool >("main", "flag"), false);
    c.set("main", "flag", "yes");
    CHECK_EQ(c.typed< bool >("main", "flag"), true);
    CHECK_EQ(c.typed< std::string >("main", "number"), "4");
    CHECK_EQ(c.typed< std::string >("main", "mode"), "auto");

    CHECK_THROWS_AS(c.typed< bool >("main", "number"), const gum::InvalidArgument&);
    CHECK_THROWS_AS(c.typed< std::int64_t >("main", "real"), const gum::InvalidArgument&);
    CHECK_THROWS_AS(c.typed< double >("main", "text"), const gum::InvalidArgument&);
    CHECK_THROWS_AS(c.typed< bool >("main", "nokey"), const gum::SyntaxError&);
  }

  GUM_TEST(ConfigurationFloatsDoNotDependOnTheLocale) {
    gum::Configuration c(ConfigurationTestSuite::defaults());

    // only a decimal or scientific notation with a '.' is accepted
    for (const auto* ok: {"0.5", "-2.25", ".5", "1e-3", "+1.5E2", "3"}) {
      CHECK_NOTHROW(c.set("main", "real", ok));
    }
    for (const auto* ko: {"0,5", "1.5x", "0x10", "nan", "inf", "1e999", ""}) {
      CHECK_THROWS_AS(c.set("main", "real", ko), const gum::InvalidArgument&);
    }

    // the decimal separator of the locale of the program is ignored (see gum::parseDecimal)
    const std::string previous = std::setlocale(LC_NUMERIC, nullptr);
    if (std::setlocale(LC_NUMERIC, "fr_FR.UTF-8") != nullptr
        || std::setlocale(LC_NUMERIC, "de_DE.UTF-8") != nullptr) {
      c.set("main", "real", "0.25");
      CHECK_EQ(c.typed< double >("main", "real"), 0.25);
      CHECK_EQ(std::get< double >(c.getValue("main", "real")), 0.25);
    }
    std::setlocale(LC_NUMERIC, previous.c_str());
  }

  GUM_TEST(ConfigurationSetIsCancelledWhenAHookThrows) {
    gum::Configuration c(ConfigurationTestSuite::defaults());

    int nbCalls = 0;
    c.addHook([&nbCalls](const gum::Configuration& conf) {
      ++nbCalls;
      if (conf.get("main", "number") == "13") GUM_ERROR(gum::OperationNotAllowed, "unlucky")
    });

    c.set("main", "number", "5");
    CHECK_EQ(nbCalls, 1);

    // the exception of the hook is the one received, the previous value is back and the hooks have
    // been run again with it
    CHECK_THROWS_AS(c.set("main", "number", "13"), const gum::OperationNotAllowed&);
    CHECK_EQ(c.get("main", "number"), "5");
    CHECK_EQ(nbCalls, 3);

    // without hook, nothing can fail
    CHECK_NOTHROW(c.set("main", "number", "13", true));
    CHECK_EQ(c.get("main", "number"), "13");
  }

  GUM_TEST(ConfigurationDefaultsMustBeValid) {
    const std::string h = "[s]\n";

    CHECK_THROWS_AS(gum::Configuration("[s]\n### int :: x\nk = 1\n### int\nl = 2\n"),
                    const gum::SyntaxError&);       // missing '::'
    CHECK_THROWS_AS(gum::Configuration(h + "### integer :: x\nk = 1\n"),
                    const gum::SyntaxError&);       // unknown type
    CHECK_THROWS_AS(gum::Configuration(h + "### int :: \nk = 1\n"),
                    const gum::SyntaxError&);       // empty documentation
    CHECK_THROWS_AS(gum::Configuration(h + "### a||b :: x\nk = a\n"),
                    const gum::SyntaxError&);       // empty item in an enumeration
    CHECK_THROWS_AS(gum::Configuration(h + "### int :: x\n# comment\nk = 1\n"),
                    const gum::SyntaxError&);       // metadata not immediately followed by a key
    CHECK_THROWS_AS(gum::Configuration(h + "### int :: x\n\nk = 1\n"),
                    const gum::SyntaxError&);       // idem, blank line
    CHECK_THROWS_AS(gum::Configuration(h + "### int :: x\n"),
                    const gum::SyntaxError&);       // metadata at the end of file
    CHECK_THROWS_AS(gum::Configuration("### int :: x\nk = 1\n"),
                    const gum::SyntaxError&);       // key outside of any section
    CHECK_THROWS_AS(gum::Configuration(h + "k = 1\nk = 2\n"),
                    const gum::SyntaxError&);       // duplicate key
    CHECK_THROWS_AS(gum::Configuration(h + "k = 1\n[s]\n"),
                    const gum::SyntaxError&);       // duplicate section
    CHECK_THROWS_AS(gum::Configuration(h + "just a line\n"),
                    const gum::SyntaxError&);       // not a key
    CHECK_THROWS_AS(gum::Configuration(h + "### int :: x\nk = abc\n"),
                    const gum::InvalidArgument&);   // default violating its own type
    CHECK_THROWS_AS(
        gum::Configuration(h + "### deprecated -> s.nokey :: deprecated after 1.0.0\nold = 1\n"),
        const gum::SyntaxError&);                   // deprecated -> unknown target
    CHECK_THROWS_AS(
        gum::Configuration(h
                           + "### int :: x\nnew = 1\n"
                             "### deprecated -> s.new :: deprecated after 1.0.0\nmid = 1\n"
                             "### deprecated -> s.mid :: deprecated after 1.0.0\nold = 1\n"),
        const gum::SyntaxError&);   // deprecated -> deprecated
    CHECK_THROWS_AS(
        gum::Configuration(h
                           + "### deprecated int :: deprecated after 1.0.0\nunused = 1\n"
                             "### deprecated -> s.unused :: deprecated after 1.0.0\nold = 1\n"),
        const gum::SyntaxError&);               // deprecated -> deprecated without replacement
    CHECK_THROWS_AS(gum::Configuration(h + "### deprecated :: deprecated after 1.0.0\nold = 1\n"),
                    const gum::SyntaxError&);   // deprecated without type
    CHECK_THROWS_AS(
        gum::Configuration(h + "### deprecatedint :: deprecated after 1.0.0\nold = 1\n"),
        const gum::SyntaxError&);               // deprecated not followed by a blank
    CHECK_THROWS_AS(gum::Configuration(
                        h + "### deprecated deprecated int :: deprecated after 1.0.0\nold = 1\n"),
                    const gum::SyntaxError&);   // deprecated twice
    CHECK_THROWS_AS(
        gum::Configuration(h + "### deprecated int :: deprecated after 1.0.0\nold = abc\n"),
        const gum::InvalidArgument&);           // default violating its own type
    // a deprecated key is documented by 'deprecated after <last tag with the key>'
    CHECK_THROWS_AS(gum::Configuration(
                        h + "### int :: x\nnew = 1\n### deprecated -> s.new :: renamed\nold = 1\n"),
                    const gum::SyntaxError&);
    CHECK_THROWS_AS(gum::Configuration(h + "### deprecated int\nold = 1\n"),
                    const gum::SyntaxError&);
    CHECK_THROWS_AS(gum::Configuration(h + "### deprecated int :: last used in 1.0.0\nold = 1\n"),
                    const gum::SyntaxError&);

    // four '#' is a free comment, not a metadata line
    CHECK_NOTHROW(gum::Configuration(h + "#### int ::\nk = 1\n"));
    // comments with ';', ':' as a separator, windows line ends
    CHECK_NOTHROW(gum::Configuration("; c\r\n[s]\r\n### int :: x\r\nk : 1\r\n"));
  }

  GUM_TEST(ConfigurationDomainOfValidity) {
    gum::Configuration c("[s]\n"
                         "### float]0,1[ :: open on both sides\n"
                         "open = 0.5\n"
                         "### int[1,10] :: closed on both sides\n"
                         "closed = 5\n"
                         "### int[1,] :: lower bound only\n"
                         "atLeast = 1\n"
                         "### float[,1] :: upper bound only\n"
                         "atMost = 1\n"
                         "### float ] 0 , 1e-2 ] :: blanks are ignored\n"
                         "spaced = 1e-2\n"
                         "### int :: no domain\n"
                         "free = -3\n");

    // the domain is part of the documentation of the key
    CHECK_EQ(c.doc("s", "open"), "float]0,1[ :: open on both sides");
    CHECK_EQ(c.doc("s", "closed"), "int[1,10] :: closed on both sides");
    CHECK_EQ(c.doc("s", "spaced"), "float]0,1e-2] :: blanks are ignored");
    CHECK_EQ(c.doc("s", "free"), "int :: no domain");

    // bounds are included or excluded according to the brackets
    CHECK_THROWS_AS(c.set("s", "open", "0"), const gum::InvalidArgument&);
    CHECK_THROWS_AS(c.set("s", "open", "1"), const gum::InvalidArgument&);
    CHECK_THROWS_AS(c.set("s", "open", "-1e-3"), const gum::InvalidArgument&);
    CHECK_NOTHROW(c.set("s", "open", "1e-9"));
    CHECK_THROWS_AS(c.set("s", "closed", "0"), const gum::InvalidArgument&);
    CHECK_THROWS_AS(c.set("s", "closed", "11"), const gum::InvalidArgument&);
    CHECK_NOTHROW(c.set("s", "closed", "1"));
    CHECK_NOTHROW(c.set("s", "closed", "10"));
    CHECK_THROWS_AS(c.set("s", "spaced", "0"), const gum::InvalidArgument&);
    CHECK_NOTHROW(c.set("s", "spaced", "1e-2"));

    // an omitted bound is unbounded
    CHECK_THROWS_AS(c.set("s", "atLeast", "0"), const gum::InvalidArgument&);
    CHECK_NOTHROW(c.set("s", "atLeast", "123456789"));
    CHECK_THROWS_AS(c.set("s", "atMost", "1.5"), const gum::InvalidArgument&);
    CHECK_NOTHROW(c.set("s", "atMost", "-1e30"));
    CHECK_NOTHROW(c.set("s", "free", "-123456789"));

    // a refused value leaves the previous one in place
    CHECK_EQ(c.get("s", "open"), "1e-9");
    CHECK_EQ(c.typed< std::int64_t >("s", "closed"), 10);

    // the domain is available in the metadata
    const auto m = c.meta("s", "open");
    CHECK(m.domain.contains(0.5));
    CHECK(!m.domain.contains(0.));
    CHECK(!m.domain.contains(std::numeric_limits< double >::quiet_NaN()));
    CHECK(c.meta("s", "free").domain.contains(1e300));

    // uint32: an int in the range of a 32-bit unsigned integer
    {
      gum::Configuration u("[s]\n### uint32 :: a seed\nseed = 0\n");
      CHECK_EQ(u.doc("s", "seed"), "uint32 :: a seed");
      CHECK_EQ(u.meta("s", "seed").kind, gum::Configuration::Kind::INT);
      CHECK_THROWS_AS(u.set("s", "seed", "-1"), const gum::InvalidArgument&);
      CHECK_THROWS_AS(u.set("s", "seed", "4294967296"), const gum::InvalidArgument&);
      CHECK_NOTHROW(u.set("s", "seed", "4294967295"));
      CHECK_EQ(u.typed< std::int64_t >("s", "seed"), 4294967295);
      // the seed of the random generator is a uint32 (it was truncated without a message)
      CHECK(!gum::config().meta("core", "randomSeed").domain.contains(-1.));
      CHECK(!gum::config().meta("core", "randomSeed").domain.contains(4294967296.));
    }

    // the domain of a default value is checked
    const std::string h = "[s]\n";
    CHECK_THROWS_AS(gum::Configuration(h + "### uint32 :: x\nk = -1\n"),
                    const gum::InvalidArgument&);
    CHECK_THROWS_AS(gum::Configuration(h + "### int[1,10] :: x\nk = 11\n"),
                    const gum::InvalidArgument&);
    CHECK_THROWS_AS(gum::Configuration(h + "### float]0,1[ :: x\nk = 1\n"),
                    const gum::InvalidArgument&);

    // malformed domains
    for (const std::string bad: {"int[1,10",
                                 "int1,10]",
                                 "int[1;10]",
                                 "int[1,2,3]",
                                 "int[2,1]",
                                 "int]1,1[",
                                 "int[a,2]",
                                 "int[1.5,2]",
                                 "float[x,]",
                                 "bool[0,1]",
                                 "uint32[0,1]",
                                 "str[a,b]"}) {
      CHECK_THROWS_AS(gum::Configuration(h + "### " + bad + " :: x\nk = 1\n"),
                      const gum::SyntaxError&);
    }
    CHECK_NOTHROW(gum::Configuration(h + "### int[1,1] :: x\nk = 1\n"));   // one value
  }

  GUM_TEST(ConfigurationDeprecatedKey) {
    gum::Configuration c("[s]\n### int :: the new one\nnew = 1\n"
                         "### deprecated -> s.new :: deprecated after 1.0.0\nold = 0\n");

    CHECK(c.takeNotices().empty());

    c.set("s", "old", "5");
    auto notices = c.takeNotices();
    REQUIRE_EQ(notices.size(), std::size_t(1));
    CHECK(notices[0].kind == gum::Configuration::Notice::Kind::DEPRECATION);
    CHECK_EQ(c.get("s", "new"), "5");

    CHECK_EQ(c.get("s", "old"), "5");
    CHECK_EQ(c.typed< std::int64_t >("s", "old"), 5);
    CHECK_EQ(c.takeNotices().size(), std::size_t(1));   // the same notice is queued once

    CHECK_EQ(c.doc("s", "old"), "deprecated -> s.new :: deprecated after 1.0.0");
    CHECK_THROWS_AS(c.set("s", "old", "abc"), const gum::InvalidArgument&);

    // a deprecated key is hidden
    CHECK_EQ(c.toString(), "[s]\n  new = 5");
    CHECK_EQ(c.diff(), "[s]\n  new = 5");
    CHECK_EQ(c.grep("old"), "");

    // the notice says since when and what to use instead
    gum::Configuration versioned("[s]\n### int :: the new one\nnew = 1\n"
                                 "### deprecated -> s.new :: deprecated after 1.2.3\nold = 0\n");
    versioned.set("s", "old", "5");
    notices = versioned.takeNotices();
    REQUIRE_EQ(notices.size(), std::size_t(1));
    CHECK_EQ(notices[0].message, "'s.old' is deprecated after 1.2.3, use 's.new' instead.");
  }

  GUM_TEST(ConfigurationDisplay) {
    gum::Configuration c(ConfigurationTestSuite::defaults());

    CHECK_EQ(c.diff(), "");
    // the 9 lines of the ini format in 3 columns of 3 lines
    CHECK_EQ(c.toString(),
             "[main]            Flag = False          undocumented = whatever\n"
             "  number = 4      mode = auto         [other]\n"
             "  real = 1e-6     text = \\text{do}(     Color = #FF7F64");

    c.set("main", "number", "9");
    c.set("other", "color", "red");
    CHECK_EQ(c.diff(), "[main]\n  number = 9\n[other]\n  Color = red");

    // a section matching the search is displayed as a whole
    CHECK_EQ(c.grep("OTHER"), "[other]\n  Color = red");
    CHECK_EQ(c.grep("num"), "[main]\n  number = 9");
    CHECK_EQ(c.grep("nothing like that"), "");
  }

  GUM_TEST(ConfigurationDisplayInColumns) {
    // an ini text with the given keys (all of value 1) by section
    const auto ini =
        [](std::initializer_list< std::pair< const char*, std::vector< const char* > > > sections) {
          std::string res;
          for (const auto& [section, keys]: sections) {
            res += std::string("[") + section + "]\n";
            for (const auto* key: keys)
              res += std::string("### int :: key ") + key + "\n" + key + " = 1\n";
          }
          return res;
        };

    // the 9 lines of the ini format in 3 columns read one after the other: a section may go on at
    // the top of the next column; a column is as wide as its longest line + 3, no trailing space
    gum::Configuration c{
        {ini({{"s", {"a", "bb", "c"}}, {"t", {"k"}}, {"u", {"m", "n"}}}), "columns.ini"}};
    CHECK_EQ(c.toString(),
             "[s]          c = 1   [u]\n"
             "  a = 1    [t]         m = 1\n"
             "  bb = 1     k = 1     n = 1");

    // diff and grep keep the format of the ini files (one key per line), used by save()
    c.set("s", "a", "2");
    c.set("s", "bb", "3");
    CHECK_EQ(c.diff(), "[s]\n  a = 2\n  bb = 3");
    CHECK_EQ(c.describe(), c.diff());
    CHECK_EQ(c.grep("s"), "[s]\n  a = 2\n  bb = 3\n  c = 1");

    // 7 lines: with 3 lines per column, the second column would end with the header [t]; with 4,
    // [t] and its key go on at the top of the second column (the third one is empty)
    gum::Configuration orphan{{ini({{"s", {"a", "bb", "c", "d"}}, {"t", {"k"}}}), "orphan.ini"}};
    CHECK_EQ(orphan.toString(),
             "[s]          d = 1\n"
             "  a = 1    [t]\n"
             "  bb = 1     k = 1\n"
             "  c = 1");
  }

  GUM_TEST(ConfigurationResetPushPopAndHooks) {
    gum::Configuration c(ConfigurationTestSuite::defaults());

    int nbHooks = 0;
    c.addHook([&nbHooks](const gum::Configuration& conf) {
      ++nbHooks;
      (void)conf.get("main", "number");   // a hook may read the configuration
    });

    c.set("main", "number", "1");
    CHECK_EQ(nbHooks, 1);
    c.set("main", "number", "2", true);
    CHECK_EQ(nbHooks, 1);   // no_hook

    c.push();
    c.set("main", "number", "3");
    c.set("main", "text", "t");
    CHECK_EQ(nbHooks, 3);
    c.pop();
    CHECK_EQ(nbHooks, 4);
    CHECK_EQ(c.get("main", "number"), "2");
    CHECK_EQ(c.get("main", "text"), "\\text{do}(");

    CHECK_THROWS_AS(c.pop(), const gum::OperationNotAllowed&);

    c.reset();
    CHECK_EQ(nbHooks, 5);
    CHECK_EQ(c.get("main", "number"), "4");
    CHECK_EQ(c.diff(), "");

    // invalid value: nothing changes, no hook
    CHECK_THROWS_AS(c.set("main", "number", "x"), const gum::InvalidArgument&);
    CHECK_EQ(nbHooks, 5);
  }

  GUM_TEST(ConfigurationSaveAndLoad) {
    const auto filename = ConfigurationTestSuite::tempFile("saveAndLoad");

    {
      gum::Configuration c(ConfigurationTestSuite::defaults());
      c.set("main", "number", "9");
      c.set("main", "flag", "yes");
      c.set("other", "color", "red");
      c.save(filename);
    }
    CHECK_EQ(ConfigurationTestSuite::readFile(filename),
             "[main]\n  number = 9\n  Flag = True\n[other]\n  Color = red\n");

    gum::Configuration c(ConfigurationTestSuite::defaults());
    int                nbHooks = 0;
    c.addHook([&nbHooks](const gum::Configuration&) { ++nbHooks; });
    c.load(filename);
    CHECK_EQ(nbHooks, 1);
    CHECK_EQ(c.get("main", "number"), "9");
    CHECK_EQ(c.typed< bool >("main", "flag"), true);
    CHECK_EQ(c.get("other", "color"), "red");
    CHECK(c.takeNotices().empty());
    CHECK_EQ(ConfigurationTestSuite::readFile(filename),
             "[main]\n  number = 9\n  Flag = True\n[other]\n  Color = red\n");   // not rewritten

    CHECK_THROWS_AS(c.load(filename + ".nosuchfile"), const gum::IOError&);
    CHECK_THROWS_AS(c.save("/nosuchdirectory/nosuchfile"), const gum::IOError&);

    std::filesystem::remove(filename);
  }

  GUM_TEST(ConfigurationLoadWithProblems) {
    const auto filename = ConfigurationTestSuite::tempFile("loadWithProblems");
    {
      std::ofstream f(filename);
      f << "[nosection]\nk = 1\n[main]\nNUMBER = 12\nnokey = 1\nreal = abc\nflag = on\n";
    }

    gum::Configuration c(ConfigurationTestSuite::defaults());
    CHECK_NOTHROW(c.load(filename));   // problems do not stop the loading ...
    CHECK_EQ(c.get("main", "number"), "12");
    CHECK_EQ(c.get("main", "real"), "1e-6");
    CHECK_EQ(c.get("main", "flag"), "True");

    const auto notices = c.takeNotices();   // ... they are reported ...
    CHECK_EQ(notices.size(), std::size_t(3));
    for (const auto& n: notices)
      CHECK(n.kind == gum::Configuration::Notice::Kind::FILE);

    // ... and the file is left as it was
    CHECK_EQ(ConfigurationTestSuite::readFile(filename),
             "[nosection]\nk = 1\n[main]\nNUMBER = 12\nnokey = 1\nreal = abc\nflag = on\n");

    // the messages give the key as written in the file (the error gives it as declared)
    {
      std::ofstream f(filename);
      f << "[main]\nNoKey = 1\nREAL = abc\n";
    }
    CHECK_NOTHROW(c.load(filename));
    const auto written = c.takeNotices();
    REQUIRE_EQ(written.size(), std::size_t(2));
    CHECK_NE(written[0].message.find("Option 'main.NoKey' does not exist"), std::string::npos);
    CHECK_NE(written[1].message.find("Invalid value for 'main.REAL'"), std::string::npos);
    CHECK_NE(written[1].message.find("for 'main.real'"), std::string::npos);

    {
      std::ofstream f(filename);
      f << "k = 1\n";
    }
    CHECK_THROWS_AS(c.load(filename), const gum::SyntaxError&);   // key outside of any section

    std::filesystem::remove(filename);
  }

  GUM_TEST(ConfigurationDeprecatedKeyWithoutReplacement) {
    gum::Configuration c(
        "[s]\n### int :: kept\nk = 1\n"
        "### deprecated float[0,] :: deprecated after 3.3.2, no longer used\nold = 1.5\n");

    CHECK(c.takeNotices().empty());
    // the key keeps its type, its domain and its value ...
    CHECK_EQ(c.typed< double >("s", "old"), 1.5);
    CHECK_THROWS_AS(c.set("s", "old", "-1"), const gum::InvalidArgument&);
    c.takeNotices();
    c.set("s", "old", "2.5");
    CHECK_EQ(c.get("s", "old"), "2.5");
    // ... and every access queues a deprecation notice, without any replacement
    const auto notices = c.takeNotices();
    REQUIRE_EQ(notices.size(), std::size_t(1));
    CHECK(notices[0].kind == gum::Configuration::Notice::Kind::DEPRECATION);
    CHECK_EQ(notices[0].message, "'s.old' is deprecated after 3.3.2, no longer used.");

    CHECK(c.meta("s", "old").deprecated);
    CHECK(c.meta("s", "old").kind == gum::Configuration::Kind::FLOAT);
    CHECK_EQ(c.doc("s", "old"), "deprecated float[0,] :: deprecated after 3.3.2, no longer used");
    // it is hidden
    CHECK_EQ(c.toString(), "[s]\n  k = 1");
    CHECK_EQ(c.diff(), "");
    CHECK_EQ(c.grep("old"), "");
    c.takeNotices();
  }

  GUM_TEST(ConfigurationSaveMigratesDeprecatedKeys) {
    const auto filename = ConfigurationTestSuite::tempFile("saveMigratesDeprecatedKeys");
    const auto defaults
        = std::string("[s]\n### int :: the answer\nnewkey = 1\n"
                      "### deprecated -> s.newkey :: deprecated after 1.0.0\noldkey = 0\n");
    {
      std::ofstream f(filename);
      f << "[s]\noldkey = 42\n";
    }

    gum::Configuration c(defaults);
    c.load(filename);
    CHECK_EQ(c.get("s", "newkey"), "42");
    CHECK_EQ(c.takeNotices().size(), std::size_t(1));
    CHECK_EQ(ConfigurationTestSuite::readFile(filename),
             "[s]\noldkey = 42\n");   // load never writes

    c.save(filename);                 // the deprecated key is replaced by its replacement
    CHECK_EQ(ConfigurationTestSuite::readFile(filename), "[s]\n  newkey = 42\n");

    std::filesystem::remove(filename);
  }

  GUM_TEST(ConfigurationSameNoticeIsQueuedOnce) {
    gum::Configuration c("[s]\n### int :: the answer\nnewkey = 1\n"
                         "### deprecated -> s.newkey :: deprecated after 1.0.0\noldkey = 0\n");

    for (int i = 0; i < 100; ++i)
      c.get("s", "oldkey");
    CHECK_EQ(c.takeNotices().size(), std::size_t(1));
    CHECK(c.takeNotices().empty());

    c.get("s", "oldkey");   // once taken, the notice can be raised again
    CHECK_EQ(c.takeNotices().size(), std::size_t(1));
  }

  GUM_TEST(ConfigurationLoadIsAtomic) {
    const auto filename = ConfigurationTestSuite::tempFile("loadIsAtomic");
    {
      std::ofstream f(filename);
      f << "[main]\nnumber = 12\nthis line is malformed\nflag = on\n";
    }

    gum::Configuration c(ConfigurationTestSuite::defaults());
    int                nbHooks = 0;
    c.addHook([&nbHooks](const gum::Configuration&) { ++nbHooks; });

    CHECK_THROWS_AS(c.load(filename), const gum::SyntaxError&);
    // nothing has been applied (not even the lines before the malformed one), nor reported
    CHECK_EQ(c.diff(), "");
    CHECK_EQ(nbHooks, 0);
    CHECK(c.takeNotices().empty());
    CHECK_EQ(ConfigurationTestSuite::readFile(filename),
             "[main]\nnumber = 12\nthis line is malformed\nflag = on\n");   // not rewritten

    std::filesystem::remove(filename);
  }

  GUM_TEST(ConfigurationGetValue) {
    gum::Configuration c("[s]\n### int :: an int\nn = 4\n### float :: a float\nx = 1e-6\n"
                         "### bool :: a bool\nb = no\n### a|B :: an enum\ne = b\n"
                         "### str :: a str\nt = text\n"
                         "### deprecated -> s.n :: deprecated after 1.0.0\nold = 0\n");

    CHECK_EQ(std::get< std::int64_t >(c.getValue("s", "n")), 4);
    CHECK_EQ(std::get< double >(c.getValue("s", "x")), 1e-6);
    CHECK_EQ(std::get< bool >(c.getValue("s", "b")), false);
    CHECK_EQ(std::get< std::string >(c.getValue("s", "e")), "B");
    CHECK_EQ(std::get< std::string >(c.getValue("s", "t")), "text");

    c.set("s", "b", "ON");
    CHECK_EQ(std::get< bool >(c.getValue("s", "b")), true);

    // a deprecated key gives the value of its replacement
    CHECK_EQ(std::get< std::int64_t >(c.getValue("s", "old")), 4);
    CHECK_EQ(c.takeNotices().size(), std::size_t(1));

    CHECK_THROWS_AS(c.getValue("s", "nokey"), const gum::SyntaxError&);
    CHECK_THROWS_AS(c.getValue("nosection", "n"), const gum::SyntaxError&);
  }

  GUM_TEST(ConfigurationMetaAndDescribe) {
    using Kind = gum::Configuration::Kind;
    gum::Configuration c(ConfigurationTestSuite::defaults());

    CHECK_EQ(gum::Configuration::kindName(Kind::INT), "int");
    CHECK_EQ(gum::Configuration::kindName(Kind::FLOAT), "float");
    CHECK_EQ(gum::Configuration::kindName(Kind::BOOL), "bool");
    CHECK_EQ(gum::Configuration::kindName(Kind::STR), "str");
    CHECK_EQ(gum::Configuration::kindName(Kind::ENUM), "enum");
    CHECK_EQ(gum::Configuration::kindName(Kind::DEPRECATED), "deprecated");

    const auto mode = c.meta("main", "mode");
    CHECK(mode.kind == Kind::ENUM);
    CHECK_EQ(mode.joinedValues(), "on|off|auto");
    CHECK_EQ(c.meta("main", "number").joinedValues(), "");

    // nothing customized: the whole configuration is displayed, after a comment
    CHECK_EQ(c.describe(), "# no customized property\n" + c.toString());
    c.set("main", "number", "9");
    CHECK_EQ(c.describe(), c.diff());
  }

  GUM_TEST(ConfigurationConcurrentAccess) {
    gum::Configuration c(ConfigurationTestSuite::defaults());

    std::atomic< bool >        ok{true};
    std::atomic< int >         nbHooks{0};
    std::vector< std::thread > threads;
    c.addHook([&nbHooks](const gum::Configuration& conf) {
      ++nbHooks;
      (void)conf.get("main", "number");
    });

    for (int t = 0; t < 4; ++t) {
      threads.emplace_back([&c, &ok, t] {
        for (int i = 0; i < 200; ++i) {
          try {
            if (t % 2 == 0) {
              c.set("main", "number", std::to_string(i));
            } else {
              const auto v = c.typed< std::int64_t >("main", "number");
              if (v < 0 || v >= 200) ok = false;
              (void)c.toString();
            }
          } catch (...) { ok = false; }
        }
      });
    }
    for (auto& th: threads)
      th.join();

    CHECK(ok.load());
    CHECK_EQ(nbHooks.load(), 400);
  }

  GUM_TEST(ConfigurationSingleton) {
    auto& c = gum::Configuration::instance();
    CHECK_EQ(&c, &gum::Configuration::instance());

    // the embedded defaults are the ones of defaults.ini
    CHECK(c.has("core", "maxNumberOfThreads"));
    CHECK(c.has("core", "jgumIndent"));
    CHECK(c.has("core", "allowModificationWhenSaving"));
    CHECK_EQ(
        c.doc("core", "maxNumberOfThreads"),
        "int :: default maximum number of threads used by aGrUM (-1 = adapted to the machine)");

    CHECK(!gum::Configuration::userFileName().empty());
  }

#ifndef GUM_FOR_SWIG
  GUM_TEST(ConfigurationOfAgrumDoesNotContainTheKeysOfPyAgrum) {
    // the sections of pyAgrum are added to the defaults of aGrUM only when pyAgrum is compiled
    auto& conf = gum::Configuration::instance();
    CHECK(conf.has("core", "maxNumberOfThreads"));
    CHECK(!conf.has("notebook", "node_bgcolor"));
    CHECK_EQ(gum::Configuration::userFileName(), "agrum.ini");
  }
#endif

  GUM_TEST(ConfigurationNoVisibleKeyStartsWithDefault) {
    for (const auto& entry: gum::Configuration::instance().schema()) {
      if (entry.meta.kind == gum::Configuration::Kind::DEPRECATED || entry.meta.deprecated)
        continue;
      CHECK_MESSAGE(entry.key.rfind("default_", 0) != 0,
                    entry.section << "." << entry.key << ": 'default' is implied in defaults.ini");
    }
  }

  GUM_TEST(ConfigurationDeprecatedKeysOfTheDefaultsAreWellFormed) {
    // nothing to check once the deprecated keys are removed from defaults.ini
    auto& conf = gum::Configuration::instance();
    for (const auto& entry: conf.schema()) {
      if (entry.meta.kind != gum::Configuration::Kind::DEPRECATED) continue;
      const auto name = entry.section + "." + entry.key;

      CHECK_MESSAGE(!entry.meta.doc.empty(), name << " has no message");
      REQUIRE_MESSAGE(conf.has(entry.meta.targetSection, entry.meta.targetKey),
                      name << " targets an unknown key");
      CHECK_MESSAGE(conf.meta(entry.meta.targetSection, entry.meta.targetKey).kind
                        != gum::Configuration::Kind::DEPRECATED,
                    name << " targets a deprecated key");
      CHECK_EQ(conf.get(entry.section, entry.key),
               conf.get(entry.meta.targetSection, entry.meta.targetKey));
    }
    conf.takeNotices();   // the accesses above have queued deprecation notices
  }

  GUM_TEST(ConfigurationSingletonAppliesTheNumberOfThreads) {
    auto&              conf   = gum::Configuration::instance();
    const unsigned int before = gum::getNumberOfThreads();

    {
      ConfigurationGuard scoped;
      conf.set("core", "maxNumberOfThreads", "3");
      CHECK_EQ(gum::getNumberOfThreads(), 3u);
      conf.set("core", "maxNumberOfThreads", "2");
      CHECK_EQ(gum::getNumberOfThreads(), 2u);

      // no hook: the configuration changes, not the library
      conf.set("core", "maxNumberOfThreads", "5", true);
      CHECK_EQ(gum::getNumberOfThreads(), 2u);
      conf.runHooks();
      CHECK_EQ(gum::getNumberOfThreads(), 5u);

      // a negative value gives back the number of threads provided by the machine
      conf.set("core", "maxNumberOfThreads", "-1");
      CHECK_GE(gum::getNumberOfThreads(), 1u);
    }
    gum::setNumberOfThreads(before);
  }

  GUM_TEST(ConfigurationUserHooksRunAfterTheBuiltInOnes) {
    auto& conf = gum::Configuration::instance();

    // a hook of the singleton cannot be removed: it must only capture what outlives the test
    ConfigurationTestSuite::seenThreads = 0;
    conf.addHook([](const gum::Configuration&) {
      ConfigurationTestSuite::seenThreads = gum::getNumberOfThreads();
    });
    // hooks are never called when registered, only after a change
    CHECK_EQ(ConfigurationTestSuite::seenThreads.load(), 0u);

    ConfigurationGuard guard;
    conf.set("core", "maxNumberOfThreads", "4");
    CHECK_EQ(ConfigurationTestSuite::seenThreads.load(), 4u);   // the built-in hook has already run
  }

  // ==========================================================================
  // several defaults sources (aGrUM, then pyAgrum) sharing sections
  // ==========================================================================

  GUM_TEST(ConfigurationSourcesShareASection) {
    gum::Configuration c{{"[a]\n### int :: from the first source\none = 1\n"
                          "[b]\n### str :: only in the first source\nx = y\n",
                          "first.ini"},
                         {"[c]\n### int :: a section of the second source\nz = 3\n"
                          "[a]\n### int :: added to a by the second source\ntwo = 2\n",
                          "second.ini"}};

    CHECK_EQ(c.get("a", "one"), "1");
    CHECK_EQ(c.get("a", "two"), "2");
    CHECK_EQ(c.get("b", "x"), "y");
    CHECK_EQ(c.get("c", "z"), "3");

    // the sections are in the order of their first appearance, the keys of a section are grouped
    // and the keys of the first source come first
    CHECK_EQ(c.sections(), std::vector< std::string >({"a", "b", "c"}));
    std::vector< std::string > keys;
    for (const auto& entry: c.schema())
      keys.push_back(entry.section + "." + entry.key);
    CHECK_EQ(keys, std::vector< std::string >({"a.one", "a.two", "b.x", "c.z"}));
    CHECK_EQ(c.toString(),
             "[a]         [c]\n"
             "  one = 1     z = 3\n"
             "  two = 2\n"
             "[b]\n"
             "  x = y");

    // a key of the second source is a key like any other
    c.set("a", "two", "5");
    CHECK_EQ(c.get("a", "two"), "5");
    CHECK_EQ(c.diff(), "[a]\n  two = 5");
    CHECK_EQ(c.doc("a", "two"), "int :: added to a by the second source");
    c.reset();
    CHECK_EQ(c.get("a", "two"), "2");
  }

  GUM_TEST(ConfigurationSourcesWithOneSourceAreTheSameAsTheTextConstructor) {
    const auto         text = ConfigurationTestSuite::defaults();
    gum::Configuration direct(text);
    gum::Configuration viaSources{{text, "defaults.ini"}};
    gum::Configuration withEmpty{{"", "empty.ini"}, {text, "defaults.ini"}, {"", "empty2.ini"}};

    CHECK_EQ(viaSources.toString(), direct.toString());
    CHECK_EQ(withEmpty.toString(), direct.toString());   // an empty source is ignored
    CHECK_EQ(withEmpty.sections(), direct.sections());
  }

  GUM_TEST(ConfigurationSourcesDeprecatedKeysCrossSources) {
    // an alias of the second source to a key of the first one, and an alias of the first source to
    // a key of the second one
    gum::Configuration c{
        {"[a]\n### int :: new key\nnewname = 1\n"
         "### deprecated -> a.latekey :: deprecated after 1.0.0\nolderfirst = 0\n",
         "first.ini"},
        {"[a]\n### deprecated -> a.newname :: deprecated after 1.0.0\noldname = 0\n"
         "### int :: key defined after its alias\nlatekey = 7\n",
         "second.ini"}};

    CHECK_EQ(c.get("a", "oldname"), "1");
    c.set("a", "oldname", "4");
    CHECK_EQ(c.get("a", "newname"), "4");
    CHECK_EQ(c.get("a", "olderfirst"), "7");
    CHECK_FALSE(c.takeNotices().empty());   // the deprecations are notified

    // the schema lists the aliases too, grouped in their section in the order of reading
    std::vector< std::string > keys;
    std::vector< std::string > aliases;
    for (const auto& entry: c.schema()) {
      keys.push_back(entry.key);
      if (entry.meta.kind == gum::Configuration::Kind::DEPRECATED) aliases.push_back(entry.key);
    }
    CHECK_EQ(keys, std::vector< std::string >({"newname", "olderfirst", "oldname", "latekey"}));
    CHECK_EQ(aliases, std::vector< std::string >({"olderfirst", "oldname"}));
    // while the rendering of the configuration only shows the keys carrying a value
    CHECK_EQ(c.toString(), "[a]               latekey = 7\n  newname = 4");
  }

  GUM_TEST(ConfigurationSourcesErrorsNameTheirOrigin) {
    // a section opened twice inside the second source: refused, with the origin and the line of the
    // second source
    try {
      gum::Configuration c{{"[a]\n### int :: x\nk = 1\n", "first.ini"},
                           {"[b]\n### int :: y\nl = 1\n\n[b]\n", "second.ini"}};
      FAIL("a section opened twice in a source must be refused");
    } catch (const gum::SyntaxError& e) {
      CHECK_EQ(e.filename(), "second.ini");
      CHECK_EQ(e.line(), gum::Size(5));
    }

    // a key defined by both sources: refused, the error is located in the second one and names the
    // first
    try {
      gum::Configuration c{{"[a]\n### int :: x\nk = 1\n", "first.ini"},
                           {"[a]\n### int :: x again\nk = 2\n", "second.ini"}};
      FAIL("a key defined twice must be refused");
    } catch (const gum::SyntaxError& e) {
      CHECK_EQ(e.filename(), "second.ini");
      CHECK_EQ(e.line(), gum::Size(3));
      CHECK_NE(e.errorContent().find("first.ini"), std::string::npos);
    }

    // a key outside of any section is still refused in the second source, even if the first one
    // ends inside a section
    CHECK_THROWS_AS((gum::Configuration{{"[a]\n### int :: x\nk = 1\n", "first.ini"},
                                        {"### int :: x\nl = 1\n", "second.ini"}}),
                    const gum::SyntaxError&);

    // a deprecated key of the second source pointing to an unknown key
    try {
      gum::Configuration c{
          {"[a]\n### int :: x\nk = 1\n", "first.ini"},
          {"[a]\n### deprecated -> a.nokey :: deprecated after 1.0.0\nold = 1\n", "second.ini"}};
      FAIL("an alias to an unknown key must be refused");
    } catch (const gum::SyntaxError& e) { CHECK_EQ(e.filename(), "second.ini"); }

    // a default of the second source violating its own type: the error names the second source
    try {
      gum::Configuration c{{"[a]\n### int :: x\nk = 1\n", "first.ini"},
                           {"[a]\n### int :: y\nl = abc\n", "second.ini"}};
      FAIL("a default which does not respect its type must be refused");
    } catch (const gum::InvalidArgument& e) {
      CHECK_NE(e.errorContent().find("second.ini"), std::string::npos);
    }
  }

  GUM_TEST(ConfigurationEmbeddedDefaultsAreTheSourcesOfTheLibrary) {
    // the singleton is built from the sources embedded by cmake: it must at least have the keys
    // of aGrUM, grouped by section whatever the sources
    auto&                      conf = gum::Configuration::instance();
    std::vector< std::string > seen;
    for (const auto& entry: conf.schema()) {
      if (seen.empty() || seen.back() != entry.section) {
        CHECK_EQ(std::count(seen.begin(), seen.end(), entry.section),
                 0);   // no section split in two
        seen.push_back(entry.section);
      }
    }
    CHECK(conf.has("core", "maxNumberOfThreads"));
  }

}   // namespace gum_tests
