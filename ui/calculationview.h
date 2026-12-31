// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CALCULATIONVIEW_H
#define CALCULATIONVIEW_H

#include <QComboBox>
#include <QLabel>
#include <QScrollArea>
#include <QStringListModel>
#include <QVBoxLayout>

#include "matrixview.h"
#include "texttooltip.h"

class beamSketch;

/* All steps of the calculation with their numbers, for students. The elements of the
 * matrices are linked with the viewports: pointing at one shows where it is in the
 * structure, a click selects it there, and the selection chooses what is shown here */
class calculationView : public QWidget
{
    Q_OBJECT
public:
    explicit calculationView(Structure *tw, QWidget *parent = 0);

signals:
    void pointed(const calculationMarks &marks);

protected:
    void showEvent(QShowEvent *e) override;
    void hideEvent(QHideEvent *e) override;

private slots:
    void refresh();
    void selectBeam(const int &i);
    void selectLoad(const int &i);
    void selectCombination(const int &i);
    void select(const calculationMarks &marks);

private:
    void build(); // the whole page, again after a change of its look
    // the parts of the page, from top to bottom
    enum dependence // of a section on the combination
    {
        never,
        inSecondOrder,
        ofLoad, // in second-order theory, if it is distributed
        always
    };
    // with a box to choose at the %1, and one for the combination at the end
    QComboBox *addTitle(const QString &text, QStringListModel *choices = nullptr, const dependence &onCombination = never);
    void addBeamTitle(const QString &text, const dependence &onCombination = never);
    QLabel *addFormula(const QString &html);
    QLabel *newText(const QString &html);
    QLabel *addText(const QString &html);
    matrixView *addMatrix(QLabel *factor = nullptr); // that is written behind it
    void point(const calculationMarks &marks, const QString &text);
    void refreshLater();

    // the ends of a beam, and row i of K. With the names of the forces or of the displacements
    QList<matrix::line> beamLines(const bool &force, const int &beam) const;
    matrix::line globalLine(const int &i, const bool &force) const;
    QList<matrix::line> globalLines(const bool &force) const;
    QList<int> beamsAt(const int &row, const int &column) const;
    void chooseMarked();
    matrix dofTable(const QList<std::vector<int>> &elements) const;
    void showDofs();
    void showStability();
    QString bucklingText() const;
    bool hingeMoves(const int &beam) const;
    void showStiffness();
    void showHinges(const QList<int> &springsAt); // these ends of the beam have a spring
    QString ofNode(const int &direction, const bool &withAngle) const;
    double factorOf(const int &set) const; // in the combination
    QList<int> actingLoads() const;
    QString loadVectorName(const int &i, const QString &vector = "p") const;
    void showLoad();
    bool movesSupport(const int &i) const; // load i
    bool supportsMove() const;             // in the combination
    void showLoadVector();
    // adds the vectors of all loads from this row on. Returns the equation
    QString showSum(matrixView *view, const QString &symbol, const std::vector<QMap<int, double>> &ofLoads,
                    const int &firstRow) const;
    void showGlobal();
    void showVectors();
    QString integralFormulas() const;
    QString functions() const;

    Structure *tw;
    int beam; // that is shown
    int load; // the weight of the beams is behind the loads
    int combination; // no matter which ones are shown in the viewports
    std::vector<Dof> dofs; // also without results
    int free_n;
    QList<int> marked; // rows of K
    calculationMarks movable; // of an unstable structure
    bool isRefreshing; // soon
    int position;      // of the scroll bar, while the page is too short for it

    QScrollArea *steps;
    QVBoxLayout *section; // where the next part is added
    QLabel *dofCount;
    matrixView *dofNumbers, *beamEnds;
    QLabel *balance, *stability;
    QWidget *stepsPart;  // up to the equations, also of an unstable structure
    QLabel *hint;        // instead of the parts that are missing
    QWidget *resultPart; // the solution
    QStringListModel *beamNumbers, *loadNames, *combinationNames;
    QList<QComboBox *> beamBoxes, combinationBoxes; // in the titles
    QList<QLabel *> dashes;                         // in front of the combinations
    QList<dependence> dependences;
    QComboBox *loadBox;
    QLabel *givenLoad, *transfer, *turned, *peFormula, *pushed, *otherRows, *sumText, *sums, *knownText, *knownSums, *splitText, *freeFormula, *supportFormula, *endText, *endFormula;
    QList<QWidget *> springParts; // only if the beam has springs
    QList<QWidget *> movedHinge;  // only if a normal force acts in a shear hinge
    QLabel *given;
    beamSketch *sketch; // of section 3
    QLabel *movement, *transformed;
    QLabel *noSprings, *springValues, *KText, *KFormula, *determinant;
    QLabel *kFactor, *KeFactor, *KsFactor, *KFactor; // behind the matrix
    matrixView *kSymbols, *k, *A, *Ke, *ks, *As, *Ks, *K, *endLoads, *moved, *nodeLoads, *loadVector, *known, *freeRows, *supportRows, *forces;
    QLabel *normalForce, *stiffnessFactors, *loadFactors; // of second-order theory
    QLabel *integralText, *integrals, *polynoms;
    textToolTip *tooltip; // of the element at the mouse
};

#endif // CALCULATIONVIEW_H
