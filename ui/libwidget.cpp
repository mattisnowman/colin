// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "libwidget.h"
#include "colinicons.h"
#include "standardcrosssections.h"

#include <algorithm>

#include <QContextMenuEvent>
#include <QGridLayout>
#include <QHeaderView>
#include <QMenu>
#include <QPushButton>

libTable::libTable(const QString &icon, QWidget *parent) :
    pageList(parent),
    standard(new QMenu(this)),
    icon(icon)
{
    connect(this, &libTable::itemClicked, this, [this](QTableWidgetItem *cell)
            {
                if(cell->flags() & Qt::ItemIsEditable)
                    editItem(cell);
                else if(cell->row() == names().size() && cell->column() == iconColumn)
                    standard->popup(viewport()->mapToGlobal(visualItemRect(cell).bottomLeft()));
                else if(cell->column() == deleteColumn() && cell->flags() & Qt::ItemIsEnabled)
                {
                    clearSelection();
                    remove(cell->row());
                } });
    connect(this, &libTable::cellChanged, this, &libTable::change);
    connect(&unitSettings::instance(), &unitSettings::settingschanged, this, &libTable::refresh);
}

void libTable::refresh()
{
    const QSignalBlocker blocker(this); // nothing of this is a change by the user
    const QList<number> all = kinds();
    const QStringList entries = names();

    QStringList titles;
    for(const number &n : all)
        titles.append(n.name + " [" + n.unit.name + "]");
    setValues(titles + QStringList{""});
    horizontalHeader()->setSectionResizeMode(deleteColumn(), QHeaderView::ResizeToContents);

    const QIcon red = svgIcons::onIcon("close");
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
                texts.append(unitSettings::instance().shortText(n.at(j) * all.at(j).unit.factor));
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
        item(i, iconColumn)->setIcon(svgIcons::svgIcon(isNew ? icon + "_plus" : icon));
        item(i, deleteColumn())->setIcon(isNew ? QIcon() : red);
        if(isNew || !removable)
            item(i, deleteColumn())->setFlags(Qt::NoItemFlags);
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
    {
        double &value = n[column - firstValue];
        value = unitSettings::toNumber(text, &ok) / kinds().at(column - firstValue).unit.factor;
        ok = ok && value > 0;
    }

    if(ok)
    {
        write(row, name, n);
        if(isNew)
            setCurrent(row);
    }
    refresh(); // a wrong input is replaced by the old value
}

void libTable::choose(const int &row)
{
    setCurrent(row);
    refresh();
}

void libTable::setRemovable(bool on)
{
    removable = on;
    refresh();
}

void libTable::contextMenuEvent(QContextMenuEvent *e)
{
    QMenu menu(this);
    const int row = rowAt(e->pos().y());
    menu.addAction(tr("use for new beams"), this, [=, this]
                   { choose(row); })
        ->setEnabled(row >= 0 && row < names().size());
    QAction *a = menu.addAction(tr("delete"), this, &libTable::removeSelected);
    // the beams of the open files know their material and cross section by the index
    a->setEnabled(removable);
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
        libTable("prof", parent)
    {
        connect(&LIB, &Library::crossSectionAdded, this, &libTable::refresh);
        connect(&LIB, &Library::crossSectionEdited, this, &libTable::refresh);
        connect(&LIB, &Library::crossSectionRemoved, this, &libTable::refresh);
        for(const auto &[name, series] : standardCrossSections().asKeyValueRange())
        {
            QMenu *sizes = standard->addMenu(name);
            for(const CrossSection &c : series)
                sizes->addAction(c.name(), this, [=, this]
                                 { choose(LIB.addMissing(c)); });
        }
        refresh();
    }

protected:
    QList<number> kinds() const override
    {
        const unitSettings &units = unitSettings::instance();
        return {{"A", units.area()},
                {"I", units.inertia()},
                {"h", units.height()}};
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
        libTable("mat", parent)
    {
        connect(&LIB, &Library::materialAdded, this, &libTable::refresh);
        connect(&LIB, &Library::materialEdited, this, &libTable::refresh);
        connect(&LIB, &Library::materialRemoved, this, &libTable::refresh);
        for(const Material &m : LIB.standardMaterials())
            standard->addAction(m.name(), this, [=, this]
                                { choose(LIB.addMissing(m)); });
        refresh();
    }

protected:
    QList<number> kinds() const override
    {
        return {{"E", unitSettings::instance().stress()},
                {QChar(0x03B1), {"1/K"}},
                {QChar(0x03C1), {"kg/m\u00b3"}}};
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

    QLabel *adding = new QLabel(tr("Press the green plus to add a standard cross section or write in the new row to add a custom one. New beams get the bold ones, right click a row to change that."), this);
    adding->setWordWrap(true);
    layout->addWidget(adding, 2, 0, 1, -1);

    unused = new QPushButton(svgIcons::onIcon("close"), tr("delete unused"), this);
    connect(unused, &QPushButton::clicked, this, &libWidget::deleteUnused);
    QLabel *hint = new QLabel(tr("Keeps what recent files use. Deleting is only possible while all open files are new and empty."), this);
    hint->setWordWrap(true);
    QHBoxLayout *line = new QHBoxLayout();
    line->setSpacing(10);
    line->addWidget(unused);
    line->addWidget(hint, 1);
    layout->addLayout(line, 3, 0, 1, -1);
}

void libWidget::setRemovable(bool on)
{
    for(libTable *table : findChildren<libTable *>())
        table->setRemovable(on);
    unused->setEnabled(on);
}
