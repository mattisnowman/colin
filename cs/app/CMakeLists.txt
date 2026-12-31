# The window of Colin-cs, its drawing and tools.

qt_add_library(colin_cs_app STATIC)
qt_add_qml_module(colin_cs_app
    URI ColinCs
    DEPENDENCIES TARGET colin_common
    SOURCES
        calculationpaper.cpp
        calculationpaper.h
        calculationreport.cpp
        calculationreport.h
        colors.cpp
        colors.h
        csfile.cpp
        csfile.h
        csprogram.cpp
        csprogram.h
        cssettings.cpp
        cssettings.h
        drawnsection.cpp
        drawnsection.h
        partmodel.cpp
        partmodel.h
        sectionview.cpp
        sectionview.h
    QML_FILES
        CalculationPage.qml
        CsActions.qml
        CsSettings.qml
        FilePage.qml
        Main.qml
)
target_include_directories(colin_cs_app PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(colin_cs_app PUBLIC colin_cs_core colin_common)

qt_add_executable(Colin-cs main.cpp ../icons/cs_icons.qrc ${PROJECT_SOURCE_DIR}/icons/icons.qrc)
target_link_libraries(Colin-cs PRIVATE colin_cs_app colin_cs_appplugin colin_commonplugin)
set_target_properties(Colin-cs PROPERTIES
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
    RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}
)
