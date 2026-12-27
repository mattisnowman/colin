// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SCALEWIDGET_H
#define SCALEWIDGET_H

#include <QWidget>
#include <QSlider>
#include <QPainter>
#include <QResizeEvent>
#include <QApplication>

#include "colinpushbuttonpart.h"
#include "colinicons.h"

class scaleWidget : public QWidget
{
public:
    explicit scaleWidget(QWidget *parent = 0);

    void paintEvent(QPaintEvent *);
    void resizeEvent(QResizeEvent *event);
    void adjustButtons();
    void adjustButtons(const QSize &size);

    QSlider *slider;
    double end; // the scale at the end of the slider
    ColinPushButtonPart *down,
        *up;
    QPushButton *restore;
};

#endif // SCALEWIDGET_H
