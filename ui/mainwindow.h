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

#include <QMainWindow>
#include <QActionGroup>
#include <QToolButton>
#include <QToolBar>
#include <QApplication>
#include <QMenuBar>
#include <QPushButton>
#include <QStackedWidget>
#include <QFileDialog>
#include <QMessageBox>
#include <QDockWidget>
#include <QUndoView>
#include <QClipboard>

#include "nwidget.h"    // start page
#include "swidget.h"    // settings
#include "ctabbar.h"    // tabs of the open files
#include "ctoolbar.h"   // toolbar
#include "toolpanel.h"  // drop-down panels of the tools
#include "scalepanel.h" // scales of u, P and M
#include "viewpanel.h"  // visible viewports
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
    void initActions();
    void initToolBar();
    void initMenu();

    // oldName: see shortcutSettings::addAction()
    QAction *newAction(const QString &id, const QString &name, const QIcon &icon, const QKeySequence &shortcut,
                       bool needsFile, const QObject *receiver = 0, const char *slot = 0, const QString &oldName = QString());
    QAction *newTool(const QString &id, const QString &name, const Colin::Action &tool, const QKeySequence &shortcut,
                     const QString &description, const QString &oldName = QString());
    QAction *newDockAction(const QString &id, const QString &name, QDockWidget *dock);

    // drop-down panels of the toolbar
    QToolButton *toolButton(const QString &id) const;
    void addPanel(const QString &id, dropDown *panel, const QToolButton::ToolButtonPopupMode &mode);
    void newToolPanel(const QString &id, const toolPanel::Mode &mode,
                      const QList<QPair<Colin::Action, QString>> &members, const int &family = 0);
    void newSnapPanel();

    void showToolTip(colinToolTip *tip, QAction *a, const QString &title, const QString &description,
                     const QKeySequence &shortcut);

public slots:
    void setTw(wgv_tw *tw); // changes the current file
    void newT();            // creates a new file
    void newTab();          // shows the start page in a new tab
    void closeTab();        // closes the current tab
    void settings();        // shows the settings page
    void closeSettings();   // removes the settings page and destroys it
    void setCWidget(int i); // selects the page of cStack
    void openViewPanel();
    void actionSelected(QAction *a); // connected with the tools, sets viewPortSettings::toDraw

    void calculate();
    void autoCalculate();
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

    QActionGroup *tools; // nodes, beams, ..., move and select
    QAction *undoA,      // actions of the undo stack
        *redoA,
        *stdA, // the tool without anything to draw
        *calcA,
        *autoCalcA,
        *fullScreenA;

    colinToolTip *toolBarTip,
        *calcInfo;

    QTimer *calcInfoHider;
    QTimer *calcPause;
    scalePanel *scales;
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
