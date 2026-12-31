// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef OBJECTTIP_H
#define OBJECTTIP_H

#include <QString>
#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

/* What the tooltip at the mouse shows, see ObjectTip.qml */
struct objectTip
{
    Q_GADGET
    QML_VALUE_TYPE(objectTip)
    Q_PROPERTY(QString icon MEMBER icon CONSTANT)
    Q_PROPERTY(QString text MEMBER text CONSTANT)
    Q_PROPERTY(QString hint MEMBER hint CONSTANT)
public:
    QString icon;
    QString text, hint;
};

#endif // OBJECTTIP_H
