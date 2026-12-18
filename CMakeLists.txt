# Build Colin outside of the source tree:
#
#     cmake -S /path/to/colin -B ~/colin-build -DCMAKE_PREFIX_PATH=/path/to/Qt6
#     cmake --build ~/colin-build --parallel
#     ctest --test-dir ~/colin-build
#
# CMAKE_PREFIX_PATH is only needed if Qt is not installed in a standard
# location. Add -DCMAKE_BUILD_TYPE=Debug for a debug build.
#
# Packages on Debian, Ubuntu and Mint: g++ cmake qt6-base-dev qt6-svg-dev
# and, only for the translations, qt6-tools-dev qt6-l10n-tools

cmake_minimum_required(VERSION 3.21)

project(Colin LANGUAGES CXX)

# single-config generators build without optimization if nothing is chosen
get_property(multi_config GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if(NOT multi_config AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Debug, Release, RelWithDebInfo or MinSizeRel" FORCE)
endif()

option(BUILD_TESTING "Build the unit tests of the solver" ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets PrintSupport Svg)
find_package(Qt6 QUIET OPTIONAL_COMPONENTS LinguistTools)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

if(MSVC)
    add_compile_options(/W3)
else()
    add_compile_options(-Wall -Wextra)
endif()

qt_add_executable(Colin
    src/abstractcolintooltip.h
    src/appearance.cpp
    src/appearance.h
    src/beammenu.cpp
    src/beammenu.h
    src/bmenu.cpp
    src/bmenu.h
    src/catcher.cpp
    src/catcher.h
    src/closedialog.cpp
    src/closedialog.h
    src/clsselector.cpp
    src/clsselector.h
    src/cmenu.cpp
    src/cmenu.h
    src/colin.cpp
    src/colin_namespace.h
    src/colinhmultibutton.cpp
    src/colinhmultibutton.h
    src/colinicons.cpp
    src/colinicons.h
    src/colinmenu.cpp
    src/colinmenu.h
    src/colinpushbuttonpart.cpp
    src/colinpushbuttonpart.h
    src/colintooltip.cpp
    src/colintooltip.h
    src/colinversion.cpp
    src/colinversion.h
    src/colorsettingswidget.cpp
    src/colorsettingswidget.h
    src/ctabbar.cpp
    src/ctabbar.h
    src/ctoolbar.h
    src/cwidget.cpp
    src/cwidget.h
    src/dloadmenu.cpp
    src/dloadmenu.h
    src/drawselectionwidget.cpp
    src/drawselectionwidget.h
    src/editmaterialdialog.cpp
    src/editmaterialdialog.h
    src/editprofiledialog.cpp
    src/editprofiledialog.h
    src/filelist.cpp
    src/filelist.h
    src/grid.cpp
    src/grid.h
    src/jmenu.cpp
    src/jmenu.h
    src/libsidebar.cpp
    src/libsidebar.h
    src/lmenu.cpp
    src/lmenu.h
    src/loadmenu.cpp
    src/loadmenu.h
    src/loadsetmenu.cpp
    src/loadsetmenu.h
    src/mainwindow.cpp
    src/mainwindow.h
    src/matrix.h
    src/miscsettingswidget.cpp
    src/miscsettingswidget.h
    src/momentmenu.cpp
    src/momentmenu.h
    src/newmaterialdialog.cpp
    src/newmaterialdialog.h
    src/newprofiledialog.cpp
    src/newprofiledialog.h
    src/nloadmenu.cpp
    src/nloadmenu.h
    src/nodemenu.cpp
    src/nodemenu.h
    src/nwidget.cpp
    src/nwidget.h
    src/polynom.h
    src/previewrenderer.cpp
    src/previewrenderer.h
    src/previewwidget.cpp
    src/previewwidget.h
    src/resultvisualwidget.cpp
    src/resultvisualwidget.h
    src/scalewidget.cpp
    src/scalewidget.h
    src/selectorbox.h
    src/shortcutsettings.cpp
    src/shortcutsettings.h
    src/shortcutsettingswidget.cpp
    src/shortcutsettingswidget.h
    src/structpainter.cpp
    src/structpainter.h
    src/structprinter.cpp
    src/structprinter.h
    src/swidget.cpp
    src/swidget.h
    src/tempmenu.cpp
    src/tempmenu.h
    src/termovaluewidget.cpp
    src/termovaluewidget.h
    src/toolTipEater.h
    src/treedelegate.cpp
    src/treedelegate.h
    src/treeview.cpp
    src/treeview.h
    src/undo_commands.cpp
    src/undo_commands.h
    src/undocommandmaker.cpp
    src/undocommandmaker.h
    src/unitsettings.cpp
    src/unitsettings.h
    src/viewmenu.cpp
    src/viewmenu.h
    src/viewmenu2.cpp
    src/viewmenu2.h
    src/viewport.cpp
    src/viewport.h
    src/viewportpresenter.cpp
    src/viewportpresenter.h
    src/viewportsettings.cpp
    src/viewportsettings.h
    src/viewporttooltip.cpp
    src/viewporttooltip.h
    src/wgv.cpp
    src/wgv.h
    src/wgv_abstract_tw.h
    src/wgv_beam.cpp
    src/wgv_beam.h
    src/wgv_bearing.cpp
    src/wgv_bearing.h
    src/wgv_bls.h
    src/wgv_cls.h
    src/wgv_element.h
    src/wgv_lib.cpp
    src/wgv_lib.h
    src/wgv_load.cpp
    src/wgv_load.h
    src/wgv_mat.h
    src/wgv_node.cpp
    src/wgv_node.h
    src/wgv_profile.h
    src/wgv_results.h
    src/wgv_tw.cpp
    src/wgv_tw.h
    src/xmlreader.cpp
    src/xmlreader.h
    src/xmlwriter.cpp
    src/xmlwriter.h
    src/zmenu.cpp
    src/zmenu.h
    icons/icons.qrc
)
target_link_libraries(Colin PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::PrintSupport
    Qt6::Svg
)
set_target_properties(Colin PROPERTIES
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
)

# Targets Colin_lupdate (updates the .ts files in src/) and Colin_lrelease
# (writes the .qm files to the build directory, part of every build).
if(Qt6LinguistTools_FOUND)
    set(translations src/colin_de.ts src/colin_it.ts)
    qt_add_lupdate(Colin TS_FILES ${translations})
    qt_add_lrelease(Colin TS_FILES ${translations})
endif()

if(BUILD_TESTING)
    enable_testing()
    add_subdirectory(tests)
endif()
