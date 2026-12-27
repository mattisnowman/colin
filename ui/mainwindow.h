// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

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
#include <QUndoGroup>

#include "swidget.h"    // settings
#include "libwidget.h"  // materials and cross sections
#include "tabbar.h"     // tabs of the open files
#include "ctoolbar.h"   // toolbar
#include "toolpanel.h"  // drop-down panels of the tools
#include "scalepanel.h" // scales of u, P, q and M
#include "viewpanel.h"  // visible viewports
#include "colintooltip.h"
#include "shortcutsettings.h"
#include "filepage.h"
#include "solver.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = 0);
    ~MainWindow();

    void keyPressEvent(QKeyEvent *e);
    void closeEvent(QCloseEvent *e);
    void resizeEvent(QResizeEvent *e);

    void saveSettings() const;
    bool hasUnsavedFiles() const;

private:
    void init();
    void initActions();
    void initToolBar();
    void initMenu();

    QAction *newAction(const QString &id, const QString &name, const QIcon &icon, const QKeySequence &shortcut, bool needsFile);
    template <typename Receiver, typename Slot>
    QAction *newAction(const QString &id, const QString &name, const QIcon &icon, const QKeySequence &shortcut, bool needsFile,
                       Receiver *receiver, Slot slot)
    {
        QAction *a = newAction(id, name, icon, shortcut, needsFile);
        connect(a, &QAction::triggered, receiver, slot);
        return a;
    }
    QAction *newTool(const QString &id, const QString &name, const Colin::Action &tool, const QKeySequence &shortcut,
                     const QString &description);

    void newToolBar(const QString &id, const QString &title, const QStringList &actions);
    QToolButton *toolButton(const QString &id) const;
    QToolButton *toolButton(QAction *a) const;

    // drop-down panels of the toolbars
    void addPanel(const QString &id, dropDown *panel, const QToolButton::ToolButtonPopupMode &mode);
    void newToolPanel(const QString &id, const toolPanel::Mode &mode,
                      const QList<QPair<Colin::Action, QString>> &members, const int &family = 0);
    void newSnapPanel();

    // the open files, the settings and the library
    QList<QWidget *> tabs() const;
    void showTab(QWidget *w);
    void showPage(QWidget *w); // the settings or the library
    void closeTab(QWidget *w); // asks if a changed file should be saved
    void removeTab(QWidget *w);
    void changeTab(int step);
    void actualizeTabs();

    void addFile(document *doc);
    void setPage(filePage *file);
    void open(const QString &path); // with a message if it is not possible
    // asks for a name if the path is empty. false: it was canceled or the file can't be written
    bool save(document *doc, const QString &path);
    void addRecentFile(const QString &path);
    Structure *currentFile() const; // 0 in the settings and the library

public slots:
    void newFile();
    void actionSelected(QAction *a); // connected with the tools, sets viewPortSettings::toDraw

    void calculate();
    void autoCalculate();
    void calculateQuietly();

    void openT();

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


    void zoomIn();
    void zoomOut();

private:
    QStackedWidget *cStack; // the central widget, contains the pages below
    tabBar *tab;
    QList<cToolBar *> toolbars; // in one row if there is enough space

    sWidget *settingsWidget;  // settings page
    libWidget *libraryWidget; // library page

    QActionGroup *tools; // nodes, beams, ..., move and select
    QAction *undoA,      // actions of the undo stack
        *redoA,
        *stdA, // the tool without anything to draw
        *calcA,
        *autoCalcA,
        *treeA, // shows the side bar
        *fullScreenA;

    colinToolTip *toolBarTip;

    QTimer *calcPause;
    scalePanel *scales;

    viewPanel *views;

    QList<filePage *> files; // there is always at least one
    QList<QWidget *> pages;  // the settings and the library, if they are open
    filePage *page;          // the current file, still there behind the settings and the library
    int newFileCount = 0;
    QStringList recentFiles;
    QUndoGroup undo;

    QRect geometryBeforeFullScreen;
    bool wasMaximized;

    bool removeSelectionAfterCopy;
};

#endif // MAINWINDOW_H
