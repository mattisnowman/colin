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

#ifndef SHORTCUTSETTINGSWIDGET_H
#define SHORTCUTSETTINGSWIDGET_H

#include <QKeyEvent>

#include "page.h"

/* The shortcuts of all actions. After a click the row waits for the new keys,
 * the context menu restores the old ones */
class shortcutSettingsWidget : public pageList
{
    Q_OBJECT
public:
    explicit shortcutSettingsWidget(QWidget *parent = 0);

protected:
    bool event(QEvent *e) override;
    void focusOutEvent(QFocusEvent *e) override;

private slots:
    void actualize();
    void waitForKeys(const int &i);
    void restoreSelected();

private:
    void takeKeys(const QKeyEvent *e);
    void showKeys(const int &i, const QKeySequence &keys);
    void assign(const int &i, const QKeySequence &keys);

    int waiting; // the row that gets the pressed keys, -1 if there is none
};

#endif // SHORTCUTSETTINGSWIDGET_H
