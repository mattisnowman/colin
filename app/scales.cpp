// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "scales.h"

const QList<scale> &scale::all()
{
    static const QChar equals(0x2259);
    static const QList<scale> list = {
        {QString("u [m%1m]").arg(equals), &Structure::scaleU, &Structure::setScaleU, &Structure::uMax, 0.03},
        {QString("P [N%1m]").arg(equals), &Structure::scaleP, &Structure::setScaleP, &Structure::pMax},
        {QString("q [N/m%1m]").arg(equals), &Structure::scaleLineLoad, &Structure::setScaleLineLoad, &Structure::lineLoadMax},
        {QString("M [Nm%1m]").arg(equals), &Structure::scaleM, &Structure::setScaleM, &Structure::mMax},
        {QObject::tr("results at the mouse"), &Structure::scaleResults, &Structure::setScaleResults, nullptr}};
    return list;
}

void scale::fit(Structure *tw) const
{
    if(!max)
    {
        (tw->*setValue)(1);
        return;
    }
    const QRectF structure = tw->boundingNodeRect();
    const double biggest = (tw->*max)(),
                 size = part * qMax(structure.width(), structure.height());
    if(biggest > 0 && size > 0) // else there is nothing to scale (e.g. no deformation)
        (tw->*setValue)(size / biggest);
}

void scale::fitAll(Structure *tw)
{
    for(const scale &s : all())
        s.fit(tw);
}

void scale::fitResults(Structure *tw)
{
    for(const scale &s : all())
        if(s.max) // the others fit any results
            s.fit(tw);
}
