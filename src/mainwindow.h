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

#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QtGui/QMainWindow>
#include <QtGui/QToolBar>
#include <QtGui/QApplication>
#include <QtGui/QMenuBar>
#include <QtGui/QPushButton>
#include <QtGui/QStackedWidget>
#include <QtGui/QFileDialog>
#include <QtGui/QMessageBox>
#include <QtGui/QDockWidget>
#include <QtGui/QUndoView>
#include <QtGui/QClipboard>

#include "nwidget.h"   // start page
#include "swidget.h"   // settings
#include "ctabbar.h"   // tabs of the open files
#include "ctoolbar.h"  // toolbar
#include "viewmenu.h"  // scales of u, N, Q and M
#include "viewmenu2.h" // visible viewports, full screen
#include "lmenu.h"     // menu of the load action
#include "bmenu.h"     // menu of the bearing action
#include "jmenu.h"     // menu of the joint action
#include "cmenu.h"     // menu of the snap action
#include "zmenu.h"     // menu of the zoom action
#include "colintooltip.h"
#include "shortcutsettings.h"
#include "treeview.h"
#include "libsidebar.h"
#include "wgv.h"
#include "structprinter.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = 0);
    ~MainWindow();

    void keyPressEvent(QKeyEvent *e);
    void closeEvent(QCloseEvent *e);

    void autoOpen();

private:
    void init();
    void initToolBar();
    void initMenu();

public slots:
    void setTw(wgv_tw *tw);          // changes the current file
    void newT();                     // creates a new file
    void newTab();                   // shows the start page in a new tab
    void closeTab();                 // closes the current tab
    void settings();                 // shows the settings page
    void closeSettings();            // removes the settings page and destroys it
    void setCWidget(int i);          // selects the page of cStack
    void launchViewMenu2();          // opens viewm2
    void actionSelected(QAction *a); // connected with the action group of the toolbar,
                                     // sets viewPortSettings::toDraw

    void calculate();
    void calcFinished();

    void saveCurrent();
    void openT();
    void saveAsT();

    void launchToolTip();
    void aboutMe();
    void aboutQt();

    void selectAll();
    void invertSelection();
    void deselectAll();

    void zoomAll();

    void deleteSelection();

    void hideSideBars(const int &i);
    void fullScreen(const bool &on);

    void copy();
    void cut();
    void paste();

    void copyBase();
    void cutBase();

    void copyBase(const QPointF &p);

    void delLib();
    void activateLibDelButton();

    void print();

    void zoomIn();
    void zoomOut();

private:
    QStackedWidget *cStack; // the central widget, contains the pages below
    cToolBar *toolbar;      // the only toolbar, with all actions and menus
    cTabBar *tab;           // the tab bar, displays the open files

    cWidget *centralWidget;  // page with the viewports
    nWidget *newWidget;      // start page
    sWidget *settingsWidget; // settings page, only exists while it is open

    viewMenu *viewm;   // scales of u, N, Q and M
    viewMenu2 *viewm2; // visible viewports, full screen
    QAction *undoA,    // actions of the undo stack
        *redoA,
        *stdA,
        *snapA,
        *calcA;

    colinToolTip *toolBarTip,
        *calcInfo;

    QTimer *calcInfoHider;
    QDockWidget *treeSideBar;
    QDockWidget *historySideBar;
    QDockWidget *libSideBar;

    treeView *tV;

    wgv_tw *currentTw;

    QRect geometryBeforeFullScreen;
    bool wasMaximized;

    bool treeShown;
    bool propertysShown;
    bool historyShown;
    bool libShown;

    bool removeSelectionAfterCopy;
};

#endif // MAINWINDOW_H
