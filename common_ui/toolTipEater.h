// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef TOOLTIPEATER_H
#define TOOLTIPEATER_H

#include <QObject>
#include <QEvent>

class toolTipEater : public QObject
{
    Q_OBJECT

protected:
    bool eventFilter(QObject *obj, QEvent *event)
    {
        if(event->type() == QEvent::ToolTip)
            return true;
        else
            return QObject::eventFilter(obj, event);
    }
};

#endif // TOOLTIPEATER_H
