# The program: windows, menus, drawing and printing.

qt_add_executable(Colin
    abstractcolintooltip.h
    appearance.cpp
    appearance.h
    beammenu.cpp
    beammenu.h
    catcher.cpp
    catcher.h
    closedialog.cpp
    closedialog.h
    clsselector.cpp
    clsselector.h
    colin.cpp
    colinhmultibutton.cpp
    colinhmultibutton.h
    colinicons.cpp
    colinicons.h
    colinmenu.cpp
    colinmenu.h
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
    dloadmenu.cpp
    dloadmenu.h
    drawselectionwidget.cpp
    drawselectionwidget.h
    dropdown.cpp
    dropdown.h
    editmaterialdialog.cpp
    editmaterialdialog.h
    editprofiledialog.cpp
    editprofiledialog.h
    grid.cpp
    grid.h
    libsidebar.cpp
    libsidebar.h
    loadmenu.cpp
    loadmenu.h
    loadsetmenu.cpp
    loadsetmenu.h
    mainwindow.cpp
    mainwindow.h
    miscsettingswidget.cpp
    miscsettingswidget.h
    momentmenu.cpp
    momentmenu.h
    newmaterialdialog.cpp
    newmaterialdialog.h
    newprofiledialog.cpp
    newprofiledialog.h
    nloadmenu.cpp
    nloadmenu.h
    nodemenu.cpp
    nodemenu.h
    nwidget.cpp
    nwidget.h
    previewrenderer.cpp
    previewrenderer.h
    previewwidget.cpp
    previewwidget.h
    resultvisualwidget.cpp
    resultvisualwidget.h
    scalepanel.cpp
    scalepanel.h
    scalewidget.cpp
    scalewidget.h
    selectorbox.h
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
    tempmenu.cpp
    tempmenu.h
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

# Targets Colin_lupdate (updates the .ts files in ui/) and Colin_lrelease
# (writes the .qm files to the build directory, part of every build). The
# translations of core/ are in the same files.
if(Qt6LinguistTools_FOUND)
    set(translations colin_de.ts colin_it.ts)
    get_target_property(ui_sources Colin SOURCES)
    get_target_property(core_sources colin_core SOURCES)
    list(TRANSFORM core_sources PREPEND ${PROJECT_SOURCE_DIR}/core/)
    qt_add_lupdate(Colin TS_FILES ${translations} SOURCES ${ui_sources} ${core_sources})
    qt_add_lrelease(Colin TS_FILES ${translations})
endif()
