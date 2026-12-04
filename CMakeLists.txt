cmake_minimum_required(VERSION 3.22)

if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

project(
    Earthshine
    VERSION 0.1.0
    DESCRIPTION "Reference implementation of the Glenar et al. 2019 earthshine model"
    LANGUAGES CXX)

option(EARTHSHINE_BUILD_TESTS "Build the test suite" ${PROJECT_IS_TOP_LEVEL})
option(EARTHSHINE_BUILD_PYTHON "Build the Python bindings" OFF)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/bin")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/lib")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/lib")

add_compile_options("$<$<COMPILE_LANG_AND_ID:CXX,GNU,Clang,AppleClang>:-ffp-contract=off>")

add_library(earthshine_warnings INTERFACE)
if(MSVC)
    target_compile_options(earthshine_warnings INTERFACE /W4)
else()
    target_compile_options(
        earthshine_warnings
        INTERFACE -Wall
                  -Wextra
                  -Wpedantic
                  -Wshadow
                  -Wconversion
                  -Wsign-conversion
                  -Wdouble-promotion)
endif()

add_subdirectory(src)

if(EARTHSHINE_BUILD_PYTHON)
    find_package(
        Python 3.10 REQUIRED
        COMPONENTS Interpreter Development.Module ${SKBUILD_SABI_COMPONENT})

    execute_process(
        COMMAND "${Python_EXECUTABLE}" -m nanobind --cmake_dir
        OUTPUT_VARIABLE nanobind_ROOT
        OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
    find_package(nanobind CONFIG QUIET)

    if(NOT nanobind_FOUND)
        set(EARTHSHINE_DEP_VERSION_nanobind
            v3.1.0
            CACHE STRING "Tag of nanobind to fetch.")
        mark_as_advanced(EARTHSHINE_DEP_VERSION_nanobind)

        include(FetchContent)
        FetchContent_Declare(
            nanobind
            GIT_REPOSITORY https://github.com/wjakob/nanobind.git
            GIT_TAG ${EARTHSHINE_DEP_VERSION_nanobind}
            GIT_SHALLOW TRUE)
        FetchContent_MakeAvailable(nanobind)
    endif()

    add_subdirectory(python)
endif()

if(EARTHSHINE_BUILD_TESTS)
    enable_testing()

    find_package(GTest CONFIG QUIET)
    if(NOT GTest_FOUND)
        set(EARTHSHINE_DEP_VERSION_googletest
            v1.18.0
            CACHE STRING "Tag of GoogleTest to fetch.")
        mark_as_advanced(EARTHSHINE_DEP_VERSION_googletest)
        include(FetchContent)
        set(BUILD_GMOCK OFF)
        set(INSTALL_GTEST OFF)
        set(gtest_force_shared_crt ON)
        FetchContent_Declare(
            googletest
            GIT_REPOSITORY https://github.com/google/googletest.git
            GIT_TAG ${EARTHSHINE_DEP_VERSION_googletest}
            GIT_SHALLOW TRUE)
        FetchContent_MakeAvailable(googletest)
    endif()

    add_subdirectory(tests)
endif()
