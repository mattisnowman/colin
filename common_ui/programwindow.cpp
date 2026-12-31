// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "programwindow.h"

#include <QApplication>
#include <QMenuBar>

programWindow::programWindow(QWidget *parent) :
    QMainWindow(parent)
{
    toolBarTip = new colinToolTip(this);
    // not createUndoAction(), its actions undo before the open cell is written
    const auto newUndoAction = [this](const QString &id, const QString &name, const QKeySequence &shortcut, auto does, auto canChanged, auto textChanged)
    {
        QAction *a = newAction(id, name, svgIcons::svgIcon(id), shortcut, false, &undo, does);
        a->setEnabled(false);
        connect(&undo, canChanged, a, &QAction::setEnabled);
        connect(&undo, textChanged, a, [=](const QString &step)
                { a->setText((name + " " + step).trimmed()); });
    };
    newUndoAction("undo", tr("undo"), QKeySequence::Undo, &QUndoGroup::undo, &QUndoGroup::canUndoChanged, &QUndoGroup::undoTextChanged);
    newUndoAction("redo", tr("redo"), QKeySequence::Redo, &QUndoGroup::redo, &QUndoGroup::canRedoChanged, &QUndoGroup::redoTextChanged);
    QAction *fullScreenA = newAction("fullscreen", tr("full screen"), QIcon(), QKeySequence(Qt::Key_F11), false);
    fullScreenA->setCheckable(true);
    connect(fullScreenA, &QAction::toggled, this, &programWindow::fullScreen);
}

QAction *programWindow::newAction(const QString &id, const QString &name, const QIcon &icon, const QKeySequence &shortcut, bool needsFile)
{
    QAction *a = new QAction(icon, name, this);
    a->setShortcut(shortcut);
    shortcutSettings::instance().addAction(a, id, needsFile);
    connect(a, &QAction::triggered, this, &writeOpenCell);
    addAction(a); // the shortcuts also have to work if the menu bar is hidden
    return a;
}

void programWindow::showActions(QWidget *w, const QStringList &ids)
{
    for(const QString &id : ids)
    {
        QAction *a;
        if(id.isEmpty())
        {
            a = new QAction(w);
            a->setSeparator(true);
        }
        else
            a = action(id);
        Q_ASSERT(a);
        w->addAction(a);
    }
}

QMenu *programWindow::newMenu(const QString &title, const QStringList &ids)
{
    QMenu *menu = menuBar()->addMenu(title);
    showActions(menu, ids);
    return menu;
}

void programWindow::newToolBar(const QString &id, const QString &title, const QStringList &ids)
{
    cToolBar *bar = new cToolBar(title, this);
    bar->setObjectName(id);
    bar->setIconSize(svgIcons::iconSize());
    bar->setMovable(false);
    showActions(bar, ids);
    addToolBar(bar);
    toolbars.append(bar);

    for(QAction *a : bar->actions())
        connect(a, &QAction::hovered, this, [=, this]
                { showToolTip(a); });
    connect(bar, &cToolBar::actionTriggered, toolBarTip, &colinToolTip::hide);
    connect(bar, &cToolBar::mouseLeft, toolBarTip, &colinToolTip::hide);
}

void programWindow::moveToTheRight(const QString &id)
{
    QWidget *spacer = new QWidget(this);
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    toolbars.last()->insertWidget(action(id), spacer);
}

// a toolbar that does not fit next to the one before starts a new row
void programWindow::resizeEvent(QResizeEvent *e)
{
    QMainWindow::resizeEvent(e);
    int right = 0;
    for(cToolBar *bar : toolbars)
    {
        const int w = bar->sizeHint().width();
        const bool newRow = right > 0 && right + w > width();
        right = newRow ? w : right + w;
        if(newRow && !toolBarBreak(bar))
            insertToolBarBreak(bar);
        else if(!newRow && toolBarBreak(bar))
            removeToolBarBreak(bar);
    }
}

QToolButton *programWindow::toolButton(QAction *a) const
{
    for(cToolBar *bar : toolbars)
    {
        if(QWidget *button = bar->widgetForAction(a))
            return static_cast<QToolButton *>(button);
    }
    return nullptr;
}

// The panel belongs to the button and not to the action,
// the action would be a submenu in the menu bar
void programWindow::addPanel(const QString &id, dropDown *panel, const QToolButton::ToolButtonPopupMode &mode)
{
    toolButton(id)->setMenu(panel);
    toolButton(id)->setPopupMode(mode);
    if(mode == QToolButton::InstantPopup) // only for the shortcut, a click on the button opens the panel anyway
        connect(action(id), &QAction::triggered, toolButton(id), &QToolButton::showMenu);
    connect(panel, &dropDown::aboutToShow, toolBarTip, &colinToolTip::hide);
}

void programWindow::showToolTip(QAction *a)
{
    // the menus have the same actions, but no tooltips
    if(QApplication::activePopupWidget())
        return;

    QString title = a->text(), text = a->whatsThis();
    QKeySequence shortcut = a->shortcut();
    if(a == action("undo"))
    {
        title = tr("undo");
        text = undo.canUndo() ? undo.undoText() : tr("nothing to undo");
    }
    else if(a == action("redo"))
    {
        title = tr("redo");
        text = undo.canRedo() ? undo.redoText() : tr("nothing to redo");
    }
    else if(a == action("move"))
        shortcut = QKeySequence(Qt::Key_Escape); // it ends all other tools

    if(text.isEmpty()) // separators
    {
        toolBarTip->hide();
        return;
    }
    const QToolButton *button = toolButton(a);
    toolBarTip->popup(title, text, a->icon(), shortcut,
                      button->mapToGlobal(QPoint(0, button->height())),
                      button->mapTo(this, button->rect().center()).x() > width() / 2);
}

void programWindow::fullScreen(bool on)
{
    if(on)
    {
        menuBar()->hide();
        geometryBeforeFullScreen = geometry();
        wasMaximized = isMaximized();
        showFullScreen();
    }
    else
    {
        menuBar()->show();
        if(wasMaximized)
            showMaximized();
        else
        {
            showNormal();
            setGeometry(geometryBeforeFullScreen);
        }
    }
}
