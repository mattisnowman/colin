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

#ifndef CALCULATIONVIEW_H
#define CALCULATIONVIEW_H

#include <QComboBox>
#include <QLabel>
#include <QScrollArea>
#include <QStringListModel>
#include <QVBoxLayout>

#include "abstractcolintooltip.h"
#include "matrixview.h"

/* All steps of the calculation with their numbers, for students. The elements of the
 * matrices are linked with the viewports: pointing at one shows where it is in the
 * structure, a click selects it there, and the selection chooses what is shown here */
class calculationView : public QWidget
{
    Q_OBJECT
public:
    explicit calculationView(wgv_tw *tw, QWidget *parent = 0);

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
    // with a box to choose at the %1, and one for the combination at the end
    QComboBox *addTitle(const QString &text, QStringListModel *choices = nullptr, const bool &ofCombination = false);
    void addBeamTitle(const QString &text, const bool &ofCombination = false);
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
    void showStiffness();
    void showSprings(const QList<int> &springsAt); // these ends of the beam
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
                    const int &firstRow, std::vector<double> wgv_result::*sum) const;
    void showGlobal();
    void showVectors();
    QString integralFormulas() const;
    QString functions() const;

    wgv_tw *tw;
    int beam; // that is shown
    int load; // the weight of the beams is behind the loads
    int combination; // no matter which ones are shown in the viewports
    std::vector<wgv_dof> dofs; // also without results
    int free_n;
    QList<int> marked; // rows of K
    calculationMarks movable; // of an unstable structure
    bool isRefreshing; // soon

    QScrollArea *steps;
    QVBoxLayout *section; // where the next part is added
    QLabel *dofCount;
    matrixView *dofNumbers, *beamEnds;
    QLabel *balance, *stability;
    QLabel *hint;        // instead of the results
    QWidget *resultPart; // everything that needs a calculation
    QStringListModel *beamNumbers, *loadNames, *combinationNames;
    QList<QComboBox *> beamBoxes, combinationBoxes; // in the titles
    QList<QLabel *> dashes;                         // in front of the combinations
    QComboBox *loadBox;
    QLabel *givenLoad, *transfer, *turned, *peFormula, *pushed, *otherRows, *sumText, *sums, *knownText, *knownSums, *splitText, *freeFormula, *supportFormula, *endText, *endFormula;
    QList<QWidget *> springParts; // only if the beam has springs
    QLabel *given;
    QLabel *movement, *transformed;
    QLabel *noSprings, *springValues, *KText, *KFormula;
    QLabel *kFactor, *KeFactor, *KsFactor, *KFactor; // behind the matrix
    matrixView *kSymbols, *k, *A, *Ke, *ks, *As, *Ks, *K, *endLoads, *moved, *nodeLoads, *loadVector, *known, *freeRows, *supportRows, *forces;
    QLabel *integrals, *polynoms;
    abstractColinToolTip *tooltip; // of the element at the mouse
    QLabel *explanation;
};

#endif // CALCULATIONVIEW_H
