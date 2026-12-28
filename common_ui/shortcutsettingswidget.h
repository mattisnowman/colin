// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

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
