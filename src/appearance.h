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
