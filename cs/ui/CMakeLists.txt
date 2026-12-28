# The program: window, drawing and printing. All but main() is a library, the
# tests use it too.

add_library(colin_cs_ui STATIC
    calculationpaper.cpp
    calculationpaper.h
    calculationview.cpp
    calculationview.h
    canvas.cpp
    canvas.h
    colors.cpp
    colors.h
    filepage.cpp
    filepage.h
    grid.cpp
    grid.h
    mainwindow.cpp
    mainwindow.h
    parttree.cpp
    parttree.h
    sectionpainter.cpp
    sectionpainter.h
    swidget.cpp
    swidget.h
)
target_include_directories(colin_cs_ui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(colin_cs_ui PUBLIC colin_cs_core colin_common_ui Qt6::PrintSupport)

qt_add_executable(Colin-cs main.cpp ../icons/cs_icons.qrc ${PROJECT_SOURCE_DIR}/icons/icons.qrc)
target_link_libraries(Colin-cs PRIVATE colin_cs_ui)
set_target_properties(Colin-cs PROPERTIES
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
    # not in the subfolder ui/ of the build directory
    RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}
)
