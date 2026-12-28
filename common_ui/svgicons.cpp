// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "svgicons.h"

#include <QApplication>
#include <QFile>
#include <QIconEngine>
#include <QPainter>
#include <QPixmapCache>
#include <QStyle>
#include <QStyleOption>
#include <QSvgRenderer>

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
        QString file = svgIcons::svg("small/" + name, darkArt);
        if(px >= smallBelow || !QFile::exists(file))
            file = svgIcons::svg(name, darkArt);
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
            off_(name), on_(QFile::exists(svgIcons::svg(name + "_on")) ? name + "_on" : name) {}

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

QString svgIcons::svg(const QString &name, bool darkArt)
{
    return QString(":/icons/") + (darkArt ? "dark/" : "light/") + name + ".svg";
}

QIcon svgIcons::svgIcon(const QString &name)
{
    return QIcon(new svgIconEngine(name));
}

QIcon svgIcons::windowIcon(const QString &name)
{
    QIcon icon;
    for(int px : {16, 24, 32, 48, 64, 96, 128, 256})
    {
        QPixmap pm(px, px);
        pm.fill(Qt::transparent);
        QPainter p(&pm);
        p.setRenderHint(QPainter::Antialiasing);
        QLinearGradient paper(0, 0, 0, px);
        paper.setColorAt(0, QColor(255, 255, 255));
        paper.setColorAt(1, QColor(228, 228, 228));
        p.setBrush(paper);
        p.setPen(QPen(QColor(138, 138, 138), qMax(1.0, px / 50.0)));
        const qreal margin = px / 32.0;
        p.drawRoundedRect(QRectF(pm.rect()).adjusted(margin, margin, -margin, -margin), px * 0.19, px * 0.19);
        p.drawPixmap(0, 0, render(name, true, px));
        p.end();
        icon.addPixmap(pm);
    }
    return icon;
}

QPixmap svgIcons::pixmap(const QString &name, bool darkArt, int size)
{
    const qreal scale = qApp->devicePixelRatio();
    QPixmap pm = render(name, darkArt, qRound(size * scale));
    pm.setDevicePixelRatio(scale);
    return pm;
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

QPixmap svgIcons::key(const QString &name)
{
    // some keys are wider than the others
    static const QMap<QString, int> widths = {
        {QObject::tr("Ctrl", "shortcuts | Control-Key"), 48},
        {QObject::tr("Tab", "shortcuts | Tab-Key"), 48},
        {QObject::tr("Backtab", "shortcuts | Backtab(Shift-Key+Tab-Key)"), 48},
        {QObject::tr("Shift", "shortcuts | Shift-Key"), 64},
        {QObject::tr("Space", "shortcuts | Space-Key"), 64}};
    const QPixmap normal = render("key", !appearance::isDark(), 32);
    QPixmap wide(widths.value(name, 32), 32);
    wide.fill(Qt::transparent);

    // both ends of the normal key, with its middle repeated in between
    QPainter p(&wide);
    for(int x = 0; x < wide.width(); x += 16)
        p.drawPixmap(x, 0, normal, x == 0 ? 0 : (x == wide.width() - 16 ? 16 : 8), 0, 16, 32);

    p.setPen(keyPen());
    QFont f = p.font();
    f.setPixelSize(9);
    p.setFont(f);
    p.drawText(QRect(8, 4, wide.width() - 8, 24), name, Qt::AlignLeft | Qt::AlignTop);
    return wide;
}

QPixmap svgIcons::keys(const QKeySequence &s)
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
        keys.append(svgIcons::key(name));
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
