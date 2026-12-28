// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef LIBWIDGET_H
#define LIBWIDGET_H

#include "colin_namespace.h"
#include "page.h"
#include "unitsettings.h"

class QMenu;

/* The materials or the cross sections of the library. It works like the lists of the
 * tree: a click edits a cell, and the last row adds a new one */
class libTable : public pageList
{
    Q_OBJECT
public:
    libTable(const QString &icon, QWidget *parent);
    void setRemovable(bool on);

public slots:
    void refresh(); // shows what is in the library

protected:
    struct number
    {
        QString name;
        Unit unit;
    };

    virtual QList<number> kinds() const = 0; // of the numbers
    virtual QStringList names() const = 0;
    virtual QList<double> numbers(const int &i) const = 0;
    // adds a new one if i is the count
    virtual void write(const int &i, const QString &name, const QList<double> &numbers) = 0;
    virtual void remove(const int &i) = 0;
    // the one of new beams
    virtual int current() const = 0;
    virtual void setCurrent(const int &i) = 0;

    void contextMenuEvent(QContextMenuEvent *e) override;

    void choose(const int &row); // for new beams
    QMenu *standard;             // what can be added with the plus

private slots:
    void change(const int &row, const int &column); // after the user has edited a cell
    void removeSelected();

private:
    int deleteColumn() const { return columnCount() - 1; }

    QString icon; // its name
    bool removable = false;
};

class QPushButton;

/* The page with the library */
class libWidget : public page
{
    Q_OBJECT
public:
    explicit libWidget(QWidget *parent = 0);
    void setRemovable(bool on); // the materials and cross sections

signals:
    void deleteUnused();

private:
    QPushButton *unused;
};

#endif // LIBWIDGET_H
