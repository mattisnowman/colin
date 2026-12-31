// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SETTINGSMODEL_H
#define SETTINGSMODEL_H

#include <QObject>
#include <QVariantList>
#include <QtQmlIntegration/qqmlintegration.h>

#include "colorsettings.h"
#include "papersettings.h"

/* The settings of both programs, for QML. Each program adds its own ones */
class settingsModel : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(SettingsModel)
    QML_UNCREATABLE("")
    Q_PROPERTY(int scheme READ scheme WRITE setScheme NOTIFY changed) // light or dark, see appearance
    Q_PROPERTY(paperSettings *paper READ paper CONSTANT)
    Q_PROPERTY(QVariantList colors READ colors NOTIFY changed) // maps with name, icon and color
public:
    int scheme() const { return appearance::instance().scheme(); }
    void setScheme(int s);
    paperSettings *paper() const { return &paperSettings::instance(); }
    Q_INVOKABLE void restore();

    QVariantList colors() const;
    Q_INVOKABLE void setColor(int i, const QColor &color);

signals:
    void changed();

protected:
    explicit settingsModel(colorSettings *colors);

    virtual void restoreOthers() = 0; // the settings of only this program

private:
    colorSettings *colorSettings_;
};

#endif // SETTINGSMODEL_H
