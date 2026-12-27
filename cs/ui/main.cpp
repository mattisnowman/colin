// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include <QApplication>

#include "appearance.h"
#ifdef Q_OS_WASM
#include "browsertab.h"
#endif
#include "mainwindow.h"
#include "toolTipEater.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    QApplication::setOrganizationName("clazzes.org"); // for the settings
    QApplication::setApplicationName("Colin-cs");
    toolTipEater eater;
    a.installEventFilter(&eater);                       // disable tooltips
    a.setAttribute(Qt::AA_DontShowIconsInMenus, false); // show icons in menus

    appearance::instance().loadSettings(); // light or dark

    MainWindow w;
#ifdef Q_OS_WASM
    w.setWindowFlag(Qt::FramelessWindowHint); // the page is the window
    watchTab(&w);
#endif
    w.showMaximized();
    for(const QString &path : a.arguments().mid(1)) // the first one is the program
        w.open(path);

    return a.exec();
}
