// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef APPEARANCE_H
#define APPEARANCE_H

#include <QObject>
#include <atomic>

/* light or dark: follows the system, unless the user wants something else.
 * everything that can not just look at isDark() while it is painted has to
 * listen to changed() */
class appearance : public QObject
{
    Q_OBJECT
public:
    enum Scheme
    {
        System,
        Light,
        Dark
    };

    static appearance &instance();
    static bool isDark() { return dark; } // what is visible now, can be called from every thread
    static bool canSwitch();              // false if Qt is too old, it always follows the system then

    Scheme scheme() const { return scheme_; }
    void setScheme(Scheme s);
    void loadSettings();

signals:
    void changed();

private slots:
    void actualize();

private:
    Q_DISABLE_COPY(appearance)
    appearance();
    void apply();

    static appearance *instance_;
    static std::atomic<bool> dark;
    Scheme scheme_;
};

#endif // APPEARANCE_H
