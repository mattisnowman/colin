// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef TREEROW_H
#define TREEROW_H

#include <QCoreApplication>
#include <QTreeWidget>
#include <optional>

struct treeCell
{
    QString text = {};
    QIcon icon = {};
    QString hint = {}; // what to enter if there is no text
    bool editable = false;
    QStringList choices = {}; // for a combo box
    bool otherText = false;   // than the choices
    QIcon (*choiceIcon)(const QString &) = nullptr;
    bool bold = false;
    std::optional<bool> checked = {};
};

/* A row has no copy of the data. The rows of the objects read and write the document,
 * a row below them (support, point, ...) asks its parent. */
class treeRow : public QTreeWidgetItem
{
    Q_DECLARE_TR_FUNCTIONS(treeRow)
public:
    treeRow() { setFlags(flags() | Qt::ItemIsEditable); }

    treeCell cell(int column) const { return isPart() ? row()->cell(number(), column) : cell(-1, column); }
    // the last row of a list adds a new object
    bool isNew() const { return !isPart() && number() == parent()->childCount() - 1; }
    virtual int partCount() const { return 0; }
    virtual bool isShown() const { return true; }
    virtual int mainColumn() const { return 1; } // the most interesting value

    QVariant data(int column, int role) const override
    {
        switch(role)
        {
        case Qt::DisplayRole:
        {
            const treeCell c = cell(column);
            if(column == 0 && !isPart() && !isNew())
                return QString("#%1 %2").arg(shownNumber()).arg(c.text).trimmed();
            return c.text.isEmpty() ? c.hint : c.text;
        }
        case Qt::EditRole:
            return cell(column).text;
        case Qt::DecorationRole:
        {
            const QIcon icon = cell(column).icon;
            return icon.isNull() ? QVariant() : icon;
        }
        case Qt::ForegroundRole:
        {
            const treeCell c = cell(column);
            const bool isHint = c.text.isEmpty() && !c.hint.isEmpty();
            return isHint ? treeWidget()->palette().brush(QPalette::Disabled, QPalette::Text) : QVariant();
        }
        case Qt::FontRole:
        {
            QFont f(treeWidget()->font());
            f.setBold(cell(column).bold);
            return f;
        }
        case Qt::CheckStateRole:
        {
            const std::optional<bool> checked = cell(column).checked;
            return checked ? QVariant(*checked ? Qt::Checked : Qt::Unchecked) : QVariant();
        }
        default:
            return QTreeWidgetItem::data(column, role);
        }
    }

    void setData(int column, int role, const QVariant &value) override
    {
        QWidget *view = treeWidget()->viewport();
        if(role == Qt::CheckStateRole)
            check(value == Qt::Checked);
        else if(value != cell(column).text)
            row()->enter(isPart() ? number() : -1, column, value.toString()); // can delete this row
        view->update();                                                       // the old value after a wrong input
    }

protected:
    int number() const { return parent()->indexOfChild(const_cast<treeRow *>(this)); }
    virtual int shownNumber() const { return number(); }

    // part is the number of the row below the object, -1 for the object itself
    virtual treeCell cell(int, int) const { return {}; }
    virtual void enter(int, int, const QString &) {}
    virtual void check(bool) {}

private:
    bool isPart() const { return parent()->parent(); }
    treeRow *row() const { return static_cast<treeRow *>(isPart() ? parent() : const_cast<treeRow *>(this)); }
};

#endif // TREEROW_H
