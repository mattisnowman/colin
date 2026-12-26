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

#ifndef WGV_TW_H
#define WGV_TW_H
#include "math.h"
#include <QTransform>
#include <QList>
#include <QObject>

#include "wgv_beam.h"
#include "wgv_load.h"
#include "wgv_bls.h"
#include "wgv_cls.h"
#include "wgv_results.h"

class wgv_tw : public QObject
{
    template <typename T>
    friend class editCommand;
    template <typename T>
    friend class insertCommand;
    friend class UndoCommander;

    friend class wgv;

    friend class XmlReader;

    Q_OBJECT
public:
    wgv_tw();

    enum VarName
    {
        uneditable,
        ID_node,
        ID_beam,
        ID_load,      // and load(i).typ()
        Bearing_h,    // node(i).bearing().x()
        Bearing_v,    // node(i).bearing().z()
        Bearing_m,    // node(i).bearing().phi()
        x,            // node(i).x()
        z,            // node(i).z()
        alpha_k,      // node(i).angle()
        Spring,       // beam(i).spring(j)
        Px,           // load(i).Px(), these three are in the order of wgv_load::component
        Pz,           // load(i).Pz()
        M,            // load(i).M()
        theLoadsBeam, // load(i).at()
        leftNode,     // beam(i).leftNodeI()
        rightNode,    // beam(i).rightNodeI()
        Mat,          // beam(i).Mat()
        Profile,      // beam(i).Profile()
        LoadSet,      // load(i).set()
        ID_bls,
        BLSname, // bls(i).name()
        ID_cls,
        CLSname,   // cls(i).name()
        CLSBLS,    // cls(i).bls(j)
        CLSBLSfac, // cls(i).fac(j)
        CLSactive, // isActiveCLS(i)
        newNode,   // the last rows of the tree: their values create a new one
        newBeam,
        newLoad,
        newLoadTyp,
        newBLS,
        newCLS,
        newCLSBLS
    };

    bool isCalculated() const;
    bool needsCalculation() const { return calculationThread == 0; } // it was not tried since the last change

    // nodes

    const wgv_node &node(const int &i) const { return nodes.at(i); }

    int addNode(const wgv_node &n);
    void editNode(const int &k, const wgv_node &n);
    void setBearing(const int &k, const wgv_bearing &b); // also removes the forced displacements it does not hold
    void removeNode(const int &o);
    void setX(const int &o, const double &xn);
    void setZ(const int &o, const double &zn);
    void setAngle(const int &o, const double &alphan);

    void moveNode(const int &o, const QPointF &p);

    // beams

    const wgv_beam &beam(const int &i) const { return beams.at(i); }

    int addBeam(const wgv_beam &n);
    void editBeam(const int &o, const wgv_beam &n);
    void removeBeam(const int &o);
    void setLeft(const int &o, const int &Ln);
    void setRight(const int &o, const int &Rn);
    void setJoint(const int &beamnr, const int &pos, const bool &thereIsAJoint);
    void setSpring(const int &beamnr, const int &pos, const double &c_f);
    void setMat(const int &o, const int &matIndex);
    void setProfile(const int &o, const int &QsIndex);
    void setMat(const int &o, const QString &matName);
    void setProfile(const int &o, const QString &QsName);
    int splitBeams(const QList<int> &which, const QPointF &p);

    // loads

    const wgv_load &load(const int &i) const { return loads.at(i); }

    int addLoad(const wgv_load &n);
    void editLoad(const int &o, const wgv_load &n);
    void removeLoad(const int &i);
    // adds what is missing for the load to have an effect: a double load needs hinges,
    // a forced displacement a support
    void prepareFor(const wgv_load &l);
    void setLoadValue(const int &o, const wgv_load::component &c, const double &v);
    // the number of nodes or beams, whatever this load is on
    int placeCount(const wgv_load &l) const { return l.isOnBeam() ? beam_n() : node_n(); }
    // keeps the old type if there is no node or beam with the number of the load
    void setLoadTyp(const int &o, const wgv_load::form &Typn);
    void setPos(const int &o, const int &Pos);
    void setLoadSet(const int &o, const int &bls);

    // Lastfaelle (basic load sets)

    const wgv_bls &bls(const int &i) const { return i == wgv_bls::gravity ? wgv_bls::gravitySet() : basicloadsets.at(i); }
    inline int bls_n() const { return basicloadsets.size(); }

    int addBLS(const wgv_bls &n);
    void removeBLS(const int &i);
    void setBLSName(const int &i, const QString &name);
    void setBLSColor(const int &i, const QColor &color);
    int getBLSIDbyName(const QString &name) const;
    int getCLSBLSbyName(const QString &name) const; // also finds gravity

    // the set new loads are put into, -1 if there are no sets
    int currentBLS() const { return currentBls; }
    void setCurrentBLS(const int &i);

    // Lastfallkombinationen (combined load sets)

    const wgv_cls &cls(const int &i) const { return combinedloadsets.at(i); }
    inline int cls_n() const { return combinedloadsets.size(); }

    int addCLS(const wgv_cls &n);
    void removeCLS(const int &i);
    void setCLSName(const int &i, const QString &name);
    void addBLStoCLS(const int &clsi, const int &blsi, const double &fac);
    void removeBLSfromCLS(const int &clsi, const int &j);
    void setCLSFactor(const int &clsi, const int &j, const double &fac);
    void setCLSBLS(const int &clsi, const int &j, const int &blsi);
    int getCLSIDbyName(const QString &name) const;

    // results: one set per combined load set (one if there are none).
    // Any number of combinations can be active, that means drawn. The results of
    // the first active one are stored in the nodes and beams
    int activeCLS() const { return qMax(0, int(activeCls.indexOf(true))); }
    bool isActiveCLS(const int &i) const { return activeCls.at(i); }
    int activeCLS_n() const { return activeCls.count(true); }
    QStringList activeCLSNames() const;
    void setActiveCLS(const int &i); // only this one
    void setActiveCLS(const int &i, const bool &active);
    int result_n() const { return results.size(); }
    const wgv_result *result(const int &i) const; // of combination i, 0 if it is not calculated
    QList<const wgv_result *> activeResults() const;
    const wgv_steps &steps() const { return steps_; } // only valid with results
    bool actsInActiveCLS(const wgv_load &l) const;
    QList<wgv_load> loadsAndWeight() const; // the weight of the beams is behind the loads

    // all degrees of freedom in the order of K: free ones of the nodes, hinges, then the ones locked by supports
    std::vector<wgv_dof> dofs(int *free_n) const;

    int reaction_n() const; // of the supports, also with springs
    int hinge_n() const;    // without springs
    int bestimmt() const { return reaction_n() + 3 * beam_n() - 3 * node_n() - hinge_n(); }

    inline int node_n() const { return (nodes.size()); }
    inline int beam_n() const { return (beams.size()); }
    inline int load_n() const { return (loads.size()); }

    void selectAll();
    void deselectAll();
    void invertSelection();
    void selectRect(const QRectF &r, bool keepSelec = false);

    QRectF boundingNodeRect() const { return boundingRect(false); }
    QRectF boundingRect(const bool &alsoLoads = true) const;
    double mMax() const;
    double pMax() const;
    double lineLoadMax() const; // N/m
    double uMax() const;
    bool hasDeformation() const { return globalUMax > 0; } // in the last results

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
    void selectBearing(const int &i, const bool &sel) { nodes[i].bearing_editable().select(sel); }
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

    // while an object is moved with the mouse, all its edits are one undo step
    void beginMove() { move = ++moves; }
    void endMove() { move = 0; }
    const int &currentMove() const { return move; } // 0 for none

    void calculateShapes() const;

    // objects near a point
    int nearestNode(const QPointF &p, const double &maxabs) const;
    int nearestBeam(const QPointF &p, const double &maxabs, QPointF *n = 0) const;
    void crossingBeams(const QPointF &p, const double &maxabs, int *first, int *second, QPointF *n = 0) const;
    int nearestLoad(const QPointF &p, const double &maxabs) const;

    // everything in a script is one undo step
    void beginScript(const QString &s) { emit beginS(s); }
    void endScript() { emit endS(); }

    void mergeWith(wgv_tw *tw, QPointF dp = QPointF());

public slots:
    void resetCals()
    {
        isCalc = false;
        calculationThread = 0;
        steps_.movable = -1;
        emit outdated();
    }

private:
    template<typename F>
    void selectEach(const F &isToSelect);
    bool isIn(const QRectF &r, const wgv_node &n) const;
    bool isIn(const QRectF &r, const wgv_beam &b) const;
    bool isIn(const QRectF &r, const wgv_load &l) const;

    // for the undo commands only. The object to remove just selects the function
    void commandEdit(const int &o, const wgv_node &n);
    void commandRemove(const int &o, const wgv_node &);
    void commandInsert(const int &o, const wgv_node &n);
    void commandEdit(const int &o, const wgv_beam &n);
    void commandRemove(const int &o, const wgv_beam &);
    void commandInsert(const int &o, const wgv_beam &n);
    void commandEdit(const int &o, const wgv_load &n);
    void commandRemove(const int &o, const wgv_load &);
    void commandInsert(const int &o, const wgv_load &n);
    void commandEdit(const int &o, const wgv_bls &n);
    void commandRemove(const int &o, const wgv_bls &);
    void commandInsert(const int &o, const wgv_bls &n);
    void commandEdit(const int &o, const wgv_cls &n);
    void commandRemove(const int &o, const wgv_cls &);
    void commandInsert(const int &o, const wgv_cls &n);

    void splitLoads(const int &left, const int &right, const double &at);
    QString uniqueName(const QString &name, bool cls) const;
    void changeActiveCLS(const QList<bool> &active);
    void applyResults();
    void setScale(double *scale, const double &max, const double &s);

    QList<wgv_node> nodes;
    QList<wgv_beam> beams;
    QList<wgv_load> loads;
    QList<wgv_bls> basicloadsets;
    QList<wgv_cls> combinedloadsets;

    QList<wgv_result> results;
    wgv_steps steps_;
    QList<bool> activeCls; // one for every combined load set
    int currentBls;

    double scale_p;
    double scale_lineLoad;
    double scale_m;
    double scale_u;
    double scale_results;
    int lOBeam;
    int lONode;
    int lOLoad;
    QPointF lOClick;
    int move = 0;
    int moves = 0;

    QObject *calculationThread;

    double globalMMax;
    double globalPMax;
    double globalUMax = 0;

    bool isCalc;

signals:
    void selectionChanged();
    void outdated(); // the results, the structure is just being changed

    // signals for the undo commands
    void edited(const int &, const wgv_beam &);
    void appended(const wgv_beam &);
    void removed(const int &, const wgv_beam &);

    void edited(const int &, const wgv_node &);
    void appended(const wgv_node &);
    void removed(const int &, const wgv_node &);

    void edited(const int &, const wgv_load &);
    void appended(const wgv_load &);
    void removed(const int &, const wgv_load &);

    void edited(const int &, const wgv_bls &);
    void appended(const wgv_bls &);
    void removed(const int &, const wgv_bls &);

    void edited(const int &, const wgv_cls &);
    void appended(const wgv_cls &);
    void removed(const int &, const wgv_cls &);

    void beginS(const QString &s);
    void endS();

    // signals for the tree view

    void changedNode(const int &i);
    void changedBeam(const int &i);
    void changedLoad(const int &i);
    void changedBLS(const int &i);
    void changedCLS(const int &i);

    void erasedNode(const int &i);
    void erasedBeam(const int &i);
    void erasedLoad(const int &i);
    void erasedBLS(const int &i);
    void erasedCLS(const int &i);

    void addedNode(const int &i);
    void addedBeam(const int &i);
    void addedLoad(const int &i);
    void addedBLS(const int &i);
    void addedCLS(const int &i);

    void changedActiveCLS();
    void changedCurrentBLS();

    // signals for viewport and scalePanel
    void changedScale();
};

#endif // WGV_TW_H
