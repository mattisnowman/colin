# Build Colin outside of the source tree:
#
#     cmake -S /path/to/colin -B ~/colin-build -DCMAKE_PREFIX_PATH=/path/to/Qt6
#     cmake --build ~/colin-build --parallel
#     ctest --test-dir ~/colin-build
#
# CMAKE_PREFIX_PATH is only needed if Qt is not installed in a standard
# location. Add -DCMAKE_BUILD_TYPE=Debug for a debug build.
#
# Packages on Debian, Ubuntu and Mint: g++ cmake qt6-base-dev qt6-svg-dev
# and, only for the translations, qt6-tools-dev qt6-l10n-tools

cmake_minimum_required(VERSION 3.21)

project(Colin LANGUAGES CXX)

# single-config generators build without optimization if nothing is chosen
get_property(multi_config GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if(NOT multi_config AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Debug, Release, RelWithDebInfo or MinSizeRel" FORCE)
endif()

option(BUILD_TESTING "Build the unit tests of the solver" ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets PrintSupport Svg)
find_package(Qt6 QUIET OPTIONAL_COMPONENTS LinguistTools)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

if(MSVC)
    add_compile_options(/W3)
else()
    add_compile_options(-Wall -Wextra)
endif()

add_subdirectory(core)
add_subdirectory(ui)

if(BUILD_TESTING)
    enable_testing()
    add_subdirectory(tests)
endif()
