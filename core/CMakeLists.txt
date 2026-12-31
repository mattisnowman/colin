# Everything that works without a window: the structure and its solver,
# undo, the file format, the open files and the units.
#
# The library is linked by Colin and by the tests. It must not use QtWidgets or
# anything from app/, the missing include paths make sure of that.

add_library(colin_core STATIC
    colin_namespace.h
    loadvalue.cpp
    loadvalue.h
    matrix.h
    polynom.h
    undo_commands.h
    unitsettings.cpp
    unitsettings.h
    solver.cpp
    solver.h
    secondordersolver.cpp
    secondordersolver.h
    beam.cpp
    beam.h
    secondorderbeam.cpp
    secondorderbeam.h
    support.cpp
    support.h
    loadset.h
    combination.h
    element.h
    library.cpp
    library.h
    load.cpp
    load.h
    material.h
    node.h
    crosssection.h
    results.h
    standardcrosssections.h
    startedobject.cpp
    startedobject.h
    structure.cpp
    structure.h
    xmlreader.cpp
    xmlreader.h
    xmlwriter.cpp
    xmlwriter.h
)
target_include_directories(colin_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
# Gui only for QColor, QTransform, QPainterPath and QUndoStack
target_link_libraries(colin_core PUBLIC Qt6::Core Qt6::Gui)
qt_extract_metatypes(colin_core) # the tools of the namespace Colin are used in QML
