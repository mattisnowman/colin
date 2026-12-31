// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "colinprogram.h"

#include <QGuiApplication>

#include "catcher.h"
#include "clipboard.h"

colinProgram::colinProgram() :
    program("Colin", tr("structures"), ".colin", "node", "calc", catcher::CatchPreSettings)
{
    const auto showSnaps = [this]
    { catcher::instance().set(isSnapping ? catcher::CatchCases(snaps) : catcher::CatchCases(), snapRange); };
    connect(this, &program::snapChanged, this, showSnaps);
    showSnaps();
    connect(&viewPortSettings::instance(), &viewPortSettings::currentActionChanged, this, [this]
            {
                for(programFile *f : std::as_const(files))
                    static_cast<colinFile *>(f)->started()->finish(); });
    newFile();
}

void colinProgram::showsOther()
{
    for(programFile *f : std::as_const(files))
        static_cast<colinFile *>(f)->calc()->stopWaiting();
    QMetaObject::invokeMethod(shown()->calc(), &calculator::calculateIfNeeded, Qt::QueuedConnection);
}

void colinProgram::opened()
{
    shown()->fitScales();
    shown()->views()->showOpened();
}

bool colinProgram::cancelStarted()
{
    viewPortSettings &settings = viewPortSettings::instance();
    const bool isMoving = shown()->structure()->isMoving();
    if(settings.toClip() != Colin::noRequest)
        clipboard::clear();
    else if(shown()->started()->isStarted() || QGuiApplication::mouseButtons() != Qt::NoButton)
        settings.setCurrentAction(settings.toDraw()); // starts again
    else
        return false;
    if(isMoving)
        shown()->undoStack()->undo(); // the object goes back
    return true;
}

bool colinProgram::canCleanLibrary() const
{
    return std::all_of(files.begin(), files.end(), [](const programFile *f)
                       { return f->isNew(); });
}

void colinProgram::saveSettings() const
{
    program::saveSettings();
    LIB.saveSettings();
    viewPortSettings::instance().saveSettings();
    unitSettings::instance().saveSettings();
}
