# What Colin and Colin-cs share: the window with files and actions, settings, icons, and
# the shapes and QML parts of the drawings.

qt_add_library(colin_common STATIC)
set_source_files_properties(window/OpenFields.qml window/WindowSettings.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
qt_add_qml_module(colin_common
    URI Common
    DEPENDENCIES QtQuick
    SOURCES
        appearance.cpp
        appearance.h
        browsertab.h
        colorsettings.cpp
        colorsettings.h
        drawing.cpp
        drawing.h
        drawingitem.cpp
        drawingitem.h
        drawingparts.h
        drawingview.h
        icons.cpp
        icons.h
        objectlist.h
        objectmodel.cpp
        objectmodel.h
        objecttip.h
        papersettings.cpp
        papersettings.h
        pictureitem.cpp
        pictureitem.h
        program.cpp
        program.h
        settingsmodel.cpp
        settingsmodel.h
        shapes.cpp
        shapes.h
        shortcuts.cpp
        shortcuts.h
        startquick.h
        svgicons.cpp
        svgicons.h
    QML_FILES
        controls/ChoiceBox.qml
        controls/Icon.qml
        controls/MouseTip.qml
        controls/NumberDialog.qml
        controls/ObjectTip.qml
        controls/ObjectTree.qml
        controls/PictureButton.qml
        controls/QuestionDialog.qml
        controls/TipPanel.qml
        drawing/ArcArrow.qml
        drawing/Arrow.qml
        drawing/DrawingBackground.qml
        drawing/MouseMarks.qml
        menus/AboutMenu.qml
        menus/ActionItem.qml
        menus/FileMenu.qml
        menus/PictureItem.qml
        pages/PageList.qml
        pages/PageTitle.qml
        pages/PaperPage.qml
        pages/ProgramPage.qml
        pages/SettingRow.qml
        pages/SettingsPage.qml
        pages/ShortcutList.qml
        toolbar/ActionButton.qml
        toolbar/DropDown.qml
        toolbar/SnapPanel.qml
        toolbar/ToolBarButton.qml
        toolbar/ToolBarGroup.qml
        toolbar/ToolBarTip.qml
        toolbar/ToolPanel.qml
        window/FileQuestions.qml
        window/FileTabs.qml
        window/FileView.qml
        window/NewsPanel.qml
        window/OpenFields.qml
        window/ProgramAction.qml
        window/ProgramActions.qml
        window/ProgramWindow.qml
        window/QuitDialog.qml
        window/WindowSettings.qml
)
target_include_directories(colin_common PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(colin_common
    PUBLIC Qt6::Widgets Qt6::Svg Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::CanvasPainter
)
