// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SETTINGSPAGE_H
#define SETTINGSPAGE_H

#include <QVBoxLayout>

#include "colorsettings.h"
#include "settingsform.h"

/* The page with the settings. Each program puts it together from the parts below and its own ones */
class settingsPage : public page
{
    Q_OBJECT
public:
    settingsPage(colorSettings *colors, QWidget *parent);

protected:
    void showSettings(); // again after a change from outside, the widgets read the settings when they are made
    virtual void fill(settingsForm *form) = 0;
    virtual void restoreOthers() = 0; // the settings of only this program

    // with their titles
    static void addAppearance(settingsForm *form);
    static void addCalculationPage(settingsForm *form);
    void addColors(settingsForm *form) const;
    static void addShortcuts(settingsForm *form);

private:
    void restore();

    colorSettings *colors;
    QVBoxLayout *layout;
    QWidget *settings = nullptr;
};

#endif // SETTINGSPAGE_H
