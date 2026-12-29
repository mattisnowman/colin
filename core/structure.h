// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef STRUCTURE_H
#define STRUCTURE_H
#include "math.h"
#include <QList>
#include <QObject>

#include "beam.h"
#include "load.h"
#include "loadset.h"
#include "combination.h"
#include "results.h"

class Structure : public QObject
{
    template <typename T>
    friend class editCommand;
    template <typename T>
    friend class insertCommand;
    friend class UndoCommander;

    friend class Solver;
    friend class secondOrderCommand;

    friend class XmlReader;

    Q_OBJECT
public:
    Structure();

    bool isCalculated() const;
    bool hasSteps() const { return hasSteps_; }                      // steps() is up to date, also if the structure is unstable
    bool needsCalculation() const { return calculationThread == 0; } // none was started since the last change

    // nodes

    const Node &node(const int &i) const { return nodes.at(i); }

    int addNode(const Node &n);
    void editNode(const int &k, const Node &n);
    void setSupport(const int &k, const Support &b); // also removes the forced displacements it does not hold
    void removeNode(const int &o);
    void setX(const int &o, const double &xn);
    void setZ(const int &o, const double &zn);
    void setAngle(const int &o, const double &alphan);

    void moveNode(const int &o, const QPointF &p);

    // beams

    const Beam &beam(const int &i) const { return beams.at(i); }

    int addBeam(const Beam &n);
    void editBeam(const int &o, const Beam &n);
    void removeBeam(const int &o);
    void setJoint(const int &beamnr, const int &pos, const bool &thereIsAJoint);
    void setSpring(const int &beamnr, const int &pos, const double &c_f);
    void setMaterial(const int &o, const int &index);
    void setCrossSection(const int &o, const int &index);
    void setMaterial(const int &o, const QString &name);
    void setCrossSection(const int &o, const QString &name);
    int splitBeams(const QList<int> &which, const QPointF &p);

    // loads

    const Load &load(const int &i) const { return loads.at(i); }

    int addLoad(const Load &n);
    void editLoad(const int &o, const Load &n);
    void removeLoad(const int &i);
    // adds what is missing for the load to have an effect: a double load needs hinges,
    // a forced displacement a support
    void prepareFor(const Load &l);
    void changeLoad(const int &o, const Load &l); // and adds what is missing
    void setLoadValue(const int &o, const Load::component &c, const double &v);
    // the number of nodes or beams, whatever this load is on
    int placeCount(const Load &l) const { return l.isOnBeam() ? beam_n() : node_n(); }
    // keeps the old type if there is no node or beam with the number of the load
    void setLoadTyp(const int &o, const Load::form &Typn);
    void setPos(const int &o, const int &Pos);
    void setLoadSet(const int &o, const int &loadSet);

    // load sets

    const LoadSet &loadSet(const int &i) const { return i == LoadSet::gravity ? LoadSet::gravitySet() : loadSets.at(i); }
    inline int loadSet_n() const { return loadSets.size(); }

    int addLoadSet(const LoadSet &n);
    void removeLoadSet(const int &i);
    void setLoadSetName(const int &i, const QString &name);
    void setLoadSetColor(const int &i, const QColor &color);
    int getLoadSetIDbyName(const QString &name) const { return Library::indexFromName(loadSets, name); }
    int getCombinedSetByName(const QString &name) const; // also finds gravity

    // the set new loads are put into, -1 if there are no sets
    int currentLoadSet() const { return currentSet; }
    void setCurrentLoadSet(const int &i);

    // combinations of load sets

    const Combination &combination(const int &i) const { return combinations.at(i); }
    inline int combination_n() const { return combinations.size(); }

    int addCombination(const Combination &n);
    void removeCombination(const int &i);
    void editCombination(const int &i, const Combination &n);
    void addLoadSetToCombination(const int &combinationI, const int &loadSetI, const double &fac);
    void removeLoadSetFromCombination(const int &combinationI, const int &j);
    int getCombinationIDbyName(const QString &name) const { return Library::indexFromName(combinations, name); }

    // results: one set per combined load set (one if there are none).
    // Any number of combinations can be active, that means drawn
    bool isActiveCombination(const int &i) const { return activeCombinations.at(i); }
    int activeCombination_n() const { return activeCombinations.count(true); }
    QStringList activeCombinationNames() const;
    void setActiveCombination(const int &i); // only this one
    void setActiveCombination(const int &i, const bool &active);
    int result_n() const { return results.size(); }
    const Result *result(const int &i) const; // of combination i, 0 if it is not calculated
    QList<const Result *> activeResults() const;
    // of combination i, only valid with hasSteps()
    const Steps &steps(const int &i = 0) const { return steps_.at(qMin(i, int(steps_.size()) - 1)); }
    int criticalCombination() const; // the one that buckles first
    double alphaCr() const { return steps(criticalCombination()).alphaCr; }
    bool buckles() const { return steps(criticalCombination()).buckles(); }
    bool isSecondOrder() const { return secondOrder; }
    bool isSlow() const { return calculationTime > 10; } // the window does not wait for its calculation
    void setSecondOrder(const bool &on) { emit editedSecondOrder(on); }
    bool actsInActiveCombination(const Load &l) const;
    QList<Load> loadsAndWeight() const; // the weight of the beams is behind the loads

    // all degrees of freedom in the order of K: free ones of the nodes, hinges, then the ones locked by supports
    std::vector<Dof> dofs(int *free_n) const;

    int reaction_n() const; // of the supports, also with springs
    int hinge_n() const;    // without springs
    int indeterminacy() const { return reaction_n() + 3 * beam_n() - 3 * node_n() - hinge_n(); }
    QStringList warnings() const; // why it can't be calculated or the results are not what is expected

    inline int node_n() const { return (nodes.size()); }
    inline int beam_n() const { return (beams.size()); }
    inline int load_n() const { return (loads.size()); }

    void selectAll();
    void deselectAll();
    void invertSelection();
    void selectRect(const QRectF &r, bool keepSelect, bool alsoLoads);

    QRectF boundingNodeRect() const { return boundingRect(false); }
    QRectF boundingRect(const bool &alsoLoads = true) const;
    double mMax() const;
    double pMax() const;
    double lineLoadMax() const; // N/m
    double uMax() const;
    bool hasDeformation() const; // in the last results

    void deleteSelection();
    bool isSelectionEmpty() const;

    void selectNode(const int &i, const bool &sel)
    {
        nodes[i].select(sel);
        emit selectionChanged();
    }
    void selectBeam(const int &i, const bool &sel)
    {
        beams[i].select(sel);
        emit selectionChanged();
    }
    void selectLoad(const int &i, const bool &sel)
    {
        loads[i].select(sel);
        emit selectionChanged();
    }
    void selectSupport(const int &i, const bool &sel) { nodes[i].support_editable().select(sel); }
    void emitSelectionChanged() { emit selectionChanged(); }

    // scales of the drawing
    const double &scaleM() const { return scale_m; }
    void setScaleM(const double &s) { setScale(&scale_m, mMax(), s); }

    const double &scaleP() const { return scale_p; }
    void setScaleP(const double &s) { setScale(&scale_p, pMax(), s); }

    const double &scaleLineLoad() const { return scale_lineLoad; }
    void setScaleLineLoad(const double &s) { setScale(&scale_lineLoad, lineLoadMax(), s); }

    const double &scaleU() const { return scale_u; }
    void setScaleU(const double &s) { setScale(&scale_u, uMax(), s); }

    // of the arrows in the tooltip with the results, with 1 the biggest one just fits
    const double &scaleResults() const { return scale_results; }
    void setScaleResults(const double &s) { setScale(&scale_results, 1, s); }

    const int &lastObjectBeam() const { return lOBeam; }
    void setlastObjectBeam(const int &i) { lOBeam = i; }

    const int &lastObjectNode() const { return lONode; }
    void setlastObjectNode(const int &i) { lONode = i; }

    const int &lastObjectLoad() const { return lOLoad; }
    void setlastObjectLoad(const int &i) { lOLoad = i; }

    const QPointF &lastObjectClick() const { return lOClick; }
    void setlastObjectClick(const QPointF &p) { lOClick = p; }

    // Everything that is changed while an object is moved with the mouse is one undo step.
    // beginMove() is called before every change, without one there is no step
    void beginMove();
    void endMove();
    bool isMoving() const { return moving; }

    void calculateShapes() const;

    // objects near a point
    int nearestNode(const QPointF &p, const double &maxabs) const;
    int nearestBeam(const QPointF &p, const double &maxabs, QPointF *n = 0) const;
    void crossingBeams(const QPointF &p, const double &maxabs, int *first, int *second, QPointF *n = 0) const;
    int nearestLoad(const QPointF &p, const double &maxabs) const;

    // everything in a script is one undo step
    void beginScript(const QString &s) { emit beginS(s); }
    void endScript() { emit endS(); }

    void mergeWith(Structure *tw, QPointF dp = QPointF());

public slots:
    void resetCals()
    {
        isCalc = false;
        hasSteps_ = false;
        calculationThread = 0;
        for(Steps &s : steps_)
        {
            s.movable = -1;
            s.alphaCr = INFINITY;
        }
        emit outdated();
    }

private:
    template <typename F>
    void selectEach(const F &isToSelect);
    bool isIn(const QRectF &r, const Node &n) const;
    bool isIn(const QRectF &r, const Beam &b) const;
    bool isIn(const QRectF &r, const Load &l) const;

    // for the undo commands only. The object to remove just selects the function
    void commandEdit(const int &o, const Node &n);
    void commandRemove(const int &o, const Node &);
    void commandInsert(const int &o, const Node &n);
    void commandEdit(const int &o, const Beam &n);
    void commandRemove(const int &o, const Beam &);
    void commandInsert(const int &o, const Beam &n);
    void commandEdit(const int &o, const Load &n);
    void commandRemove(const int &o, const Load &);
    void commandInsert(const int &o, const Load &n);
    void commandEdit(const int &o, const LoadSet &n);
    void commandRemove(const int &o, const LoadSet &);
    void commandInsert(const int &o, const LoadSet &n);
    void commandEdit(const int &o, const Combination &n);
    void commandRemove(const int &o, const Combination &);
    void commandInsert(const int &o, const Combination &n);
    void commandSecondOrder(const bool &on);

    void splitLoads(const int &left, const int &right, const double &at);
    QString uniqueName(const QString &name, bool combination) const;
    void changeActiveCombination(const QList<bool> &active);
    void setScale(double *scale, const double &max, const double &s);

    QList<Node> nodes;
    QList<Beam> beams;
    QList<Load> loads;
    QList<LoadSet> loadSets;
    QList<Combination> combinations;

    QList<Result> results;
    bool hasSteps_ = false;
    // one, or one for every combination in second-order theory
    QList<Steps> steps_ = {Steps()};
    QList<bool> activeCombinations; // one for every combined load set
    int currentSet;

    double scale_p;
    double scale_lineLoad;
    double scale_m;
    double scale_u;
    double scale_results;
    int lOBeam;
    int lONode;
    int lOLoad;
    QPointF lOClick;
    bool moving = false;

    QObject *calculationThread;
    double calculationTime = INFINITY; // of the last calculation in ms, infinite if it is unknown

    bool isCalc;
    bool secondOrder = false;

signals:
    void selectionChanged();
    void outdated(); // the results, the structure is just being changed

    // signals for the undo commands
    void edited(const int &, const Beam &);
    void appended(const Beam &);
    void removed(const int &, const Beam &);

    void edited(const int &, const Node &);
    void appended(const Node &);
    void removed(const int &, const Node &);

    void edited(const int &, const Load &);
    void appended(const Load &);
    void removed(const int &, const Load &);

    void edited(const int &, const LoadSet &);
    void appended(const LoadSet &);
    void removed(const int &, const LoadSet &);

    void edited(const int &, const Combination &);
    void appended(const Combination &);
    void removed(const int &, const Combination &);

    void editedSecondOrder(const bool &on);

    void beginS(const QString &s);
    void endS();

    // signals for the tree view

    void changedNode(const int &i);
    void changedBeam(const int &i);
    void changedLoad(const int &i);
    void changedLoadSet(const int &i);
    void changedCombination(const int &i);

    void erasedNode(const int &i);
    void erasedBeam(const int &i);
    void erasedLoad(const int &i);
    void erasedLoadSet(const int &i);
    void erasedCombination(const int &i);

    void addedNode(const int &i);
    void addedBeam(const int &i);
    void addedLoad(const int &i);
    void addedLoadSet(const int &i);
    void addedCombination(const int &i);

    void changedActiveCombination();
    void changedCurrentLoadSet();
    void changedSecondOrder();

    // signals for viewport and scalePanel
    void changedScale();
};

#endif // STRUCTURE_H
