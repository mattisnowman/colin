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

#include <algorithm>
#include "resultvisualwidget.h"
#include <QTimer>
#include <QPainter>
#include <QGraphicsOpacityEffect>
#include "abstractcolintooltip.h"

#include "colinicons.h"
#include "loadvalue.h"
#include "shortcutsettings.h"
#include "viewportsettings.h"
#include "structpainter.h"
#include "unitsettings.h"

resultVisualWidget *resultVisualWidget::instance_ = NULL;

const int border = 10;
const int drawingWidth = 200; // the results are a drawing with a table to the right
const double penWidth = 1.5;
const double headLength = 9;
const QChar alpha(0x03B1), phi(0x03C6), degree(0x00B0);

double validAngle(double angle)
{
    if(angle > 2 * M_PI)
    {
        angle -= 2 * M_PI;
    }
    else if(angle < 0)
    {
        angle += 2 * M_PI;
    }
    return angle;
}

static QColor color(const Colin::Color &c)
{
    return viewPortSettings::instance().color(c);
}

// only a value that is not written as 0 gets an arrow
static bool hasArrow(const double &value)
{
    return unitSettings::instance().text(value) != "0";
}

// the length of the arrow of a force, it always fits into the drawing
static double arrowLength(const wgv_tw *tw, const double &P)
{
    return qBound(12., 48 * tw->scaleResults() * fabs(P) / tw->pMax(), 48.);
}

// an arrow from start to start + d, or the other way round if it is not forward
static void drawForce(QPainter *p, const QPointF &start, const QPointF &d, const bool &forward)
{
    structPainter::drawArrow(p, forward ? start : start + d, forward ? start + d : start, headLength);
}

// an arc around a center, the middle is at this angle in degrees
static void drawMoment(QPainter *p, const wgv_tw *tw, const QPointF &center, const double &radius, const double &middle, const double &M)
{
    const double angle = qBound(-150., 150 * tw->scaleResults() * M / tw->mMax(), 150.);
    structPainter::drawArcArrow(p, center, radius, middle - angle / 2, angle, headLength);
}

// the forces at a cut, N and Q start at these positions on the x axis
static void drawForces(QPainter *p, const wgv_tw *tw, const double &N, const double &Q, const double &M,
                       const double &NStart, const double &QStart, const double &MCenter, const double &MRad)
{
    if(hasArrow(N * PPREFIX))
    {
        p->setPen(structPainter::roundPen(color(Colin::C_Np), penWidth));
        drawForce(p, QPointF(NStart, 0), QPointF(arrowLength(tw, N), 0), N > 0);
    }
    if(hasArrow(Q * PPREFIX))
    {
        const double length = arrowLength(tw, Q);
        p->setPen(structPainter::roundPen(color(Colin::C_Qp), penWidth));
        drawForce(p, QPointF(QStart, -length / 2), QPointF(0, length), Q > 0);
    }
    if(hasArrow(M * MPREFIX))
    {
        p->setPen(structPainter::roundPen(color(Colin::C_Mp), penWidth));
        drawMoment(p, tw, QPointF(MCenter, 0), MRad, 0, M);
    }
}

static int columnWidth(const QFontMetrics &fm)
{
    return fm.horizontalAdvance("-00000.000") + 8;
}

// a row of the table with its name and three cells, the next one is written below
static void writeRow(QPainter *p, const QStringList &cells, const QList<QColor> &colors)
{
    const int w = columnWidth(p->fontMetrics()), h = p->fontMetrics().height();
    p->drawText(QRect(0, 0, w / 3, h), Qt::AlignLeft | Qt::AlignVCenter, cells.first());
    p->save();
    for(int i = 0; i < 3; i++)
    {
        p->setPen(colors.at(i));
        p->drawText(QRect(w / 3 + i * w, 0, w, h), Qt::AlignRight | Qt::AlignVCenter, cells.at(i + 1));
    }
    p->restore();
    p->translate(0, h);
}

static QList<QColor> forceColors()
{
    return {color(Colin::C_Np), color(Colin::C_Qp), color(Colin::C_Mp)};
}

static void writeForceNames(QPainter *p)
{
    const unitSettings &units = unitSettings::instance();
    writeRow(p, {"", "N [" + units.Peh() + "]", "Q [" + units.Peh() + "]", "M [" + units.Meh() + "]"}, forceColors());
}

static void writeForces(QPainter *p, const QString &where, const double &N, const double &Q, const double &M)
{
    const unitSettings &units = unitSettings::instance();
    writeRow(p, {where, units.text(N * PPREFIX), units.text(Q * PPREFIX), units.text(M * MPREFIX)}, forceColors());
}

static void writeReactions(QPainter *p, const wgv_bearing &b)
{
    const unitSettings &units = unitSettings::instance();
    const QList<QColor> colors(3, color(Colin::C_Reaction));
    p->translate(0, border);
    writeRow(p, {"", "Ax [" + units.Peh() + "]", "Az [" + units.Peh() + "]", QString("A") + phi + " [" + units.Meh() + "]"}, colors);
    writeRow(p, {"", units.text(b.a_x() * PPREFIX), units.text(b.a_z() * PPREFIX), units.text(b.a_m() * MPREFIX)}, colors);
}

static void writeDeformation(QPainter *p, const double &u, const double &w, const double &angle)
{
    const unitSettings &units = unitSettings::instance();
    const QList<QColor> colors(3, p->pen().color());
    p->translate(0, border);
    writeRow(p, {"", "u [m]", "w [m]", QString(phi) + " [" + degree + "]"}, colors);
    writeRow(p, {"", units.text(u, 'e'), units.text(w, 'e'), units.text(angle * ANGLEPREFIX, 'e')}, colors);
}

resultVisualWidget::resultVisualWidget(QWidget *parent) :
    QLabel(parent)
{
    if(instance_)
        delete instance_;
    instance_ = this;
    objectType = catcher::CatchedNothing;
    object = -1;
    x = 0;
    sH = Results;
    setAttribute(Qt::WA_TransparentForMouseEvents, true);
    setAttribute(Qt::WA_TranslucentBackground, true);
    setFixedSize(bSize());

    shortcutSettings &sCs = shortcutSettings::instance();
    mode = new QPushButton(colinIcons::instance().icon(Colin::Settings), "", parent);
    mode->setFixedSize(30, 20);
    QMenu *menu = new QMenu(mode);
    QAction *action;
    aGroup = new QActionGroup(this);
    action = menu->addAction(tr("show details"));
    action->setData(Details);
    aGroup->addAction(action);
    action = menu->addAction(tr("show results"));
    action->setData(Results);
    aGroup->addAction(action);
    action = menu->addAction(tr("show minimap"));
    action->setData(Minimap);
    aGroup->addAction(action);
    action = menu->addAction(tr("hide"));
    action->setData(Hide);
    aGroup->addAction(action);

    foreach(action, aGroup->actions())
    {
        sCs.addAction(action, QString("results%1").arg(action->data().toInt()), true,
                      tr("results window") + ": " + action->text());
    }
    mode->setMenu(menu);

    QGraphicsOpacityEffect *effect = new QGraphicsOpacityEffect(this);
    effect->setOpacity(0.3);
    setGraphicsEffect(effect);

    QTimer *timer = new QTimer(this);
    timer->setInterval(100);
    timer->start();

    mode->hide();
    hide();

    connect(timer, SIGNAL(timeout()),
                          this, SLOT(checkForMouseOver()));

    connect(aGroup, SIGNAL(triggered(QAction*)),
                           this, SLOT(setMode(QAction*)));

    connect(&filelist::instance(), SIGNAL(currentChanged(wgv_tw*)),
                                          this, SLOT(fileChanged(wgv_tw*)));
}

// see-through while the mouse is over it
void resultVisualWidget::checkForMouseOver()
{
    graphicsEffect()->setEnabled(rect().contains(mapFromGlobal(QCursor::pos())));
}

void resultVisualWidget::paintEvent(QPaintEvent *e)
{
    QPainter p(this);
    abstractColinToolTip::drawPanel(&p, rect(), palette());
    p.end();

    QLabel::paintEvent(e);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(palette().color(QPalette::WindowText));

    switch(sH)
    {
    case Results:
        paintResults(&painter);
        return;
    case Details:
        paintDetails(&painter);
        return;
    case Minimap:
        if(filelist::instance().currentFile())
            paintMinimap(&painter);
        return;
    default:
        return;
    }
}

bool resultVisualWidget::eventFilter(QObject *obj, QEvent *event)
{
    if(obj == parent())
    {
        switch(event->type())
        {
        case QEvent::Move:
        case QEvent::Resize:
            actualGeometry();
            break;
        default:
            break;
        }
    }
    return QObject::eventFilter(obj, event);
}

void resultVisualWidget::actualGeometry()
{
    QWidget *mW = static_cast<QWidget *>(parent());
    move(QPoint(mW->width(), mW->height()) - QPoint(bSize().width() + 2, bSize().height() + 32));
    setFixedSize(bSize());
    if(sH == Hide)
        mode->setGeometry(QRect(mapToParent(QPoint(bSize().width() - mode->size().width(), bSize().height() - mode->height())), mode->size()));
    else
        mode->setGeometry(QRect(mapToParent(QPoint(bSize().width() - mode->size().width(), 0)), mode->size()));
}

void resultVisualWidget::setMode(QAction *a)
{
    setMode(static_cast<showHint>(a->data().toInt()));
}

void resultVisualWidget::setMode(const showHint &sH)
{
    this->sH = sH;
    if(sH == Hide)
        hide();
    else
        show();
    actualGeometry();
}

void resultVisualWidget::paintDetails(QPainter *p)
{
    QString icon, title;
    QList<QPair<QString, QString>> rows;
    const wgv_tw *tw = filelist::instance().currentFile();
    const unitSettings &units = unitSettings::instance();
    if(objectType == catcher::CatchedNode)
    {
        const wgv_node &n = tw->node(object);
        icon = "node";
        title = tr("node");
        rows = {{"x", units.shortText(n.x()) + " m"},
                {"z", units.shortText(n.z()) + " m"}};
        if(n.hasbearing())
        {
            const wgv_bearing &b = n.bearing();
            rows.append({alpha, units.shortText(-n.angle() * ANGLEPREFIX) + degree});
            const QString names[3] = {"H", "V", phi};
            for(int j = 0; j < 3; j++)
            {
                if(b.fixed(j))
                    rows.append({names[j], tr("locked")});
                else if(b.c(j) == 0)
                    rows.append({names[j], tr("free")});
                else
                    rows.append({names[j], tr("spring") + ", c = " + units.shortText(b.c(j) * units.springFactor(j)) + " " + units.springUnit(j)});
            }
        }
    }
    else if(objectType == catcher::CatchedBeam)
    {
        const wgv_beam &b = tw->beam(object);
        const auto nodeText = [&units](const int &i, const wgv_node &n)
        { return QString("#%1 (%2 m, %3 m)").arg(QString::number(i), units.shortText(n.x()), units.shortText(n.z())); };
        icon = "beam";
        title = tr("beam");
        rows = {{tr("left node"), nodeText(b.leftNodeI(), b.leftNode())},
                {tr("right node"), nodeText(b.rightNodeI(), b.rightNode())},
                {tr("length"), units.shortText(b.l()) + " m"},
                {alpha, units.shortText(-b.angle() * ANGLEPREFIX) + degree},
                {tr("material"), b.Mat().name()},
                {tr("cross section"), b.Profile().name()}};
    }
    else if(objectType == catcher::CatchedLoad || objectType == catcher::CatchedTemp)
    {
        const wgv_load &l = tw->load(object);
        icon = "load";
        title = tr("load");
        rows = {{tr("type"), loadName(l)},
                {l.isOnBeam() ? tr("on beam") : tr("on node"), "#" + QString::number(l.at())}};
        for(const wgv_load::component c : {wgv_load::X, wgv_load::Z, wgv_load::Phi})
        {
            const loadValue v(l, c);
            if(l.has(c))
                rows.append({v.name, units.shortText(l.value(c) * v.factor) + " " + v.unit});
        }
    }
    else
        return;

    const int iconSize = 40;
    p->drawPixmap(border, border, colinIcons::pixmap(icon, !appearance::isDark(), iconSize));
    QFont titleFont = p->font();
    titleFont.setPointSizeF(titleFont.pointSizeF() * 1.4);
    titleFont.setBold(true);
    p->save();
    p->setFont(titleFont);
    p->drawText(QRect(border + iconSize + border, border, width(), iconSize), Qt::AlignVCenter | Qt::AlignLeft,
                title + " #" + QString::number(object));
    p->restore();

    const QColor ink = p->pen().color();
    QColor faded = ink;
    faded.setAlpha(150);
    const int h = p->fontMetrics().height() + 2;
    int nameWidth = 0;
    for(const auto &row : rows)
        nameWidth = qMax(nameWidth, p->fontMetrics().horizontalAdvance(row.first));
    p->translate(border, border + iconSize + border);
    for(const auto &row : rows)
    {
        p->setPen(faded);
        p->drawText(QRect(0, 0, nameWidth, h), Qt::AlignVCenter | Qt::AlignLeft, row.first);
        p->setPen(ink);
        p->drawText(QRect(nameWidth + 2 * border, 0, width(), h), Qt::AlignVCenter | Qt::AlignLeft, row.second);
        p->translate(0, h);
    }
}

void resultVisualWidget::paintMinimap(QPainter *p)
{
    structPainter sP;
    sP.ignoreHotSpots(true);
    sP.drawOverview(*filelist::instance().currentFile(), p, size());
}

QString resultVisualWidget::combinationName() const
{
    // the values belong to the first active combination
    const wgv_tw *tw = filelist::instance().currentFile();
    if(!tw->isCalculated() || tw->cls_n() == 0)
        return QString();
    return tw->cls(tw->activeCLS()).name();
}

void resultVisualWidget::paintResults(QPainter *p)
{
    switch(objectType)
    {
    case catcher::CatchedNode:
        paintNodeResults(p);
        return;
    case catcher::CatchedBeam:
        paintBeamResults(p);
        return;
    default:
        return;
    }
}

// and the combination below it
void resultVisualWidget::writeTitle(QPainter *p, const QString &title)
{
    const int h = p->fontMetrics().height();
    QFont bold = p->font();
    bold.setBold(true);
    p->save();
    p->setFont(bold);
    p->drawText(QRect(border, border, width(), h), Qt::AlignLeft | Qt::AlignVCenter, title);
    p->restore();
    p->drawText(QRect(border, border + h, drawingWidth, h), Qt::AlignLeft | Qt::AlignVCenter, combinationName());
}

void resultVisualWidget::paintNodeResults(QPainter *p)
{
    writeTitle(p, tr("node") + " #" + QString::number(object));
    const wgv_tw *tw = filelist::instance().currentFile();
    QMap<int, double> beams;
    QList<double> beamangles;
    for(int i = 0; i < tw->beam_n(); i++)
    {
        if(tw->beam(i).leftNodeI() == object)
        {
            double angle = tw->beam(i).angle();
            beams.insert(i, validAngle(angle));
            beamangles.append(validAngle(angle));
        }
        else if(tw->beam(i).rightNodeI() == object)
        {
            double angle = tw->beam(i).angle() + M_PI;
            if(angle > 2 * M_PI)
                angle -= 2 * M_PI;
            beams.insert(i, validAngle(angle));
            beamangles.append(validAngle(angle));
        }
    }
    std::sort(beamangles.begin(), beamangles.end());
    QList<double> clipangles;
    if(!beamangles.isEmpty())
    {
        clipangles.append((beamangles.last() + beamangles.first() - 2 * M_PI) / 2);
        for(int i = 1; i < beamangles.count(); i++)
        {
            clipangles.append((beamangles.at(i - 1) + beamangles.at(i)) / 2);
        }
    }

    // drawing

    const double iRad = 7.5; // the "inner" radius of the node
    const double aRad = 10;  // the "outer" radius of the node
    const double length = 25;
    const double pc = 2;
    const double radc = 8;
    const double d = 5;
    const double dys = d / 2 + radc;
    const double dxs = sqrt(pow(aRad + radc, 2) - pow(dys, 2));
    const double sa = atan2(dys, dxs);
    const double NStart = 40;
    const double QStart = 58;
    const double MStart = 70;
    const double MExStart = 25;
    const double RStart = 15;
    const double RpStart = 20;

    const QPen pen = structPainter::roundPen(p->pen().color(), penWidth);
    p->save();
    p->translate(drawingWidth / 2, height() / 2 + border);
    p->setPen(pen);

    QPainterPath beam;

    beam.moveTo(QPointF(dxs, d / 2));
    beam.arcTo(QRectF(dxs - radc, dys - radc, 2 * radc, 2 * radc), 90, 90 - sa * 180 / M_PI);
    beam.arcTo(QRectF(-aRad, -aRad, 2 * aRad, 2 * aRad), -sa * 180 / M_PI, -360 + 2 * sa * 180 / M_PI);
    beam.arcTo(QRectF(dxs - radc, -dys + radc - 2 * radc, 2 * radc, 2 * radc), -180 + sa * 180 / M_PI, 90 - sa * 180 / M_PI);
    beam.lineTo(QPointF(aRad + length, -d / 2));
    beam.cubicTo(QPointF(aRad + length + pc, -d / 4), QPointF(aRad + length - pc, d / 6),
                 QPointF(aRad + length, d / 2));
    beam.closeSubpath();

    for(int i = 0; i < clipangles.count(); i++)
    {
        if(clipangles.count() > 1)
        {
            QPainterPath clipPath;
            clipPath.moveTo(0, 0);
            clipPath.lineTo(100 * cos(clipangles.at(i)), 100 * sin(clipangles.at(i)));
            clipPath.lineTo(100 * cos(beamangles.at(i)), 100 * sin((beamangles.at(i))));
            if(i == beamangles.count() - 1)
                clipPath.lineTo(100 * cos(clipangles.at(0)), 100 * sin((clipangles.at(0))));
            else
                clipPath.lineTo(100 * cos(clipangles.at(i + 1)), 100 * sin((clipangles.at(i + 1))));
            clipPath.closeSubpath();
            p->setClipPath(clipPath);
        }

        QTransform t;
        t.rotate(beamangles.at(i) * 180 / M_PI);
        p->drawPath(t.map(beam));
    }

    p->setClipping(false);
    p->setPen(Qt::NoPen);
    p->setBrush(pen.color());
    p->drawEllipse(QPointF(), iRad, iRad);

    if(!tw->isCalculated())
    {
        p->restore();
        return;
    }

    // the forces at this end of the beam
    const auto isLeft = [=, this](int beam)
    { return tw->beam(beam).leftNodeI() == object; };
    const auto end = [=](int beam)
    { return isLeft(beam) ? 0 : tw->beam(beam).l(); };

    foreach(int nr, beams.keys())
    {
        const wgv_beam &b = tw->beam(nr);
        p->save();
        p->rotate(beams.value(nr) * 180 / M_PI);
        drawForces(p, tw, b.N(end(nr)), b.Q(end(nr)), b.M(end(nr)) * (isLeft(nr) ? 1 : -1), NStart, QStart, 0, MStart);
        p->restore();
    }

    // loads
    p->setPen(structPainter::roundPen(color(Colin::C_Load1), penWidth));
    for(int i = 0; i < tw->load_n(); i++)
    {
        const wgv_load &l = tw->load(i);
        if(l.at() != object || l.isOnBeam())
            continue;
        if(l.typ() == wgv_load::nodeLoad)
        {
            const QLineF P(0, 0, l.Px(), l.Pz());
            const QPointF direction = P.unitVector().p2();
            drawForce(p, -direction * RStart, -direction * arrowLength(tw, P.length()), false);
        }
        else
            drawMoment(p, tw, QPointF(), MExStart, 90, l.M());
    }

    const wgv_node &n = tw->node(object);
    if(n.hasbearing())
    {
        const double Ax = n.bearing().a_x(), Az = n.bearing().a_z(), Am = n.bearing().a_m();
        p->setPen(structPainter::roundPen(color(Colin::C_Reaction), penWidth));
        if(hasArrow(Ax * PPREFIX))
            drawForce(p, QPointF(-RStart, 0), QPointF(-arrowLength(tw, Ax), 0), Ax < 0);
        if(hasArrow(Az * PPREFIX))
            drawForce(p, QPointF(0, RStart), QPointF(0, arrowLength(tw, Az)), Az > 0);
        if(hasArrow(Am * MPREFIX))
            drawMoment(p, tw, QPointF(), RpStart, -90, Am);
    }
    p->restore();

    p->translate(drawingWidth, border + mode->height());
    writeForceNames(p);
    foreach(int nr, beams.keys())
    {
        const wgv_beam &b = tw->beam(nr);
        writeForces(p, (isLeft(nr) ? "l" : "r") + QString::number(nr), b.N(end(nr)), b.Q(end(nr)), b.M(end(nr)));
    }
    if(n.hasbearing())
        writeReactions(p, n.bearing());
    writeDeformation(p, n.u(), n.w(), n.phi());
}

void resultVisualWidget::paintBeamResults(QPainter *p)
{
    const double d = 6;
    const double pc = 4;
    const double length = 32;
    const double dx = 60; // the cut is wide open
    const double NStart = 5;
    const double QStart = 23;
    const double MStart = -20;
    const double MRad = 55;

    writeTitle(p, QString(tr("beam") + " #%1, x = %2 m").arg(object).arg(x, 0, 'f', PRECISON));
    const wgv_tw *tw = filelist::instance().currentFile();
    QPainterPath beam(QPointF(-length, -d / 2));
    beam.lineTo(0, -d / 2);
    beam.cubicTo(pc, -d / 4, -pc, d / 6, 0, d / 2);
    beam.lineTo(-length, d / 2);
    beam.cubicTo(-length - pc, d / 6, -length + pc, -d / 4, -length, -d / 2);
    beam.closeSubpath();

    // both sides of the cut
    const wgv_beam &b = tw->beam(object);
    const QPen pen = structPainter::roundPen(p->pen().color(), penWidth);
    p->save();
    p->translate(drawingWidth / 2, height() / 2 + border);
    for(int i = 0; i < 2; i++)
    {
        p->save();
        p->rotate(180 * i);
        p->translate(-dx, 0);
        p->setPen(pen);
        p->setBrush(Qt::NoBrush);
        p->drawPath(beam);
        if(tw->isCalculated())
            drawForces(p, tw, b.N(x), b.Q(x), b.M(x) * (i == 0 ? 1 : -1), NStart, QStart, MStart, MRad);
        p->restore();
    }
    p->restore();

    if(!tw->isCalculated())
        return;
    p->translate(drawingWidth, border + mode->height());
    writeForceNames(p);
    writeForces(p, "", b.N(x), b.Q(x), b.M(x));
    writeDeformation(p, b.u(x), b.w(x), b.phi(x));
}

void resultVisualWidget::forgetObject()
{
    objectType = catcher::CatchedNothing;
    update();
}

void resultVisualWidget::fileChanged(wgv_tw *tw)
{
    forgetObject();
    if(tw)
    {
        // the object below the mouse can be deleted without moving the mouse
        connect(tw, &wgv_tw::erasedNode, this, &resultVisualWidget::forgetObject, Qt::UniqueConnection);
        connect(tw, &wgv_tw::erasedBeam, this, &resultVisualWidget::forgetObject, Qt::UniqueConnection);
        connect(tw, &wgv_tw::erasedLoad, this, &resultVisualWidget::forgetObject, Qt::UniqueConnection);
        connect(tw, &wgv_tw::changedScale, this, qOverload<>(&QWidget::update), Qt::UniqueConnection);
        mode->show();
        if(sH != Hide)
            show();
    }
    else
    {
        hide();
        mode->hide();
    }
}

void resultVisualWidget::setElement(const catcher::CatchCases &cc, const int &index, const double &x_)
{
    Q_ASSERT((cc == catcher::CatchedNode && index > -1 && index < filelist::instance().currentFile()->node_n()) ||
             (cc == catcher::CatchedBeam && index > -1 && index < filelist::instance().currentFile()->beam_n()) ||
             (cc == catcher::CatchedLoad && index > -1 && index < filelist::instance().currentFile()->load_n()) ||
             (cc == catcher::CatchedTemp && index > -1 && index < filelist::instance().currentFile()->load_n()) ||
             (cc == catcher::CatchedNothing));

    bool repaintAfterwards(objectType != cc || object != index || x != x_);
    objectType = cc;
    object = index;
    this->x = x_;
    if(repaintAfterwards)
        update();
}

QSize resultVisualWidget::bSize() const
{
    const int width = sH == Results ? drawingWidth + columnWidth(fontMetrics()) * 10 / 3 + border : 350;
    return QSize(width, 13 * fontMetrics().height());
}
