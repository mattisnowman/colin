# Unit tests of the solver (core/wgv.*). To build and run only the tests:
#
#     cmake --build ~/colin-build --target tst_wgv
#     ctest --test-dir ~/colin-build --output-on-failure
#
# The tests link the same library as Colin, built with the same flags. Only a
# debug build checks the assertions in core/.

find_package(Qt6 REQUIRED COMPONENTS Test)

qt_add_executable(tst_wgv tst_wgv.cpp)
target_link_libraries(tst_wgv PRIVATE colin_core Qt6::Test)
target_compile_definitions(tst_wgv PRIVATE EXAMPLES="${PROJECT_SOURCE_DIR}/examples")

add_test(NAME tst_wgv COMMAND tst_wgv)
