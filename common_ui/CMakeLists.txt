# What Colin and Colin-cs have in common in their windows. The icons are in the
# programs, see icons.qrc.

add_library(colin_common_ui STATIC
    abstractcolintooltip.h
    appearance.cpp
    appearance.h
    browsertab.h
    closedialog.cpp
    closedialog.h
    colintooltip.cpp
    colintooltip.h
    colorsettings.cpp
    colorsettings.h
    colorsettingswidget.cpp
    colorsettingswidget.h
    ctoolbar.h
    drawing.cpp
    drawing.h
    dropdown.cpp
    dropdown.h
    fileswindow.h
    newslabel.h
    objecttree.cpp
    objecttree.h
    opencell.h
    page.cpp
    page.h
    papersettings.cpp
    papersettings.h
    programwindow.cpp
    programwindow.h
    savedialog.cpp
    savedialog.h
    selectorbox.h
    settingsform.cpp
    settingsform.h
    settingspage.cpp
    settingspage.h
    shortcutsettings.cpp
    shortcutsettings.h
    shortcutsettingswidget.cpp
    shortcutsettingswidget.h
    startprogram.h
    svgicons.cpp
    svgicons.h
    tabbar.cpp
    tabbar.h
    texttooltip.h
    toolpanel.cpp
    toolpanel.h
    toolTipEater.h
    treerow.h
    viewporttooltip.cpp
    viewporttooltip.h
)
target_include_directories(colin_common_ui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(colin_common_ui PUBLIC Qt6::Widgets Qt6::Svg)
