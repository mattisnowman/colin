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

#ifndef WGV_BLS_H
#define WGV_BLS_H

#include <QString>
#include <QColor>

#include "wgv_element.h"

/* basic load set: a named group of loads, every load belongs to at most one */
class wgv_bls final : public wgv_element
{
public:
    wgv_bls() {}
    explicit wgv_bls(const QString &name, const QColor &color = QColor()) :
        _name(name), _color(color) {}

    const QString &name() const { return _name; }
    const QColor &color() const { return _color; }
    void setName(const QString &name) { _name = name; }
    void setColor(const QColor &color) { _color = color; }

    // The index of the weight of the beams in a load combination. This set is in
    // no list and has no loads, see wgv::wgv().
    static constexpr int gravity = -2;
    static const wgv_bls &gravitySet()
    {
        static const wgv_bls set("gravity", Qt::gray); // not translated, the name is in the files
        return set;
    }

    // default color of the i-th load set
    static QColor standardColor(const int &i)
    {
        static const char *colors[] = {
            "#000080", "#0000CD", "#20B2AA", "#00BFFF", "#00FA9A", "#00FF00",
            "#32CD32", "#7CFC00", "#ADFF2F", "#FFFF00", "#FFD700", "#FF8C00",
            "#FF7F50", "#FF0000", "#DC143C", "#C71585", "#9932CC"};
        const int count = sizeof(colors) / sizeof(colors[0]);
        return QColor(colors[(i * 5) % count]);
    }

private:
    QString _name;
    QColor _color;
};

#endif // WGV_BLS_H
