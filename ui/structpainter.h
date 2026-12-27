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

#ifndef STRUCTPAINTER_H
#define STRUCTPAINTER_H

#include <QObject>
#include <QPainter>

#include "structure.h"
#include "viewportsettings.h"
#include "colinicons.h"

// a part of the calculation, to be shown in the structure
struct calculationMarks
{
    QList<Dof> dofs;
    QList<int> beams;
    bool unstable = false; // nothing holds the dofs
};

class structPainter
{
public:
    static constexpr double momentRad = 50; // of the arcs in pixels

    structPainter();
    void drawStruct(const Structure &t, QPainter *painter, const QTransform &trans, const Colin::Elements &toDraw_);
    void drawMarks(const Structure &t, const calculationMarks &marks); // on top of drawStruct()
    void drawNode(const Node &n, const int &i);
    void drawSupport(const Support &b, const QPointF &po, bool refconf = false);
    void drawBeam(const Beam &s, const int &i);
    void drawStLoad(const Load &l);
    void drawNodeLoad(const Load &l, const QPointF &po);
    void drawTemp(const Load &l, const QLineF &line);
    void drawDoubleLoad(const Load &l, const QLineF &line);

    static QPen roundPen(const QColor &color, const double &width);
    static void drawArrow(QPainter *p, const QPointF &from, const QPointF &to, const double &head);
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
    viewPortSettings *v;
    QColor color(Colin::Color c) const;

    double scaleM,
        scaleP,
        scaleU;

    bool withText;
    bool drawResults;
    QList<const Result *> results;

    // the N, Q or M lines of a beam, one for every active combination
    template <class P>
    void drawDiagram(const QList<P> &f, const int &max_n, const QColor &cp, const QColor &cm,
                     const double &l, const double &scale, const double &prefix);

    void toBeam(const Beam &s);
    void drawDiagrams(const Beam &s, const int &i);
    void drawDeformed(const Beam &s, const int &i);
    double drawJoints(const Beam &s, const int &first, const QLineF &line, const QColor &c);
    void drawReactions(const Support &b, const QPointF &po);
    void drawLabel(const QPointF &po, const QPointF &side, const QString &text, const double &frameRad = 0);
    void drawDot(const QPointF &po, const double &rad, const QColor &c);
    void drawHotSpot(const QPointF &po);
    void drawLoad(const Load &l, const QPointF &po);
    void drawMoment(const Load &l, const QPointF &po);
    void drawDisplacement(const Load &l, const QPointF &po);
    void drawBlocks(const Load &l, const QList<QPolygonF> &arrows);
    double momentAngle(const double &M) const;

    const Structure *struct_;
    QColor loadColor(const Load &l) const;
    bool setHalo(const bool &selected, const double &width = 10);
    Colin::Elements toDraw;
};

#endif // STRUCTPAINTER_H
