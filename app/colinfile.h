// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef COLINFILE_H
#define COLINFILE_H

#include "calculationsteps.h"
#include "calculator.h"
#include "program.h"
#include "startedobject.h"
#include "structuremodel.h"
#include "structureviews.h"
#include "xmlwriter.h"

/* An open file of Colin: the structure with its calculation, its tree and its views */
class colinFile : public programFile
{
    Q_OBJECT
    QML_NAMED_ELEMENT(ColinFile)
    QML_UNCREATABLE("")
    Q_PROPERTY(bool isEmpty READ isEmpty NOTIFY changed)
    Q_PROPERTY(QList<int> visibleViews READ visibleViews WRITE setVisibleViews NOTIFY visibleViewsChanged)
    Q_PROPERTY(QVariantList combinations READ combinations NOTIFY combinationsChanged)       // name and isActive
    Q_PROPERTY(bool isAutomatic READ isAutomatic WRITE setAutomatic NOTIFY automaticChanged) // calculates after every change
    Q_PROPERTY(bool isSecondOrder READ isSecondOrder WRITE setSecondOrder NOTIFY secondOrderChanged)
    Q_PROPERTY(QList<structureView *> viewports READ viewports CONSTANT)
    Q_PROPERTY(structureModel *tree READ tree CONSTANT)
    Q_PROPERTY(calculationSteps *steps READ steps CONSTANT)
public:
    explicit colinFile(const QString &name);

    Structure *structure() { return &structure_; }
    startedObject *started() { return &started_; }
    calculator *calc() { return &calc_; }
    structureViews *views() { return &views_; }
    structureModel *tree() { return &tree_; }
    calculationSteps *steps() { return &steps_; }

    bool isEmpty() { return structure()->node_n() == 0; }
    const QList<structureView *> &viewports() const { return views_.all(); }
    const QList<int> &visibleViews() const { return views_.visible(); }
    void setVisibleViews(const QList<int> &v) { views_.setVisible(v); }
    QVariantList combinations();

    bool isAutomatic() const { return calc_.isAutomatic; }
    void setAutomatic(bool on);
    bool isSecondOrder() { return structure()->isSecondOrder(); }
    void setSecondOrder(bool on) { structure()->setSecondOrder(on); }

    Q_INVOKABLE void copy();
    Q_INVOKABLE void cut();
    Q_INVOKABLE void paste();
    Q_INVOKABLE void copyResults();
    Q_INVOKABLE void selectAll() { structure()->selectAll(); }
    Q_INVOKABLE void invertSelection() { structure()->invertSelection(); }
    Q_INVOKABLE void deleteSelection() { tree_.deleteSelection(); }
    Q_INVOKABLE void calculate() { calc_.calculate(); }
    Q_INVOKABLE void fitScales();
    Q_INVOKABLE void zoomAll() { views_.zoomAll(); }
    Q_INVOKABLE void zoom(double factor) { views_.zoom(factor); }
    Q_INVOKABLE void showAllViews() { views_.showAll(); }
    Q_INVOKABLE int addLoadSet();      // returns its number
    Q_INVOKABLE void addCombination(); // with all load sets, the factors are edited afterwards
    Q_INVOKABLE void toggleCombination(int i) { structure()->setActiveCombination(i, !structure()->isActiveCombination(i)); }

signals:
    void automaticChanged();
    void secondOrderChanged();
    void visibleViewsChanged();
    void combinationsChanged();

protected:
    bool read(QIODevice *file) override;
    void write(QIODevice *file) const override { XmlWriter(file).writeTw(structure_); }

private:
    void changeIfUsed(int edited, const int &(Beam::*index)() const); // in the library
    void updateWarnings() { setWarnings(structure()->warnings()); }

    Structure structure_{undoStack()};
    startedObject started_{&structure_};
    calculator calc_{&structure_};
    structureViews views_{&structure_, &started_};
    structureModel tree_{&structure_};
    calculationSteps steps_{&structure_};
};

#endif // COLINFILE_H
