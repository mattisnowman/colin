// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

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

    void addAction(QAction *a, const QString &id, const bool &needsFile = false,
                   const QString &name = QString());
    void setShortcut(const int &i, const QKeySequence &c);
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
