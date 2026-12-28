// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef STARTPROGRAM_H
#define STARTPROGRAM_H

#include <QApplication>
#include <QFileInfo>

#include "appearance.h"
#ifdef Q_OS_WASM
#include "browsertab.h"
#endif
#include "toolTipEater.h"

/* main() of both programs, opens the files of the command line */
template <class Window>
int startProgram(const QString &name, int argc, char *argv[])
{
    QApplication a(argc, argv);
    QApplication::setOrganizationName("clazzes.org"); // for the settings
    QApplication::setApplicationName(name);
    toolTipEater NomNomMampfMampf;
    a.installEventFilter(&NomNomMampfMampf);            // disable tooltips
    a.setAttribute(Qt::AA_DontShowIconsInMenus, false); // show icons in menus

    appearance::instance().loadSettings(); // light or dark

    Window w;
#ifdef Q_OS_WASM
    w.setWindowFlag(Qt::FramelessWindowHint); // the page is the window
    watchTab(&w);
#endif
    w.showMaximized();
    for(const QString &path : a.arguments().mid(1)) // the first one is the program
    {
        const QFileInfo file(path);
        w.open(file.exists() ? file.canonicalFilePath() : path);
    }

    return a.exec();
}

#endif // STARTPROGRAM_H
