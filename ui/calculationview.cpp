// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "calculationview.h"

#include "secondorderbeam.h"
#include "drawing.h"
#include "page.h"
#include "papersettings.h"
#include "unitsettings.h"
#include "viewportsettings.h"
#include "solver.h"

#include <algorithm>
#include <utility>
#include <QAbstractItemView>
#include <QHeaderView>
#include <QPainter>
#include <QPainterPath>
#include <QPaintEvent>
#include <QScrollBar>

const int indent = 16;

// squared paper
class paper : public QWidget
{
public:
    explicit paper(QWidget *parent) :
        QWidget(parent)
    {
        setBackgroundRole(QPalette::Base);
        setAutoFillBackground(true);
    }

protected:
    void paintEvent(QPaintEvent *e) override
    {
        QPainter p(this);
        drawing::drawPaper(&p, QPoint(), e->rect(), palette().color(QPalette::Highlight));
    }
};

// remembers its heights, the layout of Qt measures the text again and again
class paragraph : public QLabel
{
public:
    using QLabel::QLabel;
    int heightForWidth(int width) const override
    {
        if(measured != text())
        {
            measured = text();
            heights.clear();
        }
        if(!heights.contains(width))
            heights[width] = QLabel::heightForWidth(width);
        return heights[width];
    }

private:
    mutable QString measured;
    mutable QHash<int, int> heights;
};

// the directions at both ends of a beam
class beamSketch : public QWidget
{
public:
    explicit beamSketch(QWidget *parent) :
        QWidget(parent)
    {
        setFixedSize(280, 155);
    }
    void setDeformed(const bool &on)
    {
        isDeformed = on;
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        const double left = 30, right = 210, y = 60, length = 42, rad = 24, head = 8;
        const QColor ink = palette().color(QPalette::Text);
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        QPainterPath line(QPointF(left, y));
        line.quadTo((left + right) / 2, isDeformed ? y + 27 : y, right, y);
        p.setPen(structPainter::roundPen(ink, 3));
        p.drawPath(line);
        if(isDeformed)
        {
            p.setPen(faded(ink, 110));
            p.drawLine(QPointF(left, y), QPointF(right, y));
        }

        for(const double &x : {left, right})
        {
            const QString end = x == left ? "l" : "r";
            const QPointF o(x, y);
            const auto setColor = [&](const int &direction)
            { p.setPen(structPainter::roundPen(drawing::axisColor(direction), 2)); };
            setColor(0);
            drawing::drawArrow(&p, o, o + QPointF(length, 0), head);
            notebook::draw(&p, QRect(x + length - 8, y - 26, 30, 20), notebook::symbol("u", end));
            setColor(1);
            drawing::drawArrow(&p, o, o + QPointF(0, length), head);
            notebook::draw(&p, QRect(x + 4, y + length - 16, 30, 20), notebook::symbol("w", end));
            setColor(2);
            structPainter::drawArcArrow(&p, o, rad, 25, 130, head);
            notebook::draw(&p, QRect(x - 15, y - rad - 28, 30, 20), notebook::symbol("φ", end));
            p.setBrush(palette().color(QPalette::Base));
            p.setPen(structPainter::roundPen(ink, 1.5));
            p.drawEllipse(o, 4, 4);
        }

        const double dimension = y + length + 18;
        p.setPen(faded(ink, 150));
        p.drawLine(QPointF(left, dimension), QPointF(right, dimension));
        for(const double &x : {left, right})
            p.drawLine(QPointF(x - 4, dimension + 4), QPointF(x + 4, dimension - 4));
        notebook::draw(&p, QRect(left, dimension, right - left, 24), notebook::symbol("l"));
    }

private:
    bool isDeformed = false; // the equilibrium is the one of the deformed beam
};

// K * u = p + r, divided into the free parts and the ones locked by the supports
class splitSketch : public QWidget
{
public:
    explicit splitSketch(QWidget *parent) :
        QWidget(parent)
    {
        QFont f = font();
        f.setPointSizeF(f.pointSizeF() * 1.2);
        setFont(f);
        cell = 2 * fontMetrics().height();
        setFixedSize(indent + 5 * cell + 3 * sign + 1, 2 * cell + 1);
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        const QColor ink = palette().color(QPalette::Text);
        QPainter p(this);
        int x = indent;
        const auto drawParts = [&](const QList<QStringList> &columns)
        {
            const QRect all(x, 0, columns.size() * cell, 2 * cell);
            for(int i = 0; i < columns.size(); i++)
            {
                for(int j = 0; j < 2; j++)
                {
                    const QRect part(x + i * cell, j * cell, cell, cell);
                    if(i == 1 || j == 1)
                        p.fillRect(part, faded(ink, 22));
                    p.setPen(ink);
                    notebook::draw(&p, part, columns.at(i).at(j));
                }
            }
            p.setPen(QPen(ink, 1, Qt::DashLine));
            p.drawLine(x, cell, x + all.width(), cell);
            if(columns.size() == 2)
                p.drawLine(x + cell, 0, x + cell, all.height());
            matrixView::drawBrackets(&p, all);
            x += all.width();
        };
        const auto drawSign = [&](const QString &s)
        {
            p.setPen(ink);
            notebook::draw(&p, QRect(x, 0, sign, height()), s);
            x += sign;
        };

        drawParts({{notebook::symbol("K", "ff"), notebook::symbol("K", "sf")}, {notebook::symbol("K", "fs"), notebook::symbol("K", "ss")}});
        drawSign("·");
        drawParts({{notebook::symbol("u", "f"), notebook::symbol("u", "s")}});
        drawSign("=");
        drawParts({{notebook::symbol("p", "f"), notebook::symbol("p", "s")}});
        drawSign("+");
        drawParts({{"0", notebook::symbol("r")}});
    }

private:
    static const int sign = 28;
    int cell;
};

// a choice that is written like the text around it, with a small arrow
class titleBox : public pageBox
{
public:
    titleBox(const QFont &font, QWidget *parent) :
        pageBox(parent)
    {
        setFont(font);
        setCursor(Qt::PointingHandCursor);
    }
    QSize sizeHint() const override
    {
        return QSize(fontMetrics().horizontalAdvance(currentText()) + arrow, fontMetrics().height());
    }
    QSize minimumSizeHint() const override { return sizeHint(); }
    void showPopup() override
    {
        // the longest number can be wider than this one
        view()->setMinimumWidth(view()->sizeHintForColumn(0) + view()->verticalScrollBar()->sizeHint().width());
        pageBox::showPopup();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(palette().color(QPalette::Text));
        p.drawText(rect(), Qt::AlignLeft | Qt::AlignVCenter, currentText());
        p.setPen(structPainter::roundPen(palette().color(QPalette::Highlight), 2));
        const QPointF tip(width() - arrow / 2., height() / 2. + 3);
        p.drawPolyline(QPolygonF({tip + QPointF(-4, -4), tip, tip + QPointF(4, -4)}));
    }

private:
    static const int arrow = 20;
};

calculationView::calculationView(Structure *tw, QWidget *parent) :
    QWidget(parent),
    tw(tw),
    beam(0),
    load(0),
    combination(0),
    isRefreshing(false),
    position(0)
{
    beamNumbers = new QStringListModel(this);
    loadNames = new QStringListModel(this);
    combinationNames = new QStringListModel(this);
    steps = new QScrollArea(this);
    steps->setFrameShape(QFrame::NoFrame);
    steps->setWidgetResizable(true);
    steps->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn); // the heights depend on the width
    QScrollBar *bar = steps->verticalScrollBar();
    connect(bar, &QScrollBar::rangeChanged, this, [this, bar](int, int maximum) // the bar still has its old value
            {
                position = qMax(position, bar->value());
                if(position <= maximum)
                    bar->setValue(std::exchange(position, 0)); });
    connect(bar, &QScrollBar::actionTriggered, this, [this]()
            { position = 0; });
    tooltip = new textToolTip(this);

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(steps);

    connect(tw, &Structure::selectionChanged, this, &calculationView::refresh); // also after a calculation
    connect(tw, &Structure::outdated, this, &calculationView::refreshLater);
    connect(tw, &Structure::changedCombination, this, &calculationView::refresh); // its name
    connect(&unitSettings::instance(), &unitSettings::settingschanged, this, &calculationView::refresh);
    connect(&paperSettings::instance(), &paperSettings::changed, this, [this]()
            {
                delete steps->takeWidget();
                refresh(); });
}

void calculationView::build()
{
    setFont(paperSettings::instance().font());
    tooltip->setFont(font());
    const int spacing = paperSettings::instance().spacing();
    beamBoxes.clear();
    combinationBoxes.clear();
    dashes.clear();
    dependences.clear();
    steps->setWidget(new paper(steps));
    section = new QVBoxLayout(steps->widget());
    section->setContentsMargins(20, 0, 20, 20);
    section->setSpacing(spacing);

    addTitle(tr("1&emsp;Degrees of freedom"));
    addText(tr("Every node has 3 degrees of freedom: it can move in two directions, <i>u</i> and <i>w</i>, and rotate, <i>φ</i>. A support locks some of them (gray), "
               "and a rotated support rotates the coordinate system of the node. "
               "At a hinge the end of the beam moves or rotates on its own, that is one more degree of freedom."));
    dofCount = addFormula(QString());
    addText(tr("The degrees of freedom are numbered, first the free ones, then the locked ones. "
               "The numbers are the rows and columns of the global stiffness matrix:"));
    dofNumbers = addMatrix();
    addText(tr("The following matrix shows the connectivity between nodes and beams and will be used in the assembly of the global stiffness matrix. "
               "The ends of a beam move with its nodes. "
               "Only at a hinge an end has its own degree of freedom:"));
    beamEnds = addMatrix();

    addTitle(tr("2&emsp;Is the structure stable?"));
    addText(tr("Every support reaction and the 3 forces <i>N</i>, <i>Q</i> and <i>M</i> of every beam are unknown. "
               "There are 3 equations of equilibrium for every node, and one for every hinge without a spring. "
               "The degree of static indeterminacy <i>n</i> is the number of unknowns minus the number of equations:"));
    balance = addFormula(QString());
    stability = addText(QString());

    stepsPart = new QWidget(steps->widget());
    section->addWidget(stepsPart);
    hint = addText(QString());
    hint->setContentsMargins(0, 24, 0, 0);
    resultPart = new QWidget(steps->widget());
    section->addWidget(resultPart);
    section->addStretch();

    const auto fill = [&](QWidget *part)
    {
        section = new QVBoxLayout(part);
        section->setContentsMargins(0, 0, 0, 0);
        section->setSpacing(spacing);
    };
    fill(stepsPart);
    addBeamTitle(tr("3&emsp;Stiffness of beam %1"), inSecondOrder);
    sketch = new beamSketch(stepsPart);
    section->addWidget(sketch);
    addText(tr("The stiffness of a beam depends on its length <i>l</i>, its axial stiffness <i>EA</i> and its bending stiffness <i>EI</i>. "
               "<i>α</i> is its angle in the structure:"));
    given = addText(QString());
    addText(tr("To displace one end of a beam while keeping the other one stationary, forces are required at both ends:"));
    addFormula("<i>s</i> = <i>k</i> · <i>v</i>");
    addText(tr("<i>v</i> are the displacements of the left and the right end: <i>u</i> along the beam, <i>w</i> across it, and the rotation <i>φ</i>. "
               "<i>s</i> are the forces at both ends: <i>N</i> along the beam, <i>Q</i> across it, and the moment <i>M</i>. "
               "The stiffness matrix <i>k</i> connects them: each element is the force of its row for a displacement of 1 in its column."));
    normalForce = addText(QString());
    stiffnessFactors = addFormula(QString());
    kSymbols = addMatrix();
    addText(tr("<i>k</i> with the values of this beam:"));
    kFactor = newText(QString());
    k = addMatrix(kFactor);
    addText(tr("A hinge or a spring at the end of a beam can be incorporated into <i>k</i> (static condensation). "
               "Colin introduces an additional degree of freedom instead, to avoid several versions of the stiffness matrix. The result is the same. "
               "For a calculation by hand, static condensation can be better suited, because it keeps the global stiffness matrix small."));

    addBeamTitle(tr("4&emsp;Transformation of beam %1"));
    addText(tr("The ends of the beam move with its nodes, but their displacements are measured in another coordinate system: "
               "the one of the beam is rotated by <i>α</i><sub>beam</sub>, and the one of a node with a rotated support by <i>α</i><sub>node</sub>. At both ends:"));
    addFormula(tr("<i>u</i><sub>end</sub> = cos(<i>α</i><sub>beam</sub> − <i>α</i><sub>node</sub>) · <i>u</i> + sin(<i>α</i><sub>beam</sub> − <i>α</i><sub>node</sub>) · <i>w</i><br>"
                  "<i>w</i><sub>end</sub> = −sin(<i>α</i><sub>beam</sub> − <i>α</i><sub>node</sub>) · <i>u</i> + cos(<i>α</i><sub>beam</sub> − <i>α</i><sub>node</sub>) · <i>w</i><br>"
                  "<i>φ</i><sub>end</sub> = <i>φ</i>"));
    addText(tr("At a hinge the end has its own degree of freedom instead. With the values of this beam:"));
    movement = addText(QString());
    movement->setContentsMargins(indent, 4, 0, 4);
    addText(tr("The matrix <i>A</i> contains these factors. It gives the displacements of the beam ends <i>v</i> from the ones of the nodes and hinges <i>u</i>. "
               "It has one column for every degree of freedom of the structure, the ones that are 0 are left out:"));
    addFormula("<i>v</i> = <i>A</i> · <i>u</i>");
    A = addMatrix();

    addBeamTitle(tr("5&emsp;Stiffness of beam %1 in global coordinates"), inSecondOrder);
    transformed = addText(QString());
    addFormula("<i>K<sub>e</sub></i> = <i>A</i><sup>T</sup> · <i>k</i> · <i>A</i>");
    KeFactor = newText(QString());
    Ke = addMatrix(KeFactor);

    addBeamTitle(tr("6&emsp;Hinges of beam %1"), inSecondOrder);
    noSprings = addText(tr("This beam has no springs in its hinges."));
    springParts.clear();
    springParts << addText(tr("A spring in a hinge connects the node with the end of the beam. Its force depends on the difference of their displacements <i>v<sub>s</sub></i> "
                              "in the coordinate system of the beam:"))
                << addFormula("<i>s<sub>s</sub></i> = <i>k<sub>s</sub></i> · <i>v<sub>s</sub></i>");
    ks = addMatrix();
    springValues = addText(QString());
    springParts << ks << springValues
                << addText(tr("The displacements are transformed as in section 4:"))
                << addFormula("<i>v<sub>s</sub></i> = <i>A<sub>s</sub></i> · <i>u</i>");
    As = addMatrix();
    springParts << As
                << addText(tr("This gives the stiffness matrix of the spring in global coordinates:"))
                << addFormula("<i>K<sub>s</sub></i> = <i>A<sub>s</sub></i><sup>T</sup> · <i>k<sub>s</sub></i> · <i>A<sub>s</sub></i>");
    const QString N = notebook::symbol("N", "I");
    movedHinge = {addText(tr("The shear hinge moves the end of the beam by Δ<i>w</i> away from the node. In second-order theory the normal force %1 therefore causes a moment, "
                             "and the bending moment <i>M</i> jumps by it. The hinge turns with the node, so a part of %1 also pushes across the beam:")
                              .arg(N)),
                  addFormula("Δ<i>M</i> = " + N + " · Δ<i>w</i>, &nbsp; Δ<i>Q</i> = " + N + " · <i>φ</i>"),
                  addText(tr("This adds the elements with %1 to the matrix of the hinges <i>K<sub>s</sub></i>:").arg(N))};
    KsFactor = newText(QString());
    Ks = addMatrix(KsFactor);

    addTitle(tr("7&emsp;Global stiffness matrix"), nullptr, inSecondOrder);
    KText = addText(QString());
    KFormula = addFormula(QString());
    KFactor = newText(QString());
    K = addMatrix(KFactor);
    K->follow(Ke);
    Ke->follow(K);
    determinant = addText(QString());

    loadBox = addTitle(tr("8&emsp;Load vector of %1"), loadNames, ofLoad);
    connect(loadBox, &QComboBox::activated, this, &calculationView::selectLoad);
    givenLoad = addText(QString());
    transfer = addText(QString());
    loadFactors = addFormula(QString());
    endLoads = addMatrix();
    turned = addText(tr("The forces are transformed into global coordinates with the matrix <i>A</i> from section 4:"));
    peFormula = addFormula("<i>p</i> = <i>A</i><sup>T</sup> · <i>f</i>");
    moved = addMatrix();
    pushed = addText(tr("The spring <i>c</i> connects the node with the displaced support. Displacing the support by <i>u</i> therefore loads the node with <i>c</i> · <i>u</i>:"));
    nodeLoads = addMatrix();
    otherRows = addText(tr("The vector has one row for every degree of freedom of the structure, the ones that are 0 are left out."));

    addTitle(tr("9&emsp;Global load vector"), nullptr, always);
    sumText = addText(QString());
    sums = addFormula(QString());
    loadVector = addMatrix();
    knownText = addText(tr("The known displacements of the supports are summed in the same way:"));
    knownSums = addFormula(QString());
    known = addMatrix();

    fill(resultPart);
    addTitle(tr("10&emsp;Solution"), nullptr, always);
    addFormula("<i>K</i> · <i>u</i> = <i>p</i> + <i>r</i>");
    splitText = addText(QString());
    section->addWidget(new splitSketch(section->parentWidget()));
    addText(tr("The first row gives the displacements:"));
    freeFormula = addFormula(QString());
    freeRows = addMatrix();
    addText(tr("The second row gives the reactions. <i>p<sub>s</sub></i> are the loads that act directly on the supports:"));
    supportFormula = addFormula(QString());
    supportRows = addMatrix();

    addBeamTitle(tr("11&emsp;End displacements and forces of beam %1"), always);
    addText(tr("The displacements of the beam ends follow from the solution <i>u</i>, with the matrix <i>A</i> from section 4:"));
    addFormula("<i>v</i> = <i>A</i> · <i>u</i>");
    endText = addText(QString());
    endFormula = addFormula(QString());
    forces = addMatrix();

    addBeamTitle(tr("12&emsp;Internal forces and deformation of beam %1"), always);
    integralText = addText(QString());
    integrals = addFormula(QString());
    addText(tr("With the values of this beam:"));
    polynoms = addFormula(QString());
    polynoms->setTextInteractionFlags(Qt::TextSelectableByMouse);
}

QLabel *calculationView::newText(const QString &html)
{
    QLabel *t = new paragraph(html, section->parentWidget());
    t->setTextFormat(Qt::RichText);
    t->setWordWrap(true);
    return t;
}

QLabel *calculationView::addText(const QString &html)
{
    QLabel *t = newText(html);
    section->addWidget(t);
    return t;
}

void calculationView::addBeamTitle(const QString &text, const dependence &onCombination)
{
    beamBoxes.append(addTitle(text, beamNumbers, onCombination));
    connect(beamBoxes.last(), &QComboBox::activated, this, &calculationView::selectBeam);
}

QComboBox *calculationView::addTitle(const QString &text, QStringListModel *choices, const dependence &onCombination)
{
    QComboBox *box = nullptr;
    QHBoxLayout *row = new QHBoxLayout();
    row->setContentsMargins(0, 3 * section->spacing(), 0, 0);
    row->setSpacing(6);
    section->addLayout(row);
    const QFont f = pageTitle::titleFont(font());
    const auto addBox = [&](QStringListModel *model)
    {
        QComboBox *b = new titleBox(f, section->parentWidget());
        b->setModel(model);
        row->addWidget(b);
        return b;
    };
    const auto addPart = [&](const QString &html)
    {
        QLabel *t = newText(html);
        t->setFont(f);
        t->setWordWrap(false);
        row->addWidget(t);
        return t;
    };

    const QStringList parts = text.split("%1");
    for(int i = 0; i < parts.size(); i++)
    {
        if(i > 0)
            box = addBox(choices);
        addPart(parts.at(i).trimmed());
    }
    if(onCombination != never)
    {
        dashes.append(addPart("–"));
        combinationBoxes.append(addBox(combinationNames));
        dependences.append(onCombination);
        connect(combinationBoxes.last(), &QComboBox::activated, this, &calculationView::selectCombination);
    }
    row->addStretch();
    return box;
}

QLabel *calculationView::addFormula(const QString &html)
{
    QLabel *t = addText(html);
    QFont f = t->font();
    f.setPointSizeF(f.pointSizeF() * 1.2);
    t->setFont(f);
    t->setContentsMargins(indent, 4, 0, 4);
    return t;
}

matrixView *calculationView::addMatrix(QLabel *factor)
{
    matrixView *m = new matrixView(section->parentWidget());
    QHBoxLayout *row = new QHBoxLayout();
    section->addLayout(row);
    row->addWidget(m, 1000); // only as wide as its columns
    if(factor)
    {
        factor->setWordWrap(false);
        row->addWidget(factor);
    }
    row->addStretch(1);
    connect(m, &matrixView::picked, this, &calculationView::select);
    connect(m, &matrixView::pointed, this, &calculationView::point);
    return m;
}

void calculationView::showEvent(QShowEvent *e)
{
    QWidget::showEvent(e);
    refresh();
}

void calculationView::hideEvent(QHideEvent *e)
{
    QWidget::hideEvent(e);
    emit pointed({}); // the tooltip hides itself
}

// without an element at the mouse, what makes the structure unstable is seen
void calculationView::point(const calculationMarks &marks, const QString &text)
{
    tooltip->showText(text);
    emit pointed(marks.dofs().isEmpty() && marks.beams.isEmpty() ? movable : marks);
}

// the structure is just being changed. The new results can be there before
void calculationView::refreshLater()
{
    movable = {};
    point({}, QString());
    if(isRefreshing)
        return;
    isRefreshing = true;
    QMetaObject::invokeMethod(this, &calculationView::refresh, Qt::QueuedConnection);
}

static void showChoice(QComboBox *box, QStringListModel *model, const QStringList &names, const int &current)
{
    if(model->stringList() != names)
        model->setStringList(names);
    box->setCurrentIndex(current);
    box->updateGeometry(); // as wide as its text
}

void calculationView::refresh()
{
    isRefreshing = false;
    if(!isVisible())
        return;
    if(!steps->widget())
        build();
    dofs = tw->dofs(&free_n);
    combination = qBound(0, combination, qMax(0, tw->combination_n() - 1));
    chooseMarked();
    showDofs();
    showStability();

    const bool hasSteps = tw->hasSteps() && tw->beam_n() > 0, calculated = hasSteps && tw->result(combination);
    hint->setVisible(!calculated);
    if(hasSteps)
    {
        QStringList numbers, names, combinations;
        bool hasWeight = false;
        for(int i = 0; i < tw->beam_n(); i++)
            numbers << QString("#%1").arg(i);
        for(int i = 0; i < tw->load_n(); i++)
            names << tr("load #%1").arg(i);
        for(int i = 0; i < tw->combination_n(); i++)
        {
            combinations << tw->combination(i).name();
            hasWeight |= tw->combination(i).facOfLoadSet(LoadSet::gravity) != 0;
        }
        if(hasWeight)
            for(const QString &beam : numbers)
                names << tr("the weight of beam %1").arg(beam);
        load = qBound(0, load, qMax(0, int(names.size()) - 1));
        for(QComboBox *box : beamBoxes)
            showChoice(box, beamNumbers, numbers, beam);
        showChoice(loadBox, loadNames, names, load);
        for(QComboBox *box : combinationBoxes)
            showChoice(box, combinationNames, combinations, combination);
        // in second-order theory the normal force of the beam changes the moments of its distributed loads
        const bool loadDepends = !names.isEmpty() && tw->loadsAndWeight().at(load).isDistributed();
        for(int i = 0; i < dependences.size(); i++)
        {
            const dependence d = dependences.at(i);
            const bool depends = tw->combination_n() > 0 && (d == always || (tw->isSecondOrder() && (d != ofLoad || loadDepends)));
            combinationBoxes.at(i)->setVisible(depends);
            dashes.at(i)->setVisible(depends);
        }

        showStiffness();
        showGlobal();
        showLoad();
        showLoadVector();
    }
    if(calculated)
    {
        showVectors();
        integralText->setText(tw->steps(combination).normalForce(beam) == 0 ? tr("The end forces and displacements from section 11 are the values at the left end. "
                                                                                 "The sign of the forces changes, because an internal force at the left end is positive in the opposite direction. "
                                                                                 "From there, the loads and the internal forces are integrated along the beam, from 0 to <i>x</i>:")
                                                                            : tr("The normal force <i>N</i><sub>I</sub> from section 3 acts on the displaced beam, so the moment depends on the deflection. "
                                                                                 "That gives a differential equation for <i>M</i>. The end forces and displacements from section 11 are known. "
                                                                                 "<i>Q</i> is perpendicular to the displaced beam, but the forces from section 11 to the undisplaced one, so they differ by <i>N</i><sub>I</sub> · <i>φ</i>:"));
        integrals->setText(integralFormulas());
        polynoms->setText(functions());
    }
    stepsPart->setVisible(hasSteps);
    resultPart->setVisible(calculated);
    // the parts would move to their places one after the other
    stepsPart->layout()->activate();
    resultPart->layout()->activate();
    steps->widget()->layout()->activate();
}

// the first selected beam and load are shown. In K it is marked, or the selected nodes if there is no beam
void calculationView::chooseMarked()
{
    int selected = 0;
    while(selected < tw->beam_n() && !tw->beam(selected).isSelected())
        selected++;
    if(selected < tw->beam_n())
        beam = selected;
    else if(beam >= tw->beam_n())
        beam = 0;

    for(int i = tw->load_n() - 1; i >= 0; i--)
        if(tw->load(i).isSelected())
            load = i;

    marked.clear();
    if(selected == tw->beam_n())
        for(int i = 0; i < int(dofs.size()); i++)
            if(dofs[i].node >= 0 && tw->node(dofs[i].node).isSelected())
                marked.append(i);
    if(!marked.isEmpty() || tw->beam_n() == 0)
        return;
    const Beam &b = tw->beam(beam);
    for(int i = 0; i < int(dofs.size()); i++)
        if(dofs[i].beam == beam || (dofs[i].beam < 0 && (dofs[i].node == b.leftNodeI() || dofs[i].node == b.rightNodeI())))
            marked.append(i);
}

void calculationView::selectBeam(const int &i)
{
    select({.beams = {i}});
}

void calculationView::selectLoad(const int &i)
{
    load = i;
    if(i >= tw->load_n())
        return selectBeam(i - tw->load_n()); // its weight
    tw->deselectAll();
    tw->selectLoad(i, true);
}

void calculationView::selectCombination(const int &i)
{
    combination = i;
    refresh();
}

void calculationView::select(const calculationMarks &marks)
{
    {
        const QSignalBlocker blocker(tw); // one signal for all of them, everything is drawn again
        tw->deselectAll();
        for(const int &b : marks.beams)
            tw->selectBeam(b, true);
        if(marks.beams.isEmpty())
        {
            for(const Dof &d : marks.dofs())
            {
                if(d.beam < 0)
                    tw->selectNode(d.node, true);
                else
                    tw->selectBeam(d.beam, true);
            }
        }
    }
    tw->emitSelectionChanged();
}

/**************
 *  matrices  *
 **************/

// one consistent system, so the numbers can be multiplied with each other: N or kN, m and rad
static Unit forceUnit()
{
    return unitSettings::instance().force();
}
static Unit unit(const Dof &d, const bool &force)
{
    const bool turns = d.direction % 3 == 2;
    if(!force)
        return {turns ? "rad" : "m"};
    return turns ? forceUnit().with("m") : forceUnit();
}

static QString equation(const QString &name, const double &value, const Unit &unit)
{
    return name + " = " + notebook::number(value * unit.factor) + " " + unit.name;
}

// an element of a stiffness matrix, it already has the unit
static QString stiffnessText(const matrix &m, const int &row, const int &column)
{
    return calculationView::tr("%1, if %2 = 1 %3 and all others are 0")
        .arg(equation(m.rows.at(row).name, m.value(row, column), {unit(m.rows.at(row).dofs.first(), true).name}),
             m.columns.at(column).name, unit(m.columns.at(column).dofs.first(), false).name);
}

// an element of a transformation
static QString partText(const matrix &m, const int &row, const int &column)
{
    return calculationView::tr("part of %1 in %2: %3")
        .arg(m.columns.at(column).name, m.rows.at(row).name, notebook::number(m.value(row, column)));
}

QList<matrix::line> calculationView::beamLines(const bool &force, const int &beam) const
{
    QList<matrix::line> lines;
    for(int i = 0; i < 6; i++)
    {
        const Dof d = {-1, beam, i};
        lines.append({notebook::symbol(d.symbol(force), d.index(force)), {d}, false, false, force});
    }
    return lines;
}

matrix::line calculationView::globalLine(const int &i, const bool &force) const
{
    const Dof &d = dofs[i];
    const QString index = d.index(force) + (d.beam < 0 ? QString() : QString(",%1").arg(d.beam));
    return {notebook::symbol(d.symbol(force), index), {d}, false, i >= free_n, force};
}

// all of them, the selection is marked
QList<matrix::line> calculationView::globalLines(const bool &force) const
{
    QList<matrix::line> lines;
    for(int i = 0; i < int(dofs.size()); i++)
        lines.append(globalLine(i, force));
    for(const int &i : marked)
        lines[i].marked = true;
    return lines;
}

static QString symbols(QString s)
{
    const QPair<QString, QString> letters[] = {{"a·", notebook::symbol("a") + "·"},
                                               {"b·", notebook::symbol("b") + "·"},
                                               {"c·", notebook::symbol("c") + "·"},
                                               {"d·", notebook::symbol("d") + "·"},
                                               {"2c", "2" + notebook::symbol("c")},
                                               {"m1", notebook::symbol("m", "1")},
                                               {"m2", notebook::symbol("m", "2")},
                                               {"EA", notebook::symbol("EA")},
                                               {"EI", notebook::symbol("EI")},
                                               {"αT", notebook::symbol("α", "T")},
                                               {"ΔT", "Δ" + notebook::symbol("T")},
                                               {"qx", notebook::symbol("q", "x")},
                                               {"qz", notebook::symbol("q", "z")},
                                               {"l", notebook::symbol("l")},
                                               {"dT", "d" + notebook::symbol("T")},
                                               {"dz", "d" + notebook::symbol("z")}};
    for(const auto &l : letters)
        s.replace(l.first, l.second);
    return s;
}

// as in Solver::localStiffness()
static QString stiffnessSymbol(const int &row, const int &column, const bool &withNormalForce)
{
    static const char *const rows[6][6] = {
        {"EA|l", "0", "0", "−EA|l", "0", "0"},
        {"0", "12EI|l³", "−6EI|l²", "0", "−12EI|l³", "−6EI|l²"},
        {"0", "−6EI|l²", "4EI|l", "0", "6EI|l²", "2EI|l"},
        {"−EA|l", "0", "0", "EA|l", "0", "0"},
        {"0", "−12EI|l³", "6EI|l²", "0", "12EI|l³", "6EI|l²"},
        {"0", "−6EI|l²", "2EI|l", "0", "6EI|l²", "4EI|l"}};
    QString s = rows[row][column];
    if(withNormalForce) // see factorFormulas()
        s.replace("12EI", "d·EI").replace("6EI", "c·EI").replace("4EI", "a·EI").replace("2EI", "b·EI");
    return symbols(s);
}

// a power of 1000, so that the biggest element has at least two digits. Returns the text behind the matrix
static QString takeOutFactor(matrix *m, const double &biggest)
{
    if(biggest <= 0) // nothing has a stiffness
        return QString();
    const int exponent = 3 * int(floor((log10(biggest) - 1) / 3));
    m->factor = pow(10, exponent);
    return exponent == 0 ? QString() : "× " + notebook::power(exponent);
}

static void showStiffnessMatrix(matrixView *view, QLabel *factor, matrix m, const double &biggest)
{
    m.stiffness = true;
    factor->setText(takeOutFactor(&m, biggest * forceUnit().factor));
    view->setMatrix(m);
    factor->setContentsMargins(0, view->horizontalHeader()->sizeHint().height(), 0, 0); // the middle of the brackets
}

// a table of rows of K, -1 if there is none
matrix calculationView::dofTable(const QList<std::vector<int>> &elements) const
{
    matrix m;
    m.value = [elements](int i, int j)
    { return elements.at(i)[j] + 1; };
    m.text = [elements](int i, int j)
    { return elements.at(i)[j] < 0 ? QString() : QString::number(elements.at(i)[j] + 1); };
    m.dof = [this, elements](int i, int j)
    { return elements.at(i)[j] < 0 ? nullptr : &dofs[elements.at(i)[j]]; };
    m.lockedElement = [this, elements](int i, int j)
    { return elements.at(i)[j] >= free_n; };
    m.explanation = [this, elements](int i, int j)
    {
        const int at = elements.at(i)[j];
        if(at < 0)
            return tr("No hinge: the beam moves with its node.");
        return (at < free_n ? tr("%1 is free: row and column %2 of the global matrix") : tr("%1 is locked by the support: row and column %2 of the global matrix"))
            .arg(globalLine(at, false).name)
            .arg(at + 1);
    };
    return m;
}

void calculationView::showDofs()
{
    std::vector<int> ofNodes(3 * tw->node_n()), ofHinges(6 * tw->beam_n(), -1);
    for(int i = 0; i < int(dofs.size()); i++)
    {
        const Dof &d = dofs[i];
        if(d.beam < 0)
            ofNodes[3 * d.node + d.direction] = i;
        else
            ofHinges[6 * d.beam + d.direction] = i;
    }

    // the nodes, and the beam ends with a hinge
    QList<matrix::line> rows;
    QList<std::vector<int>> elements;
    const auto addRow = [&](const QString &name, const int *first)
    {
        const std::vector<int> row(first, first + 3);
        rows.append({name, {}, std::any_of(row.begin(), row.end(), [this](int i)
                                           { return marked.contains(i); })});
        elements.append(row);
    };
    for(int i = 0; i < tw->node_n(); i++)
        addRow(tr("node %1").arg(i), &ofNodes[3 * i]);
    for(int i = 0; i < 2 * tw->beam_n(); i++)
    {
        const int *end = &ofHinges[3 * i];
        if(std::any_of(end, end + 3, [](int at)
                       { return at >= 0; }))
            addRow((i % 2 == 0 ? tr("beam %1, left") : tr("beam %1, right")).arg(i / 2), end);
    }
    matrix m = dofTable(elements);
    m.rows = rows;
    for(int d = 0; d < 3; d++)
        m.columns.append({notebook::symbol(Dof{-1, -1, d}.symbol()), {{-1, -1, d}}, true}); // for the color
    dofNumbers->setMatrix(m);

    // the ends of all beams
    rows.clear();
    elements.clear();
    for(int i = 0; i < tw->beam_n(); i++)
    {
        const Beam &b = tw->beam(i);
        std::vector<int> row;
        for(int j = 0; j < 6; j++)
        {
            const int hinge = ofHinges[6 * i + j];
            row.push_back(hinge >= 0 ? hinge : ofNodes[3 * (j < 3 ? b.leftNodeI() : b.rightNodeI()) + j % 3]);
        }
        rows.append({tr("beam %1: node %2 → %3").arg(i).arg(b.leftNodeI()).arg(b.rightNodeI()), {}, i == beam});
        elements.append(row);
    }
    m = dofTable(elements);
    m.rows = rows;
    m.columns = beamLines(false, beam);
    for(matrix::line &c : m.columns)
        c.marked = true;
    m.beams = [](int i, int)
    { return QList<int>({i}); };
    m.explanation = [m](int i, int j)
    { return tr("%1 of beam %2: %3").arg(m.columns.at(j).name).arg(i).arg(m.explanation(i, j)); };
    beamEnds->setMatrix(m);

    const int nodes = 3 * tw->node_n(), all = dofs.size();
    dofCount->setText(tr("3 · %1 nodes + %2 hinges = %3 = %4 free + %5 locked")
                          .arg(tw->node_n())
                          .arg(all - nodes)
                          .arg(all)
                          .arg(free_n)
                          .arg(all - free_n));
}

void calculationView::showStability()
{
    const int n = tw->indeterminacy();
    balance->setText(tr("<i>n</i> = %1 reactions + 3 · %2 beams − 3 · %3 nodes − %4 hinges = %5")
                         .arg(tw->reaction_n())
                         .arg(tw->beam_n())
                         .arg(tw->node_n())
                         .arg(tw->hinge_n())
                         .arg(QString::number(n).replace("-", "−")));

    const int i = tw->steps(combination).movable;
    movable = {};
    if(i >= 0)
        movable = {.displacements = {dofs[i]}, .unstable = true};
    point({}, QString());

    const QString text = n < 0 ? tr("<b><i>n</i> &lt; 0: unstable.</b> There are not enough supports or beams, or too many hinges.") : n == 0 ? tr("<b><i>n</i> = 0: statically determinate</b>, if it is stable. "
                                                                                                                                                   "The forces follow from the equilibrium alone, without the displacements. They do not depend on the stiffness of the beams.")
                                                                                                                                              : tr("<b><i>n</i> = %1: statically indeterminate to degree %1</b>, if it is stable. "
                                                                                                                                                   "The equilibrium alone is not enough: the forces also depend on the stiffness of the beams.")
                                                                                                                                                    .arg(n);
    const QString proof = tr("The count alone is not enough: the supports and beams can be in places such that some degrees of freedom are not supported. "
                             "The structure is only stable if the determinant of the global stiffness matrix, without the locked rows and columns, is not 0. "
                             "Otherwise at least one degree of freedom can move without any force.");
    QString result;
    if(i >= 0)
        result = tr("<b>Unstable:</b> the determinant is 0. For example %1 (row %2) can move, see the arrow in the structure.").arg(globalLine(i, false).name).arg(i + 1);
    else if(tw->result(combination))
        result = tr("<b>Stable:</b> the determinant is not 0.");
    if(n >= 0 && i < 0 && tw->isSecondOrder())
        result += (result.isEmpty() ? "" : "<br>") + bucklingText();
    stability->setText(text + (n < 0 ? QString() : "<br>" + proof) + (result.isEmpty() ? QString() : "<br>" + result));

    hint->setText(n < 0 || i >= 0 || tw->buckles() ? tr("The next steps need a stable structure.")
                                                   : tr("Calculate the structure to see the next steps."));
}

QString calculationView::bucklingText() const
{
    if(!tw->buckles() && !tw->result(combination))
        return QString();
    if(!std::isfinite(tw->alphaCr()))
        return tr("Compression makes the beams softer. The structure does not even buckle with %1 times the loads.").arg(Steps::maxAlphaCr);
    const QString text = tr("Compression makes the beams softer. ") +
                         tr("With <i>α</i><sub>cr</sub> = %1 times the loads the structure buckles, this is the critical load factor").arg(notebook::number(tw->alphaCr())) +
                         (tw->combination_n() > 0 ? " " + tr("(combination \"%1\").").arg(tw->combination(tw->criticalCombination()).name().toHtmlEscaped()) : ".");
    return tw->buckles() ? text + " " + tr("<b><i>α</i><sub>cr</sub> ≤ 1: unstable.</b>") : text;
}

// with a small ε, terms divided by this power of it almost cancel out
static int lostDigits(const double &epsilon, const int &power)
{
    return qMax(0, int(ceil(2 - power * log10(epsilon))));
}

// the normal force of first-order theory
static QString normalForceText(const Beam &b, const double &N)
{
    const double epsilon = b.l() * sqrt(fabs(N) / (b.E() * b.I()));
    const QString used = notebook::number(SecondOrderBeam(b, N).eps);
    return equation(notebook::symbol("N", "I"), N, forceUnit()) + ", &nbsp; <i>ε</i> = <i>l</i> · √(|" + notebook::symbol("N", "I") + "|/<i>EI</i>) = " +
           (notebook::number(epsilon) == used ? notebook::number(epsilon, lostDigits(epsilon, 4)) // for w in section 12
                                              : notebook::number(epsilon) + ", " + calculationView::tr("calculated with %1 to avoid numerical errors").arg(used));
}

// the factors in the stiffness matrix, 4, 2, 6 and 12 without a normal force
static QString factorFormulas(const Beam &b, const double &N)
{
    const SecondOrderBeam bending(b, N);
    const auto line = [](const QString &name, const QString &formula, const double &value, const int &moreDigits = 0)
    { return "<i>" + name + "</i> = " + formula + " = " + notebook::number(value, moreDigits); };
    const int moreDigits = lostDigits(bending.eps, 2); // for a - 2b in section 8
    const QString sine = N < 0 ? "sin <i>ε</i>" : "sinh <i>ε</i>", cosine = N < 0 ? "cos <i>ε</i>" : "cosh <i>ε</i>";
    return QStringList({normalForceText(b, N),
                        "<i>D</i> = 2 · (1 − " + cosine + ") " + (N < 0 ? "−" : "+") + " <i>ε</i> · " + sine,
                        line("a", "<i>ε</i> · (" + (N < 0 ? sine + " − <i>ε</i> · " + cosine : "<i>ε</i> · " + cosine + " − " + sine) + ") / <i>D</i>", bending.factor33, moreDigits),
                        line("b", "<i>ε</i> · (" + (N < 0 ? "<i>ε</i> − " + sine : sine + " − <i>ε</i>") + ") / <i>D</i>", bending.factor36, moreDigits),
                        line("c", "<i>a</i> + <i>b</i>", bending.factor23),
                        line("d", QString("2<i>c</i> ") + (N < 0 ? "−" : "+") + " <i>ε</i><sup>2</sup>", bending.factor22)})
        .join("<br>");
}

void calculationView::showStiffness()
{
    const BeamSteps e = tw->steps(combination).beams[beam];
    const Beam &b = tw->beam(beam);
    const double N = tw->steps(combination).normalForce(beam);
    const bool isSecondOrder = !tw->steps(combination).axial.empty();
    sketch->setDeformed(isSecondOrder);
    normalForce->setVisible(isSecondOrder);
    normalForce->setText(tr("In second-order theory the equilibrium is the one of the displaced structure. There the normal force also acts across the beam: "
                            "compression makes the beam softer, tension makes it stiffer. The normal forces have to be known for that. "
                            "They are taken from a calculation with first-order theory, as the mean value of each beam.") +
                         " " + (N != 0 ? tr("This changes the factors 4, 2, 6 and 12 of the stiffness matrix to <i>a</i>, <i>b</i>, <i>c</i> and <i>d</i>:") : tr("This beam has none, so its stiffness stays the same.")));
    stiffnessFactors->setVisible(N != 0);
    stiffnessFactors->setText(N != 0 ? factorFormulas(b, N) : QString());

    matrix m;
    m.beams = [beam = beam](int, int)
    { return QList<int>({beam}); };
    m.rows = beamLines(true, beam);
    m.columns = beamLines(false, beam);
    m.value = [e](int i, int j)
    { return e.k[i][j] * forceUnit().factor; };
    m.explanation = [m](int i, int j)
    { return stiffnessText(m, i, j); };
    m.textLines = 2;
    m.text = [N](int i, int j)
    { return stiffnessSymbol(i, j, N != 0); };
    m.stiffness = true;
    kSymbols->setMatrix(m);
    m.stiffness = false;
    m.textLines = 1;
    m.text = {};
    showStiffnessMatrix(k, kFactor, m, qMax(e.k[0][0], qMax(e.k[1][1], e.k[2][2])));

    given->setText(QStringList({equation("<i>l</i>", b.l(), {"m"}),
                                "<i>α</i> = " + notebook::number(b.angle() * ANGLEPREFIX) + "°",
                                equation("<i>EA</i>", b.E() * b.A(), forceUnit()),
                                equation("<i>EI</i>", b.E() * b.I(), forceUnit().with("m²"))})
                       .join(", &nbsp; ") +
                   "<br>" + tr("All matrices are in %1, m and rad.").arg(forceUnit().name));

    // the equations of v = A * u
    QStringList equations;
    QList<int> springsAt;
    for(int j = 0; j < 6; j++)
    {
        const matrix::line &end = k->get().columns.at(j);
        const QString own = b.joint(j) ? globalLine(e.dof[6 + j], false).name : QString();
        equations << end.name + " = " + (b.joint(j) ? own + " &nbsp; " + tr("(hinge)") : j % 3 == 2 ? ofNode(j, false)
                                                                                                    : ofNode(j, true) + " = " + ofNode(j, false));
        if(b.joint(j) && b.spring(j) != 0)
            springsAt << j;
    }
    movement->setText(equations.join("<br>"));

    QString text = tr("The stiffness matrix <i>k</i> from section 3 is transformed with the matrix <i>A</i> from section 4. "
                      "The result has one row and one column for every degree of freedom of the structure, the ones that are 0 are left out again. The gray rows and columns are locked by a support.");
    if(std::any_of(e.dof + 6, e.dof + 12, [](int at)
                   { return at >= 0; }))
        text += " " + tr("At a hinge the end of the beam has its own degree of freedom, so it does not transfer this force to the node.");
    if(!springsAt.isEmpty())
        text += " " + tr("Only a spring does, see section 6.");
    transformed->setText(text);

    // the DOFs that move the beam: the ones of a node do not at a hinge
    QList<int> used;
    m.columns.clear();
    for(int a = 0; a < 12; a++)
    {
        if(e.dof[a] < 0 || std::all_of(e.A, e.A + 6, [a](const double *row)
                                       { return withoutNoise(row[a], 1) == 0; }))
            continue;
        used.append(a);
        m.columns.append(globalLine(e.dof[a], false));
    }
    m.rows = beamLines(false, beam);
    m.value = [e, used](int i, int j)
    { return withoutNoise(e.A[i][used.at(j)], 1); };
    m.explanation = [m](int i, int j)
    { return partText(m, i, j); };
    A->setMatrix(m);

    m.rows.clear();
    for(const int &a : used)
        m.rows.append(globalLine(e.dof[a], true));
    m.value = [e, used](int i, int j)
    {
        const int a = used.at(i), b = used.at(j);
        return withoutNoise(e.Ke[a][b], sqrt(e.Ke[a][a] * e.Ke[b][b])) * forceUnit().factor;
    };
    m.explanation = [m](int i, int j)
    { return stiffnessText(m, i, j); };
    double biggest = 0;
    for(const int &a : used)
        biggest = qMax(biggest, e.Ke[a][a]);
    showStiffnessMatrix(Ke, KeFactor, m, biggest);

    const bool moves = hingeMoves(beam), show = moves || !springsAt.isEmpty();
    noSprings->setVisible(!show);
    for(QWidget *w : springParts)
        w->setVisible(!springsAt.isEmpty());
    for(QWidget *w : movedHinge)
        w->setVisible(moves);
    KsFactor->setVisible(show);
    Ks->setVisible(show);
    if(show)
        showHinges(springsAt);
}

// both sides of every spring: the node and the end of the beam
void calculationView::showHinges(const QList<int> &springsAt)
{
    const BeamSteps &e = tw->steps(combination).beams[beam];
    const Beam &b = tw->beam(beam);
    matrix m;
    m.beams = [beam = beam](int, int)
    { return QList<int>({beam}); };
    QStringList values, names;
    for(const int &j : springsAt)
    {
        const Dof d = {-1, beam, j};
        names << notebook::symbol("c", d.symbol(true) + d.index());
        values << equation(names.last(), b.spring(j), unit(d, true).with("/" + unit(d, false).name));
        for(const QString &side : {tr("node"), tr("end")})
        {
            m.rows.append({notebook::symbol(d.symbol(true), d.index() + "," + side), {d}, false, false, true});
            m.columns.append({notebook::symbol(d.symbol(), d.index() + "," + side), {d}});
        }
    }
    springValues->setText(values.join(", &nbsp; "));

    m.value = [b, springsAt](int i, int j)
    { return i / 2 != j / 2 ? 0 : (i == j ? 1 : -1) * b.spring(springsAt.at(i / 2)) * forceUnit().factor; };
    m.text = [names](int i, int j)
    { return i / 2 != j / 2 ? "0" : (i == j ? "" : "−") + names.at(i / 2); };
    m.explanation = [m](int i, int j)
    { return stiffnessText(m, i, j); };
    ks->setMatrix(m);
    m.text = {};

    // only the DOFs that the hinges connect
    double biggest = 0;
    for(const auto &row : e.Ks)
        for(const double &value : row)
            biggest = qMax(biggest, fabs(value));
    QList<int> used;
    QList<matrix::line> forces;
    m.rows = m.columns;
    m.columns.clear();
    for(int a = 0; a < 12; a++)
    {
        if(std::all_of(e.Ks[a], e.Ks[a] + 12, [biggest](double value)
                       { return withoutNoise(value, biggest) == 0; }))
            continue;
        used.append(a);
        forces.append(globalLine(e.dof[a], true));
        m.columns.append(globalLine(e.dof[a], false));
    }
    m.value = [e, b, used, springsAt](int i, int j)
    {
        const int end = springsAt.at(i / 2), a = used.at(j);
        if(i % 2 == 1)
            return a == 6 + end ? 1. : 0.;
        if(a >= 6 || (a % 3 == 2) != (end % 3 == 2)) // a rotation does not move the node
            return 0.;
        return withoutNoise(-e.Ks[6 + end][a] / b.spring(end), 1); // Ks has the factors of the node
    };
    m.explanation = [m](int i, int j)
    { return partText(m, i, j); };
    As->setMatrix(m);

    m.rows = forces;
    m.value = [e, used, biggest](int i, int j)
    { return withoutNoise(e.Ks[used.at(i)][used.at(j)], biggest) * forceUnit().factor; };
    m.explanation = [m](int i, int j)
    { return stiffnessText(m, i, j); };
    showStiffnessMatrix(Ks, KsFactor, m, biggest);
}

// a displacement of the beam end from the ones of the node
QString calculationView::ofNode(const int &direction, const bool &withAngle) const
{
    const Beam &b = tw->beam(beam);
    const int node = direction < 3 ? b.leftNodeI() : b.rightNodeI();
    const Node &n = tw->node(node);
    const auto name = [&](int d)
    { return notebook::symbol(Dof{node, -1, d}.symbol(), QString::number(node)); };
    if(direction % 3 == 2)
        return name(2);

    const double ofBeam = b.angle(), ofNode = n.hasSupport() ? n.angle() : 0;
    const bool along = direction % 3 == 0;
    if(withAngle)
    {
        const QString angle = "(" + notebook::number(ofBeam * ANGLEPREFIX) + "° − " +
                              (ofNode < 0 ? "(" + notebook::number(ofNode * ANGLEPREFIX) + "°)" : notebook::number(ofNode * ANGLEPREFIX) + "°") + ")";
        return (along ? "cos" : "−sin") + angle + " · " + name(0) + " + " + (along ? "sin" : "cos") + angle + " · " + name(1);
    }
    const double c = withoutNoise(cos(ofBeam - ofNode), 1), s = withoutNoise(sin(ofBeam - ofNode), 1);
    const double first = along ? c : -s, second = along ? s : c;
    return notebook::number(first == 0 ? 0 : first) + " · " + name(0) + (second < 0 ? " − " : " + ") + notebook::number(fabs(second)) + " · " + name(1);
}

// the beams with both DOFs
QList<int> calculationView::beamsAt(const int &row, const int &column) const
{
    QList<int> found;
    for(int i = 0; i < tw->beam_n(); i++)
    {
        const auto &dof = tw->steps(combination).beams[i].dof;
        if(std::count(dof, dof + 12, row) && std::count(dof, dof + 12, column))
            found.append(i);
    }
    return found;
}

void calculationView::showGlobal()
{
    const Steps &s = tw->steps(combination);
    matrix m;
    m.rows = globalLines(true);
    m.columns = globalLines(false);
    m.value = [this](int i, int j)
    { return tw->steps(combination).K[i].value(j) * forceUnit().factor; };
    m.beams = [this](int i, int j)
    { return beamsAt(i, j); };
    m.explanation = [this, m](int i, int j)
    {
        QStringList parts;
        for(const int &b : beamsAt(i, j))
            parts << tr("beam #%1").arg(b);
        const Dof &d = tw->steps(combination).dofs[i];
        if(i == j && d.node >= 0 && tw->node(d.node).hasSupport() && tw->node(d.node).support().c(d.direction) != 0)
            parts << tr("the spring of support #%1").arg(d.node);
        return stiffnessText(m, i, j) + "<br>" +
               (parts.isEmpty() ? tr("No beam connects them.") : tr("From %1.").arg(parts.join(", ")));
    };
    double biggest = 0;
    for(int i = 0; i < int(s.K.size()); i++)
        biggest = qMax(biggest, s.K[i].value(i));
    bool hinges = false, hasSupportSprings = false;
    for(int i = 0; i < tw->beam_n(); i++)
    {
        hinges |= hingeMoves(i);
        for(int j = 0; j < 6; j++)
            hinges |= tw->beam(i).joint(j) && tw->beam(i).spring(j) != 0;
    }
    for(int i = 0; i < tw->node_n(); i++)
        for(int j = 0; j < 3; j++)
            hasSupportSprings |= tw->node(i).hasSupport() && tw->node(i).support().c(j) != 0;
    KText->setText((hinges ? tr("The global stiffness matrix is the sum of the matrices of all beams and of their hinges.") : tr("The global stiffness matrix is the sum of the matrices of all beams.")) +
                   (hasSupportSprings ? " " + tr("Springs of supports are added on the diagonal.") : QString()));
    KFormula->setText("<i>K</i> = ∑ <i>K<sub>e</sub></i>" + QString(hinges ? " + ∑ <i>K<sub>s</sub></i>" : ""));
    showStiffnessMatrix(K, KFactor, m, biggest);

    const QString sign = tw->indeterminacy() < 0 || s.movable >= 0 ? tr("= 0: the structure is unstable") : tr("&gt; 0: the structure is stable");
    determinant->setText(tr("Without the locked rows and columns: %1").arg("<b>det <i>K<sub>ff</sub></i> " + sign + ".</b>"));
    determinant->setVisible(!tw->buckles());
}

struct vectorColumn
{
    QString name;
    bool force;
    std::vector<double> values;
};

static matrix vectors(const QList<vectorColumn> &columns, const QList<matrix::line> &rows)
{
    matrix m;
    m.vectors = true;
    m.rows = rows;
    QList<std::vector<double>> values;
    for(const vectorColumn &c : columns)
    {
        m.columns.append({c.name, {}, true});
        double size = 0;
        for(const double &v : c.values)
            size = qMax(size, fabs(v));
        std::vector<double> shown;
        for(const double &v : c.values)
            shown.push_back(withoutNoise(v, size) * (c.force ? forceUnit().factor : 1));
        values.append(shown);
    }
    m.value = [values](int i, int j)
    { return values.at(j)[i]; };
    m.explanation = [m, columns](int i, int j)
    {
        const Dof &d = m.rows.at(i).dofs.first();
        return equation(columns.at(j).name + "[" + m.rows.at(i).name + "]", m.value(i, j), {unit(d, columns.at(j).force).name});
    };
    return m;
}

// the opposite of Solver::clampedForces()
static QString loadSymbol(const int &row, const int &column, const bool &withNormalForce)
{
    static const char *const rows[6][5] = {
        {"qxl|2", "qxl|6", "qxl|3", "−EA·αT·ΔT", "0"},
        {"qzl|2", "3qzl|20", "7qzl|20", "0", "0"},
        {"−qzl²|12", "−qzl²|30", "−qzl²|20", "0", "−EI·αT·dT|dz"},
        {"qxl|2", "qxl|3", "qxl|6", "EA·αT·ΔT", "0"},
        {"qzl|2", "7qzl|20", "3qzl|20", "0", "0"},
        {"qzl²|12", "qzl²|20", "qzl²|30", "0", "EI·αT·dT|dz"}};
    // of the loads across the beam, m1 and m2 are in showLoad()
    static const char *const changed[6][3] = {
        {},
        {"qzl|2", "(1/6 + m1 − m2) · qzl", "(1/3 − m1 + m2) · qzl"},
        {"−qzl²|2c", "−m1 · qzl²", "−m2 · qzl²"},
        {},
        {"qzl|2", "(1/3 − m1 + m2) · qzl", "(1/6 + m1 − m2) · qzl"},
        {"qzl²|2c", "m2 · qzl²", "m1 · qzl²"}};
    return symbols(withNormalForce && column < 3 && row % 3 != 0 ? changed[row][column] : rows[row][column]);
}

// a normal force in a shear hinge causes a moment in second-order theory
bool calculationView::hingeMoves(const int &beam) const
{
    const Beam &b = tw->beam(beam);
    return tw->steps(combination).normalForce(beam) != 0 && (b.joint(Beam::Ql) || b.joint(Beam::Qr));
}

// as in Solver::Solver()
double calculationView::factorOf(const int &set) const
{
    if(tw->combination_n() == 0)
        return 1;
    return set == -1 ? 0 : tw->combination(combination).facOfLoadSet(set);
}

QList<int> calculationView::actingLoads() const
{
    const QList<Load> loads = tw->loadsAndWeight();
    QList<int> acting;
    for(int i = 0; i < loads.size(); i++)
        if(factorOf(loads.at(i).set()) != 0)
            acting << i;
    return acting;
}

// all the weight is one vector
QString calculationView::loadVectorName(const int &i, const QString &vector) const
{
    return notebook::symbol(vector, i < tw->load_n() ? QString("#%1").arg(i) : tr("weight"));
}

// the moments m * q * l² at the ends of a clamped beam
static QString loadFactorFormulas(const Beam &b, const double &N, const bool &isUniform)
{
    const SecondOrderBeam bending(b, N);
    QStringList lines = {normalForceText(b, N), "<i>c</i> = " + notebook::number(bending.factor23)};
    if(!isUniform)
    {
        const QString m1 = notebook::symbol("m", "1"), m2 = notebook::symbol("m", "2");
        lines << m1 + " = " + (N < 0 ? "(2<i>b</i> − <i>a</i>)" : "(<i>a</i> − 2<i>b</i>)") + " / (6<i>ε</i><sup>2</sup>) = " + notebook::number(bending.momentAtZero)
              << m2 + " = 1 / (2<i>c</i>) − " + m1 + " = " + notebook::number(bending.momentAtLoad);
    }
    return lines.join("<br>");
}

void calculationView::showLoad()
{
    const bool exists = loadNames->rowCount() > 0;
    const Load l = exists ? tw->loadsAndWeight().at(load) : Load(Load::nodeLoad, 0, 0, 0, 0);
    const bool betweenNodes = l.isOnBeam() && !l.isDouble();
    const bool isLoad = exists && !tw->steps(combination).loads[load].isEmpty();
    for(QWidget *w : QList<QWidget *>{loadBox, otherRows})
        w->setVisible(exists);
    for(QWidget *w : QList<QWidget *>{transfer, endLoads, turned, peFormula})
        w->setVisible(betweenNodes);
    const double N = betweenNodes ? tw->steps(combination).normalForce(l.at()) : 0;
    loadFactors->setVisible(N != 0 && l.isDistributed());
    nodeLoads->setVisible(isLoad);
    pushed->setVisible(isLoad && l.isDisplacement());
    moved->setVisible(exists && movesSupport(load));
    if(!exists)
        return givenLoad->setText(tr("There are no loads."));

    const Dof x = {l.at(), -1, 0}, phi = {l.at(), -1, 2}; // for the units
    const auto pair = [&](const QString &name, const QPointF &v, const QString &perLength)
    {
        const Unit u = unit(x, true).with(perLength);
        return equation(notebook::symbol(name, "x"), withoutNoise(v.x(), fabs(v.y())), u) + ", &nbsp; " +
               equation(notebook::symbol(name, "z"), withoutNoise(v.y(), fabs(v.x())), u);
    };
    const QString M = equation("<i>M</i>", l.M(), unit(phi, true));
    const QPointF P(l.Px(), l.Pz());
    const double angle = !l.isOnBeam() && tw->node(l.at()).hasSupport() ? tw->node(l.at()).angle() : 0; // of the support

    QString text;
    switch(l.typ())
    {
    case Load::nodeLoad:
        text = tr("A force on node %1: %2.").arg(l.at()).arg(pair("F", P, "")) + " " +
               (angle != 0 ? tr("The support is rotated by %1°, so the force is first turned into its coordinate system:").arg(notebook::number(angle * ANGLEPREFIX)) : tr("It acts directly on the degrees of freedom %1 and %2, so it goes into the load vector unchanged:").arg(notebook::symbol("u", QString::number(l.at())), notebook::symbol("w", QString::number(l.at()))));
        break;
    case Load::moment:
        text = tr("A moment on node %1: %2. It acts directly on the degree of freedom %3, so it goes into the load vector unchanged:")
                   .arg(l.at())
                   .arg(M, notebook::symbol(phi.symbol(), phi.index()));
        break;
    case Load::doubleLoadLeft:
    case Load::doubleLoadRight:
    case Load::doubleMomentLeft:
    case Load::doubleMomentRight:
        text = (l.has(Load::Phi) ? tr("A pair of opposite moments in the hinge at the %1 end of beam %2: %3. "
                                      "One acts on the node, the other one on the degree of freedom of the beam end:")
                                 : tr("A pair of opposite forces in the hinge at the %1 end of beam %2, in the coordinate system of the beam: %3. "
                                      "One acts on the node and is transformed into global coordinates, the other one acts on the degree of freedom of the beam end:"))
                   .arg(l.isLeft() ? tr("left") : tr("right"))
                   .arg(l.at())
                   .arg(l.has(Load::Phi) ? M : pair("F", P, ""));
        break;
    case Load::forcedDisplacement:
    case Load::forcedRotation:
        text = (l.has(Load::Phi) ? tr("The support of node %1 is rotated: %2.") : tr("The support of node %1 is displaced: %2."))
                   .arg(l.at())
                   .arg(l.has(Load::Phi) ? equation(notebook::symbol(phi.symbol()), l.M(), unit(phi, false)) : equation(notebook::symbol("u", "x"), l.Px(), unit(x, false)) + ", &nbsp; " + equation(notebook::symbol("u", "z"), l.Pz(), unit(x, false)));
        if(l.typ() == Load::forcedDisplacement && angle != 0)
            text += " " + tr("The support is rotated by %1°, so the displacement is first turned into its coordinate system.").arg(notebook::number(angle * ANGLEPREFIX));
        if(movesSupport(load))
            text += " " + (l.has(Load::Phi) ? tr("This is not a moment, but a known rotation of the node. It is used in section 10 to solve the equations:") : tr("This is not a force, but a known displacement of the node. It is used in section 10 to solve the equations:"));
        break;
    case Load::tempChange:
    case Load::tempDiffrence:
        text = (l.typ() == Load::tempChange ? tr("The temperature of beam %1 changes: %2") : tr("The temperature of beam %1 changes across its height: %2"))
                   .arg(l.at())
                   .arg(l.typ() == Load::tempChange ? equation("Δ" + notebook::symbol("T"), l.Px(), {"K"}) : equation("d" + notebook::symbol("T") + "/d" + notebook::symbol("z"), l.Pz(), {"K/m"}));
        break;
    default:
        text = (l.typ() == Load::uniformlyDistibutedLoad ? tr("A uniform load on beam %1, in the coordinate system of the beam: %2") : l.typ() == Load::increasingLinearLoad ? tr("A load on beam %1 that increases from 0 to <i>q</i>, in the coordinate system of the beam: %2")
                                                                                                                                                                             : tr("A load on beam %1 that decreases from <i>q</i> to 0, in the coordinate system of the beam: %2"))
                   .arg(l.at())
                   .arg(pair("q", loadAlongBeam(tw->beam(l.at()), l), "/m"));
    }
    givenLoad->setText(text);

    const Steps &steps = tw->steps(combination);
    const auto showRows = [&](matrixView *view, const QString &symbol, const bool &force, const QMap<int, double> &values, const int &firstRow)
    {
        double size = 0;
        for(const double &value : values)
            size = qMax(size, fabs(value));
        vectorColumn v = {loadVectorName(load, symbol), force, {}};
        QList<matrix::line> rows;
        for(const auto &[row, value] : values.asKeyValueRange())
        {
            if(row < firstRow || withoutNoise(value, size) == 0)
                continue;
            rows.append(globalLine(row, force));
            v.values.push_back(value);
        }
        view->setMatrix(vectors({v}, rows));
    };
    showRows(nodeLoads, "p", true, steps.loads[load], 0);
    showRows(moved, "u", false, steps.displacements[load], free_n);

    if(!betweenNodes)
        return;

    if(l.isDistributed())
    {
        const bool isUniform = l.typ() == Load::uniformlyDistibutedLoad;
        QStringList text = {tr("The load acts between the nodes, but the equations only have forces at the degrees of freedom. So it is replaced by forces <i>f</i> at the ends of the beam."),
                            isUniform ? tr("Half of the load goes to each end.") : tr("Along the beam, 1/3 of the load goes to the end where it is 0 and 2/3 to the other one.")};
        if(!isUniform && N == 0)
            text << tr("Across the beam it is 3/10 and 7/10, because the ends cannot rotate freely.");
        if(N == 0)
            text << tr("The part across the beam also gives a moment at both ends:");
        else
            text << tr("The part across the beam also gives a moment at both ends.")
                 << (isUniform ? QString() : tr("<i>m</i><sub>1</sub> belongs to the end where the load is 0, <i>m</i><sub>2</sub> to the other one, and their difference changes the forces."))
                 << tr("The normal force of beam #%1 changes the moments, <i>a</i>, <i>b</i> and <i>c</i> are its factors as in section 3:").arg(l.at());
        transfer->setText(text.join(" "));
        if(N != 0)
            loadFactors->setText(loadFactorFormulas(tw->beam(l.at()), N, isUniform));
    }
    else
        transfer->setText(l.typ() == Load::tempChange ? tr("A warmer beam expands and a colder one contracts, with the strain <i>α</i><sub>T</sub> · Δ<i>T</i> "
                                                           "(<i>α</i><sub>T</sub> is the coefficient of thermal expansion). "
                                                           "With fixed ends the strain is restrained, which results in the axial forces <i>f</i> on the nodes:")
                                                      : tr("The warmer side expands more than the colder one, which gives the beam the curvature <i>κ</i> = <i>α</i><sub>T</sub> · d<i>T</i>/d<i>z</i> "
                                                           "(<i>α</i><sub>T</sub> is the coefficient of thermal expansion). "
                                                           "With fixed ends the curvature is restrained, which results in the moments <i>f</i> on the nodes:"));

    std::vector<double> values;
    for(const double &s : steps.clamped[load])
        values.push_back(-s); // from the beam on the nodes
    const QList<matrix::line> ends = beamLines(true, l.at());
    matrix m = vectors({{notebook::symbol("f"), true, values}, {loadVectorName(load, "f"), true, values}}, ends);
    m.equation = true;
    m.textLines = 2;
    m.text = [N, value = m.value, kind = int(l.typ()) - int(Load::uniformlyDistibutedLoad)](int i, int j)
    { return j == 0 ? loadSymbol(i, kind, N != 0) : notebook::number(value(i, j)); };
    endLoads->setMatrix(m);
}

bool calculationView::movesSupport(const int &i) const
{
    const QMap<int, double> &rows = tw->steps(combination).displacements[i];
    return !rows.isEmpty() && rows.lastKey() >= free_n;
}

bool calculationView::supportsMove() const
{
    const QList<int> acting = actingLoads();
    return std::any_of(acting.begin(), acting.end(), [this](int i)
                       { return movesSupport(i); });
}

void calculationView::showLoadVector()
{
    sumText->setText(tw->combination_n() == 0 ? tr("The load vector of the structure is the sum of the vectors of all loads:") : tr("The load vector of the structure is the sum of the vectors of all loads, multiplied by their factors in the combination:"));
    sums->setText(showSum(loadVector, "p", tw->steps(combination).loads, 0));

    const bool move = supportsMove();
    for(QWidget *w : QList<QWidget *>{knownText, knownSums, known})
        w->setVisible(move);
    if(move)
        knownSums->setText(showSum(known, "u", tw->steps(combination).displacements, free_n));
}

QString calculationView::showSum(matrixView *view, const QString &symbol, const std::vector<QMap<int, double>> &ofLoads,
                                 const int &firstRow) const
{
    const QList<Load> loads = tw->loadsAndWeight();
    const bool force = symbol == "p";

    QList<vectorColumn> columns;
    QMap<int, QStringList> ofSet; // they have the same factor
    std::vector<double> sum(dofs.size() - firstRow, 0);
    for(const int &i : actingLoads())
    {
        if(ofLoads[i].isEmpty() || ofLoads[i].lastKey() < firstRow)
            continue;
        const QString name = loadVectorName(i, symbol);
        if(columns.isEmpty() || columns.last().name != name)
        {
            columns << vectorColumn{name, force, std::vector<double>(dofs.size() - firstRow, 0)};
            ofSet[loads.at(i).set()] << name;
        }
        for(const auto &[row, value] : ofLoads[i].asKeyValueRange())
        {
            if(row < firstRow)
                continue;
            columns.last().values[row - firstRow] += value;
            sum[row - firstRow] += factorOf(loads.at(i).set()) * value;
        }
    }

    QStringList parts;
    for(const auto &[set, vectors] : ofSet.asKeyValueRange())
    {
        if(tw->combination_n() == 0) // no factors
            parts << vectors;
        else
            parts << notebook::number(factorOf(set)) + " · " + (vectors.size() > 1 ? "(" + vectors.join(" + ") + ")" : vectors.first());
    }
    const QString name = notebook::symbol(symbol, force ? QString() : "s");
    columns << vectorColumn{name, force, sum};
    view->setMatrix(vectors(columns, globalLines(force).mid(firstRow)));
    return name + " = " + (parts.isEmpty() ? "0" : parts.join(" + "));
}

void calculationView::showVectors()
{
    const Result &r = *tw->result(combination);
    const bool move = supportsMove();
    splitText->setText(tr("The loads <i>p</i> are known. At the supports the reactions <i>r</i> are unknown, but the displacements <i>u<sub>s</sub></i> are known") +
                       (move ? QString() : tr(": they are 0")) + ". " +
                       tr("Everywhere else there are no reactions, but the displacements <i>u<sub>f</sub></i> are unknown. "
                          "So <i>K</i> is split into the free part (white, <i>f</i>) and the part locked by the supports (gray, <i>s</i>):"));
    freeFormula->setText("<i>K<sub>ff</sub></i> · <i>u<sub>f</sub></i> = <i>p<sub>f</sub></i>" +
                         QString(move ? " − <i>K<sub>fs</sub></i> · <i>u<sub>s</sub></i>" : ""));
    supportFormula->setText("<i>r</i> = <i>K<sub>sf</sub></i> · <i>u<sub>f</sub></i>" +
                            QString(move ? " + <i>K<sub>ss</sub></i> · <i>u<sub>s</sub></i>" : "") + " − <i>p<sub>s</sub></i>");

    const auto ofFree = [this](const std::vector<double> &v)
    { return std::vector<double>(v.begin(), v.begin() + free_n); };
    const auto ofLocked = [this](const std::vector<double> &v)
    { return std::vector<double>(v.begin() + free_n, v.end()); };
    QList<vectorColumn> free = {{notebook::symbol("p", "f"), true, ofFree(r.p)}}, locked;
    if(move)
    {
        std::vector<double> ofSupports(free_n, 0);
        for(int row = 0; row < free_n; row++)
            for(const auto &[column, value] : tw->steps(combination).K[row].asKeyValueRange())
                if(column >= free_n)
                    ofSupports[row] += value * r.u[column];
        free << vectorColumn{notebook::symbol("K", "fs") + " · " + notebook::symbol("u", "s"), true, ofSupports};
        locked << vectorColumn{notebook::symbol("u", "s"), false, ofLocked(r.u)};
    }
    free << vectorColumn{notebook::symbol("u", "f"), false, ofFree(r.u)};
    locked << vectorColumn{notebook::symbol("p", "s"), true, ofLocked(r.p)} << vectorColumn{notebook::symbol("r"), true, ofLocked(r.r)};
    freeRows->setMatrix(vectors(free, globalLines(false).mid(0, free_n)));
    freeRows->setVisible(free_n > 0);
    supportRows->setMatrix(vectors(locked, globalLines(false).mid(free_n)));
    supportRows->setVisible(free_n < int(dofs.size())); // there can be only springs

    const BeamResult &b = *r.beams.at(beam);
    const bool isLoaded = std::any_of(b.ends.s0, b.ends.s0 + 6, [](double force)
                                      { return force != 0; });
    endText->setText(tr("The stiffness matrix <i>k</i> from section 3 gives the forces at the ends") +
                     (isLoaded ? ". " + tr("The loads between the nodes were replaced by the forces <i>f</i> (see section 8). "
                                           "These do not really act at the ends, so they are subtracted:")
                               : ":"));
    endFormula->setText("<i>s</i> = <i>k</i> · <i>v</i>" + QString(isLoaded ? " − <i>f</i>" : ""));
    QList<vectorColumn> ends = {{notebook::symbol("v"), false, {b.ends.v, b.ends.v + 6}}};
    if(isLoaded)
    {
        std::vector<double> f(6);
        for(int j = 0; j < 6; j++)
            f[j] = -b.ends.s0[j];
        ends << vectorColumn{notebook::symbol("f"), true, f};
    }
    ends << vectorColumn{notebook::symbol("s"), true, {b.ends.s, b.ends.s + 6}};
    forces->setMatrix(vectors(ends, beamLines(false, beam)));
}

// a part of a function: its factor, the biggest value of the rest and how it is written
struct term
{
    double factor;
    double size;
    QString function;
};

template <int T>
static QList<term> terms(const polynom<T> &p, const double &l)
{
    QList<term> all;
    for(int i = T; i >= 0; i--)
        all << term{p.a[i], pow(l, i), i == 0 ? "" : " <i>x</i>" + (i > 1 ? QString("<sup>%1</sup>").arg(i) : QString())};
    return all;
}

// the parts can be much bigger than their sum, then they need more digits
static QString functionText(const QList<term> &terms, const Unit &unit, const double &biggestSum = 0)
{
    double size = 0;
    for(const term &t : terms)
        size = qMax(size, fabs(t.factor) * t.size);
    const int moreDigits = biggestSum > 0 ? qMax(0, int(ceil(log10(size / biggestSum)))) : 0;

    QString s;
    for(const term &t : terms)
    {
        const double a = withoutNoise(t.factor, size / t.size) * unit.factor;
        if(a == 0)
            continue;
        if(s.isEmpty())
            s = notebook::number(a, moreDigits);
        else
            s += (a < 0 ? " − " : " + ") + notebook::number(fabs(a), moreDigits);
        s += t.function;
    }
    return (s.isEmpty() ? "0" : s) + " " + unit.name;
}

template <int T>
static QString functionText(const PolynomAndSine<T> &w, const Unit &unit)
{
    const QString name = QString(w.isCosine ? " cos" : " sin") + (w.factor > 0 ? "h" : "");
    double biggest = 0;
    for(int i = 0; i <= 8; i++)
        biggest = qMax(biggest, fabs(w(w.l * i / 8)));
    const double atEnd = qMax(1., fabs(w.wave(w.l))); // the biggest value of the wave
    return functionText(QList<term>{{w.amplitudeLeft, atEnd, name + "(<i>ε</i> · (1 − <i>x</i>/<i>l</i>))"},
                                    {w.amplitudeRight, atEnd, name + "(<i>ε</i> · <i>x</i>/<i>l</i>)"}} +
                            terms(w.p, w.l),
                        unit, biggest);
}

// as in Solver::beamResult()
QString calculationView::integralFormulas() const
{
    bool warmer = false, bent = false;
    const QList<Load> loads = tw->loadsAndWeight();
    for(const int &i : actingLoads())
    {
        warmer |= loads.at(i).typ() == Load::tempChange && loads.at(i).at() == beam;
        bent |= loads.at(i).typ() == Load::tempDiffrence && loads.at(i).at() == beam;
    }
    const QString alpha = " + <i>α</i><sub>T</sub> · ";
    const bool withNormalForce = tw->steps(combination).normalForce(beam) != 0;
    // the function, what is added to its value at the left end, and this value
    const QStringList rows[] = {{"N", " − ∫ <i>q</i><sub>x</sub> d<i>x</i>", "−"},
                                {"u", " + 1/<i>EA</i> · ∫ <i>N</i> d<i>x</i>" + (warmer ? alpha + "Δ<i>T</i> · <i>x</i>" : QString()), ""},
                                {"Q", " − ∫ <i>q</i><sub>z</sub> d<i>x</i>", "−"},
                                {"M", " + ∫ <i>Q</i> d<i>x</i>", "−"},
                                {"φ", " + 1/<i>EI</i> · ∫ <i>M</i> d<i>x</i>" + (bent ? alpha + "d<i>T</i>/d<i>z</i> · <i>x</i>" : QString()), ""},
                                {"w", " − ∫ <i>φ</i> d<i>x</i>", ""}};
    QString table;
    const auto addRow = [&table](const QString &equation, const QString &known)
    { table += "<tr><td>" + equation + "</td><td style='padding-left: 24px'>" + (known.isEmpty() ? "" : "| &nbsp; " + known) + "</td></tr>"; };
    for(const QStringList &row : rows)
    {
        if(withNormalForce && row.at(0) == "Q")
            break;
        const QString name = notebook::symbol(row.at(0));
        addRow(name + "(<i>x</i>) = " + name + "(0)" + row.at(1), name + "(0) = " + row.at(2) + notebook::symbol(row.at(0), "l"));
    }
    if(withNormalForce)
    {
        const QString N = notebook::symbol("N", "I"), curvature = "d<i>T</i>/d<i>z</i>";
        addRow("d²<i>M</i>/d<i>x</i>² = " + N + "/<i>EI</i> · <i>M</i> − <i>q</i><sub>z</sub>" + (bent ? " + " + N + " · <i>α</i><sub>T</sub> · " + curvature : QString()),
               "<i>M</i>(0) = −" + notebook::symbol("M", "l") + ", &nbsp; <i>M</i>(<i>l</i>) = " + notebook::symbol("M", "r"));
        addRow("<i>Q</i> = d<i>M</i>/d<i>x</i>", "<i>Q</i>(0) = −" + notebook::symbol("Q", "l") + " + " + N + " · " + notebook::symbol("φ", "l"));
        addRow("d<i>φ</i>/d<i>x</i> = <i>M</i>/<i>EI</i>" + (bent ? alpha + curvature : QString()), "");
        addRow("d<i>w</i>/d<i>x</i> = −<i>φ</i>", "<i>w</i>(0) = " + notebook::symbol("w", "l") + ", &nbsp; <i>w</i>(<i>l</i>) = " + notebook::symbol("w", "r"));
    }
    return "<table cellspacing='0' cellpadding='0'>" + table + "</table>";
}

QString calculationView::functions() const
{
    const BeamResult &b = *tw->result(combination)->beams.at(beam);
    const double l = tw->beam(beam).l();
    const Unit force = forceUnit(), moment = force.with("m"), length = {"m"}, angle = {"rad", -1}; // the solver has the slope of w
    QStringList texts;
    QString epsilon;
    if(const auto *f = dynamic_cast<const FirstOrderResult *>(&b))
        texts = {functionText(terms(f->N_, l), force), functionText(terms(f->u_, l), length),
                 functionText(terms(f->Q_, l), force), functionText(terms(f->M_, l), moment),
                 functionText(terms(f->phi_, l), angle), functionText(terms(f->w_, l), length)};
    else if(const auto *s = dynamic_cast<const SecondOrderResult *>(&b))
    {
        texts = {functionText(terms(s->N_, l), force), functionText(terms(s->u_, l), length),
                 functionText(s->Q_, force), functionText(s->M_, moment), functionText(s->phi_, angle), functionText(s->w_, length)};
        epsilon = normalForceText(tw->beam(beam), tw->steps(combination).normalForce(beam)) + "<br>";
    }
    const char *const names[] = {"N", "u", "Q", "M", "φ", "w"};
    for(int i = 0; i < texts.size(); i++)
        texts[i].prepend(QString("<i>%1</i>(<i>x</i>) = ").arg(names[i]));
    return epsilon + texts.join("<br>");
}
