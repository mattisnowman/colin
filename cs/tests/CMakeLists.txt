find_package(Qt6 REQUIRED COMPONENTS Test)

qt_add_executable(tst_section tst_section.cpp)
target_link_libraries(tst_section PRIVATE colin_cs_core Qt6::Test)

add_test(NAME tst_section COMMAND tst_section)

qt_add_executable(tst_cs_ui tst_cs_ui.cpp ../icons/cs_icons.qrc ${PROJECT_SOURCE_DIR}/icons/icons.qrc)
target_include_directories(tst_cs_ui PRIVATE ${PROJECT_SOURCE_DIR}/tests)
target_link_libraries(tst_cs_ui PRIVATE colin_cs_ui Qt6::Test)

add_test(NAME tst_cs_ui COMMAND tst_cs_ui)
