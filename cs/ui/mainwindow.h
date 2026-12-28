// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QActionGroup>
#include <QMainWindow>
#include <QStackedWidget>
#include <QUndoGroup>

#include "ctoolbar.h"
#include "filepage.h"
#include "opencell.h"
#include "tabbar.h"
#include "toolpanel.h"
#include "colintooltip.h"

class QPrinter;

/* There is always at least one file open */
class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    MainWindow();
    void open(const QString &path); // with a message if it is not possible
    void printTo(QPrinter *printer);
    void saveSettings() const;
    bool hasUnsavedFiles() const;

protected:
    void closeEvent(QCloseEvent *e) override;
    void keyPressEvent(QKeyEvent *e) override;
    void keyReleaseEvent(QKeyEvent *e) override;
    void changeEvent(QEvent *e) override;

private:
    QAction *setUp(QAction *a, const QString &icon, const QKeySequence &shortcut, const QString &description);
    template <typename Slot>
    QAction *newAction(const QString &name, const QString &icon, const QKeySequence &shortcut,
                       Slot slot, const QString &description = QString())
    {
        QAction *a = setUp(new QAction(name, this), icon, shortcut, description);
        connect(a, &QAction::triggered, this, &writeOpenCell);
        connect(a, &QAction::triggered, this, slot);
        return a;
    }
    QAction *newSwitch(const QString &name, const QString &icon, const QKeySequence &shortcut, const QString &description, bool on);
    template <typename Slot>
    QAction *newTool(const QString &name, const QString &icon, const QKeySequence &shortcut,
                     Slot slot, const QString &description)
    {
        QAction *a = newAction(name, icon, shortcut, slot, description);
        a->setCheckable(true);
        tools->addAction(a);
        return a;
    }
    void initActions();
    void initMenu();
    void initToolBar();

    void newFile();
    void showFile(filePage *p);
    void selectTab(int i);
    void closeTab(int i);
    void applySwitches();    // to the current file
    void holdShift(bool on); // draws holes instead of areas and the other way round
    void actualize();        // tabs and actions

    // asks for a name if the path is empty. false: it was canceled or the file can't be written
    bool save(document *doc, const QString &path);
    void print();
    void aboutMe();

    QUndoGroup undo;
    QStackedWidget *stack;
    QList<filePage *> pages;
    filePage *page = nullptr; // the current one
    int newFileCount = 0;
    tabBar *tabs;
    colinToolTip *tip;
    int unitIndex;
    bool drawHoles = false;
    bool shiftHeld = false;

    toolPanel *snapPanel;
    QActionGroup *tools;
    QList<QAction *> drawTools;
    QAction *newA, *openA, *saveA, *saveAsA, *printA, *closeA, *quitA,
        *undoA, *redoA, *cutA, *copyA, *pasteA, *deleteA, *selectAllA, *rotateA, *roundA, *switchA, *editA, *colinA,
        *moveA, *selectA, *holeA, *snapA, *symmetricXA, *symmetricYA, *zoomAllA, *zoomInA, *zoomOutA, *treeA, *fullScreenA;
};

#endif // MAINWINDOW_H
