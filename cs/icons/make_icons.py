#!/usr/bin/env python3
"""Draws the icons of the shapes in the style of Colin and writes cs_icons.qrc.

All other icons are the ones of Colin. Like there, each icon is written with dark
and light artwork, and once more in small/ with heavier lines for small sizes."""

import math
import os

HERE = os.path.dirname(os.path.abspath(__file__))
VARIANTS = {'dark': ('#1e1e1e', '#5a5a5a', '#c8c8c8', 1), 'light': ('#e6e6e6', '#b2b2b2', '#000000', 0.45)}
RING = 2.5


def node(x, y):
    """a filled disc with a ring around it"""
    return ('<circle cx="%g" cy="%g" r="1.73" fill="INK" stroke="none"/>' % (x, y) +
            '<circle cx="%g" cy="%g" r="%g"/>' % (x, y, RING))


def outline(points, nodes):
    """a closed outline, its lines end at the rings of the nodes"""
    d = ''
    for i, (x0, y0) in enumerate(points):
        x1, y1 = points[(i + 1) % len(points)]
        length = math.hypot(x1 - x0, y1 - y0)
        ux, uy = (x1 - x0) / length * RING, (y1 - y0) / length * RING
        if (x0, y0) in nodes:
            x0, y0 = x0 + ux, y0 + uy
        if (x1, y1) in nodes:
            x1, y1 = x1 - ux, y1 - uy
        d += 'M%.2f %.2fL%.2f %.2f' % (x0, y0, x1, y1)
    return '<path d="%s" stroke-linecap="square"/>' % d + ''.join(node(*p) for p in nodes)


RECT = [(4, 25), (28, 25), (28, 7), (4, 7)]
POLYGON = [(4, 27), (28, 24), (22, 14), (25, 4), (8, 8)]
# the arc starts and ends at a ring
SECTOR = '<path d="M7.5 25L24.5 25M5 22.5L5 5.5M26.86 22.5A22 22 0 0 0 7.5 3.14"/>'

ICONS = {
    'rectangle': outline(RECT, [RECT[0], RECT[2]]),
    'circle': '<circle cx="16" cy="16" r="13"/>' + node(16, 16),
    'sector': SECTOR + node(5, 25) + node(27, 25) + node(5, 3),
    'polygon': outline(POLYGON, POLYGON),
    'hole': outline(RECT, []) + '<circle cx="16" cy="16" r="5" stroke-dasharray="2 1"/>',
}


# the scissors of Colin cut out a profile
PROFILE = [(8, 14), (24, 14), (24, 17), (17.5, 17), (17.5, 23.5), (24, 23.5), (24, 26.5), (8, 26.5), (8, 23.5), (14.5, 23.5), (14.5, 17), (8, 17)]
ICONS['cut_profile'] = (outline(PROFILE, []) +
                '<path d="M16.36 10L28.5 10A1.5 1.5 0 0 1 30 11.5L30 28.5A1.5 1.5 0 0 1 28.5 30L3.5 30A1.5 1.5 0 0 1 2 28.5L2 11.5A1.5 1.5 0 0 1 3.5 10L14.45 10" stroke-dasharray="2.5 0.5"/>'
                '<path d="M11.2 6.25A3.6 2.8 0 0 1 4 6.25A3.6 2.8 0 0 1 11.2 6.25ZM9.5 6.25A1.9 1.1 0 0 0 5.7 6.25A1.9 1.1 0 0 0 9.5 6.25Z" fill="INK" stroke="none"/>'
                '<path d="M10.1 8L15.75 9.65" stroke-linecap="round" stroke-width="1.4"/>'
                '<path d="M14 8.69L16 8.25L18 7.5L20 6.8L22 6.2L24 5.7L26 5.5L28 5.6L29.3 6L29.75 6.35L29.3 6.5L28 6.75L26 7.15L24 7.7L22 8.4L20 9.1L18 9.55L16 9.7L14 9.59Z" fill="INK" stroke-linejoin="round" stroke-width="0.5"/>')

# the same symbols as in Colin, with profiles and points instead of beams
ICONS['select_profile'] = ('<rect x="2" y="4" width="28" height="24" rx="2" stroke-dasharray="2.5 0.5"/>'
                           '<g transform="translate(16 16) scale(1.1) translate(-16 -20.25)">' + outline(PROFILE, []) + '</g>')
ICONS['point'] = node(9, 23) + '<path d="M11.5 23L28 23M9 20.5L9 4"/>'
ICONS['orthogonal'] = (node(5, 9) + node(27, 9) + '<path d="M7.5 9L24.5 9M5 11.5L5 28M5 23A14 14 0 0 0 19 9"/>'
                       '<circle cx="11" cy="15" r="1.4" fill="INK" stroke="none"/>')

# to add one, the plus is the one of Colin
PLUS = ('<path d="M26.16 20.44A0.6 0.6 0 0 0 26.76 21.04L30 21.04A0.8 0.8 0 0 1 30.8 21.84L30.8 25.36A0.8 0.8 0 0 1 30 26.16L26.76 26.16A0.6 0.6 0 0 0 26.16 26.76L26.16 30A0.8 0.8 0 0 1 25.36 30.8L21.84 30.8A0.8 0.8 0 0 1 21.04 30L21.04 26.76A0.6 0.6 0 0 0 20.44 26.16L17.2 26.16A0.8 0.8 0 0 1 16.4 25.36L16.4 21.84A0.8 0.8 0 0 1 17.2 21.04L20.44 21.04A0.6 0.6 0 0 0 21.04 20.44L21.04 17.2A0.8 0.8 0 0 1 21.84 16.4L25.36 16.4A0.8 0.8 0 0 1 26.16 17.2Z" fill="GREEN" stroke="none"/>')
for shape in ('rectangle', 'circle', 'sector', 'point'):
    ICONS[shape + '_plus'] = '<g transform="scale(0.62)">' + ICONS[shape] + '</g>' + PLUS


# what is drawn is added or subtracted
BIG = '<g transform="translate(16 16) scale(1.6) translate(-23.6 -23.6)">%s</g>'
ICONS['add'] = BIG % PLUS
ICONS['subtract'] = BIG % '<rect x="16.4" y="21.04" width="14.4" height="5.12" rx="0.8" fill="RED" stroke="none"/>'


# a profile and an arrow around it, counter-clockwise
def around(r, degrees):
    return '%.2f %.2f' % (16 + r * math.cos(math.radians(degrees)), 17 - r * math.sin(math.radians(degrees)))


ICONS['rotate'] = ('<g transform="rotate(-25 16 17)">' + outline([(10.5, 21), (21.5, 21), (21.5, 13), (10.5, 13)], []) + '</g>'
                   '<path d="M%sA12 12 0 1 0 %s" stroke-width="2.4"/>' % (around(12, -50), around(12, 192)) +
                   '<path d="M%sL%sL%sZ" fill="INK" stroke="none"/>' % (around(7.2, 195), around(16.8, 195), around(13.2, 228)))


# two boxes with a rounded corner between them
ICONS['round'] = ('<path d="M4 4L10.5 4L10.5 11.5A10 10 0 0 0 20.5 21.5L28 21.5L28 28L4 28Z"/>'
                  '<path d="M10.5 11.5A10 10 0 0 0 20.5 21.5" stroke-width="2.4"/>'
                  '<path d="M10.5 11.5L10.5 21.5L20.5 21.5" stroke-dasharray="2 1"/>')


# half of a profile is drawn, the other half is its mirror image
def symmetric(half, mirrored, axis):
    return ('<path d="%s" stroke-width="1.3" stroke-linecap="square"/>' % half +
            '<path d="%s" stroke-dasharray="2 1"/>' % mirrored +
            '<path d="%s" stroke-dasharray="4 1.2 1 1.2"/>' % axis)


ICONS['symmetric_x'] = symmetric('M11 14.5L11 9L4 9L4 4L28 4L28 9L21 9L21 14.5',
                                 'M11 17.5L11 23L4 23L4 28L28 28L28 23L21 23L21 17.5', 'M1.2 16L30.8 16')
ICONS['symmetric_y'] = symmetric('M17.5 4L28 4L28 9L21 9L21 23L28 23L28 28L17.5 28',
                                 'M14.5 4L4 4L4 9L11 9L11 23L4 23L4 28L14.5 28', 'M16 1.2L16 30.8')


# Like the node of Colin: solid, with an outline around it at the distance d
def profile(d):
    left, right, top, bottom, web, flange = 7.2 - d, 24.8 + d, 6.8 - d, 25.2 + d, 1.1 + d, 2.4 + 2 * d
    outer, inner = 0.3 + d, 2.6 - d  # radii
    points = [(left, top), (right, top), (right, top + flange), (16 + web, top + flange),
              (16 + web, bottom - flange), (right, bottom - flange), (right, bottom), (left, bottom),
              (left, bottom - flange), (16 - web, bottom - flange), (16 - web, top + flange), (left, top + flange)]
    path = ''
    for i, (x, y) in enumerate(points):
        (x0, y0), (x1, y1) = points[i - 1], points[(i + 1) % len(points)]
        concave = i in (3, 4, 9, 10)
        r = inner if concave else outer
        before, after = math.hypot(x - x0, y - y0), math.hypot(x1 - x, y1 - y)
        path += '%s%.2f %.2fA%.2f %.2f 0 0 %d %.2f %.2f' % ('L' if path else 'M', x + (x0 - x) / before * r, y + (y0 - y) / before * r,
                                                            r, r, not concave, x + (x1 - x) / after * r, y + (y1 - y) / after * r)
    return path + 'Z'


ICONS['colin-cs'] = '<path d="%s" fill="INK" stroke="none"/><path d="%s"/>' % (profile(0), profile(1.3))


def gradient(name, y0, y1, top, bottom):
    return ('<linearGradient id="%s" gradientUnits="userSpaceOnUse" x1="0" y1="%g" x2="0" y2="%g">'
            '<stop offset="0" stop-color="%s"/><stop offset="1" stop-color="%s"/></linearGradient>' % (name, y0, y1, top, bottom))


def write(name, art, variant, folder, width):
    top, bottom, shadow, opacity = VARIANTS[variant]
    lines = '<g fill="none" stroke="%s" stroke-width="' + str(width) + '">%s</g>'
    svg = ('<svg xmlns="http://www.w3.org/2000/svg" width="32" height="32" viewBox="0 0 32 32">\n'
           '<defs>' + gradient('ink', 0, 32, top, bottom) + gradient('green', 7.5, 32, '#1ee01e', '#00a300') +
           gradient('red', 18, 29, '#ff5a4e', '#c8140a') + '</defs>\n' +
           '<g transform="translate(0.45 0.6)" opacity="%g">' % opacity + lines % (shadow, art.replace('INK', shadow).replace('GREEN', shadow).replace('RED', shadow)) + '</g>\n' +
           lines % ('url(#ink)', art.replace('INK', 'url(#ink)').replace('GREEN', 'url(#green)').replace('RED', 'url(#red)')) + '\n</svg>\n')
    with open(os.path.join(HERE, variant, folder, name + '.svg'), 'w') as f:
        f.write(svg)


for variant in VARIANTS:
    os.makedirs(os.path.join(HERE, variant, 'small'), exist_ok=True)
    for name, art in ICONS.items():
        write(name, art, variant, '', 0.55)
        write(name, art, variant, 'small', 0.99)

files = sorted(os.path.relpath(os.path.join(d, f), HERE) for d, _, fs in os.walk(HERE) for f in fs if f.endswith('.svg'))
with open(os.path.join(HERE, 'cs_icons.qrc'), 'w') as f:
    f.write('<!-- written by make_icons.py -->\n<RCC>\n    <qresource prefix="/icons">\n')
    f.writelines('        <file>%s</file>\n' % name for name in files)
    f.write('    </qresource>\n</RCC>\n')
