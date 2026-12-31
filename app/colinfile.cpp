// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "colinfile.h"

#include <QClipboard>
#include <QGuiApplication>
#include <QMimeData>

#include "clipboard.h"
#include "resulttables.h"
#include "scales.h"
#include "xmlreader.h"

colinFile::colinFile(const QString &name) :
    programFile(name)
{
    Structure *tw = structure();
    connect(undoStack(), &QUndoStack::indexChanged, &views_, &structureViews::update);
    connect(tw, &Structure::outdated, &views_, &structureViews::update); // while an object is moved
    connect(&steps_, &calculationSteps::pointed, &views_, &structureViews::setMarks);
    connect(&views_, &structureViews::visibleChanged, this, &colinFile::visibleViewsChanged);
    for(const auto combinationSignal : {&Structure::addedCombination, &Structure::changedCombination, &Structure::erasedCombination})
        connect(tw, combinationSignal, this, &colinFile::combinationsChanged);
    connect(tw, &Structure::changedActiveCombination, this, &colinFile::combinationsChanged);

    connect(tw, &Structure::selectionChanged, this, &colinFile::updateWarnings);               // also after a calculation
    connect(tw, &Structure::outdated, this, &colinFile::updateWarnings, Qt::QueuedConnection); // the structure is just being changed
    updateWarnings();

    // queued: after the change, but before it is drawn
    connect(tw, &Structure::outdated, &calc_, &calculator::calculateIfNeeded, Qt::QueuedConnection);
    connect(tw, &Structure::changedSecondOrder, &calc_, [this] // also by undo
            { calc_.recalculate(true); });
    connect(tw, &Structure::changedSecondOrder, this, &colinFile::secondOrderChanged);
    connect(&calc_, &calculator::finished, this, &colinFile::news);

    // the file contains the materials and cross sections of its beams
    connect(&LIB, &Library::materialEdited, this, [this](int edited)
            { changeIfUsed(edited, &Beam::materialI); });
    connect(&LIB, &Library::crossSectionEdited, this, [this](int edited)
            { changeIfUsed(edited, &Beam::crossSectionI); });
}

void colinFile::changeIfUsed(int edited, const int &(Beam::*index)() const)
{
    for(int i = 0; i < structure_.beam_n(); i++)
        if((structure_.beam(i).*index)() == edited)
            undoStack()->resetClean();
}

bool colinFile::read(QIODevice *file)
{
    const bool ok = XmlReader(&structure_).read(file);
    calc_.isAutomatic = structure()->node_n() < 10 && structure()->beam_n() < 10;
    return ok;
}

void colinFile::setAutomatic(bool on)
{
    calc_.isAutomatic = on;
    emit automaticChanged();
    calc_.calculateIfNeeded();
}

void colinFile::copy()
{
    clipboard::copy(*structure());
}

void colinFile::cut()
{
    copy();
    structure()->deleteSelection();
}

void colinFile::paste()
{
    for(const QString &title : clipboard::paste())
        emit news(title);
}

void colinFile::copyResults()
{
    if(structure()->activeResults().isEmpty())
    {
        emit news(tr("there are no results to copy"), "error");
        return;
    }
    QGuiApplication::clipboard()->setMimeData(resultTables(*structure()));
    emit news(tr("results copied"));
}

void colinFile::fitScales()
{
    scale::fitAll(structure());
}

QVariantList colinFile::combinations()
{
    QVariantList all;
    for(int i = 0; i < structure()->combination_n(); i++)
        all.append(QVariantMap{{"name", structure()->combination(i).name()}, {"isActive", structure()->isActiveCombination(i)}, {"number", i}});
    return all;
}

int colinFile::addLoadSet()
{
    return structure()->addLoadSet(LoadSet(tr("load set %1").arg(structure()->loadSet_n() + 1)));
}

void colinFile::addCombination()
{
    Combination c(tr("combination %1").arg(structure()->combination_n() + 1));
    for(int i = 0; i < structure()->loadSet_n(); i++)
        c.addLoadSet(i, 1);
    structure()->addCombination(c);
}
