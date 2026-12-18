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

#include "shortcutsettings.h"

shortcutSettings *shortcutSettings::instance_ = NULL;

void shortcutSettings::addAction(QAction *a, const QString &id, const bool &needsFile,
                                 const QString &name, const QString &oldName)
{
    Q_ASSERT(!action(id));

    act n;
    n.a = a;
    n.id = id;
    n.name = name.isEmpty() ? a->text() : name;
    n.system = a->shortcut();
    n.reqFile = needsFile;
    actions_.append(n);

    // older versions saved the shortcuts with the visible text of the action
    QSettings settings("clazzes.org", "Colin");
    const QStringList keys = {"keys/" + id, "shortcuts/" + oldName, "shortcuts/" + a->text()};
    for(const QString &key : keys)
    {
        if(!key.endsWith('/') && settings.contains(key))
        {
            a->setShortcut(QKeySequence(settings.value(key).toString()));
            return;
        }
    }
}

void shortcutSettings::setShortut(const int &i, const QKeySequence &c)
{
    actions_.at(i).a->setShortcut(c);
}

void shortcutSettings::restore(const int &i)
{
    actions_.at(i).a->setShortcut(actions_.at(i).system);
}

void shortcutSettings::restoreAll()
{
    for(int i = 0; i < actions_.size(); i++)
        restore(i);
}

QAction *shortcutSettings::action(const QString &id) const
{
    for(const act &ac : actions_)
    {
        if(ac.id == id)
            return ac.a;
    }
    return 0;
}

void shortcutSettings::saveSettings() const
{
    QSettings settings("clazzes.org", "Colin");
    for(const act &ac : actions_)
        settings.setValue("keys/" + ac.id, ac.a->shortcut().toString(QKeySequence::PortableText));
}

void shortcutSettings::hasFile(const bool &t)
{
    for(const act &ac : actions_)
    {
        if(ac.reqFile)
            ac.a->setDisabled(!t);
    }
}
