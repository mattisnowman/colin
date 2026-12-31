// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef PAPERSETTINGS_H
#define PAPERSETTINGS_H

#include <QFont>
#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

/* The look of the calculation page */
class paperSettings : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(PaperSettings)
    QML_UNCREATABLE("")
    Q_PROPERTY(bool serif READ serif WRITE setSerif NOTIFY changed)
    Q_PROPERTY(int textSize READ textSize WRITE setTextSize NOTIFY changed)
    Q_PROPERTY(int spacing READ spacing WRITE setSpacing NOTIFY changed)
public:
    static paperSettings &instance();

    bool serif() const { return serif_; }
    int textSize() const { return textSize_; } // in percent
    int spacing() const { return spacing_; }   // between its parts
    QFont font() const;

    void setSerif(bool on);
    void setTextSize(int percent);
    void setSpacing(int s);
    void restore();
    void saveSettings() const;

signals:
    void changed();

private:
    paperSettings();

    bool serif_;
    int textSize_, spacing_;
};

#endif // PAPERSETTINGS_H
