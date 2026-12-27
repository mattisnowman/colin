/***********************************************************
 * Colin
 *
 * Copyright (C) 2011 Matthias Rauter (matthias@rauter.it)
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 3
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, see
 *
 * http://www.gnu.org/licenses/.
 *
 * Author: Matthias Rauter
 *
 ***********************************************************/

#ifndef UNITSETTINGS_H
#define UNITSETTINGS_H

#include <QObject>
#include <cmath>

#define PPREFIX unitSettings::instance().Pprefix()
#define MPREFIX unitSettings::instance().Mprefix()
#define ANGLEPREFIX (180 / M_PI)
#define PRECISION unitSettings::instance().precision()

class unitSettings : public QObject
{
    Q_OBJECT
public:
    enum EUnits
    {
        N_m2 = 1,
        kN_m2,
        kN_cm2,
        N_cm2
    };

    enum crossSectionUnits
    {
        m = 1,
        cm,
        mm
    };

    enum PMUnits
    {
        Nm = 1,
        Ncm,
        kNm,
        kNcm
    };

    static unitSettings &instance()
    {
        if(!instance_)
            instance_ = new unitSettings();
        return *instance_;
    }
    inline const EUnits &EU() { return EUnit; }
    inline const crossSectionUnits &IU() { return crossSectionUnit; }
    inline const PMUnits &PU() { return PMUnit; }

    QString unitE() const;
    QString unitF() const;
    QString unitFM() const;
    QString unitP() const;
    QString unitM() const;
    inline QString unitA() const { return unitLength() + QChar(0x00B2); }
    inline QString unitI() const { return unitLength() + QChar(0x2074); }
    inline QString unitH() const { return unitLength(); }
    QString unitLength() const;

    double Eprefix() const;
    double Fprefix() const;
    double FMprefix() const;
    // springs in the directions x, z, phi or N, Q, M
    double springFactor(const int &direction) const { return direction % 3 == 2 ? FMprefix() : Fprefix(); }
    QString springUnit(const int &direction) const { return direction % 3 == 2 ? unitFM() : unitF(); }
    double Pprefix() const;
    double Mprefix() const;
    inline double Aprefix() const { return pow(Profprefix(), 2); }
    inline double Iprefix() const { return pow(Profprefix(), 4); }
    inline double hprefix() const { return Profprefix(); }
    double Profprefix() const;
    int precision() const { return prec; }
    QString text(const double &value, const char &format = 'f') const; // "0" if only a rounding error is left
    QString shortText(const double &value) const;                      // without trailing zeros, small values keep their digits
    static double toNumber(const QString &text, bool *ok);
    void setPrecision(const int &p);
    void saveSettings();
    void loadSettings();
public slots:
    void setPMUnit(unitSettings::PMUnits unit);
    void setEUnit(unitSettings::EUnits unit);
    void setCrossSectionUnit(unitSettings::crossSectionUnits unit);

signals:
    void settingschanged();

private:
    Q_DISABLE_COPY(unitSettings);
    unitSettings() :
        QObject() { loadSettings(); }
    ~unitSettings() { saveSettings(); }
    static unitSettings *instance_;
    int prec;
    EUnits EUnit;
    crossSectionUnits crossSectionUnit;
    PMUnits PMUnit;
};

#endif // UNITSETTINGS_H
