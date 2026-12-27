// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SELECTORBUTTON_H
#define SELECTORBUTTON_H

#include <QAbstractButton>

/* a button in the top right corner of the viewport, looks like a box of the
 * selectors in the top left corner */
class selectorButton : public QAbstractButton
{
public:
    selectorButton(const QIcon &icon, QWidget *parent);

    QSize sizeHint() const;

protected:
    void paintEvent(QPaintEvent *);
};

#endif // SELECTORBUTTON_H
