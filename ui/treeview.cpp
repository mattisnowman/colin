// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "treeview.h"
#include "treerows.h"
#include "unitsettings.h"
#include "colinicons.h"

#include "loadsetmenu.h"
#include "objectmenu.h"
#include "viewportsettings.h"

#include <QApplication>
#include <QColorDialog>
#include <QComboBox>
#include <QHeaderView>
#include <QItemDelegate>
#include <QKeyEvent>
#include <QMenu>
#include <QSignalBlocker>

// a combo box for the cells with choices, Up and Down go to the next row
class treeView::cellDelegate : public QItemDelegate
{
public:
    explicit cellDelegate(treeView *tree) :
        QItemDelegate(tree), tree(tree) {}

    QWidget *createEditor(QWidget *parent, const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        const treeCell cell = tree->cell(index);
        if(cell.choices.isEmpty())
            return QItemDelegate::createEditor(parent, option, index);
        QComboBox *combo = new QComboBox(parent);
        for(int i = 0; i < cell.choices.size(); i++)
            combo->addItem(cell.choiceIcon ? cell.choiceIcon(cell.choices.at(i)) : QIcon(), cell.choices.at(i));
        combo->setEditable(cell.otherText);
        cellDelegate *self = const_cast<cellDelegate *>(this);
        connect(combo, &QComboBox::activated, self, [=]
                { self->writeAndClose(combo); });
        return combo;
    }

    void setEditorData(QWidget *editor, const QModelIndex &index) const override
    {
        if(QComboBox *combo = qobject_cast<QComboBox *>(editor))
            combo->setCurrentIndex(combo->findText(index.data(Qt::EditRole).toString()));
        else
            QItemDelegate::setEditorData(editor, index);
    }

    // Qt only asks the visible columns, the icons are in the first one
    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        return QItemDelegate::sizeHint(option, index).expandedTo(QSize(0, tree->iconSize().height()));
    }

protected:
    bool eventFilter(QObject *editor, QEvent *event) override
    {
        const int key = event->type() == QEvent::KeyPress ? static_cast<QKeyEvent *>(event)->key() : 0;
        if(key != Qt::Key_Up && key != Qt::Key_Down)
            return QItemDelegate::eventFilter(editor, event);
        writeAndClose(static_cast<QWidget *>(editor));
        const QModelIndex i = tree->currentIndex(), next = key == Qt::Key_Up ? tree->indexAbove(i) : tree->indexBelow(i);
        if(next.isValid())
            tree->setCurrentIndex(next);
        tree->editCell(next);
        return true;
    }

private:
    void writeAndClose(QWidget *editor)
    {
        emit commitData(editor);
        emit closeEditor(editor);
    }

    treeView *tree;
};

treeView::treeView(Structure *tw, QWidget *parent) :
    QTreeWidget(parent),
    selectionisUpToDate(true),
    openScripts(1), // the lists are filled in the constructor
    tw(tw)
{
    setColumnCount(6);
    setHeaderHidden(true); // every list has its own titles
    // the first column fits its texts, the others share the rest
    header()->setSectionResizeMode(QHeaderView::Stretch);
    header()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    setSelectionMode(QAbstractItemView::ExtendedSelection);
    setItemDelegate(new cellDelegate(this));
    setEditTriggers(NoEditTriggers); // see popupEditor()
    setTabKeyNavigation(true);
    setIconSize(QSize(24, 24));
    setAllColumnsShowFocus(true);
    setAlternatingRowColors(true);
    setUniformRowHeights(true);
    setContextMenuPolicy(Qt::CustomContextMenu);

    const colinIcons &icons = colinIcons::instance();
    nodeParent = addList<nodeRow>(icons.icon(Colin::drawNode), tw->node_n(), &Structure::addedNode, &Structure::changedNode, &Structure::erasedNode);
    beamParent = addList<beamRow>(icons.icon(Colin::drawBeam), tw->beam_n(), &Structure::addedBeam, &Structure::changedBeam, &Structure::erasedBeam);
    forceParent = addList<forceRow>(icons.icon(Load::nodeLoad), tw->load_n(), &Structure::addedLoad, &Structure::changedLoad, &Structure::erasedLoad);
    temperatureParent = addList<temperatureRow>(icons.icon(Colin::drawTemp), tw->load_n(), &Structure::addedLoad, &Structure::changedLoad, &Structure::erasedLoad);
    displacementParent = addList<displacementRow>(icons.icon(Load::forcedDisplacement), tw->load_n(), &Structure::addedLoad, &Structure::changedLoad, &Structure::erasedLoad);
    loadSetParent = addList<loadSetRow>(loadSetMenu::setsIcon(false), tw->loadSet_n(), &Structure::addedLoadSet, &Structure::changedLoadSet, &Structure::erasedLoadSet);
    combinationParent = addList<combinationRow>(loadSetMenu::setsIcon(true), tw->combination_n(), &Structure::addedCombination, &Structure::changedCombination, &Structure::erasedCombination);
    setHeader();
    enableSelection();

    connect(&unitSettings::instance(), &unitSettings::settingschanged, this, &treeView::setHeader);
    connect(&LIB, &Library::materialEdited, viewport(), qOverload<>(&QWidget::update));
    connect(&LIB, &Library::crossSectionEdited, viewport(), qOverload<>(&QWidget::update));
    connect(tw, &Structure::changedCurrentLoadSet, viewport(), qOverload<>(&QWidget::update));
    connect(tw, &Structure::changedActiveCombination, viewport(), qOverload<>(&QWidget::update));
    connect(tw, &Structure::selectionChanged, this, &treeView::actualSelection);
    connect(tw, &Structure::beginS, this, &treeView::disableSelection);
    connect(tw, &Structure::endS, this, &treeView::enableSelection);
    connect(this, &treeView::itemSelectionChanged, this, &treeView::selectedStructChanged);
    connect(this, &treeView::clicked, this, &treeView::popupEditor);
    connect(this, &treeView::customContextMenuRequested, this, &treeView::popupMenu);
}

/* A list with the rows of all objects of one kind, the last one adds an object.
 * The selection can change while rows are moved, it does not fit to the structure then. */
template <typename Row>
QTreeWidgetItem *treeView::addList(const QIcon &icon, const int &count, numberSignal added, numberSignal changed, numberSignal erased)
{
    QTreeWidgetItem *list = new QTreeWidgetItem(this);
    list->setIcon(0, icon);
    list->addChild(new Row(tw));
    list->setExpanded(true);

    const auto insert = [=, this](const int &i)
    {
        const QSignalBlocker blocker(this);
        Row *row = new Row(tw);
        list->insertChild(i, row);
        updateRow(row);
        row->setExpanded(std::is_same_v<Row, combinationRow>);
    };
    for(int i = 0; i < count; i++)
        insert(i);
    connect(tw, added, this, insert);
    connect(tw, changed, this, [=, this](const int &i)
            { updateRow(static_cast<Row *>(list->child(i))); });
    connect(tw, erased, this, [=, this](const int &i)
            {
                const QSignalBlocker blocker(this);
                deleteRow(list->child(i));
                viewport()->update(); });
    return list;
}

void treeView::updateRow(treeRow *row)
{
    const QSignalBlocker blocker(this);
    while(row->childCount() > row->partCount())
        deleteRow(row->child(row->childCount() - 1));
    while(row->childCount() < row->partCount())
        row->addChild(new treeRow(tw));
    if(row->isHidden() == row->isShown()) // Qt would arrange all rows again
        row->setHidden(!row->isShown());
    storeWidth(row);
    for(int i = 0; i < row->childCount(); i++)
        storeWidth(row->child(i));
    viewport()->update();   // other rows can show the number or the name of this one
}

// Qt measures the whole first column again when this changes, it takes long
void treeView::storeWidth(QTreeWidgetItem *row)
{
    row->QTreeWidgetItem::setData(0, Qt::UserRole, sizeHintForIndex(indexFromItem(row)).width());
}

void treeView::deleteRow(QTreeWidgetItem *row)
{
    QTreeWidgetItem *parent = row->parent(), *next;
    int i = parent->indexOfChild(row);
    do
        next = parent->child(++i);
    while(next && next->isHidden());
    if(QWidget *editor = indexWidget(currentIndex())) // its value could get into another object
        closeEditor(editor, QAbstractItemDelegate::NoHint);
    if(currentItem() == row || (currentItem() && currentItem()->parent() == row)) // Qt would also select the next one
        setCurrentItem(next ? next : parent, currentColumn(), QItemSelectionModel::NoUpdate);
    delete row;
}

void treeView::chooseColor(const int &loadSet)
{
    const QColor color = QColorDialog::getColor(tw->loadSet(loadSet).color(), this, tw->loadSet(loadSet).name());
    if(color.isValid() && color != tw->loadSet(loadSet).color())
        tw->setLoadSetColor(loadSet, color);
}

void treeView::popupLoadSetMenu(const QPoint &p, const int &loadSet)
{
    QMenu menu(this);
    QAction *newA = menu.addAction(tr("new load set"));
    QAction *colorA = 0, *currentA = 0, *deleteA = 0;
    if(loadSet >= 0)
    {
        menu.addSeparator();
        colorA = menu.addAction(tr("color"));
        currentA = menu.addAction(tr("use for new loads"));
        currentA->setCheckable(true);
        currentA->setChecked(loadSet == tw->currentLoadSet());
        menu.addSeparator();
        deleteA = menu.addAction(tr("delete"));
    }

    QAction *a = menu.exec(viewport()->mapToGlobal(p));
    if(!a)
        return;
    if(a == newA)
        tw->addLoadSet(LoadSet(tr("load set %1").arg(tw->loadSet_n() + 1)));
    else if(a == colorA)
        chooseColor(loadSet);
    else if(a == currentA)
        tw->setCurrentLoadSet(loadSet);
    else if(a == deleteA)
        tw->removeLoadSet(loadSet);
}

void treeView::addLoadSetMenu(QMenu *menu, const int &combination)
{
    QMenu *addM = menu->addMenu(tr("add load set"));
    const auto add = [&](int i)
    {
        if(!tw->combination(combination).contains(i))
            addM->addAction(loadSetMenu::icon(tw->loadSet(i).color()), tw->loadSet(i).name(), this, [this, combination, i]
                            { tw->addLoadSetToCombination(combination, i, 1); });
    };
    for(int i = 0; i < tw->loadSet_n(); i++)
        add(i);
    add(LoadSet::gravity);
    addM->setEnabled(!addM->isEmpty());
}

void treeView::popupCombinationMenu(const QPoint &p, const int &combination)
{
    QMenu menu(this);
    QAction *newA = menu.addAction(tr("new combination"));
    QAction *showA = 0, *deleteA = 0;
    if(combination >= 0)
    {
        menu.addSeparator();
        showA = menu.addAction(tr("show results"));
        showA->setCheckable(true);
        showA->setChecked(tw->isActiveCombination(combination));
        addLoadSetMenu(&menu, combination);
        menu.addSeparator();
        deleteA = menu.addAction(tr("delete"));
    }

    QAction *a = menu.exec(viewport()->mapToGlobal(p));
    if(!a)
        return;
    if(a == newA)
    {
        // start with all load sets, the factors are edited afterwards
        Combination c(tr("combination %1").arg(tw->combination_n() + 1));
        for(int i = 0; i < tw->loadSet_n(); i++)
            c.addLoadSet(i, 1);
        tw->addCombination(c);
    }
    else if(a == showA)
        tw->setActiveCombination(combination, showA->isChecked());
    else if(a == deleteA)
        tw->removeCombination(combination);
}

void treeView::popupCombinedSetMenu(const QPoint &p, const int &combination, const int &part)
{
    QMenu menu(this);
    addLoadSetMenu(&menu, combination);
    if(part < tw->combination(combination).count())
    {
        menu.addSeparator();
        menu.addAction(tr("delete"), this, [this, combination, part]
                       { tw->removeLoadSetFromCombination(combination, part); });
    }
    menu.exec(viewport()->mapToGlobal(p));
}

void treeView::setHeader()
{
    nodeParent->setText(0, tr("nodes"));
    nodeParent->setText(1, "X[m]");
    nodeParent->setText(2, "Z[m]");
    nodeParent->setText(3, QString(QChar(0x03B1)) + "[°]");
    beamParent->setText(0, tr("beams"));
    beamParent->setText(1, tr("left node"));
    beamParent->setText(2, tr("right node"));
    beamParent->setText(3, tr("material"));
    beamParent->setText(4, tr("cross section"));
    forceParent->setText(0, tr("loads"));
    forceParent->setText(1, tr("position"));
    forceParent->setText(2, QString("Px[%1]/[%1/m]").arg(unitSettings::instance().unitP()));
    forceParent->setText(3, QString("Pz[%1]/[%1/m]").arg(unitSettings::instance().unitP()));
    forceParent->setText(4, QString("M[%1]").arg(unitSettings::instance().unitM()));
    forceParent->setText(5, tr("load set"));
    temperatureParent->setText(0, tr("temperatures"));
    temperatureParent->setText(1, tr("beam"));
    temperatureParent->setText(2, QString(QChar(0x0394)) + "T[K]");
    temperatureParent->setText(3, "dT/dz[K/m]");
    temperatureParent->setText(4, tr("load set"));
    displacementParent->setText(0, tr("displacements"));
    displacementParent->setText(1, tr("node"));
    displacementParent->setText(2, "ux[mm]");
    displacementParent->setText(3, "uz[mm]");
    displacementParent->setText(4, QString(QChar(0x03C6)) + "[" + QChar(0x00B0) + "]");
    displacementParent->setText(5, tr("load set"));
    loadSetParent->setText(0, tr("load sets"));
    loadSetParent->setText(1, tr("name"));
    loadSetParent->setText(2, tr("color"));
    combinationParent->setText(0, tr("combinations"));
    combinationParent->setText(1, tr("name"));
    combinationParent->setText(2, tr("active"));

    int width = 0; // of the longest title, no column gets narrower
    for(int i = 0; i < topLevelItemCount(); i++)
        for(int j = 1; j < columnCount(); j++)
            width = qMax(width, sizeHintForIndex(indexFromItem(topLevelItem(i), j)).width());
    header()->setMinimumSectionSize(width);
    viewport()->update(); // the numbers have other units
}

void treeView::actualSelection()
{
    if(selectionisUpToDate)
        return;
    selectionisUpToDate = true;
    // few ranges at once, Qt compares each one with all others
    QItemSelection selected, others;
    const auto add = [&](QTreeWidgetItem *row, const bool &isSelected)
    {
        QItemSelection &ranges = isSelected && !row->isHidden() ? selected : others;
        const QModelIndex index = indexFromItem(row);
        const bool isNext = !ranges.isEmpty() && ranges.last().bottomRight() == index.siblingAtRow(index.row() - 1);
        ranges.select(isNext ? QModelIndex(ranges.takeLast().topLeft()) : index, index);
    };
    for(int i = 0; i < tw->node_n(); i++)
    {
        add(nodeParent->child(i), tw->node(i).isSelected());
        if(tw->node(i).hasSupport())
            add(nodeParent->child(i)->child(0), tw->node(i).support().isSelected());
    }
    for(int i = 0; i < tw->beam_n(); i++)
        add(beamParent->child(i), tw->beam(i).isSelected());
    for(const QTreeWidgetItem *list : {forceParent, temperatureParent, displacementParent})
        for(int i = 0; i < tw->load_n(); i++)
            add(list->child(i), tw->load(i).isSelected());
    if(selected.isEmpty()) // the rows that are not in the drawing stay selected, like the load sets
        selectionModel()->select(others, QItemSelectionModel::Deselect | QItemSelectionModel::Rows);
    else
        selectionModel()->select(selected, QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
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
            tw->selectSupport(i, nodeParent->child(i)->child(0)->isSelected());
    }
    for(int i = 0; i < tw->beam_n(); i++)
        tw->selectBeam(i, beamParent->child(i)->isSelected());
    for(int i = 0; i < tw->load_n(); i++)
        tw->selectLoad(i, forceParent->child(i)->isSelected() || temperatureParent->child(i)->isSelected() || displacementParent->child(i)->isSelected());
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
    if(e->key() == Qt::Key_Tab || e->key() == Qt::Key_Backtab)
        editCell(currentIndex());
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
    if(item == loadSetParent || item->parent() == loadSetParent)
    {
        const int i = loadSetParent->indexOfChild(item);
        popupLoadSetMenu(p, i < tw->loadSet_n() ? i : -1);
        return;
    }
    if(item == combinationParent || item->parent() == combinationParent)
    {
        const int i = combinationParent->indexOfChild(item);
        popupCombinationMenu(p, i < tw->combination_n() ? i : -1);
        return;
    }
    if(item->parent() && item->parent()->parent() == combinationParent)
    {
        popupCombinedSetMenu(p, combinationParent->indexOfChild(item->parent()), item->parent()->indexOfChild(item));
        return;
    }
    if(!item->parent() || item->parent()->parent()) // a title, a support or a hinge
        return;
    const int i = item->parent()->indexOfChild(item);
    const QPoint pos = viewport()->mapToGlobal(p);
    if(item->parent() == nodeParent && i < tw->node_n())
        objectMenu::openNode(tw, i, pos, this);
    else if(item->parent() == beamParent && i < tw->beam_n())
        objectMenu::openBeam(tw, i, pos, this);
    else if(item->parent() != nodeParent && item->parent() != beamParent && i < tw->load_n())
        objectMenu::openLoad(tw, i, pos, this);
}

treeCell treeView::cell(const QModelIndex &index) const
{
    const treeRow *row = dynamic_cast<const treeRow *>(itemFromIndex(index)); // not the titles of the lists
    return row ? row->cell(index.column()) : treeCell();
}

void treeView::popupEditor(const QModelIndex &index)
{
    if(QGuiApplication::keyboardModifiers()) // selects several rows
        return;
    if(index.column() == 2 && itemFromIndex(index)->parent() == loadSetParent && index.row() < tw->loadSet_n())
        chooseColor(index.row());
    else
        editCell(index);
}

void treeView::editCell(const QModelIndex &index)
{
    if(!cell(index).editable)
        return;
    selectionModel()->setCurrentIndex(index, QItemSelectionModel::NoUpdate);
    edit(index);
}

// Tab goes to the next cell of the row that can be edited, the last one is followed by the first
QModelIndex treeView::moveCursor(CursorAction action, Qt::KeyboardModifiers modifiers)
{
    if(!currentIndex().isValid() || (action != MoveNext && action != MovePrevious))
        return QTreeWidget::moveCursor(action, modifiers);
    const int step = action == MoveNext ? 1 : columnCount() - 1;
    QModelIndex i = currentIndex();
    do
        i = i.siblingAtColumn((i.column() + step) % columnCount());
    while(i != currentIndex() && !cell(i).editable);
    return i;
}

void treeView::editSelection()
{
    if(selectedItems().isEmpty())
        return;
    setFocus(); // an open editor writes its value
    const bool isSelected = selectedItems().contains(currentItem()) && cell(currentIndex()).editable;
    if(!isSelected)
        setCurrentItem(selectedItems().at(0), 0, QItemSelectionModel::NoUpdate);
    scrollToItem(currentItem()); // also opens its list
    editCell(isSelected ? currentIndex() : moveCursor(MoveNext, Qt::NoModifier));
}

// the selection of the drawing, and the load sets and combinations that are only selected here
void treeView::deleteSelection()
{
    const QList<QTreeWidgetItem *> rows = selectedItems(); // every step can change the selection
    const bool hasSets = std::any_of(rows.begin(), rows.end(), [this](const QTreeWidgetItem *row)
                                     { return row->parent() == loadSetParent || row->parent() == combinationParent ||
                                              (row->parent() && row->parent()->parent() == combinationParent); });
    if(!hasSets || !isVisible()) // nobody sees that they are selected
    {
        tw->deleteSelection();
        return;
    }

    tw->beginScript(tr("delete"));
    tw->deleteSelection();
    for(int i = tw->combination_n() - 1; i >= 0; i--)
    {
        QTreeWidgetItem *set = combinationParent->child(i);
        for(int j = tw->combination(i).count() - 1; j >= 0; j--)
            if(rows.contains(set->child(j)))
                tw->removeLoadSetFromCombination(i, j);
        if(rows.contains(set))
            tw->removeCombination(i);
    }
    for(int i = tw->loadSet_n() - 1; i >= 0; i--)
        if(rows.contains(loadSetParent->child(i)))
            tw->removeLoadSet(i);
    tw->endScript();
    clearSelection(); // the rows of a combination are reused, the next one would be selected
}
