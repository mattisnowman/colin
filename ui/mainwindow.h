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
#include <QClipboard>
#include <QHash>

#include "swidget.h"    // settings
#include "libwidget.h"  // materials and cross sections
#include "ctabbar.h"    // tabs of the open files
#include "ctoolbar.h"   // toolbar
#include "toolpanel.h"  // drop-down panels of the tools
#include "scalepanel.h" // scales of u, P, q and M
#include "viewpanel.h"  // visible viewports
#include "colintooltip.h"
#include "shortcutsettings.h"
#include "filepage.h"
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
    void resizeEvent(QResizeEvent *e);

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

    void newToolBar(const QString &id, const QString &title, const QStringList &actions);
    QToolButton *toolButton(const QString &id) const;
    QToolButton *toolButton(QAction *a) const;

    // drop-down panels of the toolbars
    void addPanel(const QString &id, dropDown *panel, const QToolButton::ToolButtonPopupMode &mode);
    void newToolPanel(const QString &id, const toolPanel::Mode &mode,
                      const QList<QPair<Colin::Action, QString>> &members, const int &family = 0);
    void newSnapPanel();

    void showFile(wgv_tw *tw);

    void showToolTip(colinToolTip *tip, QAction *a, const QString &title, const QString &description,
                     const QKeySequence &shortcut);

public slots:
    void setTw(wgv_tw *tw); // changes the current file
    void closeTab();        // closes the current tab
    void setCWidget(int i); // selects the page of cStack
    void actionSelected(QAction *a); // connected with the tools, sets viewPortSettings::toDraw

    void calculate();
    void autoCalculate();
    void calculateQuietly();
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

    void fullScreen(const bool &on);

    void copy();
    void cut();
    void paste();

    void copyBase();
    void cutBase();

    void copyBase(const QPointF &p);

    void print();

    void zoomIn();
    void zoomOut();

private:
    QStackedWidget *cStack; // the central widget, contains the pages below
    cTabBar *tab;           // the tab bar, displays the open files
    QList<cToolBar *> toolbars; // in one row if there is enough space

    sWidget *settingsWidget;  // settings page
    libWidget *libraryWidget; // library page

    QActionGroup *tools; // nodes, beams, ..., move and select
    QAction *undoA,      // actions of the undo stack
        *redoA,
        *stdA, // the tool without anything to draw
        *calcA,
        *autoCalcA,
        *treeA, // shows the tree
        *fullScreenA;

    colinToolTip *toolBarTip,
        *calcInfo;

    QTimer *calcInfoHider;
    QTimer *calcPause;
    scalePanel *scales;

    viewPanel *views;

    QHash<wgv_tw *, filePage *> pages; // of all files
    filePage *page;                    // of the current file, still there behind the settings and the library
    wgv_tw *currentTw;

    QRect geometryBeforeFullScreen;
    bool wasMaximized;

    bool removeSelectionAfterCopy;
};

#endif // MAINWINDOW_H
