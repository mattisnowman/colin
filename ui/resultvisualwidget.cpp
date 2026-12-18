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
#include <QMoveEvent>
#include <QResizeEvent>
#include <QPainter>
#include <QGraphicsBlurEffect>
#include <QStylePainter>
#include <QStyleOptionFrame>
#include "abstractcolintooltip.h"

#include "colinicons.h"
#include "loadvalue.h"
#include "shortcutsettings.h"
#include "viewportsettings.h"
#include "structpainter.h"
#include "unitsettings.h"

resultVisualWidget *resultVisualWidget::instance_ = NULL;

int blurRadius = 15;

class blurOpa : public QGraphicsBlurEffect
{
public:
    blurOpa(QObject *parent = 0) :
        QGraphicsBlurEffect(parent) {}

protected:
    void draw(QPainter *p)
    {
        p->setOpacity(0.5);
        QGraphicsBlurEffect::draw(p);
    }
};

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

// a line with a head at its end, or at its start if it is not forward. 0 degrees is to the right, 90 is down
static void drawArrow(QPainter *p, const QPointF &start, const double &angle, const double &length, const bool &forward)
{
    p->save();
    p->translate(start);
    p->rotate(angle);
    p->drawLine(QPointF(0, 0), QPointF(length, 0));
    if(forward)
        p->drawPolygon(QPolygonF({{length + 5, 0}, {length, -3}, {length, 3}}));
    else
        p->drawPolygon(QPolygonF({{-5, 0}, {0, -3}, {0, 3}}));
    p->restore();
}

// an arc around the origin, the middle is on the x axis
static void drawMoment(QPainter *p, const double &radius, const double &M, const double &scale)
{
    const double angle = M * scale * viewPortSettings::instance().MtoRad();
    p->save();
    p->rotate(-angle / 2);
    p->drawPolygon(QPolygonF({{radius, M > 0 ? -5. : 5.}, {radius - 3, 0}, {radius + 3, 0}}));
    p->drawArc(QRectF(-radius, -radius, 2 * radius, 2 * radius), 0, int(-angle * 16));
    p->restore();
}

static void setColor(QPainter *p, const Colin::Color &c)
{
    p->setPen(viewPortSettings::instance().color(c));
    p->setBrush(p->pen().color());
}

// the forces at a cut, N and Q start at these positions on the x axis
static void drawForces(QPainter *p, const wgv_tw *tw, const double &N, const double &Q, const double &M,
                       const double &NStart, const double &QStart, const double &MCenter, const double &MRad)
{
    const double scale = viewPortSettings::instance().resultsWidgetScale() * tw->scaleP();
    if(!qFuzzyIsNull(N))
    {
        setColor(p, Colin::C_Np);
        drawArrow(p, QPointF(NStart, 0), 0, fabs(N) * scale, N > 0);
    }
    if(!qFuzzyIsNull(Q))
    {
        setColor(p, Colin::C_Qp);
        drawArrow(p, QPointF(QStart, -fabs(Q) * scale / 2), 90, fabs(Q) * scale, Q > 0);
    }
    if(!qFuzzyIsNull(M))
    {
        setColor(p, Colin::C_Mp);
        p->translate(MCenter, 0);
        drawMoment(p, MRad, M, tw->scaleM());
        p->translate(-MCenter, 0);
    }
}

// a line of text, the next one is written below. Nothing is written for 0
static bool writeValue(QPainter *p, const QString &name, const double &value, const double &factor, const QString &unit,
                       const char &format = 'f')
{
    if(qFuzzyIsNull(value))
        return false;
    const int h = p->font().pointSize() + 3;
    p->drawText(QRect(0, 0, 300, h), name + " = " + QString::number(value * factor, format, PRECISON) + " " + unit,
                Qt::AlignLeft | Qt::AlignVCenter);
    p->translate(0, h);
    return true;
}

static void drawSeparator(QPainter *p)
{
    p->translate(0, 7);
    p->setRenderHint(QPainter::Antialiasing, false);
    p->drawLine(-5, -4, 200, -4);
    p->setRenderHint(QPainter::Antialiasing, true);
}

static void writeDeformation(QPainter *p, const QString &where, const double &u, const double &w, const double &phi)
{
    bool written = writeValue(p, "u" + where, u, 1, "m", 'e');
    written |= writeValue(p, "w" + where, w, 1, "m", 'e');
    written |= writeValue(p, QChar(0x03C6) + where, phi, ANGLEPREFIX, "grad", 'e');
    if(written)
        drawSeparator(p);
}

static void writeForces(QPainter *p, const QString &where, const double &N, const double &Q, const double &M)
{
    const QString P = unitSettings::instance().Peh();
    setColor(p, Colin::C_Np);
    writeValue(p, "N" + where, N, PPREFIX, P);
    setColor(p, Colin::C_Qp);
    writeValue(p, "Q" + where, Q, PPREFIX, P);
    setColor(p, Colin::C_Mp);
    writeValue(p, "M" + where, M, MPREFIX, unitSettings::instance().Meh());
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
    sH = Results;
    mode->setMenu(menu);

    QGraphicsBlurEffect *effect = new blurOpa(this);
    effect->setBlurRadius(blurRadius / 4);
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
    const QRect iconRect(10, 10, 64, 64);
    const QRect titleRect(10 + 64 + 10, 10, width() - 10 - 10 - 64 - 10, 64);
    const QRect textRect(10, 10 + 64 + 10, width() - 10 - 10, height() - 10 - 64 - 10 - 10);
    QFont titleFont = p->font();
    QFont textFont = p->font();
    titleFont.setPointSize(qMax(22., p->font().pointSize() * 1.5));
    if(objectType == catcher::CatchedNothing)
        return;
    if(objectType == catcher::CatchedNode)
    {
        const wgv_node &n = filelist::instance().currentFile()->node(object);

        QString text = QString("x = %1 m\n").arg(n.x()) +
                       QString("z = %1 m\n").arg(n.z());
        if(n.hasbearing())
        {
            text.append(QChar(0x03B1));
            text.append(QString(" = %1\n").arg(-n.angle() * ANGLEPREFIX));
            const wgv_bearing &b = n.bearing();
            const QString names[3] = {"H", "V", "Phi"};
            for(int j = 0; j < 3; j++)
            {
                text.append(names[j] + " = ");
                if(b.fixed(j))
                    text.append(tr("locked"));
                else if(b.c(j) == 0)
                    text.append(tr("free"));
                else
                    text.append(tr("spring") + QString(", c = %1 ").arg(b.c(j) * unitSettings::instance().springFactor(j)) +
                                unitSettings::instance().springUnit(j));
                text.append("\n");
            }
        }

        p->drawPixmap(iconRect, colinIcons::pixmap("node"));
        p->setFont(titleFont);
        p->drawText(titleRect, tr("node") + " #" + QString::number(object), Qt::AlignVCenter | Qt::AlignLeft);
        p->setFont(textFont);
        p->drawText(textRect, text);
    }
    if(objectType == catcher::CatchedBeam)
    {
        const wgv_beam &b = filelist::instance().currentFile()->beam(object);
        QString text;

        text.append(QString(tr("left Node") + ": #%1 (%2 m, %3 m)\n").arg(b.leftNodeI()).arg(b.leftNode().x()).arg(b.leftNode().z()));
        text.append(QString(tr("right Node") + ": #%1 (%2 m, %3 m)\n").arg(b.rightNodeI()).arg(b.rightNode().x()).arg(b.rightNode().z()));
        text.append(QString(tr("lenght") + " = %1 m\n").arg(b.l()));
        text.append(QString("%1 = %2\n").arg(QChar(0x03B1)).arg(-b.angle() * ANGLEPREFIX));
        text.append(QString(tr("material") + " = %1\n").arg(b.Mat().name()));
        text.append(QString(tr("cross section") + " = %1\n").arg(b.Profile().name()));
        p->drawPixmap(iconRect, colinIcons::pixmap("beam"));
        p->setFont(titleFont);
        p->drawText(titleRect, tr("beam") + " #" + QString::number(object), Qt::AlignVCenter | Qt::AlignLeft);
        p->setFont(textFont);
        p->drawText(textRect, text);
    }
    if(objectType == catcher::CatchedLoad || objectType == catcher::CatchedTemp)
    {
        const wgv_load &l = filelist::instance().currentFile()->load(object);
        QString text = loadName(l) + "\n" + (l.isOnBeam() ? tr("on beam") : tr("on node")) + " #" + QString::number(l.at()) + "\n";
        for(const wgv_load::component c : {wgv_load::X, wgv_load::Z, wgv_load::Phi})
        {
            const loadValue v(l, c);
            if(l.has(c))
                text.append(v.name + " = " + QString::number(l.value(c) * v.factor, 'f', PRECISON) + " " + v.unit + "\n");
        }
        p->drawPixmap(iconRect, colinIcons::pixmap("load"));
        p->setFont(titleFont);
        p->drawText(titleRect, tr("load") + " #" + QString::number(object), Qt::AlignVCenter | Qt::AlignLeft);
        p->setFont(textFont);
        p->drawText(textRect, text);
    }
}

void resultVisualWidget::paintMinimap(QPainter *p)
{
    p->setRenderHint(QPainter::Antialiasing, true);
    p->setPen(palette().color(QPalette::WindowText));
    wgv_tw *tw = filelist::instance().currentFile();

    QTransform t(1.0, 0.0, 0.0,
                 0.0, 1.0, 0.0,
                 0.0, 0.0, 1.0);
    QRectF boundingRect = tw->boundingRect();
    double scale = qMin((size().width() - 30) * 2 / boundingRect.width(), (size().height() - 30) * 2 / boundingRect.height());
    t.translate(-boundingRect.x() * scale + size().width() - boundingRect.width() * scale / 2,
                -boundingRect.y() * scale + size().height() - boundingRect.height() * scale / 2);
    t.scale(scale, scale);

    p->scale(0.5, 0.5);

    for(int i = 0; i < tw->beam_n(); i++)
    {
        p->drawLine(t.map(tw->beam(i).toQLineF()));
    }
    for(int i = 0; i < tw->node_n(); i++)
    {
        p->drawEllipse(t.map(tw->node(i).toQPointF()), 3, 3);
    }
    for(int i = 0; i < tw->node_n(); i++)
    {
        if(tw->node(i).hasbearing())
            structPainter::drawBearing(p, tw->node(i).bearing(), t.map(tw->node(i).toQPointF()));
    }
    QColor lBG = p->pen().color();
    lBG.setAlpha(200);
    p->setPen(lBG);
    const QPolygonF arrow({{0, 0}, {-5, -10}, {5, -10}});
    for(int i = 0; i < tw->load_n(); i++)
    {
        const wgv_load &l = tw->load(i);
        const QPolygonF shape = t.map(l.shape());
        const double angle = atan2(l.Pz(), l.Px()) * 180.0 / M_PI - 90;
        p->save();
        if(l.isDistributed())
        {
            p->drawPolygon(shape);
            p->setClipRegion(QRegion(shape.toPolygon()));
            p->setBrush(lBG);
            const int ac = 5;
            for(int n = 0; n <= ac; n++)
            {
                p->save();
                p->translate((shape.first() * (ac - n) + shape.last() * n) / ac);
                p->rotate(angle);
                p->drawLine(0, 0, 0, -300);
                p->drawPolygon(arrow);
                p->restore();
            }
        }
        else if(l.typ() == wgv_load::nodeLoad)
        {
            p->setBrush(lBG);
            p->drawLine(shape.first(), shape.last());
            p->translate(shape.first());
            p->rotate(angle);
            p->drawPolygon(arrow);
        }
        p->restore();
    }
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

void resultVisualWidget::paintNodeResults(QPainter *p)
{
    p->setPen(palette().color(QPalette::WindowText));
    p->drawText(QRect(2, 2, 250, 100), combinationName(), Qt::AlignLeft | Qt::AlignTop);
    wgv_tw *tw = filelist::instance().currentFile();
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

    const int iRad = 8;     // the "inner" radius of the node
    const double aRad = 10; // the "outer" radius of the node
    const double length = 25;
    const double pc = 2;
    const double radc = 8;
    const double d = 5;
    const double dys = d / 2 + radc;
    const double dxs = sqrt(pow(aRad + radc, 2) - pow(dys, 2));
    const double sa = atan2(dys, dxs);
    const double NStart = 40;
    const double QStart = 50;
    const double MStart = 60;
    const double MExStart = 25;
    const double RStart = 15;
    const double RpStart = 20;

    p->setRenderHint(QPainter::Antialiasing, true);
    p->translate(height() / 2, height() / 2);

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
    p->setBrush(p->pen().color());
    p->drawEllipse(QPoint(), iRad, iRad);

    if(!tw->isCalculated())
        return;

    // the forces at this end of the beam
    const auto isLeft = [=](int beam)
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
    const double scale = viewPortSettings::instance().resultsWidgetScale() * tw->scaleP();
    setColor(p, Colin::C_Load1);
    for(int i = 0; i < tw->load_n(); i++)
    {
        const wgv_load &l = tw->load(i);
        if(l.at() != object || l.isOnBeam())
            continue;
        p->save();
        if(l.typ() == wgv_load::nodeLoad)
        {
            p->rotate(atan2(l.Pz(), l.Px()) * 180. / M_PI + 180);
            drawArrow(p, QPointF(RStart, 0), 0, sqrt(pow(l.Px(), 2) + pow(l.Pz(), 2)) * scale, false);
        }
        else
        {
            p->rotate(-90);
            drawMoment(p, MExStart, l.M(), tw->scaleM());
        }
        p->restore();
    }

    const QString nr = QString::number(object);
    const wgv_node &n = tw->node(object);
    if(n.hasbearing())
    {
        const double Ax = n.bearing().a_x(), Az = n.bearing().a_z(), Am = n.bearing().a_m();
        setColor(p, Colin::C_Reaction);
        if(!qFuzzyIsNull(Ax))
            drawArrow(p, QPointF(-RStart - fabs(Ax) * scale, 0), 0, fabs(Ax) * scale, Ax > 0);
        if(!qFuzzyIsNull(Az))
            drawArrow(p, QPointF(0, RStart), 90, fabs(Az) * scale, Az > 0);
        if(!qFuzzyIsNull(Am))
        {
            p->rotate(90);
            drawMoment(p, RpStart, Am, tw->scaleM());
        }

        p->resetTransform();
        p->translate(height() + 10, mode->height() + 3);
        bool written = writeValue(p, "Ax" + nr, Ax, PPREFIX, unitSettings::instance().Peh());
        written |= writeValue(p, "Az" + nr, Az, PPREFIX, unitSettings::instance().Peh());
        written |= writeValue(p, "Am" + nr, Am, MPREFIX, unitSettings::instance().Meh());
        p->setPen(palette().color(QPalette::WindowText));
        if(written)
            drawSeparator(p);
    }
    else
    {
        p->resetTransform();
        p->translate(height() - 10, mode->height() + 3);
        p->setPen(palette().color(QPalette::WindowText));
    }

    writeDeformation(p, nr, n.u(), n.w(), n.phi());
    foreach(int nr, beams.keys())
    {
        const wgv_beam &b = tw->beam(nr);
        writeForces(p, (isLeft(nr) ? "l" : "r") + QString::number(nr), b.N(end(nr)), b.Q(end(nr)), b.M(end(nr)));
    }
}

void resultVisualWidget::paintBeamResults(QPainter *p)
{
    const double d = 6;
    const double pc = 5;
    const double lenght = 200;
    const double dx = 70;
    const double NStart = 5;
    const double QStart = 15;
    const double MStart = -20;
    const double MRad = 45;

    wgv_tw *tw = filelist::instance().currentFile();
    p->setRenderHint(QPainter::Antialiasing, true);
    QPainterPath beam;
    beam.moveTo(QPointF(-lenght, -d / 2));
    beam.lineTo(QPointF(0, -d / 2));
    beam.cubicTo(QPointF(pc, -d / 4), QPointF(-pc, d / 6),
                 QPointF(0, d / 2));
    beam.lineTo(QPointF(-lenght, d / 2));

    p->setPen(palette().color(QPalette::WindowText));
    p->drawText(QRect(2, 2, 250, 100), QString(tr("beam") + " #%1, x = %2 m").arg(object).arg(x, 0, 'f', PRECISON) + "\n" + combinationName(), Qt::AlignLeft | Qt::AlignTop);
    p->translate(height() / 2, height() / 2);
    QTransform t;
    t.translate(-dx, 0);
    p->drawPath(t.map(beam));
    t.reset();
    t.rotate(180);
    t.translate(-dx, 0);
    p->drawPath(t.map(beam));

    if(!tw->isCalculated())
        return;

    // both sides of the cut
    const wgv_beam &b = tw->beam(object);
    for(int i = 0; i < 2; i++)
    {
        p->translate(-dx, 0);
        drawForces(p, tw, b.N(x), b.Q(x), b.M(x) * (i == 0 ? 1 : -1), NStart, QStart, MStart, MRad);
        p->translate(dx, 0);
        p->rotate(180);
    }

    p->resetTransform();
    p->translate(height() - 20, mode->height() + 3);
    p->setPen(palette().color(QPalette::WindowText));
    const QString where = "(" + QString::number(x, 'f', PRECISON) + ")";
    writeDeformation(p, where, b.u(x), b.w(x), b.phi(x));
    writeForces(p, where, b.N(x), b.Q(x), b.M(x));
}

void resultVisualWidget::fileChanged(wgv_tw *tw)
{
    objectType = catcher::CatchedNothing;
    if(tw)
    {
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

QSize resultVisualWidget::bSize()
{
    return QSize(350, 220);
}
