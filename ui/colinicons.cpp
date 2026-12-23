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
        explicit svgIconEngine(const QString &name) :
            off_(name), on_(QFile::exists(colinIcons::svg(name + "_on")) ? name + "_on" : name) {}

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

QIcon colinIcons::svgIcon(const QString &name)
{
    return QIcon(new svgIconEngine(name));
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

QIcon colinIcons::icon(const Colin::Action &a) const
{
    using namespace Colin;
    static const QMap<Colin::Action, QString> names = {
        {drawNode, "node"},
        {drawBeam, "beam"},
        {drawBearing, "bearingV"},
        {drawBearingH, "bearingH"},
        {drawBearingV, "bearingV"},
        {drawBearingM, "bearingM"},
        {drawBearingHV, "bearingHV"},
        {drawBearingHM, "bearingHM"},
        {drawBearingVM, "bearingVM"},
        {drawBearingHVM, "bearingHVM"},
        {drawJoint, "joint"},
        {drawJointN, "jointN"},
        {drawJointQ, "jointQ"},
        {drawJointM, "joint"},
        {drawNLoad, "load"},
        {drawMoment, "moment"},
        {drawULoad, "ustload"},
        {drawDLoad, "dstload"},
        {drawILoad, "istload"},
        {drawTemp, "temp"},
        {drawDoubleLoad, "doubleL"},
        {drawSelec, "select"},
        {drawMove, "move"},
        {drawZoom, "zoom"},
        {drawZoomIn, "zoom_in"},
        {drawZoomOut, "zoom_out"},
        {drawZoomAll, "zoom_all"},
        {drawZoomRect, "zoom_rect"}};
    return svgIcon(names.value(a, "placeholder"));
}

QIcon colinIcons::icon(const Colin::otherAction &a) const
{
    using namespace Colin;
    static const QMap<Colin::otherAction, QString> names = {
        {Open, "open"},
        {Save, "save"},
        {Close, "close"},
        {Settings, "settings"},
        {Grid, "grid"},
        {Snap, "magnet"},
        {Undo, "undo"},
        {Redo, "redo"},
        {New, "plus"},
        {Copy, "copy"},
        {Cut, "cut"},
        {Paste, "paste"},
        {Calculate, "calc"},
        {AutoCalculate, "autocalc"},
        {Window, "window"},
        {Windows, "windows"},
        {Link, "link"},
        {SideBar, "sidebar"},
        {Spring, "spring"},
        {RightJoint, "joint_r"},
        {Material, "mat"},
        {Profile, "prof"},
        {Ok, "ok"},
        {ScaleForces, "load_scale"}};
    return svgIcon(names.value(a, "placeholder"));
}

QIcon colinIcons::icon(const catcher::CatchCases &c) const
{
    static const QMap<int, QString> names = {
        {catcher::CatchedNode, "node"},
        {catcher::CatchedBeam, "beam"},
        {catcher::CatchedGrid, "grid"},
        {catcher::CatchedCrossing, "crossing"},
        {catcher::CatchedMiddle, "middle"},
        {catcher::CatchedOrthoGlob, "ortho_g"},
        {catcher::CatchedOrthoLokal, "ortho_l"},
        {catcher::CatchedTemp, "temp"}};
    return svgIcon(names.value(c.toInt(), "placeholder"));
}

// for the text on the keys
static QPen keyPen()
{
    const bool dark = !appearance::isDark(); // artwork
    QLinearGradient grad(0, 0, 0, 32);
    grad.setColorAt(0, dark ? QColor(30, 30, 30) : QColor(230, 230, 230));
    grad.setColorAt(1, dark ? QColor(90, 90, 90) : QColor(178, 178, 178));
    return QPen(QBrush(grad), 1);
}

QPixmap colinIcons::icon(const QString &key) const
{
    // some keys are wider than the others
    static const QMap<QString, int> widths = {
        {QObject::tr("Ctrl", "shortcuts | Control-Key"), 48},
        {QObject::tr("Tab", "shortcuts | Tab-Key"), 48},
        {QObject::tr("Backtab", "shortcuts | Backtab(Shift-Key+Tab-Key)"), 48},
        {QObject::tr("Shift", "shortcuts | Shift-Key"), 64},
        {QObject::tr("Space", "shortcuts | Space-Key"), 64}};
    const QPixmap normal = render("key", !appearance::isDark(), 32);
    QPixmap wide(widths.value(key, 32), 32);
    wide.fill(Qt::transparent);

    // both ends of the normal key, with its middle repeated in between
    QPainter p(&wide);
    for(int x = 0; x < wide.width(); x += 16)
        p.drawPixmap(x, 0, normal, x == 0 ? 0 : (x == wide.width() - 16 ? 16 : 8), 0, 16, 32);

    p.setPen(keyPen());
    QFont f = p.font();
    f.setPixelSize(9);
    p.setFont(f);
    p.drawText(QRect(8, 4, wide.width() - 8, 24), key, Qt::AlignLeft | Qt::AlignTop);
    return wide;
}

QIcon colinIcons::icon(const wgv_load::form &f) const
{
    static const QMap<wgv_load::form, QString> names = {
        {wgv_load::decreasingLinearLoad, "dstload"},
        {wgv_load::increasingLinearLoad, "istload"},
        {wgv_load::tempChange, "tempChange"},
        {wgv_load::tempDiffrence, "tempDiff"},
        {wgv_load::uniformlyDistibutedLoad, "ustload"},
        {wgv_load::nodeLoad, "load"},
        {wgv_load::moment, "moment"},
        {wgv_load::doubleLoadLeft, "doubleL"},
        {wgv_load::doubleLoadRight, "doubleL"}};
    return svgIcon(names.value(f, "placeholder"));
}

QIcon colinIcons::icon(const wgv_bearing::bearings &b) const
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
    const int dx = 10;

    // only the first sequence, with "+" as a key like in "Ctrl++" (zoom in)
    const QString text = QKeySequence(s[0]).toString(QKeySequence::NativeText);
    QStringList names = text.split("+", Qt::SkipEmptyParts);
    if(text.endsWith("+"))
        names.append("+");
    if(names.isEmpty())
        return QPixmap();

    QList<QPixmap> keys;
    int width = -dx;
    for(const QString &name : names)
    {
        keys.append(icon(name));
        width += keys.last().width() + dx;
    }

    QPixmap sequence(width, 32);
    sequence.fill(Qt::transparent);
    QPainter p(&sequence);
    p.setPen(keyPen());
    QFont f = p.font();
    f.setPixelSize(dx * 2);
    p.setFont(f);
    int x = 0; // position of the next key
    for(const QPixmap &key : keys)
    {
        p.drawPixmap(x, 0, key);
        if(x > 0)
            p.drawText(QRect(x - dx, 0, dx, 32), Qt::AlignCenter, "+");
        x += key.width() + dx;
    }
    return sequence;
}

QIcon colinIcons::icon(const Colin::Color &c) const
{
    QPixmap pix(32, 32);
    pix.fill(viewPortSettings::instance().color(c));
    return QIcon(pix);
}
