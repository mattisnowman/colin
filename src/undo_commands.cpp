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

#include "undo_commands.h"

editNodeUndoCommand::editNodeUndoCommand(wgv_tw *tw, int ind, wgv_node before, wgv_node after, QUndoCommand *parent) :
    with_index(tw, ind, parent)
{
    b = before;
    a = after;
    setText(tr("edit node %1").arg(ind));
}

void editNodeUndoCommand::undo()
{
    t->CommandEditNode(index, b);
}

void editNodeUndoCommand::redo()
{
    t->CommandEditNode(index, a);
}

bool editNodeUndoCommand::mergeWith(const QUndoCommand *other)
{
    Q_ASSERT(id() == other->id());

    const editNodeUndoCommand *oth = static_cast<const editNodeUndoCommand *>(other);
    if(oth->index != index)
        return false;

    // only merge commands that just move the node: the bearing has to be the same
    // before and after the other command
    if(oth->a.hasbearing() && oth->b.hasbearing())
    {
        if(oth->a.bearing() != oth->b.bearing())
            return false;
    }
    else if(!(!oth->a.hasbearing() && !oth->b.hasbearing()))
        return false;

    // and before and after this one
    if(a.hasbearing() && b.hasbearing())
    {
        if(a.bearing() != b.bearing())
            return false;
    }
    else if(!(!a.hasbearing() && !b.hasbearing()))
        return false;

    a = oth->a;
    return true;
}

//-------------------------------------------------------------------------------------------------------------------------

newNodeUndoCommand::newNodeUndoCommand(wgv_tw *tw, wgv_node n, QUndoCommand *parent) :
    with_tw(tw, parent)
{
    e = n;
    setText(tr("add node"));
}

void newNodeUndoCommand::undo()
{
    t->CommandRemoveNode(t->node_n() - 1);
}

void newNodeUndoCommand::redo()
{
    t->CommandInsertNode(t->node_n(), e);
}

//-------------------------------------------------------------------------------------------------------------------------

removeNodeUndoCommand::removeNodeUndoCommand(wgv_tw *tw, int ind, wgv_node n, QUndoCommand *parent) :
    with_index(tw, ind, parent)
{
    e = n;
    setText(tr("remove node %1").arg(ind));
}

void removeNodeUndoCommand::undo()
{
    t->CommandInsertNode(index, e);
}

void removeNodeUndoCommand::redo()
{
    t->CommandRemoveNode(index);
}

//-------------------------------------------------------------------------------------------------------------------------
//-------------------------------------------------------------------------------------------------------------------------
//-------------------------------------------------------------------------------------------------------------------------

editBeamUndoCommand::editBeamUndoCommand(wgv_tw *tw, int ind, wgv_beam before, wgv_beam after, QUndoCommand *parent) :
    with_index(tw, ind, parent)
{
    b = before;
    a = after;
    setText(tr("edit beam %1").arg(ind));
}

void editBeamUndoCommand::undo()
{
    t->CommandEditBeam(index, b);
}

void editBeamUndoCommand::redo()
{
    t->CommandEditBeam(index, a);
}

//-------------------------------------------------------------------------------------------------------------------------

newBeamUndoCommand::newBeamUndoCommand(wgv_tw *tw, wgv_beam n, QUndoCommand *parent) :
    with_tw(tw, parent)
{
    e = n;
    setText(tr("add beam"));
}

void newBeamUndoCommand::undo()
{
    t->CommandRemoveBeam(t->beam_n() - 1);
}

void newBeamUndoCommand::redo()
{
    t->CommandInsertBeam(t->beam_n(), e);
}

//-------------------------------------------------------------------------------------------------------------------------

removeBeamUndoCommand::removeBeamUndoCommand(wgv_tw *tw, int ind, wgv_beam n, QUndoCommand *parent) :
    with_index(tw, ind, parent)
{
    e = n;
    setText(tr("remove beam %1").arg(ind));
}

void removeBeamUndoCommand::undo()
{
    t->CommandInsertBeam(index, e);
}

void removeBeamUndoCommand::redo()
{
    t->CommandRemoveBeam(index);
}

//-------------------------------------------------------------------------------------------------------------------------
//-------------------------------------------------------------------------------------------------------------------------
//-------------------------------------------------------------------------------------------------------------------------

editLoadUndoCommand::editLoadUndoCommand(wgv_tw *tw, int ind, wgv_load before, wgv_load after, QUndoCommand *parent) :
    with_index(tw, ind, parent)
{
    b = before;
    a = after;
    setText(QString(tr("edit load %1")).arg(ind));
}

void editLoadUndoCommand::undo()
{
    t->CommandEditLoad(index, b);
}

void editLoadUndoCommand::redo()
{
    t->CommandEditLoad(index, a);
}

bool editLoadUndoCommand::mergeWith(const QUndoCommand *other)
{
    Q_ASSERT(id() == other->id());

    const editLoadUndoCommand *oth = static_cast<const editLoadUndoCommand *>(other);
    if(oth->index != index)
        return false;
    if(oth->a.typ() != oth->b.typ())
        return false;
    if(a.typ() != b.typ())
        return false;
    if(oth->a.at() != oth->b.at())
    {
        // the load was moved
        if(a.at() != b.at())
        {
            // twice in a row, merge the commands
            a = oth->a;
            return true;
        }
        else
            return false;
    }
    if(a.at() != b.at())
        return false;
    if(a.set() != b.set() || oth->a.set() != oth->b.set())
        return false;

    // only Px, Pz, M or deltaT changed, merge the commands

    a = oth->a;
    return true;
}

//-------------------------------------------------------------------------------------------------------------------------

newLoadUndoCommand::newLoadUndoCommand(wgv_tw *tw, wgv_load n, QUndoCommand *parent) :
    with_tw(tw, parent)
{
    e = n;
    setText(tr("add load"));
}

void newLoadUndoCommand::undo()
{
    t->CommandRemoveLoad(t->load_n() - 1);
}

void newLoadUndoCommand::redo()
{
    t->CommandInsertLoad(t->load_n(), e);
}

//-------------------------------------------------------------------------------------------------------------------------

removeLoadUndoCommand::removeLoadUndoCommand(wgv_tw *tw, int ind, wgv_load n, QUndoCommand *parent) :
    with_index(tw, ind, parent)
{
    e = n;
    setText(tr("remove load %1").arg(ind));
}

void removeLoadUndoCommand::undo()
{
    t->CommandInsertLoad(index, e);
}

void removeLoadUndoCommand::redo()
{
    t->CommandRemoveLoad(index);
}

//-------------------------------------------------------------------------------------------------------------------------
//-------------------------------------------------------------------------------------------------------------------------
//-------------------------------------------------------------------------------------------------------------------------

editBLSUndoCommand::editBLSUndoCommand(wgv_tw *tw, int ind, wgv_bls before, wgv_bls after, QUndoCommand *parent) :
    with_index(tw, ind, parent)
{
    b = before;
    a = after;
    setText(tr("edit load set %1").arg(before.name()));
}

void editBLSUndoCommand::undo()
{
    t->CommandEditBLS(index, b);
}

void editBLSUndoCommand::redo()
{
    t->CommandEditBLS(index, a);
}

//-------------------------------------------------------------------------------------------------------------------------

newBLSUndoCommand::newBLSUndoCommand(wgv_tw *tw, wgv_bls n, QUndoCommand *parent) :
    with_tw(tw, parent)
{
    e = n;
    setText(tr("add load set %1").arg(n.name()));
}

void newBLSUndoCommand::undo()
{
    t->CommandRemoveBLS(t->bls_n() - 1);
}

void newBLSUndoCommand::redo()
{
    t->CommandInsertBLS(t->bls_n(), e);
}

//-------------------------------------------------------------------------------------------------------------------------

removeBLSUndoCommand::removeBLSUndoCommand(wgv_tw *tw, int ind, wgv_bls n, QUndoCommand *parent) :
    with_index(tw, ind, parent)
{
    e = n;
    setText(tr("remove load set %1").arg(n.name()));
}

void removeBLSUndoCommand::undo()
{
    t->CommandInsertBLS(index, e);
}

void removeBLSUndoCommand::redo()
{
    t->CommandRemoveBLS(index);
}

//-------------------------------------------------------------------------------------------------------------------------

editCLSUndoCommand::editCLSUndoCommand(wgv_tw *tw, int ind, wgv_cls before, wgv_cls after, QUndoCommand *parent) :
    with_index(tw, ind, parent)
{
    b = before;
    a = after;
    setText(tr("edit load combination %1").arg(before.name()));
}

void editCLSUndoCommand::undo()
{
    t->CommandEditCLS(index, b);
}

void editCLSUndoCommand::redo()
{
    t->CommandEditCLS(index, a);
}

//-------------------------------------------------------------------------------------------------------------------------

newCLSUndoCommand::newCLSUndoCommand(wgv_tw *tw, wgv_cls n, QUndoCommand *parent) :
    with_tw(tw, parent)
{
    e = n;
    setText(tr("add load combination %1").arg(n.name()));
}

void newCLSUndoCommand::undo()
{
    t->CommandRemoveCLS(t->cls_n() - 1);
}

void newCLSUndoCommand::redo()
{
    t->CommandInsertCLS(t->cls_n(), e);
}

//-------------------------------------------------------------------------------------------------------------------------

removeCLSUndoCommand::removeCLSUndoCommand(wgv_tw *tw, int ind, wgv_cls n, QUndoCommand *parent) :
    with_index(tw, ind, parent)
{
    e = n;
    setText(tr("remove load combination %1").arg(n.name()));
}

void removeCLSUndoCommand::undo()
{
    t->CommandInsertCLS(index, e);
}

void removeCLSUndoCommand::redo()
{
    t->CommandRemoveCLS(index);
}

//-------------------------------------------------------------------------------------------------------------------------
