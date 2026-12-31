# The window of Colin, its drawing and tools.

# all but main() is a library, the tests use it too
qt_add_library(colin_app STATIC)
qt_add_qml_module(colin_app
    URI Colin
    DEPENDENCIES TARGET colin_common
    SOURCES
        calculationmarks.h
        calculationmatrix.h
        calculationpart.cpp
        calculationpart.h
        calculationsteps.cpp
        calculationsteps.h
        calculator.cpp
        calculator.h
        catcher.cpp
        catcher.h
        clipboard.cpp
        clipboard.h
        colinfile.cpp
        colinfile.h
        colinicons.cpp
        colinicons.h
        colinprogram.cpp
        colinprogram.h
        colinsettings.cpp
        colinsettings.h
        drawnbeams.cpp
        drawndiagrams.cpp
        drawnloads.cpp
        drawnmarks.cpp
        drawnnodes.cpp
        drawnstructure.cpp
        drawnstructure.h
        librarylist.cpp
        librarylist.h
        loadshapes.cpp
        loadshapes.h
        matrixmodel.cpp
        matrixmodel.h
        notebook.cpp
        notebook.h
        objectlists.h
        resultpixmap.cpp
        resultpixmap.h
        resultspicture.cpp
        resultspicture.h
        resulttables.cpp
        resulttables.h
        scales.cpp
        scales.h
        scalevalue.cpp
        scalevalue.h
        structuremodel.cpp
        structuremodel.h
        structureobjects.cpp
        structureobjects.h
        structureview.cpp
        structureview.h
        structureviews.cpp
        structureviews.h
        toolcursors.cpp
        toolcursors.h
        viewportsettings.cpp
        viewportsettings.h
    QML_FILES
        ColinActions.qml
        Main.qml
        drawing/Combinations.qml
        drawing/FilePage.qml
        drawing/HoverBox.qml
        drawing/ShownResults.qml
        drawing/Thermometer.qml
        drawing/ThermometerBox.qml
        drawing/ViewportFrame.qml
        menus/BeamMenu.qml
        menus/CombinationMenu.qml
        menus/CombinedSetMenu.qml
        menus/ContextMenus.qml
        menus/Form.qml
        menus/FormMenu.qml
        menus/LoadMenu.qml
        menus/LoadSetMenu.qml
        menus/NodeMenu.qml
        menus/ObjectMenu.qml
        menus/OtherLoadSets.qml
        pages/BeamSketch.qml
        pages/Brackets.qml
        pages/CalculationPage.qml
        pages/CalculationTitle.qml
        pages/ColinSettings.qml
        pages/Fraction.qml
        pages/LibraryList.qml
        pages/LibraryPage.qml
        pages/MatrixView.qml
        pages/SplitSketch.qml
        toolbar/DrawingAction.qml
        toolbar/DrawingPanel.qml
        toolbar/ScalePanel.qml
        toolbar/ViewPanel.qml
)
target_include_directories(colin_app PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(colin_app PUBLIC colin_core colin_common)

qt_add_executable(Colin main.cpp ${PROJECT_SOURCE_DIR}/icons/icons.qrc)
target_link_libraries(Colin PRIVATE colin_app colin_appplugin colin_commonplugin)
set_target_properties(Colin PROPERTIES
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
    RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}
)
