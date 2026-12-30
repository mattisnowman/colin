#!/usr/bin/env python3
"""Generate Colin's icons as SVG.

Every icon is written twice:

    dark/<name>.svg   dark artwork for light backgrounds (toolbars, menus,
                      "dark" tooltip icons)
    light/<name>.svg  light artwork for dark backgrounds ("light" tooltip
                      icons)

and once more of each in dark/small/ and light/small/ for drawing at
32 pixels and below: the same drawing with its thin lines made heavier
(see SMALL_GAIN), as the original bitmaps drew every line a full pixel
wide.

icons.qrc lists them all as Qt resources;
it is compiled into the program, which finds them under :/icons/.

The drawings follow the original bitmap icons.

Metal parts (beams, nodes, plates, frames) are drawn by their outline: a
line of width OUTLINE that runs at distance GAP around the part.  Parts of
one object share one outline, which is never interrupted; it runs around
the union of the parts.  Where two parts meet, the outline turns through a
fillet, and every corner of it is rounded.  A beam is only its outline; a
node is a filled disc inside its outline.  A free beam end is cut by an
S-shaped line of two arcs.

The outline is one stroked path: the boundary of the union of the parts
grown to the middle of the band (MID), with the fillets, made of lines and
arcs.  Fillets are computed for each pair of parts.  Nothing is masked: what
a front layer hides is cut out of the paths behind it.

Symbols (arrows, the X, the profile) are "glyphs": a gradient fill without
outline.  Helper and diagram lines are single lines.  "Decor" are details
on top (hatching, ticks, text).  Overlapping objects are separate layers; a
later layer hides what lies behind it.  A copy of all ink, offset down and
to the right, is the shadow.

Coordinates are on a 32 x 32 grid; the SVGs scale to any size.

Usage: make_icons.py [output_dir]   (default: the directory of this script)
"""

import math
import os
import re
import sys

# ------------------------------------------------------------------ style

OUTLINE = 0.55          # width of the outline
GAP = 0.5               # free space between outline and part
OUT = GAP + OUTLINE     # how far the outline's outer edge lies from a part
NODE_R = 2.0            # radius of a node's disc
BEAM_W = 0.9            # a beam: 3.0 wide over its outline
THIN_W = -0.5           # a thin outlined part (rings, grid): 1.6 wide
LINE_W = 0.55           # single lines
SINGLE_W = -(GAP + OUT) + 0.04  # a single line that belongs to the outline (its sides meet)
FILLET = 2.7            # radius where beams and nodes meet (outer edge)
FILLET_THIN = 1.0       # the same for thin parts
CORNER = 0.6            # inner corners of outlined areas (outer edge)
CUT_DEG = 56.0          # each of the two arcs of a cut beam end
CUT_ROUND = 0.3         # rounding where the cut meets the beam's sides
SIZE = 32

# The ink gradients are the ones the old C++ code used (colinIcons::darkBrush
# and colinIcons::lightBrush), from top to bottom of the icon.
VARIANTS = {
    'dark': {
        'ink': ('#1e1e1e', '#5a5a5a'),
        'mid': ('#7c7c7c', '#a2a2a2'),
        'knock': ('#f2f2f2', '#d8d8d8'),
        'fade': '#2c2c2c',
        'shadow': ('#c8c8c8', 1.0),
    },
    'light': {
        'ink': ('#e6e6e6', '#b2b2b2'),
        'mid': ('#a0a0a0', '#7c7c7c'),
        'knock': ('#262626', '#404040'),
        'fade': '#d8d8d8',
        'shadow': ('#000000', 0.45),
    },
}
ACCENTS = {                       # (top, bottom[, where the gradient starts])
    'red': ('#ff1f1f', '#a40808', 7.5),
    'green': ('#1ee01e', '#00a300', 7.5),
    'yellow': ('#ffd23c', '#eba000', 7.5),
}
GRADIENT_Y = (0.0, 32.0)
SHADOW_OFFSET = (0.45, 0.6)
FONT = 'DejaVu Sans, Bitstream Vera Sans, Arial, Helvetica, sans-serif'


def num(v):
    s = '%.2f' % v
    s = s.rstrip('0').rstrip('.')
    return '0' if s in ('', '-0') else s


def pt(p):
    return num(p[0]) + ' ' + num(p[1])


# --------------------------------------------------------------- geometry

def add(a, b):
    return (a[0] + b[0], a[1] + b[1])


def sub(a, b):
    return (a[0] - b[0], a[1] - b[1])


def mul(a, f):
    return (a[0] * f, a[1] * f)


def dot(a, b):
    return a[0] * b[0] + a[1] * b[1]


def cross(a, b):
    return a[0] * b[1] - a[1] * b[0]


def dist(a, b):
    return math.hypot(a[0] - b[0], a[1] - b[1])


def norm(v):
    length = math.hypot(*v)
    return (v[0] / length, v[1] / length)


def perp(u):
    return (-u[1], u[0])


def polar(c, r, deg):
    """Point at angle deg (clockwise on screen, 0 = right) and radius r."""
    a = math.radians(deg)
    return (c[0] + r * math.cos(a), c[1] + r * math.sin(a))


def unit(deg):
    return polar((0, 0), 1, deg)


def lerp(a, b, t):
    return (a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t)


def arc_points(c, r, a0, a1, step=4.0):
    n = max(2, int(math.ceil(abs(a1 - a0) / step)) + 1)
    return [polar(c, r, a0 + (a1 - a0) * i / (n - 1)) for i in range(n)]


def intersect(p1, p2, p3, p4):
    d = (p1[0] - p2[0]) * (p3[1] - p4[1]) - (p1[1] - p2[1]) * (p3[0] - p4[0])
    a = p1[0] * p2[1] - p1[1] * p2[0]
    b = p3[0] * p4[1] - p3[1] * p4[0]
    return ((a * (p3[0] - p4[0]) - (p1[0] - p2[0]) * b) / d,
            (a * (p3[1] - p4[1]) - (p1[1] - p2[1]) * b) / d)


def seg_param(q, a, b):
    ab = sub(b, a)
    return dot(sub(q, a), ab) / dot(ab, ab)


def seg_dist(q, a, b):
    t = max(0.0, min(1.0, seg_param(q, a, b)))
    return dist(q, lerp(a, b, t))


def seg_seg_dist(a, b, c, d):
    d1, d2 = cross(sub(b, a), sub(c, a)), cross(sub(b, a), sub(d, a))
    d3, d4 = cross(sub(d, c), sub(a, c)), cross(sub(d, c), sub(b, c))
    if d1 * d2 < 0 and d3 * d4 < 0:
        return 0.0
    return min(seg_dist(a, c, d), seg_dist(b, c, d), seg_dist(c, a, b), seg_dist(d, a, b))


def inside(q, pts):
    hit = False
    for i in range(len(pts)):
        a, b = pts[i - 1], pts[i]
        if (a[1] > q[1]) != (b[1] > q[1]):
            if q[0] < a[0] + (q[1] - a[1]) * (b[0] - a[0]) / (b[1] - a[1]):
                hit = not hit
    return hit


def arc_center(p0, rx, ry, large, sweep, p1):
    """SVG arc (no x-axis rotation) to centre parameterisation."""
    x1p, y1p = (p0[0] - p1[0]) / 2, (p0[1] - p1[1]) / 2
    lam = x1p * x1p / (rx * rx) + y1p * y1p / (ry * ry)
    if lam > 1:
        rx, ry = rx * math.sqrt(lam), ry * math.sqrt(lam)
    num_ = rx * rx * ry * ry - rx * rx * y1p * y1p - ry * ry * x1p * x1p
    den = rx * rx * y1p * y1p + ry * ry * x1p * x1p
    co = math.sqrt(max(0.0, num_ / den)) if den else 0.0
    if large == sweep:
        co = -co
    cxp, cyp = co * rx * y1p / ry, -co * ry * x1p / rx
    cx, cy = cxp + (p0[0] + p1[0]) / 2, cyp + (p0[1] + p1[1]) / 2
    t1 = math.atan2((y1p - cyp) / ry, (x1p - cxp) / rx)
    t2 = math.atan2((-y1p - cyp) / ry, (-x1p - cxp) / rx)
    dt = t2 - t1
    if sweep and dt < 0:
        dt += 2 * math.pi
    if not sweep and dt > 0:
        dt -= 2 * math.pi
    return cx, cy, rx, ry, t1, dt


class Geo:
    """A path made of M/L/A/C/Z segments, with transforms.

    `circle` is (cx, cy, r) when the path is a circle; `poly` is
    (points, closed) when it is a polyline.
    """

    def __init__(self, segs, circle=None, poly=None):
        self.segs = segs
        self.circle = circle
        self.poly = poly

    def mapped(self, fn, flip):
        segs = []
        for s in self.segs:
            if s[0] in ('M', 'L'):
                segs.append((s[0], fn(s[1])))
            elif s[0] == 'A':
                _, rx, ry, large, sweep, p = s
                segs.append(('A', rx, ry, large, 1 - sweep if flip else sweep, fn(p)))
            elif s[0] == 'C':
                segs.append(('C', fn(s[1]), fn(s[2]), fn(s[3])))
            else:
                segs.append(s)
        circle = poly = None
        if self.circle:
            c = fn(self.circle[:2])
            circle = (c[0], c[1], self.circle[2])
        if self.poly:
            poly = ([fn(p) for p in self.poly[0]], self.poly[1])
        return Geo(segs, circle, poly)

    def d(self):
        out = []
        for s in self.segs:
            if s[0] in ('M', 'L'):
                out.append(s[0] + pt(s[1]))
            elif s[0] == 'A':
                _, rx, ry, large, sweep, p = s
                out.append('A%s %s 0 %d %d %s' % (num(rx), num(ry), large, sweep, pt(p)))
            elif s[0] == 'C':
                out.append('C%s %s %s' % (pt(s[1]), pt(s[2]), pt(s[3])))
            else:
                out.append('Z')
        return ''.join(out)

    def points(self):
        pts, cur, start = [], None, None
        for s in self.segs:
            if s[0] == 'M':
                cur = start = s[1]
                pts.append(cur)
            elif s[0] == 'L':
                cur = s[1]
                pts.append(cur)
            elif s[0] == 'A':
                _, rx, ry, large, sweep, p = s
                cx, cy, rx2, ry2, t1, dt = arc_center(cur, rx, ry, large, sweep, p)
                n = max(2, int(abs(dt) / 0.2))
                for i in range(1, n + 1):
                    t = t1 + dt * i / n
                    pts.append((cx + rx2 * math.cos(t), cy + ry2 * math.sin(t)))
                cur = p
            elif s[0] == 'C':
                p0, (p1, p2, p3) = cur, s[1:]
                for i in range(1, 13):
                    t = i / 12
                    u = 1 - t
                    pts.append((u**3 * p0[0] + 3 * u * u * t * p1[0] + 3 * u * t * t * p2[0] + t**3 * p3[0],
                                u**3 * p0[1] + 3 * u * u * t * p1[1] + 3 * u * t * t * p2[1] + t**3 * p3[1]))
                cur = p3
            else:
                cur = start
        if len(pts) > 1 and dist(pts[0], pts[-1]) < 1e-6:
            pts.pop()
        return pts


def poly_geo(pts, closed):
    pts = list(pts)
    segs = [('M', pts[0])] + [('L', p) for p in pts[1:]]
    if closed:
        segs.append(('Z',))
    return Geo(segs, poly=(pts, closed))


def circle_geo(c, r):
    x, y = c
    return Geo([('M', (x + r, y)), ('A', r, r, 0, 1, (x - r, y)),
                ('A', r, r, 0, 1, (x + r, y)), ('Z',)], circle=(x, y, r))


def ellipse_geo(c, rx, ry):
    x, y = c
    return Geo([('M', (x + rx, y)), ('A', rx, ry, 0, 1, (x - rx, y)),
                ('A', rx, ry, 0, 1, (x + rx, y)), ('Z',)])


def rrect_geo(x, y, w, h, r):
    if r <= 0:
        return poly_geo([(x, y), (x + w, y), (x + w, y + h), (x, y + h)], True)
    return Geo([('M', (x + r, y)), ('L', (x + w - r, y)), ('A', r, r, 0, 1, (x + w, y + r)),
                ('L', (x + w, y + h - r)), ('A', r, r, 0, 1, (x + w - r, y + h)),
                ('L', (x + r, y + h)), ('A', r, r, 0, 1, (x, y + h - r)),
                ('L', (x, y + r)), ('A', r, r, 0, 1, (x + r, y)), ('Z',)])


def round_corners(pts, convex, concave):
    """Closed polygon with its convex and concave corners rounded."""
    n = len(pts)
    orient = 1 if sum(cross(pts[i - 1], pts[i]) for i in range(n)) > 0 else -1
    segs = []
    for i in range(n):
        p0, p1, p2 = pts[i - 1], pts[i], pts[(i + 1) % n]
        d1, d2 = norm(sub(p1, p0)), norm(sub(p2, p1))
        cr = cross(d1, d2)
        r = concave if cr * orient < 0 else convex
        if abs(cr) < 1e-6 or r <= 0:
            segs.append(('L', p1))
            continue
        phi = math.acos(max(-1.0, min(1.0, dot(d1, d2))))
        t = min(r * math.tan(phi / 2), 0.45 * dist(p0, p1), 0.45 * dist(p1, p2))
        rr = t / math.tan(phi / 2)
        segs.append(('L', sub(p1, mul(d1, t))))
        segs.append(('A', rr, rr, 0, 1 if cr > 0 else 0, add(p1, mul(d2, t))))
    segs[0] = ('M', segs[0][1])
    segs.append(('Z',))
    return Geo(segs)


def round_concave(pts, r):
    """Closed polygon with its concave corners rounded by radius r."""
    n = len(pts)
    orient = 1 if sum(cross(pts[i - 1], pts[i]) for i in range(n)) > 0 else -1
    segs = []
    for i in range(n):
        p0, p1, p2 = pts[i - 1], pts[i], pts[(i + 1) % n]
        d1, d2 = norm(sub(p1, p0)), norm(sub(p2, p1))
        cr = cross(d1, d2)
        if cr * orient < -1e-6:
            phi = math.acos(max(-1.0, min(1.0, dot(d1, d2))))
            t = min(r * math.tan(phi / 2), 0.45 * dist(p0, p1), 0.45 * dist(p1, p2))
            rr = t / math.tan(phi / 2)
            segs.append(('L', sub(p1, mul(d1, t))))
            segs.append(('A', rr, rr, 0, 1 if cr > 0 else 0, add(p1, mul(d2, t))))
        else:
            segs.append(('L', p1))
    segs[0] = ('M', segs[0][1])
    segs.append(('Z',))
    return Geo(segs)


def map_paint(p, fn):
    if isinstance(p, tuple):
        return (p[0], fn(p[1]), fn(p[2])) + tuple(p[3:])
    return p


# -------------------------------------------------------------- elements

def attrs(fill=None, stroke=None, width=None, cap=None, join=None):
    a = []
    for k, v in (('fill', fill), ('stroke', stroke), ('stroke-linecap', cap), ('stroke-linejoin', join)):
        if v is not None:
            a.append('%s="%s"' % (k, v))
    if width is not None:
        a.append('stroke-width="%s"' % num(width))
    return ' '.join(a)


def path_el(d, **kw):
    if not d:
        return ''
    return '<path d="%s" %s/>' % (d, attrs(**kw))


def circle_el(c, r, **kw):
    return '<circle cx="%s" cy="%s" r="%s" %s/>' % (num(c[0]), num(c[1]), num(r), attrs(**kw))


def cut_cap(E, u, hw):
    """End piece of a beam of half width hw cut at E (u points outwards).

    Returns the point where the straight part ends, the cap's path and the
    stroke width that rounds its corners.
    """
    rc = min(CUT_ROUND, hw * 0.45)
    h = hw - rc
    n = perp(u)
    half = math.radians(CUT_DEG / 2)
    ra = (h / 2) / math.sin(half)
    amp = ra * (1 - math.cos(half))
    c = sub(E, mul(u, rc + amp))
    back = sub(c, mul(u, amp + 0.6))
    d = 'M%sL%sA%s %s 0 0 0 %sA%s %s 0 0 1 %sL%sZ' % (
        pt(add(back, mul(n, h))), pt(add(c, mul(n, h))), num(ra), num(ra), pt(c),
        num(ra), num(ra), pt(sub(c, mul(n, h))), pt(sub(back, mul(n, h))))
    return add(back, mul(u, 0.2)), d, 2 * rc


def flat_cap(E, u, hw):
    """Like cut_cap, for a straight end face (an open sleeve)."""
    rc = min(CUT_ROUND, hw * 0.45)
    h = hw - rc
    n = perp(u)
    c = sub(E, mul(u, rc))
    back = sub(c, mul(u, 0.6))
    d = 'M%sL%sL%sL%sZ' % (pt(add(back, mul(n, h))), pt(add(c, mul(n, h))), pt(sub(c, mul(n, h))),
                          pt(sub(back, mul(n, h))))
    return add(back, mul(u, 0.2)), d, 2 * rc


class Shape:
    """A part of the drawing.

    kind 'line': a stroke along the path, `w` wide (BEAM_W for a beam; a
    negative width for thin parts).  kind 'area': a closed region.

    ring=True: a metal part, drawn by its outline.  `core` paints the part
    itself (a node's disc), `fill` the inside of the outline (gray plates).
    `ends` says how an open line ends: 'cut' (S-shaped break), 'round',
    'butt', or 'auto' (cut when free, butt when inside another part).
    `fillet` is the radius where its outline meets another part's.

    ring=False: a glyph, painted with `core` and grown by `grow`; with
    `edge` only its contour is painted, a single line.  It hides what lies
    behind it out to the outer side of that line, or out to `hides` from
    its contour when given (0: lines behind run into the contour's middle).
    """

    def __init__(self, geo, kind, w=0.0, core=None, fill=None, ring=True, grow=0.0,
                 cap='round', join='round', ends=('auto', 'auto'), fillet=None, edge=0.0, inside=False,
                 hides=None):
        self.geo, self.kind, self.w = geo, kind, w
        self.inside, self.hides = inside, hides
        self.core, self.fill, self.ring, self.grow = core, fill, ring, grow
        self.cap, self.join, self.ends, self.edge = cap, join, tuple(ends), edge
        if fillet is None:
            fillet = FILLET if (kind == 'area' and geo.circle) or (kind == 'line' and w >= 0) else FILLET_THIN
        self.fillet = fillet
        self.end_kinds = None

    def mapped(self, fn, flip):
        return Shape(self.geo.mapped(fn, flip), self.kind, self.w, self.core, self.fill, self.ring,
                     self.grow, self.cap, self.join, self.ends, self.fillet, self.edge, self.inside,
                     self.hides)

    @property
    def reach(self):
        """How far out from its contour a glyph hides what lies behind it."""
        return self.grow + (self.edge / 2 if self.hides is None else self.hides)

    @property
    def open_poly(self):
        return self.kind == 'line' and self.geo.poly and not self.geo.poly[1]

    def el(self, off, paint=None, solid=False):
        """SVG of the shape grown by off.  Without paint, colours are
        inherited (outline groups and masks).  solid: the whole region,
        also of a glyph that is only painted as a contour."""
        g = self.geo
        if not self.ring and self.edge and not solid:
            if g.circle:
                return circle_el(g.circle[:2], g.circle[2], fill='none', stroke=paint, width=self.edge)
            return path_el(g.d(), fill='none', stroke=paint, width=self.edge, join=self.join, cap=self.cap)
        if self.kind == 'line':
            width = self.w + 2 * off
            if width <= 1e-6:
                return ''
            if g.circle:
                return circle_el(g.circle[:2], g.circle[2], fill='none', stroke=paint, width=width)
            if not self.ring or not self.open_poly:
                return path_el(g.d(), fill='none', stroke=paint, width=width, cap=self.cap, join=self.join)
            return self.line_el(off, width, paint)
        sw = 2 * off + (self.edge if solid else 0.0)
        if g.circle:
            return circle_el(g.circle[:2], g.circle[2] + sw / 2, fill=paint, stroke='none')
        if sw > 0:
            return path_el(g.d(), fill=paint, stroke=paint, width=sw, join=self.join)
        return path_el(g.d(), fill=paint, stroke='none')

    def line_el(self, off, width, paint):
        pts = list(self.geo.poly[0])
        hw = width / 2
        extra = []
        for k, (i, j) in enumerate(((0, 1), (-1, -2))):
            e, u = pts[i], norm(sub(pts[i], pts[j]))
            kind = self.end_kinds[k] if self.end_kinds else self.ends[k]
            if kind == 'cut':
                pts[i], d, sw = cut_cap(sub(e, mul(u, OUT - off)), u, hw)
                extra.append(path_el(d, fill=paint, stroke=paint, width=sw, join='round'))
            elif kind == 'round':
                extra.append(circle_el(e, hw, fill=paint, stroke='none'))
            elif kind == 'flat':
                pts[i], d, sw = flat_cap(sub(e, mul(u, OUT - off)), u, hw)
                extra.append(path_el(d, fill=paint, stroke=paint, width=sw, join='round'))
        d = poly_geo(pts, False).d()
        return path_el(d, fill='none', stroke=paint, width=width, cap='butt', join=self.join) + ''.join(extra)

    def outer(self):
        return self.el(OUT if self.ring else self.grow, solid=True)

    # parts for fillets: ('c', centre, radius, inner radius) and
    # ('s', a, b, half width, index); areas add ('p', points)
    def prims(self):
        g = self.geo
        if g.circle:
            c, r = g.circle[:2], g.circle[2]
            if self.kind == 'area':
                return [('c', c, r, 0.0)]
            return [('c', c, r + self.w / 2, r)]
        if self.kind == 'line' and g.poly:
            pts, closed = g.poly
            out = [('s', pts[i], pts[i + 1], self.w / 2, i) for i in range(len(pts) - 1)]
            if closed:
                out.append(('s', pts[-1], pts[0], self.w / 2, len(pts) - 1))
            if not closed and self.end_kinds:
                for k, e in enumerate((pts[0], pts[-1])):
                    if self.end_kinds[k] == 'round':
                        out.append(('c', e, self.w / 2, 0.0))
            if closed and self.inside:
                out.append(('p', pts))
            return out
        if self.kind == 'area':
            pts = g.points()
            out = [('s', pts[i - 1], pts[i], 0.0, i) for i in range(len(pts))]
            return out + [('p', pts)]
        return []


class Decor:
    """A detail drawn on top, without outline or shadow."""

    def __init__(self, geo, stroke=None, width=1.0, fill=None, cap='round', join='round',
                 dash=None, opacity=None, shadow=False):
        self.geo, self.stroke, self.width, self.fill = geo, stroke, width, fill
        self.cap, self.join, self.dash, self.opacity = cap, join, dash, opacity
        self.shadow = shadow    # casts a shadow after all

    def mapped(self, fn, flip):
        return Decor(self.geo.mapped(fn, flip), map_paint(self.stroke, fn), self.width,
                     map_paint(self.fill, fn), self.cap, self.join, self.dash, self.opacity, self.shadow)

    def el(self, paint_ref, d=None):
        a = ['fill="%s"' % (paint_ref(self.fill) if self.fill else 'none')]
        if self.stroke:
            a.append('stroke="%s" stroke-width="%s"' % (paint_ref(self.stroke), num(self.width)))
            a.append('stroke-linecap="%s" stroke-linejoin="%s"' % (self.cap, self.join))
            if self.dash:   # (on, off) or (on, off, offset)
                a.append('stroke-dasharray="%s"' % ' '.join(num(v) for v in self.dash[:2]))
                if len(self.dash) > 2:
                    a.append('stroke-dashoffset="%s"' % num(self.dash[2]))
        if self.opacity is not None:
            a.append('opacity="%s"' % num(self.opacity))
        g = self.geo
        if d is not None:
            return '<path d="%s" %s/>' % (d, ' '.join(a)) if d else ''
        if g.circle:
            return '<circle cx="%s" cy="%s" r="%s" %s/>' % (num(g.circle[0]), num(g.circle[1]), num(g.circle[2]), ' '.join(a))
        return '<path d="%s" %s/>' % (g.d(), ' '.join(a))


class Text:
    """A label (the calculator's keys and display)."""

    def __init__(self, pos, text, size, paint='ink', anchor='middle', weight='normal'):
        self.pos, self.text, self.size = pos, text, size
        self.paint, self.anchor, self.weight = paint, anchor, weight

    def mapped(self, fn, flip):
        return Text(fn(self.pos), self.text, self.size, self.paint, self.anchor, self.weight)

    def el(self, paint_ref, d=None):
        return ('<text x="%s" y="%s" font-family="%s" font-size="%s" font-weight="%s" '
                'text-anchor="%s" fill="%s">%s</text>'
                % (num(self.pos[0]), num(self.pos[1]), FONT, num(self.size), self.weight,
                   self.anchor, paint_ref(self.paint), self.text))


class Layer:
    def __init__(self, *items):
        self.items = list(flatten(items))

    @property
    def shapes(self):
        return [i for i in self.items if isinstance(i, Shape)]

    @property
    def rings(self):
        return [i for i in self.items if isinstance(i, Shape) and i.ring]

    @property
    def decor(self):
        return [i for i in self.items if not isinstance(i, Shape)]


def flatten(items):
    for i in items:
        if isinstance(i, (list, tuple)):
            yield from flatten(i)
        elif i is not None:
            yield i


# ---------------------------------------------------------------- fillets

def resolve_ends(layer):
    """'auto' ends become 'butt' inside another part, 'cut' when free."""
    rings = layer.rings
    for s in rings:
        if not s.open_poly:
            continue
        pts = s.geo.poly[0]
        kinds = []
        for k, e in enumerate((pts[0], pts[-1])):
            kind = s.ends[k]
            if kind == 'auto':
                kind = 'cut'
                for o in rings:
                    if o is not s and covers(o, e):
                        kind = 'butt'
                        break
            kinds.append(kind)
        s.end_kinds = tuple(kinds)


def covers(shape, q):
    g = shape.geo
    if g.circle:
        c, r = g.circle[:2], g.circle[2]
        if shape.kind == 'area':
            return dist(q, c) <= r + 0.05
        return abs(dist(q, c) - r) <= abs(shape.w) / 2 + 0.3
    if shape.kind == 'line' and g.poly:
        pts, closed = g.poly
        segs = list(zip(pts, pts[1:])) + ([(pts[-1], pts[0])] if closed else [])
        return any(seg_dist(q, a, b) <= shape.w / 2 + 0.05 for a, b in segs)
    if shape.kind == 'area':
        return inside(q, g.points())
    return False


def clearance(q, prim):
    if prim[0] == 'c':
        return dist(q, prim[1]) - (prim[2] + OUT)
    if prim[0] == 's':
        return seg_dist(q, prim[1], prim[2]) - (prim[3] + OUT)
    return -1.0 if inside(q, prim[1]) else 1e9


def candidates(p, q, f):
    """Centres of fillet circles of radius f touching both parts."""
    out = []
    if p[0] == 's' and q[0] == 'c':
        p, q = q, p
    if p[0] == 'c' and q[0] == 's':
        c, d1 = p[1], p[2] + OUT + f
        a, b, d2 = q[1], q[2], q[3] + OUT + f
        u = norm(sub(b, a))
        n, length = perp(u), dist(a, b)
        for s in (1, -1):
            p0 = add(a, mul(n, s * d2))
            w = sub(p0, c)
            bb, cc = dot(w, u), dot(w, w) - d1 * d1
            disc = bb * bb - cc
            if disc < 0:
                continue
            for t in (-bb + math.sqrt(disc), -bb - math.sqrt(disc)):
                if -1e-6 <= t <= length + 1e-6:
                    out.append(add(p0, mul(u, t)))
    elif p[0] == 's' and q[0] == 's':
        a1, b1, a2, b2 = p[1], p[2], q[1], q[2]
        u1, u2 = norm(sub(b1, a1)), norm(sub(b2, a2))
        if abs(cross(u1, u2)) < 0.08:
            return []
        for s1 in (1, -1):
            for s2 in (1, -1):
                o1 = add(a1, mul(perp(u1), s1 * (p[3] + OUT + f)))
                o2 = add(a2, mul(perp(u2), s2 * (q[3] + OUT + f)))
                c = intersect(o1, add(o1, u1), o2, add(o2, u2))
                t1, t2 = seg_param(c, a1, b1), seg_param(c, a2, b2)
                if -1e-6 <= t1 <= 1 + 1e-6 and -1e-6 <= t2 <= 1 + 1e-6:
                    out.append(c)
    return out


def touch(p, off, c):
    """Where a fillet circle at c touches part p at level off, and a point
    inside the part behind it."""
    if p[0] == 'c':
        u = norm(sub(c, p[1]))
        return add(p[1], mul(u, p[2] + off)), add(p[1], mul(u, p[3]))
    foot = lerp(p[1], p[2], seg_param(c, p[1], p[2]))
    return add(foot, mul(norm(sub(c, foot)), p[3] + off)), foot


def shares_node(o, p, q):
    """o is a beam segment running into the node circle of the fillet p-q."""
    circ = p if p[0] == 'c' else q if q[0] == 'c' else None
    return (circ is not None and o[0] == 's' and o is not p and o is not q
            and seg_dist(circ[1], o[1], o[2]) < circ[2])


def fillets(layer):
    """Fillets of the outlines in a layer: (centre, radius, part, part)."""
    shapes = [s for s in layer.rings]
    prims = [(si, p) for si, s in enumerate(shapes) for p in s.prims()]
    every = [p for _, p in prims]
    found = []
    for i in range(len(prims)):
        for j in range(i + 1, len(prims)):
            (si, p), (sj, q) = prims[i], prims[j]
            if p[0] == 'p' or q[0] == 'p' or (p[0] == 'c' and q[0] == 'c'):
                continue
            if si == sj:
                s = shapes[si]
                if not (p[0] == q[0] == 's' and s.kind == 'line') or s.w <= SINGLE_W:
                    continue
                k = len(s.geo.poly[0])
                step = abs(q[4] - p[4])
                if step != 1 and not (s.geo.poly[1] and step == k - 1):
                    continue
                f = s.fillet
            else:
                f = min(shapes[si].fillet, shapes[sj].fillet)
                if f <= 0:
                    continue
                # Beams meeting at a node turn over into the node's ring,
                # never into each other.
                if p[0] == q[0] == 's' and any(o[0] == 'c' and shares_node(p, o, o) and shares_node(q, o, o)
                                               for o in every):
                    continue
                if p[0] == 'c':
                    gap = seg_dist(p[1], q[1], q[2]) - p[2] - q[3]
                elif q[0] == 'c':
                    gap = seg_dist(q[1], p[1], p[2]) - q[2] - p[3]
                else:
                    gap = seg_seg_dist(p[1], p[2], q[1], q[2]) - p[3] - q[3]
                if gap > 2 * OUT - 0.05:
                    continue
            if f <= 0:
                continue
            for c in candidates(p, q, f):
                # In a tight corner the fillets of two beams on one node
                # overlap; both stay, and their union cuts each one off where
                # the circles cross (the original construction).
                if any(clearance(c, o) < f - 1e-3 and not (clearance(c, o) > -f and shares_node(o, p, q))
                       for o in every):
                    continue
                t1, _ = touch(p, OUT, c)
                t2, _ = touch(q, OUT, c)
                ang = abs(math.degrees(math.atan2(cross(sub(t1, c), sub(t2, c)), dot(sub(t1, c), sub(t2, c)))))
                if 2 < ang < 178 and not any(dist(c, o[0]) < 1e-3 for o in found):
                    found.append((c, f, p, q, shapes[si], shapes[sj]))
    return found


def seg_circle(a, b, c, r):
    """Where the segment a-b crosses the circle (c, r)."""
    d, f = sub(b, a), sub(a, c)
    A, B, C = dot(d, d), 2 * dot(f, d), dot(f, f) - r * r
    disc = B * B - 4 * A * C
    if A < 1e-12 or disc < 0:
        return []
    out = []
    for t in ((-B - math.sqrt(disc)) / (2 * A), (-B + math.sqrt(disc)) / (2 * A)):
        if -1e-9 <= t <= 1 + 1e-9:
            out.append(add(a, mul(d, t)))
    return out


def web(fil, off):
    """The region between a fillet and its two parts, at level off."""
    c, f, p, q = fil[:4]
    r = f + OUT - off
    t1, i1 = touch(p, off, c)
    t2, i2 = touch(q, off, c)
    sweep = 1 if cross(sub(t1, c), sub(t2, c)) > 0 else 0
    pts = [i2]
    if p[0] == q[0] == 's':
        x = intersect(p[1], p[2], q[1], q[2])
        if -0.05 <= seg_param(x, p[1], p[2]) <= 1.05 and -0.05 <= seg_param(x, q[1], q[2]) <= 1.05:
            pts.append(x)
    elif {p[0], q[0]} == {'s', 'c'}:
        # A thin line need not cover the corner between it and the circle:
        # take in the point where its middle crosses the circle.
        sg, ci = (p, q) if p[0] == 's' else (q, p)
        xs = seg_circle(sg[1], sg[2], ci[1], ci[2] + off)
        if xs:
            pts.append(min(xs, key=lambda v: dist(v, c)))
    pts.append(i1)
    return 'M%sA%s %s 0 0 %d %s%sZ' % (pt(t1), num(r), num(r), sweep, pt(t2),
                                       ''.join('L' + pt(v) for v in pts))


# ------------------------------------------------------- outline geometry
#
# An outline is one stroked path: the boundary of the union of the parts,
# each grown by MID (the middle of the outline band), with the fillets.  It
# is found by walking every region's boundary and keeping the stretches that
# lie outside all other regions; lines and arcs stay lines and arcs.  What a
# front layer hides is cut away the same way.

MID = (GAP + OUT) / 2
TAU = 2 * math.pi
STEP = 0.04             # sampling distance when walking a boundary


class LineC:
    closed = False

    def __init__(self, a, b):
        self.a, self.b = a, b

    def at(self, t):
        return lerp(self.a, self.b, t)

    def length(self):
        return dist(self.a, self.b)

    def svg(self, t0, t1):
        return 'L' + pt(self.at(t1))

    def flat(self):
        return [self.a, self.b]

    def reversed(self):
        return LineC(self.b, self.a)


class ArcC:
    """An arc of the axis-parallel ellipse around c, from angle a0 by da
    (radians, clockwise on screen)."""

    def __init__(self, c, rx, ry, a0, da):
        self.c, self.rx, self.ry, self.a0, self.da = c, rx, ry, a0, da
        self.closed = abs(abs(da) - TAU) < 1e-9

    def at(self, t):
        a = self.a0 + self.da * t
        return (self.c[0] + self.rx * math.cos(a), self.c[1] + self.ry * math.sin(a))

    def length(self):
        return max(self.rx, self.ry) * abs(self.da)

    def svg(self, t0, t1):
        span = self.da * (t1 - t0)
        if abs(span) > 0.99 * TAU:          # one SVG arc cannot turn full circle
            tm = (t0 + t1) / 2
            return self.svg(t0, tm) + self.svg(tm, t1)
        return 'A%s %s 0 %d %d %s' % (num(self.rx), num(self.ry), 1 if abs(span) > math.pi else 0,
                                      1 if span > 0 else 0, pt(self.at(t1)))

    def flat(self):
        n = max(2, int(abs(self.da) / 0.05) + 1)
        return [self.at(i / (n - 1)) for i in range(n)]

    def reversed(self):
        return ArcC(self.c, self.rx, self.ry, self.a0 + self.da, -self.da)

    def monotone(self):
        """Angle intervals over which y runs one way."""
        lo, hi = sorted((self.a0, self.a0 + self.da))
        cuts = [lo]
        k = math.ceil((lo - math.pi / 2) / math.pi)
        while math.pi / 2 + k * math.pi < hi:
            cuts.append(math.pi / 2 + k * math.pi)
            k += 1
        cuts.append(hi)
        return list(zip(cuts, cuts[1:]))


def _casteljau(p, t):
    p01, p12, p23 = lerp(p[0], p[1], t), lerp(p[1], p[2], t), lerp(p[2], p[3], t)
    p012, p123 = lerp(p01, p12, t), lerp(p12, p23, t)
    m = lerp(p012, p123, t)
    return (p[0], p01, p012, m), (m, p123, p23, p[3])


class CubicC:
    closed = False

    def __init__(self, p0, p1, p2, p3):
        self.p = (p0, p1, p2, p3)

    def at(self, t):
        p0, p1, p2, p3 = self.p
        u = 1 - t
        return (u ** 3 * p0[0] + 3 * u * u * t * p1[0] + 3 * u * t * t * p2[0] + t ** 3 * p3[0],
                u ** 3 * p0[1] + 3 * u * u * t * p1[1] + 3 * u * t * t * p2[1] + t ** 3 * p3[1])

    def flat(self):
        return [self.at(i / 24) for i in range(25)]

    def length(self):
        f = self.flat()
        return sum(dist(a, b) for a, b in zip(f, f[1:]))

    def svg(self, t0, t1):
        lo, hi = sorted((t0, t1))
        q = _casteljau(self.p, hi)[0]
        if lo > 0:
            q = _casteljau(q, lo / hi)[1]
        if t1 < t0:
            q = q[::-1]
        return 'C%s %s %s' % (pt(q[1]), pt(q[2]), pt(q[3]))

    def reversed(self):
        return CubicC(*self.p[::-1])


def geo_paths(geo):
    """The subpaths of a Geo as (curves, closed)."""
    if geo.circle:
        x, y, r = geo.circle
        return [([ArcC((x, y), r, r, 0.0, TAU)], True)]
    paths, curves, cur, start = [], [], None, None
    for s in geo.segs:
        if s[0] == 'M':
            if curves:
                paths.append((curves, False))
            curves, cur, start = [], s[1], s[1]
        elif s[0] == 'L':
            if dist(cur, s[1]) > 1e-9:
                curves.append(LineC(cur, s[1]))
            cur = s[1]
        elif s[0] == 'A':
            _, rx, ry, large, sweep, p = s
            cx, cy, rx2, ry2, t1, dt = arc_center(cur, rx, ry, large, sweep, p)
            curves.append(ArcC((cx, cy), rx2, ry2, t1, dt))
            cur = p
        elif s[0] == 'C':
            curves.append(CubicC(cur, s[1], s[2], s[3]))
            cur = s[3]
        else:
            if dist(cur, start) > 1e-9:
                curves.append(LineC(cur, start))
            paths.append((curves, True))
            curves, cur = [], start
    if curves:
        paths.append((curves, False))
    return paths


def loop_area(curves):
    pts = [p for c in curves for p in c.flat()[:-1]]
    return sum(cross(pts[i - 1], pts[i]) for i in range(len(pts))) / 2


class Region:
    """A closed region: loops of curves (outer loops with positive area,
    holes negative) and an exact inside test."""

    def __init__(self, loops):
        self.loops = loops
        pts = [p for l in loops for c in l for p in c.flat()]
        self.box = (min(p[0] for p in pts), min(p[1] for p in pts),
                    max(p[0] for p in pts), max(p[1] for p in pts))

    def near(self, q):
        b = self.box
        return b[0] - 1e-3 <= q[0] <= b[2] + 1e-3 and b[1] - 1e-3 <= q[1] <= b[3] + 1e-3

    def meets(self, o):
        a, b = self.box, o.box
        return a[0] <= b[2] + 1e-3 and b[0] <= a[2] + 1e-3 and a[1] <= b[3] + 1e-3 and b[1] <= a[3] + 1e-3


class Disc(Region):
    def __init__(self, c, r):
        self.c, self.r = c, r
        Region.__init__(self, [[ArcC(c, r, r, 0.0, TAU)]])

    def contains(self, q):
        return (q[0] - self.c[0]) ** 2 + (q[1] - self.c[1]) ** 2 < self.r * self.r


class EllipseR(Region):
    def __init__(self, c, rx, ry, inner=None):
        self.c, self.rx, self.ry, self.inner = c, rx, ry, inner
        loops = [[ArcC(c, rx, ry, 0.0, TAU)]]
        if inner:
            loops.append([ArcC(c, inner[0], inner[1], 0.0, -TAU)])
        Region.__init__(self, loops)

    def contains(self, q):
        dx, dy = q[0] - self.c[0], q[1] - self.c[1]
        if (dx / self.rx) ** 2 + (dy / self.ry) ** 2 >= 1:
            return False
        return not self.inner or (dx / self.inner[0]) ** 2 + (dy / self.inner[1]) ** 2 > 1


def annulus(c, r0, r1):
    return EllipseR(c, r1, r1, (r0, r0)) if r0 > 1e-6 else Disc(c, r1)


class LoopR(Region):
    """A region bounded by one loop of lines, arcs and cubics."""

    def __init__(self, curves):
        if loop_area(curves) < 0:
            curves = [c.reversed() for c in reversed(curves)]
        Region.__init__(self, [curves])
        self.parts = []
        for c in curves:
            if isinstance(c, LineC):
                self.parts.append(('l', c.a, c.b))
            elif isinstance(c, ArcC):
                for lo, hi in c.monotone():
                    self.parts.append(('a', c, lo, hi))
            else:
                f = c.flat()
                self.parts += [('l', a, b) for a, b in zip(f, f[1:])]

    def contains(self, q):
        if not self.near(q):
            return False
        x, y = q
        hit = False
        for part in self.parts:
            if part[0] == 'l':
                a, b = part[1], part[2]
                if (a[1] > y) != (b[1] > y) and x < a[0] + (y - a[1]) * (b[0] - a[0]) / (b[1] - a[1]):
                    hit = not hit
                continue
            c, lo, hi = part[1], part[2], part[3]
            ylo, yhi = c.c[1] + c.ry * math.sin(lo), c.c[1] + c.ry * math.sin(hi)
            if (ylo > y) == (yhi > y):
                continue
            s = max(-1.0, min(1.0, (y - c.c[1]) / c.ry))
            base = math.asin(s)
            for a in (base, math.pi - base):
                a += TAU * math.ceil((lo - a) / TAU - 1e-9)
                if a <= hi + 1e-9:
                    if x < c.c[0] + c.rx * math.cos(a):
                        hit = not hit
                    break
        return hit


class SectorR(LoopR):
    """The band r0..r1 around c over the angles a0..a0+da."""

    def __init__(self, c, r0, r1, a0, da):
        self.c, self.r0, self.r1 = c, max(r0, 0.0), r1
        self.lo, self.hi = sorted((a0, a0 + da))
        outer = ArcC(c, r1, r1, a0, da)
        if self.r0 > 1e-6:
            inner = ArcC(c, self.r0, self.r0, a0 + da, -da)
            curves = [outer, LineC(outer.at(1), inner.at(0)), inner, LineC(inner.at(1), outer.at(0))]
        else:
            curves = [outer, LineC(outer.at(1), c), LineC(c, outer.at(0))]
        LoopR.__init__(self, curves)

    def contains(self, q):
        d2 = (q[0] - self.c[0]) ** 2 + (q[1] - self.c[1]) ** 2
        if not self.r0 ** 2 < d2 < self.r1 ** 2:
            return False
        a = math.atan2(q[1] - self.c[1], q[0] - self.c[0])
        a += TAU * math.ceil((self.lo - a) / TAU)
        return a < self.hi


class WebR(LoopR):
    """The region between a fillet circle and the two parts it joins."""

    def __init__(self, curves, poly, c, r):
        LoopR.__init__(self, curves)
        self.poly, self.c, self.r = poly, c, r

    def contains(self, q):
        return self.near(q) and dist(q, self.c) > self.r and inside(q, self.poly)


def quad(a, b, hw):
    n = mul(perp(norm(sub(b, a))), hw)
    return LoopR([LineC(add(a, n), add(b, n)), LineC(add(b, n), sub(b, n)),
                  LineC(sub(b, n), sub(a, n)), LineC(sub(a, n), add(a, n))])


def end_curves(e, v, kind, hw, g):
    """The edge across a line's end at e (v points out of the line), from
    the left of v to its right, for the line grown to half width hw at
    level g."""
    nn = perp(v)
    if kind == 'cut':
        E = sub(e, mul(v, OUT - g))
        half = math.radians(CUT_DEG / 2)
        ra = (hw / 2) / math.sin(half)
        c = sub(E, mul(v, ra * (1 - math.cos(half))))
        p0, p2 = add(c, mul(nn, hw)), sub(c, mul(nn, hw))
        arcs = []
        for q0, q1, sweep in ((p0, c, 0), (c, p2, 1)):
            cx, cy, rx, ry, a0, da = arc_center(q0, ra, ra, 0, sweep, q1)
            arcs.append(ArcC((cx, cy), rx, ry, a0, da))
        return p0, p2, arcs
    if kind == 'flat':
        e = sub(e, mul(v, OUT - g))
    p0, p2 = add(e, mul(nn, hw)), sub(e, mul(nn, hw))
    return p0, p2, [LineC(p0, p2)]


def line_regions(pts, closed, hw, g, ends=('butt', 'butt'), join='round'):
    """A polyline of half width hw: one region per segment, with its ends,
    and the joins."""
    out = []
    segs = list(zip(pts, pts[1:])) + ([(pts[-1], pts[0])] if closed else [])
    segs = [(a, b) for a, b in segs if dist(a, b) > 1e-9]
    for i, (a, b) in enumerate(segs):
        u = norm(sub(b, a))
        ka = 'butt' if closed or i > 0 else ends[0]
        kb = 'butt' if closed or i < len(segs) - 1 else ends[1]
        s0, s1, start = end_curves(a, mul(u, -1), ka, hw, g)
        e0, e1, finish = end_curves(b, u, kb, hw, g)
        out.append(LoopR(start + [LineC(s1, e0)] + finish + [LineC(e1, s0)]))
    corners = list(range(len(segs))) if closed else list(range(1, len(segs)))
    for k in corners:
        (a, v), (_, b) = segs[k - 1], segs[k]
        if join == 'round':
            out.append(Disc(v, hw))
            continue
        d1, d2 = norm(sub(v, a)), norm(sub(b, v))
        side = 1 if cross(d1, d2) < 0 else -1
        p1, p2 = add(v, mul(perp(d1), side * hw)), add(v, mul(perp(d2), side * hw))
        if abs(cross(d1, d2)) < 1e-9:
            continue
        m = intersect(p1, add(p1, d1), p2, add(p2, d2))
        if join == 'miter' and dist(m, v) <= 4 * hw:
            out.append(LoopR([LineC(v, p1), LineC(p1, m), LineC(m, p2), LineC(p2, v)]))
        else:
            out.append(LoopR([LineC(v, p1), LineC(p1, p2), LineC(p2, v)]))
    if not closed:
        for k, e in ((0, pts[0]), (1, pts[-1])):
            if ends[k] == 'round':
                out.append(Disc(e, hw))
            elif ends[k] == 'square':
                d = norm(sub(e, pts[1] if k == 0 else pts[-2]))
                out.append(quad(e, add(e, mul(d, hw)), hw))
    return out


def ellipse_of(paths):
    if len(paths) == 1 and paths[0][1] and all(isinstance(c, ArcC) for c in paths[0][0]):
        cs = paths[0][0]
        if all(dist(c.c, cs[0].c) < 1e-6 and abs(c.rx - cs[0].rx) < 1e-6 and abs(c.ry - cs[0].ry) < 1e-6
               for c in cs):
            return cs[0]
    return None


def area_regions(geo, g):
    """A closed shape grown by g."""
    if geo.circle:
        x, y, r = geo.circle
        return [Disc((x, y), r + g)] if r + g > 1e-6 else []
    paths = geo_paths(geo)
    e = ellipse_of(paths)
    if e:
        return [EllipseR(e.c, e.rx + g, e.ry + g)]
    out = []
    for curves, _ in paths:
        out.append(LoopR(curves))
        if g <= 1e-9:
            continue
        for c in curves:
            if isinstance(c, LineC):
                out.append(quad(c.a, c.b, g))
            elif isinstance(c, ArcC) and abs(c.rx - c.ry) < 1e-9:
                out.append(SectorR(c.c, c.rx - g, c.rx + g, c.a0, c.da))
            else:
                f = c.flat()
                out += [quad(a, b, g) for a, b in zip(f, f[1:])] + [Disc(p, g) for p in f[1:-1]]
            out.append(Disc(c.at(0), g))
    return out


def stroke_regions(geo, hw, cap, join):
    """A stroked path of half width hw."""
    out = []
    for curves, closed in geo_paths(geo):
        e = ellipse_of([(curves, closed)]) if closed else None
        if e and len(curves) <= 2:
            if hw >= min(e.rx, e.ry):
                out.append(EllipseR(e.c, e.rx + hw, e.ry + hw))
            else:
                out.append(EllipseR(e.c, e.rx + hw, e.ry + hw, (e.rx - hw, e.ry - hw)))
            continue
        pts = []
        for c in curves:
            f = c.flat()
            pts += f if not pts else f[1:]
        if closed and dist(pts[0], pts[-1]) < 1e-9:
            pts.pop()
        out += line_regions(pts, closed, hw, 0.0, (cap, cap), join)
    return out


def shape_regions(s, g):
    """An outlined part grown by g (g = 0: the part itself)."""
    if s.kind == 'area':
        return area_regions(s.geo, g)
    hw = s.w / 2 + g
    if hw <= 1e-6:
        return []
    if s.geo.circle:
        x, y, r = s.geo.circle
        return [annulus((x, y), r - hw, r + hw)]
    pts, closed = s.geo.poly
    out = line_regions(pts, closed, hw, g, s.end_kinds or s.ends)
    if closed and s.inside:
        out.append(LoopR([LineC(pts[i - 1], pts[i]) for i in range(len(pts))]))
    return out


def glyph_regions(s, g):
    """A glyph as it covers what lies behind it, grown by g."""
    if s.kind == 'line':
        return stroke_regions(s.geo, s.w / 2 + g, s.cap, s.join)
    return area_regions(s.geo, g)


def web_region(fil, g):
    c, f, p, q = fil[:4]
    r = f + OUT - g
    t1, i1 = touch(p, g, c)
    t2, i2 = touch(q, g, c)
    poly = [t1, t2, i2]
    if p[0] == q[0] == 's':
        x = intersect(p[1], p[2], q[1], q[2])
        if -0.05 <= seg_param(x, p[1], p[2]) <= 1.05 and -0.05 <= seg_param(x, q[1], q[2]) <= 1.05:
            poly.append(x)
    elif {p[0], q[0]} == {'s', 'c'}:
        # A thin line need not cover the corner between it and the circle:
        # take in the point where its middle crosses the circle's edge.
        sg, ci = (p, q) if p[0] == 's' else (q, p)
        xs = seg_circle(sg[1], sg[2], ci[1], ci[2] + g)
        if xs:
            poly.append(min(xs, key=lambda v: dist(v, c)))
    poly.append(i1)
    a1 = math.atan2(t1[1] - c[1], t1[0] - c[0])
    a2 = math.atan2(t2[1] - c[1], t2[0] - c[0])
    da = (a2 - a1 + math.pi) % TAU - math.pi
    curves = [ArcC(c, r, r, a1, da)] + [LineC(poly[k], poly[k + 1]) for k in range(1, len(poly) - 1)]
    curves.append(LineC(poly[-1], t1))
    return WebR(curves, poly, c, r)


# Walking boundaries ---------------------------------------------------------

def keep_intervals(curve, keep):
    """The parameter intervals of curve where keep(point) holds."""
    n = max(4, int(curve.length() / STEP) + 2)
    ts = [i / (n - 1) for i in range(n)]
    ks = [keep(curve.at(t)) for t in ts]
    out, start = [], 0.0 if ks[0] else None
    for i in range(1, n):
        if ks[i] == ks[i - 1]:
            continue
        lo, hi = ts[i - 1], ts[i]
        for _ in range(50):
            mid = (lo + hi) / 2
            if keep(curve.at(mid)) == ks[i - 1]:
                lo = mid
            else:
                hi = mid
        x = (lo + hi) / 2
        if ks[i]:
            start = x
        else:
            out.append((start, x))
            start = None
    if start is not None:
        out.append((start, 1.0))
    return [(a, b) for a, b in out if b - a > 1e-9]


def _outside(regions, q):
    return not any(r.contains(q) for r in regions)


def union_pieces(regions, hide=()):
    """Boundary pieces of the union of regions, minus what hide covers."""
    pieces = []
    for i, r in enumerate(regions):
        others = [o for j, o in enumerate(regions) if j != i and o.meets(r)] + [o for o in hide if o.meets(r)]

        def keep(q, others=others):
            return _outside(others, q)
        for loop in r.loops:
            for c in loop:
                pieces += [(c, a, b) for a, b in keep_intervals(c, keep)]
    return pieces


def fill_pieces(regions, hide):
    """Boundary pieces of the union of regions minus the union of hide."""
    pieces = union_pieces(regions, hide)
    for i, h in enumerate(hide):
        inner = [r for r in regions if r.meets(h)]
        if not inner:
            continue
        others = [o for j, o in enumerate(hide) if j != i and o.meets(h)]

        def keep(q, inner=inner, others=others):
            return not _outside(inner, q) and _outside(others, q)
        for loop in h.loops:
            for c in loop:
                pieces += [(c, b, a) for a, b in keep_intervals(c, keep)]
    return pieces


def clip_pieces(geo, hide):
    """The parts of a path outside the regions in hide."""
    pieces = []
    for curves, _ in geo_paths(geo):
        for c in curves:
            pieces += [(c, a, b) for a, b in keep_intervals(c, lambda q: _outside(hide, q))]
    return pieces


def chain(pieces, tol=5e-2):
    """Join pieces end to start: [(pieces, closed)].  tol bridges the specks
    missing where the short lines of an arc meet (swoosh)."""
    n = len(pieces)
    heads = [c.at(a) for c, a, b in pieces]
    tails = [c.at(b) for c, a, b in pieces]
    succ, taken = {}, set()
    for i in range(n):
        best = None
        for j in range(n):
            if j in taken:
                continue
            d = dist(tails[i], heads[j])
            if d < tol and (best is None or d < best[0]):
                best = (d, j)
        if best:
            succ[i] = best[1]
            taken.add(best[1])
    out, seen = [], set()
    for start in [i for i in range(n) if i not in taken] + list(range(n)):
        if start in seen:
            continue
        run, i = [], start
        while i is not None and i not in seen:
            seen.add(i)
            run.append(pieces[i])
            i = succ.get(i)
        out.append((run, i == start))
    return out


def merge(run):
    out = []
    for c, a, b in run:
        if out:
            pc, pa, pb = out[-1]
            if pc is c and abs(pb - a) < 1e-9:
                out[-1] = (c, pa, b)
                continue
            if pc is c and c.closed and b > a and pb > pa and pb > 1 - 1e-9 and a < 1e-9:
                out[-1] = (ArcC(c.c, c.rx, c.ry, c.a0 + c.da * pa, c.da * (1 - pa + b)), 0.0, 1.0)
                continue
        out.append((c, a, b))
    return out


def chains_d(chains):
    out = []
    for run, closed in chains:
        run = merge(run)
        if not closed and sum(dist(c.at(a), c.at(b)) for c, a, b in run) < 1e-3:
            continue
        c, a, _ = run[0]
        out.append('M' + pt(c.at(a)))
        out += [c.svg(a, b) for c, a, b in run]
        if closed:
            out.append('Z')
    return ''.join(out)


# ------------------------------------------------------- shape builders

def line(*pts, w=BEAM_W, core=None, fill=None, closed=False, ends=('auto', 'auto'), fillet=None):
    return Shape(poly_geo(pts, closed), 'line', w, core, fill, ends=ends, fillet=fillet)


beam = line


def thin(*pts, closed=False, fill=None, ends=('round', 'round'), fillet=None):
    return Shape(poly_geo(pts, closed), 'line', THIN_W, fill=fill, ends=ends, fillet=fillet)


def area(*pts, core='ink', fill=None, fillet=None):
    return Shape(round_concave(list(pts), CORNER + OUT), 'area', core=core, fill=fill, fillet=fillet)


def node(c, r=NODE_R, core='ink'):
    return Shape(circle_geo(c, r), 'area', core=core)


def ring(c, r, w=THIN_W):
    return Shape(circle_geo(c, r), 'line', w)


def rect(x, y, w, h, r=0.0, core=None, fill=None):
    return Shape(rrect_geo(x, y, w, h, r), 'area', core=core, fill=fill)


def solid(*pts, core='ink', grow=0.0):
    return Shape(poly_geo(pts, True), 'area', core=core, ring=False, grow=grow)


def solid_path(segs, core='ink', grow=0.0):
    return Shape(Geo(segs), 'area', core=core, ring=False, grow=grow)


def stroke(*pts, w=LINE_W, core='ink', cap='round', join='round', closed=False):
    return Shape(poly_geo(pts, closed), 'line', w, core=core, ring=False, cap=cap, join=join)


def stroke_geo(geo, w=LINE_W, core='ink', cap='round'):
    return Shape(geo, 'line', w, core=core, ring=False, cap=cap)


def dot_(c, r, core='ink'):
    return Shape(circle_geo(c, r), 'area', core=core, ring=False)


def face(geo, edge=LINE_W, hides=None):
    """A single-line contour that hides what lies behind it."""
    return Shape(geo, 'area', core='ink', ring=False, edge=edge, hides=hides)


def dline(*pts, width=0.6, paint='ink', cap='round', join='round', dash=None, closed=False, opacity=None,
          shadow=False):
    return Decor(poly_geo(pts, closed), stroke=paint, width=width, cap=cap, join=join,
                 dash=dash, opacity=opacity, shadow=shadow)


def dcircle(c, r, paint='ink', width=None):
    if width is None:
        return Decor(circle_geo(c, r), fill=paint)
    return Decor(circle_geo(c, r), stroke=paint, width=width)


def drect(x, y, w, h, r=0.0, paint='ink', width=0.6, fill=None, dash=None):
    return Decor(rrect_geo(x, y, w, h, r), stroke=paint, width=width, fill=fill,
                 join='round', dash=dash, cap='butt' if dash else 'round')


# ------------------------------------------------------------ transforms

def xform(items, fn, flip=False):
    out = []
    for i in flatten([items]):
        if isinstance(i, Layer):
            out.append(Layer(xform(i.items, fn, flip)))
        else:
            out.append(i.mapped(fn, flip))
    return out


def rotate(items, deg, about=(16, 16)):
    c, s = math.cos(math.radians(deg)), math.sin(math.radians(deg))
    ax, ay = about
    return xform(items, lambda p: (ax + (p[0] - ax) * c - (p[1] - ay) * s,
                                   ay + (p[0] - ax) * s + (p[1] - ay) * c))


def mirror(items, x=16):
    return xform(items, lambda p: (2 * x - p[0], p[1]), flip=True)


def move(items, dx, dy):
    return xform(items, lambda p: (p[0] + dx, p[1] + dy))


# ------------------------------------------------------ composite parts

def arrowhead(tip, deg, length, half, core='ink'):
    """Solid arrowhead pointing in direction deg."""
    u, n = unit(deg), unit(deg + 90)
    base = sub(tip, mul(u, length))
    return solid(tip, add(base, mul(n, half)), sub(base, mul(n, half)), core=core)


def swoosh(cx, cy, half_w, sag, thick, head_len, head_half, grow=0.4, head_off=0.0, head_tilt=0.0, tail=1.0):
    """The moment symbol: a band curved like a smile, the arrowhead at its
    left end, the right end cut off.

    cy is the middle of the band at its lowest point; the ends rise by sag.
    The head is a symmetric triangle whose axis lies head_off off the
    band's middle (towards the outside of the curve for head_off > 0),
    turned by head_tilt degrees about the middle of its base (clockwise
    for head_tilt > 0).  tail shortens the right end (0: down to the
    lowest point).
    """
    R = (half_w ** 2 + sag ** 2) / (2 * sag)
    c = (cx, cy - R)
    a = math.degrees(math.asin(half_w / R))
    a_left, a_right = 90 + a, 90 - a * tail
    b_left = a_left - math.degrees(head_len / R)
    pts = arc_points(c, R - thick, b_left, a_right)
    pts += arc_points(c, R + thick, a_right, b_left)
    m = polar(c, R + head_off, b_left)              # middle of the head's base
    along, across = unit(b_left + 90 + head_tilt), unit(b_left + head_tilt)
    pts += [add(m, mul(across, head_half)), add(m, mul(along, head_len)), sub(m, mul(across, head_half))]
    return solid(*pts, grow=grow)


def star(c, angles, length, half, core='ink', r_end=0.5, r_in=0.5, ring=False):
    """Solid arms of width 2*half from c (an X or a plus), their ends'
    corners rounded by r_end, the corners between them by r_in."""
    pts = []
    k = half * math.sqrt(2)
    for a in angles:
        u, n = unit(a), unit(a + 90)
        pts.append(add(c, mul(unit(a - 45), k)))
        end = add(c, mul(u, length))
        pts.append(sub(end, mul(n, half)))
        pts.append(add(end, mul(n, half)))
    return Shape(round_corners(pts, r_end, r_in), 'area', core=core, ring=ring)


def ground(x0, x1, y, depth=4.3, radius=23.6, soft=1.4, step=4 / 3, phase=0.64, w=0.75):
    """Ground line at height y and below it a hatch of lines square to it,
    fading out towards a circle arc: the arc's middle lies `depth` below the
    line, and the lines fade over `soft` across it."""
    items = [stroke((x0, y), (x1, y), w=w, cap='butt')]
    top = y + w / 2
    c = ((x0 + x1) / 2, y + depth - radius)
    r1 = radius + soft / 2
    inner = (radius - soft / 2) / r1
    k = math.ceil((x0 + 0.3 - phase) / step)
    lines = []
    while phase + k * step < x1 - 0.3:
        x = phase + k * step
        k += 1
        dx = x - c[0]
        if r1 * r1 - dx * dx <= 0:
            continue
        bottom = c[1] + math.sqrt(r1 * r1 - dx * dx)
        if bottom > top + 0.2:
            lines.append(((x, top), (x, bottom)))
    paint = ('rfade', c, (c[0] + r1, c[1]), inner, 'ink', top + depth / 2)
    return items + [dline(a_, b_, width=0.5, paint=paint, cap='butt', shadow=True) for a_, b_ in lines]


def hinge(c, r=4.2, hole=1.7, balls=7, ball_r=0.8, ball_at=3.0, first=0.0):
    """A hinge: a node whose disc is punched like a ball bearing (a hole in
    the middle and a ring of balls)."""
    x, y = c
    segs = [('M', (x + r, y)), ('A', r, r, 0, 1, (x - r, y)), ('A', r, r, 0, 1, (x + r, y)), ('Z',)]
    for q, rr in [(c, hole)] + [(polar(c, ball_at, first + 360.0 * k / balls), ball_r) for k in range(balls)]:
        segs += [('M', (q[0] + rr, q[1])), ('A', rr, rr, 0, 0, (q[0] - rr, q[1])),
                 ('A', rr, rr, 0, 0, (q[0] + rr, q[1])), ('Z',)]
    return [Shape(circle_geo(c, r), 'area'), solid_path(segs)]


def bend(p0, p1, p2, r, n=6):
    """Points rounding the polyline corner p1 (between p0 and p2) by radius r."""
    d1, d2 = norm(sub(p1, p0)), norm(sub(p2, p1))
    phi = math.acos(max(-1.0, min(1.0, dot(d1, d2))))
    if phi < 1e-6:
        return [p1]
    t = r * math.tan(phi / 2)
    a, b = sub(p1, mul(d1, t)), add(p1, mul(d2, t))
    return [add(mul(add(mul(a, (1 - k / n) ** 2), mul(p1, 2 * (1 - k / n) * k / n)), 1.0), mul(b, (k / n) ** 2))
            for k in range(n + 1)]


def lens(c=(21.65, 10.35), R=7.5, style='line', toward=135.0, neck=0.15, funnel=4.65, grip=3.7, reach=25.1,
         bow=0.6, fillet=1.0, glass=None):
    """Magnifier.  The glass's outline is a circle of radius R; inside it is
    empty ('line') or a disc like a node's ('filled').
    The handle is one single line leaving the glass's outline with fillets
    toward the given direction: a funnel, `neck` wide at the glass and
    flaring over `funnel`, bending into the grip, `grip` wide with a round
    end `reach` from the centre.  Across the top of the grip runs the
    separator, bowing toward the glass by `bow`."""
    u, n = unit(toward), unit(toward + 90)

    def at(a, t):
        return add(add(c, mul(u, a)), mul(n, t))

    top, hw, end = R + funnel, grip / 2, reach - grip / 2
    side = []
    for k in (-1, 1):
        p, g, e = at(R, k * neck / 2), at(top, k * hw), at(end, k * hw)
        side.append((add(p, mul(norm(sub(p, g)), 0.5)), bend(p, g, e, 1.5), e))
    cap = [at(end + hw * math.cos(math.radians(t)), hw * math.sin(math.radians(t))) for t in range(-80, 81, 10)]
    handle = outlined(side[0][0], *side[0][1], side[0][2], *cap, side[1][2], *reversed(side[1][1]), side[1][0],
                      fillet=fillet)
    rho = (hw * hw + bow * bow) / (2 * bow)
    ac = top - bow + rho                       # centre of the separator's arc, on the axis
    a1 = math.degrees(math.asin(hw / rho))
    sep = [at(ac - rho * math.cos(math.radians(t)), rho * math.sin(math.radians(t)))
           for t in [-a1 + 2 * a1 * i / 12 for i in range(13)]]
    glass_items = [node(c, R - MID) if style == 'filled' else Shape(circle_geo(c, R - MID), 'area')]
    separator = Decor(poly_geo(sep, False), stroke='ink', width=LINE_W, cap='butt', shadow=True)
    return [Layer(handle, glass_items, glass or [], separator)]


def window(x0, y0, x1, y1, bar, r=1.1, f=0.85, k=1.0, buttons=('min', 'close'),
           close=(3.65, 2.05, 1.4, 0.95), minimize=(10.5, 3.25, 3.5, 0.9)):
    """A window: its frame a single line from (x0, y0) to (x1, y1) with
    corners of radius r, the title bar filled down to y0 + bar, its lower
    corners turning into the sides with radius f.  The buttons are cut out
    of the bar, placed from the top right corner and scaled by k: close
    (from the right, from the top, half size, width) and minimize (its left
    end from the right, its middle from the top, length, thickness)."""
    e = LINE_W / 2
    xl, xr, yb = x0 + e, x1 - e, y0 + bar
    fil_l = [(xl + f - f * math.cos(math.radians(t)), yb + f - f * math.sin(math.radians(t))) for t in range(0, 91, 15)]
    fil_r = [(xr - f + f * math.sin(math.radians(t)), yb + f - f * math.cos(math.radians(t))) for t in range(0, 91, 15)]
    items = [face(rrect_geo(x0, y0, x1 - x0, y1 - y0, r)),
             Shape(poly_geo([(xl, y0)] + fil_l + fil_r + [(xr, y0)], True), 'area', core='ink', ring=False)]
    if 'close' in buttons:
        dx, dy, h, w = close
        c = (x1 - k * dx, y0 + k * dy)
        items += [dline(add(c, (-k * h, -k * h)), add(c, (k * h, k * h)), width=k * w, paint='knock', cap='butt'),
                  dline(add(c, (k * h, -k * h)), add(c, (-k * h, k * h)), width=k * w, paint='knock', cap='butt')]
    if 'min' in buttons:
        dx, dy, L, t = minimize
        items.append(Decor(rrect_geo(x1 - k * dx, y0 + k * (dy - t / 2), k * L, k * t, k * t * 0.3), fill='knock'))
    return items


def thermometer(x, top=3.5, bulb_y=25.0, bulb_r=3.5, tube_w=1.5, ticks=(5.5, 20.5, 10), tick_w=0.5):
    """The temperature symbol: a node (the bulb) with a beam going up (the
    tube, round at the top), and equal ticks inside the tube from its left
    wall to its middle."""
    items = [beam((x, bulb_y), (x, top), w=tube_w, ends=('butt', 'round')), node((x, bulb_y), bulb_r)]
    wall = x - tube_w / 2 - MID
    y0, y1, n = ticks
    for i in range(n):
        y = y0 + (y1 - y0) * i / (n - 1)
        items.append(dline((wall, y), (x, y), width=tick_w, cap='butt'))
    return items


def fence(top_at, tip_at, n=6, x0=5.2, x1=26.8, hs=2.1605, hh=4.5, hl=3.55):
    """Distributed load: arrows like the outline of the load icon, as single
    lines with rounded outer corners (the shoulders stay sharp), each
    hiding the left edge of the next; the tops along a line.  Neighbours
    share a side line (2 hs is the spacing, but for a hair), and an arrow
    hides the next one only up to the middle of its line, so the next one's
    top corner turns all the way into that line."""
    xs = [x0 + (x1 - x0) * i / (n - 1) for i in range(n)]
    layers = []
    for x in reversed(xs):
        tip = tip_at(x)
        hb = tip - hl
        pts = [(x - hs, top_at(x - hs)), (x + hs, top_at(x + hs)), (x + hs, hb),
               (x + hh, hb), (x, tip), (x - hh, hb), (x - hs, hb)]
        layers.append(Layer(face(round_corners(pts, MID, 0.0), hides=0.0)))
    return layers


def _bez(p0, p1, p2, p3, n=24):
    return [tuple(((1 - t) ** 3) * a + 3 * ((1 - t) ** 2) * t * b + 3 * (1 - t) * t * t * c + t ** 3 * d
                  for a, b, c, d in zip(p0, p1, p2, p3)) for t in [k / n for k in range(1, n + 1)]]


def mouse(button, ang=-44.9, c=(16.6, 16.6), front=14.65, corner=(7.15, -12.85), flare=18.0, back=14.7, W=9.1,
          yw=-1.5, split=-4.3, bow=1.45, wheel=(-12.2, 7.7, 2.7)):
    """The mouse, its front up-left, with `button` (left/right/wheel) dark.
    In its own frame (front toward -y): the front edge a shallow arc from
    corner to corner (at (-x, y) and (x, y)) through (0, -front); from each
    corner the side leaves `flare` degrees off the axis, swells to W at yw
    and rounds off at the back.  The buttons split from the rest at `split`
    by a line bowing back by `bow`, and from each other along the middle;
    the wheel is a pill (top, length, width) on the middle line."""
    xc, yc = corner
    sag = yc + front                                   # how far the front edge bulges
    R = (xc * xc + sag * sag) / (2 * sag)
    a1 = math.degrees(math.asin(min(1.0, xc / R)))
    arc = [(R * math.sin(math.radians(a1 * k / 12)), -front + R - R * math.cos(math.radians(a1 * k / 12)))
           for k in range(13)]
    d = (math.sin(math.radians(flare)), math.cos(math.radians(flare)))
    L = (yw - yc) * 0.5
    right = arc + _bez((xc, yc), (xc + d[0] * L, yc + d[1] * L), (W, yw - L), (W, yw)) \
        + _bez((W, yw), (W, yw + (back - yw) * 0.67), (0.6 * W, back), (0.0, back))
    left = [(-x, y) for x, y in reversed(right[:-1])]
    body_pts = right + left[1:-1]

    def half_width(y):
        for (x0, y0), (x1, y1) in zip(right, right[1:]):
            if min(y0, y1) <= y <= max(y0, y1) and y1 != y0:
                return x0 + (x1 - x0) * (y - y0) / (y1 - y0)
        return W

    e = half_width(split)
    div = [(-e + 2 * e * t, split + 4 * bow * t * (1 - t)) for t in [k / 16 for k in range(17)]]
    mid = (0.0, split + bow)
    items = [face(poly_geo(body_pts, True))]
    if button in ('left', 'right'):
        k = -1 if button == 'left' else 1
        edge = [(x, y) for x, y in right if y < split and x > 0][::-1]          # from the divider up to the tip
        geo = poly_geo(div[8:] + edge + [(0.0, -front)], True)      # divider, edge, back down the middle
        if k < 0:
            geo = geo.mapped(lambda q: (-q[0], q[1]), True)
        items.append(Decor(geo, fill='ink'))
    wy, wl, ww = wheel
    items += [stroke((0.0, -front), mid, cap='butt'), stroke(*div, cap='butt'),
              Decor(rrect_geo(-ww / 2, wy, ww, wl, ww / 2), fill='ink' if button == 'wheel' else 'knock',
                    stroke='ink', width=0.5)]
    return move(rotate(items, ang, about=(0, 0)), c[0], c[1])


# ------------------------------------------------------------- the icons

ICONS = {}


def icon(name):
    def deco(fn):
        ICONS[name] = fn
        return fn
    return deco


# structure ---------------------------------------------------------------

@icon('node')
def _node():
    c = (16.0, 16.0)
    return [beam(c, polar(c, 12.5, 0)), beam(c, polar(c, 12.4, 200.6)), beam(c, polar(c, 12.5, 119.4)),
            node(c, 4.3)]


@icon('number')
def _number():
    """The number of a node in the drawing."""
    return [stroke_geo(circle_geo((16.0, 16.0), 12.0), w=1.2),
            stroke((12.0, 12.6), (16.6, 9.2), (16.6, 22.8), w=2.6)]


@icon('beam')
def _beam():
    a, b = (6.25, 10.25), (25.75, 21.75)
    return [beam(a, b, w=0.45), node(a, 1.75), node(b, 1.75)]


@icon('middle')
def _middle():
    a, b = (6.0, 10.25), (26.0, 21.75)
    return [beam(a, b, w=0.45), node(a, 1.75), node(b, 1.75), node(lerp(a, b, 0.5), 2.2)]


@icon('crossing')
def _crossing():
    x = (16.0, 16.0)
    return [beam(polar(x, 14.4, 190.25), polar(x, 14.4, 10.25)),
            beam(polar(x, 14.4, -60.5), polar(x, 14.4, 119.5)), node(x, 2.6)]


@icon('ortho_g')
def _ortho_g():
    a, b = (4.6, 16.0), (27.4, 16.0)
    corner = (4.6, 17.1)        # the helper line meets the beam's lower edge
    helpers = [stroke(a, (4.6, 31.5), cap='butt'),
               stroke_geo(poly_geo(arc_points(corner, 11.6, -8, 90), False), cap='butt'),
               dot_((10.4, 22.15), 1.5)]
    return [Layer(helpers), Layer(beam(a, b, w=0.45), node(a, 1.7), node(b, 1.7))]


@icon('ortho_l')
def _ortho_l():
    v = (21.0, 10.9)
    d1 = 200.0
    helpers = [stroke_geo(poly_geo(arc_points(v, 13.0, d1 - 90, d1), False), cap='butt'),
               dot_(polar(v, 8.4, d1 - 45), 1.5)]
    return [Layer(helpers), Layer(beam(v, polar(v, 18.3, d1), w=0.45), beam(v, polar(v, 18.3, d1 - 90), w=0.45),
                                  node(v, 2.6))]


@icon('jointN')
def _jointN():
    # The sleeve widens smoothly out of its own beam and is open at the
    # other end, where the thin beam slides in (behind it).
    face, end = -2.5, 1.9
    inner = Layer(beam((-12.6, 0), (face + 1.5, 0), ends=('auto', 'butt')))
    outer = Layer(line((face, 0), (end, 0), w=3.3, ends=('flat', 'round'), fillet=0.8),
                  beam((face + 1.0, 0), (13.5, 0)))
    return move(rotate([inner, outer], -20.0, about=(0, 0)), 15.5, 16.1)


@icon('jointQ')
def _jointQ():
    # Split, and shown shifted sideways (no shear); the end plates carry N
    # and M.  A plate has no inside: its outline comes back on itself
    # (the two sides overlap a little, so no seam shows).
    items = []
    for s in (-1, 1):
        x, y = s * 1.35, -s * 2.25
        items += [beam((x + s * 11.5, y), (x, y), ends=('auto', 'butt')),
                  line((x, y - 5.0), (x, y + 5.0), w=-2 * GAP - 0.06, ends=('round', 'round'), fillet=1.0)]
    return move(rotate(items, -20.0, about=(0, 0)), 16.0, 15.95)


@icon('joint')
def _joint():
    h = (16.0, 16.0)
    return [beam(h, (28.5, 16.0)), beam(h, polar(h, 12.75, 148.7)), hinge(h)]


@icon('joint_r')
def _joint_r():
    return mirror(_joint())


def spring(x0=8.17, w=3.17):
    """Four turns of a compressed spring, rising to the right.  Turns lying
    next to each other share their outline, and so do the wire's round
    cross-sections in the free corners, in line with the ends of the turns,
    with the end turns; a single line closes each over to its turn.  That
    makes the turns rise by exactly their pitch."""
    x1 = 32.0 - x0
    span, apart = x1 - x0, w + 2 * MID
    pitch = rise = span * math.tan(math.asin(apart / span))
    top = 16.0 - (3 * pitch + rise) / 2
    r = w / 2
    layers = [Layer(line((x0, top + i * pitch + rise), (x1, top + i * pitch), w=w, core='ink',
                         ends=('round', 'round'))) for i in range(4)]
    y = top - r - MID
    head = [Shape(circle_geo((x0, top), r), 'area', fillet=0.0), stroke((x0, y), (x1, y), w=OUTLINE, cap='butt')]
    layers[0].items += head
    layers[-1].items += rotate(head, 180.0)
    return layers


@icon('spring')
def _spring():
    return spring()


# bearings, on the ground; the H variants are turned onto a wall

def _post(top, bottom, half=0.55):
    return rect(16.0 - half, top, 2 * half, bottom - top)


def _plate(y, x0=10.4, x1=21.6):
    return thin((x0, y), (x1, y))


@icon('bearing')
def _bearing():
    return bearing()


def single(*pts, closed=False, fillet=0.3):
    """A single line that is part of the outline: it turns over into the
    rings it meets like a beam does."""
    return Shape(poly_geo(pts, closed), 'line', SINGLE_W, ends=('round', 'round'), fillet=fillet)


def outlined(*pts, fillet=FILLET_THIN):
    """A closed single line taking in its inside: the outline of what it
    overlaps stays out of it, and only its outer side is drawn."""
    return Shape(poly_geo(pts, True), 'line', SINGLE_W, fillet=fillet, inside=True)


def bearing(n=(16.0, 8.5), r=2.5, base=21.0, half=5.8, apex=7.75, gy=22.68, gx=(2.5, 29.5), fillet=0.6):
    """A fixed bearing: a node on a triangle, on the ground.  The outline
    goes round the node and turns over into the triangle's sides."""
    tri = outlined((n[0] - half, base), (n[0], apex), (n[0] + half, base), fillet=fillet)
    return [Layer(tri, node(n, r), ground(gx[0], gx[1], gy))]


@icon('bearingHV')
def _bearingHV():
    """Held both ways: the triangle stands right on the ground."""
    return bearing(gy=21.0)


@icon('bearingV')
def _bearingV():
    return bearing()


@icon('bearingH')
def _bearingH():
    return move(rotate(bearing(), 90), 1.0, 0.0)


def clamp(top=0.9, foot=21.0, plate=(9.5, 22.5), gy=22.68, fillet=0.6):
    """A beam coming down from a free end onto a plate (a single line) on
    the ground; its outline turns over into the plate."""
    return [Layer(beam((16.0, top), (16.0, foot), ends=('cut', 'butt')),
                  single((plate[0], foot), (plate[1], foot), fillet=fillet),
                  ground(2.5, 29.5, gy))]


@icon('bearingHVM')
def _bearingHVM():
    """Clamped: the beam goes right into the ground."""
    return clamp(plate=(2.8, 29.2), gy=21.0)


@icon('bearingVM')
def _bearingVM():
    return clamp()


@icon('bearingHM')
def _bearingHM():
    return move(rotate(clamp(top=1.9), 90), 1.0, 0.0)


def angle_bracket(side, inner=2.9, leg=1.0, top=13.0, foot=(19.6, 21.0), reach=11.0, radius=4.5, x=16.0):
    """One of the two angles that clamp a beam: a leg along the beam and a
    foot on the ground, filled, with a fillet in the corner between."""
    a, b = x + side * inner, x + side * (inner + leg)
    o = x + side * reach
    f0, f1 = foot
    c = b + side * radius
    segs = [('M', (a, top)), ('L', (a, f1)), ('L', (o, f1)), ('L', (o, f0)), ('L', (c, f0)),
            ('A', radius, radius, 0, 0 if side < 0 else 1, (b, f0 - radius)), ('L', (b, top)), ('Z',)]
    return solid_path(segs)


def moment_clamp(top=0.9, end=20.2, gy=22.68, **kw):
    """A beam held against turning by two angles on the ground."""
    return [Layer(beam((16.0, top), (16.0, end), ends=('cut', 'butt')),
                  angle_bracket(-1, **kw), angle_bracket(1, **kw), ground(2.5, 29.5, gy))]


@icon('bearingM')
def _bearingM():
    return moment_clamp()


# loads -----------------------------------------------------------------

def load_arrow(hw=5.5, top=2.54, shoulder=16.35, head=10.4, tip=26.85, x=16.0):
    """A point load: a filled arrow, outlined."""
    return area((x - hw, top), (x + hw, top), (x + hw, shoulder), (x + head, shoulder), (x, tip),
                (x - head, shoulder), (x - hw, shoulder))


@icon('load')
def _load():
    return [load_arrow()]


@icon('load_scale')
def _load_scale(x=26.6, top=1.6, bottom=28.6, length=4.2, half=2.6):
    """A load and its size, a thin arrow with two heads."""
    return [Layer(load_arrow(hw=4.4, shoulder=17.0, head=8.5, x=11.2)),
            Layer([stroke((x, top + length - 0.3), (x, bottom - length + 0.3), w=1.0, cap='butt'),
                   arrowhead((x, top), -90, length, half), arrowhead((x, bottom), 90, length, half)])]


def moment_arrow(tail=1.0):
    return swoosh(14.6, 16.44, 13.45, 5.3, 3.95, 8.7, 9.0, head_off=-1.2, tail=tail)


@icon('moment')
def _moment():
    return [moment_arrow()]


def moment_pair(tail=1.0):
    """Two moment arrows, the upper one tilted, the lower its mirror image
    (with a shorter tail), made a little smaller together so that both fit."""
    top, low = [move(rotate([moment_arrow(t)], 8.0, about=(16.0, 16.0)), -0.15, -6.4) for t in (1.0, tail)]
    pair = top + xform(low, lambda p: (p[0], 32.0 - p[1]), flip=True)
    k = 0.89
    return xform(pair, lambda p: (16.0 + k * (p[0] - 16.0), 16.0 + k * (p[1] - 16.0)))


@icon('doubleF')
def _doubleF():
    """Two opposite forces side by side."""
    left, right = [set_arrow(x, 5.2, 27.4) for x in (SET_LEFT, SET_RIGHT)]
    return [Layer(left), Layer(rotate([right], 180, about=(SET_RIGHT, 16.3)))]


@icon('displacement')
def _displacement():
    """A node and where it goes, a thin arrow."""
    return [Layer(node((8.0, 16.0))),
            Layer([stroke((14.0, 16.0), (25.0, 16.0), w=1.6, cap='butt'), arrowhead((30.0, 16.0), 0, 6.0, 3.6)])]


@icon('rotation')
def _rotation(c=(16.0, 18.5), r=11.0, start=-160.0, end=-35.0):
    """A node and how it turns."""
    tip = add(polar(c, r, end), mul(unit(end + 90), 6.0))
    return [Layer(node(c)),
            Layer([stroke(*arc_points(c, r, start, end + 2.0), w=1.6, cap='butt'), arrowhead(tip, end + 90, 6.0, 3.6)])]


@icon('doubleL')
def _doubleL():
    return moment_pair()


def _tips(x):
    return 22.16 + 0.374 * (x - 5.2)


@icon('dstload')
def _dstload():
    return fence(lambda x: 0.65 + 0.914 * (x - 2.9), _tips)


@icon('istload')
def _istload():
    return fence(lambda x: 15.73 - 0.471 * (x - 2.9), _tips)


@icon('ustload')
def _ustload():
    return fence(lambda x: 1.11 + 0.362 * (x - 2.9), _tips)


# load sets: two loads are a group, four loads a group of groups, one of
# them from another side.  To add one there is a plus in the last quarter.

SET_LEFT, SET_RIGHT = 8.4, 23.6      # the two columns (and rows)


def set_arrow(x, top, tip):
    """One load of a load set: the load icon's arrow, slimmer."""
    return load_arrow(hw=3.0, top=top, shoulder=tip - 6.3, head=5.75, tip=tip, x=x)


def set_plus(c=(SET_RIGHT, SET_RIGHT)):
    """The green plus at half size, with a little space around it."""
    plus = star(c, (0, 90, 180, 270), 7.2, 2.56, core='green', r_end=0.8, r_in=0.6)
    plus.hides = 0.9
    return plus


def set_quarters():
    """Three of a combination's four loads: two from above, one from the left."""
    left, right = [set_arrow(x, 2.0, 14.1) for x in (SET_LEFT, SET_RIGHT)]
    side = xform([right], lambda p: (p[1], p[0]), flip=True)        # mirrored at the diagonal
    return [Layer(left), Layer(right), Layer(side)]


@icon('bls')
def _bls():
    """A load set."""
    return [Layer(set_arrow(x, 5.2, 27.4)) for x in (SET_LEFT, SET_RIGHT)]


@icon('cls')
def _cls():
    """Combined load sets."""
    return set_quarters() + [Layer(set_arrow(SET_RIGHT, 17.5, 29.6))]


@icon('bls_plus')
def _bls_plus():
    return [Layer(set_arrow(SET_LEFT, 5.2, 27.4)), Layer(set_arrow(SET_RIGHT, 2.0, 14.1)), Layer(set_plus())]


@icon('cls_plus')
def _cls_plus():
    return set_quarters() + [Layer(set_plus())]


# The same plus on the other things that can be added.  It takes the lower
# right quarter; what is added makes room for it, so that the plus leaves no
# bits and pieces of it behind.

def with_plus(*items):
    """The items, each a Layer or the parts of one layer, and the plus."""
    layers = list(flatten(items))
    if not any(isinstance(i, Layer) for i in layers):
        layers = [Layer(layers)]
    return layers + [Layer(set_plus())]


def scaled(items, k, dx=0.0, dy=0.0):
    """Made k times as large about the upper left corner, then moved."""
    return xform(items, lambda p: (k * p[0] + dx, k * p[1] + dy))


@icon('node_plus')
def _node_plus():
    return with_plus(move(_node(), -1.8, -4.8))


@icon('beam_plus')
def _beam_plus():
    """The beam goes to the plus in place of its second node."""
    a = (6.25, 10.25)
    return with_plus(beam(a, (SET_RIGHT, SET_RIGHT), w=0.45, ends=('butt', 'butt')), node(a, 1.75))


@icon('load_plus')
def _load_plus():
    return with_plus(load_arrow(hw=4.6, top=2.2, shoulder=15.2, head=8.4, tip=25.6, x=10.2))


def _tips_plus(x):
    """The arrows below the plus end behind it."""
    return min(_tips(x), 26.0)


@icon('dstload_plus')
def _dstload_plus():
    return with_plus(fence(lambda x: 0.65 + 0.914 * (x - 2.9), _tips_plus))


@icon('istload_plus')
def _istload_plus():
    return with_plus(fence(lambda x: 15.73 - 0.471 * (x - 2.9), _tips_plus))


@icon('ustload_plus')
def _ustload_plus():
    return with_plus(fence(lambda x: 1.11 + 0.362 * (x - 2.9), _tips_plus))


@icon('doubleL_plus')
def _doubleL_plus():
    return with_plus(moment_pair(tail=0.0))


@icon('moment_plus')
def _moment_plus():
    return with_plus(scaled(_moment(), 0.9, 0.9, -3.6))


@icon('tempDiff_plus')
def _tempDiff_plus():
    x, w = SET_RIGHT, 7.0
    return with_plus(thermometer(8.0),
                     stroke((x - w, 2.5), (x, 2.5), (x, 14.0), (x + w, 14.0), closed=True, join='miter'))


@icon('tempChange_plus')
def _tempChange_plus():
    x, w = SET_RIGHT, 7.5
    return with_plus(thermometer(8.0),
                     stroke((x - w / 2, 2.5), (x + w / 2, 2.5), (x + w / 2, 14.0), (x - w / 2, 14.0),
                            closed=True, join='miter'))


@icon('temp_plus')
def _temp_plus():
    return with_plus(thermometer(10.2))


@icon('displacement_plus')
def _displacement_plus():
    return with_plus(move(_displacement(), 0.0, -6.5))


@icon('temp')
def _temp():
    return thermometer(16.0)


@icon('tempChange')
def _tempChange():
    return [thermometer(8.0),
            stroke((22.0, 2.5), (29.5, 2.5), (29.5, 29.5), (22.0, 29.5), closed=True, join='miter')]


@icon('tempDiff')
def _tempDiff():
    return [thermometer(8.0),
            stroke((14.5, 2.5), (22.0, 2.5), (22.0, 29.5), (29.5, 29.5), closed=True, join='miter')]


# snapping --------------------------------------------------------------

@icon('grid')
def _grid():
    lo, hi = 1.5, 30.5
    items = [stroke_geo(rrect_geo(lo, lo, hi - lo, hi - lo, 1.0))]
    for i in (1, 2, 3):
        p = lo + (hi - lo) * i / 4
        items += [stroke((p, lo), (p, hi), cap='butt'), stroke((lo, p), (hi, p), cap='butt')]
    return items


def magnet(c=(14.24, 12.57), R=13.16, r=7.54, L=15.07, d=4.02, spin=12.0, tip=35.0, turn=10.0):
    """A horseshoe magnet drawn from its physics: a U-shaped bar (outer
    radius R, inner radius r, legs reaching L below the bend's centre) d
    thick, seen as an upside-down U; turned by `turn` degrees about the
    upright axis (its right side going back, so that the inner side of the
    left pole and the outer side of the right one show), tipped by `tip`
    degrees about the horizontal axis (the pole faces at the ends of the
    legs come forward) and spun `spin` degrees counter-clockwise about the
    line of sight.  Projected straight (orthographic): the far face shows
    where the pole faces and the near face do not hide it."""
    outer = arc_points((0, 0), R, 180, 360, step=1.0)
    u = [(-R, L)] + outer + [(R, L), (r, L)] + arc_points((0, 0), r, 360, 180, step=1.0) + [(-r, L)]
    poles = ((0, len(u) - 1), (len(outer) + 1, len(outer) + 2))  # corners under each pole
    cw, sw = math.cos(math.radians(turn)), math.sin(math.radians(turn))
    ct, st = math.cos(math.radians(tip)), math.sin(math.radians(tip))
    cs, ss = math.cos(math.radians(-spin)), math.sin(math.radians(-spin))

    def view(x, y, z):
        x, z = x * cw + z * sw, -x * sw + z * cw
        y, z = y * ct + z * st, -y * st + z * ct
        x, y = x * cs - y * ss, x * ss + y * cs
        return (c[0] + x, c[1] + y)

    near = [view(x, y, 0.0) for x, y in u]
    far = [view(x, y, d) for x, y in u]
    # a pole face starts a hair inside the near face and hides a hair more
    # than its line, so that the edges it shares are hidden whole
    back = view(0.0, 0.0, -0.05)
    inset = (back[0] - c[0], back[1] - c[1])
    pole_faces = [face(poly_geo([add(near[i], inset), add(near[j], inset), far[j], far[i]], True), hides=0.05)
                  for i, j in poles]
    return [Layer(face(poly_geo(far, True))), Layer(*pole_faces), Layer(face(poly_geo(near, True), hides=0.0))]


@icon('magnet')
def _magnet():
    return magnet()


# editing ---------------------------------------------------------------

def redo_arrow(y=16.0, x0=5.4, tip=26.95, back=7.55, spread=7.45, w=3.85, hw=3.75):
    """An arrow to the right: a shaft with round ends and a head of two
    strokes that meet in a sharp point."""
    return [stroke((x0, y), (tip - 1.0, y), w=w, cap='round'),
            stroke((tip - back, y - spread), (tip, y), (tip - back, y + spread), w=hw, join='miter')]


@icon('redo')
def _redo():
    return redo_arrow()


@icon('undo')
def _undo():
    return mirror(_redo())


def copy_icon(a=(8.0, 8.0), ra=5.0, b=(20.2, 23.7), c=(23.7, 20.2), rb=5.0, tip=(18.6, 18.6),
              hl=3.25, hh=2.1, w=LINE_W, gap=1.2):
    """A ring, an arrow starting gap beyond it, and two overlapping rings:
    its copies."""
    deg = math.degrees(math.atan2(tip[1] - a[1], tip[0] - a[0]))
    base = sub(tip, mul(unit(deg), hl * 0.9))
    return [stroke_geo(circle_geo(a, ra), w=w), stroke(polar(a, ra + gap, deg), base, w=w, cap='butt'),
            arrowhead(tip, deg, hl, hh), stroke_geo(circle_geo(b, rb), w=w), stroke_geo(circle_geo(c, rb), w=w)]


@icon('copy')
def _copy():
    return copy_icon()


def scissors(outer=((7.6, 6.25), 3.6, 2.8), hole=((7.6, 6.25), 1.9, 1.1), stick=((10.1, 8.0), (15.75, 9.65)),
             stick_w=1.4, grow=0.25):
    """Half a pair of scissors, lying to the right: the finger ring (an
    ellipse with an ellipse cut out), a thin stick from it to the pivot,
    and the blade from the pivot to the tip."""
    ring = []
    for (c, rx, ry), sweep in ((outer, 1), (hole, 0)):
        ring += [('M', (c[0] + rx, c[1])), ('A', rx, ry, 0, sweep, (c[0] - rx, c[1])),
                 ('A', rx, ry, 0, sweep, (c[0] + rx, c[1])), ('Z',)]
    top = [(14.0, 8.44), (16.0, 8.0), (18.0, 7.25), (20.0, 6.55), (22.0, 5.95), (24.0, 5.45), (26.0, 5.25),
           (28.0, 5.35), (29.3, 5.75), (30.0, 6.35)]
    bottom = [(29.3, 6.75), (28.0, 7.0), (26.0, 7.4), (24.0, 7.95), (22.0, 8.65), (20.0, 9.35),
              (18.0, 9.8), (16.0, 9.95), (14.0, 9.84)]
    # the points above are the blade's edge (it starts on the stick's
    # edges, so that the two run into each other); shrink it by the rounding
    blade = [(x, y + grow) for x, y in top[:-1]] + [(top[-1][0] - grow, top[-1][1])] \
        + [(x, y - grow) for x, y in bottom]
    return [solid_path(ring), stroke(stick[0], stick[1], w=stick_w, cap='round'), solid(*blade, grow=grow)]


def cut_icon(a=(6.22, 14.35), b=(25.78, 25.62), node_r=1.73, beam_w=0.41, frame=(2.0, 10.0, 30.0, 30.0)):
    """Scissors over a dashed selection holding a beam between two nodes."""
    x0, y0, x1, y1 = frame
    sel = [drect(x0, y0, x1 - x0, y1 - y0, r=1.5, width=LINE_W, dash=(2.5, 0.5)),
           beam(a, b, w=beam_w), node(a, node_r), node(b, node_r)]
    return [Layer(sel), Layer(scissors())]


@icon('cut')
def _cut():
    return cut_icon()


def paste_icon(frame=(4.38, 5.62, 27.62, 30.12), corner=CORNER, frame_w=-0.3,
               text=(10.16, 3.88, 6.0, 26.05), clip=(1.05, 2.4, 5.25, 3.7, 6.4, 4.55, 9.0)):
    """A clipboard: a board framed by a thin outlined part, five lines of
    text, and the clip on top."""
    x0, y0, x1, y1 = frame
    board = [line((x0, y0), (x1, y0), (x1, y1), (x0, y1), w=frame_w, closed=True, fillet=corner)]
    ty, step, tx0, tx1 = text
    lines = [dline((tx0, ty + k * step), (tx1, ty + k * step), width=LINE_W, cap='butt') for k in range(5)]
    top, a, shoulder, b, base, c, bottom = clip
    g = 0.3
    pts = [(16.0 - a + g, top + g), (16.0 + a - g, top + g), (16.0 + b - g, shoulder), (16.0 + c - g, base),
           (16.0 + c - g, bottom - g), (16.0 - c + g, bottom - g), (16.0 - c + g, base), (16.0 - b + g, shoulder)]
    return [Layer(board, lines), Layer(solid(*pts, grow=g))]


@icon('paste')
def _paste():
    return paste_icon()


def select_icon(a=(6.25, 10.37), b=(25.77, 21.65), node_r=1.73, beam_w=0.42, half=(15.5, 4.52), corner=2.0,
                dash=(2.5, 0.5, 2.625)):
    """A beam between two nodes inside a dashed box along it."""
    deg = math.degrees(math.atan2(b[1] - a[1], b[0] - a[0]))
    hl, hw = half
    box = Decor(rrect_geo(-hl, -hw, 2 * hl, 2 * hw, corner), stroke='ink', width=LINE_W, dash=dash, cap='butt')
    c = lerp(a, b, 0.5)
    return [beam(a, b, w=beam_w), node(a, node_r), node(b, node_r), move(rotate([box], deg, about=(0, 0)), c[0], c[1])]


@icon('select')
def _select():
    return select_icon()


@icon('prof_plus')
def _prof_plus():
    return with_plus(scaled(_prof(), 0.8, 0.8, 0.8))


@icon('mat_plus')
def _mat_plus():
    return with_plus(scaled(_mat(), 0.85, -1.0, -1.0))


def move_icon(edge=2.5, reach=13.8, beam_w=-0.06, fillet=0.0):
    """Two beams crossing corner to corner, each end in a triangular head
    whose sides lie along the icon's edges; edge and reach give where the
    head's outline runs (its sides, and its long side x + y = reach)."""
    lo = edge + MID
    tip = reach - MID * math.sqrt(2) - 2 * lo    # length of a head's side
    # no fillets: not between the beams, nor where they leave the heads
    items = [beam((lo, lo), (32 - lo, 32 - lo), w=beam_w, ends=('butt', 'butt'), fillet=0.0),
             beam((32 - lo, lo), (lo, 32 - lo), w=beam_w, ends=('butt', 'butt'), fillet=0.0)]
    for sx, sy in ((1, 1), (-1, 1), (1, -1), (-1, -1)):
        x, y = (lo if sx > 0 else 32 - lo), (lo if sy > 0 else 32 - lo)
        items.append(Shape(poly_geo([(x, y), (x + sx * tip, y), (x, y + sy * tip)], True), 'area',
                           fillet=fillet))
    return items


@icon('move')
def _move():
    return move_icon()


# view ------------------------------------------------------------------

@icon('zoom')
def _zoom():
    return lens()


def _zoom_filled(*decor):
    return lens(style='filled', glass=list(decor))


def plus_sign(c, half, w, r_out=0.3, r_in=0.3, arms=(0, 1, 2, 3), paint='knock'):
    """A plus (or, with arms (0, 2), a minus) as one shape: arms of width w
    reaching half from c, corners rounded by r_out outside and r_in inside."""
    a, h = w / 2, half
    if set(arms) == {0, 2}:
        pts = [(-h, -a), (h, -a), (h, a), (-h, a)]
    else:
        pts = [(-a, -h), (a, -h), (a, -a), (h, -a), (h, a), (a, a), (a, h), (-a, h), (-a, a), (-h, a),
               (-h, -a), (-a, -a)]
    return Decor(round_corners([add(c, p) for p in pts], r_out, r_in), fill=paint)


@icon('zoom_in')
def _zoom_in(d=(0.0, 0.0), half=4.8, w=2.45, r_out=1.05, r_in=1.05):
    return _zoom_filled(plus_sign(add(lens.__defaults__[0], d), half, w, r_out, r_in))


@icon('zoom_out')
def _zoom_out(d=(0.0, 0.0), half=4.8, w=2.45, r_out=1.05):
    return _zoom_filled(plus_sign(add(lens.__defaults__[0], d), half, w, r_out, 0.0, arms=(0, 2)))


def bracket_square(c, half, bw, gap, r, paint='knock'):
    """A square frame of bars bw wide reaching half from c, its outer
    corners rounded by r, broken by a gap at the middle of every side: four
    corner brackets."""
    h, g = half, gap / 2
    arc = [(-h + r - r * math.cos(math.radians(t)), -h + r - r * math.sin(math.radians(t))) for t in range(0, 91, 15)]
    local = [(-g, -h), (-g, -h + bw), (-h + bw, -h + bw), (-h + bw, -g), (-h, -g)] + arc
    out = []
    for sx, sy in ((1, 1), (-1, 1), (-1, -1), (1, -1)):
        out.append(Decor(poly_geo([add(c, (sx * x, sy * y)) for x, y in local], True), fill=paint))
    return out


@icon('zoom_all')
def _zoom_all(d=(0.0, 0.0), half=4.78, bw=1.6, gap=0.65, r=0.95):
    return _zoom_filled(*bracket_square(add(lens.__defaults__[0], d), half, bw, gap, r))


@icon('zoom_rect')
def _zoom_rect(x0=0.9, y0=10.3, x1=21.65, y1=25.3, gap=0.75, w=LINE_W):
    """The rectangle to zoom to, a single line behind the magnifier: the
    handle hides it right at its outline, the glass with a gap."""
    c, R = lens.__defaults__[:2]
    D = R + OUTLINE / 2 + gap
    xe = c[0] - math.sqrt(max(0.0, D * D - (y0 - c[1]) ** 2))
    ye = c[1] + math.sqrt(max(0.0, D * D - (x1 - c[0]) ** 2))
    frame = stroke((xe, y0), (x0, y0), (x0, y1), (x1, y1), (x1, ye), w=w, cap='butt', join='miter')
    return [Layer(frame)] + lens(style='filled')


@icon('zoom_sel')
def _zoom_sel(c=(21.5, 10.4), a=4.0, b=2.0, h=6.0):
    """The magnifier over a cube seen from a corner (2:1 isometric): a
    hexagon a wide to each side, its slanted edges dropping b, its upright
    edges h long, and the three inner edges meeting below the top."""
    x, y = c
    top, up, lo, bot, mid = y - h / 2 - b, y - h / 2, y + h / 2, y + h / 2 + b, y - h / 2 + b
    cube = [stroke((x, top), (x + a, up), (x + a, lo), (x, bot), (x - a, lo), (x - a, up), closed=True),
            stroke((x - a, up), (x, mid), (x + a, up)),
            stroke((x, mid), (x, bot))]
    return lens(glass=cube)


@icon('window')
def _window():
    return window(2.75, 2.75, 29.25, 29.25, bar=4.75)


@icon('windows')
def _windows(x=1.6, y=1.6, w=19.85, h=19.85, d=4.7, bar=3.5, k=0.75):
    return [Layer(window(x + 2 * d, y + 2 * d, x + 2 * d + w, y + 2 * d + h, bar, k=k, buttons=('close',))),
            Layer(window(x + d, y + d, x + d + w, y + d + h, bar, k=k, buttons=('close',))),
            Layer(window(x, y, x + w, y + h, bar, k=k))]


@icon('sidebar')
def _sidebar(x=11.5, rows=(9.0, 14.0, 19.0)):
    """The main window with the tree at its left side."""
    return [face(rrect_geo(2.75, 4.0, 26.5, 24.0, 1.8)), stroke((x, 4.0), (x, 28.0), cap='butt')] \
        + [stroke((5.6, y), (x - 2.85, y), w=1.4) for y in rows]


@icon('link')
def _link(end=5.6, r=5.3, gap=3.1, bar=5.0, w=2.6):
    """A chain from the bottom left to the top right: two links, cut open
    for the one between them, which is seen from its edge."""
    half = Geo([('M', (16 - gap, 16 - r)), ('L', (16 - gap - end, 16 - r)),
                ('A', r, r, 0, 0, (16 - gap - end, 16 + r)), ('L', (16 - gap, 16 + r))])
    left = [stroke_geo(half, w=w)]
    return rotate(left + mirror(left) + [stroke((16 - bar, 16), (16 + bar, 16), w=w)], -45)


# files and misc --------------------------------------------------------

@icon('open')
def _open(xl=2.3, yb=26.8, xf=5.35, yt=6.1, yback=4.9, tab=(20.3, 21.0, 3.8), xr=(29.4, 26.0), r=0.6):
    """An open folder seen from the front: one outline around back and flap,
    the back's top line just above the flap's and rising into the tab; the
    flap's left side, slanting in from the bottom left corner, and its top
    are a single line inside, running into the tab's slant."""
    t0, t1, ty = tab
    rise = (t1 - t0) / (yback - ty)              # the tab's slant, run per rise
    outline = face(round_corners([(xl, yb), (xl, yback), (t0, yback), (t1, ty), (xr[0], ty), (xr[1], yb)], r, r))
    start = (xl + r - r * math.sqrt(0.5), yb - r + r * math.sqrt(0.5))     # on the rounded corner
    top_end = (t0 - rise * (yt - yback), yt)
    flap = stroke(start, *bend(start, (xf, yt), top_end, r), *bend((xf, yt), top_end, (t0, yback), r), (t0, yback))
    return [outline, flap]


@icon('save')
def _save(box=(2.5, 2.5, 29.5, 29.5), cut=4.4, r=0.8, shutter=(7.4, 24.7, 10.0, 1.0), hole=((16.0, 16.0), 2.95),
          label=(7.5, 24.6, 21.9, 0.8), text=(9.4, 22.6, 24.5, 27.0)):
    """A floppy disk: a single-line case with its top right corner cut off,
    the shutter a solid block hanging from the top, the hole a disc, and the
    label an open frame standing on the bottom, with two lines of text."""
    x0, y0, x1, y1 = box
    case = face(round_corners([(x0, y0), (x1 - cut, y0), (x1, y0 + cut), (x1, y1), (x0, y1)], r, r))
    sx0, sx1, sy, sr = shutter
    arc = lambda c, a0: [add(c, (sr * math.cos(math.radians(a0 - t)), sr * math.sin(math.radians(a0 - t))))
                         for t in range(0, 91, 15)]       # a quarter turn down from a0 (y points down)
    block = Shape(poly_geo([(sx0, y0)] + arc((sx0 + sr, sy - sr), 180) + arc((sx1 - sr, sy - sr), 90)
                           + [(sx1, y0)], True), 'area', core='ink', ring=False)
    lx0, lx1, ly, lr = label
    frame = stroke((lx0, y1), *bend((lx0, y1), (lx0, ly), (lx1, ly), lr), *bend((lx0, ly), (lx1, ly), (lx1, y1), lr),
                   (lx1, y1), cap='butt')
    tx0, tx1, ta, tb = text
    return [case, block, dot_(*hole), frame,
            stroke((tx0, ta), (tx1, ta), cap='butt'), stroke((tx0, tb), (tx1, tb), cap='butt')]


def wrench(c=(9.9, 9.9), R=7.6, slot=(1.1, 3.6), hw=2.12, end=25.7, f=1.3, corner=0.4, toward=225.0):
    """An open-end wrench: a round head (outline radius R) whose jaw is made
    for a hex nut: a hexagon (centred slot[0] from the head's centre toward
    the opening, slot[1] from its middle to each face) whose two faces along
    the opening run out of the head, so its far half is the jaw's bottom.
    A handle hw wide to each side of its axis ends round at (end, end).  One
    outline, the handle turning into the head with fillets f; the jaw's
    corners rounded by `corner`."""
    u, n = unit(toward), unit(toward + 90)
    Ri, a = R - MID, slot[1] + MID                # the part lies MID inside its outline
    hc = add(c, mul(u, slot[0]))
    t = math.sqrt(max(0.0, Ri * Ri - a * a)) - slot[0]
    mouth_lo, mouth_up = add(add(hc, mul(n, -a)), mul(u, t)), add(add(hc, mul(n, a)), mul(u, t))
    ang = lambda q: math.degrees(math.atan2(q[1] - c[1], q[0] - c[0]))
    a0, a1 = ang(mouth_up), ang(mouth_lo)
    while a1 <= a0:
        a1 += 360.0
    pts = arc_points(c, Ri, a0, a1, step=3.0)
    # the jaw: down the lower face, round the hexagon's far half, out along the upper face
    k_lo = add(add(hc, mul(n, -a)), mul(u, -a / math.sqrt(3)))
    tip = add(hc, mul(u, -2 * a / math.sqrt(3)))
    k_up = add(add(hc, mul(n, a)), mul(u, -a / math.sqrt(3)))
    rc = corner + MID
    pts += (bend(mouth_lo, k_lo, tip, rc) + bend(k_lo, tip, k_up, rc) + bend(tip, k_up, mouth_up, rc))
    head = Shape(poly_geo(pts, True), 'area', core=None, fillet=f)
    start = add(tip, mul(u, -0.8))                # in the head, beyond the jaw's bottom
    handle = beam(start, (end, end), w=2 * (hw - MID), ends=('butt', 'round'), fillet=f)
    return [head, handle]


@icon('settings')
def _settings():
    return wrench()


@icon('calc')
def _calc(body=(1.75, 1.75, 30.25, 30.25, 1.0), disp=(2.75, 2.75, 29.25, 7.75, 0.4), text=(28.2, 6.5, 2.7),
          cols=(2.5, 6.92), rows=(8.5, 13.8, 19.1, 24.45), key=(6.2, 4.6, 0.5), digit=2.6):
    """A pocket calculator: a single-line body, the display a framed box with
    a sum in it, and four rows of four keys: number keys framed with their
    digit in the middle, the others solid."""
    x0, y0, x1, y1, r = body
    dx0, dy0, dx1, dy1, dr = disp
    items = [face(rrect_geo(x0, y0, x1 - x0, y1 - y0, r)),
             stroke_geo(rrect_geo(dx0, dy0, dx1 - dx0, dy1 - dy0, dr)),
             Text(text[:2], '6\u00d77=42', text[2], anchor='end')]
    labels = [['1', '2', '3', None], ['4', '5', '6', None], ['7', '8', '9', None], [None, '0', None, None]]
    kw, kh, kr = key
    e = LINE_W / 2
    for row, y in enumerate(rows):
        for col in range(4):
            x = cols[0] + col * cols[1]
            label = labels[row][col]
            if label is None:
                items.append(Shape(rrect_geo(x, y, kw, kh, kr + e), 'area', core='ink', ring=False))
            else:
                items.append(stroke_geo(rrect_geo(x + e, y + e, kw - 2 * e, kh - 2 * e, kr)))
                items.append(Text((x + kw / 2, y + kh / 2 + digit * 0.36), label, digit))
    return items


@icon('autocalc')
def _autocalc(c=(12.6, 19.3), r=6.6, w=2.6, start=-40.0, end=235.0, head=6.4, half=4.4):
    """The calculator that calculates again and again: an arrow that turns
    back to its beginning instead of the number keys."""
    calc = _calc()
    solid_keys = [i for i in calc[3:] if isinstance(i, Shape) and i.kind == 'area']
    return calc[:3] + solid_keys[:3] + solid_keys[-1:] + [      # the right column
        stroke(*arc_points(c, r, start, end), w=w, cap='butt'),
        arrowhead(add(polar(c, r, end), mul(unit(end + 100), head)), end + 100, head + 0.3, half)]


@icon('first_order')
def _first_order(foot=(16.0, 28.6), head=(16.0, 14.6), top=1.2):
    """The equilibrium of the undeformed structure: a straight column with its load."""
    x, y = head
    return [Layer(load_arrow(hw=2.2, top=top, shoulder=6.0, head=4.6, tip=y - 3.6, x=x)),
            Layer(beam(foot, head, w=0.45), node(foot, 1.75), node(head, 1.75))]


@icon('second_order')
def _second_order(foot=(9.0, 28.6), head=(20.0, 14.6), top=1.2):
    """The equilibrium of the displaced structure: a column that leans to the
    side with its load, and dashed where it stood before."""
    before = dline((foot[0], foot[1] - 6.5), (foot[0], head[1] - 2.6), width=LINE_W, dash=(2.5, 1.2), cap='butt')
    return [Layer(before)] + _first_order(foot, head, top)


@icon('mat')
def _mat(cx=16.0, rx=12.5, yc=7.5, ry=5.0, g=1.2, yb=23.7, ryb=4.55):
    """Material: a solid cylinder.  The top face is an ellipse; the body's
    top edge is the same ellipse lowered by g, so a crescent stays open along
    the front, where the top face casts its shadow."""
    x0, x1 = cx - rx, cx + rx
    face = solid_path([('M', (x0, yc)), ('A', rx, ry, 0, 1, (x1, yc)), ('A', rx, ry, 0, 1, (x0, yc)), ('Z',)])
    body = solid_path([('M', (x0, yc + g)), ('A', rx, ry, 0, 0, (x1, yc + g)), ('L', (x1, yb)),
                       ('A', rx, ryb, 0, 1, (x0, yb)), ('Z',)])
    return [body, face]


@icon('prof')
def _prof(x0=1.25, x1=30.8, top=(1.25, 6.3), bottom=(25.75, 30.8), web=(12.25, 19.8), f=1.9, r=0.3):
    """Profile: an I-beam's cross section, solid; the web turns into the
    flanges with fillets f, the outer corners rounded by r."""
    (t0, t1), (b0, b1), (w0, w1) = top, bottom, web
    pts = [(x0, t0), (x1, t0), (x1, t1), (w1, t1), (w1, b0), (x1, b0), (x1, b1), (x0, b1), (x0, b0), (w0, b0),
           (w0, t1), (x0, t1)]
    return [Shape(round_corners(pts, r, f), 'area', core='ink', ring=False)]


@icon('ok')
def _ok(pts=((2.6, 20.0), (6.8, 15.8), (11.0, 19.5), (21.9, 8.6), (30.6, 8.6), (11.0, 28.3)), grow=0.6):
    """A tick: the short arm's end, the corner inside, the long arm's flat top
    end and the bottom point; corners rounded by grow."""
    return [solid(*pts, grow=grow)]


@icon('warning')
def _warning(c=16.0):
    return [area((c - 4.6, 2.6), (c + 4.6, 2.6), (c + 2.7, 20.2), (c - 2.7, 20.2), core='yellow'),
            node((c, 26.0), 3.4, core='yellow')]


@icon('error')
def _error():
    return [star((16.0, 16.0), (-45, 45, 135, 225), 14.2, 4.6, core='red', r_end=0.0, r_in=CORNER + OUT, ring=True)]


@icon('close')
def _close(core='ink', c=(16.0, 16.0), length=15.5, half=5.55, r_end=1.4, r_in=1.0):
    return [star(c, (-45, 45, 135, 225), length, half, core=core, r_end=r_end, r_in=r_in)]


@icon('close_on')
def _close_on():
    return _close(core='red')


def _plus(core, c=(16.0, 16.0), length=15.5, half=5.5, r_end=1.7, r_in=1.3):
    return [star(c, (0, 90, 180, 270), length, half, core=core, r_end=r_end, r_in=r_in)]


@icon('plus')
def _plus_icon():
    return _plus('ink')


@icon('plus_on')
def _plus_on():
    return _plus('green')


@icon('key')
def _key(outer=(2.5, 2.5, 29.5, 29.5, 3.7), top=(5.5, 3.75, 26.5, 27.0, 1.3), w=1.0):
    """A key cap: the key's outline and inside it the cap's top face, both
    single lines with round corners.  The text is painted onto it at (8, 4)
    and the middle (x 8..24) is stretched for wide keys, so it must stay
    uniform horizontally there."""
    items = []
    for x0, y0, x1, y1, r in (outer, top):
        items.append(stroke_geo(rrect_geo(x0, y0, x1 - x0, y1 - y0, r), w=w))
    return items


@icon('placeholder')
def _placeholder(frame=(2.5, 2.5, 29.5, 29.5, 2.4), cross=4.75, w=1.0, wx=0.75):
    """A blank: a frame with its diagonals, stopping short of it."""
    x0, y0, x1, y1, r = frame
    a, b = cross, 32.0 - cross
    return [stroke_geo(rrect_geo(x0, y0, x1 - x0, y1 - y0, r), w=w),
            stroke((a, a), (b, b), w=wx, cap='butt'), stroke((b, a), (a, b), w=wx, cap='butt')]

@icon('mouse_wheel')
def _mouse():
    return mouse('wheel')


@icon('mouse_l')
def _mouse_l():
    return mouse('left')


@icon('mouse_r')
def _mouse_r():
    return mouse('right')


# ---------------------------------------------------------------- render

class Renderer:
    def __init__(self, variant):
        self.v = VARIANTS[variant]
        self.used = set()
        self.fades = []
        self.rfades = []

    def paint(self, p):
        if isinstance(p, tuple) and p[0] == 'rfade':
            # ('rfade', centre, a point on the outer circle, where the fade
            # starts as a fraction of the radius, 'ink' or 'shadow', height)
            key = (p[0], pt(p[1]), pt(p[2])) + tuple(p[3:])
            for fid, k, _ in self.rfades:
                if k == key:
                    return 'url(#%s)' % fid
            fid = 'rfade%d' % len(self.rfades)
            self.rfades.append((fid, key, p))
            return 'url(#%s)' % fid
        if isinstance(p, tuple):
            key = (pt(p[1]), pt(p[2]))
            for fid, p0, p1 in self.fades:
                if (pt(p0), pt(p1)) == key:
                    return 'url(#%s)' % fid
            fid = 'fade%d' % len(self.fades)
            self.fades.append((fid, p[1], p[2]))
            return 'url(#%s)' % fid
        self.used.add(p)
        return 'url(#%s)' % p

    def gradient(self, gid, colors):
        y0 = colors[2] if len(colors) > 2 else GRADIENT_Y[0]
        return ('<linearGradient id="%s" gradientUnits="userSpaceOnUse" x1="0" y1="%s" x2="0" y2="%s">'
                '<stop offset="0" stop-color="%s"/><stop offset="1" stop-color="%s"/></linearGradient>'
                % (gid, num(y0), num(GRADIENT_Y[1]), colors[0], colors[1]))

    def render(self, layers):
        for l in layers:
            resolve_ends(l)
        webs = [fillets(l) for l in layers]
        # what each layer hides of the layers behind it
        cover = []
        for l, w in zip(layers, webs):
            regs = []
            for s in l.shapes:
                regs += shape_regions(s, OUT) if s.ring else glyph_regions(s, s.reach)
            cover.append(regs + [web_region(f, OUT) for f in w])

        ops = []            # (in the shadow?, paint resolver -> svg)
        for k, l in enumerate(layers):
            hide = sum(cover[k + 1:], [])
            if l.rings:
                regs = [r for s in l.rings for r in shape_regions(s, MID)] + [web_region(f, MID) for f in webs[k]]
                d = chains_d(chain(union_pieces(regs, hide)))
                ops.append((True, lambda P, d=d: path_el(d, fill='none', stroke=P('ink'), width=OUTLINE,
                                                         cap='butt', join='round')))
            for s in l.shapes:
                if not s.ring:
                    ops.append((True, glyph_op(s, hide)))
                elif s.core and (s.kind == 'area' or s.w > 0):
                    ops.append((True, core_op(s, hide)))
            ops += [(getattr(dc, 'shadow', False), decor_op(dc, hide)) for dc in l.decor]

        color, opacity = self.v['shadow']

        def shade(p):
            if isinstance(p, tuple) and p[0] == 'rfade':
                return self.paint(p[:4] + ('shadow',) + p[5:])
            return color
        shadow = ('<g transform="translate(%s %s)" opacity="%s">%s</g>'
                  % (num(SHADOW_OFFSET[0]), num(SHADOW_OFFSET[1]), num(opacity),
                     ''.join(f(shade) for sh, f in ops if sh)))
        art = [f(self.paint) for sh, f in ops]

        grads = []
        for p in sorted(self.used):
            colors = self.v[p] if p in self.v else ACCENTS[p]
            grads.append(self.gradient(p, colors))
        for fid, p0, p1 in self.fades:
            grads.append('<linearGradient id="%s" gradientUnits="userSpaceOnUse" x1="%s" y1="%s" x2="%s" y2="%s">'
                         '<stop offset="0" stop-color="%s" stop-opacity="0.85"/>'
                         '<stop offset="1" stop-color="%s" stop-opacity="0"/></linearGradient>'
                         % (fid, num(p0[0]), num(p0[1]), num(p1[0]), num(p1[1]), self.v['fade'], self.v['fade']))
        for fid, _, (_, c, q, inner, kind, y) in self.rfades:
            if kind == 'shadow':        # drawn in the shadow group, which has the opacity
                color, opacity = self.v['shadow'][0], 1.0
            else:
                color, opacity = ink_at(self.v['ink'], y), 1.0
            grads.append('<radialGradient id="%s" gradientUnits="userSpaceOnUse" cx="%s" cy="%s" r="%s">'
                         '<stop offset="%s" stop-color="%s" stop-opacity="%s"/>'
                         '<stop offset="1" stop-color="%s" stop-opacity="0"/></radialGradient>'
                         % (fid, num(c[0]), num(c[1]), num(dist(c, q)), num(inner), color, num(opacity), color))
        return ('<svg xmlns="http://www.w3.org/2000/svg" width="%d" height="%d" viewBox="0 0 %d %d">\n'
                '<defs>\n%s\n</defs>\n%s\n%s\n</svg>\n'
                % (SIZE, SIZE, SIZE, SIZE, '\n'.join(grads), shadow, '\n'.join(art)))


def ink_at(colors, y):
    """The colour of a vertical gradient (top, bottom) at height y."""
    y0 = colors[2] if len(colors) > 2 else GRADIENT_Y[0]
    t = min(1.0, max(0.0, (y - y0) / (GRADIENT_Y[1] - y0)))
    ca = [int(colors[0][i:i + 2], 16) for i in (1, 3, 5)]
    cb = [int(colors[1][i:i + 2], 16) for i in (1, 3, 5)]
    return '#' + ''.join('%02x' % round(u + (v - u) * t) for u, v in zip(ca, cb))


def _hit(hide, regs):
    return [h for h in hide if any(h.meets(r) for r in regs)]


def glyph_op(s, hide):
    """Draws a glyph, cut where a front layer covers it."""
    hit = _hit(hide, glyph_regions(s, s.grow + s.edge / 2))
    if not hit:
        return lambda P: s.el(s.grow, P(s.core))
    if s.kind == 'line' or s.edge:
        d = chains_d(chain(clip_pieces(s.geo, hit)))
        width = s.w + 2 * s.grow if s.kind == 'line' else s.edge
        return lambda P: path_el(d, fill='none', stroke=P(s.core), width=width, cap='butt', join=s.join)
    d = chains_d(chain(fill_pieces(area_regions(s.geo, s.grow), hit)))
    return lambda P: path_el(d, fill=P(s.core), stroke='none')


def core_op(s, hide):
    """Draws the disc of a node or the core of a part."""
    regs = shape_regions(s, 0.0)
    hit = _hit(hide, regs)
    if not hit:
        return lambda P: s.el(0, P(s.core))
    d = chains_d(chain(fill_pieces(regs, hit)))
    return lambda P: path_el(d, fill=P(s.core), stroke='none')


def decor_op(dc, hide):
    if isinstance(dc, Decor) and dc.stroke and not dc.fill and hide:
        hit = _hit(hide, stroke_regions(dc.geo, dc.width / 2, dc.cap, dc.join))
        if hit:
            d = chains_d(chain(clip_pieces(dc.geo, hit)))
            return lambda P: dc.el(P, d)
    return lambda P: dc.el(P)

def layers_of(name):
    items = list(flatten([ICONS[name]()]))
    if any(isinstance(i, Layer) for i in items):
        return [i if isinstance(i, Layer) else Layer(i) for i in items]
    return [Layer(items)]


SMALL_GAIN = 1.8         # small icons: thin lines this much wider ...
SMALL_WIDTH = 1.0        # ... but not past this (wider lines stay as they are)


def small(svg):
    """The SVG for drawing at small sizes: every stroke narrower than
    SMALL_WIDTH widened by SMALL_GAIN, at most to SMALL_WIDTH."""
    def widen(m):
        w = float(m.group(1))
        return 'stroke-width="%s"' % num(max(w, min(w * SMALL_GAIN, SMALL_WIDTH)))
    return re.sub(r'stroke-width="([0-9.]+)"', widen, svg)


def resources(files):
    """The Qt resource file that makes the icons available as :/icons/..."""
    return '\n'.join(['<!-- written by make_icons.py -->', '<RCC>', '    <qresource prefix="/icons">']
                     + ['        <file>%s</file>' % f for f in files]
                     + ['    </qresource>', '</RCC>', ''])


def main():
    out = sys.argv[1] if len(sys.argv) > 1 else os.path.dirname(os.path.abspath(__file__))
    for variant in VARIANTS:
        os.makedirs(os.path.join(out, variant, 'small'), exist_ok=True)
    for name in sorted(ICONS):
        layers = layers_of(name)
        for variant in VARIANTS:
            svg = Renderer(variant).render(layers)
            with open(os.path.join(out, variant, name + '.svg'), 'w') as f:
                f.write(svg)
            with open(os.path.join(out, variant, 'small', name + '.svg'), 'w') as f:
                f.write(small(svg))
    with open(os.path.join(out, 'icons.qrc'), 'w') as f:
        f.write(resources(['%s/%s%s.svg' % (variant, sub, name) for variant in VARIANTS
                           for sub in ('', 'small/') for name in sorted(ICONS)]))
    print('%d icons x %d variants (and small) written to %s' % (len(ICONS), len(VARIANTS), out))


if __name__ == '__main__':
    main()
