find_package(Qt6 REQUIRED COMPONENTS Test)

qt_add_executable(tst_section tst_section.cpp)
target_link_libraries(tst_section PRIVATE colin_cs_core Qt6::Test)

add_test(NAME tst_section COMMAND tst_section)
