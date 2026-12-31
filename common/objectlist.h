// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef OBJECTLIST_H
#define OBJECTLIST_H

#include <QCoreApplication>
#include <QString>
#include <QStringList>
#include <optional>

struct treeCell
{
    QString text = {};
    QString icon = {};
    QString hint = {}; // what to enter if there is no text
    bool editable = false;
    QStringList choices = {}; // for a combo box
    bool otherText = false;   // than the choices
    QString (*choiceIcon)(const QString &) = nullptr;
    bool bold = false;
    std::optional<bool> checked = {};
};

/* All objects of one kind in the tree. It has no copy of the data, its cells read and write
 * the file. A part is a row below an object (support, point, ...), -1 is the object itself.
 * The row after the last object adds a new one */
class objectList
{
    Q_DECLARE_TR_FUNCTIONS(objectList)
public:
    virtual ~objectList() {}

    virtual QString icon() const = 0;
    virtual QStringList titles() const = 0; // of the columns
    virtual int count() const = 0;
    virtual int partCount(int) const { return 0; }
    virtual bool isShown(int) const { return true; }
    virtual bool isOpen() const { return false; } // the parts of a new row are visible
    virtual int shownNumber(int i) const { return i; }

    virtual treeCell cell(int i, int part, int column) const = 0;
    virtual void enter(int i, int part, int column, const QString &text) = 0;
    virtual void check(int, bool) {}

    bool isNew(int i) const { return i == count(); }

    // with the number of the object
    QString text(int i, int part, int column) const
    {
        const treeCell c = cell(i, part, column);
        if(column == 0 && part < 0 && i < count())
            return QString("#%1 %2").arg(shownNumber(i)).arg(c.text).trimmed();
        return c.text.isEmpty() ? c.hint : c.text;
    }
};

#endif // OBJECTLIST_H
