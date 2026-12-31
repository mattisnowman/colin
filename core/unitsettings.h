// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef UNITSETTINGS_H
#define UNITSETTINGS_H

#include <QObject>
#include <QStringList>
#include <cmath>

#define ANGLEPREFIX (180 / M_PI)

/* A unit on the screen, everything is stored and calculated in SI units */
struct Unit
{
    Q_GADGET
    Q_PROPERTY(QString name MEMBER name)
public:
    QString name;
    double factor = 1; // from the SI unit

    QString text(const double &value) const { return number(value) + " " + name; } // e.g. 12.5 kN
    QString number(const double &value, const char &format = 'f') const;           // the same without the name
    Q_INVOKABLE QString shortText(double value) const;                             // to edit it, without the name
    Q_INVOKABLE double toValue(const QString &text) const;                         // NaN if it is wrong
    bool isZero(const double &value) const { return number(value) == "0"; }
    Unit with(const QString &more) const { return {name + more, factor}; } // e.g. kN/m
};

class unitSettings : public QObject
{
    Q_OBJECT
public:
    enum setting
    {
        Materials,
        CrossSections,
        Forces,
        Displacements,
        Rotations
    };

    struct choices
    {
        QString name;
        QString key; // in the saved settings
        int standard;
        QStringList units;
    };

    static unitSettings &instance()
    {
        static unitSettings *const instance = new unitSettings();
        return *instance;
    }
    static const QList<choices> &all(); // in the order of setting
    int chosen(const int &s) const { return chosen_.at(s); }
    void choose(const int &s, const int &unit);

    Unit stress() const;
    Unit spring(const int &direction) const; // x, z, phi or N, Q, M
    Unit height() const;
    Unit area() const;
    Unit inertia() const;
    Unit force() const;
    Unit moment() const;
    Unit displacement() const;
    Unit rotation() const; // of nodes and beams, the angles of the structure are always in degrees

    int precision() const { return prec; }
    QString text(const double &value, const char &format = 'f') const; // "0" if only a rounding error is left
    QString shortText(const double &value) const;                      // without trailing zeros, small values keep their digits
    static double toNumber(const QString &text, bool *ok);
    void setPrecision(const int &p);
    void saveSettings();
    void loadSettings();

signals:
    void settingschanged();

private:
    Q_DISABLE_COPY(unitSettings);
    unitSettings() :
        QObject() { loadSettings(); }
    ~unitSettings() { saveSettings(); }
    int prec;
    QList<int> chosen_;
};

#endif // UNITSETTINGS_H
