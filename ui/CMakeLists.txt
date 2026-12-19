# The program: windows, menus, drawing and printing.

qt_add_executable(Colin
    abstractcolintooltip.h
    appearance.cpp
    appearance.h
    catcher.cpp
    catcher.h
    closedialog.cpp
    closedialog.h
    clsselector.cpp
    clsselector.h
    colin.cpp
    colinicons.cpp
    colinicons.h
    colinpushbuttonpart.cpp
    colinpushbuttonpart.h
    colintooltip.cpp
    colintooltip.h
    colorsettingswidget.cpp
    colorsettingswidget.h
    ctabbar.cpp
    ctabbar.h
    ctoolbar.h
    cwidget.cpp
    cwidget.h
    drawselectionwidget.cpp
    drawselectionwidget.h
    dropdown.cpp
    dropdown.h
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
    nwidget.cpp
    nwidget.h
    objectmenu.cpp
    objectmenu.h
    page.cpp
    page.h
    previewrenderer.cpp
    previewrenderer.h
    previewwidget.cpp
    previewwidget.h
    resultvisualwidget.cpp
    resultvisualwidget.h
    savefile.cpp
    savefile.h
    scalepanel.cpp
    scalepanel.h
    scalewidget.cpp
    scalewidget.h
    selectorbox.h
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
    structprinter.cpp
    structprinter.h
    swidget.cpp
    swidget.h
    termovaluewidget.cpp
    termovaluewidget.h
    toolTipEater.h
    toolpanel.cpp
    toolpanel.h
    treedelegate.cpp
    treedelegate.h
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
    Qt6::Widgets
    Qt6::PrintSupport
    Qt6::Svg
)
set_target_properties(Colin PROPERTIES
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
    # not in the subfolder ui/ of the build directory
    RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}
)

if(EMSCRIPTEN)
    # the browser can't wait inside of exec() of a dialog or menu without it
    target_link_options(Colin PRIVATE -sASYNCIFY -Os)
    configure_file(index.html ${PROJECT_BINARY_DIR}/index.html COPYONLY)
    # Qt makes a page with its logo at the end of this folder: replace it after that
    cmake_language(DEFER CALL configure_file
        index.html ${PROJECT_BINARY_DIR}/Colin.html COPYONLY)
endif()
