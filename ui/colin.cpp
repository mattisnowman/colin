// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "appearance.h"
#ifdef Q_OS_WASM
#include "browsertab.h"
#endif
#include "mainwindow.h"
#include "toolTipEater.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    toolTipEater NomNomMampfMampf;
    a.installEventFilter(&NomNomMampfMampf);            // disable tooltips
    a.setAttribute(Qt::AA_DontShowIconsInMenus, false); // show icons in menus

    appearance::instance().loadSettings(); // light or dark

    // show the GUI
    MainWindow w;
#ifdef Q_OS_WASM
    w.setWindowFlag(Qt::FramelessWindowHint); // the page is the window
    watchTab(&w);
#endif
    w.showMaximized();

    return a.exec();
}
