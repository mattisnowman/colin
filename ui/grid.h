// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef COLINGRID_H
#define COLINGRID_H

#include <QPainter>
#include <QSettings>
#include <cmath>

#include "viewportsettings.h"

class grid : public QObject
{
    Q_OBJECT
public:
    static grid &instance()
    {
        if(!instance_)
            instance_ = new grid();
        return *instance_;
    }
    void drawGrid(QPainter *p, const QTransform &t, const QRect &rect);
    void drawCordsys(QPainter *p);
    void drawScale(QPainter *p, double zoom);
    bool gridCatch(QPointF *point, const QTransform &t, const int &range);
    bool gridCatch(double *length, double zoom, const int &range);

    const QColor &backgroundColor() const { return viewPortSettings::instance().color(Colin::C_Background); }
    const QColor &gridColor() const { return viewPortSettings::instance().color(Colin::C_Grid); }

    void loadSettings();
    void saveSettings();

private:
    Q_DISABLE_COPY(grid)
    grid() :
        QObject() { loadSettings(); }
    ~grid() { saveSettings(); }
    double cellSize(double zoom, int *exponent = 0) const;
    static grid *instance_;
    int maxabs;
    int minabs;
};

#endif // COLINGRID_H
