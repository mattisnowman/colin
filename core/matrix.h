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

#ifndef MATRIX_H
#define MATRIX_H

#include <cmath>
#include <QThread>
#include <vector>

/* A square matrix. cutAt() makes it smaller for solve(), the other elements are
 * still there. */
template <class T>
class quadmatrix
{
public:
    explicit quadmatrix(int n = 0) { setSize(n); }

    void setSize(int n) // all elements are 0
    {
        rows.assign(n, std::vector<T>(n));
        cutAt(n);
    }
    void cutAt(int before) { cutAt_ = before; }

    T *operator[](int i) { return rows[i].data(); }
    int fullSize() const { return rows.size(); }
    int size() const { return cutAt_; }
    void swap(int a, int b) { rows[a].swap(rows[b]); }

private:
    std::vector<std::vector<T>> rows;
    int cutAt_;
};

/* Solves a * x[i] = b[i] for all right hand sides at once. a and the b[i] are
 * overwritten, the solutions are written to x[i]. Returns false if there are
 * none: it is no exception, they end the program in the browser. Also if the
 * thread is asked to stop. */
template <class T>
bool solve(quadmatrix<T> &a, std::vector<std::vector<T>> &b, std::vector<std::vector<T>> &x)
{
    const int count = b.size();
    x.resize(count);
    T fak;
    for(int n = 0; n < a.size() - 1; n++)
    {
        if(QThread::currentThread()->isInterruptionRequested())
            return false;
        for(int m = n + 1; m < a.size(); m++)
        {
            if(fabs(a[m][n]) > fabs(a[n][n]))
            {
                a.swap(m, n);
                for(int i = 0; i < count; i++)
                    std::swap(b[i][m], b[i][n]);
            }
            if(m == a.size() - 1 && !(fabs(a[n][n]) >= 1e-05)) // also for nan
                return false;
        }
        int end = a.size(); // the rest of the row is 0, usually that is most of it
        while(a[n][end - 1] == 0)
            end--;
        for(int m = n + 1; m < a.size(); m++)
        {
            fak = a[m][n] / a[n][n];
            for(int o = n; o < end && fak != 0; o++)
                a[m][o] -= fak * a[n][o];
            for(int i = 0; i < count; i++)
                b[i][m] -= fak * b[i][n];
        }
    }
    for(int i = 0; i < count; i++)
    {
        x[i].resize(a.size());
        for(int n = a.size() - 1; n > -1; n--)
        {
            if(!(fabs(a[n][n]) >= 1e-05))
                return false;
            fak = 0;
            for(int m = a.size() - 1; m > n; m--)
                fak += x[i][m] * a[n][m];
            x[i][n] = (b[i][n] - fak) / a[n][n];
        }
    }
    return true;
}

#endif // MATRIX_H
