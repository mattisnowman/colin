// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "shortcutsettings.h"

shortcutSettings *shortcutSettings::instance_ = NULL;

void shortcutSettings::addAction(QAction *a, const QString &id, const bool &needsFile,
                                 const QString &name)
{
    Q_ASSERT(!action(id));

    act n;
    n.a = a;
    n.id = id;
    n.name = name.isEmpty() ? a->text() : name;
    n.system = a->shortcut();
    n.reqFile = needsFile;
    actions_.append(n);

    const QSettings settings("clazzes.org", "Colin");
    const QString key = "keys/" + id;
    if(settings.contains(key))
        a->setShortcut(QKeySequence(settings.value(key).toString()));
}

void shortcutSettings::setShortcut(const int &i, const QKeySequence &c)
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
