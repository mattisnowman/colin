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

#include "libwidget.h"
#include "colinicons.h"
#include "filelist.h"
#include "pagetitle.h"
#include "unitsettings.h"

#include <algorithm>

#include <QContextMenuEvent>
#include <QGridLayout>
#include <QHeaderView>
#include <QMenu>

enum // the numbers are behind the name
{
    iconColumn,
    nameColumn,
    firstNumber
};

libTable::libTable(const Colin::otherAction &icon, QWidget *parent) :
    QTableWidget(0, firstNumber, parent),
    icon(icon)
{
    // like the tree
    setSelectionBehavior(SelectRows);
    setAlternatingRowColors(true);
    setIconSize(QSize(24, 24));
    setShowGrid(false);
    verticalHeader()->hide();
    horizontalHeader()->setHighlightSections(false);
    horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    horizontalHeader()->setSectionResizeMode(iconColumn, QHeaderView::ResizeToContents);

    connect(this, &libTable::itemClicked, this, [this](QTableWidgetItem *cell)
            {
                if(cell->flags() & Qt::ItemIsEditable)
                    editItem(cell); });
    connect(this, &libTable::cellChanged, this, &libTable::change);
    connect(this, &libTable::currentCellChanged, this, &libTable::choose);
    connect(&unitSettings::instance(), &unitSettings::settingschanged, this, &libTable::refresh);
}

void libTable::refresh()
{
    const QSignalBlocker blocker(this); // nothing of this is a change by the user
    const QList<number> all = kinds();
    const QStringList entries = names();

    QStringList header = {"", tr("name")};
    for(const number &n : all)
        header.append(n.name + " [" + n.unit + "]");
    setColumnCount(header.size());
    setHorizontalHeaderLabels(header);

    QFont bold(font());
    bold.setBold(true);
    setRowCount(entries.size() + 1);
    for(int i = 0; i < rowCount(); i++)
    {
        const bool isNew = i == entries.size();
        QStringList texts = {"", tr("add")};
        if(!isNew)
        {
            texts = {"#" + QString::number(i), entries.at(i)};
            const QList<double> n = numbers(i);
            for(int j = 0; j < n.size(); j++)
                texts.append(unitSettings::instance().shortText(n.at(j) * all.at(j).factor));
        }
        for(int j = 0; j < columnCount(); j++)
        {
            if(!item(i, j))
                setItem(i, j, new QTableWidgetItem());
            QTableWidgetItem *cell = item(i, j);
            cell->setText(texts.value(j));
            cell->setFlags(Qt::ItemIsSelectable | Qt::ItemIsEnabled);
            if(j != iconColumn && j < texts.size())
                cell->setFlags(cell->flags() | Qt::ItemIsEditable);
            cell->setForeground(isNew ? palette().brush(QPalette::Disabled, QPalette::Text) : QBrush());
        }
        item(i, iconColumn)->setIcon(colinIcons::instance().icon(isNew ? Colin::New : icon));
        item(i, nameColumn)->setFont(i == current() ? bold : font());
    }
}

void libTable::change(const int &row, const int &column)
{
    const QString text = item(row, column)->text().trimmed();
    const QStringList all = names();
    const bool isNew = row == all.size();

    // the cells show rounded numbers, so all others are taken from the library.
    // a new one starts with the numbers of the current one
    QString name = all.value(row);
    QList<double> n = numbers(isNew ? current() : row);
    bool ok;
    if(column == nameColumn)
    {
        ok = !text.isEmpty() && !all.contains(text);
        name = text;
    }
    else
        n[column - firstNumber] = text.toDouble(&ok) / kinds().at(column - firstNumber).factor;

    if(ok)
    {
        write(row, name, n);
        setCurrent(row);
    }
    refresh(); // a wrong input is replaced by the old value
}

void libTable::choose(const int &row)
{
    if(row < 0 || row >= names().size())
        return;
    setCurrent(row);
    refresh();
}

void libTable::contextMenuEvent(QContextMenuEvent *e)
{
    QMenu menu(this);
    QAction *a = menu.addAction(tr("delete"), this, &libTable::removeSelected);
    // the beams of the open files know their material and cross section by the index
    a->setEnabled(filelist::instance().filecount() == 0);
    menu.exec(e->globalPos());
}

void libTable::removeSelected()
{
    QList<int> rows;
    for(const QModelIndex &i : selectionModel()->selectedRows())
        if(i.row() < names().size())
            rows.append(i.row());
    std::sort(rows.rbegin(), rows.rend()); // from the end, the other indexes stay valid
    for(const int &i : rows)
        remove(i);
}

class profileTable : public libTable
{
public:
    explicit profileTable(QWidget *parent) :
        libTable(Colin::Profile, parent)
    {
        connect(&LIB, &wgv_lib::profileAdded, this, &libTable::refresh);
        connect(&LIB, &wgv_lib::profileEdited, this, &libTable::refresh);
        connect(&LIB, &wgv_lib::profileRemoved, this, &libTable::refresh);
        refresh();
    }

protected:
    QList<number> kinds() const override
    {
        const unitSettings &units = unitSettings::instance();
        return {{"A", units.Aeh(), units.Aprefix()},
                {"I", units.Ieh(), units.Iprefix()},
                {"h", units.heh(), units.hprefix()}};
    }
    QStringList names() const override { return LIB.profileNames(); }
    QList<double> numbers(const int &i) const override
    {
        const wgv_profile &p = LIB.Profile(i);
        return {p.A(), p.I(), p.h()};
    }
    void write(const int &i, const QString &name, const QList<double> &n) override
    {
        const wgv_profile p(n.at(0), n.at(1), n.at(2), name);
        if(i < LIB.profiles_n())
            LIB.editProfile(i, p);
        else
            LIB.addProfile(p);
    }
    void remove(const int &i) override { LIB.removeProfile(i); }
    int current() const override { return LIB.currentProfile(); }
    void setCurrent(const int &i) override { LIB.setCurrentProfile(i); }
};

class matTable : public libTable
{
public:
    explicit matTable(QWidget *parent) :
        libTable(Colin::Material, parent)
    {
        connect(&LIB, &wgv_lib::matAdded, this, &libTable::refresh);
        connect(&LIB, &wgv_lib::matEdited, this, &libTable::refresh);
        connect(&LIB, &wgv_lib::matRemoved, this, &libTable::refresh);
        refresh();
    }

protected:
    QList<number> kinds() const override
    {
        const unitSettings &units = unitSettings::instance();
        return {{"E", units.Eeh(), units.Eprefix()},
                {QChar(0x03B1), "1/K", 1}};
    }
    QStringList names() const override { return LIB.matNames(); }
    QList<double> numbers(const int &i) const override
    {
        const wgv_mat &m = LIB.mat(i);
        return {m.E(), m.alphaT()};
    }
    void write(const int &i, const QString &name, const QList<double> &n) override
    {
        const wgv_mat m(n.at(0), n.at(1), name);
        if(i < LIB.mats_n())
            LIB.editMat(i, m);
        else
            LIB.addMat(m);
    }
    void remove(const int &i) override { LIB.removeMat(i); }
    int current() const override { return LIB.currentMaterial(); }
    void setCurrent(const int &i) override { LIB.setCurrentMaterial(i); }
};

libWidget::libWidget(QWidget *parent) :
    QWidget(parent)
{
    QGridLayout *layout = new QGridLayout(this);
    layout->setContentsMargins(50, 30, 50, 30);
    layout->setHorizontalSpacing(50);

    const auto addList = [=, this](const int &column, const QString &title, libTable *table)
    {
        QLabel *label = new pageTitle(title, this);
        label->setMinimumWidth(1); // cut off in a small window instead of keeping it big
        layout->addWidget(label, 0, column);
        layout->addWidget(table, 1, column);
        layout->setColumnStretch(column, table->columnCount());
    };
    addList(0, tr("cross sections"), new profileTable(this));
    addList(1, tr("materials"), new matTable(this));

    QLabel *hint = new QLabel(tr("New beams get the bold ones. Deleting is only possible while no file is open."), this);
    hint->setWordWrap(true);
    layout->addWidget(hint, 2, 0, 1, -1);
}
