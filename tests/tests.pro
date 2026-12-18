# Unit tests of the solver (src/wgv.*). Build them outside of the source tree:
#
#     mkdir ~/colin-tests && cd ~/colin-tests
#     qmake /path/to/colin/tests/tests.pro && make && ./tst_wgv
#
TEMPLATE = app
TARGET = tst_wgv
QT += core gui testlib
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets
CONFIG += testcase console
CONFIG -= app_bundle

# without QT_NO_DEBUG the solver prints all its matrices
DEFINES += QT_NO_DEBUG QT_FORCE_ASSERTS

SRC = $$PWD/../src
INCLUDEPATH += $$SRC

HEADERS += $$SRC/matrix.h \
    $$SRC/undo_commands.h \
    $$SRC/undocommandmaker.h \
    $$SRC/wgv.h \
    $$SRC/wgv_abstract_tw.h \
    $$SRC/wgv_lib.h \
    $$SRC/wgv_tw.h
SOURCES += tst_wgv.cpp \
    $$SRC/undo_commands.cpp \
    $$SRC/undocommandmaker.cpp \
    $$SRC/wgv.cpp \
    $$SRC/wgv_beam.cpp \
    $$SRC/wgv_bearing.cpp \
    $$SRC/wgv_lib.cpp \
    $$SRC/wgv_load.cpp \
    $$SRC/wgv_node.cpp \
    $$SRC/wgv_tw.cpp
