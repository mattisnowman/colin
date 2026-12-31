# Build Colin outside of the source tree:
#
#     cmake -S /path/to/colin -B ~/colin-build -DCMAKE_PREFIX_PATH=/path/to/Qt6
#     cmake --build ~/colin-build --parallel
#     ctest --test-dir ~/colin-build
#
# CMAKE_PREFIX_PATH is only needed if Qt is not installed in a standard
# location. Add -DCMAKE_BUILD_TYPE=Debug for a debug build.
#
# Qt has to be 6.12 or later with its add-on Canvas Painter. The one of Ubuntu 26.04
# is older, the installer of Qt has both.
#
# For the browser: publish-web.sh builds in ~/colin-build-wasm and uploads the
# result. To try a change on this computer after the first run:
#
#     cmake --build ~/colin-build-wasm
#     python3 -m http.server --bind 127.0.0.1 --directory ~/colin-build-wasm
#
# and open http://localhost:8000/Colin.html or http://localhost:8000/Colin-cs.html

cmake_minimum_required(VERSION 3.21)

project(Colin LANGUAGES CXX)

# single-config generators build without optimization if nothing is chosen
get_property(multi_config GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if(NOT multi_config AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Debug, Release, RelWithDebInfo or MinSizeRel" FORCE)
endif()

option(BUILD_TESTING "Build the unit tests of the solver" ON)

find_package(Qt6 6.12 REQUIRED COMPONENTS Core Gui Widgets Svg Qml Quick QuickControls2 CanvasPainter)
qt_policy(SET QTP0001 NEW) # where the QML files are found
qt_policy(SET QTP0004 NEW) # the folders of a module see all its types
qt_policy(SET QTP0005 NEW) # QML modules depend on targets

set(QT_QML_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/qml) # all modules in one folder, where they find each other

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
add_subdirectory(common)
add_subdirectory(app)

if(BUILD_TESTING)
    enable_testing()
    add_subdirectory(tests)
endif()

add_subdirectory(cs)

if(EMSCRIPTEN)
    foreach(program Colin Colin-cs)
        # ASYNCIFY: exec() can wait in the browser, the stacks of QML do not fit into the usual 4 kB
        # EXIT_RUNTIME: the page is told when the program ends
        target_link_options(${program} PRIVATE -sASYNCIFY -sASYNCIFY_STACK_SIZE=1000000 -sEXIT_RUNTIME=1 -Os)
        # instead of the page with the logo of Qt
        string(MAKE_C_IDENTIFIER ${program}_entry entry)
        configure_file(common/page.html ${program}.html @ONLY)
    endforeach()
endif()
