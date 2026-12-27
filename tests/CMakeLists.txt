# Unit tests of the solver (core/solver.*). To build and run only the tests:
#
#     cmake --build ~/colin-build --target tst_structure
#     ctest --test-dir ~/colin-build --output-on-failure
#
# The tests link the same library as Colin, built with the same flags. Only a
# debug build checks the assertions in core/.

find_package(Qt6 REQUIRED COMPONENTS Test)

qt_add_executable(tst_structure tst_structure.cpp)
target_link_libraries(tst_structure PRIVATE colin_core Qt6::Test)
target_compile_definitions(tst_structure PRIVATE EXAMPLES="${PROJECT_SOURCE_DIR}/examples")

add_test(NAME tst_structure COMMAND tst_structure)
