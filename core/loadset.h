// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef LOADSET_H
#define LOADSET_H

#include <QString>
#include <QColor>

#include "element.h"

/* basic load set: a named group of loads, every load belongs to at most one */
class LoadSet final : public Element
{
public:
    LoadSet() {}
    explicit LoadSet(const QString &name, const QColor &color = QColor()) :
        _name(name), _color(color) {}

    const QString &name() const { return _name; }
    const QColor &color() const { return _color; }
    void setName(const QString &name) { _name = name; }
    void setColor(const QColor &color) { _color = color; }

    // The index of the weight of the beams in a load combination. This set is in
    // no list and has no loads, see Solver::Solver().
    static constexpr int gravity = -2;
    static const LoadSet &gravitySet()
    {
        static const LoadSet set("gravity", Qt::gray); // not translated, the name is in the files
        return set;
    }

    // default color of the i-th load set
    static QColor standardColor(const int &i)
    {
        static const char *const colors[] = {
            "#3d6fb6", "#3a9d7c", "#8a63b8", "#b8902f", "#c45c7c", "#4a9fb8", "#7d8f3a", "#a0674b"};
        return QColor(colors[i % std::size(colors)]);
    }

private:
    QString _name;
    QColor _color;
};

#endif // LOADSET_H
