// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef STARTQUICK_H
#define STARTQUICK_H

#include <QApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QQuickWindow>

#include "appearance.h"
#include "program.h"
#include "svgicons.h"
#ifdef Q_OS_WASM
#include "browsertab.h"
#endif

/* The same start for both programs, opens the files of the command line */
inline int startQuick(const char *name, const char *icon, const char *module, int &argc, char *argv[])
{
    QApplication a(argc, argv);                       // the icons need the style of the widgets
    QApplication::setOrganizationName("clazzes.org"); // for the settings
    QApplication::setApplicationName(name);
    QApplication::setWindowIcon(svgIcons::windowIcon(icon));
    appearance::instance().loadSettings();
    QQuickStyle::setStyle("Fusion");
    QQuickWindow::setTextRenderType(QQuickWindow::NativeTextRendering); // those of the system

    QQmlApplicationEngine engine;
    engine.loadFromModule(module, "Main");
    if(engine.rootObjects().isEmpty())
        return 1;
    program *p = engine.rootObjects().first()->property("program").value<program *>();
#ifdef Q_OS_WASM
    watchTab(p);
#endif
    for(const QString &path : a.arguments().mid(1)) // the first one is the program
        p->openPath(path);
    return a.exec();
}

#endif // STARTQUICK_H
