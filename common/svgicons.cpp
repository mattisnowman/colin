// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "svgicons.h"

#include <QApplication>
#include <QFile>
#include <QPainter>
#include <QPixmapCache>
#include <QSvgRenderer>

static const QString colorPrefix = "color_";

QString svgIcons::colorIcon(const QColor &color)
{
    return colorPrefix + color.name(QColor::HexArgb).mid(1);
}

QString svgIcons::svg(const QString &name, bool darkArt)
{
    return QString(":/icons/") + (darkArt ? "dark/" : "light/") + name + ".svg";
}

QImage svgIcons::image(const QString &name, int size, bool darkArt, bool isOff)
{
    QImage img(size, size, QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::transparent);
    if(name.isEmpty())
        return img;
    QPainter p(&img);
    if(name.startsWith(colorPrefix))
    {
        p.scale(size / 24.0, size / 24.0);
        p.setBrush(QColor::fromString("#" + name.mid(colorPrefix.size())));
        p.drawRect(4, 4, 15, 15);
    }
    else
    {
        const QString small = svg("small/" + name, darkArt);
        QSvgRenderer(size < 40 && QFile::exists(small) ? small : svg(name, darkArt)).render(&p, QRectF(0, 0, size, size));
    }
    if(isOff)
    {
        p.setCompositionMode(QPainter::CompositionMode_DestinationIn);
        p.fillRect(img.rect(), QColor(0, 0, 0, 128));
    }
    return img;
}

QPixmap svgIcons::pixmap(const QString &name, int size, qreal pixelRatio)
{
    const bool darkArt = !appearance::isDark();
    const QString key = QString("%1:%2:%3:%4").arg(name).arg(size).arg(pixelRatio).arg(darkArt);
    QPixmap pm;
    if(!QPixmapCache::find(key, &pm))
    {
        pm = QPixmap::fromImage(image(name, qRound(size * pixelRatio), darkArt));
        pm.setDevicePixelRatio(pixelRatio);
        QPixmapCache::insert(key, pm);
    }
    return pm;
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
        p.drawImage(0, 0, image(name, px, true));
        p.end();
        icon.addPixmap(pm);
    }
    return icon;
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
    QFont f;
    f.setPixelSize(12);
    const int margin = 8, step = 16;
    const int width = (QFontMetrics(f).horizontalAdvance(name) + 2 * margin + step - 1) / step * step;
    const QPixmap normal = pixmap("key", 32);
    QPixmap wide(width, 32);
    wide.fill(Qt::transparent);

    // both ends of the normal key, with its middle repeated in between
    QPainter p(&wide);
    for(int x = 0; x < width; x += step)
        p.drawPixmap(x, 0, normal, x == 0 ? 0 : (x == width - step ? 16 : 8), 0, step, 32);

    p.setPen(keyPen());
    p.setFont(f);
    p.drawText(QRect(margin, 4, width - margin, 24), name, Qt::AlignLeft | Qt::AlignTop);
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
