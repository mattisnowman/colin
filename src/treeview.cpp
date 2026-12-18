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
#include "unitsettings.h"

#include "beammenu.h"
#include "loadmenu.h"
#include "nodemenu.h"
#include "tempmenu.h"
#include "momentmenu.h"
#include "dloadmenu.h"
#include "nloadmenu.h"
#include "loadsetmenu.h"

#include <QColorDialog>
#include <QSignalBlocker>

treeView::treeView(QWidget *parent) :
    QTreeWidget(parent)
{
    this->setColumnCount(6);
    this->setRootIsDecorated(true);
    this->setRootIndex(QModelIndex());

    isChanging = false;

    nodeParent = new QTreeWidgetItem(this);
    nodeParent->setIcon(0, colinIcons::instance().icon(Colin::drawNode));

    beamParent = new QTreeWidgetItem(this);
    beamParent->setIcon(0, colinIcons::instance().icon(Colin::drawBeam));

    loadParent = new QTreeWidgetItem(this);
    loadParent->setIcon(0, colinIcons::instance().icon(Colin::drawNLoad));

    blsParent = new QTreeWidgetItem(this);
    blsParent->setExpanded(true); // the long lists start closed, so these two are visible
    blsParent->setIcon(0, loadSetMenu::setsIcon(false));

    clsParent = new QTreeWidgetItem(this);
    clsParent->setExpanded(true);
    clsParent->setIcon(0, loadSetMenu::setsIcon(true));

    setHeader();

    this->addTopLevelItem(nodeParent);
    this->addTopLevelItem(beamParent);
    this->addTopLevelItem(loadParent);
    this->addTopLevelItem(blsParent);
    this->addTopLevelItem(clsParent);

    this->setSelectionBehavior(QAbstractItemView::SelectRows);
    this->setSelectionMode(QAbstractItemView::ExtendedSelection);
    delegate = new treeDelegate(this);
    this->setItemDelegate(delegate);
    this->setIconSize(QSize(24, 24));
    this->setAllColumnsShowFocus(true);
    this->setAlternatingRowColors(true);
    this->setUniformRowHeights(true);

    QStringList hlab;
    for(int i = 0; i < columnCount(); i++)
        hlab.append("");
    this->setHeaderLabels(hlab);

    for(int i = 0; i < columnCount(); i++)
    {
        nodeParent->setData(i, 32, wgv_tw::uneditable);
        beamParent->setData(i, 32, wgv_tw::uneditable);
        loadParent->setData(i, 32, wgv_tw::uneditable);
        blsParent->setData(i, 32, wgv_tw::uneditable);
        clsParent->setData(i, 32, wgv_tw::uneditable);
    }

    tw = 0;
    selectionisUpToDate = false;
    openitem = 0;

    setContextMenuPolicy(Qt::CustomContextMenu);

    connect(&unitSettings::instance(), SIGNAL(settingschanged()),
                                              this, SLOT(actualEH()));

    connect(&filelist::instance(), SIGNAL(currentChanged(wgv_tw*)),
                                          this, SLOT(setTw(wgv_tw*)));

    connect(this, SIGNAL(itemSelectionChanged()),
                         this, SLOT(selectionChanged()));

    connect(this, SIGNAL(clicked(QModelIndex)),
                         this, SLOT(popupEditor(QModelIndex)));

    connect(this, SIGNAL(itemChanged(QTreeWidgetItem*,int)),
                         this, SLOT(writeData(QTreeWidgetItem*,int)));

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

void treeView::addNode(const wgv_node &n, int i)
{
    if(i == -1)
        i = nodeParent->childCount();
    QTreeWidgetItem *node = new QTreeWidgetItem();
    node->setIcon(0, colinIcons::instance().icon(Colin::drawNode));

    node->setData(0, 32, wgv_tw::ID_node);
    node->setData(1, 32, wgv_tw::x);
    node->setData(2, 32, wgv_tw::z);
    node->setData(3, 32, wgv_tw::uneditable);
    node->setData(4, 32, wgv_tw::uneditable);
    node->setData(5, 32, wgv_tw::uneditable);

    nodeParent->insertChild(i, node);
    setNode(i, n);
    recount(nodeParent, i);
}

void treeView::addBeam(const wgv_beam &b, int i)
{
    if(i == -1)
        i = beamParent->childCount();
    QTreeWidgetItem *beam = new QTreeWidgetItem();
    beam->setIcon(0, colinIcons::instance().icon(Colin::drawBeam));
    beam->setData(0, 32, wgv_tw::ID_beam);
    beam->setData(1, 32, wgv_tw::leftNode);
    beam->setData(2, 32, wgv_tw::rightNode);
    beam->setData(3, 32, wgv_tw::Mat);
    beam->setData(4, 32, wgv_tw::Profile);
    beam->setData(5, 32, wgv_tw::uneditable);

    beamParent->insertChild(i, beam);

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

    setBeam(i, b);

    recount(beamParent, i);
}

void treeView::addLoad(const wgv_load &l, int i)
{
    if(i == -1)
        i = loadParent->childCount();
    QTreeWidgetItem *load = new QTreeWidgetItem();
    load->setIcon(0, colinIcons::instance().icon(l.typ()));
    if(l.typ() == wgv_load::nodeLoad ||
       l.typ() == wgv_load::moment)
        load->setIcon(1, colinIcons::instance().icon(Colin::drawNode));
    else
        load->setIcon(1, colinIcons::instance().icon(Colin::drawBeam));

    load->setData(0, 32, wgv_tw::ID_load);
    load->setData(1, 32, wgv_tw::theLoadsBeam);
    load->setData(5, 32, wgv_tw::LoadSet);
    if(l.typ() == wgv_load::nodeLoad ||
       l.typ() == wgv_load::uniformlyDistibutedLoad ||
       l.typ() == wgv_load::increasingLinearLoad ||
       l.typ() == wgv_load::decreasingLinearLoad)
    {
        load->setData(2, 32, wgv_tw::Px);
        load->setData(3, 32, wgv_tw::Pz);
        load->setData(4, 32, wgv_tw::uneditable);
    }
    else if(l.typ() == wgv_load::tempChange)
    {
        load->setData(2, 32, wgv_tw::Px);
        load->setData(3, 32, wgv_tw::uneditable);
        load->setData(4, 32, wgv_tw::uneditable);
    }
    else if(l.typ() == wgv_load::tempDiffrence)
    {
        load->setData(2, 32, wgv_tw::uneditable);
        load->setData(3, 32, wgv_tw::Pz);
        load->setData(4, 32, wgv_tw::uneditable);
    }
    else if(l.typ() == wgv_load::moment)
    {
        load->setData(2, 32, wgv_tw::uneditable);
        load->setData(3, 32, wgv_tw::uneditable);
        load->setData(4, 32, wgv_tw::M);
    }
    else if(l.typ() == wgv_load::doubleLoadLeft ||
            l.typ() == wgv_load::doubleLoadRight)
    {
        load->setData(2, 32, wgv_tw::Px);
        load->setData(3, 32, wgv_tw::Pz);
        load->setData(4, 32, wgv_tw::M);
    }

    loadParent->insertChild(i, load);
    setLoad(i, l);
    recount(loadParent, i);
}

void treeView::removeNode(const int &i)
{
    if(openitem)
    {
        closePersistentEditor(openitem, opencolumn);
        openitem = 0;
    }
    delete nodeParent->child(i);
    recount(nodeParent, i);
}

void treeView::removeBeam(const int &i)
{
    if(openitem)
    {
        closePersistentEditor(openitem, opencolumn);
        openitem = 0;
    }
    delete beamParent->child(i);
    recount(beamParent, i);
}

void treeView::removeLoad(const int &i)
{
    if(openitem)
    {
        closePersistentEditor(openitem, opencolumn);
        openitem = 0;
    }
    delete loadParent->child(i);
    recount(loadParent, i);
}

void treeView::setNode(const int &i, const wgv_node &n)
{
    blockSignals(true);
    QTreeWidgetItem *node = nodeParent->child(i);
    QTreeWidgetItem *bear;
    node->setText(1, QString("%1").arg(n.x()));
    node->setText(2, QString("%1").arg(n.z()));
    // the angle belongs to the support, without one there is nothing to rotate
    node->setData(3, 32, n.hasbearing() ? wgv_tw::alpha_k : wgv_tw::uneditable);
    node->setText(3, n.hasbearing() ? QString("%1").arg(-n.angle() * ANGLEPREFIX) : QString());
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
            bear->setIcon(0, colinIcons::instance().icon(n.bearing().simpleform()));
        }
        else
            bear = node->child(0);

        if(n.bearing().x())
        {
            bear->setText(1, tr("locked"));
        }
        else if(n.bearing().xf())
        {
            bear->setText(1, QString("c = %1").arg(n.bearing().c_x() * FPREFIX));
        }
        else
        {
            bear->setText(1, tr("free"));
        }

        if(n.bearing().z())
        {
            bear->setText(2, tr("locked"));
        }
        else if(n.bearing().zf())
        {
            bear->setText(2, QString("c = %1").arg(n.bearing().c_z() * FPREFIX));
        }
        else
        {
            bear->setText(2, tr("free"));
        }

        if(n.bearing().phi())
        {
            bear->setText(3, tr("locked"));
        }
        else if(n.bearing().phif())
        {
            bear->setText(3, QString("c = %1").arg(n.bearing().c_phi() * FMPREFIX));
        }
        else
        {
            bear->setText(3, tr("free"));
        }
    }
    else
    {
        if(node->childCount() != 0)
            if(node->child(0) == openitem)
                openitem = 0;
        delete node->child(0);
    }
    blockSignals(false);
}

void treeView::setBeam(const int &i, const wgv_beam &b)
{
    blockSignals(true);
    QTreeWidgetItem *beam = beamParent->child(i);
    beam->setText(1, QString("%1").arg(b.leftNodeI()));
    beam->setText(2, QString("%1").arg(b.rightNodeI()));
    beam->setText(3, QString("%1").arg(b.Mat().name()));
    beam->setText(4, QString("%1").arg(b.Profile().name()));

    for(int j = 0; j < 6; j++)
    {
        beam->child(j)->setText(0, QString(tr("hinch") + " %1").arg(j));
        if(b.joint(j))
        {
            if(b.spring(j) == 0)
            {
                beam->child(j)->setText(1, tr("free"));
                beam->child(j)->setIcon(0, colinIcons::instance().icon(Colin::drawJoint));
            }
            else
            {
                if(j == 2 || j == 5) // moment
                    beam->child(j)->setText(1, QString("c = %1").arg(b.spring(j) * FMPREFIX));
                else
                    beam->child(j)->setText(1, QString("c = %1").arg(b.spring(j) * FPREFIX));
                beam->child(j)->setIcon(0, colinIcons::instance().icon(Colin::Spring));
            }
        }
        else
        {
            beam->child(j)->setText(1, QString(tr("locked")));
            beam->child(j)->setIcon(0, QIcon());
        }
    }
    blockSignals(false);
}

void treeView::setLoad(const int &i, const wgv_load &l)
{
    blockSignals(true);
    loadParent->child(i)->setText(1, QString("%1").arg(l.at()));
    if(l.typ() == wgv_load::nodeLoad ||
       l.typ() == wgv_load::uniformlyDistibutedLoad ||
       l.typ() == wgv_load::increasingLinearLoad ||
       l.typ() == wgv_load::decreasingLinearLoad)
    {
        loadParent->child(i)->setText(2, QString("%1").arg(l.Px() * PPREFIX));
        loadParent->child(i)->setText(3, QString("%1").arg(l.Pz() * PPREFIX));
        loadParent->child(i)->setText(4, "-");
    }
    else if(l.typ() == wgv_load::tempChange)
    {
        loadParent->child(i)->setText(2, QString("%1").arg(l.Px()));
        loadParent->child(i)->setData(2, 32, wgv_tw::Px);
        loadParent->child(i)->setText(3, "-");
        loadParent->child(i)->setData(3, 32, wgv_tw::uneditable);
        loadParent->child(i)->setText(4, "-");
    }
    else if(l.typ() == wgv_load::tempDiffrence)
    {
        loadParent->child(i)->setText(2, "-");
        loadParent->child(i)->setData(2, 32, wgv_tw::uneditable);
        loadParent->child(i)->setText(3, QString("%1").arg(l.Pz()));
        loadParent->child(i)->setData(3, 32, wgv_tw::Pz);
        loadParent->child(i)->setText(4, "-");
    }
    else if(l.typ() == wgv_load::moment)
    {
        loadParent->child(i)->setText(2, "-");
        loadParent->child(i)->setText(3, "-");
        loadParent->child(i)->setText(4, QString("%1").arg(l.M() * MPREFIX));
    }
    else if(l.typ() == wgv_load::doubleLoadLeft ||
            l.typ() == wgv_load::doubleLoadRight)
    {
        loadParent->child(i)->setText(2, QString("%1").arg(l.Px() * PPREFIX));
        loadParent->child(i)->setText(3, QString("%1").arg(l.Pz() * PPREFIX));
        loadParent->child(i)->setText(4, QString("%1").arg(l.M() * MPREFIX));
    }
    loadParent->child(i)->setIcon(0, colinIcons::instance().icon(l.typ()));
    showSet(loadParent->child(i), l);
    blockSignals(false);
}

/**************************************
 *  LOAD SETS AND LOAD COMBINATIONS   *
 **************************************/

void treeView::showSet(QTreeWidgetItem *item, const wgv_load &l)
{
    item->setText(5, l.set() < 0 ? treeDelegate::tr("none") : tw->bls(l.set()).name());
    item->setIcon(5, l.set() < 0 ? QIcon() : loadSetMenu::icon(tw->bls(l.set()).color()));
}

QTreeWidgetItem *treeView::newRow(const int &kind, const QString &text, const QIcon &icon)
{
    QTreeWidgetItem *row = new QTreeWidgetItem();
    for(int j = 0; j < columnCount(); j++)
        row->setData(j, 32, wgv_tw::uneditable);
    row->setData(1, 32, kind);
    row->setIcon(0, icon);
    row->setText(1, text);
    if(kind == wgv_tw::newCLSBLS)
        row->setText(2, tr("factor"));
    for(int j = 0; j < columnCount(); j++)
        row->setForeground(j, palette().brush(QPalette::Disabled, QPalette::Text));
    return row;
}

void treeView::closeOpenEditor()
{
    if(openitem)
        closePersistentEditor(openitem, opencolumn);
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
    delete blsParent->child(i);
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
    for(int i = 0; i < loadParent->childCount(); i++)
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
    set->addChild(newRow(wgv_tw::newCLSBLS, tr("add bls"), loadSetMenu::setsIcon(false, true)));

    clsParent->insertChild(i, set);
    set->setExpanded(true);
    actualizeCLS();
}

void treeView::removeCLS(const int &i)
{
    closeOpenEditor();
    delete clsParent->child(i);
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
        delete set->child(rowCount(set) - 1);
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
        set->child(j)->setText(2, QString::number(c.fac(j)));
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

void treeView::popupCLSMenu(const QPoint &p, const int &cls, const int &part)
{
    QMenu menu(this);
    QAction *newA = menu.addAction(tr("new combination"));
    newA->setEnabled(tw->bls_n() > 0);
    QMenu *addM = 0;
    QAction *showA = 0, *removeA = 0, *deleteA = 0;
    if(cls >= 0)
    {
        menu.addSeparator();
        showA = menu.addAction(tr("show results"));
        showA->setCheckable(true);
        showA->setChecked(tw->isActiveCLS(cls));
        addM = menu.addMenu(tr("add load set"));
        for(int i = 0; i < tw->bls_n(); i++)
            if(!tw->cls(cls).contains(i))
                addM->addAction(loadSetMenu::icon(tw->bls(i).color()), tw->bls(i).name())->setData(i);
        addM->setEnabled(!addM->isEmpty());
        if(part >= 0)
            removeA = menu.addAction(tr("remove %1").arg(tw->bls(tw->cls(cls).bls(part)).name()));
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
    else if(a == removeA)
        tw->removeBLSfromCLS(cls, part);
    else if(a == deleteA)
        tw->removeCLS(cls);
    else if(addM && addM->actions().contains(a))
        tw->addBLStoCLS(cls, a->data().toInt(), 1);
}

void treeView::recount(QTreeWidgetItem *parent, const int &i)
{
    for(int j = i; j < parent->childCount(); j++)
    {
        parent->child(j)->setText(0, QString("#%1").arg(j));
    }
}

void treeView::actualEH()
{
    setHeader();
    setTw(tw);
}

void treeView::setHeader()
{
    nodeParent->setText(1, "X[m]");
    nodeParent->setText(2, "Z[m]");
    nodeParent->setText(3, QString(QChar(0x03B1)) + "[grad]");
    beamParent->setText(1, tr("left node"));
    beamParent->setText(2, tr("right node"));
    beamParent->setText(3, tr("material"));
    beamParent->setText(4, tr("cross section"));
    loadParent->setText(1, tr("position"));
    loadParent->setText(2, QString("Px[%1]/[%1/m]").arg(unitSettings::instance().Peh()));
    loadParent->setText(3, QString("Pz[%1]/[%1/m]").arg(unitSettings::instance().Peh()));
    loadParent->setText(4, QString("M[%1]").arg(unitSettings::instance().Meh()));
    loadParent->setText(5, tr("load set"));
    blsParent->setText(1, tr("load sets"));
    blsParent->setText(2, tr("color"));
    clsParent->setText(1, tr("combined load sets"));
    clsParent->setText(2, tr("active"));
}

void treeView::dumpTw(QObject *o)
{
    if(o == tw)
        tw = 0;
}

void treeView::setTw(wgv_tw *t)
{
    selectionisUpToDate = true;
    openitem = 0;

    if(tw)
    {
        tw->disconnect(this, SLOT(actualSelection()));
        tw->disconnect(this, SLOT(addBeam(int)));
        tw->disconnect(this, SLOT(addLoad(int)));
        tw->disconnect(this, SLOT(addNode(int)));
        tw->disconnect(this, SLOT(removeBeam(int)));
        tw->disconnect(this, SLOT(removeLoad(int)));
        tw->disconnect(this, SLOT(removeNode(int)));
        tw->disconnect(this, SLOT(setBeam(int)));
        tw->disconnect(this, SLOT(setLoad(int)));
        tw->disconnect(this, SLOT(setNode(int)));
        tw->disconnect(this, SLOT(disableSelection()));
        tw->disconnect(this, SLOT(enableSelection()));
        tw->disconnect(this, SLOT(addBLS(int)));
        tw->disconnect(this, SLOT(addCLS(int)));
        tw->disconnect(this, SLOT(removeBLS(int)));
        tw->disconnect(this, SLOT(removeCLS(int)));
        tw->disconnect(this, SLOT(setBLS(int)));
        tw->disconnect(this, SLOT(setCLS(int)));
        tw->disconnect(this, SLOT(actualizeBLS()));
        tw->disconnect(this, SLOT(actualizeCLS()));
    }
    tw = t;
    QTreeWidgetItem *par = 0;
    for(int j = 0; j < topLevelItemCount(); j++)
    {
        par = this->topLevelItem(j);
        while(0 < par->childCount())
        {
            delete par->child(0);
        }
    }

    if(t != 0)
    {
        fill();

        selectionisUpToDate = false;
        actualSelection();

        connect(tw, SIGNAL(destroyed(QObject*)),
                           this, SLOT(dumpTw(QObject*)));

        connect(tw, SIGNAL(selectionChanged()),
                           this, SLOT(actualSelection()));

        connect(tw, SIGNAL(beginS(QString)),
                           this, SLOT(disableSelection()));

        connect(tw, SIGNAL(endS()),
                           this, SLOT(enableSelection()));

        /**************
         *  COMMANDS  *
         **************/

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
    }
    else
        selectionisUpToDate = false;
}

void treeView::fill()
{
    for(int i = 0; i < tw->node_n(); i++)
        addNode(tw->node(i), i);
    for(int i = 0; i < tw->beam_n(); i++)
        addBeam(tw->beam(i), i);
    for(int i = 0; i < tw->load_n(); i++)
        addLoad(tw->load(i), i);
    blsParent->addChild(newRow(wgv_tw::newBLS, tr("add BLS"), loadSetMenu::setsIcon(false, true)));
    clsParent->addChild(newRow(wgv_tw::newCLS, tr("add CLS"), loadSetMenu::setsIcon(true, true)));
    for(int i = 0; i < tw->bls_n(); i++)
        addBLS(i);
    for(int i = 0; i < tw->cls_n(); i++)
        addCLS(i);
}

void treeView::actualSelection()
{
    if(selectionisUpToDate)
        return;
    selectionisUpToDate = true;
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

void treeView::selectionChanged()
{
    if(tw == 0)
        return;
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
    if(e->key() == Qt::Key_F2)
    {
        if(!selectedItems().isEmpty())
        {
            for(int i = 1; i < columnCount(); i++)
            {
                if(selectedItems().at(0)->data(i, 32).toInt() != wgv_tw::uneditable)
                {
                    popupEditor(indexFromItem(selectedItems().at(0), i));
                    e->setAccepted(true);
                    break;
                }
            }
        }
        return;
    }
    else if(e->key() == Qt::Key_Down)
    {
        if(selectedItems().count() == 1)
        {
            if(indexBelow(indexFromItem(selectedItems().at(0), 0)).isValid())
            {
                QTreeWidgetItem *sel = selectedItems().at(0);
                sel->setSelected(false);
                itemBelow(sel)->setSelected(true);
            }
        }
        e->accept();
        return;
    }
    else if(e->key() == Qt::Key_Up)
    {
        if(selectedItems().count() == 1)
        {
            if(indexAbove(indexFromItem(selectedItems().at(0), 0)).isValid())
            {
                QTreeWidgetItem *sel = selectedItems().at(0);
                sel->setSelected(false);
                itemAbove(sel)->setSelected(true);
            }
        }
        e->accept();
        return;
    }
    QTreeWidget::keyPressEvent(e);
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
    if(!tw)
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
        popupCLSMenu(p, i < tw->cls_n() ? i : -1, -1);
        return;
    }
    if(item->parent()->parent() == clsParent)
    {
        const int i = clsParent->indexOfChild(item->parent());
        const int j = item->parent()->indexOfChild(item);
        popupCLSMenu(p, i, j < tw->cls(i).count() ? j : -1);
        return;
    }
    if(item->parent() == nodeParent)
    {
        nodeMenu::instance().set(item->parent()->indexOfChild(item));
        nodeMenu::instance().popup(p);
    }
    else if(item->parent() == beamParent)
    {
        beamMenu::instance().set(item->parent()->indexOfChild(item));
        beamMenu::instance().popup(p);
    }
    else if(item->parent() == loadParent)
    {
        int i = item->parent()->indexOfChild(item);
        if(tw->load(i).typ() == wgv_load::tempChange ||
           tw->load(i).typ() == wgv_load::tempDiffrence)
        {
            tempMenu::instance().set(item->parent()->indexOfChild(item));
            tempMenu::instance().popup(p);
        }
        else if(tw->load(i).typ() == wgv_load::moment)
        {
            momentMenu::instance().set(item->parent()->indexOfChild(item));
            momentMenu::instance().popup(p);
        }
        else if(tw->load(i).typ() == wgv_load::doubleLoadLeft ||
                tw->load(i).typ() == wgv_load::doubleLoadRight)
        {
            dloadMenu::instance().set(item->parent()->indexOfChild(item));
            dloadMenu::instance().popup(p);
        }
        else if(tw->load(i).typ() == wgv_load::nodeLoad)
        {
            nloadMenu::instance().set(item->parent()->indexOfChild(item));
            nloadMenu::instance().popup(p);
        }
        else
        {
            loadMenu::instance().set(item->parent()->indexOfChild(item));
            loadMenu::instance().popup(p);
        }
    }
}

void treeView::popupEditor(const QModelIndex &index)
{
    if(index.data(32).toInt() == wgv_tw::CLSactive)
        return; // the check box is handled in writeData()
    if(index.column() == 2 && itemFromIndex(index)->parent() == blsParent && index.row() < tw->bls_n())
    {
        closeOpenEditor();
        chooseColor(index.row());
        return;
    }
    if(index.data(32).toInt() == wgv_tw::uneditable)
        return;
    if(index.column() == 0)
        return;
    if(openitem)
    {
        closePersistentEditor(openitem, opencolumn);
        openitem = 0;
    }
    openPersistentEditor(itemFromIndex(index), index.column());
    opencolumn = index.column();
    openitem = itemFromIndex(index);
}

void treeView::nextColumn()
{
    if(opencolumn == columnCount() - 1)
        return;
    if(currentItem()->data(opencolumn + 1, 32) == wgv_tw::uneditable ||
       currentItem()->data(opencolumn + 1, 32) == wgv_tw::CLSactive)
        return;

    if(openitem)
        closePersistentEditor(openitem, opencolumn);
    opencolumn++;
    openPersistentEditor(currentItem(), opencolumn);
    openitem = currentItem();
}

void treeView::previousColumn()
{
    if(opencolumn < 2)
        return;
    if(openitem)
        closePersistentEditor(openitem, opencolumn);
    opencolumn--;
    openPersistentEditor(currentItem(), opencolumn);
    openitem = currentItem();
}

void treeView::nextItem()
{
    if(openitem)
    {
        closePersistentEditor(openitem, opencolumn);
        openitem = 0;
    }
    if(indexBelow(currentIndex()).isValid())
    {
        setCurrentIndex(indexBelow(indexFromItem(currentItem(), currentIndex().column())));
        if(currentItem()->data(opencolumn, 32) == wgv_tw::uneditable)
            return;
        openPersistentEditor(currentItem(), opencolumn);
        openitem = currentItem();
    }
}

void treeView::previousItem()
{
    if(openitem)
    {
        closePersistentEditor(openitem, opencolumn);
        openitem = 0;
    }
    if(indexAbove(currentIndex()).isValid())
    {
        setCurrentIndex(indexAbove(indexFromItem(currentItem(), currentIndex().column())));
        if(currentItem()->data(opencolumn, 32) == wgv_tw::uneditable)
            return;
        openPersistentEditor(currentItem(), opencolumn);
        openitem = currentItem();
    }
}

void treeView::writeData(QTreeWidgetItem *item, int column)
{
#ifndef QT_NO_DEBUG
    QTextStream debugS(stdout);
#endif

    this->closePersistentEditor(item, column);

    bool ok;
    switch(item->data(column, 32).toInt())
    {
        /****************
         * X COORDINATE *
         ****************/
    case wgv_tw::x:
        item->text(column).toDouble(&ok);
        if(ok)
            tw->setX(item->parent()->indexOfChild(item), item->text(column).toDouble());
        else
            item->setText(column, QString("%1").arg(tw->node(item->parent()->indexOfChild(item)).x()));
#ifndef QT_NO_DEBUG
        debugS << "treeView: handled: " << item->data(column, 32).toInt()
               << (ok ? " value accepted" : " value not accepted") << Qt::endl;
#endif
        break;
        /****************
         * Z COORDINATE *
         ****************/
    case wgv_tw::z:
        item->text(column).toDouble(&ok);
        if(ok)
            tw->setZ(item->parent()->indexOfChild(item), item->data(column, 0).toDouble());
        else
            item->setText(column, QString("%1").arg(tw->node(item->parent()->indexOfChild(item)).z()));
#ifndef QT_NO_DEBUG
        debugS << "treeView: handled: " << item->data(column, 32).toInt()
               << (ok ? " value accepted" : " value not accepted") << Qt::endl;
#endif
        break;
        /****************
         *  NODE ANGLE  *
         ****************/
    case wgv_tw::alpha_k:
    {
        const int i = nodeParent->indexOfChild(item);
        const double angle = item->text(column).toDouble(&ok);
        if(ok)
            tw->setAngle(i, -angle / ANGLEPREFIX);
        else
            setNode(i, tw->node(i));
    }
#ifndef QT_NO_DEBUG
        debugS << "treeView: handled: " << item->data(column, 32).toInt()
               << (ok ? " value accepted" : " value not accepted") << Qt::endl;
#endif
        break;
        /****************
         *  LEFT NODE   *
         ****************/
    case wgv_tw::leftNode:
        if(item->text(column).toInt(&ok) < 0 || item->text(column).toInt(&ok) >= tw->node_n())
            ok = false;
        if(ok)
            tw->setLeft(item->parent()->indexOfChild(item), item->data(column, 0).toInt());
        else
            item->setText(column, QString("%1").arg(tw->beam(item->parent()->indexOfChild(item)).leftNodeI()));
#ifndef QT_NO_DEBUG
        debugS << "treeView: handled: " << item->data(column, 32).toInt()
               << (ok ? " value accepted" : " value not accepted") << Qt::endl;
#endif
        break;
        /****************
         *  RIGHT NODE  *
         ****************/
    case wgv_tw::rightNode:
        if(item->text(column).toInt(&ok) < 0 || item->text(column).toInt(&ok) >= tw->node_n())
            ok = false;
        if(ok)
            tw->setRight(item->parent()->indexOfChild(item), item->data(column, 0).toInt());
        else
            item->setText(column, QString("%1").arg(tw->beam(item->parent()->indexOfChild(item)).leftNodeI()));
#ifndef QT_NO_DEBUG
        debugS << "treeView: handled: " << item->data(column, 32).toInt()
               << (ok ? " value accepted" : " value not accepted") << Qt::endl;
#endif
        break;
        /*******************
         *     MATERIAL    *
         *******************/
    case wgv_tw::Mat:
        if(item->text(column) != "")
            tw->setMat(item->parent()->indexOfChild(item), item->text(column));
#ifndef QT_NO_DEBUG
        debugS << "treeView: handled: " << item->data(column, 32).toInt() << Qt::endl;
#endif
        break;
        /*******************
         *     PROFILE     *
         *******************/
    case wgv_tw::Profile:
        if(item->text(column) != "")
            tw->setProfile(item->parent()->indexOfChild(item), item->text(column));
#ifndef QT_NO_DEBUG
        debugS << "treeView: handled: " << item->data(column, 32).toInt() << Qt::endl;
#endif
        break;
        /*******************
         *  JOINT/SPRING   *
         *******************/
    case wgv_tw::Spring:
        item->text(column).toDouble(&ok);
        if(item->text(column) == tr("free"))
        {
            tw->setJoint(indexFromItem(item->parent()).row(), item->parent()->indexOfChild(item), true);
#ifndef QT_NO_DEBUG
            debugS << "treeView: handled: " << item->data(column, 32).toInt()
                   << " value accepted ( free )" << Qt::endl;
#endif
        }
        else if(item->text(column) == tr("locked"))
        {
            tw->setJoint(indexFromItem(item->parent()).row(), item->parent()->indexOfChild(item), false);
#ifndef QT_NO_DEBUG
            debugS << "treeView: handled: " << item->data(column, 32).toInt()
                   << " value accepted ( locked )" << Qt::endl;
#endif
        }
        else if(ok)
        {
            if(item->parent()->indexOfChild(item) == 2 || item->parent()->indexOfChild(item) == 5) // moment
                tw->setSpring(indexFromItem(item->parent()).row(), item->parent()->indexOfChild(item), item->text(column).toDouble() / FMPREFIX);
            else
                tw->setSpring(indexFromItem(item->parent()).row(), item->parent()->indexOfChild(item), item->text(column).toDouble() / FPREFIX);
#ifndef QT_NO_DEBUG
            debugS << "treeView: handled: " << item->data(column, 32).toInt()
                   << (ok ? " value accepted" : " value not accepted") << Qt::endl;
#endif
        }
        break;
        /****************
         *  BEARING X   *
         ****************/
    case wgv_tw::Bearing_h:
        item->text(column).toDouble(&ok);
        if(item->text(column) == tr("free"))
        {
            tw->setBx(indexFromItem(item->parent()).row(), false);
        }
        else if(item->text(column) == tr("locked"))
        {
            tw->setBx(indexFromItem(item->parent()).row(), true);
#ifndef QT_NO_DEBUG
            debugS << "treeView: handled: " << item->data(column, 32).toInt()
                   << " value accepted ( locked )" << Qt::endl;
#endif
        }
        else if(ok)
        {
            tw->setCx(indexFromItem(item->parent()).row(), item->text(column).toDouble() / FPREFIX);
#ifndef QT_NO_DEBUG
            debugS << "treeView: handled: " << item->data(column, 32).toInt()
                   << (ok ? " value accepted" : " value not accepted") << Qt::endl;
#endif
        }
        break;
        /****************
         *  BEARING Z   *
         ****************/
    case wgv_tw::Bearing_v:
        item->text(column).toDouble(&ok);
        if(item->text(column) == tr("free"))
        {
            tw->setBz(indexFromItem(item->parent()).row(), false);
        }
        else if(item->text(column) == tr("locked"))
        {
            tw->setBz(indexFromItem(item->parent()).row(), true);
#ifndef QT_NO_DEBUG
            debugS << "treeView: handled: " << item->data(column, 32).toInt()
                   << " value accepted ( locked )" << Qt::endl;
#endif
        }
        else if(ok)
        {
            tw->setCz(indexFromItem(item->parent()).row(), item->text(column).toDouble() / FPREFIX);
#ifndef QT_NO_DEBUG
            debugS << "treeView: handled: " << item->data(column, 32).toInt()
                   << (ok ? " value accepted" : " value not accepted") << Qt::endl;
#endif
        }
        break;
        /****************
         *  BEARING M   *
         ****************/
    case wgv_tw::Bearing_m:
        item->text(column).toDouble(&ok);
        if(item->text(column) == tr("free"))
        {
            tw->setBm(indexFromItem(item->parent()).row(), false);
        }
        else if(item->text(column) == tr("locked"))
        {
            tw->setBm(indexFromItem(item->parent()).row(), true);
#ifndef QT_NO_DEBUG
            debugS << "treeView: handled: " << item->data(column, 32).toInt()
                   << " value accepted ( locked )" << Qt::endl;
#endif
        }
        else if(ok)
        {
            tw->setCm(indexFromItem(item->parent()).row(), item->text(column).toDouble() / FMPREFIX);
#ifndef QT_NO_DEBUG
            debugS << "treeView: handled: " << item->data(column, 32).toInt()
                   << (ok ? " value accepted" : " value not accepted") << Qt::endl;
#endif
        }
        break;
        /****************
         *   LOAD POS   *
         ****************/
    case wgv_tw::theLoadsBeam:
        if(item->text(column).toInt(&ok) < 0 ||
           item->text(column).toInt(&ok) >= ((tw->load(item->parent()->indexOfChild(item)).typ() == wgv_load::nodeLoad ||
                                              tw->load(item->parent()->indexOfChild(item)).typ() == wgv_load::moment)
                                                 ? tw->node_n()
                                                 : tw->beam_n()))
            ok = false;
        if(ok)
            tw->setPos(item->parent()->indexOfChild(item), item->text(column).toInt());
        else
            item->setText(column, QString::number(tw->load(item->parent()->indexOfChild(item)).at()));
#ifndef QT_NO_DEBUG
        debugS << "treeView: handled: " << item->data(column, 32).toInt()
               << (ok ? " value accepted" : " value not accepted") << Qt::endl;
#endif
        break;
        /****************
         *    LOAD X    *
         ****************/
    case wgv_tw::Px:
        item->text(column).toDouble(&ok);
        if(ok)
            tw->setPx(item->parent()->indexOfChild(item), item->text(column).toDouble() / PPREFIX);
        else
            item->setText(column, QString::number(tw->load(item->parent()->indexOfChild(item)).Px() * PPREFIX));
#ifndef QT_NO_DEBUG
        debugS << "treeView: handled: " << item->data(column, 32).toInt()
               << (ok ? " value accepted" : " value not accepted") << Qt::endl;
#endif
        break;
        /****************
         *    LOAD Z    *
         ****************/
    case wgv_tw::Pz:
        item->text(column).toDouble(&ok);
        if(ok)
            tw->setPz(item->parent()->indexOfChild(item), item->text(column).toDouble() / PPREFIX);
        else
            item->setText(column, QString::number(tw->load(item->parent()->indexOfChild(item)).Pz() * PPREFIX));
#ifndef QT_NO_DEBUG
        debugS << "treeView: handled: " << item->data(column, 32).toInt()
               << (ok ? " value accepted" : " value not accepted") << Qt::endl;
#endif
        break;
        /****************
         *    LOAD M    *
         ****************/
    case wgv_tw::M:
        item->text(column).toDouble(&ok);
        if(ok)
            tw->setM(item->parent()->indexOfChild(item), item->text(column).toDouble() / MPREFIX);
        else
            item->setText(column, QString::number(tw->load(item->parent()->indexOfChild(item)).M() * MPREFIX));
#ifndef QT_NO_DEBUG
        debugS << "treeView: handled: " << item->data(column, 32).toInt()
               << (ok ? " value accepted" : " value not accepted") << Qt::endl;
#endif
        break;
        /****************
         *  LOAD SETS   *
         ****************/
    case wgv_tw::LoadSet:
    {
        const int i = loadParent->indexOfChild(item);
        const int set = tw->getBLSIDbyName(item->text(column));
        if((set >= 0 || item->text(column) == treeDelegate::tr("none")) && set != tw->load(i).set())
            tw->setLoadSet(i, set);
        else
            setLoad(i);
        break;
    }
    case wgv_tw::BLSname:
    {
        const int i = blsParent->indexOfChild(item);
        tw->setBLSName(i, item->text(column).trimmed());
        setBLS(i);
        break;
    }
        /****************
         * COMBINATIONS *
         ****************/
    case wgv_tw::CLSname:
    {
        const int i = clsParent->indexOfChild(item);
        tw->setCLSName(i, item->text(column).trimmed());
        setCLS(i);
        break;
    }
    case wgv_tw::CLSactive:
    {
        tw->setActiveCLS(clsParent->indexOfChild(item), item->checkState(column) == Qt::Checked);
        break;
    }
    case wgv_tw::newBLS:
    case wgv_tw::newCLS:
    {
        const bool combination = (item->data(column, 32).toInt() == wgv_tw::newCLS);
        const QString name = item->text(column).trimmed();
        {
            const QSignalBlocker blocker(this);
            item->setText(column, combination ? tr("add CLS") : tr("add BLS"));
        }
        if(name.isEmpty())
            break;
        if(combination)
            tw->addCLS(wgv_cls(name));
        else
            tw->addBLS(wgv_bls(name));
        break;
    }
    case wgv_tw::newCLSBLS:
    {
        const int i = clsParent->indexOfChild(item->parent());
        const int set = tw->getBLSIDbyName(item->text(column));
        {
            const QSignalBlocker blocker(this);
            item->setText(column, tr("add bls"));
        }
        if(set >= 0)
            tw->addBLStoCLS(i, set, 1);
        break;
    }
    case wgv_tw::CLSBLS:
    {
        const int i = clsParent->indexOfChild(item->parent());
        const int j = item->parent()->indexOfChild(item);
        const int set = tw->getBLSIDbyName(item->text(column));
        if(set >= 0 && set != tw->cls(i).bls(j))
            tw->setCLSBLS(i, j, set);
        setCLS(i);
        break;
    }
    case wgv_tw::CLSBLSfac:
    {
        const int i = clsParent->indexOfChild(item->parent());
        const int j = item->parent()->indexOfChild(item);
        const double fac = item->text(column).toDouble(&ok);
        // the cell shows a rounded value, don't write that back
        if(ok && item->text(column) != QString::number(tw->cls(i).fac(j)))
            tw->setCLSFactor(i, j, fac);
        setCLS(i);
        break;
    }
    default:
#ifndef QT_NO_DEBUG
        debugS << "treeView: not handled:" << item->data(column, 32).toInt() << Qt::endl;
#endif
        break;
    }
    isChanging = false;
}
