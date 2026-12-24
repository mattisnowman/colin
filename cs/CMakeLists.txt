# Colin-cs: draws cross sections and calculates them like on paper.

find_package(Qt6 REQUIRED COMPONENTS PrintSupport)

add_subdirectory(core)
add_subdirectory(ui)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
