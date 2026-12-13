"""Builds the missile models (AIM-9M, AIM-9X, AIM-120C, AGM-65D/E/G/H/K/L, AGM-88C/E/G), the pods, the bombs
(Mk-82/84, GBU-10/12/24/31/38) and the TER-9/A rack in Blender as FBX files.

    blender -b --factory-startup -P tools/gen_missile_model.py [-- <folder for preview pictures> [name ...]]

In Blender the nose points along +Y and up is +Z; the origin is the middle of the round. Lengths, diameters and spans
are published figures; where the fins sit and what they look like is measured by eye, not from drawings. The textures
are painted by gen_missile_assets.py, which shares the places on them.
"""
import math
import os
import sys

import bmesh
import bpy
from mathutils import Vector

MOD = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SEGMENTS = 32
SIZE = 1024.0
PATCHES = {"paint": 0, "dark": 128, "metal": 256, "glass": 384, "optic": 512}     # left edge of each plain patch
ANGLES = (45.0, 135.0, 225.0, 315.0)


class Missile:
    def __init__(self, name, length, radius):
        self.name = name
        self.half = length * 0.5
        self.radius = radius
        self.faces = []
        self.panes = []          # numbers of the faces that are see-through glass, a material of their own

    # ---------------------------------------------------------------- texture places
    def strip_uv(self, y, turn):
        return ((y + self.half) / (2 * self.half), 0.75 + turn * 0.25)

    def face(self, points, uvs, smooth):
        self.faces.append(([Vector(p) for p in points], uvs, smooth))

    def plain(self, points, name, smooth=False):
        if name == "pane":
            self.panes.append(len(self.faces))
            name = "glass"
        left = PATCHES[name]
        corners = ((0, 0), (1, 0), (1, 1), (0, 1), (0.5, 0.5), (0.2, 0.8), (0.8, 0.2), (0.5, 0))
        uvs = []
        for i in range(len(points)):
            a, b = corners[i % 8]
            uvs.append(((left + 10 + 80 * a) / SIZE, 1 - (310 + 80 * b) / SIZE))
        self.face(points, uvs, smooth)

    # ---------------------------------------------------------------- shapes
    def revolve(self, profile, skin=None, smooth=True):
        """profile: (y, r) from one end to the other. Without a patch name the surface takes the unrolled strip."""
        for (y0, r0), (y1, r1) in zip(profile, profile[1:]):
            for s in range(SEGMENTS):
                t0, t1 = s / SEGMENTS, (s + 1) / SEGMENTS

                def at(t, r, y):
                    a = math.radians(270.0 + 360.0 * t)
                    return (r * math.cos(a), y, r * math.sin(a))

                points = [at(t0, r0, y0), at(t1, r0, y0), at(t1, r1, y1), at(t0, r1, y1)]
                uvs = [self.strip_uv(y0, t0), self.strip_uv(y0, t1), self.strip_uv(y1, t1), self.strip_uv(y1, t0)]
                if r0 < 1e-6:
                    points, uvs = [points[0], points[2], points[3]], [uvs[0], uvs[2], uvs[3]]
                elif r1 < 1e-6:
                    points, uvs = points[:3], uvs[:3]
                if skin:
                    self.plain(points, skin, smooth)
                else:
                    self.face(points, uvs, smooth)

    def fins(self, outline, thick, name="paint", angles=ANGLES):
        """Four plates of the outline (radius, y), thinner towards the tip."""
        root = min(r for r, _ in outline)
        span = max(r for r, _ in outline) - root
        for angle in angles:
            a = math.radians(angle)
            radial = Vector((math.cos(a), 0, math.sin(a)))
            tangent = Vector((-math.sin(a), 0, math.cos(a)))

            def at(r, y, side):
                half = thick * 0.5 * (1 - 0.6 * (r - root) / max(span, 0.001))
                return radial * r + tangent * (side * half) + Vector((0, y, 0))

            front = [at(r, y, 1) for r, y in outline]
            rear = [at(r, y, -1) for r, y in outline]
            self.plain(front, name)
            self.plain(list(reversed(rear)), name)
            for i in range(len(outline)):
                j = (i + 1) % len(outline)
                self.plain([front[i], rear[i], rear[j], front[j]], name)

    def aft(self, nozzle):
        """The flat end with its nozzle."""
        y = -self.half
        self.revolve([(y, self.radius * 0.94), (y, nozzle)], "metal", False)
        self.revolve([(y, nozzle), (y + 0.08, nozzle * 0.6), (y + 0.08, 0.0)], "dark")

    def dome(self, base):
        """The glass dome of a heat seeker and the metal ring it sits in."""
        r = self.radius * 0.88
        start = self.half - r
        self.revolve([(base, self.radius), (start - 0.03, self.radius)])
        self.revolve([(start - 0.03, self.radius), (start, r)], "metal", False)
        arc = [(start + r * math.sin(math.pi / 2 * i / 8), r * math.cos(math.pi / 2 * i / 8)) for i in range(9)]
        arc[-1] = (self.half, 0.0)
        self.revolve(arc, "glass")

    def raceway(self, y0, y1, angle, wide, high):
        """A low cable cover along the body."""
        a = math.radians(angle)
        radial = Vector((math.cos(a), 0, math.sin(a)))
        tangent = Vector((-math.sin(a), 0, math.cos(a)))
        r0, r1 = self.radius * 0.97, self.radius + high

        def at(r, y, s):
            return radial * r + tangent * s + Vector((0, y, 0))

        low = [at(r0, y0, -wide / 2), at(r0, y0, wide / 2), at(r0, y1, wide / 2), at(r0, y1, -wide / 2)]
        top = [at(r1, y0 - 0.03, -wide / 3), at(r1, y0 - 0.03, wide / 3), at(r1, y1 + 0.03, wide / 3),
               at(r1, y1 + 0.03, -wide / 3)]
        self.plain(top, "paint")
        for i in range(4):
            j = (i + 1) % 4
            self.plain([low[i], low[j], top[j], top[i]], "paint")


def aim9m():
    m = Missile("AIM-9M", 2.87, 0.0635)
    h, r = m.half, m.radius
    m.revolve([(-h, r * 0.94), (-h + 0.02, r), (-0.5, r), (0.5, r), (h - 0.30, r)])
    m.dome(h - 0.30)
    m.aft(0.045)
    # canards: the double delta
    m.fins([(r * 0.95, h - 0.20), (0.105, h - 0.33), (0.19, h - 0.40), (0.19, h - 0.46), (r * 0.95, h - 0.47)], 0.006)
    # tail wings, a rolleron in the outer rear corner of each
    m.fins([(r * 0.95, -h + 0.50), (0.315, -h + 0.22), (0.315, -h + 0.09), (0.262, -h + 0.09),
            (0.262, -h + 0.02), (r * 0.95, -h + 0.02)], 0.008)
    m.fins([(0.264, -h + 0.086), (0.317, -h + 0.086), (0.317, -h + 0.014), (0.264, -h + 0.014)], 0.016, "metal")
    return m


def aim9x():
    m = Missile("AIM-9X", 3.02, 0.0635)
    h, r = m.half, m.radius
    m.revolve([(-h + 0.14, r), (-0.5, r), (0.5, r), (h - 0.30, r)])
    m.dome(h - 0.30)
    # the narrower control section round the vectoring nozzle
    m.revolve([(-h, r * 0.9), (-h + 0.12, r * 0.92), (-h + 0.14, r)])
    m.aft(0.045)
    # small fixed fins behind the seeker, no wings amidships
    m.fins([(r * 0.95, h - 0.26), (0.1765, h - 0.37), (0.1765, h - 0.43), (r * 0.95, h - 0.45)], 0.006)
    m.fins([(r * 0.92, -h + 0.27), (0.222, -h + 0.14), (0.222, -h + 0.04), (r * 0.92, -h + 0.03)], 0.007)
    m.raceway(0.9, -h + 0.35, 270.0, 0.035, 0.014)
    return m


def aim120c():
    m = Missile("AIM-120C", 3.65, 0.089)
    h, r = m.half, m.radius
    nose = 0.52
    m.revolve([(-h, r * 0.94), (-h + 0.03, r), (-0.6, r), (0.6, r), (h - nose, r)])
    # the ogive radome
    ogive = []
    for i in range(13):
        s = i / 12.0
        ogive.append((h - nose + nose * s, r * max(0.0, 1 - s ** 2) ** 0.75))
    ogive[-1] = (h, 0.0)
    m.revolve(ogive)
    m.aft(0.062)
    # wings amidships, clipped for the C model
    m.fins([(r * 0.96, 0.20), (0.242, -0.04), (0.242, -0.15), (r * 0.96, -0.17)], 0.008)
    # tail control fins
    m.fins([(r * 0.96, -h + 0.38), (0.2235, -h + 0.20), (0.2235, -h + 0.06), (r * 0.96, -h + 0.09)], 0.008)
    m.raceway(0.15, -h + 0.45, 270.0, 0.045, 0.012)
    return m


def agm65(letter):
    """The Maverick: one airframe, the variants differ in the nose and the paint."""
    m = Missile("AGM-65" + letter, 2.49, 0.1525)
    h, r = m.half, m.radius
    if letter in "EL":
        # the laser seeker: a stepped nose with a small dome
        small = r * 0.62
        m.revolve([(-h, r * 0.8), (-h + 0.12, r), (-0.4, r), (0.4, r), (h - 0.24, r)])
        m.revolve([(h - 0.24, r), (h - 0.17, r * 0.86), (h - small, small)])
        arc = [(h - small + small * math.sin(math.pi / 2 * i / 8), small * math.cos(math.pi / 2 * i / 8)) for i in range(9)]
        arc[-1] = (h, 0.0)
        m.revolve(arc, "glass")
    else:
        m.revolve([(-h, r * 0.8), (-h + 0.12, r), (-0.4, r), (0.4, r), (h - 0.20, r)])
        m.dome(h - 0.20)
    m.aft(0.09)
    # the long delta wings and the controls right behind them
    m.fins([(r * 0.97, 0.32), (0.36, -0.66), (0.36, -0.80), (r * 0.97, -0.82)], 0.012)
    m.fins([(r * 0.97, -0.88), (0.31, -0.96), (0.31, -1.08), (r * 0.9, -1.13)], 0.01)
    return m


def agm88(letter):
    """The HARM. The G is a new, thicker body with strakes instead of the wings amidships."""
    ranged = letter == "G"
    m = Missile("AGM-88" + letter, 4.06 if ranged else 4.17, 0.146 if ranged else 0.127)
    h, r = m.half, m.radius
    nose = 0.66 if ranged else 0.78
    m.revolve([(-h, r * 0.92), (-h + 0.04, r), (-0.7, r), (0.7, r), (h - nose, r)])
    ogive = []
    for i in range(13):
        s = i / 12.0
        ogive.append((h - nose + nose * s, r * max(0.0, 1 - s ** 2) ** (0.7 if ranged else 0.85)))
    ogive[-1] = (h, 0.0)
    m.revolve(ogive)
    m.aft(0.085)
    if ranged:
        m.fins([(r * 0.97, 0.95), (r + 0.065, 0.72), (r + 0.065, -1.05), (r * 0.97, -1.20)], 0.014)
        m.fins([(r * 0.97, -h + 0.46), (0.31, -h + 0.22), (0.31, -h + 0.06), (r * 0.97, -h + 0.05)], 0.01)
    else:
        # the double delta wings that steer it
        m.fins([(r * 0.97, 0.55), (0.30, 0.22), (0.565, -0.02), (0.565, -0.17), (r * 0.97, -0.30)], 0.01)
        m.fins([(r * 0.97, -h + 0.50), (0.255, -h + 0.24), (0.255, -h + 0.09), (r * 0.97, -h + 0.07)], 0.01)
    m.raceway(0.5 if ranged else -0.45, -h + 0.55, 270.0, 0.05, 0.012)
    return m


def prism(m, bottom, top, name):
    """A closed solid between two loops with the same number of corners."""
    m.plain(list(reversed(bottom)), name)
    m.plain(top, name)
    for i in range(len(bottom)):
        j = (i + 1) % len(bottom)
        m.plain([bottom[i], bottom[j], top[j], top[i]], name)


def plate(m, corners, name, shrink=0.0, low=-0.002, high=0.004):
    """A thin plate lying on a flat face given by its four corners, pulled in towards their middle."""
    pts = [Vector(c) for c in corners]
    middle = sum(pts, Vector()) / len(pts)
    out = (pts[2] - pts[0]).cross(pts[3] - pts[1]).normalized()
    if out.dot(Vector((middle.x, 0.2, middle.z))) < 0:
        out = -out
    inner = [q.lerp(middle, shrink) for q in pts]
    prism(m, [q + out * low for q in inner], [q + out * high for q in inner], name)
    return inner, out


def disc(m, centre, normal, radius, name, high):
    side = normal.orthogonal().normalized()
    other = normal.cross(side)
    ring = [centre + (side * math.cos(i * math.pi / 8) + other * math.sin(i * math.pi / 8)) * radius for i in range(16)]
    prism(m, ring, [q + normal * high for q in ring], name)


def window_frame(m, corners, wide, high, name="paint"):
    """Bars round a flat face that stand proud of it, so that what is inside lies deep."""
    pts = [Vector(c) for c in corners]
    middle = sum(pts, Vector()) / 4
    out = (pts[2] - pts[0]).cross(pts[3] - pts[1]).normalized()
    if out.dot(Vector((middle.x, 0.2, middle.z))) < 0:
        out = -out
    inner = [q.lerp(middle, wide) for q in pts]
    for i in range(4):
        j = (i + 1) % 4
        quad = [pts[i], pts[j], inner[j], inner[i]]
        prism(m, [q - out * 0.002 for q in quad], [q + out * high for q in quad], name)


def rod(m, start, end, radius, name):
    way = end - start
    disc(m, start, way.normalized(), radius, name, way.length)


def sensor_head(m, back, shoulder, r):
    """From the round body to the wedge: an upper and a lower window that meet in the front edge."""
    h = m.half
    # the corners where the flat faces begin, none of them inside the round of the body
    tl, tr, rr, br, ubr, ubl, bl, ll = [(x, shoulder, z) for x, z in
                                        ((-0.090, 0.122), (0.090, 0.122), (0.150, 0.022), (0.134, -0.092),
                                         (0.092, -0.143), (-0.092, -0.143), (-0.134, -0.092), (-0.150, 0.022))]
    fl, fr = (-0.108, h, -0.040), (0.108, h, -0.040)            # the front edge
    ul, ur = (-0.092, h - 0.145, -0.146), (0.092, h - 0.145, -0.146)

    # the head is the skin stretched round the end of the body, those corners and the two edges: nothing in it
    # can fold inwards. The two window faces are left open, to be built below
    circle = []
    for k in range(SEGMENTS):
        a = math.radians(270.0 + 360.0 * k / SEGMENTS)
        circle.append((r * math.cos(a), back, r * math.sin(a)))
    upper = (fl, fr, tr, tl)
    lower = (ul, ur, fr, fl)
    hull = bmesh.new()
    verts = [hull.verts.new(q) for q in circle + [tl, tr, rr, br, ubr, ubl, bl, ll, fl, fr, ul, ur]]
    bmesh.ops.convex_hull(hull, input=verts)

    def lies_in(points, plane):
        c = [Vector(q) for q in plane]
        n = (c[1] - c[0]).cross(c[2] - c[0]).normalized()
        return all(abs((q - c[0]).dot(n)) < 0.0008 for q in points)

    for f in hull.faces:
        pts = [v.co.copy() for v in f.verts]
        if all(abs(q.y - back) < 1e-5 for q in pts) or lies_in(pts, upper) or lies_in(pts, lower):
            continue
        # the flat glass on top of the head is part of the skin itself, so that nothing lies over anything
        on_top = all(abs(q.x) < 0.095 and q.z > 0.11 for q in pts)
        m.plain(pts, "glass" if on_top else "paint")
    hull.free()

    def opening(face, wide):
        middle = sum((Vector(q) for q in face), Vector()) / 4
        return [Vector(q).lerp(middle, wide) for q in face]

    def outward(face):
        pts = [Vector(c) for c in face]
        out = (pts[2] - pts[0]).cross(pts[3] - pts[1]).normalized()
        return out if out.dot(Vector((0, 0.2, sum(p.z for p in pts) / 4))) > 0 else -out

    # upper window: a recess in the head, the turning optics standing inside it, tinted glass across the front
    face = [fl, fr, tr, tl]
    ifl, ifr, itr, itl = opening(face, 0.12)
    m.plain([Vector(tl), Vector(tr), itr, itl], "paint")
    m.plain([Vector(tr), Vector(fr), ifr, itr], "paint")
    m.plain([Vector(fr), Vector(fl), ifl, ifr], "paint")
    m.plain([Vector(fl), Vector(tl), itl, ifl], "paint")
    s = itl.y                                                   # the back of the recess
    back_l, back_r = Vector((-0.080, s, -0.036)), Vector((0.080, s, -0.036))
    m.plain([ifl, ifr, back_r, back_l], "dark")
    m.plain([back_l, back_r, itr, itl], "dark")
    m.plain([ifl, back_l, itl], "dark")
    m.plain([ifr, itr, back_r], "dark")

    def box(x0, x1, y0, y1, z0, z1, name):
        low = [Vector((x0, y0, z0)), Vector((x1, y0, z0)), Vector((x1, y1, z0)), Vector((x0, y1, z0))]
        prism(m, low, [Vector((q.x, q.y, z1)) for q in low], name)

    # in the middle: the yoke at the back, the drum across the top of it, the gimbal and the lens looking forward
    box(-0.026, 0.026, s + 0.004, s + 0.036, -0.030, 0.058, "optic")
    rod(m, Vector((-0.050, s + 0.030, 0.056)), Vector((0.050, s + 0.030, 0.056)), 0.018, "optic")
    for x in (-0.042, 0.036):
        rod(m, Vector((x, s + 0.030, 0.056)), Vector((x + 0.006, s + 0.030, 0.056)), 0.0195, "dark")
    # the arms of the fork that hold the gimbal from both sides
    for x0, x1 in ((-0.046, -0.034), (0.034, 0.046)):
        box(x0, x1, s + 0.014, s + 0.058, -0.022, 0.018, "metal")
    centre = Vector((0.0, s + 0.040, -0.002))
    rod(m, centre, centre + Vector((0, 0.030, 0)), 0.032, "metal")
    rod(m, centre + Vector((0, 0.030, 0)), centre + Vector((0, 0.036, 0)), 0.027, "dark")
    rod(m, centre + Vector((0, 0.034, 0)), centre + Vector((0, 0.064, -0.004)), 0.021, "optic")
    rod(m, centre + Vector((0, 0.064, -0.004)), centre + Vector((0, 0.068, -0.0045)), 0.015, "dark")
    out = outward(face)
    m.plain([q + out * 0.0015 for q in (ifl, ifr, itr, itl)], "pane")
    window_frame(m, face, 0.12, 0.012)
    window_frame(m, [Vector(q) + out * 0.012 for q in face], 0.025, 0.002, "metal")

    # lower window: shallow, dark, fine slats behind the glass
    face = [ul, ur, fr, fl]
    hole = opening(face, 0.11)
    for i in range(4):
        j = (i + 1) % 4
        ring = [Vector(face[i]), Vector(face[j]), hole[j], hole[i]]
        if i == 0:
            ring = [Vector(ul), Vector(ur), hole[1], hole[0]]
        m.plain(ring, "paint")
    out = outward(face)
    floor = [q - out * 0.012 for q in hole]
    m.plain(floor, "dark")
    for i in range(4):
        j = (i + 1) % 4
        m.plain([hole[i], hole[j], floor[j], floor[i]], "dark")
    for k in range(1, 10):
        t = k / 10.0
        a, b = hole[0].lerp(hole[3], t), hole[1].lerp(hole[2], t)
        rod(m, a - out * 0.007, b - out * 0.007, 0.0022, "metal")
    m.plain([q + out * 0.0015 for q in hole], "pane")
    window_frame(m, face, 0.11, 0.010)


def aaq33():
    """The Sniper pod: cooling system at the tail, round body, the head with its wedge of windows, and the wide
    adapter on top that carries it under the intake. Shaped after pictures, not drawings."""
    m = Missile("AAQ-33", 2.39, 0.15)
    h, r = m.half, m.radius
    neck = h - 0.56                       # where the head begins
    m.revolve([(-h, 0.0), (-h, r * 0.72), (-h + 0.05, r * 0.90), (-h + 0.46, r * 0.92)])
    m.revolve([(-h + 0.46, r * 0.92), (-h + 0.50, r)], "paint", False)
    m.revolve([(-h + 0.50, r), (-0.2, r), (0.3, r), (neck - 0.03, r)])
    m.revolve([(neck - 0.03, r), (neck - 0.02, r * 0.95), (neck, r * 0.95), (neck + 0.01, r)], "metal", False)
    m.revolve([(neck + 0.01, r), (h - 0.42, r)])
    sensor_head(m, h - 0.42, h - 0.185, r)
    # raised joint rings
    for y in (-h + 0.50, -h + 0.66, -0.12, 0.36, neck - 0.06):
        m.revolve([(y, r * 0.99), (y, r + 0.005), (y + 0.018, r + 0.005), (y + 0.018, r * 0.99)], "paint", False)
    # access plates on the sides
    for x in (1.0, -1.0):
        plate(m, [(x * 0.149, -0.02, -0.045), (x * 0.149, 0.20, -0.045), (x * 0.149, 0.20, 0.045),
                  (x * 0.149, -0.02, 0.045)], "paint", 0.0, -0.014, 0.004)

    # the box of the cooling system on the tail
    low = [(-0.10, -h + 0.02, 0.105), (0.10, -h + 0.02, 0.105), (0.10, -h + 0.36, 0.105), (-0.10, -h + 0.36, 0.105)]
    mid = [(x, y, 0.185) for x, y, _ in low]
    prism(m, low, mid, "paint")
    prism(m, [(x * 1.08, y, 0.185) for x, y, _ in low], [(x * 1.08, y, 0.200) for x, y, _ in low], "metal")
    prism(m, [(-0.09, -h + 0.04, 0.200), (0.09, -h + 0.04, 0.200), (0.09, -h + 0.32, 0.200), (-0.09, -h + 0.32, 0.200)],
          [(-0.07, -h + 0.05, 0.255), (0.07, -h + 0.05, 0.255), (0.07, -h + 0.24, 0.255), (-0.07, -h + 0.24, 0.255)], "dark")

    # the ram air scoop below the tail, its mouth to the front
    mouth = h * -1 + 0.62
    a = [(-0.085, mouth, -0.135), (0.085, mouth, -0.135), (0.070, mouth - 0.03, -0.250), (-0.070, mouth - 0.03, -0.250)]
    b = [(-0.075, -h + 0.06, -0.110), (0.075, -h + 0.06, -0.110), (0.055, -h + 0.16, -0.185), (-0.055, -h + 0.16, -0.185)]
    prism(m, b, a, "paint")
    inside = [Vector(q) for q in a]
    centre = sum(inside, Vector()) / 4
    prism(m, [q.lerp(centre, 0.2) for q in inside], [q.lerp(centre, 0.2) + Vector((0, 0.004, 0)) for q in inside], "dark")

    # the adapter: as wide as the pod, its front end running out thin over the head
    def section(y, z0, z1, w0, w1):
        return [(-w0, y, z0), (w0, y, z0), (w1, y, z1), (-w1, y, z1)]

    sections = [section(-h + 0.38, 0.150, 0.275, 0.045, 0.120), section(-h + 0.56, 0.125, 0.275, 0.075, 0.155),
                section(h - 0.62, 0.125, 0.275, 0.075, 0.155), section(h - 0.40, 0.165, 0.262, 0.060, 0.135),
                section(h - 0.12, 0.222, 0.236, 0.015, 0.075)]
    m.plain(list(reversed(sections[0])), "paint")
    for one, two in zip(sections, sections[1:]):
        for i in range(4):
            j = (i + 1) % 4
            m.plain([one[i], one[j], two[j], two[i]], "paint")
    m.plain(sections[-1], "paint")

    # panels, vent strips and screws on its top
    def box(x0, x1, y0, y1, name, high):
        corners = [(x0, y0, 0.272), (x1, y0, 0.272), (x1, y1, 0.272), (x0, y1, 0.272)]
        prism(m, corners, [(x, y, 0.275 + high) for x, y, _ in corners], name)

    for y0, y1 in ((-0.56, -0.28), (-0.12, 0.26), (0.38, 0.56)):
        box(-0.085, 0.085, y0, y1, "paint", 0.006)
    for y in (-0.60, 0.30):
        for k in range(8):
            box(-0.075 + k * 0.019, -0.065 + k * 0.019, y, y + 0.05, "metal", 0.004)
    for k in range(26):
        for x in (-0.130, 0.122):
            box(x, x + 0.008, -0.62 + k * 0.05, -0.612 + k * 0.05, "dark", 0.002)
    return m


def asq213():
    """The HARM targeting system AN/ASQ-213: a slim tube with a blunt radome, hung close under a short adapter.
    Length and diameter are the published ones, the rest is from memory of pictures. The origin is the station:
    the body hangs a little above it, so that the adapter reaches where that of the AAQ-33 does."""
    m = Missile("ASQ-213", 1.42, 0.102)
    h, r = m.half, m.radius
    nose = 0.22
    cap = [(h - nose + nose * math.sin(math.pi / 2 * i / 10), r * max(0.0, math.cos(math.pi / 2 * i / 10)) ** 0.55)
           for i in range(11)]
    cap[-1] = (h, 0.0)
    m.revolve([(-h, 0.0), (-h, r * 0.55), (-h + 0.16, r * 0.97), (-h + 0.18, r), (-0.2, r), (0.2, r), (h - nose, r)])
    m.revolve(cap)
    for y in (h - nose - 0.012, 0.18, -0.22, -h + 0.18):
        m.revolve([(y, r * 0.99), (y, r + 0.004), (y + 0.014, r + 0.004), (y + 0.014, r * 0.99)], "metal", False)
    # access plates on the sides and the end cap of the tail
    for x in (1.0, -1.0):
        plate(m, [(x * 0.101, -0.16, -0.030), (x * 0.101, 0.12, -0.030), (x * 0.101, 0.12, 0.030),
                  (x * 0.101, -0.16, 0.030)], "paint", 0.0, -0.012, 0.003)
    m.revolve([(-h - 0.012, 0.0), (-h - 0.012, r * 0.30), (-h + 0.002, r * 0.34)], "dark", False)

    # lift the pod to where it hangs
    lift = 0.09
    m.faces = [([p + Vector((0, 0, lift)) for p in points], uvs, smooth) for points, uvs, smooth in m.faces]

    # the adapter up to the chin station, thinner towards both ends
    def section(y, z0, z1, w):
        return [(-w, y, z0), (w, y, z0), (w, y, z1), (-w, y, z1)]

    sections = [section(-0.46, 0.185, 0.215, 0.020), section(-0.36, 0.175, 0.275, 0.045),
                section(0.30, 0.175, 0.275, 0.045), section(0.44, 0.185, 0.215, 0.020)]
    m.plain(list(reversed(sections[0])), "paint")
    for one, two in zip(sections, sections[1:]):
        for i in range(4):
            j = (i + 1) % 4
            m.plain([one[i], one[j], two[j], two[i]], "paint")
    m.plain(sections[-1], "paint")
    # the lugs and the braces that hold it still
    for y in (-0.24, 0.20):
        for x in (-0.062, 0.038):
            low = [(x, y, 0.180), (x + 0.024, y, 0.180), (x + 0.024, y + 0.05, 0.180), (x, y + 0.05, 0.180)]
            prism(m, low, [(a, b, 0.235) for a, b, _ in low], "metal")
    return m


# ---------------------------------------------------------------- bombs
KIT = "optic"                 # the patch the fins of a guidance kit are painted with


def lugs(m, apart, r):
    """The two suspension lugs on top."""
    for y in (-apart / 2, apart / 2):
        low = [(-0.011, y - 0.028, r - 0.012), (0.011, y - 0.028, r - 0.012), (0.011, y + 0.028, r - 0.012),
               (-0.011, y + 0.028, r - 0.012)]
        prism(m, low, [(a, b * 1.0, r + 0.025) for a, b, _ in low], "metal")


def ogive(y0, y1, r0, r1, steps=10):
    """From radius r0 at y0 forwards to r1 at y1, rounded."""
    return [(y0 + (y1 - y0) * i / steps, r1 + (r0 - r1) * math.cos(math.pi / 2 * i / steps) ** 0.8) for i in range(steps + 1)]


def dumb(name, length, r, nose, boat, span, apart):
    """A low drag general purpose bomb with the conical fin: Mk-82 and Mk-84."""
    m = Missile(name, length, r)
    h = m.half
    m.revolve([(-h, 0.0), (-h, r * 0.34), (-h + 0.04, r * 0.40), (-h + boat * 0.65, r * 0.78), (-h + boat, r * 0.96),
               (-h + boat + 0.12, r), (h - nose, r)])
    m.revolve(ogive(h - nose, h - 0.07, r, r * 0.26))
    # the fuze in the nose
    m.revolve([(h - 0.07, r * 0.26), (h - 0.06, r * 0.19), (h - 0.015, r * 0.11), (h, 0.0)], "metal", False)
    half = span * 0.5
    m.fins([(r * 0.50, -h + boat * 0.82), (half, -h + boat * 0.36), (half, -h + 0.01), (r * 0.30, -h + 0.01)], r * 0.05)
    lugs(m, apart, r)
    return m


def mk82():
    return dumb("MK-82", 2.22, 0.1365, 0.62, 0.66, 0.384, 0.356)


def mk84():
    return dumb("MK-84", 3.28, 0.229, 0.95, 0.95, 0.64, 0.762)


def jdam(name, length, r, nose, tail, span, apart):
    """The warhead of a Mk-82 or Mk-84 with the guidance tail and the strakes of a JDAM."""
    m = Missile(name, length, r)
    h = m.half
    end = -h + tail                # where the tail kit meets the bomb body
    m.revolve([(-h, 0.0), (-h, r * 0.48), (-h + 0.03, r * 0.56), (-h + 0.12, r * 0.60), (end - 0.20, r * 0.82),
               (end, r * 0.98), (end + 0.06, r), (h - nose, r)])
    m.revolve(ogive(h - nose, h - 0.07, r, r * 0.26))
    m.revolve([(h - 0.07, r * 0.26), (h - 0.06, r * 0.19), (h - 0.015, r * 0.11), (h, 0.0)], "metal", False)
    m.revolve([(end - 0.01, r * 0.97), (end - 0.01, r * 0.99 + 0.006), (end + 0.02, r * 1.0 + 0.006),
               (end + 0.02, r * 0.99)], "metal", False)
    half = span * 0.5
    m.fins([(r * 0.62, -h + tail * 0.60), (half, -h + tail * 0.28), (half, -h + 0.03), (r * 0.50, -h + 0.03)], r * 0.05, KIT)
    # the strakes round the middle
    m.fins([(r * 0.97, h - nose - 0.04), (r * 1.30, h - nose - 0.20), (r * 1.30, end + 0.28), (r * 0.97, end + 0.16)],
           r * 0.07, KIT)
    lugs(m, apart, r)
    return m


def gbu38():
    return jdam("GBU-38", 2.36, 0.1365, 0.62, 0.80, 0.50, 0.356)


def gbu31():
    return jdam("GBU-31", 3.88, 0.229, 0.95, 1.15, 0.64, 0.762)


def paveway2(name, length, r, span, apart, out):
    """Paveway II: the weathervaning seeker head on its neck, the control canards, a Mk-80 body and the tail with its
    wings, folded under the aircraft and sprung out once it has left."""
    big = r > 0.2
    name += "W" if out else ""
    m = Missile(name, length, r)
    h = m.half
    k = 1.25 if big else 1.0
    tail = 0.62 * k                # the airfoil group
    front = 0.78 * k               # computer control group with the seeker
    nose = 0.52 * k                # the ogive of the bomb body
    start = h - front              # where the control group begins
    m.revolve([(-h, 0.0), (-h, r * 0.55), (-h + 0.04, r * 0.62), (-h + tail - 0.10, r * 0.66), (-h + tail, r * 0.80),
               (-h + tail + 0.22, r), (start - nose, r)])
    m.revolve(ogive(start - nose, start, r, 0.080 * k))
    m.revolve([(start, 0.080 * k), (start + 0.04, 0.073 * k), (h - 0.27, 0.073 * k), (h - 0.22, 0.050 * k)])
    # the neck the seeker head swivels on
    m.revolve([(h - 0.22, 0.050 * k), (h - 0.20, 0.022), (h - 0.14, 0.022)], "metal", False)
    head = 0.056 * k
    m.revolve([(h - 0.145, 0.022), (h - 0.14, head), (h - 0.055, head)], KIT, False)
    dome = [(h - 0.055 + 0.055 * math.sin(math.pi / 2 * i / 6), head * math.cos(math.pi / 2 * i / 6)) for i in range(7)]
    dome[-1] = (h, 0.0)
    m.revolve(dome, "glass")
    # the ring that keeps the head into the wind
    ring = head * 1.55
    m.revolve([(h - 0.17, ring), (h - 0.10, ring), (h - 0.10, ring - 0.005), (h - 0.17, ring - 0.005), (h - 0.17, ring)],
              KIT, False)
    m.fins([(head * 0.9, h - 0.11), (ring - 0.002, h - 0.115), (ring - 0.002, h - 0.15), (head * 0.9, h - 0.145)], 0.004, KIT)
    # the canards that steer it
    reach = r * 1.65
    m.fins([(0.068 * k, h - 0.30), (reach, h - front + 0.13), (reach, h - front + 0.04), (0.068 * k, h - front + 0.04)],
           0.012, KIT)
    # the collar of the wings and the wings themselves
    m.revolve([(-h + 0.06, r * 0.64), (-h + 0.07, r * 0.74), (-h + 0.30, r * 0.76), (-h + 0.31, r * 0.66)], "metal", False)
    if out:
        wing = span * 0.5
        m.fins([(r * 0.62, -h + tail * 0.88), (wing, -h + 0.19), (wing, -h + 0.02), (r * 0.55, -h + 0.04)], 0.012, KIT)
    else:
        stub = r * 1.28
        m.fins([(r * 0.62, -h + tail * 0.92), (stub, -h + tail * 0.70), (stub, -h + 0.02), (r * 0.55, -h + 0.04)], 0.016, KIT)
    lugs(m, apart, r)
    return m


def gbu24(out):
    """Paveway III on the BLU-109 penetrator: a long guidance section with a glass nose, small canards, strakes along
    the adapter and the large folding wings."""
    m = Missile("GBU-24W" if out else "GBU-24", 4.39, 0.184)
    h, r = m.half, m.radius
    joint = h - 1.36               # the end of the warhead
    m.revolve([(-h, 0.0), (-h, r * 0.62), (-h + 0.05, r * 0.70), (-h + 0.72, r * 0.80), (-h + 0.80, r), (joint - 0.22, r),
               (joint - 0.08, r * 0.90), (joint, r * 0.68)])
    front = 0.116
    m.revolve([(joint, r * 0.68), (joint + 0.02, front), (h - 0.34, front), (h - 0.12, front * 0.80)])
    cap = [(h - 0.12 + 0.12 * math.sin(math.pi / 2 * i / 8), front * 0.80 * math.cos(math.pi / 2 * i / 8)) for i in range(9)]
    cap[-1] = (h, 0.0)
    m.revolve(cap, "glass")
    m.revolve([(h - 0.13, front * 0.81), (h - 0.12, front * 0.87), (h - 0.09, front * 0.76)], "metal", False)
    m.fins([(front * 0.96, h - 0.52), (0.255, h - 0.64), (0.255, h - 0.80), (front * 0.96, h - 0.78)], 0.012, KIT)
    m.fins([(r * 0.97, joint - 0.28), (r + 0.050, joint - 0.42), (r + 0.050, -h + 1.05), (r * 0.97, -h + 0.92)], 0.014, KIT)
    m.revolve([(-h + 0.10, r * 0.72), (-h + 0.11, r * 0.90), (-h + 0.66, r * 0.94), (-h + 0.67, r * 0.82)], KIT, False)
    if out:
        m.fins([(r * 0.85, -h + 0.66), (1.015, -h + 0.30), (1.015, -h + 0.07), (r * 0.80, -h + 0.12)], 0.014, KIT)
    else:
        m.fins([(r * 0.85, -h + 0.66), (r + 0.075, -h + 0.52), (r + 0.075, -h + 0.07), (r * 0.80, -h + 0.12)], 0.020, KIT)
    lugs(m, 0.762, r)
    return m


def ter9a():
    """The triple ejector rack. Its origin is the station; the lugs reach up into the pylon, one ejector looks down
    and one to each side."""
    m = Missile("TER-9A", 1.30, 0.09)

    def section(y, top, mid, low, w0, w1, w2):
        return [(-w2, y, low), (w2, y, low), (w1, y, mid), (w0, y, top), (-w0, y, top), (-w1, y, mid)]

    sections = [section(-0.65, 0.070, 0.030, 0.000, 0.015, 0.025, 0.012),
                section(-0.48, 0.100, 0.000, -0.085, 0.045, 0.085, 0.036),
                section(0.46, 0.100, 0.000, -0.085, 0.045, 0.085, 0.036),
                section(0.65, 0.070, 0.030, 0.000, 0.015, 0.025, 0.012)]
    m.plain(list(reversed(sections[0])), "paint")
    for one, two in zip(sections, sections[1:]):
        for i in range(6):
            j = (i + 1) % 6
            m.plain([one[i], one[j], two[j], two[i]], "paint")
    m.plain(sections[-1], "paint")
    for y in (-0.178, 0.178):
        low = [(-0.012, y - 0.03, 0.09), (0.012, y - 0.03, 0.09), (0.012, y + 0.03, 0.09), (-0.012, y + 0.03, 0.09)]
        prism(m, low, [(a, b, 0.135) for a, b, _ in low], "metal")
    # the three ejector units with their sway braces
    for y in (-0.20, 0.20):
        low = [(-0.05, y - 0.045, -0.112), (0.05, y - 0.045, -0.112), (0.05, y + 0.045, -0.112), (-0.05, y + 0.045, -0.112)]
        prism(m, low, [(a, b, -0.080) for a, b, _ in low], "dark")
        for side in (-1.0, 1.0):
            rod(m, Vector((side * 0.060, y, -0.010)), Vector((side * 0.100, y, -0.030)), 0.028, "dark")
    for y in (-0.40, 0.40):
        rod(m, Vector((-0.075, y, 0.0)), Vector((0.075, y, 0.0)), 0.012, "metal")
    return m


def lau88():
    """The triple rail launcher of the Maverick: a body under the pylon, one rail under it and one to each side. The
    places of the missiles are those of tools/gen_configs.py."""
    m = Missile("LAU-88", 1.80, 0.09)

    def beam(x, z, wide, high, long, name, nose=0.10):
        sections = []
        for y, share in ((-long / 2, 0.6), (-long / 2 + nose, 1.0), (long / 2 - nose, 1.0), (long / 2, 0.6)):
            w, h = wide * share / 2, high * share / 2
            sections.append([(x - w, y, z - h), (x + w, y, z - h), (x + w, y, z + h), (x - w, y, z + h)])
        m.plain(list(reversed(sections[0])), name)
        for one, two in zip(sections, sections[1:]):
            for i in range(4):
                j = (i + 1) % 4
                m.plain([one[i], one[j], two[j], two[i]], name)
        m.plain(sections[-1], name)

    beam(0, 0.030, 0.150, 0.150, 1.55, "paint", 0.22)
    # the lugs into the pylon
    for y in (-0.178, 0.178):
        low = [(-0.012, y - 0.03, 0.10), (0.012, y - 0.03, 0.10), (0.012, y + 0.03, 0.10), (-0.012, y + 0.03, 0.10)]
        prism(m, low, [(a, b, 0.145) for a, b, _ in low], "metal")
    # the rail underneath on its keel
    beam(0, -0.195, 0.040, 0.300, 1.10, "paint")
    beam(0, -0.345, 0.115, 0.050, 1.65, "metal")
    # the shoulder rails, standing on edge towards their missiles
    for side in (-1.0, 1.0):
        beam(side * 0.150, -0.150, 0.045, 0.115, 1.65, "metal")
        for y in (-0.45, 0.45):
            rod(m, Vector((side * 0.050, y, -0.010)), Vector((side * 0.140, y, -0.130)), 0.026, "paint")
        for y in (-0.80, 0.80):
            low = [(side * 0.150 - 0.015, y - 0.02, -0.21), (side * 0.150 + 0.015, y - 0.02, -0.21),
                   (side * 0.150 + 0.015, y + 0.02, -0.21), (side * 0.150 - 0.015, y + 0.02, -0.21)]
            prism(m, low, [(a, b, -0.09) for a, b, _ in low], "dark")
    return m


def bombs():
    return [mk82(), mk84(), gbu38(), gbu31(),
            paveway2("GBU-12", 3.27, 0.1365, 1.34, 0.356, False), paveway2("GBU-12", 3.27, 0.1365, 1.34, 0.356, True),
            paveway2("GBU-10", 4.32, 0.229, 1.68, 0.762, False), paveway2("GBU-10", 4.32, 0.229, 1.68, 0.762, True),
            gbu24(False), gbu24(True), ter9a(), lau88()]


def build(missile, preview):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    mesh = bpy.data.meshes.new("Body")
    bm = bmesh.new()
    layer = bm.loops.layers.uv.new("UVMap")
    for number, (points, uvs, smooth) in enumerate(missile.faces):
        if len({tuple(round(c, 5) for c in p) for p in points}) < 3:
            continue
        face = bm.faces.new([bm.verts.new(p) for p in points])
        face.smooth = smooth
        face.material_index = 1 if number in missile.panes else 0
        for loop, uv in zip(face.loops, uvs):
            loop[layer].uv = uv
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=0.00005)
    bmesh.ops.dissolve_degenerate(bm, dist=0.00005, edges=bm.edges)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(mesh)
    bm.free()
    mesh.set_sharp_from_angle(angle=math.radians(35))
    material = bpy.data.materials.new("ISA_FC_" + missile.name.replace("-", ""))
    mesh.materials.append(material)
    if missile.panes:
        mesh.materials.append(bpy.data.materials.new(material.name + "Glass"))
    obj = bpy.data.objects.new("Body", mesh)
    bpy.context.scene.collection.objects.link(obj)

    folder = os.path.join(MOD, "Assets", "Weapons", "Ammo", missile.name)
    os.makedirs(folder, exist_ok=True)
    bpy.ops.export_scene.fbx(filepath=os.path.join(folder, missile.name + ".fbx"), object_types={"MESH"},
                             add_leaf_bones=False, bake_anim=False)
    lo = [min(v.co[i] for v in mesh.vertices) for i in range(3)]
    hi = [max(v.co[i] for v in mesh.vertices) for i in range(3)]
    print("WROTE %s faces %d x %.3f..%.3f y %.3f..%.3f z %.3f..%.3f" % (
        missile.name, len(mesh.polygons), lo[0], hi[0], lo[1], hi[1], lo[2], hi[2]))
    if preview and missile.name == "AAQ-33":
        picture(missile, material, folder, preview, Vector((1.7, 2.2, 1.7)), "_above", 2.35, (2200, 1800))
        for item in [o for o in bpy.context.scene.collection.objects if o.type == "CAMERA"]:
            bpy.data.objects.remove(item)
        picture(missile, material, folder, preview, Vector((0.8, 2.2, -0.65)), "_below", 2.35, (2200, 1800))
        picture(missile, material, folder, preview, Vector((0.55, 2.2, 0.45)), "_front", 2.35, (2200, 1800))
    elif preview:
        picture(missile, material, folder, preview)


def picture(missile, material, folder, out, where=Vector((3.0, 1.2, 1.4)), suffix="", scale=4.6, size=(1400, 500)):
    """A side view with the painted texture, to be looked at."""
    texture = os.path.join(folder, "Data", missile.name + "_BCR.png")
    material.use_nodes = True
    node = material.node_tree.nodes.new("ShaderNodeTexImage")
    if os.path.exists(texture):
        node.image = bpy.data.images.load(texture)
        node.image.alpha_mode = "NONE"
    material.node_tree.nodes.active = node
    scene = bpy.context.scene
    camera = bpy.data.objects.new("Camera", bpy.data.cameras.new("Camera"))
    camera.data.type = "ORTHO"
    # one scale for all, so that their sizes can be compared
    camera.data.ortho_scale = scale
    camera.location = where
    camera.rotation_euler = (-where).to_track_quat("-Z", "Y").to_euler()
    scene.collection.objects.link(camera)
    scene.camera = camera
    scene.render.engine = "BLENDER_WORKBENCH"
    scene.display.shading.light = "STUDIO"
    scene.display.shading.color_type = "TEXTURE"
    meshes = [o.data for o in scene.collection.objects if o.type == "MESH"]
    if missile.panes and meshes:
        scene.render.engine = "BLENDER_EEVEE"
        shader = material.node_tree.nodes.get("Principled BSDF")
        if shader:
            material.node_tree.links.new(node.outputs["Color"], shader.inputs["Base Color"])
        see = meshes[0].materials[1]
        see.use_nodes = True
        see.surface_render_method = "BLENDED"
        tinted = see.node_tree.nodes.get("Principled BSDF")
        tinted.inputs["Base Color"].default_value = (0.20, 0.12, 0.02, 1)
        tinted.inputs["Alpha"].default_value = 0.42
        tinted.inputs["Roughness"].default_value = 0.08
    scene.render.resolution_x, scene.render.resolution_y = size
    scene.render.film_transparent = False
    scene.world = bpy.data.worlds.new("World")
    scene.world.color = (0.42, 0.52, 0.62)
    if missile.panes:
        scene.world.use_nodes = True
        back = scene.world.node_tree.nodes["Background"]
        back.inputs["Color"].default_value = (0.42, 0.52, 0.62, 1)
        back.inputs["Strength"].default_value = 0.9
        for direction, strength in (((-0.5, -0.8, -0.6), 2.2), ((0.8, -0.3, -0.2), 0.9), ((0.1, -0.9, 0.5), 0.8)):
            lamp = bpy.data.lights.new("sun", "SUN")
            lamp.energy = strength
            beam = bpy.data.objects.new("sun", lamp)
            beam.rotation_euler = Vector(direction).to_track_quat("-Z", "Y").to_euler()
            scene.collection.objects.link(beam)
    scene.view_settings.view_transform = "Standard"
    scene.render.filepath = os.path.join(out, missile.name + suffix + ".png")
    bpy.ops.render.render(write_still=True)


def main():
    rest = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    preview = rest[0] if rest else None
    missiles = [aim9m(), aim9x(), aim120c()] + [agm65(v) for v in "DEGHKL"] + [agm88(v) for v in "CEG"] + [aaq33(), asq213()] + bombs()
    for missile in missiles:
        # names after the preview folder: only those
        if len(rest) < 2 or missile.name in rest[1:]:
            build(missile, preview)


main()
