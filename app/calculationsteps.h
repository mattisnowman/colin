// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CALCULATIONSTEPS_H
#define CALCULATIONSTEPS_H

#include "calculationpart.h"

/* All steps of the calculation with their numbers, for students. The elements of the
 * matrices are linked with the viewports: pointing at one shows where it is in the
 * structure, a click selects it there, and the selection chooses what is shown here */
class calculationSteps : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(CalculationSteps)
    QML_UNCREATABLE("")
    Q_PROPERTY(QList<QObject *> parts READ parts NOTIFY partsChanged)
    Q_PROPERTY(bool isVisible MEMBER isVisible_ WRITE setVisible)
    Q_PROPERTY(QString tip READ tip NOTIFY tipChanged) // of the element at the mouse
    Q_PROPERTY(QFont font READ font NOTIFY lookChanged)
    Q_PROPERTY(int spacing READ spacing NOTIFY lookChanged)
public:
    explicit calculationSteps(Structure *tw);

    QList<QObject *> parts() const { return parts_; }
    void setVisible(bool on);
    QString tip() const { return tip_; }
    QFont font() const;
    int spacing() const;
    Q_INVOKABLE static QFont scaled(QFont font, double factor);

    Q_INVOKABLE void choose(int what, int i); // in a title
    Q_INVOKABLE void pointAt(calculationPart *part, const QPoint &cell);
    Q_INVOKABLE void pick(calculationPart *part, const QPoint &cell);

signals:
    void partsChanged();
    void tipChanged();
    void lookChanged();
    void pointed(const calculationMarks &marks);

private:
    enum choice // in a title
    {
        noChoice,
        ofBeam,
        ofLoad,
        ofCombination
    };
    enum dependence // of a section on the combination
    {
        never,
        inSecondOrder,
        always
    };
    struct title
    {
        calculationPart *part;
        QString text; // the choice is at the %1
        choice what;
        dependence onCombination;
    };

    void build(); // all parts, from top to bottom
    calculationPart *add(const QString &kind, const QString &text = {});
    void addTitle(const QString &text, choice what = noChoice, dependence onCombination = never);
    calculationPart *addFormula(const QString &html) { return add("formula", html); }
    calculationPart *addText(const QString &html) { return add("text", html); }
    calculationPart *addMatrix() { return add("matrix"); }

    void refresh();
    void refreshLater();
    void showTitles();
    void point(const calculationMarks &marks, const QString &text);
    void selectLoad(const int &i);
    void select(const calculationMarks &marks);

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
    QString showSum(calculationPart *view, const QString &symbol, const std::vector<QMap<int, double>> &ofLoads,
                    const int &firstRow) const;
    void showGlobal();
    void showVectors();
    QString integralFormulas() const;
    QString functions() const;

    Structure *tw;
    int beam = 0;          // that is shown
    int load = 0;          // the weight of the beams is behind the loads
    int combination = 0;   // no matter which ones are shown in the viewports
    std::vector<Dof> dofs; // also without results
    int free_n = 0;
    QList<int> marked;        // rows of K
    calculationMarks movable; // of an unstable structure
    bool isVisible_ = false;
    bool isRefreshing = false; // soon

    QString tip_;
    QStringList loadNames;

    QList<QObject *> parts_;
    QList<title> titles;
    QList<calculationPart *> withSteps;        // up to the equations, also of an unstable structure
    QList<calculationPart *> withResult;       // the solution
    QList<calculationPart *> *group = nullptr; // the new parts belong to
    calculationPart *dofCount;
    calculationPart *dofNumbers, *beamEnds;
    calculationPart *balance, *stability;
    calculationPart *hint; // instead of the parts that are missing
    calculationPart *givenLoad, *transfer, *turned, *peFormula, *pushed, *otherRows, *sumText, *sums, *knownText, *knownSums, *splitText, *freeFormula, *supportFormula, *endText, *endFormula;
    QList<calculationPart *> springParts; // only if the beam has springs
    QList<calculationPart *> movedHinge;  // only if a normal force acts in a shear hinge
    calculationPart *given;
    calculationPart *sketch; // of section 3
    calculationPart *movement, *transformed;
    calculationPart *noSprings, *springValues, *KText, *KFormula, *determinant;
    calculationPart *kSymbols, *k, *A, *Ke, *ks, *As, *Ks, *K, *endLoads, *moved, *nodeLoads, *loadVector, *known, *freeRows, *supportRows, *forces;
    calculationPart *normalForce, *stiffnessFactors, *loadFactors; // of second-order theory
    calculationPart *integralText, *integrals, *polynoms;
};

#endif // CALCULATIONSTEPS_H
