// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef POLYNOM_H
#define POLYNOM_H

#include <cmath>
#include <QList>

namespace DiffOp
{
    enum Operator
    {
        dx
    };
}

template <int T>
class polynom
{
public:
    polynom() {}
    polynom(const double &a1, const double &a0)
    {
        Q_ASSERT(T == 1);
        a[0] = a0;
        a[1] = a1;
    }
    polynom(const double &a3, const double &a2, const double &a1, const double &a0)
    {
        Q_ASSERT(T == 3);
        a[0] = a0;
        a[1] = a1;
        a[2] = a2;
        a[3] = a3;
    }
    polynom(const double &a4, const double &a3, const double &a2, const double &a1, const double &a0)
    {
        Q_ASSERT(T == 4);
        a[0] = a0;
        a[1] = a1;
        a[2] = a2;
        a[3] = a3;
        a[4] = a4;
    }

    double operator()(const double &x) const
    {
        double p = 0;
        double xx = 1;
        for(int i = 0; i < T + 1; i++)
        {
            p += a[i] * xx;
            xx *= x;
        }
        return p;
    }

    polynom<(T < 1 ? 0 : T - 1)> operator/(DiffOp::Operator op) const
    {
        (void)op;
        polynom<(T < 1 ? 0 : T - 1)> differentiation;
        differentiation.a[0] = 0;
        for(int i = 0; i < T; i++)
            differentiation.a[i] = a[i + 1] * (i + 1);
        return differentiation;
    }

    polynom<T + 1> operator*(DiffOp::Operator op) const
    {
        (void)op;
        polynom<T + 1> integration;
        integration.a[0] = 0;
        for(int i = 1; i < T + 2; i++)
            integration.a[i] = a[i - 1] / i;
        return integration;
    }

    polynom<T> operator+(const polynom &p) const
    {
        polynom<T> sum;
        for(int i = 0; i < T + 1; i++)
            sum.a[i] = a[i] + p.a[i];
        return sum;
    }

    void operator+=(const polynom &p)
    {
        for(int i = 0; i < T + 1; i++)
            a[i] += p.a[i];
    }

    polynom<T> operator+(const double &P) const
    {
        polynom<T> sum = *this;
        sum.a[0] += P;
        return sum;
    }

    polynom<T> operator-(const double &P) const
    {
        polynom<T> diff = *this;
        diff.a[0] -= P;
        return diff;
    }

    polynom<T> operator*(const double &P) const
    {
        polynom<T> multi;
        for(int i = 0; i < T + 1; i++)
            multi.a[i] = a[i] * P;
        return multi;
    }

    polynom<T> operator/(const double &P) const
    {
        polynom<T> div;
        for(int i = 0; i < T + 1; i++)
            div.a[i] = a[i] / P;
        return div;
    }

    const double &max(const int &i) const
    {
        return max_[i];
    }

    void inline calcMax() {}

    double a[T + 1];
    double max_[T < 2 ? 0 : T - 1];
};

template <>
inline void polynom<2>::calcMax()
{
    max_[0] = -a[1] / 2 / a[2];
}
template <>
inline void polynom<3>::calcMax()
{
    const double d = a[2] * a[2] - 3 * a[3] * a[1];
    if(d <= 0) // with 0 it is no maximum, the curve goes on in the same direction
    {
        max_[0] = 0;
        max_[1] = 0;
        return;
    }
    // no difference of almost equal numbers, a[3] can be a rounding error instead of 0
    const double r = -a[2] - copysign(sqrt(d), a[2]);
    max_[0] = a[1] / r;
    max_[1] = r / 3 / a[3];
}

/* p(x) + amplitudeLeft * wave(l - x) + amplitudeRight * wave(x)
 *
 * A wave is sin(k*x) or cos(k*x), and sinh(k*x) or cosh(k*x) for factor > 0, with
 * k = sqrt(|factor|). These are the solutions of f'' = factor * f + polynom. One wave starts
 * at each end: a large sinh and cosh from the same end would cancel out.
 *
 * For factor = 0 the solution is a polynom<T>, the waves replace its two highest powers. */
template <int T>
struct PolynomAndSine
{
    double operator()(const double &x) const { return p(x) + amplitudeLeft * wave(l - x) + amplitudeRight * wave(x); }

    double wave(const double &x) const
    {
        const double kx = sqrt(fabs(factor)) * x;
        if(factor < 0)
            return isCosine ? cos(kx) : sin(kx);
        return isCosine ? cosh(kx) : sinh(kx);
    }

    PolynomAndSine<T - 1> operator/(DiffOp::Operator op) const
    {
        const double k = sqrt(fabs(factor)) * (isCosine && factor < 0 ? -1 : 1);
        return {p / op, -k * amplitudeLeft, k * amplitudeRight, factor, l, !isCosine};
    }

    // between 0 and l. Two that are closer than l / 32 can be missed, f is almost 0 between them
    QList<double> zeros() const
    {
        const PolynomAndSine &f = *this;
        QList<double> found;
        const int parts = 32;
        // not at the ends, a rounding error would move a zero there into the inside
        const auto position = [&](const int &i)
        { return l * qBound(1e-6, double(i) / parts, 1 - 1e-6); };
        for(int i = 0; i < parts; i++)
        {
            double left = position(i), right = position(i + 1);
            const bool sign = f(left) > 0;
            if(sign == (f(right) > 0))
                continue;
            for(int j = 0; j < 40; j++)
            {
                const double middle = (left + right) / 2;
                (sign == (f(middle) > 0) ? left : right) = middle;
            }
            found.append(left);
        }
        return found;
    }

    polynom<(T < 2 ? 0 : T - 2)> p;
    double amplitudeLeft, amplitudeRight;
    double factor, l;
    bool isCosine = false;
};

#endif // POLYNOM_H
