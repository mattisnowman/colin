// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "calculator.h"

#include <QCoreApplication>

#include "notebook.h"
#include "scales.h"
#include "secondordersolver.h"

calculator::calculator(Structure *tw) :
    tw(tw)
{
    pause.setSingleShot(true);
    pause.setInterval(300);
    connect(&pause, &QTimer::timeout, this, [this]
            { recalculate(this->tw->isSecondOrder()); });
}

// the results are written back when the thread is finished, a short one before the window is drawn again
static void startThread(Solver *w, const bool &isShort)
{
#if QT_CONFIG(thread)
    w->start();
    if(isShort && w->wait(10))                                   // ms, it can take longer than expected
        QCoreApplication::sendPostedEvents(w, QEvent::MetaCall); // writeBack()
#else
    w->run();
    w->writeBack();
#endif
}

void calculator::sendMessage()
{
    if(!tw->isCalculated())
        emit finished(tr("calculation failed"), "error");
    else if(tw->isSecondOrder())
        emit finished(tr("calculation finished, critical load factor %1").arg("<i>α</i><sub>cr</sub> " + (std::isfinite(tw->alphaCr()) ? "= " + notebook::number(tw->alphaCr()) : QString("> %1").arg(Steps::maxAlphaCr))), "warning");
    else
        emit finished(tr("calculation finished"), "warning");
}

void calculator::calculate()
{
    Solver *w = newSolver(tw);
    connect(w, &Solver::calcFinished, this, [this]
            {
                if(tw->isCalculated())
                    scale::fitResults(tw);
                sendMessage(); });
    startThread(w, false);
}

void calculator::calculateIfNeeded()
{
    pause.stop();
    if(!isAutomatic || !tw->needsCalculation())
        return;
    if(tw->isSlow())
        pause.start();
    else
        recalculate(tw->isSecondOrder());
}

// the scales only change if there were no results to see before
void calculator::recalculate(bool withMessage)
{
    const bool nothingShown = !tw->hasDeformation(); // e.g. without loads
    Solver *w = newSolver(tw);
    connect(w, &Solver::calcFinished, this, [=, this]
            {
                if(nothingShown && tw->hasDeformation())
                    scale::fitResults(tw);
                if(withMessage && tw->beam_n() > 0 && tw->indeterminacy() >= 0) // not after every click while it is drawn
                    sendMessage(); });
    startThread(w, !tw->isSlow());
}
