// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef ICONS_H
#define ICONS_H

#include <QQmlEngine>
#include <QQuickImageProvider>

#include "svgicons.h"

/* Draws the icons for QML: image://icons/dark/beam, pale if it is dark-off */
class iconProvider : public QQuickImageProvider
{
public:
    iconProvider() :
        QQuickImageProvider(QQuickImageProvider::Image) {}
    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override;
};

/* What QML needs for the icons: (enabled ? Icons.path : Icons.offPath) + name */
class icons : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Icons)
    QML_SINGLETON
    Q_PROPERTY(QString path READ path NOTIFY changed)
    Q_PROPERTY(QString offPath READ offPath NOTIFY changed)
public:
    static icons *create(QQmlEngine *engine, QJSEngine *);

    QString path() const { return appearance::isDark() ? "image://icons/light/" : "image://icons/dark/"; }
    QString offPath() const { return appearance::isDark() ? "image://icons/light-off/" : "image://icons/dark-off/"; }
    Q_INVOKABLE QPixmap key(const QString &name) const { return svgIcons::key(name); }

signals:
    void changed(); // the light and the dark mode have their own icons

private:
    icons() { connect(&appearance::instance(), &appearance::changed, this, &icons::changed); }
};

#endif // ICONS_H
