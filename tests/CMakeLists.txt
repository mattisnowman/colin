# Unit tests of the solver (src/wgv.*). To build and run only the tests:
#
#     cmake --build ~/colin-build --target tst_wgv
#     ctest --test-dir ~/colin-build --output-on-failure

find_package(Qt6 REQUIRED COMPONENTS Test)

set(src ${PROJECT_SOURCE_DIR}/src)

qt_add_executable(tst_wgv
    tst_wgv.cpp
    ${src}/matrix.h
    ${src}/undo_commands.cpp
    ${src}/undo_commands.h
    ${src}/undocommandmaker.cpp
    ${src}/undocommandmaker.h
    ${src}/wgv.cpp
    ${src}/wgv.h
    ${src}/wgv_abstract_tw.h
    ${src}/wgv_beam.cpp
    ${src}/wgv_bearing.cpp
    ${src}/wgv_lib.cpp
    ${src}/wgv_lib.h
    ${src}/wgv_load.cpp
    ${src}/wgv_node.cpp
    ${src}/wgv_tw.cpp
    ${src}/wgv_tw.h
)
target_include_directories(tst_wgv PRIVATE ${src})
# without QT_NO_DEBUG the solver prints all its matrices
target_compile_definitions(tst_wgv PRIVATE QT_NO_DEBUG QT_FORCE_ASSERTS)
target_link_libraries(tst_wgv PRIVATE Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Test)

add_test(NAME tst_wgv COMMAND tst_wgv)
