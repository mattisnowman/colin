// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef COLINTOOLTIP_H
#define COLINTOOLTIP_H

#include <QWidget>
#include <QPainter>
#include <QLinearGradient>
#include <QLabel>
#include <QGridLayout>

#include "svgicons.h"
#include "abstractcolintooltip.h"

class colinToolTip : public abstractColinToolTip
{
    Q_OBJECT
public:
    explicit colinToolTip(QWidget *parent = 0);

signals:

public slots:
    void popup(const QString &title_, const QString &text_, const QIcon &icon_,
               const QKeySequence &shortcut_, const QPoint &pos, bool r);

private:
    QLabel *title,
        *icon,
        *description,
        *shortcut,
        *sequence;
};

#endif // COLINTOOLTIP_H
