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

QPixmap colinIcons::icon(QString keyS) const
{
    const bool dark = !appearance::isDark(); // artwork
    QPixmap keypix;

    const QPixmap Key = render("key", dark, 32);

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
