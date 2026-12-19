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

#include "shortcutsettingswidget.h"

#include <QAction>
#include <QMessageBox>

#include "colinicons.h"
#include "shortcutsettings.h"

shortcutSettingsWidget::shortcutSettingsWidget(QWidget *parent) :
    pageList(parent)
{
    setValues({tr("shortcut")});
    for(const act &a : shortcutSettings::instance().actions())
        addRow(a.a->icon(), a.name);
    showAllRows();
    waitForKeys(-1);

    QAction *restore = new QAction(tr("restore"), this);
    addAction(restore);
    setContextMenuPolicy(Qt::ActionsContextMenu);

    connect(this, &pageList::cellClicked, this, &shortcutSettingsWidget::waitForKeys);
    connect(restore, &QAction::triggered, this, &shortcutSettingsWidget::restoreSelected);
    connect(&appearance::instance(), &appearance::changed, this, &shortcutSettingsWidget::actualize);
}

void shortcutSettingsWidget::actualize()
{
    for(int i = 0; i < rowCount(); i++)
        showKeys(i, i == waiting ? QKeySequence() : shortcutSettings::instance().action(i).a->shortcut());
}

void shortcutSettingsWidget::showKeys(const int &i, const QKeySequence &keys)
{
    QVariant picture;
    if(!keys.isEmpty())
        picture = colinIcons::instance().icon(keys).scaledToHeight(iconSize().height(), Qt::SmoothTransformation);
    item(i, firstValue)->setData(Qt::DecorationRole, picture);
    item(i, firstValue)->setText(i == waiting && keys.isEmpty() ? tr("press the new keys") : QString());
}

void shortcutSettingsWidget::waitForKeys(const int &i)
{
    waiting = i;
    actualize();
}

void shortcutSettingsWidget::focusOutEvent(QFocusEvent *e)
{
    waitForKeys(-1);
    pageList::focusOutEvent(e);
}

bool shortcutSettingsWidget::event(QEvent *e)
{
    const bool isKey = e->type() == QEvent::ShortcutOverride || e->type() == QEvent::KeyPress || e->type() == QEvent::KeyRelease;
    if(waiting == -1 || !isKey)
        return pageList::event(e);
    if(e->type() != QEvent::ShortcutOverride) // this only asks if the program may use the keys
        takeKeys(static_cast<QKeyEvent *>(e));
    e->accept();
    return true;
}

void shortcutSettingsWidget::takeKeys(const QKeyEvent *e)
{
    static const QList<int> modifierKeys = {Qt::Key_Control, Qt::Key_Shift, Qt::Key_Alt, Qt::Key_AltGr, Qt::Key_Meta, Qt::Key_unknown};
    Qt::KeyboardModifiers modifiers = e->modifiers() & ~Qt::KeypadModifier;
    if(e->type() == QEvent::KeyRelease || modifierKeys.contains(e->key()))
    {
        showKeys(waiting, QKeySequence(modifiers.toInt())); // the rest is still missing
        return;
    }

    const int i = waiting;
    waitForKeys(-1);
    if(modifiers == Qt::NoModifier && e->key() == Qt::Key_Escape)
        return;
    if(modifiers == Qt::NoModifier && e->key() == Qt::Key_Backspace)
    {
        assign(i, QKeySequence());
        return;
    }
    // some keyboards need Shift to write a symbol like +, it is no part of the shortcut then
    const QString text = e->text();
    if(!text.isEmpty() && (text.at(0).isPunct() || text.at(0).isSymbol()))
        modifiers &= ~Qt::ShiftModifier;
    assign(i, QKeySequence(QKeyCombination(modifiers, Qt::Key(e->key()))));
}

void shortcutSettingsWidget::restoreSelected()
{
    for(const QModelIndex &i : selectionModel()->selectedRows())
        assign(i.row(), shortcutSettings::instance().action(i.row()).system);
}

void shortcutSettingsWidget::assign(const int &i, const QKeySequence &keys)
{
    shortcutSettings &scS = shortcutSettings::instance();
    for(int j = 0; j < scS.Count(); j++)
    {
        if(j == i || keys.isEmpty() || scS.action(j).a->shortcut() != keys)
            continue;
        if(QMessageBox::question(this,
                                 tr("shortcut in use!"),
                                 QString(tr("The shortcut you choose is occupied by the action") + " \"%1\".\n" + tr("Replace?")).arg(scS.action(j).name)) != QMessageBox::Yes)
            return;
        scS.setShortut(j, QKeySequence()); // a shortcut of two actions starts none of them
    }
    scS.setShortut(i, keys);
    actualize();
}
