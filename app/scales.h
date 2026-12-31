// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SCALES_H
#define SCALES_H

#include "structure.h"

/* The scales of the drawing: deformations, forces, line loads, moments and the results at the mouse */
struct scale
{
    QString name;
    const double &(Structure::*value)() const;
    void (Structure::*setValue)(const double &);
    double (Structure::*max)() const; // the biggest value that is drawn, 0 if the scale is relative to it
    double part = 0.15;               // of the structure, its size after fit()

    void fit(Structure *tw) const; // the biggest value is drawn as large as a part of the structure

    static const QList<scale> &all();
    static void fitAll(Structure *tw);
    static void fitResults(Structure *tw); // after a calculation
};

#endif // SCALES_H
