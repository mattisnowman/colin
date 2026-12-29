// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QActionGroup>

#include "filepage.h"
#include "fileswindow.h"
#include "swidget.h"
#include "toolpanel.h"

class MainWindow : public filesWindow<document, filePage>
{
    Q_OBJECT
public:
    MainWindow();
    void saveSettings() const override;

protected:
    void keyPressEvent(QKeyEvent *e) override;
    void keyReleaseEvent(QKeyEvent *e) override;
    void changeEvent(QEvent *e) override;

    void prepare(filePage *file) override;
    void showsOther() override;
    void opened() override;
    bool cancelStarted() override { return page->view()->escape(); }
    void deselectAll() override { page->doc()->select({}); }

private:
    template <typename Slot>
    QAction *newAction(const QString &id, const QString &name, const QString &icon, const QKeySequence &shortcut,
                       Slot slot, const QString &description = QString())
    {
        QAction *a = programWindow::newAction(id, name, icon.isEmpty() ? QIcon() : svgIcons::svgIcon(icon), shortcut, true, this, slot);
        a->setWhatsThis(description);
        return a;
    }
    template <typename Slot>
    QAction *newTool(const QString &id, const QString &name, const QString &icon, const QKeySequence &shortcut,
                     Slot slot, const QString &description)
    {
        QAction *a = newAction(id, name, icon, shortcut, slot, description);
        a->setCheckable(true);
        tools->addAction(a);
        return a;
    }
    void initActions();
    void initMenu();
    void initToolBar();

    void applySwitches();    // to the current file
    void holdShift(bool on); // draws holes instead of areas and the other way round
    void actualize();        // the actions
    void aboutMe();

    sWidget *settings;
    bool drawHoles = false;
    bool shiftHeld = false;

    toolPanel *snapPanel;
    QActionGroup *tools;
    QList<QAction *> drawTools;
    QAction *holeA, *snapA;
};

#endif // MAINWINDOW_H
