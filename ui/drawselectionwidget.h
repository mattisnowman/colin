// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef DRAWSELECTIONWIDGET_H
#define DRAWSELECTIONWIDGET_H

#include "selector.h"
#include "colin_namespace.h"
#include "texttooltip.h"

/* the box with the visible results (u, N, Q, M) in the top left corner of the
 * viewport, looks like combinationSelector. under the mouse it lists all of them and
 * the visible parts of the structure: a click shows or hides them, a tooltip explains them */
class drawSelectionWidget : public selector
{
    Q_OBJECT
public:
    explicit drawSelectionWidget(int _id, QWidget *parent = 0);

    QSize sizeHint() const;

protected:
    void paintEvent(QPaintEvent *);
    void clicked(const QPoint &pos);
    void mouseMoveEvent(QMouseEvent *e);
    void leaveEvent(QEvent *e);

private:
    class cell
    {
    public:
        cell(const Colin::Element &e, const QRect &r) :
            element(e), rect(r) {}
        Colin::Element element; // voidView: no result is visible
        QRect rect;
    };
    QList<cell> cells() const;
    void drawLetter(QPainter *p, const QRect &rect, const QString &letter, const Colin::Color &c, bool active);

    int id;
    textToolTip *tooltip;
};

#endif // DRAWSELECTIONWIDGET_H
