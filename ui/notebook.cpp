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

#include "notebook.h"

#include "unitsettings.h"
#include "viewportsettings.h"

#include <cmath>
#include <QCache>
#include <QStaticText>

QFont notebook::font()
{
    QFont f;
    f.setPointSizeF(f.pointSizeF() * viewPortSettings::instance().textSize() / 100);
    if(viewPortSettings::instance().serif())
    {
        f.setFamilies({"STIX Two Text", "STIX", "Cambria", "Times New Roman", "DejaVu Serif"});
        f.setStyleHint(QFont::Serif);
        f.setPointSizeF(f.pointSizeF() * 1.15);
    }
    return f;
}

QString notebook::power(const int &exponent)
{
    static const QString digits = QString::fromUtf8("⁰¹²³⁴⁵⁶⁷⁸⁹");
    QString s = exponent < 0 ? "10⁻" : "10";
    for(const QChar &c : QString::number(qAbs(exponent)))
        s += digits.at(c.digitValue());
    return s;
}

static QString typeset(QString s)
{
    const int e = s.indexOf('e');
    if(e >= 0)
        s = s.left(e) + "·" + notebook::power(s.mid(e + 1).toInt());
    return s.replace("-", "−");
}

// large numbers without decimals, and powers of 10 only if there are too many digits
QString notebook::number(const double &value)
{
    const int digits = PRECISION + 1;
    const double size = fabs(value);
    const QString s = size >= pow(10, digits) - 0.5 && size < 1e7 ? QString::number(value, 'f', 0) : QString::number(value, 'g', digits); // 9999.6 is rounded up
    return typeset(s);
}

QString notebook::text(const double &value, const char &format)
{
    return typeset(unitSettings::instance().text(value, format));
}

QString notebook::symbol(const QString &name, const QString &index)
{
    return "<i>" + name + "</i>" + (index.isEmpty() ? QString() : "<sub>" + index + "</sub>");
}

// the layout of HTML is slow, and the same names are needed again and again
static const QStaticText &staticText(const QString &html, const QFont &font)
{
    static QCache<QString, QStaticText> cache(5000);
    const QString key = font.key() + html;
    QStaticText *t = cache.object(key);
    if(!t)
    {
        t = new QStaticText(html);
        t->setTextFormat(Qt::RichText);
        t->prepare(QTransform(), font);
        cache.insert(key, t);
    }
    return *t;
}

QSize notebook::size(const QString &html, const QFont &font)
{
    return staticText(html, font).size().toSize();
}

void notebook::draw(QPainter *p, const QRectF &rect, const QString &html)
{
    const QStaticText &t = staticText(html, p->font());
    QRectF box(QPointF(), t.size());
    box.moveCenter(rect.center());
    p->drawStaticText(box.topLeft(), t);
}
