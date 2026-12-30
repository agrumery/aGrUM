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

cmake_minimum_required(VERSION 3.18)

if (NOT DEFINED CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type")
endif ()
set(BACKUP_CMAKE_INSTALL_PREFIX ${CMAKE_INSTALL_PREFIX})

include("VERSION.txt")
set(AGRUM_VERSION "${AGRUM_VERSION_MAJOR}.${AGRUM_VERSION_MINOR}.${AGRUM_VERSION_PATCH}")

project(agrum VERSION ${AGRUM_VERSION})

message(STATUS "** aGrUM Notification : cpp standard C++20")
set(CMAKE_CXX_STANDARD 20)

set(CMAKE_INSTALL_PREFIX ${BACKUP_CMAKE_INSTALL_PREFIX})


# options
# Combined with BUILD_PYTHON=ON, BUILD_SHARED_LIBS=ON is exercised only by
# the conda-forge recipe (build.sh/build.bat), which needs a real separate
# libagrumBASE/BN/... for external C++ consumers like otagrum to link
# against (find_package(aGrUM CONFIG)) without embedding their own private
# copy -- see Modules.agrum.cmake for the per-module split this enables.
# PyPI/wheelhouse builds always force pyAgrum static regardless of this
# option's default (ActBuilderPyAgrum.check_consistency): no benefit there,
# pip has no shared-prefix/find_package mechanism across wheels to exploit.
option(BUILD_SHARED_LIBS "build shared|static libs" ON)
option(BUILD_PYTHON "build python bindings" OFF)

set(AGRUM_SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/src)
set(AGRUM_BINARY_DIR ${CMAKE_CURRENT_BINARY_DIR})

list(APPEND CMAKE_MODULE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/src/cmake)

set(LIBAGRUM "agrum")
include(CompilOptions.agrum)
if (DEFINED USE_OPENMP)
    message(DEPRECATION "USE_OPENMP is deprecated after 3.5.1 and ignored, use GUM_THREADS=omp|stl instead")
    unset(USE_OPENMP CACHE)
endif ()

enable_testing()

# pyAgrum always uses the STL threads: OpenMP may deadlock after a fork() (multiprocessing in Python).
# To be set before include(threads): the definitions and links below reach every target.
if (BUILD_PYTHON)
    if (GUM_THREADS MATCHES "omp")
        message(STATUS "pyAgrum: GUM_THREADS=omp ignored, STL threads used")
    endif ()
    set(GUM_THREADS "stl" CACHE STRING "threads flavor std/omp" FORCE)
endif ()
include(threads)

# Toolchain-wide compile requirements, set via directory scope (add_compile_definitions /
# add_compile_options / link_libraries) instead of target_compile_definitions(agrumBASE PUBLIC ...):
# this way they reach every target under src/ and wrappers/ regardless of the
# target_link_libraries graph. Needed because pyAgrum leaf submodules (PRM/MRF/CN/ID/CM) no longer
# transitively re-link agrumBASE/agrumBN (see buildFileListsWithModules() in Modules.agrum.cmake) --
# re-embedding them collided with _pyagrum's PYGUM_PUBLIC dllexports on MSVC (LNK2005) -- so they can
# no longer inherit these through that PUBLIC link chain either.
# std::mutex is used unconditionally elsewhere in agrumBASE regardless of GUM_THREADS, so
# Threads::Threads must always be linked here -- not only under the "stl" flavor -- otherwise
# GUM_THREADS=omp builds fail to link pthread_mutex_* symbols on glibc < 2.34.
if (Threads_FOUND)
    link_libraries(Threads::Threads)
endif ()
if (GUM_THREADS MATCHES "stl")
    add_compile_definitions(GUM_THREADS_USE_STL)
elseif (GUM_THREADS MATCHES "omp")
    if (OpenMP_FOUND)
        link_libraries(OpenMP::OpenMP_CXX)
        add_compile_definitions(GUM_THREADS_USE_OMP)
    else ()
        message(WARNING "GUM_THREADS=omp but OpenMP was not found: aGrUM falls back to the stl thread flavor")
    endif ()
endif ()

if (BUILD_PYTHON)
    add_compile_definitions(GUM_FOR_SWIG)
endif ()

if (MSVC)
    add_compile_definitions(NOMINMAX _CRT_SECURE_NO_WARNINGS _CRT_NONSTDC_NO_DEPRECATE)
    add_compile_options(/bigobj)
    # C4251, C4275: members and bases without dll-interface, everywhere with GUM_PUBLIC. C4250: inherited by dominance.
    add_compile_options(/W3 /wd4251 /wd4275 /wd4250)
endif ()

if (NOT AGRUM_INLINE)
    add_compile_definitions(GUM_NO_INLINE)
endif ()

if (_AGRUM_CLANG_SUPPORTS_ASSUME_UNIQUE_VTABLES)
    add_compile_options("-fno-assume-unique-vtables")
endif ()

add_subdirectory(src)
add_subdirectory(wrappers)
