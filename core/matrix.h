// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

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

// one step of the elimination: row n is subtracted from the ones below, they are 0 in column n then
template <class T>
void eliminate(quadmatrix<T> &a, std::vector<std::vector<T>> &b, const int &n)
{
    int end = a.size(); // the rest of the row is 0, usually that is most of it
    while(a[n][end - 1] == 0)
        end--;
    for(int m = n + 1; m < a.size(); m++)
    {
        const T factor = a[m][n] / a[n][n];
        if(factor == 0)
            continue;
        for(int o = n; o < end; o++)
            a[m][o] -= factor * a[n][o];
        for(std::vector<T> &right : b)
            right[m] -= factor * right[n];
    }
}

/* Solves a * x[i] = b[i] for all right hand sides at once. a and the b[i] are
 * overwritten, the solutions are written to x[i]. Returns false if there are
 * none, the pivot is then not larger than the rounding errors of a. It is no
 * exception, they end the program in the browser. Also if the thread is asked
 * to stop. */
template <class T>
bool solve(quadmatrix<T> &a, std::vector<std::vector<T>> &b, std::vector<std::vector<T>> &x, const T &roundingError)
{
    const int count = b.size();
    x.resize(count);
    for(int n = 0; n < a.size(); n++)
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
        }
        if(!(fabs(a[n][n]) > roundingError)) // also for nan
            return false;
        eliminate(a, b, n);
    }
    for(int i = 0; i < count; i++)
    {
        x[i].resize(a.size());
        for(int n = a.size() - 1; n > -1; n--)
        {
            T fak = 0;
            for(int m = a.size() - 1; m > n; m--)
                fak += x[i][m] * a[n][m];
            x[i][n] = (b[i][n] - fak) / a[n][n];
        }
    }
    return true;
}

// a is overwritten. The rows are not swapped as in solve(), that would change the signs of the pivots
template <class T>
bool isPositiveDefinite(quadmatrix<T> &a, const T &roundingError)
{
    std::vector<std::vector<T>> none;
    for(int n = 0; n < a.size(); n++)
    {
        if(QThread::currentThread()->isInterruptionRequested() || !(a[n][n] > roundingError))
            return false;
        eliminate(a, none, n);
    }
    return true;
}

#endif // MATRIX_H
