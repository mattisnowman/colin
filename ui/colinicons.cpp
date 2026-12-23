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

#include "colinicons.h"

#include <QSettings>
#include <QApplication>
#include <QFile>
#include <QIconEngine>
#include <QPixmapCache>
#include <QStyle>
#include <QStyleOption>
#include <QSvgRenderer>

colinIcons *colinIcons::instance_ = NULL;
const QString colinIcons::icondir_ = ":/icons/";

namespace
{

    //! Draws an icon from its SVG file. Below smallBelow device pixels it
    //! uses the drawing in the small/ folder next to the file, whose thin
    //! lines are heavier, so that they still show at toolbar and menu size.
    //! The SVG icon name, px x px device pixels.
    QPixmap render(const QString &name, bool darkArt, int px, QIcon::Mode mode = QIcon::Normal)
    {
        const int smallBelow = 40;
        if(px <= 0)
            return QPixmap();
        QString file = colinIcons::svg("small/" + name, darkArt);
        if(px >= smallBelow || !QFile::exists(file))
            file = colinIcons::svg(name, darkArt);
        const QString key = QStringLiteral("colinsvg:%1:%2:%3").arg(file).arg(px).arg(int(mode));
        QPixmap pm;
        if(!QPixmapCache::find(key, &pm))
        {
            QImage img(px, px, QImage::Format_ARGB32_Premultiplied);
            img.fill(Qt::transparent);
            QSvgRenderer svg(file);
            QPainter p(&img);
            svg.render(&p, QRectF(0, 0, px, px));
            p.end();
            pm = QPixmap::fromImage(img);
            if(mode != QIcon::Normal)
            {
                QStyleOption opt;
                opt.palette = QGuiApplication::palette();
                pm = QApplication::style()->generatedIconPixmap(mode, pm, &opt);
            }
            QPixmapCache::insert(key, pm);
        }
        return pm;
    }

    class svgIconEngine : public QIconEngine
    {
    public:
        svgIconEngine(const QString &off, const QString &on) :
            off_(off), on_(on.isEmpty() ? off : on) {}

        void paint(QPainter *painter, const QRect &rect, QIcon::Mode mode, QIcon::State state) override
        {
            const qreal dpr = painter->device() ? painter->device()->devicePixelRatioF() : qApp->devicePixelRatio();
            painter->drawPixmap(rect, scaled(rect.size(), dpr, mode, state));
        }
        QPixmap pixmap(const QSize &size, QIcon::Mode mode, QIcon::State state) override
        {
            return scaled(size, 1.0, mode, state);
        }
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
        QPixmap scaledPixmap(const QSize &size, QIcon::Mode mode, QIcon::State state, qreal scale) override
        {
            return scaled(size, scale, mode, state);
        }
#endif
        QSize actualSize(const QSize &size, QIcon::Mode, QIcon::State) override
        {
            const int s = qMin(size.width(), size.height()); // the icons are square
            return QSize(s, s);
        }
        QIconEngine *clone() const override { return new svgIconEngine(*this); }
        QString key() const override { return QStringLiteral("colinsvg"); }

    private:
        // the artwork is chosen here, so every icon follows the light and dark mode
        QPixmap scaled(const QSize &size, qreal scale, QIcon::Mode mode, QIcon::State state) const
        {
            const int px = qRound(qMin(size.width(), size.height()) * scale); // device pixels
            QPixmap pm = render(state == QIcon::On ? on_ : off_, !appearance::isDark(), px, mode);
            pm.setDevicePixelRatio(scale);
            return pm;
        }

        QString off_, on_;
    };

} // namespace

QString colinIcons::svg(const QString &name, bool darkArt)
{
    return icondir_ + (darkArt ? "dark/" : "light/") + name + ".svg";
}

QIcon colinIcons::svgIcon(const QString &name, const QString &onName)
{
    return QIcon(new svgIconEngine(name, onName));
}

QPixmap colinIcons::pixmap(const QString &name, bool darkArt, int size)
{
    const qreal scale = qApp->devicePixelRatio();
    QPixmap pm = render(name, darkArt, qRound(size * scale));
    pm.setDevicePixelRatio(scale);
    return pm;
}

void colinIcons::showPixmap(QLabel *label, const std::function<QPixmap()> &pixmap)
{
    label->setPixmap(pixmap());
    QObject::connect(&appearance::instance(), &appearance::changed,
                     label, [=]()
                     { label->setPixmap(pixmap()); });
}

void colinIcons::load()
{
    node = svgIcon("node");
    beam = svgIcon("beam");
    bearingH = svgIcon("bearingH");
    bearingV = svgIcon("bearingV");
    bearingM = svgIcon("bearingM");
    bearingHV = svgIcon("bearingHV");
    bearingHM = svgIcon("bearingHM");
    bearingVM = svgIcon("bearingVM");
    bearingHVM = svgIcon("bearingHVM");
    jointM = svgIcon("joint");
    jointN = svgIcon("jointN");
    jointQ = svgIcon("jointQ");
    jointR = svgIcon("joint_r");
    loadN = svgIcon("load");
    moment = svgIcon("moment");
    loadU = svgIcon("ustload");
    loadD = svgIcon("dstload");
    loadI = svgIcon("istload");
    loadScale = svgIcon("load_scale");
    temp = svgIcon("temp");
    tempDiff = svgIcon("tempDiff");
    tempChange = svgIcon("tempChange");
    doubleL = svgIcon("doubleL");
    cross = svgIcon("close", "close_on");
    plus = svgIcon("plus", "plus_on");
    gridI = svgIcon("grid");
    catcher = svgIcon("magnet");
    undo = svgIcon("undo");
    redo = svgIcon("redo");
    copy = svgIcon("copy");
    paste = svgIcon("paste");
    cut = svgIcon("cut");
    select = svgIcon("select");
    move = svgIcon("move");
    calc = svgIcon("calc");
    window = svgIcon("window");
    windows = svgIcon("windows");
    link = svgIcon("link");
    sideBar = svgIcon("sidebar");
    zoom = svgIcon("zoom");
    zoomall = svgIcon("zoom_all");
    zoomin = svgIcon("zoom_in");
    zoomout = svgIcon("zoom_out");
    zoomrect = svgIcon("zoom_rect");
    zoomsel = svgIcon("zoom_sel");
    open = svgIcon("open");
    save = svgIcon("save");
    settings = svgIcon("settings");
    crossing = svgIcon("crossing");
    middle = svgIcon("middle");
    ortho_g = svgIcon("ortho_g");
    ortho_l = svgIcon("ortho_l");
    spring = svgIcon("spring");
    mat = svgIcon("mat");
    prof = svgIcon("prof");
    ok = svgIcon("ok");
    // the shortcut keys are painted at 32 x 32 pixels
    key_dark = render("key", true, 32);
    key = render("key", false, 32);
    placeholder = svgIcon("placeholder");
}

const QIcon &colinIcons::icon(const Colin::Action &a) const
{
    using namespace Colin;
    switch(a)
    {
    case drawNode:
        return node;
    case drawBeam:
        return beam;
    case drawBearing:
        return bearingV;
    case drawBearingH:
        return bearingH;
    case drawBearingV:
        return bearingV;
    case drawBearingM:
        return bearingM;
    case drawBearingHV:
        return bearingHV;
    case drawBearingHM:
        return bearingHM;
    case drawBearingVM:
        return bearingVM;
    case drawBearingHVM:
        return bearingHVM;
    case drawJoint:
        return jointM;
    case drawJointN:
        return jointN;
    case drawJointQ:
        return jointQ;
    case drawJointM:
        return jointM;
    case drawNLoad:
        return loadN;
    case drawMoment:
        return moment;
    case drawULoad:
        return loadU;
    case drawDLoad:
        return loadD;
    case drawILoad:
        return loadI;
    case drawTemp:
        return temp;
    case drawDoubleLoad:
        return doubleL;
    case drawSelec:
        return select;
    case drawMove:
        return move;
    case drawZoom:
        return zoom;
    case drawZoomIn:
        return zoomin;
    case drawZoomOut:
        return zoomout;
    case drawZoomAll:
        return zoomall;
    case drawZoomRect:
        return zoomrect;
    default:
        return placeholder;
    }
}

const QIcon &colinIcons::icon(const Colin::otherAction &a) const
{
    using namespace Colin;
    switch(a)
    {
    case Open:
        return open;
    case Save:
        return save;
    case Close:
        return cross;
    case Settings:
        return settings;
    case Grid:
        return gridI;
    case Snap:
        return catcher;
    case Undo:
        return undo;
    case Redo:
        return redo;
    case New:
        return plus;
    case Copy:
        return copy;
    case Cut:
        return cut;
    case Paste:
        return paste;
    case Calculate:
        return calc;
    case Window:
        return window;
    case Windows:
        return windows;
    case Link:
        return link;
    case SideBar:
        return sideBar;
    case Spring:
        return spring;
    case RightJoint:
        return jointR;
    case Material:
        return mat;
    case Profile:
        return prof;
    case Ok:
        return ok;
    case ScaleForces:
        return loadScale;
    default:
        return placeholder;
    }
}

const QIcon &colinIcons::icon(const catcher::CatchCases &c) const
{
    switch(c)
    {
    case catcher::CatchedNode:
        return node;
    case catcher::CatchedBeam:
        return beam;
    case catcher::CatchedGrid:
        return gridI;
    case catcher::CatchedCrossing:
        return crossing;
    case catcher::CatchedMiddle:
        return middle;
    case catcher::CatchedOrthoGlob:
        return ortho_g;
    case catcher::CatchedOrthoLokal:
        return ortho_l;
    case catcher::CatchedTemp:
        return temp;
    default:
        return placeholder;
    }
}

QPixmap colinIcons::icon(QString keyS) const
{
    const bool dark = !appearance::isDark(); // artwork
    QPixmap keypix;

    const QPixmap &Key = (dark ? key_dark : key);

    if(keyS == QObject::tr("Ctrl", "shortcuts | Control-Key") ||
       keyS == QObject::tr("Tab", "shortcuts | Tab-Key") ||
       keyS == QObject::tr("Backtab", "shortcuts | Backtab(Shift-Key+Tab-Key)"))
    {
        keypix = QPixmap(32 + 16, 32);
        keypix.fill(QColor(0, 0, 0, 0));
        QPainter p(&keypix);

        p.setClipRect(0, 0, 16, 32);
        p.drawPixmap(0, 0, 32, 32, Key);

        p.setClipRect(32 + 16 - 16, 0, 16, 32);
        p.drawPixmap(32 + 16 - 32, 0, 32, 32, Key);

        p.setClipRect(16, 0, 16, 32);
        p.drawPixmap(8, 0, 32, 32, Key);
    }
    else if(keyS == QObject::tr("Shift", "shortcuts | Shift-Key") ||
            keyS == QObject::tr("Space", "shortcuts | Space-Key"))
    {
        keypix = QPixmap(32 + 32, 32);
        keypix.fill(QColor(0, 0, 0, 0));
        QPainter p(&keypix);

        p.setClipRect(0, 0, 16, 32);
        p.drawPixmap(0, 0, 32, 32, Key);

        p.setClipRect(32 + 32 - 16, 0, 16, 32);
        p.drawPixmap(32 + 32 - 32, 0, 32, 32, Key);

        p.setClipRect(16, 0, 16, 32);
        p.drawPixmap(8, 0, 32, 32, Key);

        p.setClipRect(32, 0, 16, 32);
        p.drawPixmap(8 + 16, 0, 32, 32, Key);
    }
    else
    {
        keypix = Key;
    }

    QPainter p(&keypix);

    QLinearGradient grad(0, 0, 0, keypix.height());
    if(dark)
        p.setPen(QPen(darkBrush(grad), 1));
    else
        p.setPen(QPen(lightBrush(grad), 1));
    QFont f = p.font();
    f.setPixelSize(9);
    p.setFont(f);
    p.drawText(QRect(8, 4, keypix.width() - 8, keypix.height() - 8),
               keyS,
               Qt::AlignLeft | Qt::AlignTop);
    p.end();

    return keypix;
}

const QIcon &colinIcons::icon(const wgv_load::form &f) const
{
    switch(f)
    {
    case wgv_load::decreasingLinearLoad:
        return loadD;
    case wgv_load::increasingLinearLoad:
        return loadI;
    case wgv_load::tempChange:
        return tempChange;
    case wgv_load::tempDiffrence:
        return tempDiff;
    case wgv_load::uniformlyDistibutedLoad:
        return loadU;
    case wgv_load::nodeLoad:
        return loadN;
    case wgv_load::moment:
        return moment;
    case wgv_load::doubleLoadLeft:
    case wgv_load::doubleLoadRight:
        return doubleL;
    default:
        return placeholder;
    }
}

const QIcon &colinIcons::icon(const wgv_bearing::bearings &b) const
{
    Colin::Actions a = Colin::drawBearing;
    if((b & wgv_bearing::X) == wgv_bearing::X)
        a |= Colin::drawBearingH;
    if((b & wgv_bearing::Z) == wgv_bearing::Z)
        a |= Colin::drawBearingV;
    if((b & wgv_bearing::Phi) == wgv_bearing::Phi)
        a |= Colin::drawBearingM;
    return icon(Colin::Action(a.toInt()));
}

QPixmap colinIcons::icon(const QKeySequence &s) const
{
    const bool dark = !appearance::isDark(); // artwork
    const int dx = 10;

    // the shortcut as text
    QString sec = s.toString(QKeySequence::NativeText);

    // only the first sequence
    QStringList keylist = sec.split(",");

    // check for "++" like in "ctrl++" (zoom in)
    bool plus = false;
    if(keylist[0].contains("++"))
        plus = true;

    // split into single keys
    keylist = keylist[0].split("+");

    if(plus)
        keylist.append("+");

    keylist.removeAll("");

    // calculate the width
    int pixwidth = keylist.size() * 32 + (keylist.size() - 1) * dx;

    // some keys are wider than the others
    if(keylist.contains(QObject::tr("Shift", "shortcuts | Shift-Key")))
        pixwidth += 32;
    if(keylist.contains(QObject::tr("Space", "shortcuts | Space-Key")))
        pixwidth += 32;
    if(keylist.contains(QObject::tr("Ctrl", "shortcuts | Control-Key")))
        pixwidth += 16;
    if(keylist.contains(QObject::tr("Tab", "shortcuts | Tab-Key")))
        pixwidth += 16;
    if(keylist.contains(QObject::tr("Backtab", "shortcuts | Backtab(Shift-Key+Tab-Key)")))
        pixwidth += 16;

    QPixmap sequence(pixwidth, 32);

    // the key sequence is empty
    if(keylist.isEmpty())
        return sequence;

    // transparent background
    sequence.fill(QColor(0, 0, 0, 0));

    QPainter p(&sequence);

    // gradient for dark or light keys
    QLinearGradient grad(0, 0, 0, 32);
    if(dark)
        p.setPen(QPen(darkBrush(grad), 1));
    else
        p.setPen(QPen(lightBrush(grad), 1));

    // font size
    QFont f = p.font();
    f.setPixelSize(dx * 2);
    p.setFont(f);

    // position of the next key
    int wc = 0;

    // draw the single keys
    for(int i = 0; i < keylist.size(); i++)
    {
        QPixmap px = icon(keylist[i]);
        p.drawPixmap(wc, 0, px.width(), px.height(), px);

        // draw the "+"
        if(i != 0)
        {
            p.drawText(QRect(wc - dx, 0, dx, 32),
                       Qt::AlignCenter,
                       "+");
        }

        wc += px.width() + dx;
    }

    return sequence;
}

QIcon colinIcons::icon(const Colin::Color &c) const
{
    QPixmap pix(32, 32);
    pix.fill(viewPortSettings::instance().color(c));
    return QIcon(pix);
}

QBrush colinIcons::lightBrush(QLinearGradient &grad) const
{
    grad.setColorAt(0, QColor(230, 230, 230));
    grad.setColorAt(1, QColor(178, 178, 178));
    return QBrush(grad);
}
QBrush colinIcons::darkBrush(QLinearGradient &grad) const
{
    grad.setColorAt(0, QColor(30, 30, 30));
    grad.setColorAt(1, QColor(90, 90, 90));
    return QBrush(grad);
}
