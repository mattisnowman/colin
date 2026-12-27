// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SELECTOR_H
#define SELECTOR_H

#include <QWidget>

/* what combinationSelector and drawSelectionWidget have in common: a box that shows
 * more under the mouse and that can be clicked */
class selector : public QWidget
{
    Q_OBJECT
public:
    explicit selector(QWidget *parent);

public slots:
    virtual void actualize();

protected:
    virtual void clicked(const QPoint &pos) = 0;

    void mouseMoveEvent(QMouseEvent *);
    void mousePressEvent(QMouseEvent *e);
    void mouseReleaseEvent(QMouseEvent *e);
    void enterEvent(QEnterEvent *);
    void leaveEvent(QEvent *);

    bool mouseOver;
    bool mousePressed;

private:
    void open();
    bool justOpened; // a finger opens it and presses at the same time, that is no click
};

#endif // SELECTOR_H
