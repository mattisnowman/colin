# Unit tests of the solver (core/solver.*), and tst_ui: it uses the window like a
# user, with the mouse and the keyboard. To build and run only the tests:
#
#     cmake --build ~/colin-build --target tst_structure tst_secondorder tst_ui
#     ctest --test-dir ~/colin-build --output-on-failure
#
# The tests link the same library as Colin, built with the same flags. Only a
# debug build checks the assertions in core/.

find_package(Qt6 REQUIRED COMPONENTS Test)

qt_add_executable(tst_structure tst_structure.cpp)
target_link_libraries(tst_structure PRIVATE colin_core Qt6::Test)
target_compile_definitions(tst_structure PRIVATE EXAMPLES="${PROJECT_SOURCE_DIR}/examples")

add_test(NAME tst_structure COMMAND tst_structure)

qt_add_executable(tst_secondorder tst_secondorder.cpp)
target_link_libraries(tst_secondorder PRIVATE colin_core Qt6::Test)

add_test(NAME tst_secondorder COMMAND tst_secondorder)

qt_add_executable(tst_ui tst_ui.cpp ${PROJECT_SOURCE_DIR}/icons/icons.qrc)
target_link_libraries(tst_ui PRIVATE colin_ui Qt6::Test)
target_compile_definitions(tst_ui PRIVATE EXAMPLES="${PROJECT_SOURCE_DIR}/examples")

add_test(NAME tst_ui COMMAND tst_ui)
