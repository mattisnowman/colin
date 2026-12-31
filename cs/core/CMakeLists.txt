# Everything that works without a window: the shapes and their formulas, the
# written calculation, undo and the file format. It must not use QtWidgets.

add_library(colin_cs_core STATIC
    corners.cpp
    corners.h
    coverage.cpp
    coverage.h
    editedsection.cpp
    editedsection.h
    part.cpp
    part.h
    report.cpp
    report.h
    section.cpp
    section.h
    unit.cpp
    unit.h
)
target_include_directories(colin_cs_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
# Gui only for QPainterPath and QUndoStack
target_link_libraries(colin_cs_core PUBLIC Qt6::Core Qt6::Gui)
