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
