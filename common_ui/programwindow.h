// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef PROGRAMWINDOW_H
#define PROGRAMWINDOW_H

#include <QMainWindow>
#include <QToolButton>
#include <QUndoGroup>

#include "colintooltip.h"
#include "ctoolbar.h"
#include "dropdown.h"
#include "opencell.h"
#include "shortcutsettings.h"

/* What the windows of both programs have in common. The menus and the toolbars only show the
 * actions, which are found by their id. The text of "What's this" is the description in the
 * tooltip of the toolbar */
class programWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit programWindow(QWidget *parent);

protected:
    void resizeEvent(QResizeEvent *e) override;

    static QAction *action(const QString &id) { return shortcutSettings::instance().action(id); }
    QAction *newAction(const QString &id, const QString &name, const QIcon &icon, const QKeySequence &shortcut, bool needsFile);
    template <typename Receiver, typename Slot>
    QAction *newAction(const QString &id, const QString &name, const QIcon &icon, const QKeySequence &shortcut, bool needsFile,
                       Receiver *receiver, Slot slot)
    {
        QAction *a = newAction(id, name, icon, shortcut, needsFile);
        connect(a, &QAction::triggered, receiver, slot);
        return a;
    }
    virtual QString description(const QAction *a) const { return a->whatsThis(); } // in the tooltip

    static void showActions(QWidget *w, const QStringList &ids); // in a menu or a toolbar, an empty id is a separator
    QMenu *newMenu(const QString &title, const QStringList &ids);
    void newToolBar(const QString &id, const QString &title, const QStringList &ids);
    void moveToTheRight(const QString &id); // this button of the last toolbar and the ones behind it
    QToolButton *toolButton(const QString &id) const { return toolButton(action(id)); }

    // drop-down panel of a button
    void addPanel(const QString &id, dropDown *panel, const QToolButton::ToolButtonPopupMode &mode);

    QUndoGroup undo;

private:
    void newUndoAction(QAction *a, const QString &id, const QString &name, const QKeySequence &shortcut);
    QToolButton *toolButton(QAction *a) const;
    void showToolTip(QAction *a);
    void fullScreen(bool on);

    QList<cToolBar *> toolbars; // in one row if there is enough space
    colinToolTip *toolBarTip;
    QRect geometryBeforeFullScreen;
    bool wasMaximized = false;
};

#endif // PROGRAMWINDOW_H
