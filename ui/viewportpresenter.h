// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef VIEWPORTPRESENTER_H
#define VIEWPORTPRESENTER_H

#include <QWidget>
#include <QPainter>
#include <QRadialGradient>
#include <QStyleOptionMenuItem>

#include "cwidget.h"

class viewPortPresenter : public QWidget
{
    Q_OBJECT
public:
    explicit viewPortPresenter(QWidget *parent = 0);
    void setViewports(cWidget *c) { central = c; }
    void paintEvent(QPaintEvent *);
    void mousePressEvent(QMouseEvent *e);
    void mouseMoveEvent(QMouseEvent *e);
    void mouseReleaseEvent(QMouseEvent *);

signals:
    void picked();

private:
    QRect field(const int &i) const;

    cWidget *central;
    QRect mouseRect;
};

#endif // VIEWPORTPRESENTER_H
