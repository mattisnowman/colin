// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "diagrams.h"

QList<diagram> diagramsOf(const Structure &tw, const Colin::Elements &shown)
{
    const unitSettings &units = unitSettings::instance();
    QList<diagram> all;
    if(shown.testFlag(Colin::N))
        all.append({&BeamResult::N, &BeamResult::extremesN, Colin::C_Np, Colin::C_Nm, tw.scaleP(), units.force()});
    if(shown.testFlag(Colin::Q))
        all.append({&BeamResult::Q, &BeamResult::extremesQ, Colin::C_Qp, Colin::C_Qm, tw.scaleP(), units.force()});
    if(shown.testFlag(Colin::M))
        all.append({&BeamResult::M, &BeamResult::extremesM, Colin::C_Mp, Colin::C_Mm, tw.scaleM(), units.moment()});
    return all;
}

diagramPlace nearestDiagram(const Structure &tw, const Colin::Elements &shown, const QPointF &pos, double range)
{
    diagramPlace nearest;
    const QList<const Result *> results = tw.activeResults();
    for(int i = 0; i < tw.beam_n(); i++)
    {
        const double l = tw.beam(i).l();
        const QPointF mouse = tw.beam(i).transform().inverted().map(pos);
        if(mouse.x() < 0 || mouse.x() > l)
            continue;
        const double from = qMax(0., mouse.x() - range), to = qMin(l, mouse.x() + range);
        for(const diagram &d : diagramsOf(tw, shown))
            for(const Result *r : results)
            {
                const auto y = [&](double x)
                { return (r->beams.at(i).get()->*d.value)(x)*d.scale; };
                const double slope = (y(to) - y(from)) / (to - from),
                             distance = fabs(y(mouse.x()) - mouse.y()) / hypot(1, slope);
                if(distance < range)
                {
                    range = distance;
                    nearest = {r, i, mouse.x()};
                }
            }
    }
    return nearest;
}
