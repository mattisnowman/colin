// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef ELEMENT_H
#define ELEMENT_H

class Element
{
public:
    Element() = default;
    // copies are not selected and assigning a value keeps the selection, but elements
    // that move up in a list take it with them
    Element(const Element &) {}
    Element(Element &&) = default;
    Element &operator=(const Element &) { return *this; }
    Element &operator=(Element &&) = default;
    inline const bool &isSelected() const { return selec; }
    virtual void select(bool s = true) { selec = s; }

protected:
    bool selec = false;
};

#endif // ELEMENT_H
