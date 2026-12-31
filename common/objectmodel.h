// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef OBJECTMODEL_H
#define OBJECTMODEL_H

#include <QAbstractListModel>
#include <QColor>
#include <QPoint>
#include <QSet>
#include <QTimer>
#include <QtQmlIntegration/qqmlintegration.h>
#include <memory>

#include "objectlist.h"

struct treeRow
{
    Q_GADGET
    QML_ANONYMOUS
    Q_PROPERTY(int list MEMBER list)
    Q_PROPERTY(int object MEMBER object)
    Q_PROPERTY(int part MEMBER part)
public:
    int list, object, part; // -1 is the title or the object itself
    bool operator==(const treeRow &) const = default;
};

/* The visible rows of the tree with everything that is drawn: titles, objects and their parts.
 * The programs only make the lists. A cell is QPoint(column, row) */
class objectModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ANONYMOUS
    Q_PROPERTY(int firstWidth READ firstWidth NOTIFY widthsChanged) // of the first column with all its texts
    Q_PROPERTY(int titleWidth READ titleWidth NOTIFY widthsChanged) // no other column gets narrower
    Q_PROPERTY(QColor selectedRow READ selectedRow NOTIFY widthsChanged)
public:
    static constexpr int columns = 6;
    static constexpr int indent = 20; // of a part, and the place of the arrow
    enum roles
    {
        Cells = Qt::UserRole, // maps
        Depth,
        HasParts,
        IsOpen,
        IsSelected
    };

    int rowCount(const QModelIndex & = {}) const override { return rows.size(); }
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int firstWidth() const { return firstWidth_; }
    int titleWidth() const { return titleWidth_; }
    QColor selectedRow() const; // the color of the drawing, but pale: text and icons stay readable

    void refresh();
    int rowOf(int list, int object, int part) const { return rows.indexOf({list, object, part}); } // -1 if it is not visible
    Q_INVOKABLE bool isOpen(int row) const;
    Q_INVOKABLE void toggle(int row); // shows or hides what is below it
    Q_INVOKABLE void select(int row, int modifiers);
    Q_INVOKABLE QString text(const QPoint &cell) const;                // to edit it
    Q_INVOKABLE QVariantMap choices(const QPoint &cell) const;         // names, icons and if another text is possible
    Q_INVOKABLE QPoint enter(const QPoint &cell, const QString &text); // returns where the cell is now
    Q_INVOKABLE void check(int row, bool on);
    Q_INVOKABLE bool isEditable(const QPoint &cell) const;
    // The next cell that can be edited, also in another row. The last row of a list is
    // followed by itself, to add one object after the other
    Q_INVOKABLE QPoint next(const QPoint &cell, bool forward) const;
    Q_INVOKABLE QPoint firstOfSelection(); // the first value
    Q_INVOKABLE int firstSelected() const; // -1 without one

signals:
    void widthsChanged();

protected:
    typedef treeRow row;
    objectModel();

    void addList(objectList *l); // takes it
    void insertObject(int list, int i);
    void removeObject(int list, int i);
    void fitCounts();                      // instead of the two above, new objects are at the end
    void refreshLater() { pause.start(); } // after many changes at once

    virtual QColor selectionColor() const = 0;
    virtual bool isSelected(const row &r) const = 0;
    virtual void setSelection(const QList<row> &selected) = 0;

    std::vector<std::unique_ptr<objectList>> lists;
    QList<row> rows;

private:
    static int depth(const row &r) { return (r.object >= 0) + (r.part >= 0); }
    treeCell cell(const QPoint &c) const;
    QString shownText(const row &r, int column) const;
    bool hasParts(const row &r) const;
    void measure();

    QList<bool> openLists;
    QList<QList<bool>> openObjects;
    int anchor = 0; // of a selection with Shift
    int firstWidth_ = 0, titleWidth_ = 0;
    QTimer pause;
};

#endif // OBJECTMODEL_H
