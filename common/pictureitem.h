// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef PICTUREITEM_H
#define PICTUREITEM_H

#include <QPixmap>
#include <QQuickPaintedItem>
#include <QtQmlIntegration/qqmlintegration.h>

/* Shows a pixmap of the program and has its size */
class pictureItem : public QQuickPaintedItem
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Picture)
    Q_PROPERTY(QPixmap pixmap READ pixmap WRITE setPixmap NOTIFY changed)
public:
    explicit pictureItem(QQuickItem *parent = nullptr) :
        QQuickPaintedItem(parent) {}

    QPixmap pixmap() const { return pixmap_; }
    void setPixmap(const QPixmap &p);
    void paint(QPainter *p) override;

signals:
    void changed();

private:
    QPixmap pixmap_;
};

#endif // PICTUREITEM_H
