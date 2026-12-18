# Everything that works without a window: the structure and its solver (wgv*),
# undo, the file format, the open files and the units.
#
# The library is linked by Colin and by the tests. It must not use QtWidgets or
# anything from ui/, the missing include paths make sure of that.

add_library(colin_core STATIC
    colin_namespace.h
    colinversion.cpp
    colinversion.h
    filelist.cpp
    filelist.h
    loadvalue.cpp
    loadvalue.h
    matrix.h
    polynom.h
    undo_commands.cpp
    undo_commands.h
    undocommandmaker.cpp
    undocommandmaker.h
    unitsettings.cpp
    unitsettings.h
    wgv.cpp
    wgv.h
    wgv_abstract_tw.h
    wgv_beam.cpp
    wgv_beam.h
    wgv_bearing.cpp
    wgv_bearing.h
    wgv_bls.h
    wgv_cls.h
    wgv_element.h
    wgv_lib.cpp
    wgv_lib.h
    wgv_load.cpp
    wgv_load.h
    wgv_mat.h
    wgv_node.cpp
    wgv_node.h
    wgv_profile.h
    wgv_results.h
    wgv_tw.cpp
    wgv_tw.h
    xmlreader.cpp
    xmlreader.h
    xmlwriter.cpp
    xmlwriter.h
)
target_include_directories(colin_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
# Gui only for QColor, QTransform, QPainterPath and QUndoStack
target_link_libraries(colin_core PUBLIC Qt6::Core Qt6::Gui)
