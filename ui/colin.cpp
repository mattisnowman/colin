/***********************************************************
 * Colin
 *
 * Copyright (C) 2011 Matthias Rauter (matthias@rauter.it)
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 3
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, see
 *
 * http://www.gnu.org/licenses/.
 *
 * Author: Matthias Rauter
 *
 ***********************************************************/

#include "appearance.h"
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
#endif
    w.showMaximized();

    // start the preview thread and the event loop
    previewWidget::renderer->start();
    return a.exec();
}
