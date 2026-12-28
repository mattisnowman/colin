// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SWIDGET_H
#define SWIDGET_H

#include "settingspage.h"
#include "unit.h"

/* The page with the settings */
class sWidget : public settingsPage
{
    Q_OBJECT
public:
    explicit sWidget(QWidget *parent);
    const unit &lengthUnit() const { return unit::all()[unitIndex]; }

signals:
    void unitChanged();

private:
    void fill(settingsForm *form) override;
    void restoreOthers() override;
    void setUnit(int i);

    int unitIndex;
};

#endif // SWIDGET_H
