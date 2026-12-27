# Everything that works without a window: the structure and its solver,
# undo, the file format, the open files and the units.
#
# The library is linked by Colin and by the tests. It must not use QtWidgets or
# anything from ui/, the missing include paths make sure of that.

add_library(colin_core STATIC
    colin_namespace.h
    colinversion.cpp
    colinversion.h
    document.cpp
    document.h
    filelist.cpp
    filelist.h
    loadvalue.cpp
    loadvalue.h
    matrix.h
    polynom.h
    undo_commands.h
    undocommandmaker.cpp
    undocommandmaker.h
    unitsettings.cpp
    unitsettings.h
    solver.cpp
    solver.h
    beam.cpp
    beam.h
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
