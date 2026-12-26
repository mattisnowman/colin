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

#include "treeview.h"
#include "loadvalue.h"
#include "unitsettings.h"
#include "colinicons.h"

#include "loadsetmenu.h"
#include "objectmenu.h"
#include "viewportsettings.h"

#include <QColorDialog>
#include <QHeaderView>
#include <QSignalBlocker>

treeView::treeView(wgv_tw *tw, QWidget *parent) :
    QTreeWidget(parent),
    tw(tw)
{
    this->setColumnCount(6);
    this->setRootIsDecorated(true);
    this->setRootIndex(QModelIndex());
    this->setHeaderHidden(true); // every list has its own titles
    // the first column fits its texts, the others share the rest
    header()->setSectionResizeMode(QHeaderView::Stretch);
    header()->setSectionResizeMode(0, QHeaderView::ResizeToContents);

    nodeParent = new QTreeWidgetItem(this);
    nodeParent->setIcon(0, colinIcons::instance().icon(Colin::drawNode));

    beamParent = new QTreeWidgetItem(this);
    beamParent->setIcon(0, colinIcons::instance().icon(Colin::drawBeam));

    loadParent = new QTreeWidgetItem(this);
    loadParent->setIcon(0, colinIcons::instance().icon(Colin::drawNLoad));

    blsParent = new QTreeWidgetItem(this);
    blsParent->setIcon(0, loadSetMenu::setsIcon(false));

    clsParent = new QTreeWidgetItem(this);
    clsParent->setIcon(0, loadSetMenu::setsIcon(true));

    setHeader();

    this->addTopLevelItem(nodeParent);
    this->addTopLevelItem(beamParent);
    this->addTopLevelItem(loadParent);
    this->addTopLevelItem(blsParent);
    this->addTopLevelItem(clsParent);

    for(int i = 0; i < topLevelItemCount(); i++)
        topLevelItem(i)->setExpanded(true);

    this->setSelectionBehavior(QAbstractItemView::SelectRows);
    this->setSelectionMode(QAbstractItemView::ExtendedSelection);
    delegate = new treeDelegate(this);
    this->setItemDelegate(delegate);
    this->setIconSize(QSize(24, 24));
    this->setAllColumnsShowFocus(true);
    this->setAlternatingRowColors(true);
    this->setUniformRowHeights(true);

    for(int i = 0; i < columnCount(); i++)
    {
        nodeParent->setData(i, 32, wgv_tw::uneditable);
        beamParent->setData(i, 32, wgv_tw::uneditable);
        loadParent->setData(i, 32, wgv_tw::uneditable);
        blsParent->setData(i, 32, wgv_tw::uneditable);
        clsParent->setData(i, 32, wgv_tw::uneditable);
    }

    fill();

    setContextMenuPolicy(Qt::CustomContextMenu);

    connect(&unitSettings::instance(), SIGNAL(settingschanged()),
                                              this, SLOT(actualEH()));

    // the beams show the names of their material and cross section
    connect(&LIB, SIGNAL(matEdited(int)),
                  this, SLOT(actualizeBeams()));

    connect(&LIB, SIGNAL(profileEdited(int)),
                  this, SLOT(actualizeBeams()));

    connect(tw, SIGNAL(selectionChanged()),
                       this, SLOT(actualSelection()));

    connect(tw, SIGNAL(beginS(QString)),
                       this, SLOT(disableSelection()));

    connect(tw, SIGNAL(endS()),
                       this, SLOT(enableSelection()));

    connect(tw, SIGNAL(addedBeam(int)),
                       this, SLOT(addBeam(int)));

    connect(tw, SIGNAL(addedLoad(int)),
                       this, SLOT(addLoad(int)));

    connect(tw, SIGNAL(addedNode(int)),
                       this, SLOT(addNode(int)));

    connect(tw, SIGNAL(changedBeam(int)),
                       this, SLOT(setBeam(int)));

    connect(tw, SIGNAL(changedNode(int)),
                       this, SLOT(setNode(int)));

    connect(tw, SIGNAL(changedLoad(int)),
                       this, SLOT(setLoad(int)));

    connect(tw, SIGNAL(erasedBeam(int)),
                       this, SLOT(removeBeam(int)));

    connect(tw, SIGNAL(erasedNode(int)),
                       this, SLOT(removeNode(int)));

    connect(tw, SIGNAL(erasedLoad(int)),
                       this, SLOT(removeLoad(int)));

    connect(tw, SIGNAL(addedBLS(int)),
                       this, SLOT(addBLS(int)));

    connect(tw, SIGNAL(addedCLS(int)),
                       this, SLOT(addCLS(int)));

    connect(tw, SIGNAL(changedBLS(int)),
                       this, SLOT(setBLS(int)));

    connect(tw, SIGNAL(changedCLS(int)),
                       this, SLOT(setCLS(int)));

    connect(tw, SIGNAL(erasedBLS(int)),
                       this, SLOT(removeBLS(int)));

    connect(tw, SIGNAL(erasedCLS(int)),
                       this, SLOT(removeCLS(int)));

    connect(tw, SIGNAL(changedCurrentBLS()),
                       this, SLOT(actualizeBLS()));

    connect(tw, SIGNAL(changedActiveCLS()),
                       this, SLOT(actualizeCLS()));

    connect(this, SIGNAL(itemSelectionChanged()),
                         this, SLOT(selectedStructChanged()));

    connect(this, SIGNAL(clicked(QModelIndex)),
                         this, SLOT(popupEditor(QModelIndex)));

    connect(this, SIGNAL(itemChanged(QTreeWidgetItem*,int)),
                         this, SLOT(writeData(QTreeWidgetItem*,int)));

    connect(delegate, &treeDelegate::closeEditor, // also if only the focus is gone
            this, &treeView::closeOpenEditor);

    connect(delegate, SIGNAL(openNext()),
                             this, SLOT(nextColumn()));

    connect(delegate, SIGNAL(openPrevious()),
                             this, SLOT(previousColumn()));

    connect(delegate, SIGNAL(openNextItem()),
                             this, SLOT(nextItem()));

    connect(delegate, SIGNAL(openPreviousItem()),
                             this, SLOT(previousItem()));

    connect(this, SIGNAL(customContextMenuRequested(QPoint)),
                         this, SLOT(popupMenu(QPoint)));
}

void treeView::addNode(const int &i)
{
    QTreeWidgetItem *node = new QTreeWidgetItem();
    node->setIcon(0, colinIcons::instance().icon(Colin::drawNode));

    node->setData(0, 32, wgv_tw::ID_node);
    node->setData(1, 32, wgv_tw::x);
    node->setData(2, 32, wgv_tw::z);
    node->setData(3, 32, wgv_tw::uneditable);
    node->setData(4, 32, wgv_tw::uneditable);
    node->setData(5, 32, wgv_tw::uneditable);

    insertRow(nodeParent, i, node);
    setNode(i);
    recount(nodeParent, i);
    actualizePositions();
}

void treeView::addBeam(const int &i)
{
    QTreeWidgetItem *beam = new QTreeWidgetItem();
    beam->setIcon(0, colinIcons::instance().icon(Colin::drawBeam));
    beam->setData(0, 32, wgv_tw::ID_beam);
    beam->setData(1, 32, wgv_tw::leftNode);
    beam->setData(2, 32, wgv_tw::rightNode);
    beam->setData(3, 32, wgv_tw::Mat);
    beam->setData(4, 32, wgv_tw::Profile);
    beam->setData(5, 32, wgv_tw::uneditable);

    QTreeWidgetItem *joints;

    for(int j = 0; j < 6; j++)
    {
        joints = new QTreeWidgetItem(beam);
        joints->setData(0, 32, wgv_tw::uneditable);
        joints->setData(1, 32, wgv_tw::Spring);
        joints->setData(2, 32, wgv_tw::uneditable);
        joints->setData(3, 32, wgv_tw::uneditable);
        joints->setData(4, 32, wgv_tw::uneditable);
        joints->setData(5, 32, wgv_tw::uneditable);
    }

    insertRow(beamParent, i, beam); // with its hinges, changes of a shown row are taken as an input
    setBeam(i);
    recount(beamParent, i);
    actualizePositions();
}

void treeView::addLoad(const int &i)
{
    QTreeWidgetItem *load = new QTreeWidgetItem();
    load->setData(0, 32, wgv_tw::ID_load);
    load->setData(1, 32, wgv_tw::theLoadsBeam);
    load->setData(5, 32, wgv_tw::LoadSet);

    insertRow(loadParent, i, load);
    setLoad(i);
    recount(loadParent, i);
}

// The selection can change while the rows are moved. They do not fit to the structure then
void treeView::insertRow(QTreeWidgetItem *parent, const int &i, QTreeWidgetItem *row)
{
    const QSignalBlocker blocker(this);
    parent->insertChild(i, row);
}

void treeView::deleteRow(QTreeWidgetItem *row)
{
    QTreeWidgetItem *parent = row->parent(), *next = parent->child(parent->indexOfChild(row) + 1);
    if(currentItem() == row || (currentItem() && currentItem()->parent() == row)) // Qt would also select the next one
        setCurrentItem(next ? next : parent, currentColumn(), QItemSelectionModel::NoUpdate);
    delete row;
}

void treeView::removeRow(QTreeWidgetItem *parent, const int &i)
{
    closeOpenEditor();
    const QSignalBlocker blocker(this);
    deleteRow(parent->child(i));
    recount(parent, i);
}

void treeView::removeNode(const int &i)
{
    removeRow(nodeParent, i);
    actualizePositions();
}

void treeView::removeBeam(const int &i)
{
    removeRow(beamParent, i);
    actualizePositions();
}

void treeView::removeLoad(const int &i)
{
    removeRow(loadParent, i);
}

QString treeView::springText(const bool &locked, const double &c)
{
    if(locked)
        return tr("locked");
    return c == 0 ? tr("free") : "c = " + unitSettings::instance().shortText(c);
}

void treeView::setNode(const int &i, const wgv_node &n)
{
    blockSignals(true);
    QTreeWidgetItem *node = nodeParent->child(i);
    QTreeWidgetItem *bear;
    node->setSelected(n.isSelected()); // undo also brings back the selection
    node->setText(1, unitSettings::instance().shortText(n.x()));
    node->setText(2, unitSettings::instance().shortText(n.z()));
    // the angle belongs to the support, without one there is nothing to rotate
    node->setData(3, 32, n.hasbearing() ? wgv_tw::alpha_k : wgv_tw::uneditable);
    node->setText(3, n.hasbearing() ? unitSettings::instance().shortText(-n.angle() * ANGLEPREFIX) : QString());
    if(n.hasbearing())
    {
        if(node->childCount() == 0)
        {
            bear = new QTreeWidgetItem(node);
            bear->setData(0, 32, wgv_tw::uneditable);
            bear->setData(1, 32, wgv_tw::Bearing_h);
            bear->setData(2, 32, wgv_tw::Bearing_v);
            bear->setData(3, 32, wgv_tw::Bearing_m);
            bear->setData(4, 32, wgv_tw::uneditable);
            bear->setData(5, 32, wgv_tw::uneditable);
        }
        else
            bear = node->child(0);
        bear->setIcon(0, colinIcons::instance().icon(n.bearing().simpleform()));
        bear->setSelected(n.bearing().isSelected());

        for(int j = 0; j < 3; j++)
            bear->setText(j + 1, springText(n.bearing().fixed(j), n.bearing().c(j) * unitSettings::instance().springFactor(j)));
    }
    else
    {
        if(node->childCount() != 0)
        {
            if(node->child(0) == openitem)
                openitem = 0;
            deleteRow(node->child(0));
        }
    }
    blockSignals(false);
}

void treeView::showEnds(QTreeWidgetItem *item, const wgv_beam &b)
{
    item->setText(1, QString::number(b.leftNodeI()));
    item->setText(2, QString::number(b.rightNodeI()));
}

// a new or a deleted node or beam changes the numbers of the ones behind it
void treeView::actualizePositions()
{
    const QSignalBlocker blocker(this);
    for(int i = 0; i < rowCount(beamParent); i++)
        showEnds(beamParent->child(i), tw->beam(i));
    for(int i = 0; i < rowCount(loadParent); i++)
        loadParent->child(i)->setText(1, QString::number(tw->load(i).at()));
}

void treeView::setBeam(const int &i, const wgv_beam &b)
{
    blockSignals(true);
    QTreeWidgetItem *beam = beamParent->child(i);
    beam->setSelected(b.isSelected());
    showEnds(beam, b);
    beam->setText(3, QString("%1").arg(b.Mat().name()));
    beam->setText(4, QString("%1").arg(b.Profile().name()));

    const colinIcons &icons = colinIcons::instance();
    const QIcon hinges[3] = {icons.icon(Colin::drawJointN), icons.icon(Colin::drawJointQ), icons.icon(Colin::drawJointM)};

    for(int j = 0; j < 6; j++)
    {
        beam->child(j)->setText(0, QString(tr("hinge") + " %1").arg(j));
        beam->child(j)->setText(1, springText(!b.joint(j), b.spring(j) * unitSettings::instance().springFactor(j)));
        if(b.joint(j))
            beam->child(j)->setIcon(0, b.hasSpring(j) ? icons.icon(Colin::Spring) : hinges[j % 3]);
        else
            beam->child(j)->setIcon(0, QIcon());
    }
    blockSignals(false);
}

QString treeView::loadTitle(const int &i, const wgv_load &l)
{
    return QString("#%1 %2").arg(i).arg(loadNames().value(int(l.typ())));
}

void treeView::setLoad(const int &i, const wgv_load &l)
{
    blockSignals(true);
    QTreeWidgetItem *load = loadParent->child(i);
    load->setSelected(l.isSelected());
    load->setIcon(0, colinIcons::instance().icon(l.typ()));
    load->setText(0, loadTitle(i, l));
    showPlace(load, l);
    load->setText(1, QString::number(l.at()));
    for(const wgv_load::component c : {wgv_load::X, wgv_load::Z, wgv_load::Phi})
    {
        load->setData(2 + c, 32, l.has(c) ? wgv_tw::Px + int(c) : wgv_tw::uneditable);
        load->setText(2 + c, l.has(c) ? unitSettings::instance().shortText(l.value(c) * loadValue(l, c).factor) : "-");
    }
    showSet(load, l);
    blockSignals(false);
}

// if the position is the number of a node or of a beam
void treeView::showPlace(QTreeWidgetItem *item, const wgv_load &l)
{
    const QSignalBlocker blocker(this);
    item->setIcon(1, colinIcons::instance().icon(l.isOnBeam() ? Colin::drawBeam : Colin::drawNode));
}

/**************************************
 *  LOAD SETS AND LOAD COMBINATIONS   *
 **************************************/

void treeView::showSet(QTreeWidgetItem *item, const wgv_load &l)
{
    item->setText(5, l.set() < 0 ? treeDelegate::tr("none") : tw->bls(l.set()).name());
    item->setIcon(5, l.set() < 0 ? QIcon() : loadSetMenu::icon(tw->bls(l.set()).color()));
}

QTreeWidgetItem *treeView::newRow(const int &kind, const QStringList &hints, const QIcon &icon)
{
    QTreeWidgetItem *row = new QTreeWidgetItem();
    for(int j = 0; j < columnCount(); j++)
        row->setData(j, 32, wgv_tw::uneditable);
    row->setIcon(0, icon);
    for(int j = 0; j < hints.size(); j++)
    {
        row->setData(j + 1, 32, kind);
        row->setData(j + 1, treeDelegate::hintRole, hints.at(j));
        showHint(row, j + 1);
    }
    if(kind == wgv_tw::newCLSBLS)
        row->setText(2, tr("factor"));
    for(int j = 0; j < columnCount(); j++)
        row->setForeground(j, palette().brush(QPalette::Disabled, QPalette::Text));
    return row;
}

void treeView::closeOpenEditor()
{
    QWidget *editor = openitem ? itemWidget(openitem, opencolumn) : 0;
    if(editor)
    {
        editor->removeEventFilter(delegate); // it would write the value, maybe to the row behind a deleted one
        closePersistentEditor(openitem, opencolumn);
    }
    openitem = 0;
}

void treeView::addBLS(const int &i)
{
    QTreeWidgetItem *set = new QTreeWidgetItem();
    for(int j = 0; j < columnCount(); j++)
        set->setData(j, 32, wgv_tw::uneditable);
    set->setData(0, 32, wgv_tw::ID_bls);
    set->setData(1, 32, wgv_tw::BLSname);

    set->setIcon(0, loadSetMenu::setsIcon(false));
    blsParent->insertChild(i, set);
    actualizeBLS();
}

void treeView::removeBLS(const int &i)
{
    closeOpenEditor();
    deleteRow(blsParent->child(i));
    actualizeBLS();
}

void treeView::setBLS(const int &)
{
    // the name is also shown by the loads and the combinations
    actualizeBLS();
}

void treeView::actualizeBLS()
{
    const QSignalBlocker blocker(this);
    for(int i = 0; i < rowCount(blsParent); i++)
    {
        QTreeWidgetItem *set = blsParent->child(i);
        set->setText(0, QString("#%1").arg(i));
        set->setText(1, tw->bls(i).name());
        set->setIcon(2, loadSetMenu::icon(tw->bls(i).color()));
        set->setText(2, tw->bls(i).color().name());
        QFont f(font());
        f.setBold(i == tw->currentBLS()); // new loads get this set
        set->setFont(1, f);
    }
    for(int i = 0; i < rowCount(loadParent); i++)
        showSet(loadParent->child(i), tw->load(i));
    actualizeCLS();
}

void treeView::addCLS(const int &i)
{
    QTreeWidgetItem *set = new QTreeWidgetItem();
    for(int j = 0; j < columnCount(); j++)
        set->setData(j, 32, wgv_tw::uneditable);
    set->setData(0, 32, wgv_tw::ID_cls);
    set->setData(1, 32, wgv_tw::CLSname);
    set->setData(2, 32, wgv_tw::CLSactive);
    set->setIcon(0, loadSetMenu::setsIcon(true));
    set->addChild(newRow(wgv_tw::newCLSBLS, {tr("add load set")}, loadSetMenu::setsIcon(false, true)));

    clsParent->insertChild(i, set);
    set->setExpanded(true);
    actualizeCLS();
}

void treeView::removeCLS(const int &i)
{
    closeOpenEditor();
    deleteRow(clsParent->child(i));
    actualizeCLS();
}

void treeView::setCLS(const int &i)
{
    const QSignalBlocker blocker(this);
    const wgv_cls &c = tw->cls(i);
    QTreeWidgetItem *set = clsParent->child(i);
    set->setText(0, QString("#%1").arg(i));
    set->setText(1, c.name());
    set->setCheckState(2, tw->isActiveCLS(i) ? Qt::Checked : Qt::Unchecked); // its results are shown

    // the rows are reused, one of them may just be edited
    if(rowCount(set) > c.count())
        closeOpenEditor();
    while(rowCount(set) > c.count())
        deleteRow(set->child(rowCount(set) - 1));
    while(rowCount(set) < c.count())
    {
        QTreeWidgetItem *part = new QTreeWidgetItem();
        for(int j = 0; j < columnCount(); j++)
            part->setData(j, 32, wgv_tw::uneditable);
        part->setData(1, 32, wgv_tw::CLSBLS);
        part->setData(2, 32, wgv_tw::CLSBLSfac);
        set->insertChild(rowCount(set), part);
    }
    for(int j = 0; j < c.count(); j++)
    {
        set->child(j)->setIcon(1, loadSetMenu::icon(tw->bls(c.bls(j)).color()));
        set->child(j)->setText(1, tw->bls(c.bls(j)).name());
        set->child(j)->setText(2, unitSettings::instance().shortText(c.fac(j)));
    }
}

void treeView::actualizeCLS()
{
    for(int i = 0; i < rowCount(clsParent); i++)
        setCLS(i);
}

void treeView::chooseColor(const int &bls)
{
    const QColor color = QColorDialog::getColor(tw->bls(bls).color(), this, tw->bls(bls).name());
    if(color.isValid() && color != tw->bls(bls).color())
        tw->setBLSColor(bls, color);
}

void treeView::popupBLSMenu(const QPoint &p, const int &bls)
{
    QMenu menu(this);
    QAction *newA = menu.addAction(tr("new load set"));
    QAction *colorA = 0, *currentA = 0, *deleteA = 0;
    if(bls >= 0)
    {
        menu.addSeparator();
        colorA = menu.addAction(tr("color"));
        currentA = menu.addAction(tr("use for new loads"));
        currentA->setCheckable(true);
        currentA->setChecked(bls == tw->currentBLS());
        menu.addSeparator();
        deleteA = menu.addAction(tr("delete"));
    }

    QAction *a = menu.exec(viewport()->mapToGlobal(p));
    if(!a)
        return;
    closeOpenEditor();
    if(a == newA)
        tw->addBLS(wgv_bls(tr("load set %1").arg(tw->bls_n() + 1)));
    else if(a == colorA)
        chooseColor(bls);
    else if(a == currentA)
        tw->setCurrentBLS(bls);
    else if(a == deleteA)
        tw->removeBLS(bls);
}

void treeView::addLoadSetMenu(QMenu *menu, const int &cls)
{
    QMenu *addM = menu->addMenu(tr("add load set"));
    const auto add = [&](int i)
    {
        if(!tw->cls(cls).contains(i))
            addM->addAction(loadSetMenu::icon(tw->bls(i).color()), tw->bls(i).name(), this, [this, cls, i]
                            {
                                closeOpenEditor();
                                tw->addBLStoCLS(cls, i, 1); });
    };
    for(int i = 0; i < tw->bls_n(); i++)
        add(i);
    add(wgv_bls::gravity);
    addM->setEnabled(!addM->isEmpty());
}

void treeView::popupCLSMenu(const QPoint &p, const int &cls)
{
    QMenu menu(this);
    QAction *newA = menu.addAction(tr("new combination"));
    QAction *showA = 0, *deleteA = 0;
    if(cls >= 0)
    {
        menu.addSeparator();
        showA = menu.addAction(tr("show results"));
        showA->setCheckable(true);
        showA->setChecked(tw->isActiveCLS(cls));
        addLoadSetMenu(&menu, cls);
        menu.addSeparator();
        deleteA = menu.addAction(tr("delete"));
    }

    QAction *a = menu.exec(viewport()->mapToGlobal(p));
    if(!a)
        return;
    closeOpenEditor();
    if(a == newA)
    {
        // start with all load sets, the factors are edited afterwards
        wgv_cls c(tr("combination %1").arg(tw->cls_n() + 1));
        for(int i = 0; i < tw->bls_n(); i++)
            c.addBLS(i, 1);
        tw->addCLS(c);
    }
    else if(a == showA)
        tw->setActiveCLS(cls, showA->isChecked());
    else if(a == deleteA)
        tw->removeCLS(cls);
}

void treeView::popupCLSBLSMenu(const QPoint &p, const int &cls, const int &part)
{
    QMenu menu(this);
    addLoadSetMenu(&menu, cls);
    if(part < tw->cls(cls).count())
    {
        menu.addSeparator();
        menu.addAction(tr("delete"), this, [this, cls, part]
                       {
                           closeOpenEditor();
                           tw->removeBLSfromCLS(cls, part); });
    }
    menu.exec(viewport()->mapToGlobal(p));
}

void treeView::recount(QTreeWidgetItem *parent, const int &i)
{
    const QSignalBlocker blocker(this);
    for(int j = i; j < rowCount(parent); j++)
    {
        parent->child(j)->setText(0, parent == loadParent ? loadTitle(j, tw->load(j)) : QString("#%1").arg(j));
    }
}

void treeView::actualEH()
{
    setHeader();
    for(int i = 0; i < tw->node_n(); i++)
        setNode(i);
    actualizeBeams();
    for(int i = 0; i < tw->load_n(); i++)
        setLoad(i);
    actualizeCLS();
}

void treeView::setHeader()
{
    const QSignalBlocker blocker(this); // nothing of this is a change by the user
    nodeParent->setText(0, tr("nodes"));
    nodeParent->setText(1, "X[m]");
    nodeParent->setText(2, "Z[m]");
    nodeParent->setText(3, QString(QChar(0x03B1)) + "[°]");
    beamParent->setText(0, tr("beams"));
    beamParent->setText(1, tr("left node"));
    beamParent->setText(2, tr("right node"));
    beamParent->setText(3, tr("material"));
    beamParent->setText(4, tr("cross section"));
    loadParent->setText(0, tr("loads"));
    loadParent->setText(1, tr("position"));
    loadParent->setText(2, QString("Px[%1]/[%1/m]").arg(unitSettings::instance().Peh()));
    loadParent->setText(3, QString("Pz[%1]/[%1/m]").arg(unitSettings::instance().Peh()));
    loadParent->setText(4, QString("M[%1]").arg(unitSettings::instance().Meh()));
    loadParent->setText(5, tr("load set"));
    blsParent->setText(0, tr("load sets"));
    blsParent->setText(1, tr("name"));
    blsParent->setText(2, tr("color"));
    clsParent->setText(0, tr("combinations"));
    clsParent->setText(1, tr("name"));
    clsParent->setText(2, tr("active"));

    int width = 0; // of the longest title, no column gets narrower
    for(int i = 0; i < topLevelItemCount(); i++)
        for(int j = 1; j < columnCount(); j++)
            width = qMax(width, sizeHintForIndex(indexFromItem(topLevelItem(i), j)).width());
    header()->setMinimumSectionSize(width);
}

void treeView::actualizeBeams()
{
    for(int i = 0; i < tw->beam_n(); i++)
        setBeam(i);
}

void treeView::fill()
{
    selectionisUpToDate = true;
    openitem = 0;
    nodeParent->addChild(newRow(wgv_tw::newNode, {tr("x"), tr("z")}, colinIcons::svgIcon("node_plus")));
    beamParent->addChild(newRow(wgv_tw::newBeam, {tr("from"), tr("to")}, colinIcons::svgIcon("beam_plus")));
    QTreeWidgetItem *newLoad = newRow(wgv_tw::newLoad, {tr("node or beam")}, colinIcons::svgIcon("load_plus"));
    newLoad->setData(0, 32, wgv_tw::newLoadTyp);
    newLoad->setData(0, treeDelegate::hintRole, tr("type"));
    showHint(newLoad, 0);
    loadParent->addChild(newLoad);
    blsParent->addChild(newRow(wgv_tw::newBLS, {tr("add load set")}, loadSetMenu::setsIcon(false, true)));
    clsParent->addChild(newRow(wgv_tw::newCLS, {tr("add combination")}, loadSetMenu::setsIcon(true, true)));
    for(int i = 0; i < tw->node_n(); i++)
        addNode(i);
    for(int i = 0; i < tw->beam_n(); i++)
        addBeam(i);
    for(int i = 0; i < tw->load_n(); i++)
        addLoad(i);
    for(int i = 0; i < tw->bls_n(); i++)
        addBLS(i);
    for(int i = 0; i < tw->cls_n(); i++)
        addCLS(i);

    enableSelection();
}

void treeView::actualSelection()
{
    if(selectionisUpToDate)
        return;
    selectionisUpToDate = true;
    if(!tw->isSelectionEmpty())
        clearSelection(); // also the rows that are not in the drawing, like the load sets
    for(int i = 0; i < tw->node_n(); i++)
    {
        nodeParent->child(i)->setSelected(tw->node(i).isSelected());
        if(tw->node(i).hasbearing())
        {
            nodeParent->child(i)->child(0)->setSelected(tw->node(i).bearing().isSelected());
        }
    }
    for(int i = 0; i < tw->beam_n(); i++)
        beamParent->child(i)->setSelected(tw->beam(i).isSelected());
    for(int i = 0; i < tw->load_n(); i++)
        loadParent->child(i)->setSelected(tw->load(i).isSelected());
    selectionisUpToDate = false;
}

void treeView::selectedStructChanged()
{
    if(selectionisUpToDate)
        return;
    tw->blockSignals(true);
    for(int i = 0; i < tw->node_n(); i++)
    {
        tw->selectNode(i, nodeParent->child(i)->isSelected());
        if(nodeParent->child(i)->childCount() > 0)
            tw->selectBearing(i, nodeParent->child(i)->child(0)->isSelected());
    }
    for(int i = 0; i < tw->beam_n(); i++)
        tw->selectBeam(i, beamParent->child(i)->isSelected());
    for(int i = 0; i < tw->load_n(); i++)
        tw->selectLoad(i, loadParent->child(i)->isSelected());
    selectionisUpToDate = true;
    tw->blockSignals(false);
    tw->emitSelectionChanged();
    selectionisUpToDate = false;
}

void treeView::keyPressEvent(QKeyEvent *e)
{
    // the keys start at the selected row, it can be selected in the drawing
    if(selectedItems().count() == 1)
        setCurrentItem(selectedItems().at(0), currentColumn(), QItemSelectionModel::NoUpdate);
    QTreeWidget::keyPressEvent(e);
}

// selected rows have the color of the drawing, but pale: their text and icons stay readable
void treeView::drawRow(QPainter *p, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    const QColor base = palette().color(QPalette::Base), c = viewPortSettings::instance().color(Colin::C_Selection);
    const auto mix = [](const int &a, const int &b)
    { return (3 * a + b) / 4; };
    QStyleOptionViewItem pale(option); // without transparency, the parts of a row overlap
    pale.palette.setColor(QPalette::Highlight, QColor(mix(base.red(), c.red()), mix(base.green(), c.green()), mix(base.blue(), c.blue())));
    pale.palette.setColor(QPalette::HighlightedText, palette().color(QPalette::Text));
    QTreeWidget::drawRow(p, pale, index);
}

void treeView::popupMenu(const QPoint &p)
{
    QTreeWidgetItem *item = itemAt(p);
    if(!item)
        return;
    if(item == nodeParent)
        return;
    if(item == beamParent)
        return;
    if(item == loadParent)
        return;
    if(item == blsParent || item->parent() == blsParent)
    {
        const int i = blsParent->indexOfChild(item);
        popupBLSMenu(p, i < tw->bls_n() ? i : -1);
        return;
    }
    if(item == clsParent || item->parent() == clsParent)
    {
        const int i = clsParent->indexOfChild(item);
        popupCLSMenu(p, i < tw->cls_n() ? i : -1);
        return;
    }
    if(item->parent()->parent() == clsParent)
    {
        popupCLSBLSMenu(p, clsParent->indexOfChild(item->parent()), item->parent()->indexOfChild(item));
        return;
    }
    const int kind = item->data(0, 32).toInt();
    const int i = item->parent()->indexOfChild(item);
    const QPoint pos = viewport()->mapToGlobal(p);
    if(kind == wgv_tw::ID_node)
        objectMenu::openNode(tw, i, pos, this);
    else if(kind == wgv_tw::ID_beam)
        objectMenu::openBeam(tw, i, pos, this);
    else if(kind == wgv_tw::ID_load)
        objectMenu::openLoad(tw, i, pos, this);
}

void treeView::popupEditor(const QModelIndex &index)
{
    if(QGuiApplication::keyboardModifiers()) // selects several rows
        return;
    QTreeWidgetItem *item = itemFromIndex(index);
    if(index.column() == 2 && item->parent() == blsParent && index.row() < tw->bls_n())
    {
        closeOpenEditor();
        chooseColor(index.row());
    }
    else
        openEditor(item, index.column());
}

bool treeView::isEditable(const QTreeWidgetItem *item, const int &column)
{
    const int kind = item->data(column, 32).toInt();
    if(column == 0) // the numbers, but the loads also have their type there
        return kind == wgv_tw::ID_load || kind == wgv_tw::newLoadTyp;
    return kind != wgv_tw::uneditable && kind != wgv_tw::CLSactive;
}

void treeView::openEditor(QTreeWidgetItem *item, const int &column)
{
    if(!isEditable(item, column))
        return;
    closeOpenEditor();
    // Tab goes on from the current cell, and the tree only gets the focus back from its editor
    setCurrentItem(item, column, QItemSelectionModel::NoUpdate);
    openPersistentEditor(item, column);
    opencolumn = column;
    openitem = item;
}

// the next (1) or previous (-1) cell of the row that can be edited, the last one is followed by the first
void treeView::openNextEditor(const int &step)
{
    int column = opencolumn;
    do
        column = (column + step + columnCount()) % columnCount();
    while(column != opencolumn && !isEditable(currentItem(), column));
    openEditor(currentItem(), column);
}

void treeView::editSelection()
{
    if(selectedItems().isEmpty())
        return;
    setFocus(); // an open editor writes its value
    closeOpenEditor();
    setCurrentItem(selectedItems().at(0), 0, QItemSelectionModel::NoUpdate);
    scrollToItem(currentItem()); // also opens its list
    opencolumn = 0;
    openNextEditor(1);
}

// the selection of the drawing, and the load sets and combinations that are only selected here
void treeView::deleteSelection()
{
    const QList<QTreeWidgetItem *> rows = selectedItems(); // every step can change the selection
    const bool hasSets = std::any_of(rows.begin(), rows.end(), [](const QTreeWidgetItem *row)
                                     { return row->data(0, 32) == wgv_tw::ID_bls || row->data(0, 32) == wgv_tw::ID_cls ||
                                              row->data(1, 32) == wgv_tw::CLSBLS; });
    if(!hasSets || !isVisible()) // nobody sees that they are selected
    {
        tw->deleteSelection();
        return;
    }

    closeOpenEditor();
    tw->beginScript(tr("delete"));
    tw->deleteSelection();
    for(int i = tw->cls_n() - 1; i >= 0; i--)
    {
        QTreeWidgetItem *set = clsParent->child(i);
        for(int j = tw->cls(i).count() - 1; j >= 0; j--)
            if(rows.contains(set->child(j)))
                tw->removeBLSfromCLS(i, j);
        if(rows.contains(set))
            tw->removeCLS(i);
    }
    for(int i = tw->bls_n() - 1; i >= 0; i--)
        if(rows.contains(blsParent->child(i)))
            tw->removeBLS(i);
    tw->endScript();
    clearSelection(); // the rows of a combination are reused, the next one would be selected
}

void treeView::nextItem()
{
    closeOpenEditor();
    if(indexBelow(currentIndex()).isValid())
    {
        setCurrentIndex(indexBelow(indexFromItem(currentItem(), currentIndex().column())));
        openEditor(currentItem(), opencolumn);
    }
}

void treeView::previousItem()
{
    closeOpenEditor();
    if(indexAbove(currentIndex()).isValid())
    {
        setCurrentIndex(indexAbove(indexFromItem(currentItem(), currentIndex().column())));
        openEditor(currentItem(), opencolumn);
    }
}

// the number of a node or a beam, -1 if there is none with this number
static int toIndex(const QString &text, const int &count)
{
    bool isNumber;
    const int index = text.toInt(&isNumber);
    return isNumber && index >= 0 && index < count ? index : -1;
}

void treeView::writeData(QTreeWidgetItem *item, int column)
{
    closePersistentEditor(item, column);

    const int row = indexFromItem(item).row();
    const int parentRow = indexFromItem(item->parent()).row();
    const QString text = item->text(column);
    bool isNumber;
    const double number = unitSettings::toNumber(QString(text).remove("c = "), &isNumber); // springs are shown as c = 5
    const int node = toIndex(text, tw->node_n());

    // a wrong input is replaced by the old value
    switch(item->data(column, 32).toInt())
    {
        /****************
         *     NODES    *
         ****************/
    case wgv_tw::x:
        if(isNumber)
            tw->setX(row, number);
        else
            setNode(row);
        break;
    case wgv_tw::z:
        if(isNumber)
            tw->setZ(row, number);
        else
            setNode(row);
        break;
    case wgv_tw::alpha_k:
        if(isNumber)
            tw->setAngle(row, -number / ANGLEPREFIX);
        else
            setNode(row);
        break;
    case wgv_tw::Bearing_h:
    case wgv_tw::Bearing_v:
    case wgv_tw::Bearing_m:
    {
        const int direction = column - 1;
        wgv_bearing b = tw->node(parentRow).bearing();
        if(text == tr("free") || text == tr("locked"))
            b.setFixed(direction, text == tr("locked"));
        else if(isNumber)
            b.setC(direction, number / unitSettings::instance().springFactor(direction));
        else
        {
            setNode(parentRow);
            break;
        }
        tw->setBearing(parentRow, b);
        break;
    }
    case wgv_tw::newNode:
    {
        bool hasX, hasZ;
        const wgv_node n(unitSettings::toNumber(item->text(1), &hasX), unitSettings::toNumber(item->text(2), &hasZ));
        if(!isNumber)
            showHint(item, column);
        else if(hasX && hasZ)
        {
            showHint(item, 1);
            showHint(item, 2);
            tw->addNode(n);
        }
        break;
    }
        /****************
         *     BEAMS    *
         ****************/
    case wgv_tw::leftNode:
        if(node >= 0 && node != tw->beam(row).rightNodeI())
            tw->setLeft(row, node);
        else
            setBeam(row);
        break;
    case wgv_tw::rightNode:
        if(node >= 0 && node != tw->beam(row).leftNodeI())
            tw->setRight(row, node);
        else
            setBeam(row);
        break;
    case wgv_tw::Mat:
        if(!text.isEmpty())
            tw->setMat(row, text);
        break;
    case wgv_tw::Profile:
        if(!text.isEmpty())
            tw->setProfile(row, text);
        break;
    case wgv_tw::Spring:
        if(text == tr("free") || text == tr("locked"))
            tw->setJoint(parentRow, row, text == tr("free"));
        else if(isNumber)
            tw->setSpring(parentRow, row, number / unitSettings::instance().springFactor(row));
        else
            setBeam(parentRow);
        break;
    case wgv_tw::newBeam:
    {
        const int left = toIndex(item->text(1), tw->node_n());
        const int right = toIndex(item->text(2), tw->node_n());
        if(node < 0 || left == right)
            showHint(item, column);
        else if(left >= 0 && right >= 0)
        {
            showHint(item, 1);
            showHint(item, 2);
            tw->addBeam(wgv_beam(tw, left, right, LIB.currentMaterial(), LIB.currentProfile()));
        }
        break;
    }
        /****************
         *     LOADS    *
         ****************/
    case wgv_tw::ID_load:
        tw->setLoadTyp(row, wgv_load::form(loadNames().indexOf(text)));
        setLoad(row); // the old type if the new one is not possible
        break;
    case wgv_tw::theLoadsBeam:
    {
        const int at = toIndex(text, tw->placeCount(tw->load(row)));
        if(at >= 0)
        {
            tw->beginScript(tr("edit load"));
            tw->setPos(row, at);
            tw->prepareFor(tw->load(row));
            tw->endScript();
        }
        else
            setLoad(row);
        break;
    }
    case wgv_tw::Px:
    case wgv_tw::Pz:
    case wgv_tw::M:
    {
        const wgv_load::component c = wgv_load::component(column - 2);
        if(isNumber)
            tw->setLoadValue(row, c, number / loadValue(tw->load(row), c).factor);
        else
            setLoad(row);
        break;
    }
    case wgv_tw::LoadSet:
    {
        const int set = tw->getBLSIDbyName(text);
        if((set >= 0 || text == treeDelegate::tr("none")) && set != tw->load(row).set())
            tw->setLoadSet(row, set);
        else
            setLoad(row);
        break;
    }
    case wgv_tw::newLoad:
    case wgv_tw::newLoadTyp:
    {
        const int typ = loadNames().indexOf(item->text(0));
        if(typ < 0)
        {
            if(!isNumber)
                showHint(item, column);
            break;
        }
        wgv_load l(wgv_load::form(typ), -1, 0, 0, 0, tw->currentBLS());
        l.setBeam(toIndex(item->text(1), tw->placeCount(l)));
        showHint(item, 1); // also if there is no such node or beam
        if(l.at() >= 0)
        {
            showHint(item, 0);
            tw->addLoad(l);
        }
        else
            showPlace(item, l);
        break;
    }
        /****************
         *  LOAD SETS   *
         ****************/
    case wgv_tw::BLSname:
        tw->setBLSName(row, text.trimmed());
        setBLS(row);
        break;
    case wgv_tw::newBLS:
        showHint(item, column);
        if(!text.trimmed().isEmpty())
            tw->addBLS(wgv_bls(text.trimmed()));
        break;
        /****************
         * COMBINATIONS *
         ****************/
    case wgv_tw::CLSname:
        tw->setCLSName(row, text.trimmed());
        setCLS(row);
        break;
    case wgv_tw::CLSactive:
        tw->setActiveCLS(row, item->checkState(column) == Qt::Checked);
        break;
    case wgv_tw::newCLS:
        showHint(item, column);
        if(!text.trimmed().isEmpty())
            tw->addCLS(wgv_cls(text.trimmed()));
        break;
    case wgv_tw::CLSBLS:
    {
        const int set = tw->getCLSBLSbyName(text);
        if(set != -1 && set != tw->cls(parentRow).bls(row))
            tw->setCLSBLS(parentRow, row, set);
        setCLS(parentRow);
        break;
    }
    case wgv_tw::CLSBLSfac:
        if(isNumber)
            tw->setCLSFactor(parentRow, row, number);
        setCLS(parentRow);
        break;
    case wgv_tw::newCLSBLS:
    {
        const int set = tw->getCLSBLSbyName(text);
        showHint(item, column);
        if(set != -1)
            tw->addBLStoCLS(parentRow, set, 1);
        break;
    }
    }
}

// the row to add something shows its hint again
void treeView::showHint(QTreeWidgetItem *item, const int &column)
{
    const QSignalBlocker blocker(this);
    item->setText(column, item->data(column, treeDelegate::hintRole).toString());
    if(column != 0) // that is the icon of the row
        item->setIcon(column, QIcon());
}
