// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef DIAGRAMS_H
#define DIAGRAMS_H

#include "structure.h"
#include "unitsettings.h"

/* N, Q or M */
struct diagram
{
    BeamResult::function value;
    QList<double> BeamResult::*extremes;
    Colin::Color positive, negative;
    double scale;
    Unit unit;
};
QList<diagram> diagramsOf(const Structure &tw, const Colin::Elements &shown);

/* A place on the line of a diagram */
struct diagramPlace
{
    const Result *result = nullptr; // no line is near
    int beam = -1;
    double x = 0;
};
diagramPlace nearestDiagram(const Structure &tw, const Colin::Elements &shown, const QPointF &pos, double range); // meters

#endif // DIAGRAMS_H
