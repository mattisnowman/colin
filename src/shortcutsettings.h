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

#ifndef SHORTCUTSETTINGS_H
#define SHORTCUTSETTINGS_H

#include <QList>
#include <QSettings>
#include <QAction>

class act
{
public:
    QAction *a;
    QString id;   // never shown and never translated, the shortcut is saved with it
    QString name; // for the settings page, the text of undo and redo changes all the time
    QKeySequence system;
    bool reqFile;
};

/* all actions of the program */
class shortcutSettings
{
public:
    static shortcutSettings &instance()
    {
        if(!instance_)
            instance_ = new shortcutSettings();
        return *instance_;
    }

    // oldName: the name in the settings of older versions, if it is not the text of the action
    void addAction(QAction *a, const QString &id, const bool &needsFile = false,
                   const QString &name = QString(), const QString &oldName = QString());
    void setShortut(const int &i, const QKeySequence &c);
    void restore(const int &i);
    void restoreAll();
    void saveSettings() const;
    const act &action(const int &i) const { return actions_.at(i); }
    QAction *action(const QString &id) const;
    int Count() const { return actions_.size(); }
    const QList<act> &actions() const { return actions_; }
    void hasFile(const bool &t);

private:
    shortcutSettings() {}

    QList<act> actions_;
    static shortcutSettings *instance_;
};

#endif // SHORTCUTSETTINGS_H
