// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "csprogram.h"

#include <QClipboard>
#include <QGuiApplication>
#include <QKeyEvent>

#include "svgicons.h"

csProgram::csProgram() :
    program("Colin-cs", tr("cross sections"), ".colin-cs", "colin-cs", "colin-cs", sectionView::Grid | sectionView::Points | sectionView::Orthogonal)
{
    connect(this, &program::snapChanged, this, &csProgram::applySwitches);
    connect(this, &csProgram::holeChanged, this, &csProgram::applySwitches);
    connect(QGuiApplication::clipboard(), &QClipboard::dataChanged, this, &csProgram::clipboardChanged);
    connect(&settings_, &csSettings::changed, this, [this]
            {
                for(programFile *f : std::as_const(files))
                    static_cast<csFile *>(f)->showSettings(); });
    qApp->installEventFilter(this); // for Shift
    newFile();
}

bool csProgram::canPaste() const
{
    return !QGuiApplication::clipboard()->text().isEmpty();
}

void csProgram::startTool(int t)
{
    tool = sectionView::Tool(t);
    shown()->view()->setTool(tool);
    emit holeChanged();
}

void csProgram::holdShift(bool on)
{
    if(on == isShiftHeld)
        return;
    isShiftHeld = on;
    emit holeChanged();
}

bool csProgram::eventFilter(QObject *o, QEvent *e)
{
    const bool isPress = e->type() == QEvent::KeyPress;
    if((isPress || e->type() == QEvent::KeyRelease) && static_cast<QKeyEvent *>(e)->key() == Qt::Key_Shift)
        holdShift(isPress);
    else if(e->type() == QEvent::ApplicationStateChange) // another program gets the release of the key
        holdShift(false);
    return program::eventFilter(o, e);
}

void csProgram::applySwitches()
{
    sectionView *view = shown()->view();
    view->setHole(isHole());
    view->setSnap(isSnapping ? snaps : 0);
    view->setCatchRange(snapRange);
}

void csProgram::showsOther()
{
    applySwitches();
    shown()->view()->setTool(tool);
}

void csProgram::saveSettings() const
{
    program::saveSettings();
    settings_.saveSettings();
}
