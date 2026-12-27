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
#include "unitsettings.h"

#include <algorithm>

#include <QContextMenuEvent>
#include <QGridLayout>
#include <QMenu>

libTable::libTable(const Colin::otherAction &icon, QWidget *parent) :
    pageList(parent),
    icon(icon)
{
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

    QStringList titles;
    for(const number &n : all)
        titles.append(n.name + " [" + n.unit + "]");
    setValues(titles);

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
        n[column - firstValue] = unitSettings::toNumber(text, &ok) / kinds().at(column - firstValue).factor;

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
    a->setEnabled(filelist::instance().onlyNewFiles());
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

class crossSectionTable : public libTable
{
public:
    explicit crossSectionTable(QWidget *parent) :
        libTable(Colin::CrossSection, parent)
    {
        connect(&LIB, &Library::crossSectionAdded, this, &libTable::refresh);
        connect(&LIB, &Library::crossSectionEdited, this, &libTable::refresh);
        connect(&LIB, &Library::crossSectionRemoved, this, &libTable::refresh);
        refresh();
    }

protected:
    QList<number> kinds() const override
    {
        const unitSettings &units = unitSettings::instance();
        return {{"A", units.unitA(), units.Aprefix()},
                {"I", units.unitI(), units.Iprefix()},
                {"h", units.unitH(), units.hprefix()}};
    }
    QStringList names() const override { return LIB.crossSectionNames(); }
    QList<double> numbers(const int &i) const override
    {
        const CrossSection &p = LIB.crossSection(i);
        return {p.A(), p.I(), p.h()};
    }
    void write(const int &i, const QString &name, const QList<double> &n) override
    {
        const CrossSection p(n.at(0), n.at(1), n.at(2), name);
        if(i < LIB.crossSection_n())
            LIB.editCrossSection(i, p);
        else
            LIB.addCrossSection(p);
    }
    void remove(const int &i) override { LIB.removeCrossSection(i); }
    int current() const override { return LIB.currentCrossSection(); }
    void setCurrent(const int &i) override { LIB.setCurrentCrossSection(i); }
};

class materialTable : public libTable
{
public:
    explicit materialTable(QWidget *parent) :
        libTable(Colin::Material, parent)
    {
        connect(&LIB, &Library::materialAdded, this, &libTable::refresh);
        connect(&LIB, &Library::materialEdited, this, &libTable::refresh);
        connect(&LIB, &Library::materialRemoved, this, &libTable::refresh);
        refresh();
    }

protected:
    QList<number> kinds() const override
    {
        const unitSettings &units = unitSettings::instance();
        return {{"E", units.unitE(), units.Eprefix()},
                {QChar(0x03B1), "1/K", 1},
                {QChar(0x03C1), "kg/m\u00b3", 1}};
    }
    QStringList names() const override { return LIB.materialNames(); }
    QList<double> numbers(const int &i) const override
    {
        const Material &m = LIB.material(i);
        return {m.E(), m.alphaT(), m.rho()};
    }
    void write(const int &i, const QString &name, const QList<double> &n) override
    {
        const Material m(n.at(0), n.at(1), n.at(2), name);
        if(i < LIB.material_n())
            LIB.editMaterial(i, m);
        else
            LIB.addMaterial(m);
    }
    void remove(const int &i) override { LIB.removeMaterial(i); }
    int current() const override { return LIB.currentMaterial(); }
    void setCurrent(const int &i) override { LIB.setCurrentMaterial(i); }
};

libWidget::libWidget(QWidget *parent) :
    page(parent)
{
    QGridLayout *layout = new QGridLayout(widget());
    layout->setHorizontalSpacing(50);

    const auto addList = [=, this](const int &column, const QString &title, libTable *table)
    {
        layout->addWidget(new pageTitle(title, this), 0, column);
        layout->addWidget(table, 1, column);
        layout->setColumnStretch(column, table->columnCount());
    };
    addList(0, tr("Cross sections"), new crossSectionTable(this));
    addList(1, tr("Materials"), new materialTable(this));

    QLabel *hint = new QLabel(tr("New beams get the bold ones. Deleting is only possible while all open files are new and empty."), this);
    hint->setWordWrap(true);
    layout->addWidget(hint, 2, 0, 1, -1);
}
