// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef LIBRARYLIST_H
#define LIBRARYLIST_H

#include <QObject>
#include <QVariantList>
#include <QtQmlIntegration/qqmlintegration.h>

#include "library.h"
#include "unitsettings.h"

/* The materials or the cross sections of the library, for its page. The last row adds a new one */
class libraryList : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(LibraryPart)
    QML_UNCREATABLE("")
    Q_PROPERTY(QString title MEMBER title CONSTANT)
    Q_PROPERTY(QStringList columns READ columns NOTIFY changed) // of the numbers behind the name
    Q_PROPERTY(QVariantList rows READ rows NOTIFY changed)      // maps with icon, name, values, isBold and isHint
    Q_PROPERTY(QVariantList standard READ standard CONSTANT)    // maps with name and sizes, what can be added with the plus
public:
    QStringList columns() const;
    QVariantList rows() const;
    virtual QVariantList standard() const = 0;

    Q_INVOKABLE void write(int row, int column, const QString &input); // column 0 is the name. A wrong input changes nothing
    Q_INVOKABLE void use(int row);                                     // for new beams
    Q_INVOKABLE virtual void remove(int row) = 0;
    Q_INVOKABLE virtual void addStandard(int i, int size) = 0;

signals:
    void changed();

protected:
    struct number
    {
        QString name;
        Unit unit;
    };

    libraryList(const QString &title, const QString &icon);
    virtual QList<number> kinds() const = 0; // of the numbers
    virtual QStringList names() const = 0;
    virtual QList<double> numbers(int i) const = 0;
    // adds a new one if i is the count
    virtual void set(int i, const QString &name, const QList<double> &numbers) = 0;
    // the one of new beams
    virtual int current() const = 0;
    virtual void setCurrent(int i) = 0;

private:
    const QString title, icon;
};

class crossSectionList : public libraryList
{
public:
    crossSectionList() :
        libraryList(tr("Cross sections"), "prof") {}
    QVariantList standard() const override;
    void remove(int i) override { LIB.removeCrossSection(i); }
    void addStandard(int i, int size) override;

private:
    QList<number> kinds() const override;
    QStringList names() const override { return LIB.crossSectionNames(); }
    QList<double> numbers(int i) const override;
    void set(int i, const QString &name, const QList<double> &n) override;
    int current() const override { return LIB.currentCrossSection(); }
    void setCurrent(int i) override { LIB.setCurrentCrossSection(i); }
};

class materialList : public libraryList
{
public:
    materialList() :
        libraryList(tr("Materials"), "mat") {}
    QVariantList standard() const override;
    void remove(int i) override { LIB.removeMaterial(i); }
    void addStandard(int i, int size) override;

private:
    QList<number> kinds() const override;
    QStringList names() const override { return LIB.materialNames(); }
    QList<double> numbers(int i) const override;
    void set(int i, const QString &name, const QList<double> &n) override;
    int current() const override { return LIB.currentMaterial(); }
    void setCurrent(int i) override { LIB.setCurrentMaterial(i); }
};

#endif // LIBRARYLIST_H
