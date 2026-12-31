// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef STRUCTPAINTER_H
#define STRUCTPAINTER_H

#include <QPainter>
#include <QPainterPath>

#include "diagrams.h"
#include "structure.h"
#include "unitsettings.h"
#include "viewportsettings.h"
#include "colinicons.h"

// a part of the calculation, to be shown in the structure
struct calculationMarks
{
    QList<Dof> displacements = {};
    QList<Dof> forces = {}; // on the diagonal of K the same as the displacements
    QList<int> beams = {};
    bool unstable = false;  // nothing holds the displacements
    bool stiffness = false; // the displacements are 1, all others are 0

    QList<Dof> dofs() const // each one only once
    {
        QList<Dof> all;
        for(const Dof &d : displacements + forces)
            if(!all.contains(d))
                all.append(d);
        return all;
    }
};

class structPainter
{
public:
    static constexpr double momentRad = 50; // of the arcs in pixels
    static constexpr double fullArc = 345;  // degrees, a longer one would not fit on the circle
    // pixels of the arc for 1 rad, it is never smaller than the rotation
    static double rotationScale(const double &scaleU) { return momentRad * qMax(1., scaleU); }

    structPainter(QPainter *painter, const QTransform &view, const Structure &structure); // meters into pixels
    void drawStruct(const Colin::Elements &toDraw_, const Result *highlighted_ = nullptr);
    void drawMarks(const calculationMarks &marks); // on top of drawStruct()
    void drawMoved(const Dof &d);                  // the beams if only d is 1
    void drawNode(const Node &n, const int &i);
    void drawSupport(const Support &b, const QPointF &po, bool refconf = false);
    void drawBeam(const Beam &s, const int &i);
    void drawStLoad(const Load &l);
    void drawNodeLoad(const Load &l, const QPointF &po);
    void drawTemp(const Load &l, const QLineF &line);
    void drawDoubleLoad(const Load &l, const QLineF &line);

    // The arrows of a moment, rotation or double load, on the screen like the line. scale: pixels for 1 N, 1 Nm or 1 rad
    static QList<QPolygonF> blockArrows(const Load &l, const QLineF &line, const double &scale);
    static QPen roundPen(const QColor &color, const double &width);
    static void drawArcArrow(QPainter *p, const QPointF &center, const double &rad, const double &start, const double &span, const double &head);
    static void drawThermometer(QPainter *p, const QRect &boundingRect, const double &value, const QColor &ink, const bool &hasFocus = false, double *max = 0, double *min = 0);

    QTransform trm;

    static void drawHSpring(QPainter *p, const QPointF &po);
    inline static void drawVSpring(QPainter *p, const QPointF &po)
    {
        p->save();
        p->translate(po);
        p->rotate(-90);
        drawHSpring(p, QPointF(0, 0));
        p->restore();
    }
    static void drawMSpring(QPainter *p, const QPointF &po);

    // the symbol with its angle and its springs
    static void drawSupport(QPainter *p, const Support &b, const QPointF &po);
    inline static void drawHBear(QPainter *p, const QPointF &po)
    {
        p->save();
        p->translate(po);
        p->rotate(90);
        drawVBear(p, QPointF(0, 0));
        p->restore();
    }
    inline static void drawVBear(QPainter *p, const QPointF &po) { drawHVBear(p, po, true); }

    inline static void drawVMBear(QPainter *p, const QPointF &po) { drawHVMBear(p, po, true); }
    inline static void drawHMBear(QPainter *p, const QPointF &po)
    {
        p->save();
        p->translate(po);
        p->rotate(90);
        drawVMBear(p, QPointF(0, 0));
        p->restore();
    }

    static void drawMBear(QPainter *p, const QPointF &po);

    static void drawHVMBear(QPainter *p, const QPointF &po, bool space = false);

    static void drawHVBear(QPainter *p, const QPointF &po, bool space = false);

    static void drawGround(QPainter *p, const QPointF &po);

private:
    QPainter *p;
    const Structure &tw;
    const double scaleM, scaleP, scaleU;
    QColor color(Colin::Color c) const;

    bool drawResults;
    QList<const Result *> results;
    const Result *highlighted = nullptr; // one of the results with its line at the mouse, or null
    bool isPale(const Result *r) const { return highlighted && r != highlighted; }

    // the N, Q or M lines of a beam, one for every active combination
    void drawDiagram(const int &i, const diagram &d);
    void drawValues(const int &i, const diagram &d);
    void drawLines(const int &i, const diagram &d, const QList<const Result *> &lines, const int &lineAlpha, const int &areaAlpha);

    void toBeam(const Beam &s);
    void drawDeformed(const Beam &s, const int &i);
    double drawJoints(const Beam &s, const int &first, const QLineF &line, const QColor &c);
    void drawReactions(const int &node, const QPointF &po);
    void drawLabel(const QPointF &po, const QPointF &side, const QString &text, const double &frameRad = 0);
    void drawDot(const QPointF &po, const double &rad, const QColor &c);
    void drawHotSpot(const QPointF &po);
    void drawLoad(const Load &l, const QPointF &po);
    void drawDisplacement(const Load &l, const QPointF &po);
    void drawBlocks(const Load &l, const QList<QPolygonF> &arrows);

    QColor loadColor(const Load &l) const;
    bool isVisible(const QRectF &r) const;
    bool setHalo(const bool &selected, const double &width = 10);
    Colin::Elements toDraw;
};

#endif // STRUCTPAINTER_H
