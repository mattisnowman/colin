// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef VIEWPORTTOOLTIP_H
#define VIEWPORTTOOLTIP_H

#include <QEvent>
#include <QMoveEvent>

#include "abstractcolintooltip.h"
#include <QGridLayout>

class viewPortToolTip : public abstractColinToolTip
{
public:
    viewPortToolTip(QWidget *parent = 0);
    void set(const QIcon &i, const QString &s, const QString &more, const QPixmap &results = QPixmap());

protected:
    bool allowed() const;
    bool eventFilter(QObject *obj, QEvent *event);

private:
    QLabel *icon_,
        *text_,
        *extend_,
        *results_;
};

#endif // VIEWPORTTOOLTIP_H
