// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "structuremodel.h"

#include "drawing.h"
#include "objectlists.h"
#include "viewportsettings.h"

structureModel::structureModel(Structure *tw) :
    tw(tw)
{
    addObjects(new nodeList(tw), &Structure::addedNode, &Structure::changedNode, &Structure::erasedNode);
    addObjects(new beamList(tw), &Structure::addedBeam, &Structure::changedBeam, &Structure::erasedBeam);
    addObjects(new forceList(tw), &Structure::addedLoad, &Structure::changedLoad, &Structure::erasedLoad);
    addObjects(new temperatureList(tw), &Structure::addedLoad, &Structure::changedLoad, &Structure::erasedLoad);
    addObjects(new displacementList(tw), &Structure::addedLoad, &Structure::changedLoad, &Structure::erasedLoad);
    addObjects(new loadSetList(tw), &Structure::addedLoadSet, &Structure::changedLoadSet, &Structure::erasedLoadSet);
    addObjects(new combinationList(tw), &Structure::addedCombination, &Structure::changedCombination, &Structure::erasedCombination);
    refresh();

    connect(&unitSettings::instance(), &unitSettings::settingschanged, this, &structureModel::refreshLater);
    connect(&viewPortSettings::instance(), &viewPortSettings::settingschanged, this, &structureModel::refreshLater);
    connect(&LIB, &Library::materialEdited, this, &structureModel::refreshLater);
    connect(&LIB, &Library::crossSectionEdited, this, &structureModel::refreshLater);
    connect(tw, &Structure::changedCurrentLoadSet, this, &structureModel::refreshLater);
    connect(tw, &Structure::changedActiveCombination, this, &structureModel::refreshLater);
    connect(tw, &Structure::selectionChanged, this, [this]
            {
                if(!this->tw->isSelectionEmpty())
                    others.clear();
                refreshLater(); });
}

void structureModel::addObjects(objectList *objects, numberSignal added, numberSignal changed, numberSignal erased)
{
    const int list = lists.size();
    addList(objects);
    connect(tw, added, this, [=, this](const int &i)
            { insertObject(list, i); });
    connect(tw, changed, this, &structureModel::refreshLater);
    connect(tw, erased, this, [=, this](const int &i)
            {
                removeObject(list, i);
                others.removeIf([=](const row &r) // the ones behind it have other numbers now
                                { return r.list == list; }); });
}

QColor structureModel::selectionColor() const
{
    return viewPortSettings::instance().color(Colin::C_Selection);
}

bool structureModel::isDrawn(const row &r) const
{
    switch(r.list)
    {
    case Nodes:
        return r.object < tw->node_n() && (r.part < 0 || tw->node(r.object).hasSupport());
    case Beams:
        return r.object < tw->beam_n() && r.part < 0;
    case Forces:
    case Temperatures:
    case Displacements:
        return r.object < tw->load_n();
    default:
        return false;
    }
}

bool structureModel::isSelected(const row &r) const
{
    if(!isDrawn(r))
        return others.contains(r);
    if(r.list == Nodes)
        return r.part < 0 ? tw->node(r.object).isSelected() : tw->node(r.object).support().isSelected();
    return r.list == Beams ? tw->beam(r.object).isSelected() : tw->load(r.object).isSelected();
}

void structureModel::setSelection(const QList<row> &selected)
{
    QList<row> notDrawn;
    tw->blockSignals(true);
    tw->deselectAll();
    for(const row &r : selected)
    {
        if(!isDrawn(r))
            notDrawn.append(r);
        else if(r.list == Nodes && r.part < 0)
            tw->selectNode(r.object, true);
        else if(r.list == Nodes)
            tw->selectSupport(r.object, true);
        else if(r.list == Beams)
            tw->selectBeam(r.object, true);
        else
            tw->selectLoad(r.object, true);
    }
    tw->blockSignals(false);
    tw->emitSelectionChanged();
    others = notDrawn;
}

treeRow structureModel::place(int i) const
{
    row r = rows[i];
    if(r.object >= lists[r.list]->count())
        r.object = -1;
    return r;
}

void structureModel::deleteSelection()
{
    const QList<row> rows = others; // every step can change them
    const bool hasSets = std::any_of(rows.begin(), rows.end(), [](const row &r)
                                     { return r.list == LoadSets || r.list == Combinations; });
    if(!hasSets || !isVisible)
    {
        tw->deleteSelection();
        return;
    }

    tw->beginScript(tr("delete"));
    tw->deleteSelection();
    for(int i = tw->combination_n() - 1; i >= 0; i--)
    {
        for(int j = tw->combination(i).count() - 1; j >= 0; j--)
            if(rows.contains(row{Combinations, i, j}))
                tw->removeLoadSetFromCombination(i, j);
        if(rows.contains(row{Combinations, i, -1}))
            tw->removeCombination(i);
    }
    for(int i = tw->loadSet_n() - 1; i >= 0; i--)
        if(rows.contains(row{LoadSets, i, -1}))
            tw->removeLoadSet(i);
    tw->endScript();
    others.clear();
}
