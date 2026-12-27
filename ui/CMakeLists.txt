# The program: windows, menus and drawing.

qt_add_executable(Colin
    calculationview.cpp
    calculationview.h
    catcher.cpp
    catcher.h
    closedialog.cpp
    closedialog.h
    combinationselector.cpp
    combinationselector.h
    colin.cpp
    colinicons.cpp
    colinicons.h
    colorsettingswidget.cpp
    colorsettingswidget.h
    cwidget.cpp
    cwidget.h
    drawselectionwidget.cpp
    drawselectionwidget.h
    filepage.cpp
    filepage.h
    formmenu.cpp
    formmenu.h
    grid.cpp
    grid.h
    libwidget.cpp
    libwidget.h
    loadsetmenu.cpp
    loadsetmenu.h
    mainwindow.cpp
    mainwindow.h
    matrixview.cpp
    matrixview.h
    notebook.cpp
    notebook.h
    objectmenu.cpp
    objectmenu.h
    page.cpp
    page.h
    resultpixmap.cpp
    resultpixmap.h
    scalepanel.cpp
    scalepanel.h
    scalewidget.cpp
    scalewidget.h
    selector.cpp
    selector.h
    selectorbutton.cpp
    selectorbutton.h
    settingsform.cpp
    settingsform.h
    shortcutsettings.cpp
    shortcutsettings.h
    shortcutsettingswidget.cpp
    shortcutsettingswidget.h
    structpainter.cpp
    structpainter.h
    swidget.cpp
    swidget.h
    termovaluewidget.cpp
    termovaluewidget.h
    treerows.h
    treeview.cpp
    treeview.h
    viewpanel.cpp
    viewpanel.h
    viewport.cpp
    viewport.h
    viewportpresenter.cpp
    viewportpresenter.h
    viewportsettings.cpp
    viewportsettings.h
    viewporttooltip.cpp
    viewporttooltip.h
    ${PROJECT_SOURCE_DIR}/icons/icons.qrc
)
target_link_libraries(Colin PRIVATE
    colin_core
    colin_common_ui
)
set_target_properties(Colin PROPERTIES
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
    # not in the subfolder ui/ of the build directory
    RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}
)
