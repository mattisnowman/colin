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

#include "libsidebar.h"
#include "colinicons.h"
#include "libdialog.h"
#include "unitsettings.h"

libSidebar::libSidebar(QWidget *parent) :
    QSplitter(parent)
{
    Q_ASSERT(LIB.mats_n() > -1);
    Q_ASSERT(LIB.profiles_n() > -1);

    oldCurrentM = 0;
    oldCurrentP = 0;

    this->setOrientation(Qt::Vertical);

    QWidget *layoutHolder = new QWidget(this);
    layoutHolder->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Maximum);
    layout = new QGridLayout(layoutHolder);

#ifdef LIB_ICON
    proficon = new QLabel(this);
    colinIcons::showPixmap(proficon, []()
                           { return colinIcons::instance().icon(Colin::Profile).pixmap(QSize(64, 64)); });
    proficon->setFixedSize(64, 64);
#endif
    // the texts are set by actualUnits()
    profname = new QLabel();
    QFont f = profname->font();
    f.setPixelSize(18);
    profname->setFont(f);
    profvals = new QLabel();

    QVBoxLayout *profButtonBox = new QVBoxLayout();

    newP = new QPushButton(colinIcons::instance().icon(Colin::New), "", this);
    editP = new QPushButton(colinIcons::instance().icon(Colin::Settings), "", this);

    profButtonBox->addWidget(newP);
    profButtonBox->addWidget(editP);

#ifdef LIB_ICON
    maticon = new QLabel(this);
    colinIcons::showPixmap(maticon, []()
                           { return colinIcons::instance().icon(Colin::Material).pixmap(QSize(64, 64)); });
    maticon->setFixedSize(64, 64);
#endif
    matname = new QLabel();
    matname->setFont(f);
    matvals = new QLabel();

    QVBoxLayout *matButtonBox = new QVBoxLayout();

    newM = new QPushButton(colinIcons::instance().icon(Colin::New), "", this);
    editM = new QPushButton(colinIcons::instance().icon(Colin::Settings), "", this);

    matButtonBox->addWidget(newM);
    matButtonBox->addWidget(editM);

#ifdef LIB_ICON
    layout->addWidget(proficon, 0, 0, 2, 1);
#endif
    layout->addWidget(profname, 0, 1, 1, 1);
    layout->addWidget(profvals, 1, 1, 1, 1);
    layout->addLayout(profButtonBox, 0, 2, 2, 1);

#ifdef LIB_ICON
    layout->addWidget(maticon, 0, 3, 2, 1);
#endif
    layout->addWidget(matname, 0, 4, 1, 1);
    layout->addWidget(matvals, 1, 4, 1, 1);
    layout->addLayout(matButtonBox, 0, 5, 2, 1);

#ifdef LIB_ICON
    layout->setColumnMinimumWidth(0, 64);
    layout->setColumnMinimumWidth(3, 64);
#endif

    profiles = new QTreeWidget(this);
    mats = new QTreeWidget(this);

    mats->setIconSize(QSize(16, 16));
    profiles->setIconSize(QSize(16, 16));
    for(int i = 0; i < LIB.mats_n(); i++)
    {
        appendMat();
    }

    for(int i = 0; i < LIB.profiles_n(); i++)
    {
        appendProfile();
    }

    mats->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
    profiles->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
    layout->setSpacing(2);
    layout->setContentsMargins(QMargins(2, 0, 0, 2));

    actualUnits();

    connect(&LIB, SIGNAL(matAdded()),
                         this, SLOT(appendMat()));

    connect(&LIB, SIGNAL(profileAdded()),
                         this, SLOT(appendProfile()));

    connect(&LIB, SIGNAL(matRemoved(int)),
                         this, SLOT(removeMat(int)));

    connect(&LIB, SIGNAL(profileRemoved(int)),
                         this, SLOT(removeProfile(int)));

    connect(&LIB, SIGNAL(matEdited(int)),
                         this, SLOT(setMat(int)));

    connect(&LIB, SIGNAL(profileEdited(int)),
                         this, SLOT(setProfile(int)));

    connect(&LIB, SIGNAL(currentPChanged(int)),
                         this, SLOT(setActiveP(int)));

    connect(&LIB, SIGNAL(currentMChanged(int)),
                         this, SLOT(setActiveM(int)));

    connect(newP, &QPushButton::clicked, this, [this]()
            { editProfile(-1); });
    connect(newM, &QPushButton::clicked, this, [this]()
            { editMaterial(-1); });
    connect(editP, &QPushButton::clicked, this, [this]()
            {
                if(!profiles->selectedItems().isEmpty())
                    editProfile(profiles->indexOfTopLevelItem(profiles->selectedItems().first())); });
    connect(editM, &QPushButton::clicked, this, [this]()
            {
                if(!mats->selectedItems().isEmpty())
                    editMaterial(mats->indexOfTopLevelItem(mats->selectedItems().first())); });

    connect(mats, SIGNAL(clicked(QModelIndex)),
                         this, SLOT(activatedM(QModelIndex)));

    connect(profiles, SIGNAL(clicked(QModelIndex)),
                             this, SLOT(activatedP(QModelIndex)));

    connect(mats, &QTreeWidget::doubleClicked, this, [this](const QModelIndex &index)
            { editMaterial(index.row()); });
    connect(profiles, &QTreeWidget::doubleClicked, this, [this](const QModelIndex &index)
            { editProfile(index.row()); });

    connect(&unitSettings::instance(), SIGNAL(settingschanged()),
                                              this, SLOT(actualUnits()));
}

void libSidebar::appendMat()
{
    int i = mats->topLevelItemCount();
    QTreeWidgetItem *item = new QTreeWidgetItem(mats);
    item->setIcon(0, colinIcons::instance().icon(Colin::Material));
    setMat(i);
}

void libSidebar::appendProfile()
{
    int i = profiles->topLevelItemCount();
    QTreeWidgetItem *item = new QTreeWidgetItem(profiles);
    item->setIcon(0, colinIcons::instance().icon(Colin::Profile));
    setProfile(i);
}

void libSidebar::setActiveP(const int &i)
{
    const unitSettings &units = unitSettings::instance();
    profiles->topLevelItem(oldCurrentP)->setIcon(0, colinIcons::instance().icon(Colin::Profile));
    profiles->topLevelItem(i)->setIcon(0, colinIcons::instance().icon(Colin::Ok));
    profname->setText(LIB.Profile(i).name());
    profvals->setText("A = " + units.shortText(LIB.Profile(i).A() * APREFIX) + " " + units.Aeh() +
                      "\nI = " + units.shortText(LIB.Profile(i).I() * IPREFIX) + " " + units.Ieh() +
                      "\nh = " + units.shortText(LIB.Profile(i).h() * HPREFIX) + " " + units.heh());
    oldCurrentP = i;
}

void libSidebar::setActiveM(const int &i)
{
    const unitSettings &units = unitSettings::instance();
    mats->topLevelItem(oldCurrentM)->setIcon(0, colinIcons::instance().icon(Colin::Material));
    mats->topLevelItem(i)->setIcon(0, colinIcons::instance().icon(Colin::Ok));
    matname->setText(LIB.mat(i).name());
    matvals->setText("E = " + units.shortText(LIB.mat(i).E() * EPREFIX) + " " + units.Eeh() +
                     "\n" + QChar(0x03B1) + " = " + units.shortText(LIB.mat(i).alphaT()) + " 1/K");
    oldCurrentM = i;
}

void libSidebar::removeMat(const int &o)
{
    delete mats->topLevelItem(o);
}

void libSidebar::removeProfile(const int &o)
{
    delete profiles->topLevelItem(o);
}

void libSidebar::editProfile(const int &i)
{
    const unitSettings &units = unitSettings::instance();
    const bool isNew = i < 0;
    const wgv_profile old = isNew ? wgv_profile(0.01, 0.001, 0.1, tr("name")) : LIB.Profile(i);
    libDialog dialog(colinIcons::instance().icon(Colin::Profile), old.name(), isNew, LIB.profileNames(), this);
    dialog.addNumber("A", old.A(), APREFIX, units.Aeh());
    dialog.addNumber("I", old.I(), IPREFIX, units.Ieh());
    dialog.addNumber("h", old.h(), HPREFIX, units.heh());
    if(dialog.exec() != QDialog::Accepted)
        return;

    const wgv_profile p(dialog.number(0), dialog.number(1), dialog.number(2), dialog.name());
    if(isNew)
        LIB.addProfile(p);
    else
        LIB.editProfile(i, p);
}

void libSidebar::editMaterial(const int &i)
{
    const bool isNew = i < 0;
    const wgv_mat old = isNew ? wgv_mat(2e11, 1e-5, tr("name")) : LIB.mat(i);
    libDialog dialog(colinIcons::instance().icon(Colin::Material), old.name(), isNew, LIB.matNames(), this);
    dialog.addNumber("E", old.E(), EPREFIX, unitSettings::instance().Eeh());
    dialog.addNumber(QChar(0x03B1), old.alphaT(), 1, "1/K");
    if(dialog.exec() != QDialog::Accepted)
        return;

    const wgv_mat m(dialog.number(0), dialog.number(1), dialog.name());
    if(isNew)
        LIB.addMat(m);
    else
        LIB.editMat(i, m);
}

void libSidebar::activatedP(const QModelIndex &mI)
{
    LIB.setCurrentProfile(mI.row());
}

void libSidebar::activatedM(const QModelIndex &mI)
{
    LIB.setCurrentMaterial(mI.row());
}

void libSidebar::setProfile(const int &o)
{
    const unitSettings &units = unitSettings::instance();
    QTreeWidgetItem *item = profiles->topLevelItem(o);
    item->setText(0, LIB.Profile(o).name());
    item->setText(1, units.shortText(LIB.Profile(o).A() * APREFIX));
    item->setText(2, units.shortText(LIB.Profile(o).I() * IPREFIX));
    item->setText(3, units.shortText(LIB.Profile(o).h() * HPREFIX));
}

void libSidebar::setMat(const int &o)
{
    const unitSettings &units = unitSettings::instance();
    QTreeWidgetItem *item = mats->topLevelItem(o);
    item->setText(0, LIB.mat(o).name());
    item->setText(1, units.shortText(LIB.mat(o).E() * EPREFIX));
    item->setText(2, units.shortText(LIB.mat(o).alphaT()));
}

void libSidebar::actualUnits()
{
    for(int i = 0; i < profiles->topLevelItemCount(); i++)
    {
        setProfile(i);
    }
    for(int i = 0; i < mats->topLevelItemCount(); i++)
    {
        setMat(i);
    }
    setActiveP(LIB.currentProfile());
    setActiveM(LIB.currentMaterial());
    QStringList header;
    header.append(tr("material"));
    header.append(QString("E[") + unitSettings::instance().Eeh() + "]");
    header.append(QString("%1%2").arg(QChar(0x03B1)).arg("[1/K]"));
    mats->setColumnCount(3);
    mats->setHeaderLabels(header);

    header.clear();

    header.append(tr("cross section"));
    header.append(QString("A[") + unitSettings::instance().Aeh() + "]");
    header.append(QString("I[") + unitSettings::instance().Ieh() + "]");
    header.append(QString("h[") + unitSettings::instance().heh() + "]");
    profiles->setColumnCount(4);
    profiles->setHeaderLabels(header);
}
