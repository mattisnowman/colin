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
    ctoolbar.h
    dropdown.cpp
    dropdown.h
    fileswindow.h
    gridlines.cpp
    gridlines.h
    newslabel.h
    opencell.h
    programwindow.cpp
    programwindow.h
    savedialog.cpp
    savedialog.h
    selectorbox.h
    shortcutsettings.cpp
    shortcutsettings.h
    startprogram.h
    svgicons.cpp
    svgicons.h
    tabbar.cpp
    tabbar.h
    toolpanel.cpp
    toolpanel.h
    toolTipEater.h
)
target_include_directories(colin_common_ui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(colin_common_ui PUBLIC Qt6::Widgets Qt6::Svg)
