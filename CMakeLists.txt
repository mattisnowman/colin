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
#
# For the browser, with Qt for WebAssembly, the desktop Qt of the same version
# and the Emscripten version that belongs to it (5.0.5 for Qt 6.12.1):
#
#     source /path/to/emsdk/emsdk_env.sh
#     sh /path/to/Qt/wasm_singlethread/bin/qt-cmake -S /path/to/colin \
#         -B ~/colin-build-wasm -DQT_HOST_PATH=/path/to/Qt/gcc_64 -DBUILD_TESTING=OFF
#     cmake --build ~/colin-build-wasm --parallel
#     python3 -m http.server --bind 127.0.0.1 --directory ~/colin-build-wasm
#
# and open http://localhost:8000

cmake_minimum_required(VERSION 3.21)

project(Colin LANGUAGES CXX)

# single-config generators build without optimization if nothing is chosen
get_property(multi_config GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if(NOT multi_config AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Debug, Release, RelWithDebInfo or MinSizeRel" FORCE)
endif()

option(BUILD_TESTING "Build the unit tests of the solver" ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets PrintSupport Svg)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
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
