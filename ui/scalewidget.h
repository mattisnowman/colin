// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SCALEWIDGET_H
#define SCALEWIDGET_H

#include <QSlider>
#include <QToolButton>

#include "colinicons.h"

/* A slider between two buttons, and one more button for the automatic scale */
class scaleWidget : public QWidget
{
public:
    explicit scaleWidget(QWidget *parent = 0);

    QToolButton *down;
    QSlider *slider;
    QToolButton *up;
    QToolButton *restore;
    double end; // the scale at the end of the slider

private:
    QToolButton *newButton(const Colin::Action &icon);
};

#endif // SCALEWIDGET_H
