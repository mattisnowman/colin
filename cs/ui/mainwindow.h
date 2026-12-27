/***********************************************************
 * Colin
 *
 * Copyright (C) 2026 Matthias Rauter (matthias@rauter.it)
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

#include <QActionGroup>
#include <QMainWindow>
#include <QStackedWidget>
#include <QUndoGroup>

#include "ctoolbar.h"
#include "filepage.h"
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
    QAction *newAction(const QString &name, const QString &icon, const QKeySequence &shortcut,
                       const std::function<void()> &run, const QString &description = QString());
    QAction *setUp(QAction *a, const QString &icon, const QKeySequence &shortcut, const QString &description);
    QAction *newSwitch(const QString &name, const QString &icon, const QKeySequence &shortcut,
                       const std::function<void()> &run, const QString &description, bool on);
    QAction *newTool(const QString &name, const QString &icon, const QKeySequence &shortcut,
                     const std::function<void()> &run, const QString &description);
    void initActions();
    void initMenu();
    void addChoices(QMenu *menu, const QStringList &names, int current, const std::function<void(int)> &choose);
    void initToolBar();

    void newFile();
    void showFile(filePage *p);
    void selectTab(int i);
    void closeTab(int i);
    void applySwitches();    // to the current file
    void holdShift(bool on); // draws holes instead of areas and the other way round
    void actualize();        // tabs and actions

    bool save(bool newName);
    bool mayClose(filePage *p); // asks to save the changes
    void print();
    void aboutMe();

    QUndoGroup undo;
    QStackedWidget *stack;
    QList<filePage *> pages;
    filePage *page = nullptr; // the current one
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
