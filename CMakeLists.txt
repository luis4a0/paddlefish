# Copyright (c) 2022 Luis Peñaranda. All rights reserved.
#
# This file is part of paddlefish.
#
# Paddlefish is free software: you can redistribute it and/or modify
# it under the terms of the GNU Lesser General Public License as published by
# the Free Software Foundation, either version 2.1 of the License, or
# (at your option) any later version.
#
# Paddlefish is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU Lesser General Public License for more details.
#
# You should have received a copy of the GNU Lesser General Public License
# along with paddlefish.  If not, see <http://www.gnu.org/licenses/>.

cmake_minimum_required(VERSION 3.16)

project(paddlefish
        DESCRIPTION "PDF creation library"
        VERSION 1.0.0
        LANGUAGES CXX)

option(BUILD_SHARED_LIBS "Build shared libraries" ON)
option(PADDLEFISH_BUILD_EXAMPLES "Build examples" OFF)
option(PADDLEFISH_BUILD_TESTS "Build tests" OFF)
option(PADDLEFISH_USE_ZLIB "Use zlib" ON)
option(PADDLEFISH_USE_STB_TRUETYPE "Use STB TrueType library" ON)
option(PADDLEFISH_USE_STB_IMAGE "Use STB Image library" ON)

if(BUILD_SHARED_LIBS)
    set(PADDLEFISH_LIB_TYPE "SHARED")
else(BUILD_SHARED_LIBS)
    set(PADDLEFISH_LIB_TYPE "STATIC")
endif(BUILD_SHARED_LIBS)

if(WIN32)
    add_definitions(-DPADDLEFISH_WINDOWS)
elseif(APPLE)
    add_definitions(-DPADDLEFISH_MACOS)
elseif(${CMAKE_SYSTEM_NAME} STREQUAL "Linux")
    add_definitions(-DPADDLEFISH_LINUX)
elseif(${CMAKE_SYSTEM_NAME} STREQUAL "FreeBSD")
    add_definitions(-DPADDLEFISH_FREEBSD)
else()
    message(WARNING "Unknown platform '${CMAKE_SYSTEM_NAME}'")
endif()

if(NOT MSVC)
    add_compile_options(-Wall)
    add_compile_options(-pedantic)
endif(NOT MSVC)

if("${CMAKE_CXX_COMPILER_ID}" MATCHES "GNU")
    add_compile_options(-Wno-attributes)
endif("${CMAKE_CXX_COMPILER_ID}" MATCHES "GNU")

add_compile_options(-DPADDLEFISH_VERSION_MAJOR=${PROJECT_VERSION_MAJOR})
add_compile_options(-DPADDLEFISH_VERSION_MINOR=${PROJECT_VERSION_MINOR})
add_compile_options(-DPADDLEFISH_VERSION_PATCH=${PROJECT_VERSION_PATCH})
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED TRUE)
set(CMAKE_CXX_EXTENSIONS OFF)

include(GNUInstallDirs)

add_subdirectory(src)

# enable_testing() must come before add_subdirectory(examples) so that the
# example tests are written to the CTestTestfile.
if(PADDLEFISH_BUILD_TESTS)
    enable_testing()
endif(PADDLEFISH_BUILD_TESTS)

if(PADDLEFISH_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif(PADDLEFISH_BUILD_EXAMPLES)

if(PADDLEFISH_BUILD_TESTS)
    add_subdirectory(tests)
endif(PADDLEFISH_BUILD_TESTS)

install(TARGETS paddlefish
    EXPORT paddlefishTargets
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(DIRECTORY resources/ DESTINATION ${CMAKE_INSTALL_DATADIR}/paddlefish/resources)

include(CMakePackageConfigHelpers)

write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/paddlefishConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion)

configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/paddlefishConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/paddlefishConfig.cmake"
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/paddlefish)

install(EXPORT paddlefishTargets
    FILE paddlefishTargets.cmake
    NAMESPACE paddlefish::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/paddlefish)

install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/paddlefishConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/paddlefishConfigVersion.cmake"
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/paddlefish)

set(PADDLEFISH_PC_REQUIRES_PRIVATE "")
if(PADDLEFISH_USE_ZLIB)
    set(PADDLEFISH_PC_REQUIRES_PRIVATE "zlib")
endif()

configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/paddlefish.pc.in"
    "${CMAKE_CURRENT_BINARY_DIR}/paddlefish.pc"
    @ONLY)

install(FILES "${CMAKE_CURRENT_BINARY_DIR}/paddlefish.pc"
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/pkgconfig)

# Versioned files for the Windows packaging scripts (packaging/windows/
# package.ps1 compiles and packs the generated copies). The MSIX identity
# carries a fourth component, which is always 0. WIN32 only: the distro
# source tarballs (Arch, RPM) exclude packaging/ entirely, so an
# unconditional configure_file would break their builds.
if(WIN32)
    set(PADDLEFISH_VERSION_MSIX "${PROJECT_VERSION}.0")

    configure_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/packaging/windows/paddlefish-info.cpp.in"
        "${CMAKE_CURRENT_BINARY_DIR}/packaging/windows/paddlefish-info.cpp"
        @ONLY)

    configure_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/packaging/windows/Package.appxmanifest.in"
        "${CMAKE_CURRENT_BINARY_DIR}/packaging/windows/Package.appxmanifest"
        @ONLY)
endif(WIN32)
