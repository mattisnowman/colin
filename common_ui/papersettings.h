// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef PAPERSETTINGS_H
#define PAPERSETTINGS_H

#include <QFont>
#include <QObject>

/* The look of the calculation page */
class paperSettings : public QObject
{
    Q_OBJECT
public:
    static paperSettings &instance();

    bool serif() const { return serif_; }
    int textSize() const { return textSize_; } // in percent
    int spacing() const { return spacing_; }   // between its parts
    QFont font() const;
    QFont font(double points) const; // the same one in another size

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
