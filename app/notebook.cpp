// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "notebook.h"

#include "unitsettings.h"

#include <cmath>
#include <QCache>
#include <QStaticText>

QString notebook::power(const int &exponent)
{
    static const QString digits = QString::fromUtf8("⁰¹²³⁴⁵⁶⁷⁸⁹");
    QString s = exponent < 0 ? "10⁻" : "10";
    for(const QChar &c : QString::number(qAbs(exponent)))
        s += digits.at(c.digitValue());
    return s;
}

QString notebook::typeset(QString s)
{
    const int e = s.indexOf('e');
    if(e >= 0)
        s = s.left(e) + "·" + notebook::power(s.mid(e + 1).toInt());
    return s.replace("-", "−");
}

// large numbers without decimals, and powers of 10 only if there are too many digits
QString notebook::number(const double &value, const int &moreDigits)
{
    const int digits = unitSettings::instance().precision() + 1 + moreDigits;
    const double size = fabs(value);
    const QString s = size >= pow(10, digits) - 0.5 && size < 1e7 ? QString::number(value, 'f', 0) : QString::number(value, 'g', digits); // 9999.6 is rounded up
    return typeset(s);
}

QString notebook::symbol(const QString &name, const QString &index)
{
    return "<i>" + name + "</i>" + (index.isEmpty() ? QString() : "<sub>" + index + "</sub>");
}

// the layout of HTML is slow, and the same names are needed again and again
static const QStaticText &staticText(const QString &html, const QFont &font)
{
    static QCache<std::pair<QFont, QString>, QStaticText> cache(5000);
    const std::pair key(font, html);
    QStaticText *t = cache.object(key);
    if(!t)
    {
        t = new QStaticText(html);
        t->setTextFormat(Qt::RichText);
        QTextOption option; // Qt would break long values into two lines
        option.setWrapMode(QTextOption::NoWrap);
        t->setTextOption(option);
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
