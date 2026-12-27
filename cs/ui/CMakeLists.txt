# The program: window, drawing and printing.

qt_add_executable(Colin-cs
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
    main.cpp
    mainwindow.cpp
    mainwindow.h
    parttree.cpp
    parttree.h
    sectionpainter.cpp
    sectionpainter.h
    ../icons/cs_icons.qrc
    ${PROJECT_SOURCE_DIR}/icons/icons.qrc
)
target_link_libraries(Colin-cs PRIVATE
    colin_cs_core
    colin_common_ui
    Qt6::PrintSupport
)
set_target_properties(Colin-cs PROPERTIES
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
    # not in the subfolder ui/ of the build directory
    RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}
)
