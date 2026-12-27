// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CWIDGET_H
#define CWIDGET_H

#include <QWidget>
#include <QHBoxLayout>
#include <QVBoxLayout>

#include "viewport.h"

class cWidget : public QWidget
{
    Q_OBJECT
public:
    explicit cWidget(Structure *tw, QWidget *parent = 0);
    void repaintyourChildren();
    void zoomAll(const QRectF &r);
    void zoom(const double &factor);
    void setMarks(const calculationMarks &marks);

signals:
    void basePoint(QPointF p);

public slots:
    void setVisibleViews(const QList<int> &visible);
    void maximizeView();
    void hideView();
    void showAll();
    void emitBasePoint(QPointF p) { emit basePoint(p); }

    inline int viewCount() const { return views.size(); }
    inline int rowmax() const { return rowmax_; }
    inline bool isVisible(const int &i) const { return views.at(i)->isVisible(); }

private:
    void updateButtons();
    void link(int i);
    void follow(viewport *v);

    QList<viewport *> views;
    int rowmax_;
};

#endif // CWIDGET_H
