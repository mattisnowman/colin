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

#ifndef WGV_BEARING_H
#define WGV_BEARING_H

#include "colin_namespace.h"
#include "wgv_element.h"

class wgv_bearing : public wgv_element
{
public:
    enum bearing
    {
        NoBear = 0x0,
        X = 0x1,
        Z = 0x2,
        Phi = 0x4,

        XZ = X | Z,
        XPhi = X | Phi,
        ZPhi = Z | Phi,
        XZPhi = X | Z | Phi,

        fx = 0x8,
        fz = 0x10,
        fphi = 0x20
    };
    Q_DECLARE_FLAGS(bearings, bearing);

    static Colin::Actions enumToEnum(const wgv_bearing::bearings &b)
    {
        Colin::Actions a;
        if((b & X) == X)
            a |= Colin::drawBearingH;
        if((b & Z) == Z)
            a |= Colin::drawBearingV;
        if((b & Phi) == Phi)
            a |= Colin::drawBearingM;
        return a;
    }

    static Colin::Actions formToDrawEnum(const wgv_bearing::bearings &b)
    {
        Colin::Actions a = Colin::drawBearing;
        if(b.testFlag(wgv_bearing::X))
            a |= Colin::drawBearingH;
        if(b.testFlag(wgv_bearing::Z))
            a |= Colin::drawBearingV;
        if(b.testFlag(wgv_bearing::Phi))
            a |= Colin::drawBearingM;
        return a;
    }

    wgv_bearing();
    wgv_bearing(Colin::Actions a);

    // the directions are 0 for x, 1 for z and 2 for phi
    bool fixed(const int &direction) const { return b.testFlag(bearing(X << direction)); }
    const double &c(const int &direction) const { return f[direction]; }
    void setFixed(const int &direction, const bool &on)
    {
        b.setFlag(bearing(X << direction), on);
        setC(direction, 0);
    }
    void setC(const int &direction, const double &c) // 0 for no spring
    {
        f[direction] = c;
        b.setFlag(bearing(fx << direction), c != 0);
        if(c != 0)
            b.setFlag(bearing(X << direction), false);
    }

    inline bool x() const { return fixed(0); }
    inline bool z() const { return fixed(1); }
    inline bool phi() const { return fixed(2); }
    inline bool xf() const { return (b & fx) == fx; }
    inline bool zf() const { return (b & fz) == fz; }
    inline bool phif() const { return (b & fphi) == fphi; }
    inline const wgv_bearing::bearings &form() const { return b; }
    inline wgv_bearing::bearings simpleform() const { return b & XZPhi; }

    const inline double &c_x() const { return f[0]; }
    const inline double &c_z() const { return f[1]; }
    const inline double &c_phi() const { return f[2]; }

    const inline double &a_x() const { return ax; }
    const inline double &a_z() const { return az; }
    const inline double &a_m() const { return am; }

    const inline double &angle() const { return alp; }

    inline void setForm(const wgv_bearing::bearings b_) { b = b_; }
    inline void setX(const bool &on) { setFixed(0, on); }
    inline void setZ(const bool &on) { setFixed(1, on); }
    inline void setPhi(const bool &on) { setFixed(2, on); }
    inline void setCx(const double &c) { setC(0, c); }
    inline void setCz(const double &c) { setC(1, c); }
    inline void setCphi(const double &c) { setC(2, c); }

    inline void setAngle(const double &alpha) { alp = alpha; }

    inline void setR(const double &Au, const double &Aw, const double &Aphi)
    {
        ax = Au;
        az = Aw;
        am = Aphi;
    }

    friend bool operator!=(wgv_bearing const &one, wgv_bearing const &sec)
    {
        return one.form() != sec.form() ||
               one.c_x() != sec.c_x() ||
               one.c_z() != sec.c_z() ||
               one.c_phi() != sec.c_phi() ||
               one.angle() != sec.angle();
    }

private:
    bearings b;
    double f[3] = {0, 0, 0};
    double alp = 0;

    double ax;
    double az;
    double am;
};

Q_DECLARE_OPERATORS_FOR_FLAGS(wgv_bearing::bearings);

#endif // WGV_BEARING_H
