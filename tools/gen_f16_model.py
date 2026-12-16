"""Builds the F-16C: the airframe with its cockpit, and each moving part on its own, and exports them as FBX.

    blender -b --factory-startup -P tools/gen_f16_model.py -- [preview folder]

Everything is drawn in the aircraft's own frame of f16_data.py (x right, y up, z forward) and turned for Blender
(nose +Y, up +Z) at the end. Shaped after the published dimensions and general views, not after drawings.
Run gen_f16_assets.py first: the previews wear its textures. Since 2026-12 the outside is the free model of
gen_f16_exterior.py: run that after this one; it keeps this file's cockpit, throttle, pedals, tanks, screens and
switches and writes the airframe, control surfaces, gear and parked model over this one's.
"""
import math
import os
import sys

import bmesh
import bpy
from mathutils import Vector

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import f16_controls as F16C
import f16_data as D  # noqa: E402
from f16_output import f16_path

ROOT = os.path.dirname(HERE)
V = Vector
SKIN, SIDE, DETAIL, GLASS = "ISA_FC_F16Skin", "ISA_FC_F16Side", "ISA_FC_F16Detail", "ISA_FC_F16Glass"
CANOPY_GOLD = "ISA_FC_F16Canopy"
SCREEN = "ISA_FC_F16Screen"

# plain colours of the detail texture, in the order gen_f16_assets.py paints them
PATCHES = ("paint", "dark", "interior", "black", "seat", "metal", "steel", "tyre", "white", "yellow", "red", "green",
           "lens", "radome", "strap", "duct")


def patch_uv(name):
    i = PATCHES.index(name)
    return ((i * 128 + 64) / 2048.0, 1.0 - (1984 / 2048.0))


# pictures of the detail texture: name -> left, top, right, bottom in its pixels (gen_f16_assets.py draws them)
from f16_layout import *  # noqa: E402


class Mesh:
    def __init__(self, name, origin=(0, 0, 0)):
        self.name = name
        self.origin = V(origin)
        self.faces = []

    # ------------------------------------------------------------ faces
    def face(self, points, mat, uvs, smooth=False):
        self.faces.append(([V(p) for p in points], mat, uvs, smooth))

    @staticmethod
    def normal(points):
        n = V((0, 0, 0))
        for i, a in enumerate(points):
            b = points[(i + 1) % len(points)]
            n += V(((a.y - b.y) * (a.z + b.z), (a.z - b.z) * (a.x + b.x), (a.x - b.x) * (a.y + b.y)))
        return n.normalized() if n.length > 1e-12 else V((0, 1, 0))

    def oriented(self, points, inside=None, toward=None):
        pts = [V(p) for p in points]
        centre = sum(pts, V()) / len(pts)
        n = self.normal(pts)
        if inside is not None and n.dot(centre - V(inside)) < 0:
            pts.reverse()
        if toward is not None and n.dot(V(toward) - centre) < 0:
            pts.reverse()
        return pts

    def skin(self, points, inside=None, toward=None, smooth=True, paint="paint"):
        """A face of the painted exterior: mapped from above, below or from a side, whichever it faces most."""
        pts = self.oriented(points, inside, toward)
        n = self.normal(pts)
        ax, ay, az = abs(n.x), abs(n.y), abs(n.z)
        if az > 0.8:
            self.face(pts, DETAIL, [patch_uv(paint)] * len(pts), smooth)
        elif ay >= ax * 0.9:
            uvs = []
            for p in [q + self.origin for q in pts]:
                u = (p.z - D.ZMIN) * D.PPM / 4096.0
                row = (p.x - D.XMIN) * D.PPM if n.y > 0 else 2048 + (D.XMAX - p.x) * D.PPM
                uvs.append((u, 1.0 - row / 4096.0))
            self.face(pts, SKIN, uvs, smooth)
        else:
            uvs = []
            for p in [q + self.origin for q in pts]:
                u = ((D.ZMAX - p.z) if n.x < 0 else (p.z - D.ZMIN)) * D.PPM / 4096.0
                row = (D.YMAX - p.y) * D.PPM + (0 if n.x < 0 else 1024)
                uvs.append((u, 1.0 - row / 2048.0))
            self.face(pts, SIDE, uvs, smooth)

    def plain(self, points, patch, inside=None, toward=None, smooth=False):
        pts = self.oriented(points, inside, toward)
        self.face(pts, DETAIL, [patch_uv(patch)] * len(pts), smooth)

    def glass(self, points, smooth=True):
        self.face(points, GLASS, [(0.5, 0.5)] * len(points), smooth)

    def picture(self, rect, corners, toward):
        """A four cornered face wearing a picture. corners: top left, top right, bottom right, bottom left."""
        left, top, right, bottom = RECTS[rect]
        uvs = [(left / 2048.0, 1 - top / 2048.0), (right / 2048.0, 1 - top / 2048.0),
               (right / 2048.0, 1 - bottom / 2048.0), (left / 2048.0, 1 - bottom / 2048.0)]
        pts = [V(c) for c in corners]
        if self.normal(pts).dot(V(toward) - sum(pts, V()) / 4) < 0:
            pts.reverse()
            uvs.reverse()
        self.face(pts, DETAIL, uvs, False)

    # ------------------------------------------------------------ solids
    def prism(self, bottom, top, patch):
        """A closed solid between two loops with as many corners."""
        a, b = [V(p) for p in bottom], [V(p) for p in top]
        inside = (sum(a, V()) + sum(b, V())) / (len(a) * 2)
        self.plain(a, patch, inside=inside)
        self.plain(b, patch, inside=inside)
        for i in range(len(a)):
            j = (i + 1) % len(a)
            self.plain([a[i], a[j], b[j], b[i]], patch, inside=inside)

    def box(self, centre, size, patch, right=(1, 0, 0), up=(0, 1, 0)):
        c, r, u = V(centre), V(right).normalized(), V(up).normalized()
        f = r.cross(u).normalized()
        hx, hy, hz = size[0] * 0.5, size[1] * 0.5, size[2] * 0.5
        if getattr(self, "bevel", 0) and min(size) > 0.004:
            self.chamfered(c, (r, u, f), (hx, hy, hz), min(self.bevel, min(size) * 0.22), patch)
            return
        low = [c - u * hy + r * sx * hx + f * sz * hz for sx, sz in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
        self.prism(low, [p + u * size[1] for p in low], patch)

    def chamfered(self, c, axes, half, cut, patch):
        """A box with its twelve edges and eight corners taken off."""
        def at(sign, a):
            """the corner of the given signs, as it lies on the face across axis a"""
            return sum((axes[k] * (sign[k] * (half[k] - (0 if k == a else cut))) for k in range(3)), c)

        def of(a, sa, b, sb, d, sd):
            sign = [0, 0, 0]
            sign[a], sign[b], sign[d] = sa, sb, sd
            return sign

        for a in range(3):
            b, d = (a + 1) % 3, (a + 2) % 3
            for sa in (-1, 1):
                self.plain([at(of(a, sa, b, sb, d, sd), a) for sb, sd in ((-1, -1), (1, -1), (1, 1), (-1, 1))], patch,
                           inside=c)
                for sb in (-1, 1):
                    self.plain([at(of(a, sa, b, sb, d, -1), a), at(of(a, sa, b, sb, d, -1), b),
                                at(of(a, sa, b, sb, d, 1), b), at(of(a, sa, b, sb, d, 1), a)], patch, inside=c)
        for sx in (-1, 1):
            for sy in (-1, 1):
                for sz in (-1, 1):
                    self.plain([at((sx, sy, sz), k) for k in range(3)], patch, inside=c)

    def tube(self, path, radii, patch, segments=12, caps=True):
        """A round rod through the points of a path, its radius at each."""
        pts = [V(p) for p in path]
        if not isinstance(radii, (list, tuple)):
            radii = [radii] * len(pts)
        rings = []
        for i, p in enumerate(pts):
            way = (pts[min(i + 1, len(pts) - 1)] - pts[max(i - 1, 0)]).normalized()
            side = way.orthogonal().normalized()
            if rings:
                # keep the rings from twisting against each other
                old = rings[-1][0] - pts[i - 1]
                keep = old - way * old.dot(way)
                if keep.length > 1e-6:
                    side = keep.normalized()
            other = way.cross(side)
            rings.append([p + (side * math.cos(k * 2 * math.pi / segments) + other * math.sin(k * 2 * math.pi / segments)) * radii[i]
                          for k in range(segments)])
        for i in range(len(rings) - 1):
            middle = (pts[i] + pts[i + 1]) * 0.5
            for k in range(segments):
                j = (k + 1) % segments
                self.plain([rings[i][k], rings[i][j], rings[i + 1][j], rings[i + 1][k]], patch, inside=middle, smooth=True)
        if caps:
            self.plain(rings[0], patch, inside=pts[1])
            self.plain(rings[-1], patch, inside=pts[-2])

    def loft(self, rings, centres, painter, closed=True, skip=None):
        """Skins neighbouring rings. painter(points, inside) adds one face."""
        for i in range(len(rings) - 1):
            a, b = rings[i], rings[i + 1]
            inside = (V(centres[i]) + V(centres[i + 1])) * 0.5
            n = len(a)
            for k in range(n if closed else n - 1):
                j = (k + 1) % n
                if skip and skip(i, k):
                    continue
                quad = []
                for p in (a[k], a[j], b[j], b[k]):
                    if not quad or (V(p) - V(quad[-1])).length > 1e-5:
                        quad.append(p)
                if len(quad) > 2 and (V(quad[0]) - V(quad[-1])).length < 1e-5:
                    quad.pop()
                if len(quad) > 2:
                    painter(quad, inside)


# ---------------------------------------------------------------- the fuselage
# z, top, bottom, half width of the body, half width at the chine (the strake), height of the chine
FUSELAGE = [
    (7.84, 1.874, 1.826, 0.024, 0.025, 1.85), (7.65, 1.965, 1.780, 0.095, 0.100, 1.87),
    (7.30, 2.105, 1.732, 0.190, 0.200, 1.91), (6.70, 2.290, 1.708, 0.290, 0.310, 1.97),
    (6.00, 2.440, 1.700, 0.370, 0.400, 2.02), (5.43, 2.570, 1.700, 0.450, 0.500, 2.03),
    (4.80, 2.600, 1.700, 0.530, 0.620, 2.03), (4.20, 2.620, 1.690, 0.575, 0.720, 2.03),
    (3.60, 2.630, 1.680, 0.605, 0.820, 2.03), (3.00, 2.690, 1.660, 0.645, 0.940, 2.025),
    (2.30, 2.865, 1.590, 0.695, 1.080, 2.010), (1.80, 2.845, 1.520, 0.750, 1.190, 1.995),
    (1.10, 2.795, 1.450, 0.800, 1.310, 1.975), (0.00, 2.745, 1.385, 0.850, 1.350, 1.960),
    (-1.50, 2.705, 1.375, 0.880, 1.340, 1.960), (-2.40, 2.655, 1.400, 0.890, 1.300, 1.960),
    (-3.50, 2.580, 1.440, 0.800, 1.260, 1.955), (-4.60, 2.505, 1.430, 0.640, 1.040, 1.950),
    (-4.75, 2.495, 1.440, 0.600, 0.940, 1.950),
]
SILL = 0.40                      # half width of the cockpit opening
OPENING = (3.30, 5.30)


def table(rows, z):
    """The row of the table at z, smoothed between its neighbours."""
    if z >= rows[0][0]:
        return rows[0]
    if z <= rows[-1][0]:
        return rows[-1]
    i = 0
    while rows[i + 1][0] > z:
        i += 1
    a, b = rows[i], rows[i + 1]
    t = (a[0] - z) / (a[0] - b[0])
    p, q = rows[max(i - 1, 0)], rows[min(i + 2, len(rows) - 1)]
    out = [z]
    for k in range(1, len(a)):
        m0 = (b[k] - p[k]) / max(1e-6, p[0] - b[0]) * (a[0] - b[0])
        m1 = (q[k] - a[k]) / max(1e-6, a[0] - q[0]) * (a[0] - b[0])
        t2, t3 = t * t, t * t * t
        value = (2 * t3 - 3 * t2 + 1) * a[k] + (t3 - 2 * t2 + t) * m0 + (-2 * t3 + 3 * t2) * b[k] + (t3 - t2) * m1
        low, high = min(a[k], b[k]), max(a[k], b[k])
        out.append(min(high, max(low, value)))
    return tuple(out)


def shoulder(top, yc):
    return yc + (top - yc) * 0.40


def top_y(z, x):
    """The height of the fuselage's upper surface at x."""
    _, top, _, wid, _, yc = table(FUSELAGE, z)
    s = min(1.0, abs(x) / max(wid, 1e-6))
    ys = shoulder(top, yc)
    return ys + (top - ys) * max(0.0, 1.0 - s ** 2.4) ** (1.0 / 2.4)


# z, height of the canopy's lower edge: from its tip it only ever rises toward the tail, with no dip or hump. The two
# ends lie on the fuselage's own top
EDGE_LINE = [(5.75, 2.501), (5.30, 2.508), (4.50, 2.519), (3.75, 2.538), (3.20, 2.590), (2.80, 2.678), (2.45, 2.795),
             (2.20, 2.856)]


def canopy_foot(z):
    """Half width and height of the line the canopy's edge runs on. The two tables it comes from meet with small
    waves, so it is averaged along the aircraft; the ends stay where they are."""
    reach = max(0.0, min(0.24, z - CANOPY[-1][0], CANOPY[0][0] - z))
    wide = high = total = 0.0
    for k in range(-12, 13):
        at = z + reach * k / 12.0
        weight = 13 - abs(k)
        x = table(CANOPY, at)[1]
        wide += weight * x
        high += weight * table(EDGE_LINE, at)[1]
        total += weight
    return wide / total, high / total


def fuselage_ring(z):
    _, top, bottom, wid, chine, yc = table(FUSELAGE, z)
    ys = shoulder(top, yc)
    low = yc - (yc - bottom) * 0.45
    sill = min(SILL, wid * 0.75)
    xs = [0.0, sill * 0.55, sill, sill + (wid - sill) * 0.45, wid * 0.93, wid]
    # under the canopy the skin passes exactly through the line its edge runs on, or the edge shows ragged
    ys_foot = None
    if CANOPY[-1][0] <= z <= CANOPY[0][0]:
        foot, high = canopy_foot(z)
        foot = min(foot, wid * 0.92)
        if foot > sill + 0.004:
            xs[3] = foot
            ys_foot = (3, high)
        elif z >= OPENING[1]:
            xs[1], xs[2], xs[3] = foot * 0.5, foot * 0.8, foot
            ys_foot = (3, high)
    half = []
    for x in xs:
        half.append((x, top_y(z, x)))
    if ys_foot:
        half[3] = (xs[3], ys_foot[1])
        # and falls from there to the shoulder without a ledge
        half[4] = (xs[3] + (wid - xs[3]) * 0.6, ys + (ys_foot[1] - ys) * 0.7)
    half[-1] = (wid, ys)
    # the chine's edge grows thinner toward the tip, where the nose itself is no thicker than the edge further aft
    edge = min(0.012, (top - yc) * 0.08)
    half += [(wid + (chine - wid) * 0.30, yc + (ys - yc) * 0.35), (chine, yc + edge), (chine, yc - edge),
             (wid + (chine - wid) * 0.28, yc - (yc - low) * 0.45), (wid * 0.96, low),
             (wid * 0.80, bottom + (low - bottom) * 0.35), (wid * 0.45, bottom + (low - bottom) * 0.04),
             (0.0, bottom)]
    right = [V((x, y, z)) for x, y in half]
    left = [V((-x, y, z)) for x, y in half[-2:0:-1]]
    return right + left


def stations(rows, step, extra=()):
    zs = set(extra)
    for a, b in zip(rows, rows[1:]):
        n = max(1, int(math.ceil((a[0] - b[0]) / step)))
        for i in range(n + 1):
            zs.add(round(a[0] - (a[0] - b[0]) * i / n, 4))
    return sorted(zs, reverse=True)


def fuselage(m):
    zs = stations(FUSELAGE, 0.18, tuple(OPENING) + tuple(canopy_stations()))
    rings = [fuselage_ring(z) for z in zs]
    centres = [(0, table(FUSELAGE, z)[5], z) for z in zs]
    count = len(rings[0])

    def open_top(i, k):
        # the two faces next to the middle on either side make the cockpit's hole
        middle = (zs[i] + zs[i + 1]) * 0.5
        return OPENING[0] < middle < OPENING[1] and (k in (0, 1) or k in (count - 1, count - 2))

    # every ring runs the same way round, so the order of the corners already faces outward. Judging each face from
    # the middle of the body turns the nearly level ones at the chine inside out
    m.loft(rings, centres, lambda pts, inside: m.skin(pts,
                                                     paint="radome" if pts[0].z > 5.95 else "paint"), True, open_top)
    # the tip of the radome is shut behind the foot of the pitot boom
    nose = rings[0]
    point = V((0, table(FUSELAGE, zs[0])[5], zs[0]))
    for k in range(len(nose)):
        m.plain([nose[k], nose[(k + 1) % len(nose)], point], "radome", toward=(0, point.y, 20))
    # the tail end is shut round the jet pipe only: up the pipe one sees into the engine
    last = rings[-1]
    middle = V((0, AXIS_Y, last[0].z))
    bore = [middle + (p - middle).normalized() * 0.492 for p in last]
    for k in range(len(last)):
        j = (k + 1) % len(last)
        m.plain([last[k], last[j], bore[j], bore[k]], "steel", toward=(last[k].x, last[k].y, -9))


# ---------------------------------------------------------------- the intake
# z, half width, top, bottom
INTAKE = [
    # the small mouth of the Pratt & Whitney aircraft (Block 52); the General Electric ones have a deeper one
    (4.10, 0.530, 1.640, 1.130), (3.60, 0.585, 1.715, 1.108), (2.80, 0.630, 1.765, 1.095), (1.80, 0.700, 1.765, 1.105),
    (0.60, 0.775, 1.730, 1.150), (-0.40, 0.800, 1.710, 1.200), (-1.50, 0.780, 1.690, 1.290), (-2.70, 0.620, 1.680, 1.440),
    (-3.40, 0.400, 1.680, 1.560),
]


def intake_ring(z, wid, top, bottom, grow=0.0, n=36):
    cy = bottom + (top - bottom) * 0.62
    pts = []
    for i in range(n):
        a = 2 * math.pi * i / n
        c, s = math.cos(a), math.sin(a)
        e = 7.0 if s > 0 else 2.3
        r = (abs(c) ** e + abs(s) ** e) ** (-1.0 / e)
        x = c * r * (wid + grow)
        y = cy + s * r * ((top - cy + grow) if s > 0 else (cy - bottom + grow))
        # the lip leans: its upper edge stands ahead of the lower
        lean = (y - cy) * 0.35 * max(0.0, min(1.0, (z - 3.3) / 0.6))
        pts.append(V((x, y, z + lean)))
    return pts


def intake(m):
    zs = stations(INTAKE, 0.25)
    rows = [table(INTAKE, z) for z in zs]
    rings = [intake_ring(*row) for row in rows]
    centres = [(0, (r[2] + r[3]) * 0.5, r[0]) for r in rows]
    m.loft(rings, centres, lambda pts, inside: m.skin(pts, inside=inside))
    # the lip, and the duct behind it
    z, wid, top, bottom = INTAKE[0]
    outer = rings[0]
    lip = intake_ring(z + 0.04, wid, top, bottom, -0.016)
    inner = intake_ring(z, wid, top, bottom, -0.045)
    centre = (0, (top + bottom) * 0.5, z - 0.4)
    n = len(outer)
    for k in range(n):
        j = (k + 1) % n
        m.plain([outer[k], outer[j], lip[j], lip[k]], "steel", toward=(outer[k].x * 1.2, outer[k].y, z + 2), smooth=True)
        m.plain([lip[k], lip[j], inner[j], inner[k]], "steel", toward=(0, (top + bottom) * 0.5, z + 2), smooth=True)
    previous = inner
    for depth, wide, up, down in ((3.4, 0.45, 1.58, 1.15), (2.4, 0.38, 1.66, 1.22)):
        ring = intake_ring(depth, wide, up, down)
        for k in range(n):
            j = (k + 1) % n
            middle = (0, (up + down) * 0.5, (previous[k].z + depth) * 0.5)
            m.plain([previous[k], previous[j], ring[j], ring[k]], "duct" if depth < 3.0 else "dark", toward=middle,
                    smooth=True)
        previous = ring
    m.plain(previous, "black", toward=(0, 1.4, 5))
    # the splitter that holds the lip off the fuselage
    m.prism([(-0.30, 1.61, 4.14), (0.30, 1.61, 4.14), (0.30, 1.61, 3.1), (-0.30, 1.61, 3.1)],
            [(-0.30, 1.74, 3.90), (0.30, 1.74, 3.90), (0.30, 1.74, 3.1), (-0.30, 1.74, 3.1)], "dark")


# ---------------------------------------------------------------- the nozzle
AXIS_Y = 1.965


def ring_at(z, radius, n=48):
    return [V((math.cos(2 * math.pi * i / n) * radius, AXIS_Y + math.sin(2 * math.pi * i / n) * radius, z))
            for i in range(n)]


def nozzle(m):
    outside = [(-4.55, 0.545), (-4.75, 0.590), (-5.05, 0.585), (-5.07, 0.565)]
    for (z0, r0), (z1, r1) in zip(outside, outside[1:]):
        m.loft([ring_at(z0, r0), ring_at(z1, r1)], [(0, AXIS_Y, z0), (0, AXIS_Y, z1)],
               lambda pts, inside: m.plain(pts, "metal", inside=inside, smooth=True))
    # F100-PW-229: the linkage that moves the nozzle lies bare round its root
    unison = ring_at(-5.02, 0.603, 60)
    m.tube(unison + [unison[0]], 0.011, "steel", 8, False)
    for i in range(30):
        a = 2 * math.pi * (i + 0.5) / 30
        way = V((math.cos(a), math.sin(a), 0))
        root = V((0, AXIS_Y, -4.74)) + way * 0.598
        end = V((0, AXIS_Y, -5.14)) + way * 0.592
        m.tube([root, end], 0.007, "steel", 6)
        m.tube([root, root.lerp(end, 0.45)], 0.014, "dark", 8)
    # inside, from where the petals are hung forward to the turbine: the liner with its cooling rings
    def tube_wall(z0, r0, z1, r1, patch):
        a, b = ring_at(z0, r0), ring_at(z1, r1)
        for k in range(len(a)):
            j = (k + 1) % len(a)
            m.plain([a[k], a[j], b[j], b[k]], patch, toward=(0, AXIS_Y, (z0 + z1) * 0.5), smooth=True)

    tube_wall(-5.06, 0.505, -4.86, 0.478, "duct")
    z = -4.86
    for step in range(14):
        tube_wall(z, 0.478, z + 0.07, 0.466, "duct" if step % 2 else "metal")
        tube_wall(z + 0.07, 0.466, z + 0.09, 0.478, "dark")
        z += 0.09
    tube_wall(z, 0.478, -3.60, 0.478, "dark")
    m.plain(ring_at(-3.60, 0.478), "black", toward=(0, AXIS_Y, -6))

    def spoke(a, r0, r1, z, thick, patch="steel"):
        way = V((math.cos(a), math.sin(a), 0))
        m.tube([V((0, AXIS_Y, z)) + way * r0, V((0, AXIS_Y, z)) + way * r1], thick, patch, 6)

    # the flame holder: three gutter rings, radial gutters, and the thin fuel spray bars behind them
    for radius, thick in ((0.17, 0.014), (0.29, 0.016), (0.41, 0.013)):
        ring = ring_at(-4.36, radius, 48)
        m.tube(ring + [ring[0]], thick, "steel", 8, False)
        inner = ring_at(-4.335, radius, 48)
        m.tube(inner + [inner[0]], thick * 0.6, "dark", 6, False)
    for i in range(16):
        a = 2 * math.pi * i / 16
        spoke(a, 0.17, 0.46, -4.355, 0.012)
        spoke(a + math.pi / 16, 0.12, 0.472, -4.24, 0.004, "metal")
    for i in range(32):
        spoke(2 * math.pi * (i + 0.25) / 32, 0.38, 0.475, -4.52, 0.003, "dark")
    # the exit guide vanes in front of the turbine and the tail cone
    for i in range(14):
        spoke(2 * math.pi * (i + 0.5) / 14, 0.15, 0.476, -3.98, 0.016, "metal")
    m.tube([(0, AXIS_Y, -3.82), (0, AXIS_Y, -4.05), (0, AXIS_Y, -4.38), (0, AXIS_Y, -4.62)], [0.165, 0.15, 0.085, 0.006],
           "metal", 24)
    for z in (-3.97, -4.18):
        ring = ring_at(z, 0.158 if z > -4.0 else 0.122, 32)
        m.tube(ring + [ring[0]], 0.006, "dark", 6, False)


def blades(m, count, r0, r1, twist, lean, patch, other):
    """a ring of twisted blades round the z axis of a part"""
    for i in range(count):
        a = 2 * math.pi * i / count

        def at(da, r, z):
            return V((math.cos(a + da) * r, math.sin(a + da) * r, z))

        corners = [at(0.0, r0, -lean), at(twist, r0, lean), at(twist * 0.9 + 0.05, r1, lean * 0.6), at(0.05, r1, -lean * 0.6)]
        for toward in (10, -10):
            m.plain(corners, patch if toward > 0 else other, toward=V((0, 0, toward)))


def engine_parts(meshes):
    fan = meshes["Fan"]
    blades(fan, 22, 0.085, 0.31, 0.30, 0.030, "steel", "metal")
    fan.tube([V((0, 0, -0.03)), V((0, 0, 0.06)), V((0, 0, 0.14)), V((0, 0, 0.175))], [0.095, 0.08, 0.035, 0.004], "metal", 20)
    # a mark on the spinner, so that it is seen to turn
    fan.tube([V((0.02, 0, 0.158)), V((0.055, 0.03, 0.105)), V((0.04, 0.07, 0.05))], 0.006, "white", 6)
    disc = [V((math.cos(2 * math.pi * i / 32) * 0.31, math.sin(2 * math.pi * i / 32) * 0.31, -0.04)) for i in range(32)]
    fan.plain(disc, "black", toward=V((0, 0, 10)))

    turbine = meshes["Turbine"]
    blades(turbine, 36, 0.15, 0.465, 0.17, 0.035, "dark", "metal")
    hub = [V((math.cos(2 * math.pi * i / 32) * 0.17, math.sin(2 * math.pi * i / 32) * 0.17, -0.02)) for i in range(32)]
    turbine.plain(hub, "dark", toward=V((0, 0, -10)))

    # the nozzle's petals, drawn standing straight at the top of the ring. The flaps lie over the seals
    for name, length, wide, narrow, lift, outer, inner in (
            ("PetalFlap", 0.63, 0.113, 0.092, 0.006, "metal", "duct"),
            ("PetalSeal", 0.56, 0.118, 0.100, -0.008, "steel", "dark")):
        p = meshes[name]

        def at(share, z, drop, wide=wide, narrow=narrow, length=length, lift=lift):
            """share -1..1 across the petal, z 0..1 along it"""
            x = share * (wide + (narrow - wide) * z)
            return V((x, lift - x * x / (2 * D.NOZZLE_HINGE) - drop, -length * z))

        shares, along = (-1, -0.34, 0.34, 1), (0, 0.45, 1)
        for a, b in zip(shares, shares[1:]):
            for z0, z1 in zip(along, along[1:]):
                quad = [at(a, z0, 0), at(b, z0, 0), at(b, z1, 0), at(a, z1, 0)]
                p.plain(quad, outer, toward=quad[0] + V((0, 5, 0)))
                under = [at(a, z0, 0.055 * (1 - z0) + 0.012 * z0), at(b, z0, 0.055 * (1 - z0) + 0.012 * z0),
                         at(b, z1, 0.055 * (1 - z1) + 0.012 * z1), at(a, z1, 0.055 * (1 - z1) + 0.012 * z1)]
                p.plain(under, inner, toward=under[0] + V((0, -5, 0)))
            lip = [at(a, 1, 0), at(b, 1, 0), at(b, 1, 0.012), at(a, 1, 0.012)]
            p.plain(lip, "dark", toward=lip[0] + V((0, 0, -5)))
        if name == "PetalFlap":
            for share in (-0.93, 0.93):
                p.tube([at(share, 0, -0.003), at(share, 0.5, -0.003), at(share, 1, -0.003)], 0.006, "dark", 6)
            p.tube([at(0, 0.02, -0.006), at(0, 0.55, -0.003)], 0.009, "steel", 6)


# ---------------------------------------------------------------- wings and tails
def half_thickness(f, ratio):
    f = min(1.0, max(0.0, f))
    return 5 * ratio * (0.2969 * math.sqrt(f) - 0.1260 * f - 0.3516 * f * f + 0.2843 * f ** 3 - 0.1036 * f ** 4)


def airfoil(le, te, front, back, ratio, n=14):
    """Points (z, half thickness) from front to back of a part of the chord."""
    out = []
    chord = le - te
    for i in range(n + 1):
        t = (1 - math.cos(math.pi * i / n)) * 0.5
        z = front + (back - front) * t
        out.append((z, max(0.002, half_thickness((le - z) / chord, ratio) * chord)))
    return out


def surface(m, spans, planform, place, origin=(0, 0, 0)):
    """A wing-like solid. spans: positions along it. planform(s) -> le, te, front, back, thickness ratio.
    place(s, z, h) -> the point at span s, chord z and h off the middle plane."""
    o = V(origin)
    rings = []
    for s in spans:
        le, te, front, back, ratio = planform(s)
        foil = airfoil(le, te, front, back, ratio)
        ring = [place(s, z, h) - o for z, h in foil] + [place(s, z, -h) - o for z, h in reversed(foil)]
        rings.append(ring)
    centres = [sum(r, V()) / len(r) for r in rings]
    for i in range(len(rings) - 1):
        a, b = rings[i], rings[i + 1]
        n = len(a)
        inside = (centres[i] + centres[i + 1]) * 0.5
        for k in range(n):
            j = (k + 1) % n
            m.skin([a[k], a[j], b[j], b[k]], inside=inside)
    m.skin(rings[0], inside=centres[1], smooth=False)
    m.skin(rings[-1], inside=centres[-2], smooth=False)


def steps(a, b, n):
    return [a + (b - a) * i / n for i in range(n + 1)]


def wings(m):
    for side in (-1, 1):
        def place(x, z, h, side=side):
            return V((side * x, D.WING_Y + h, z))

        cuts = [1.0, D.FLAPERON[0], D.LEF[0], D.FLAPERON[1], D.LEF[1], 4.66]
        for a, b in zip(cuts, cuts[1:]):
            middle = (a + b) * 0.5
            slat = D.LEF[0] <= middle <= D.LEF[1]
            flap = D.FLAPERON[0] <= middle <= D.FLAPERON[1]

            def planform(x, slat=slat, flap=flap):
                le = D.wing_le(x)
                front = le - (D.lef_chord(x) + 0.012 if slat else 0.0)
                back = D.WING_TE + (D.FLAPERON_CHORD + 0.012 if flap else 0.0)
                return le, D.WING_TE, front, back, 0.040

            surface(m, steps(a, b, max(1, int((b - a) / 0.3))), planform, place)

        # the launcher rail on the tip
        x = side * 4.765
        m.prism([(x - 0.045, 1.915, -2.62), (x + 0.045, 1.915, -2.62), (x + 0.045, 1.915, -0.20), (x - 0.045, 1.915, -0.20)],
                [(x - 0.045, 1.985, -2.62), (x + 0.045, 1.985, -2.62), (x + 0.045, 1.985, -0.20), (x - 0.045, 1.985, -0.20)],
                "paint")
        m.tube([(x, 1.95, -0.20), (x, 1.95, -0.02), (x, 1.95, 0.12)], [0.045, 0.032, 0.004], "paint", 10)
        m.box((side * 4.82, 1.918, -1.45), (0.030, 0.022, 1.5), "steel")
        # light on the tip, red to the left and green to the right, and the static wicks
        m.box((side * 4.815, 1.95, -0.45), (0.03, 0.035, 0.18), "red" if side < 0 else "green")
        for sx in (4.45, 4.62):
            m.tube([(side * sx, 1.95, D.WING_TE), (side * sx, 1.95, D.WING_TE - 0.16)], 0.006, "black", 5)
        # actuator fairings under the trailing edge
        for sx in (1.6, 2.6):
            m.tube([(side * sx, 1.88, -1.35), (side * sx, 1.875, -1.80), (side * sx, 1.90, -2.20)], [0.008, 0.045, 0.006],
                   "paint", 8)
        # the pylons
        for label, long, bottom in (("2" if side < 0 else "8", 1.35, 1.70), ("3" if side < 0 else "7", 1.85, 1.68),
                                    ("4" if side < 0 else "6", 2.10, 1.62)):
            sx, _, sz = D.STATIONS[label]
            top = D.WING_Y - 0.04
            m.prism([(sx - 0.045, bottom, sz - long * 0.50), (sx + 0.045, bottom, sz - long * 0.50),
                     (sx + 0.045, bottom, sz + long * 0.38), (sx - 0.045, bottom, sz + long * 0.38)],
                    [(sx - 0.030, top, sz - long * 0.55), (sx + 0.030, top, sz - long * 0.55),
                     (sx + 0.030, top, sz + long * 0.60), (sx - 0.030, top, sz + long * 0.60)], "paint")
            m.box((sx, bottom - 0.015, sz - 0.1), (0.075, 0.035, long * 0.55), "dark")
    # the centre line pylon
    m.prism([(-0.09, 1.09, -1.15), (0.09, 1.09, -1.15), (0.09, 1.08, 0.30), (-0.09, 1.08, 0.30)],
            [(-0.06, 1.28, -1.30), (0.06, 1.28, -1.30), (0.06, 1.21, 0.60), (-0.06, 1.21, 0.60)], "paint")


def flap_parts(meshes):
    for name, side in (("FlaperonL", -1), ("FlaperonR", 1)):
        m = meshes[name]

        def planform(x):
            hinge = D.WING_TE + D.FLAPERON_CHORD
            return D.wing_le(x), D.WING_TE, hinge, D.WING_TE, 0.040

        surface(m, steps(D.FLAPERON[0] + 0.012, D.FLAPERON[1] - 0.012, 6), planform,
                lambda x, z, h, side=side: V((side * x, D.WING_Y + h, z)), m.origin)
    for name, side in (("LefL", -1), ("LefR", 1)):
        m = meshes[name]

        def planform(x):
            le = D.wing_le(x)
            return le, D.WING_TE, le, le - D.lef_chord(x), 0.040

        surface(m, steps(D.LEF[0] + 0.012, D.LEF[1] - 0.012, 8), planform,
                lambda x, z, h, side=side: V((side * x, D.WING_Y + h, z)), m.origin)


def lerp(a, b, t):
    return a + (b - a) * min(1.0, max(0.0, t))


def tails(m, meshes):
    droop = math.tan(math.radians(10.0))
    for name, side in (("StabL", -1), ("StabR", 1)):
        part = meshes[name]

        def planform(x):
            t = (x - 1.02) / (2.79 - 1.02)
            le, te = lerp(-3.72, -5.75, t), lerp(-5.80, -6.72, t)
            return le, te, le, te, 0.038

        surface(part, [1.03, 1.4, 1.8, 2.2, 2.55, 2.79], planform,
                lambda x, z, h, side=side: V((side * x, 1.93 - (x - 1.02) * droop + h, z)), part.origin)
        # the shelf that carries the pivot, with the split brakes behind it
        x0, x1 = 0.50 * side, 1.00 * side
        m.prism([(x0, 1.86, -4.72), (x1, 1.86, -4.72), (x1, 1.87, -3.60), (x0, 1.87, -3.60)],
                [(x0, 2.04, -4.72), (x1, 2.04, -4.72), (x1, 2.02, -3.60), (x0, 2.02, -3.60)], "paint")
        m.tube([(side * 0.96, 1.93, -5.00), (side * 1.05, 1.93, -5.00)], 0.05, "dark", 12)
        # the brakes' actuator on the end of the shelf, between the two halves
        hub = side * 0.5 * (BRAKE_IN + BRAKE_OUT)
        m.tube([(hub - 0.085, BRAKE_MID, -4.745), (hub + 0.085, BRAKE_MID, -4.745)], 0.030, "metal", 12)
        for x in (hub - 0.095, hub + 0.095):
            m.tube([(x - 0.008, BRAKE_MID, -4.745), (x + 0.008, BRAKE_MID, -4.745)], 0.040, "white", 6)
        m.tube([(hub, BRAKE_MID, -4.70), (hub, BRAKE_MID, -4.775)], 0.022, "steel", 10)

    # the vertical tail: root fairing, fin, then the rudder on its own
    def fin_edges(y):
        t = (y - 2.45) / (5.20 - 2.45)
        return lerp(-2.11, -5.05, t), lerp(-5.00, -6.15, t)

    def rudder_front(y):
        # on the hinge line of f16_data.PARTS
        return -4.72 - (y - 3.00) * 0.45

    def lying(x_of):
        return lambda y, z, h: V((h, y, z))

    low_end, high_end = 3.12, 4.70

    def fin_plan(y):
        le, te = fin_edges(y)
        back = rudder_front(y) - 0.012 if low_end <= y <= high_end else te
        return le, te, le, back, 0.045

    for low, high in ((2.45, low_end - 0.001), (low_end, high_end), (high_end + 0.001, 5.20)):
        surface(m, steps(low, high, 4), fin_plan, lying(0))
    rudder = meshes["Rudder"]

    def rudder_plan(y):
        le, te = fin_edges(y)
        return le, te, rudder_front(y), te, 0.045

    surface(rudder, steps(low_end + 0.01, high_end - 0.01, 6), rudder_plan, lying(0), rudder.origin)

    # the box the fin stands on, running back into the brake chute housing
    rows = [(-1.10, 0.015, 2.725), (-2.00, 0.100, 2.870), (-2.85, 0.165, 3.150), (-3.60, 0.175, 3.140),
            (-4.60, 0.180, 3.115), (-5.15, 0.150, 3.075), (-5.50, 0.080, 2.980)]
    rings = []
    for z, w, top in rows:
        base = 2.42
        rings.append([V((w * math.copysign(abs(math.cos(a)) ** 0.5, math.cos(a)), base + (top - base) * math.sin(a) ** 0.6, z))
                      for a in steps(0, math.pi, 10)] + [V((-w * 0.9, base - 0.02, z)), V((w * 0.9, base - 0.02, z))])
    m.loft(rings, [(0, 2.5, r[0]) for r in rows], lambda pts, inside: m.skin(pts, inside=inside))
    m.skin(rings[-1], inside=(0, 2.6, -4.0), smooth=False)
    m.box((0, 2.96, -5.55), (0.06, 0.06, 0.09), "white")
    # antenna fairing and wicks of the fin
    m.tube([(0, 5.195, -5.05), (0, 5.21, -5.50), (0, 5.20, -6.12)], [0.012, 0.045, 0.012], "dark", 10)
    for y in (4.80, 5.00):
        te = fin_edges(y)[1]
        m.tube([(0, y, te), (0, y, te - 0.15)], 0.006, "black", 5)
    m.box((0, 4.78, -5.84), (0.05, 0.05, 0.14), "white")

    # the two fins under the tail
    for side in (-1, 1):
        cant = math.radians(18)

        def place(d, z, h, side=side, cant=cant):
            return V((side * (0.50 + d * math.sin(cant) + h * math.cos(cant)), 1.52 - d * math.cos(cant) + h * math.sin(cant), z))

        def planform(d):
            t = d / 0.72
            le, te = lerp(-1.95, -2.65, t), lerp(-3.50, -3.45, t)
            return le, te, le, te, 0.025

        surface(m, [0.0, 0.24, 0.48, 0.72], planform, place)


# the split brakes beside the nozzle: clear of it inboard, and clear of the tailplane's root outboard
BRAKE_IN, BRAKE_OUT, BRAKE_FRONT = 0.645, 0.990, -4.72
BRAKE_MID = 1.95


def brake_parts(meshes):
    """Each half is a wedge hollow towards the other: skin outside, a rim that meets the other half's when shut,
    and inside it the plate with its ribs and lightening holes and the link to the actuator."""
    for name, up in (("BrakeUpper", 1), ("BrakeLower", -1)):
        m = meshes[name]
        o = m.origin
        for side in (-1, 1):
            def at(u, t, h, side=side, up=up):
                rear = lerp(-5.50, -5.30, u)
                return V((side * lerp(BRAKE_IN, BRAKE_OUT, u), BRAKE_MID + up * h, lerp(BRAKE_FRONT, rear, t))) - o

            def skin_h(t):
                return lerp(0.092, 0.010, t)

            def plate_h(t):
                return lerp(0.052, 0.005, t)

            above = V((side * 0.8, BRAKE_MID + up * 5, -5)) - o
            below = V((side * 0.8, BRAKE_MID - up * 5, -5)) - o
            for t0, t1 in ((0.0, 0.5), (0.5, 1.0)):
                m.skin([at(0, t0, skin_h(t0)), at(1, t0, skin_h(t0)), at(1, t1, skin_h(t1)), at(0, t1, skin_h(t1))],
                       toward=above, smooth=False)
            us, ts = (0.07, 0.93), (0.05, 0.95)
            m.plain([at(us[0], ts[0], plate_h(ts[0])), at(us[1], ts[0], plate_h(ts[0])),
                     at(us[1], ts[1], plate_h(ts[1])), at(us[0], ts[1], plate_h(ts[1]))], "white", toward=below)

            # the four sides: painted outside, a flange where the halves meet, and the wall down to the plate
            outer = [(0, 0), (1, 0), (1, 1), (0, 1)]
            inner = [(us[0], ts[0]), (us[1], ts[0]), (us[1], ts[1]), (us[0], ts[1])]
            centre = at(0.5, 0.45, skin_h(0.45) * 0.5)
            for k in range(4):
                (u0, t0), (u1, t1) = outer[k], outer[(k + 1) % 4]
                (a0, b0), (a1, b1) = inner[k], inner[(k + 1) % 4]
                m.skin([at(u0, t0, skin_h(t0)), at(u1, t1, skin_h(t1)), at(u1, t1, 0), at(u0, t0, 0)],
                       inside=centre, smooth=False)
                m.plain([at(u0, t0, 0), at(u1, t1, 0), at(a1, b1, 0), at(a0, b0, 0)], "white", toward=below)
                m.plain([at(a0, b0, 0), at(a1, b1, 0), at(a1, b1, plate_h(b1)), at(a0, b0, plate_h(b0))], "metal",
                        toward=at(0.5, 0.5, plate_h(0.5) * 0.5))

            # a spar along the middle and two ribs across
            def rib(u0, t0, u1, t1, wide_u, wide_t):
                low = [at(u0, t0, plate_h(t0)), at(u0 + wide_u, t0 + wide_t, plate_h(t0 + wide_t)),
                       at(u1 + wide_u, t1 + wide_t, plate_h(t1 + wide_t)), at(u1, t1, plate_h(t1))]
                top = [at(u0, t0, 0.002), at(u0 + wide_u, t0 + wide_t, 0.002),
                       at(u1 + wide_u, t1 + wide_t, 0.002), at(u1, t1, 0.002)]
                mid = sum(low + top, V()) / 8
                m.plain(top, "white", toward=below)
                for k in range(4):
                    n = (k + 1) % 4
                    m.plain([low[k], low[n], top[n], top[k]], "metal", inside=mid)

            rib(0.47, ts[0], 0.47, ts[1], 0.06, 0.0)
            for t in (0.36, 0.66):
                rib(us[0], t, us[1], t, 0.0, 0.03)
            # lightening holes with a pressed rim
            for u in (0.27, 0.73):
                for t, r in ((0.21, 0.040), (0.52, 0.031), (0.81, 0.019)):
                    length = BRAKE_FRONT - lerp(-5.50, -5.30, u)
                    for radius, patch, lift in ((r * 1.3, "metal", 0.0008), (r, "black", 0.0016)):
                        ring = []
                        for n in range(14):
                            a = 2 * math.pi * n / 14
                            tt = t + math.sin(a) * radius / length
                            ring.append(at(u + math.cos(a) * radius / (BRAKE_OUT - BRAKE_IN), tt, plate_h(tt) - lift))
                        m.plain(ring, patch, toward=below)
            # hinge knuckles, and the link that the actuator pushes
            for u in (0.10, 0.42, 0.74):
                m.tube([at(u, 0.012, 0.012), at(u + 0.16, 0.012, 0.012)], 0.011, "steel", 10)
            for u in (0.40, 0.60):
                m.tube([at(u, 0.05, 0.006), at(u, 0.30, plate_h(0.30) - 0.006)], 0.009, "steel", 8)
            m.tube([at(0.37, 0.30, plate_h(0.30) - 0.008), at(0.63, 0.30, plate_h(0.30) - 0.008)], 0.008, "metal", 8)


# ---------------------------------------------------------------- the canopy
# z, half width, height of the bow
CANOPY = [
    (5.75, 0.060, 2.515), (5.55, 0.300, 2.640), (5.20, 0.430, 2.830), (4.80, 0.468, 3.040), (4.30, 0.470, 3.200), (4.00, 0.470, 3.235),
    (3.60, 0.468, 3.220), (3.10, 0.438, 3.135), (2.65, 0.370, 3.015), (2.20, 0.190, 2.905),
]
FRAME_Z = 3.16


def canopy_stations():
    """Shared by the canopy and the skin under it, so that their edges are one line."""
    return stations(CANOPY, 0.06, (FRAME_Z,) + tuple(OPENING))


def canopy_arc(z, grow=0.0, n=28):
    _, _, top = table(CANOPY, z)
    wid, high = canopy_foot(z)
    base = high - 0.012
    pts = []
    for i in range(n + 1):
        a = math.pi * i / n
        c, s = math.cos(a), math.sin(a)
        pts.append(V((c * (abs(c) ** -0.12 if abs(c) > 1e-6 else 0) * (wid + grow),
                      base + max(0.0, top - base + grow) * s ** 0.86, z)))
    return pts


def canopy(m):
    zs = canopy_stations()
    arcs = [canopy_arc(z) for z in zs]
    inner = [canopy_arc(z, -0.004) for z in zs]
    # two skins: the gold one is seen from outside only, the faint one inside keeps the pilot's view clear
    for rings, mat, out in ((arcs, CANOPY_GOLD, 1), (inner, GLASS, -1)):
        for i in range(len(rings) - 1):
            a, b = rings[i], rings[i + 1]
            axis = V((0, 2.4, (zs[i] + zs[i + 1]) * 0.5))
            for k in range(len(a) - 1):
                quad = [a[k], a[k + 1], b[k + 1], b[k]]
                centre = sum(quad, V()) / 4
                pts = m.oriented(quad, toward=centre + (centre - axis) * out)
                m.face(pts, mat, [(0.5, 0.5)] * 4, True)
    # the sill the transparency sits in, the arch behind the seat, and the rail at the foot of each side
    for side in (0, -1):
        line = [arc[side] + V((0, 0.011, 0)) for arc in arcs]
        for _ in range(6):
            line = [line[0]] + [(a + b * 2 + c) / 4 for a, b, c in zip(line, line[1:], line[2:])] + [line[-1]]
        m.tube(line, 0.024, "dark", 14)
    m.tube(canopy_arc(FRAME_Z, 0.004), 0.030, "dark", 8)
    m.tube(canopy_arc(FRAME_Z, -0.030), 0.012, "interior", 6)


# ---------------------------------------------------------------- the cockpit
FLOOR = 1.76


def sub_picture(m, rect, box, area, corners, toward):
    """A face wearing the part of a picture that lies over `area`. box, area: x0, y0, x1, y1 on the panel."""
    left, top, right, bottom = RECTS[rect]

    def uv(x, y):
        u = left + (x - box[0]) / (box[2] - box[0]) * (right - left)
        v = top + (box[3] - y) / (box[3] - box[1]) * (bottom - top)
        return (u / 2048.0, 1 - v / 2048.0)

    uvs = [uv(area[0], area[3]), uv(area[2], area[3]), uv(area[2], area[1]), uv(area[0], area[1])]
    pts = [V(c) for c in corners]
    if m.normal(pts).dot(V(toward) - sum(pts, V()) / 4) < 0:
        pts.reverse()
        uvs.reverse()
    m.face(pts, DETAIL, uvs, False)


# ---------------------------------------------------------------- cockpit hardware
def knurls(m, centre, axis, radius, height, patch, count=14):
    """the ridges round the side of a knob or a wheel"""
    axis = V(axis).normalized()
    side = axis.orthogonal().normalized()
    other = axis.cross(side)
    for k in range(count):
        a = 2 * math.pi * k / count
        way = side * math.cos(a) + other * math.sin(a)
        m.box(V(centre) + way * radius, (radius * 0.20, height, radius * 0.20), patch, axis.cross(way), axis)


def ball_lever(m, base, way, long, patch="duct"):
    """the bat of a toggle switch: a tapered rod with a rounded end"""
    way = V(way).normalized()
    b = V(base)
    m.tube([b, b + way * long * 0.55, b + way * long * 0.78, b + way * long * 0.90, b + way * long,
            b + way * (long + 0.0025)], [0.0026, 0.0032, 0.0048, 0.0052, 0.0040, 0.0010], patch, 10)


def fastener(m, at, up):
    """the quarter turn screw of a console panel"""
    at, up = V(at), V(up).normalized()
    m.tube([at, at + up * 0.0020], [0.0044, 0.0036], "steel", 10)
    m.box(at + up * 0.0022, (0.0052, 0.0006, 0.0011), "black", up.orthogonal().normalized(), up)


def raised_plate(m, rect, area, corners, up, deep=0.006, screws=True):
    """one panel standing out of a console: its picture on top, black round the sides, screws in its corners.
    area: u0, v0, u1, v1 of the console's picture, v from its front. corners: top face, from (u0, v0) round."""
    up = V(up).normalized()
    top = [V(c) for c in corners]
    low = [p - up * deep for p in top]
    middle = sum(top + low, V((0, 0, 0))) / 8
    u0, v0, u1, v1 = area
    sub_picture(m, rect, (0, 0, 1, 1), (u0, 1 - v1, u1, 1 - v0), top, middle + up * 5)
    for k in range(4):
        j = (k + 1) % 4
        m.plain([top[k], top[j], low[j], low[k]], "black", inside=middle)
    if screws:
        centre = sum(top, V((0, 0, 0))) / 4
        for p in top:
            way = centre - p
            fastener(m, p + way.normalized() * min(0.010, way.length * 0.4), up)


def bezel(m, point, radius, base, high, screws=True):
    """the deep round rim of an instrument. point(x, y, lift): a place about the dial's middle"""
    profile = ((radius * 0.98, base), (radius + 0.0008, base + high * 0.85), (radius + 0.0030, base + high),
               (radius + 0.0062, base + high * 0.88), (radius + 0.0075, base))
    n = 28
    rings = [[point(math.cos(2 * math.pi * i / n) * r, math.sin(2 * math.pi * i / n) * r, h) for i in range(n)]
             for r, h in profile]
    out = (point(0, 0, base + 1.0) - point(0, 0, base)).normalized()
    for k, (one, two) in enumerate(zip(rings, rings[1:])):
        for i in range(n):
            j = (i + 1) % n
            middle = (one[i] + two[j]) / 2
            radial = (middle - point(0, 0, base)).normalized()
            way = out * 0.7 + (-radial if k == 0 else radial if k == 3 else out)
            m.plain([one[i], one[j], two[j], two[i]], "black", toward=middle + way, smooth=True)
    if screws:
        for a in (45, 135, 225, 315):
            x, y = math.cos(math.radians(a)) * (radius + 0.0085), math.sin(math.radians(a)) * (radius + 0.0085)
            fastener(m, point(x, y, base + 0.001), out)


def coaming(m, panel_at, path, patch="black"):
    """the thick padded rim of the glare shield, swept along the top of the instrument panel"""
    # a broad flat face toward the pilot, its two edges taken off
    section = ((0.000, -0.010), (-0.002, 0.052), (0.000, 0.073), (0.006, 0.083), (0.016, 0.086), (0.034, 0.084),
               (0.042, 0.074), (0.045, 0.030), (0.045, -0.010))
    mirrored = path[0][0] > 0
    rings, outs = [], []
    for i, (x, y) in enumerate(path):
        before, after = V((*path[max(i - 1, 0)], 0)), V((*path[min(i + 1, len(path) - 1)], 0))
        t = (after - before).normalized()
        n = V((t.y, -t.x, 0)) if mirrored else V((-t.y, t.x, 0))
        outs.append(n)
        rings.append([panel_at(x + n.x * o, y + n.y * o, lift * BROW_DEPTH if lift > 0 else lift)
                      for o, lift in ((min(a, 0.030 + (a - 0.030) * 0.55), b) for a, b in section)])
    for i in range(len(rings) - 1):
        inside = sum(rings[i] + rings[i + 1], V((0, 0, 0))) / (2 * len(section))
        for k in range(len(section)):
            j = (k + 1) % len(section)
            m.plain([rings[i][k], rings[i][j], rings[i + 1][j], rings[i + 1][k]], patch, inside=inside)
    for end, other in ((0, 1), (-1, -2)):
        m.plain(rings[end], patch, inside=sum(rings[other], V((0, 0, 0))) / len(section))


def hardware(m, at, up, kind, scale=1.0):
    """A switch, knob, guard, light or button standing on a console. at(lift) gives the point."""
    def point(lift, dx=0.0, dz=0.0):
        return at(lift) + V((dx, 0, dz)) * scale

    if kind == "switch":
        m.tube([point(0), point(0.006)], 0.0065 * scale, "metal", 8)
        m.tube([point(0.004), point(0.026, 0.003, 0.007)], [0.0028 * scale, 0.0042 * scale], "metal", 6)
    elif kind == "knob":
        m.tube([point(0), point(0.016)], [0.0115 * scale, 0.0095 * scale], "black", 10)
        m.box(point(0.0165, 0, 0.005), (0.0022, 0.002, 0.009), "white", up=up)
    elif kind == "guard":
        m.box(point(0.012), (0.016 * scale, 0.022, 0.030 * scale), "red", up=up)
    elif kind == "light":
        m.box(point(0.004), (0.022 * scale, 0.008, 0.015 * scale), "black", up=up)
    elif kind == "button":
        m.tube([point(0), point(0.012)], 0.007 * scale, "white", 10)


def cockpit(m):
    z0, z1 = OPENING
    zs = sorted(z for z in canopy_stations() if z0 <= z <= z1)
    eye = V(D.EYE)
    m.bevel = 0.0022

    def edge(z, side):
        _, _, _, wid, _, _ = table(FUSELAGE, z)
        x = side * min(SILL, wid * 0.75)
        return V((x, top_y(z, x), z))

    # ---- the tub: floor, walls, bulkheads
    for a, b, patch in ((z0, 4.45, "dark"), (4.45, z1, "black")):      # black down in the leg wells
        m.plain([(-0.39, FLOOR, a), (0.39, FLOOR, a), (0.39, FLOOR, b), (-0.39, FLOOR, b)], patch, toward=(0, 5, 4))
    for side in (-1, 1):
        walls = sorted(list(zs) + [4.40, 4.45, 4.86, 4.92])
        for a, b in zip(walls, walls[1:]):
            # wider beside the forward consoles
            wa, wb = (0.448 if 4.449 < z < 4.861 else 0.39 for z in (a, b))
            rows = [(V((side * 0.39, FLOOR, a)), V((side * 0.39, FLOOR, b))),
                    (V((side * wa, 2.10, a)), V((side * wb, 2.10, b))),
                    (V((side * wa, 2.34, a)), V((side * wb, 2.34, b))), (edge(a, side), edge(b, side))]
            for (a0, b0), (a1, b1) in zip(rows, rows[1:]):
                m.plain([a0, b0, b1, a1], "interior", toward=(0, 2.2, (a + b) * 0.5))
        # the sill: a black seal with its row of bolts
        # slim beside the glare shield, or it hides the rim's lowest lamps
        def seal(z):
            return 0.027 - 0.017 * min(max((z - 4.20) / 0.35, 0.0), 1.0)

        m.tube([edge(z, side) for z in zs], [seal(z) for z in zs], "black", 8)
        for z in steps(3.45, 5.15, 11):
            top = edge(z, side) + V((-side * 0.012, 0.022, 0)) * (seal(z) / 0.027)
            m.tube([top, top + V((0, 0.006, 0))], 0.0055, "steel", 8)
    m.plain([(-0.39, FLOOR, z0), (0.39, FLOOR, z0), edge(z0, 1), edge(z0, -1)], "interior", toward=(0, 2, 5))
    m.plain([edge(z0, -1), edge(z0, 1), (SILL, top_y(z0, SILL), z0), (-SILL, top_y(z0, SILL), z0)], "dark",
            toward=(0, 5, z0))
    m.plain([(-0.39, FLOOR, z1), (0.39, FLOOR, z1), edge(z1, 1), edge(z1, -1)], "black", toward=(0, 2, 3))
    for x in (-0.22, 0.22):
        m.box((x, 2.35, z0 + 0.06), (0.20, 0.30, 0.11), "interior")
        m.tube([(x - 0.06, 2.50, z0 + 0.08), (x + 0.06, 2.50, z0 + 0.08)], 0.026, "seat", 10)

    # ---- the main instrument panel, facing the pilot; it leans away at the top
    face = 4.84
    lean = V(PANEL_T)
    out = V(PANEL_N)
    across = V((1, 0, 0))

    def panel_at(x, y, lift=0.0):
        return V(panel_point(x, y, lift))

    outline = [(-0.387, 2.29), (-0.387, 2.495), (-0.275, 2.598), (-0.115, 2.615), (0.115, 2.615), (0.275, 2.598),
               (0.387, 2.495), (0.387, 2.29), (0.268, 2.29), (0.262, 2.324), (-0.262, 2.324), (-0.268, 2.29)]
    left, top, right, bottom = RECTS["panel"]
    pts = [panel_at(x, y) for x, y in outline]
    uvs = [((left + (x + 0.40) / 0.80 * (right - left)) / 2048.0,
            1 - (top + (2.62 - y) / 0.60 * (bottom - top)) / 2048.0) for x, y in outline]
    if m.normal(pts).dot(eye - V((0, 2.4, face))) < 0:
        pts.reverse()
        uvs.reverse()
    m.face(pts, DETAIL, uvs)

    def ring_on(x, y, r, lift, patch="black", wire=0.005):
        loop = [panel_at(x + math.cos(a) * r, y + math.sin(a) * r, lift) for a in steps(0, 2 * math.pi, 22)]
        m.tube(loop, wire, patch, 6, False)

    for key, (x, y, r, _, _, _) in DIALS.items():
        if key == "flow":
            for dx, dy, w, h in ((0, 0.0132, 0.052, 0.004), (0, -0.0132, 0.052, 0.004), (-0.024, 0, 0.004, 0.0224),
                                 (0.024, 0, 0.004, 0.0224)):
                m.box(panel_at(x + dx, y + dy, 0.004), (w, h, 0.009), "black", across, lean)
            continue
        bezel(m, lambda dx, dy, lift, x=x, y=y: panel_at(x + dx, y + dy, lift), r, 0.0, 0.012)

    for side in (-1, 1):
        m.plain([panel_at(side * 0.386, 2.29), panel_at(side * 0.448, 2.29), panel_at(side * 0.448, 2.38),
                 panel_at(side * 0.386, 2.46)], "black", toward=eye)
    # the glare shield: the padded rim, and the deck running forward from it
    lip = outline[1:7]
    for (x0, y0), (x1, y1) in zip(lip, lip[1:]):
        high0, high1 = panel_at(x0, y0 + 0.012, 0.0), panel_at(x1, y1 + 0.012, 0.0)
        far0, far1 = V((x0 * 0.62, 2.575, 5.30)), V((x1 * 0.62, 2.575, 5.30))
        m.plain([high0, high1, far1, far0], "black", toward=(0, 5, 4.5))
    for path in (COAMING, tuple((-x, y) for x, y in COAMING)):
        coaming(m, panel_at, path)
    # the warning lamps on the rim's face: each key in its collar, the five on the right in one block
    def turned(x, y, ahead, lift, long, wide, high, patch):
        tx, ty = ahead
        m.box(panel_at(x, y, lift), (long, wide, high), patch, V((tx, ty * PANEL_T[1], ty * PANEL_T[2])),
              V((-ty, tx * PANEL_T[1], tx * PANEL_T[2])))

    block = [lamp for lamp in EYEBROW if lamp[0] in EYEBROW_BLOCK]
    first, last = block[0], block[-1]
    reach = math.hypot(last[1] - first[1], last[2] - first[2])
    turned((first[1] + last[1]) / 2, (first[2] + last[2]) / 2, first[3], 0.0578, reach + first[4] + 0.005,
           first[5] + 0.004, 0.006, "dark")
    for name, x, y, ahead, long, wide in EYEBROW:
        if name not in EYEBROW_BLOCK:
            turned(x, y, ahead, 0.0578, long + 0.004, wide + 0.004, 0.006, "dark")
        turned(x, y, ahead, 0.0601, long - 0.0012, wide - 0.0012, 0.003, "black")
        if name:
            m.picture(name, [panel_at(px, py, EYEBROW_LIFT) for px, py in
                             eyebrow_corners(x, y, ahead, long - 0.003, wide - 0.003)], eye)
    for x, y in ((-0.264, 2.616), (-0.408, 2.357), (0.264, 2.616), (0.408, 2.470), (0.408, 2.357)):
        fastener(m, panel_at(inward(x, y), y, 0.059), panel_at(x, y, 1.0) - panel_at(x, y, 0.0))
    # the push buttons and the lamp of the miscellaneous panel
    for code, x, y, kind, _ in MISC:
        if kind != "button":
            continue
        if code == "ADV_MODE":
            m.box(panel_at(x, y, 0.004), (0.027, 0.024, 0.009), "black", across, lean)
            m.picture("t_adv", [panel_at(x - 0.0115, y + 0.010, 0.009), panel_at(x + 0.0115, y + 0.010, 0.009),
                                panel_at(x + 0.0115, y - 0.010, 0.009), panel_at(x - 0.0115, y - 0.010, 0.009)], eye)
            continue
        m.tube([panel_at(x, y, 0), panel_at(x, y, 0.006)], 0.0095, "black", 16)
        patch = {"ECM": "lens", "ALT_REL": "red"}.get(code, "dark")
        m.tube([panel_at(x, y, 0.006), panel_at(x, y, 0.010)], [0.0072, 0.0060], patch, 16)
    # the buttons beside the threat warning scope
    for name, _, _, x, y in RWR_KEYS:
        m.box(panel_at(x, y, 0.005), (0.024, 0.019, 0.012), "black", across, lean)
        m.picture(name, [panel_at(x - 0.0105, y + 0.008, 0.012), panel_at(x + 0.0105, y + 0.008, 0.012),
                         panel_at(x + 0.0105, y - 0.008, 0.012), panel_at(x - 0.0105, y - 0.008, 0.012)], eye)
    # ---- the two multifunction displays: bezel, screen, five buttons a side and a rocker at each corner
    for side, rect in ((-1, "mfd_left"), (1, "mfd_right")):
        cx, cy, half, screen = side * MFD[0], MFD[1], MFD[2], MFD[3]

        def on(dx, dy, lift):
            return panel_at(cx + dx, cy + dy, lift)

        wide = half - screen
        for dx, dy, w, h in ((0, half - wide / 2, half * 2, wide), (0, -half + wide / 2, half * 2, wide),
                             (-half + wide / 2, 0, wide, screen * 2), (half - wide / 2, 0, wide, screen * 2)):
            m.box(on(dx, dy, 0.010), (w, h, 0.022), "black", across, lean)
        m.picture(rect, [on(-screen, screen, 0.010), on(screen, screen, 0.010), on(screen, -screen, 0.010),
                         on(-screen, -screen, 0.010)], eye)
        mid = half - wide / 2
        for k in range(5):
            d = -0.044 + k * 0.022
            for dx, dy in ((d, mid), (d, -mid), (-mid, d), (mid, d)):
                m.box(on(dx, dy, 0.0235), (0.0135, 0.0135, 0.006), "duct", across, lean)
                m.box(on(dx, dy, 0.0268), (0.0092, 0.0092, 0.0012), "dark", across, lean)
        for name, dx, dy in (("t_gain", -mid, mid), ("t_sym", mid, mid), ("t_brt", -mid, -mid), ("t_con", mid, -mid)):
            m.box(on(dx, dy, 0.0245), (0.0150, 0.0205, 0.009), "steel", across, lean)
            m.picture(name, [on(dx - 0.0068, dy + 0.0095, 0.0293), on(dx + 0.0068, dy + 0.0095, 0.0293),
                             on(dx + 0.0068, dy - 0.0095, 0.0293), on(dx - 0.0068, dy - 0.0095, 0.0293)], eye)

    # ---- the integrated control panel, standing proud under the head up display
    # built on a plane of its own, steeper than the instrument panel's
    on_panel, panel_lean = panel_at, lean

    def icp_at(x, y, lift=0.0):
        return V((x, y, face + (y - 2.30) * ICP_SLOPE)) + V(ICP_N) * lift

    panel_at, lean = icp_at, V(ICP_T)
    x0, y0, x1, y1 = ICP_BOX
    depth = ICP_DEPTH
    first_face = len(m.faces)
    m.box(panel_at(0, (y0 + y1) / 2, depth / 2 - 0.002), (x1 - x0, y1 - y0, depth), "dark", across, lean)
    sub_picture(m, "icp", ICP_BOX, ICP_BOX, [panel_at(x0, y1, depth), panel_at(x1, y1, depth), panel_at(x1, y0, depth),
                                             panel_at(x0, y0, depth)], eye)
    for y, high in ((y1 - 0.0035, 0.007), (y0 + 0.0015, 0.003)):
        m.box(panel_at(0, y, depth + 0.004), (x1 - x0 - 0.002, high, 0.010), "dark", across, lean)
    for x in (x0 + 0.006, x1 - 0.006):
        for y, high in ((y1 - 0.016, 0.024), ((y0 + y1) / 2 - 0.016, 0.012), (y0 + 0.020, 0.032)):
            m.box(panel_at(x, y, depth + 0.003), (0.011, high, 0.008), "dark", across, lean)
        for lift in (0.040, 0.085):
            m.box(panel_at(x + math.copysign(0.0075, x), (y0 + y1) / 2, lift), (0.005, y1 - y0 - 0.020, 0.012), "dark",
                  across, lean)
    for i in range(len(ICP_TOP)):
        x, y = icp_top(i)
        m.tube([panel_at(x, y, depth), panel_at(x, y, depth + 0.006)], [0.0132, 0.0126], "duct", 16)
        m.tube([panel_at(x, y, depth), panel_at(x, y, depth + 0.016)], [0.0105, 0.0095], "black", 14)
        ring_on(x, y, 0.0092, depth + 0.0160, "metal", 0.0011)
        area = (x - 0.0068, y - 0.0068, x + 0.0068, y + 0.0068)
        sub_picture(m, "icp", ICP_BOX, area, [panel_at(area[0], area[3], depth + 0.0166),
                                              panel_at(area[2], area[3], depth + 0.0166),
                                              panel_at(area[2], area[1], depth + 0.0166),
                                              panel_at(area[0], area[1], depth + 0.0166)], eye)
    for row in range(3):
        for col in range(4):
            x, y = icp_key(row, col)
            area = (x - 0.0125, y - 0.0105, x + 0.0125, y + 0.0105)
            top = depth + 0.010
            m.box(panel_at(x, y, depth + 0.0015), (0.0295, 0.0250, 0.0035), "black", across, lean)
            m.box(panel_at(x, y, depth + 0.0045), (0.025, 0.021, 0.0095), "steel", across, lean)
            sub_picture(m, "icp", ICP_BOX, area, [panel_at(area[0], area[3], top), panel_at(area[2], area[3], top),
                                                 panel_at(area[2], area[1], top), panel_at(area[0], area[1], top)], eye)
    # thumb wheels let into both edges: only their ridged front stands out
    for _, x, y in ICP_WHEELS:
        x = math.copysign(0.1115, x)
        hub = panel_at(x, y, depth - 0.005)
        m.tube([hub - across * 0.0075, hub - across * 0.0060, hub + across * 0.0060, hub + across * 0.0075],
               [0.0215, 0.0245, 0.0245, 0.0215], "metal", 22)
        knurls(m, hub, across, 0.0246, 0.0118, "white", 22)
    # the weather key, the two rockers, the dobber and the gain switch
    x, y = ICP_WX
    m.tube([panel_at(x, y, depth), panel_at(x, y, depth + 0.012)], [0.0100, 0.0090], "steel", 14)
    for x, y in (ICP_ROCKER, ICP_FLIR):
        m.box(panel_at(x, y, depth + 0.004), (0.0145, 0.033, 0.009), "steel", across, lean)
        area = (x - 0.0068, y - 0.0160, x + 0.0068, y + 0.0160)
        sub_picture(m, "icp", ICP_BOX, area, [panel_at(area[0], area[3], depth + 0.009), panel_at(area[2], area[3], depth + 0.009),
                                              panel_at(area[2], area[1], depth + 0.009),
                                              panel_at(area[0], area[1], depth + 0.009)], eye)
    x, y = ICP_DOBBER
    m.tube([panel_at(x, y, depth), panel_at(x, y, depth + 0.006)], [0.0100, 0.0085], "black", 14)
    m.tube([panel_at(x, y, depth + 0.006), panel_at(x, y, depth + 0.018)], [0.0035, 0.0030], "metal", 8)
    m.box(panel_at(x, y, depth + 0.020), (0.0095, 0.0095, 0.0045), "white", across, lean)
    x, y = ICP_GAIN
    ball_lever(m, panel_at(x, y, depth), panel_at(x, y, depth + 1.0) - panel_at(x, y, depth), 0.022)
    # all of that smaller and higher, about the foot of its face, and the neck that holds it to the panel
    was, now = panel_at(0, y0, depth), panel_at(0, ICP_FOOT, depth)
    for i in range(first_face, len(m.faces)):
        points, mat, uvs, smooth = m.faces[i]
        m.faces[i] = ([now + (p - was) * ICP_SCALE for p in points], mat, uvs, smooth)
    back, high = depth * (1 - ICP_SCALE), (y1 - y0) * ICP_SCALE
    # the neck reaches back to the instrument panel, which leans further away
    reach = 0.100
    m.box(panel_at(0, ICP_FOOT + high / 2, (back - reach) / 2), (0.130, high - 0.010, back + reach), "dark", across, lean)
    # the hood: from the control panel's lower corners a straight edge runs down to the pedestal, with a flat wall
    # behind it back to the instrument panel. Corners after a DCS screenshot (half width, panel y, out of the panel)
    top, knee, foot, heel = (0.092, 2.490, 0.212), (0.108, 2.416, 0.006), (0.104, 2.272, 0.070), (0.104, 2.272, 0.006)
    for side in (-1, 1):
        skins = []
        for shift, patch in ((0.0, "dark"), (-0.007, "black")):
            skin = [on_panel(side * (x + shift), y, lift) for x, y, lift in (top, knee, heel, foot)]
            skins.append(skin)
            m.plain(skin, patch, toward=(side * (3.0 if shift == 0.0 else -3.0), 2.9, 4.3))
        outer_skin, inner_skin = skins
        for k in range(4):
            j = (k + 1) % 4
            middle = (outer_skin[k] + outer_skin[j]) / 2
            centre = sum(outer_skin, V()) / 4
            m.plain([outer_skin[k], outer_skin[j], inner_skin[j], inner_skin[k]], "dark",
                    toward=middle + (middle - centre) * 4)
    # its roof, the thick lip across the front, and the little hinge under the roof
    x, y, lift = top
    roof = [on_panel(-x, y, lift), on_panel(x, y, lift), on_panel(x, y - 0.004, 0.006), on_panel(-x, y - 0.004, 0.006)]
    m.plain(roof, "black", toward=(0, 2.0, 4.5))
    m.box(on_panel(0.0, y + 0.001, lift - 0.005), (x * 2, 0.010, 0.010), "dark", across, panel_lean)
    m.box(on_panel(0.0, y - 0.012, lift - 0.075), (0.050, 0.012, 0.016), "dark", across, panel_lean)
    panel_at, lean = on_panel, panel_lean

    # ---- the data entry display, the standby attitude indicator, the threat warning scope
    x0, y0, x1, y1 = DED_BOX
    m.box(panel_at((x0 + x1) / 2, (y0 + y1) / 2, 0.013), (x1 - x0 + 0.008, y1 - y0 + 0.008, 0.028), "black", across, lean)
    m.picture("ded", [panel_at(x0, y1, 0.029), panel_at(x1, y1, 0.029), panel_at(x1, y0, 0.029), panel_at(x0, y0, 0.029)], eye)
    x, y, r = SAI
    m.tube([panel_at(x, y, 0), panel_at(x, y, 0.014)], r + 0.004, "black", 18, False)
    m.tube([panel_at(x, y, -0.010), panel_at(x, y, 0.006), panel_at(x, y, 0.012)], [r, r * 0.8, r * 0.2], "dark", 18)
    m.box(panel_at(x, y, 0.014), (r * 1.5, 0.0025, 0.002), "white", across, lean)
    x, y, r = RWR
    ring_on(x, y, r + 0.003, 0.016, "black", 0.007)
    corner = r * 0.9
    m.picture("rwr", [panel_at(x - corner, y + corner, 0.012), panel_at(x + corner, y + corner, 0.012),
                      panel_at(x + corner, y - corner, 0.012), panel_at(x - corner, y - corner, 0.012)], eye)

    # ---- the angle of attack indexer and the refuelling lights beside the head up display
    for x, lamps in ((-0.165, ("black", "black", "black")), (0.165, ("black", "black", "black"))):
        m.box((x, 2.678, 4.950), (0.024, 0.066, 0.032), "black")
        m.tube([(x, 2.600, 4.995), (x, 2.648, 4.953)], 0.008, "dark", 8)
        for k, patch in enumerate(lamps):
            m.tube([(x, 2.697 - k * 0.019, 4.933), (x, 2.697 - k * 0.019, 4.931)], 0.0050, patch, 10)

    # ---- the head up display: the combining glass leans back 45 degrees, its top toward the pilot, between two
    # broad black posts that lean with it
    m.box((0, 2.628, 4.99), (0.20, 0.045, 0.24), "dark")
    m.box((0, 2.653, 4.99), (0.115, 0.006, 0.11), "black")

    def hud_z(y):
        return 7.600 - y

    for side in (-1, 1):
        foot = [(side * 0.106, 2.615, 4.900), (side * 0.128, 2.615, 4.900), (side * 0.128, 2.615, 5.040),
                (side * 0.106, 2.615, 5.040)]
        head = [(side * 0.104, 2.845, hud_z(2.845) - 0.016), (side * 0.116, 2.845, hud_z(2.845) - 0.016),
                (side * 0.116, 2.845, hud_z(2.845) + 0.030), (side * 0.104, 2.845, hud_z(2.845) + 0.030)]
        m.prism(foot, head, "black")
    arc = [(-0.103, 2.845), (-0.096, 2.882), (-0.078, 2.906), (-0.045, 2.920), (0, 2.925), (0.045, 2.920),
           (0.078, 2.906), (0.096, 2.882), (0.103, 2.845)]
    m.glass([(x, y, hud_z(y)) for x, y in [(-0.104, 2.652), (0.104, 2.652)] + arc[::-1]], False)
    m.tube([(x, y, hud_z(y)) for x, y in arc], 0.0028, "steel", 6, False)

    # ---- the centre pedestal: airspeed and altimeter, attitude, horizontal situation
    x0, y0, x1, y1 = PEDESTAL_BOX

    def ped(x, y, lift=0.0):
        return panel_at(x, y, PED_OUT + 0.004 + lift)

    sub_picture(m, "pedestal", PEDESTAL_BOX, PEDESTAL_BOX, [ped(x0, y1), ped(x1, y1), ped(x1, y0), ped(x0, y0)], eye)
    for side in (-1, 1):
        x = side * x1
        m.plain([ped(x, y1), ped(x, y0), V((x, FLOOR, 4.88)), V((x, y1, 4.96))], "dark", toward=(side * 2, 2.2, 4.8))
    m.plain([ped(x0, y0), ped(x1, y0), V((x1, FLOOR, 4.80)), V((x0, FLOOR, 4.80))], "dark", toward=(0, 2, 3))
    m.plain([ped(x0, y1), ped(x1, y1), panel_at(x1, y1, 0.0), panel_at(x0, y1, 0.0)], "black", toward=(0, 3.5, 4.2))
    for x, y, r, _, _, _ in CENTRE_DIALS.values():
        bezel(m, lambda dx, dy, lift, x=x, y=y: panel_at(x + dx, y + dy, PED_OUT + lift), r - 0.002, 0.004, 0.022, False)
    x, y, r = ADI
    bezel(m, lambda dx, dy, lift: panel_at(x + dx, y + dy, PED_OUT + lift), r, 0.004, 0.018)
    for dx, dy, w, h in ((0, 0.055, 0.126, 0.010), (0, -0.059, 0.126, 0.010), (-0.060, -0.002, 0.008, 0.108),
                         (0.060, -0.002, 0.008, 0.108)):
        m.box(ped(dx, EHSI[1] + 0.001 + dy, 0.006), (w, h, 0.012), "black", across, lean)
    # the mode button of the situation indicator
    m.tube([ped(EHSI_KEY[0], EHSI_KEY[1], 0.0), ped(EHSI_KEY[0], EHSI_KEY[1], 0.016)], 0.0065, "metal", 12)
    m.box(panel_at(0.0, 2.079, PED_OUT + 0.020), (0.060, 0.052, 0.030), "black", across, lean)
    m.tube([ped(0.0, 2.079, -0.01), ped(0.0, 2.079, 0.040)], 0.019, "dark", 16)       # pedal adjust
    ring_on(0.0, 2.079, 0.014, PED_OUT + 0.065, "metal", 0.0028)
    m.picture("pedal_adj", [panel_at(-0.098, 2.097, PED_OUT + 0.006), panel_at(-0.038, 2.097, PED_OUT + 0.006),
                            panel_at(-0.038, 2.083, PED_OUT + 0.006), panel_at(-0.098, 2.083, PED_OUT + 0.006)], eye)

    # ---- the forward consoles, sloping up to the panel
    inner, outer = AUX_X
    zf, za, yf, ya = AUX
    normal = V((0, zf - za, -(yf - ya))).normalized()

    def aux_at(side, u, v, lift=0.0):
        x = -outer + u * (outer - inner) if side < 0 else inner + u * (outer - inner)
        return V((x, yf + (ya - yf) * v, zf + (za - zf) * v)) + normal * lift

    for side, rect in ((-1, "aux_left"), (1, "aux_right")):
        if side < 0:
            m.plain([aux_at(side, 0, 0, -0.006), aux_at(side, 1, 0, -0.006), aux_at(side, 1, 1, -0.006),
                     aux_at(side, 0, 1, -0.006)], "black", toward=(0, 4, 4.2))
            for u0, v0, u1, v1 in ((0.0, 0.0, 1.0, 0.55), (0.28, 0.562, 1.0, 0.872), (0.0, 0.562, 0.268, 0.872),
                                   (0.19, 0.884, 1.0, 1.0)):
                raised_plate(m, rect, (u0, v0, u1, v1), [aux_at(side, u0, v0), aux_at(side, u1, v0),
                                                         aux_at(side, u1, v1), aux_at(side, u0, v1)], normal)
        else:
            m.picture(rect, [aux_at(side, 0, 0), aux_at(side, 1, 0), aux_at(side, 1, 1), aux_at(side, 0, 1)], (0, 4, 4.2))
            u0, v0, u1, v1 = CAUTION
            raised_plate(m, rect, CAUTION, [aux_at(side, u0, v0, 0.009), aux_at(side, u1, v0, 0.009),
                                            aux_at(side, u1, v1, 0.009), aux_at(side, u0, v1, 0.009)], normal, 0.009)
        x = side * inner
        m.plain([(x, FLOOR, za), (x, FLOOR, zf), (x, yf, zf), (x, ya, za)], "black", toward=(0, 2, 4.6))
        # the end of the aft console, seen from the leg well
        m.plain([(side * CONSOLE_X[0], FLOOR, za), (x, FLOOR, za), (x, ya - 0.007, za),
                 (side * CONSOLE_X[0], ya - 0.007, za)], "black", toward=(0, 2, 5.2))
        m.plain([(x, FLOOR, zf), (side * outer, FLOOR, zf), (side * outer, yf, zf), (x, yf, zf)], "interior",
                toward=(0, 2, 6))

    for u, v, kind, _ in AUX_LEFT:
        if kind == "button":
            hardware(m, lambda lift, u=u, v=v: aux_at(-1, u, v, lift), normal, kind)
    # the wheel lights, the jettison button, down lock
    for u, v, _ in WHEEL_LIGHTS:
        m.tube([aux_at(-1, u, v), aux_at(-1, u, v, 0.008)], 0.0085, "black", 12)
    m.tube([aux_at(-1, *JETTISON), aux_at(-1, *JETTISON, 0.010)], 0.015, "dark", 14)
    m.box(aux_at(-1, *JETTISON, 0.014), (0.011, 0.008, 0.011), "white", up=normal)
    m.tube([aux_at(-1, *DOWN_LOCK), aux_at(-1, *DOWN_LOCK, 0.018)], 0.011, "yellow", 14)
    # right: gauges, compass, fault display
    width = outer - inner
    for u, v, r, _, _ in AUX_DIALS:
        centre = aux_at(1, u, v, 0.006)
        up = (aux_at(1, u, 0) - aux_at(1, u, 1)).normalized()
        bezel(m, lambda dx, dy, lift, c=aux_at(1, u, v), up=up: c + across * dx + up * dy + normal * lift,
              r * width - 0.001, 0.0, 0.011)
    u, v = COMPASS
    for dx, dv, w, l in ((0, -0.062, 0.062, 0.010), (0, 0.062, 0.062, 0.010), (-0.027, 0, 0.009, 0.033), (0.027, 0, 0.009, 0.033)):
        m.box(aux_at(1, u + dx / width, v + dv, 0.012), (w, 0.024, l), "black", up=normal)

    # ---- the aft consoles
    front, rear, level = AFT
    inner, outer = CONSOLE_X
    for side, rect in ((-1, "console_left"), (1, "console_right")):
        x0, x1 = (-outer, -inner) if side < 0 else (inner, outer)
        m.plain([(x0, level - 0.007, front), (x1, level - 0.007, front), (x1, level - 0.007, rear),
                 (x0, level - 0.007, rear)], "black", toward=(0, 4, 4.0))

        def flat(u, v, y=level, x0=x0, x1=x1):
            return V((x0 + u * (x1 - x0), y, front + v * (rear - front)))

        for _, u0, v0, u1, v1, _ in CONSOLES[rect]:
            a, b, c, d = u0 + 0.006, v0 + 0.0016, u1 - 0.006, v1 - 0.0016
            raised_plate(m, rect, (a, b, c, d), [flat(a, b), flat(c, b), flat(c, d), flat(a, d)], (0, 1, 0))
        # nothing to operate behind the hips: a bare shelf
        m.plain([(x0, level - 0.007, rear), (x1, level - 0.007, rear), (x1, level - 0.007, AFT_DECK),
                 (x0, level - 0.007, AFT_DECK)], "interior", toward=(0, 4, 4.0))
        x = side * inner
        m.plain([(x, FLOOR, AFT_DECK), (x, FLOOR, front), (x, level, front), (x, level, AFT_DECK)], "interior", toward=(0, 2, 4.0))
        m.plain([(x, FLOOR, AFT_DECK), (side * outer, FLOOR, AFT_DECK), (side * outer, level, AFT_DECK), (x, level, AFT_DECK)], "interior",
                toward=(0, 2, 2))
        for u, v, kind, _ in controls(rect):
            at = V((x0 + u * (x1 - x0), level, front + v * (rear - front)))
            if F16C.hidden(side, at):
                continue
            if kind == "light":
                a, b, c, d = u - 0.068, v - 0.0095, u + 0.068, v + 0.0095
                raised_plate(m, rect, (a, b, c, d), [flat(a, b, level + 0.008), flat(c, b, level + 0.008),
                                                     flat(c, d, level + 0.008), flat(a, d, level + 0.008)], (0, 1, 0),
                             0.008, False)
            if _ in ("MAX-POWER", "MANUAL-TF", "LE-FLAPS", "ENG-CONT", "VOICE", "RDR-ALT"):
                for dx in (-0.0135, 0.0135):
                    m.tube(smoothed([at + V((dx, 0, -0.014)), at + V((dx, 0.019, -0.009)), at + V((dx, 0.023, 0)),
                                     at + V((dx, 0.019, 0.009)), at + V((dx, 0, 0.014))], 4), 0.0021, "duct", 8)

    # ---- what the switches that move stand in
    for control in F16C.CONTROLS:
        if control["kind"] in (F16C.TOGGLE, F16C.GUARD):
            at, up = V(control["at"]), V(control["up"])
            m.tube([at, at + up * 0.006], 0.0065, "metal", 8)

    # ---- side stick on its pale collar, the arm rests, the throttle's slot
    u, v = STICK
    base = aux_at(1, u, v)
    x, z = CONSOLE_X[0] + u * (CONSOLE_X[1] - CONSOLE_X[0]), base.z
    h = base.y - 2.158                                  # how high the sloping console is there
    # a round mount, no wider than the collar, so that nothing round it is hidden
    m.tube([(x, h + 2.085, z), (x, h + 2.150, z), (x, h + 2.162, z)], [0.030, 0.034, 0.045], "dark", 20)
    m.tube([(x, h + 2.16, z), (x, h + 2.182, z), (x, h + 2.192, z)], [0.044, 0.042, 0.032], "white", 20)
    m.tube([(x, h + 2.185, z), (x, h + 2.225, z)], [0.030, 0.019], "black", 14)
    m.tube([(x, h + 2.22, z), (x - 0.002, h + 2.255, z + 0.010), (x - 0.006, h + 2.290, z + 0.018), (x - 0.010, h + 2.325, z + 0.014),
            (x - 0.014, h + 2.360, z + 0.004)], [0.017, 0.022, 0.020, 0.024, 0.021], "black", 16)
    m.tube([(x - 0.014, h + 2.358, z + 0.004), (x - 0.018, h + 2.385, z - 0.003), (x - 0.022, h + 2.403, z - 0.012),
            (x - 0.024, h + 2.410, z - 0.018)], [0.022, 0.030, 0.025, 0.012], "dark", 16)
    m.tube([(x - 0.036, h + 2.402, z - 0.020), (x - 0.040, h + 2.422, z - 0.028)], [0.0075, 0.0065], "red", 12)
    m.tube([(x - 0.010, h + 2.404, z - 0.020), (x - 0.009, h + 2.420, z - 0.026), (x - 0.009, h + 2.425, z - 0.028)],
           [0.005, 0.010, 0.006], "metal", 14)
    for dx, y in ((-0.030, h + 2.372), (-0.004, h + 2.368), (-0.040, h + 2.348)):
        m.tube([(x + dx, y, z - 0.016), (x + dx, y - 0.002, z - 0.032)], [0.007, 0.0055], "black", 10)
    m.tube([(x - 0.010, h + 2.350, z + 0.030), (x - 0.010, h + 2.325, z + 0.040), (x - 0.008, h + 2.305, z + 0.038)], 0.0055,
           "steel", 8)                                                                                 # trigger
    m.tube([(x - 0.008, h + 2.292, z - 0.001), (x - 0.008, h + 2.292, z - 0.011)], [0.0065, 0.0055], "metal", 10)  # pinky
    m.tube([(x + 0.006, h + 2.262, z - 0.004), (x + 0.022, h + 2.250, z - 0.012)], [0.010, 0.007], "dark", 10)  # paddle
    m.tube([(0.355, 2.215, 4.06), (0.355, 2.218, 4.14), (0.350, 2.220, 4.22), (0.345, 2.216, 4.27)],
           [0.020, 0.024, 0.022, 0.012], "black", 12)
    m.box((0.372, 2.178, 4.12), (0.014, 0.058, 0.07), "metal")
    m.box((-0.31, 2.153, 4.36), (0.055, 0.004, 0.17), "black")

    # ---- the canopy jettison handle on the left wall: a T with its legend
    m.box((-0.384, 2.300, 4.30), (0.012, 0.055, 0.065), "steel")
    m.tube([(-0.378, 2.300, 4.30), (-0.356, 2.318, 4.30), (-0.352, 2.348, 4.30)], [0.012, 0.010, 0.010], "yellow", 10)
    m.box((-0.353, 2.358, 4.30), (0.022, 0.026, 0.128), "yellow")
    for end in (-1, 1):
        m.tube([(-0.353, 2.358, 4.30 + end * 0.064), (-0.353, 2.358, 4.30 + end * 0.076)], 0.012, "duct", 14)
    m.picture("jettison", [(-0.3415, 2.370, 4.238), (-0.3415, 2.370, 4.362), (-0.3415, 2.347, 4.362),
                           (-0.3415, 2.347, 4.238)], D.EYE)
    # the canopy locks along the rails, and the frames of the cockpit wall
    for side in (-1, 1):
        for z in (3.72, 4.56):
            y = edge(z, side).y
            far = 0.035 if z > 4.4 else 0.0
            m.box((side * (0.372 + far), y - 0.040, z), (0.024, 0.030, 0.100), "dark")
            for dz in (-0.034, 0.034):
                m.tube([(side * (0.361 + far), y - 0.040, z + dz), (side * (0.356 + far), y - 0.040, z + dz)], 0.0065,
                       "steel", 6)
        for z in (3.58, 3.92):
            top = edge(z, side).y - 0.095
            m.box((side * 0.384, (top + 2.15) / 2, z), (0.014, max(top - 2.15, 0.03), 0.028), "interior")
    m.tube([(0.412, edge(4.46, 1).y - 0.062, 4.46), (0.385, edge(4.46, 1).y - 0.100, 4.44)], 0.008, "yellow", 8)
    m.box((0.382, edge(4.46, 1).y - 0.106, 4.438), (0.016, 0.018, 0.048), "yellow")
    # the grey guards beside the thighs, at the front of the seat
    for side in (-1, 1):
        shape = ((1.990, 4.330), (1.990, 4.505), (2.185, 4.500), (2.170, 4.462), (2.062, 4.352))
        m.prism([(side * 0.196, y, z) for y, z in shape], [(side * 0.207, y, z) for y, z in shape], "duct")
    m.box((0.220, 2.075, 4.22), (0.028, 0.034, 0.17), "yellow")
    for dz in (-0.05, 0.0, 0.05):
        m.box((0.220, 2.094, 4.22 + dz), (0.030, 0.004, 0.016), "black")

    # ---- rudder pedals and the heel rails
    for x in (-0.17, 0.17):                      # the pedals themselves are moving parts
        m.box((x, FLOOR + 0.015, 4.80), (0.09, 0.03, 0.55), "steel")

    seat(m)


def pedal(m):
    o = m.origin
    x = o.x

    def rel(y, z):
        return V((x, y, z)) - o

    m.tube([rel(FLOOR, 5.16), rel(2.02, 5.08)], 0.016, "steel", 8)
    m.box(rel(1.975, 5.055), (0.11, 0.14, 0.03), "metal", up=(0, 0.95, 0.3))
    for k in range(4):
        m.box(rel(1.925 + k * 0.033, 5.026 + k * 0.011), (0.10, 0.008, 0.012), "dark", up=(0, 0.95, 0.3))


def smoothed(points, per):
    """a curve through the points (Catmull-Rom), 'per' pieces between each two"""
    pts = [V(p) for p in points]
    ends = [pts[0] * 2 - pts[1]] + pts + [pts[-1] * 2 - pts[-2]]
    out = []
    for i in range(1, len(ends) - 2):
        p0, p1, p2, p3 = ends[i - 1], ends[i], ends[i + 1], ends[i + 2]
        for k in range(per):
            t = k / per
            out.append(0.5 * (2 * p1 + (p2 - p0) * t + (2 * p0 - 5 * p1 + 4 * p2 - p3) * t * t
                              + (3 * p1 - p0 - 3 * p2 + p3) * t * t * t))
    return out + [pts[-1]]


def ribbon(m, path, normal, width, thick, patch, shift=0.0, lift=0.0):
    """a flat band along a path, lying with its face towards 'normal'"""
    rings = []
    for i, p in enumerate(path):
        way = (path[min(i + 1, len(path) - 1)] - path[max(i - 1, 0)]).normalized()
        across = way.cross(V(normal)).normalized()
        face = across.cross(way).normalized()
        if face.dot(V(normal)) < 0:
            face = -face
        c = p + across * shift + face * lift
        rings.append([c - across * width * 0.5, c + across * width * 0.5,
                      c + across * width * 0.5 + face * thick, c - across * width * 0.5 + face * thick])
    for one, two in zip(rings, rings[1:]):
        middle = sum(one + two, V((0, 0, 0))) / 8
        for k in range(4):
            j = (k + 1) % 4
            m.plain([one[k], one[j], two[j], two[k]], patch, inside=middle)
    for end, other in ((rings[0], rings[1]), (rings[-1], rings[-2])):
        m.plain(end, patch, inside=sum(other, V((0, 0, 0))) / 4)


def webbing(m, points, normal, width):
    """a strap with its two rows of stitching"""
    path = smoothed(points, 6)
    ribbon(m, path, normal, width, 0.0055, "strap")
    for side in (-1, 1):
        ribbon(m, path, normal, 0.0028, 0.0010, "dark", side * (width * 0.5 - 0.0065), 0.0055)


def adjuster(m, centre, along, normal):
    """the metal slide a strap is threaded through"""
    along, normal = V(along).normalized(), V(normal).normalized()
    across = along.cross(normal).normalized()
    at_ = V(centre) + normal * 0.004
    for step in (-0.017, 0.0, 0.017):
        m.tube([at_ + along * step - across * 0.030, at_ + along * step + across * 0.030], 0.0038, "metal", 8)
    for side in (-1, 1):
        m.tube([at_ + across * side * 0.030 - along * 0.017, at_ + across * side * 0.030 + along * 0.017], 0.0038,
               "metal", 8)


def fitting(m, centre, along, normal, size=1.0):
    """a quick release fitting: the body, the hinged cover with its lip, and the eye the strap goes through"""
    along, normal = V(along).normalized(), V(normal).normalized()
    across = along.cross(normal).normalized()
    c = V(centre) + normal * 0.008 * size
    outline = ((-0.022, 0.030), (0.022, 0.030), (0.028, 0.014), (0.028, -0.020), (0.016, -0.034), (-0.016, -0.034),
               (-0.028, -0.020), (-0.028, 0.014))

    def slab(shrink, low, high, patch):
        bottom = [c + (across * x * shrink + along * y * shrink) * size + normal * low * size for x, y in outline]
        top = [p + normal * (high - low) * size for p in bottom]
        middle = sum(bottom + top, V((0, 0, 0))) / 16
        m.plain(top, patch, inside=middle)
        m.plain(bottom, patch, inside=middle)
        for k in range(len(bottom)):
            j = (k + 1) % len(bottom)
            m.plain([bottom[k], bottom[j], top[j], top[k]], patch, inside=middle)

    slab(1.0, -0.006, 0.006, "steel")
    slab(0.72, 0.006, 0.013, "metal")
    m.tube([c + (along * -0.022 - across * 0.016) * size + normal * 0.014 * size,
            c + (along * -0.022 + across * 0.016) * size + normal * 0.014 * size], 0.0045 * size, "dark", 8)
    for side in (-1, 1):
        m.tube([c + (along * 0.016 + across * side * 0.014) * size + normal * 0.010 * size,
                c + (along * 0.016 + across * side * 0.014) * size + normal * 0.016 * size], 0.0040 * size, "dark", 8)


def cushion(m, centre, right, up, out, wide, high, deep, patch="seat"):
    """a pad with rounded corners and a rounded front edge"""
    right, up, out = V(right).normalized(), V(up).normalized(), V(out).normalized()

    def ring(shrink, depth):
        hx, hy = wide * 0.5 - shrink, high * 0.5 - shrink
        r = min(0.045, hx * 0.8, hy * 0.8)
        pts = []
        for cx, cy, start in ((hx - r, hy - r, 0.0), (-hx + r, hy - r, 0.5), (-hx + r, -hy + r, 1.0),
                              (hx - r, -hy + r, 1.5)):
            for k in range(6):
                a = math.pi * (start + 0.5 * k / 5)
                pts.append(V(centre) + right * (cx + r * math.cos(a)) + up * (cy + r * math.sin(a)) + out * depth)
        return pts

    half = deep * 0.5
    edge = min(0.022, deep * 0.45)
    rings = [ring(0.0, -half), ring(0.0, half - edge), ring(edge * 0.30, half - edge * 0.30), ring(edge, half),
             ring(edge * 2.2, half + 0.003)]
    inside = V(centre)
    for one, two in zip(rings, rings[1:]):
        for k in range(len(one)):
            j = (k + 1) % len(one)
            m.plain([one[k], one[j], two[j], two[k]], patch, inside=inside, smooth=True)
    m.plain(rings[-1], patch, inside=inside, smooth=True)
    m.plain(rings[0], patch, inside=inside)


def pad(m, outline, place, up, thick, patch="seat"):
    """a cushion of any outline (its corners anticlockwise) with a rounded top edge"""
    up = V(up).normalized()
    count = len(outline)

    def inset(by):
        out = []
        for i in range(count):
            x, y = outline[i]
            normals = []
            for (ax, ay), (bx, by_) in ((outline[i - 1], (x, y)), ((x, y), outline[(i + 1) % count])):
                n = V((-(by_ - ay), bx - ax, 0)).normalized()
                normals.append(n)
            mitre = (normals[0] + normals[1]) / max(1.0 + normals[0].dot(normals[1]), 0.6)
            out.append((x + mitre.x * by, y + mitre.y * by))
        return out

    half = thick * 0.5
    rings = [[place(x, y, h) for x, y in inset(d)] for d, h in
             ((0.0, -half), (0.0, half - 0.014), (0.004, half - 0.004), (0.012, half))]
    for one, two in zip(rings, rings[1:]):
        for k in range(count):
            j = (k + 1) % count
            edge = one[j] - one[k]
            outward = edge.cross(up).normalized()
            middle = (one[k] + one[j] + two[j] + two[k]) / 4
            if outward.dot(place(*outline[(k + 1) % count], 0) - place(*outline[k], 0)) > 0.9:
                outward = -outward
            m.plain([one[k], one[j], two[j], two[k]], patch, toward=middle + outward + up * 0.2, smooth=True)
    for ring, way in ((rings[-1], 1), (rings[0], -1)):
        m.plain(ring, patch, toward=sum(ring, V((0, 0, 0))) / count + up * way)


def seat(m):
    """ACES II, reclined thirty degrees: after photographs of the cockpit and a drawing of the seat."""
    back_up = V((0, 0.906, -0.423))
    back_out = V((0, 0.423, 0.906))
    hip = V((0, 2.04, 4.06))
    right = V((1, 0, 0))

    def at(x, along, out):
        return hip + right * x + back_up * along + back_out * out

    pan_up = V((0, 0.99, -0.14)).normalized()
    pan_fore = right.cross(pan_up).normalized()
    if pan_fore.z < 0:
        pan_fore = -pan_fore

    def on_pan(x, z, h):
        """over the seat pan: to the right, how far forward (the aircraft's z) and how high above the pad's middle"""
        return V((0, 2.040, 4.27)) + right * x + pan_fore * (z - 4.27) + pan_up * h

    # ---- the seat bucket, and the cushion with its notch for the ejection handle between the thighs
    m.box((0, 1.990, 4.255), (0.40, 0.050, 0.40), "dark", up=pan_up)
    m.box((0, 1.86, 4.14), (0.34, 0.20, 0.36), "steel")
    outline = [(-0.185, 4.075), (0.185, 4.075), (0.188, 4.465), (0.170, 4.500), (0.082, 4.505), (0.064, 4.485),
               (0.056, 4.415), (0.036, 4.395), (-0.036, 4.395), (-0.056, 4.415), (-0.064, 4.485), (-0.082, 4.505),
               (-0.170, 4.500), (-0.188, 4.465)]
    pad(m, outline, on_pan, pan_up, 0.056)
    for side in (-1, 1):
        m.box((side * 0.212, 2.025, 4.27), (0.030, 0.095, 0.44), "steel", up=pan_up)
        # lightening holes and the front legs of the bucket
        for z in (4.15, 4.23, 4.31, 4.39):
            m.tube([on_pan(side * 0.2265, z, -0.020), on_pan(side * 0.2285, z, -0.020)], 0.022, "black", 14)
        m.tube([on_pan(side * 0.205, 4.43, -0.05), V((side * 0.205, 1.80, 4.50))], 0.012, "steel", 8)
        m.tube([on_pan(side * 0.205, 4.30, -0.05), V((side * 0.205, 1.80, 4.50))], 0.010, "steel", 8)

    # ---- the back: shell, one long pad, the side beams
    m.box(at(0, 0.38, -0.082), (0.38, 0.80, 0.060), "interior", right, back_up)
    back = [(-0.150, 0.055), (0.150, 0.055), (0.155, 0.610), (0.132, 0.690), (0.080, 0.722), (-0.080, 0.722),
            (-0.132, 0.690), (-0.155, 0.610)]
    pad(m, back, lambda x, a, h: at(x, a, -0.024 + h), back_out, 0.052)
    cushion(m, at(0, 0.170, -0.004), right, back_up, back_out, 0.24, 0.17, 0.020)
    for side in (-1, 1):
        m.box(at(side * 0.200, 0.40, -0.070), (0.030, 0.92, 0.090), "steel", right, back_up)
        for along in (0.10, 0.30, 0.50, 0.70):
            m.tube([at(side * 0.2155, along, -0.070), at(side * 0.2175, along, -0.070)], 0.020, "black", 12)

    # ---- head: the headrest, the parachute container with its peaked cover and the packs beside it, pitot booms
    m.box(at(0, 0.885, -0.048), (0.215, 0.24, 0.115), "interior", right, back_up)
    cushion(m, at(0, 0.865, 0.018), right, back_up, back_out, 0.150, 0.165, 0.030)
    base = [at(-0.118, 1.005, -0.108), at(0.118, 1.005, -0.108), at(0.118, 1.005, 0.020), at(-0.118, 1.005, 0.020)]
    peak = [at(-0.030, 1.125, -0.075), at(0.030, 1.125, -0.075), at(0.030, 1.125, -0.040), at(-0.030, 1.125, -0.040)]
    m.prism(base, peak, "interior")
    for side in (-1, 1):
        cushion(m, at(side * 0.150, 0.895, -0.030), right, back_up, back_out, 0.078, 0.215, 0.105, "strap")
        m.tube([at(side * 0.188, 0.915, -0.050), at(side * 0.215, 0.990, -0.030), at(side * 0.222, 1.015, 0.085)],
               0.0095, "steel", 8)
        m.tube([at(side * 0.222, 1.015, 0.085), at(side * 0.222, 1.016, 0.125)], [0.0070, 0.0035], "dark", 8)

    # ---- the parachute risers: out of the container, over the head box and down the chest, ending in the silver
    # release fittings that hang side by side on an empty seat; under them the straps of the inertia reel
    m.box(at(0, 0.755, -0.012), (0.12, 0.040, 0.040), "dark", right, back_up)
    for side in (-1, 1):
        riser = [at(side * 0.092, 1.000, 0.012), at(side * 0.100, 0.915, 0.044), at(side * 0.096, 0.790, 0.040),
                 at(side * 0.080, 0.690, 0.018), at(side * 0.058, 0.590, 0.016), at(side * 0.042, 0.505, 0.018)]
        webbing(m, riser, back_out, 0.046)
        adjuster(m, at(side * 0.069, 0.642, 0.024), back_up * 1.0 + right * side * 0.20, back_out)
        fitting(m, at(side * 0.040, 0.468, 0.020), back_up, back_out, 1.05)
        webbing(m, [at(side * 0.030, 0.750, 0.012), at(side * 0.026, 0.640, 0.010), at(side * 0.034, 0.520, 0.012),
                    at(side * 0.040, 0.490, 0.020)], back_out, 0.024)
        m.tube([at(side * 0.040, 0.430, 0.028), at(side * 0.052, 0.395, 0.020), at(side * 0.028, 0.395, 0.020),
                at(side * 0.040, 0.430, 0.028)], 0.0042, "metal", 8)

    # ---- the lap belt: from the anchors at the back corners of the pan to the buckles on the cushion
    for side in (-1, 1):
        lap = [on_pan(side * 0.200, 4.095, 0.000), on_pan(side * 0.176, 4.130, 0.034), on_pan(side * 0.136, 4.180, 0.036),
               on_pan(side * 0.096, 4.230, 0.037), on_pan(side * 0.064, 4.265, 0.038)]
        webbing(m, lap, pan_up, 0.050)
        m.tube([on_pan(side * 0.204, 4.075, 0.000), on_pan(side * 0.204, 4.118, 0.000)], 0.014, "metal", 10)
        adjuster(m, on_pan(side * 0.118, 4.203, 0.040), lap[3] - lap[2], pan_up)
        fitting(m, on_pan(side * 0.046, 4.288, 0.036), lap[4] - lap[3], pan_up, 1.05)
        # the loose end of the belt, folded back along the cushion
        webbing(m, [on_pan(side * 0.118, 4.203, 0.036), on_pan(side * 0.128, 4.270, 0.033),
                    on_pan(side * 0.120, 4.335, 0.033)], pan_up, 0.030)
        # the straps along the outer edges of the cushion, with their clips at the front
        webbing(m, [on_pan(side * 0.158, 4.440, 0.033), on_pan(side * 0.166, 4.330, 0.032),
                    on_pan(side * 0.178, 4.220, 0.031), on_pan(side * 0.196, 4.140, 0.012)], pan_up, 0.032)
        m.box(on_pan(side * 0.157, 4.452, 0.038), (0.034, 0.012, 0.024), "metal", up=pan_up)
    # the padded keepers on the right half of the belt
    for z, x in ((4.147, 0.162), (4.178, 0.138)):
        m.box(on_pan(x, z, 0.046), (0.048, 0.010, 0.022), "yellow", right=(0.78, 0, 0.62), up=pan_up)
    # the oxygen and radio lead, from the connector at the right hip up to the right riser
    m.box(on_pan(0.176, 4.110, 0.050), (0.040, 0.034, 0.055), "dark", up=pan_up)
    lead = smoothed([on_pan(0.176, 4.110, 0.070), V((0.182, 2.170, 4.145)), at(0.160, 0.190, 0.040),
                     at(0.135, 0.300, 0.050), at(0.105, 0.400, 0.036)], 12)
    m.tube(lead, [0.0150 if i % 2 else 0.0118 for i in range(len(lead))], "black", 10)
    m.tube([lead[-1], lead[-1] + back_up * 0.042], [0.018, 0.014], "metal", 12)

    # ---- the ejection handle: a yellow loop standing in the notch, leaning back, "PULL TO EJECT" across it
    stem = (pan_up * 0.60 + pan_fore * 0.80).normalized()
    foot = on_pan(0.0, 4.410, 0.012)

    def grip(u, v):
        return foot + right * u + stem * v

    loop = [grip(u, v) for u, v in ((0.0, 0.022), (-0.034, 0.032), (-0.060, 0.062), (-0.068, 0.100), (-0.052, 0.124),
                                    (0.0, 0.132), (0.052, 0.124), (0.068, 0.100), (0.060, 0.062), (0.034, 0.032),
                                    (0.0, 0.022))]
    m.tube(smoothed(loop, 5), 0.0105, "yellow", 12, False)
    face = right.cross(stem).normalized()
    if face.dot(V(D.EYE) - foot) < 0:
        face = -face
    m.box(grip(0.0, 0.126), (0.104, 0.022, 0.020), "yellow", right, stem)
    m.picture("eject", [grip(-0.050, 0.136) + face * 0.0125, grip(0.050, 0.136) + face * 0.0125,
                        grip(0.050, 0.118) + face * 0.0125, grip(-0.050, 0.118) + face * 0.0125], D.EYE)
    m.box(grip(0.0, 0.012), (0.040, 0.030, 0.026), "steel", right, stem)
    m.tube([grip(0.0, 0.024), grip(0.0, 0.052)], 0.0060, "metal", 8)

    # the rails it rides up on
    for side in (-1, 1):
        m.tube([at(side * 0.13, -0.15, -0.14), at(side * 0.13, 0.86, -0.14)], 0.015, "dark", 8)


def throttle(m):
    o = m.origin

    def rel(*p):
        return V(p) - o

    m.tube([o - o, rel(-0.31, 2.190, 4.420), rel(-0.308, 2.205, 4.425)], [0.016, 0.014, 0.018], "metal", 10)
    # the arm of the grip, then the head turned toward the seat
    m.tube([rel(-0.340, 2.205, 4.375), rel(-0.322, 2.215, 4.405), rel(-0.305, 2.226, 4.435), rel(-0.294, 2.246, 4.455)],
           [0.016, 0.026, 0.028, 0.024], "black", 14)
    m.tube([rel(-0.296, 2.236, 4.452), rel(-0.288, 2.262, 4.462), rel(-0.276, 2.282, 4.462), rel(-0.270, 2.292, 4.458)],
           [0.026, 0.030, 0.024, 0.010], "dark", 14)
    for x, y, z, radius in ((-0.303, 2.248, 4.428, 0.0105), (-0.283, 2.252, 4.428, 0.0105),
                            (-0.268, 2.270, 4.434, 0.0090)):
        base = rel(x, y, z)
        way = V((0.04, 0.18, -1.0)).normalized()
        m.tube([base, base + way * 0.012], [radius * 0.75, radius * 0.7], "black", 12)
        m.tube([base + way * 0.010, base + way * 0.022], [radius, radius * 0.92], "duct", 18)
        knurls(m, base + way * 0.016, way, radius * 0.97, 0.011, "metal", 16)
    m.tube([rel(-0.262, 2.262, 4.465), rel(-0.248, 2.264, 4.468)], 0.008, "black", 10)
    m.tube([rel(-0.318, 2.238, 4.428), rel(-0.320, 2.252, 4.426)], [0.009, 0.007], "metal", 10)


# ---------------------------------------------------------------- the gear
def wheel(m, centre, radius, width):
    """A tyre round a hub, its axle along x."""
    c = V(centre)
    h = width * 0.5
    profile = [(-h * 0.55, radius * 0.58), (-h, radius * 0.70), (-h * 0.95, radius * 0.90), (-h * 0.55, radius),
               (h * 0.55, radius), (h * 0.95, radius * 0.90), (h, radius * 0.70), (h * 0.55, radius * 0.58)]
    n = 28

    def ring(x, r):
        return [c + V((x, math.sin(2 * math.pi * i / n) * r, math.cos(2 * math.pi * i / n) * r)) for i in range(n)]

    rings = [ring(x, r) for x, r in profile]
    for i in range(len(rings) - 1):
        for k in range(n):
            j = (k + 1) % n
            m.plain([rings[i][k], rings[i][j], rings[i + 1][j], rings[i + 1][k]], "tyre", inside=c, smooth=True)
    for x, side_ring in ((-h * 0.55, rings[0]), (h * 0.55, rings[-1])):
        hub = ring(x * 0.45, radius * 0.40)
        for k in range(n):
            j = (k + 1) % n
            m.plain([side_ring[k], side_ring[j], hub[j], hub[k]], "white", toward=c + V((x * 6, 0, 0)))
        m.plain(hub, "metal", toward=c + V((x * 6, 0, 0)))
        for i in range(8):
            a = 2 * math.pi * i / 8
            at = c + V((x * 0.5, math.sin(a) * radius * 0.27, math.cos(a) * radius * 0.27))
            m.tube([at, at + V((x * 0.12, 0, 0))], 0.014, "dark", 6)
    # grooves round the tread
    for x in (-h * 0.28, h * 0.28):
        groove = ring(x, radius + 0.001)
        m.tube(groove + [groove[0]], 0.006, "black", 5, False)


def belly(z, x):
    """The height of the intake duct's underside, where the wheels go in."""
    _, wid, top, bottom = table(INTAKE, z)
    cy = bottom + (top - bottom) * 0.62
    share = min(1.0, abs(x) / wid)
    return cy - (cy - bottom) * (1.0 - share ** 2.3) ** (1.0 / 2.3)


def belly_panel(m, xs, zs, drop, patch=None, up=False):
    """A curved panel lying drop under the belly. Without a colour it is painted as the aircraft is."""
    for a, b in zip(xs, xs[1:]):
        for c, d in zip(zs, zs[1:]):
            pts = [V((x, belly(z, x) - drop, z)) - m.origin for x, z in ((a, c), (b, c), (b, d), (a, d))]
            toward = pts[0] + V((0, 5 if up else -5, 0))
            if patch:
                m.plain(pts, patch, toward=toward)
            else:
                m.skin(pts, toward=toward, smooth=False)


def span(a, b, n):
    return [a + (b - a) * i / n for i in range(n + 1)]


def gear_door(m, x0, x1, z0, z1):
    xs, zs = span(x0, x1, 6), span(z0, z1, 4)
    belly_panel(m, xs, zs, 0.014)
    belly_panel(m, xs, zs, 0.009, "white", up=True)
    # the stiffeners seen when it hangs open
    for z in (z0 + (z1 - z0) * f for f in (0.08, 0.5, 0.92)):
        m.tube([V((x, belly(z, x) - 0.004, z)) - m.origin for x in xs], 0.007, "metal", 6)


def gears(meshes):
    # ---- the bays: dark wells with their ribs and pipes, seen while the doors stand open
    bays = meshes["Bays"]
    for x0, x1, z0, z1 in ((-0.247, 0.247, 2.235, 3.125), (-0.708, -0.118, -0.448, 0.668), (0.118, 0.708, -0.448, 0.668)):
        # painted white as the real wells are, and clear of the skin so that the two do not flicker
        belly_panel(bays, span(x0, x1, 6), span(z0, z1, 4), 0.0055, "white")
        for z in span(z0, z1, 3):
            bays.tube([V((x, belly(z, x) - 0.0062, z)) - bays.origin for x in span(x0, x1, 5)], 0.0035, "metal", 6)
        for share, patch in ((0.3, "metal"), (0.62, "steel")):
            x = x0 + (x1 - x0) * share
            bays.tube([V((x, belly(z, x) - 0.0065, z)) - bays.origin for z in span(z0, z1, 5)], 0.003, patch, 5)

    nose = meshes["NoseGear"]
    o = nose.origin
    top = V((0, 1.14, 3.18)) - o
    nose.tube([top, V((0, 0.76, 3.19)) - o], 0.055, "white", 14)
    nose.tube([V((0, 0.76, 3.19)) - o, V((0, 0.62, 3.20)) - o], 0.037, "metal", 12)
    for y in (1.04, 0.78):
        nose.tube([V((0, y, 3.185)) - o, V((0, y - 0.035, 3.186)) - o], 0.064, "metal", 14)
    # drag brace, steering motor, landing and taxi light, hoses
    nose.tube([V((0, 0.82, 3.15)) - o, V((0, 1.12, 2.68)) - o], 0.024, "white", 8)
    nose.tube([V((-0.07, 0.775, 3.19)) - o, V((0.07, 0.775, 3.19)) - o], 0.026, "dark", 10)
    nose.box(V((0, 0.90, 3.265)) - o, (0.15, 0.085, 0.06), "dark")
    for x in (-0.035, 0.035):
        nose.tube([V((x, 0.90, 3.29)) - o, V((x, 0.90, 3.31)) - o], 0.030, "lens", 12)
    nose.tube([V((0.05, 1.12, 3.12)) - o, V((0.062, 0.74, 3.13)) - o, V((0.075, 0.66, 3.17)) - o], 0.006, "black", 5)

    fork = meshes["NoseFork"]
    o = fork.origin
    r = 0.23
    axle = V((0, D.GROUND + r, 3.20)) - o
    for side in (-1, 1):
        fork.tube([V((side * 0.09, 0.66, 3.20)) - o, axle + V((side * 0.09, 0, 0))], 0.022, "white", 8)
    fork.tube([V((-0.10, 0.66, 3.20)) - o, V((0.10, 0.66, 3.20)) - o], 0.030, "white", 10)
    fork.tube([V((0, 0.76, 3.24)) - o, V((0, 0.72, 3.34)) - o, V((0, 0.66, 3.23)) - o], 0.014, "white", 8)

    rolling = meshes["NoseWheel"]
    rolling.tube([V((-0.12, 0, 0)), V((0.12, 0, 0))], 0.022, "steel", 8)
    wheel(rolling, (0, 0, 0), r, 0.14)

    gear_door(meshes["NoseDoor"], -0.26, 0.26, 2.22, 3.14)
    gear_door(meshes["MainDoors"], -0.72, -0.11, -0.46, 0.68)
    gear_door(meshes["MainDoorR"], 0.11, 0.72, -0.46, 0.68)

    r = 0.35
    for name, tyre, side in (("MainGearL", "MainWheelL", -1), ("MainGearR", "MainWheelR", 1)):
        m = meshes[name]
        o = m.origin

        def rel(x, y, z, side=side, o=o):
            return V((side * x, y, z)) - o

        axle = rel(1.18, D.GROUND + r, -0.80)
        m.tube([rel(0.62, 1.40, -0.80), rel(0.95, 0.90, -0.80)], 0.075, "white", 14)
        m.tube([rel(0.93, 0.93, -0.80), rel(1.055, 0.60, -0.80)], 0.050, "metal", 12)
        m.tube([rel(1.04, 0.64, -0.80), rel(1.10, 0.565, -0.80)], 0.062, "white", 12)
        m.tube([rel(0.74, 1.215, -0.80), rel(0.78, 1.155, -0.80)], 0.090, "metal", 14)
        m.tube([rel(0.94, 0.92, -0.80), rel(0.62, 1.30, -0.25)], 0.032, "white", 10)
        m.tube([rel(0.95, 0.88, -0.87), rel(0.99, 0.70, -1.02), rel(1.06, 0.58, -0.87)], 0.018, "white", 8)
        for z in (-0.73, -0.755):
            m.tube([rel(0.65, 1.38, z + 0.01), rel(0.92, 0.92, z), rel(1.08, 0.55, z)], 0.007, "black", 5)
        w = meshes[tyre]
        w.tube([V((-side * 0.08, 0, 0)), V((side * 0.02, 0, 0))], 0.04, "steel", 10)
        wheel(w, (0, 0, 0), r, 0.20)
        # brake stack inboard of the wheel
        w.tube([V((-side * 0.13, 0, 0)), V((-side * 0.09, 0, 0))], 0.17, "dark", 20)


# ---------------------------------------------------------------- what is stuck on
def blade(m, base, up, long, high, patch="paint", sweep=0.5):
    b, u = V(base), V(up).normalized()
    side = V((0, 0, 1)).cross(u).normalized() * 0.007
    low = [b + V((0, 0, long * 0.5)) - side, b + V((0, 0, long * 0.5)) + side, b - V((0, 0, long * 0.5)) + side,
           b - V((0, 0, long * 0.5)) - side]
    tip = b + u * high - V((0, 0, high * sweep))
    top = [tip + V((0, 0, long * 0.18)) - side * 0.5, tip + V((0, 0, long * 0.18)) + side * 0.5,
           tip - V((0, 0, long * 0.18)) + side * 0.5, tip - V((0, 0, long * 0.18)) - side * 0.5]
    m.prism(low, top, patch)


def arresting_hook(m):
    """Drawn from its hinge, stowed: the arm lies back along the belly, the hook at its end."""
    end = V((0, -0.03, -1.70))
    along = end.normalized()
    under = V((0, along.z, -along.y))  # square to the arm, on the side that meets the cable

    def at(s, u):
        return end + along * s + under * u

    m.tube([(0, 0, 0), end], 0.032, "white", 10)
    # the collar where the hook is fixed to the arm
    m.tube([at(-0.10, 0), at(0.02, 0)], 0.044, "steel", 12)
    # round the bend and back toward the hinge: the cable slides down the arm into the throat and stays there
    path = [at(s, u) for s, u in ((0.0, 0.0), (0.07, 0.004), (0.125, 0.030), (0.150, 0.078), (0.138, 0.130),
                                  (0.098, 0.160), (0.045, 0.158), (0.005, 0.138))]
    m.tube(path, [0.042, 0.044, 0.043, 0.040, 0.034, 0.027, 0.018, 0.007], "steel", 12)


def details(m):
    # pitot boom and the two angle of attack cones
    m.tube([(0, 1.85, 7.80), (0, 1.85, 8.00), (0, 1.85, 8.30)], [0.022, 0.012, 0.007], "metal", 8)
    for side in (-1, 1):
        _, _, _, wid, _, _ = table(FUSELAGE, 5.75)
        m.tube([(side * wid, 1.90, 5.75), (side * (wid + 0.12), 1.90, 5.75)], [0.024, 0.010], "metal", 8)
    # the four little antennas ahead of the windscreen
    for x in (-0.24, -0.08, 0.08, 0.24):
        blade(m, (x, top_y(5.98, x) - 0.01, 5.98), (x * 0.4, 1, 0), 0.10, 0.11, "paint", 0.2)
    # blade antennas of the back and the belly
    blade(m, (0, 2.82, 1.55), (0, 1, 0), 0.30, 0.22)
    blade(m, (0, 1.34, -1.95), (0, -1, 0), 0.30, 0.22, "dark")
    blade(m, (0, 1.70, 4.60), (0, -1, 0), 0.22, 0.16, "dark")
    # refuelling receptacle on the spine
    m.box((0, 2.783, 0.75), (0.17, 0.008, 0.55), "dark")
    m.box((0, 2.788, 0.75), (0.09, 0.006, 0.42), "steel")
    # the gun's port on the left strake: a trough with six muzzles
    x, y, z = D.MUZZLE
    m.tube([(x + 0.04, y + 0.01, z - 0.70), (x + 0.01, y - 0.005, z - 0.15), (x, y - 0.01, z)], [0.004, 0.040, 0.034],
           "dark", 14)
    for i in range(6):
        a = i * math.pi / 3
        m.tube([(x + math.cos(a) * 0.018, y - 0.008 + math.sin(a) * 0.018, z - 0.01),
                (x + math.cos(a) * 0.018, y - 0.008 + math.sin(a) * 0.018, z + 0.008)], 0.006, "black", 8)
    # lights at the foot of the intake sides, red left and green right
    for side, patch in ((-1, "red"), (1, "green")):
        m.box((side * 0.628, 1.47, 3.2), (0.025, 0.035, 0.16), patch)
    # decoy dispensers under the rear
    for side in (-1, 1):
        m.box((side * 0.66, 1.45, -3.05), (0.20, 0.03, 0.42), "steel")
        for i in range(3):
            for k in range(5):
                m.box((side * (0.60 + i * 0.062), 1.432, -3.22 + k * 0.085), (0.045, 0.006, 0.060), "black")
    # engine bay vents beside the spine, the jet fuel starter exhaust below
    for k in range(7):
        m.box((0, 1.222 + k * 0.012, -0.55 - k * 0.07), (0.30, 0.006, 0.025), "black")
    # the boarding step and the canopy handle on the left side
    m.box((-0.60, 2.02, 3.75), (0.012, 0.07, 0.14), "black")
    m.box((-0.588, 2.30, 3.40), (0.012, 0.045, 0.10), "yellow")


def tank(m, length, radius):
    """A drop tank. Its top is 0.16 above the origin, where the pylons' feet are."""
    drop = 0.16 - radius
    half = length * 0.5
    profile = [(half, 0.005), (half - 0.10, radius * 0.33), (half - 0.35, radius * 0.62), (half - 0.80, radius * 0.90),
               (half - 1.35, radius), (-half + 1.55, radius), (-half + 0.85, radius * 0.82), (-half + 0.30, radius * 0.50),
               (-half, radius * 0.16)]
    rings = [[V((math.cos(2 * math.pi * i / 28) * r, drop + math.sin(2 * math.pi * i / 28) * r, z)) for i in range(28)]
             for z, r in profile]
    m.loft(rings, [(0, drop, z) for z, _ in profile], lambda pts, inside: m.plain(pts, "paint", inside=inside, smooth=True))
    m.plain(rings[0], "paint", inside=(0, drop, 0))
    m.plain(rings[-1], "dark", inside=(0, drop, 0))
    # the joints of its three sections, and the little fins at the tail
    for z, r in ((half - 1.35, radius), (-half + 1.55, radius)):
        ring = [V((math.cos(a) * (r + 0.001), drop + math.sin(a) * (r + 0.001), z)) for a in steps(0, 2 * math.pi, 28)]
        m.tube(ring, 0.006, "steel", 5, False)
    for side in (-1, 1):
        m.prism([(side * radius * 0.45, drop - 0.006, -half + 0.75), (side * radius * 1.12, drop - 0.006, -half + 0.45),
                 (side * radius * 1.12, drop - 0.006, -half + 0.18), (side * radius * 0.30, drop - 0.006, -half + 0.18)],
                [(side * radius * 0.45, drop + 0.006, -half + 0.75), (side * radius * 1.12, drop + 0.006, -half + 0.45),
                 (side * radius * 1.12, drop + 0.006, -half + 0.18), (side * radius * 0.30, drop + 0.006, -half + 0.18)],
                "paint")


# name: length, radius
TANKS = (("Tank370", 5.20, 0.340), ("Tank300", 4.30, 0.340))


def build_tanks():
    out = {}
    for name, length, radius in TANKS:
        out[name] = Mesh(name)
        tank(out[name], length, radius)
    return out


def screens():
    """The faces the game draws on: a model of its own, lying just over the pictures of the cockpit."""
    m = Mesh("Screens")
    eye = V(D.EYE)
    out = V(PANEL_N)

    def panel_at(x, y, lift):
        return V(panel_point(x, y, lift))

    def uv(cell, u, v):
        left, top, wide, high = SCREEN_CELLS[cell]
        return ((left + u * wide) / 1024.0, 1 - (top + v * high) / 1024.0)

    def face(cell, points, shares):
        pts, uvs = list(points), [uv(cell, u, v) for u, v in shares]
        if m.normal(pts).dot(eye - sum(pts, V()) / len(pts)) < 0:
            pts.reverse()
            uvs.reverse()
        m.face(pts, SCREEN, uvs)

    square = ((0, 0), (1, 0), (1, 1), (0, 1))

    def flat(cell, x, y, half_wide, half_high, lift):
        face(cell, [panel_at(x + (2 * u - 1) * half_wide, y + (1 - 2 * v) * half_high, lift) for u, v in square], square)

    def disc(cell, at, radius, across=V((1, 0, 0)), up=V(PANEL_T)):
        turn = [2 * math.pi * i / 28 for i in range(28)]
        face(cell, [at + across * (math.cos(a) * radius) + up * (math.sin(a) * radius) for a in turn],
             [(0.5 + math.cos(a) * 0.5, 0.5 - math.sin(a) * 0.5) for a in turn])

    for name, _, _, x, y in RWR_KEYS:
        flat("key_" + name[2:], x, y, 0.0102, 0.0077, 0.0126)
    flat("mfd_left", -MFD[0], MFD[1], MFD[3], MFD[3], 0.0108)
    flat("mfd_right", MFD[0], MFD[1], MFD[3], MFD[3], 0.0108)
    x0, y0, x1, y1 = DED_BOX
    flat("ded", (x0 + x1) / 2, (y0 + y1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, 0.0298)
    for name, (x, y, r, _, _, _) in CENTRE_DIALS.items():
        disc(name, panel_at(x, y, PED_OUT + 0.0058), r)
    disc("adi", panel_at(ADI[0], ADI[1], PED_OUT + 0.0058), ADI[2])
    disc("rwr", panel_at(RWR[0], RWR[1], 0.0130), RWR[2] * 0.9)
    flat("ehsi", EHSI[0], EHSI[1], EHSI[2], EHSI[3], PED_OUT + 0.0058)
    for name in ("noz", "rpm", "ftit"):
        x, y, r = DIALS[name][0:3]
        disc(name, panel_at(x, y, 0.0012), r)
    x, y = DIALS["flow"][0:2]
    face("flow", [panel_at(x + (2 * u - 1) * 0.022, y + (1 - 2 * v) * 0.011, 0.0015) for u, v in square],
         ((0, 0.25), (1, 0.25), (1, 0.75), (0, 0.75)))

    inner, outer = AUX_X
    zf, za, yf, ya = AUX
    normal = V((0, zf - za, -(yf - ya))).normalized()
    forward = V((0, yf - ya, zf - za)).normalized()

    def aux_at(u, v):
        return V((inner + u * (outer - inner), yf + (ya - yf) * v, zf + (za - zf) * v)) + normal * 0.0012

    u, v, r = AUX_DIALS[0][0:3]
    disc("fuel", aux_at(u, v), r * (outer - inner), V((1, 0, 0)), forward)

    # the lamps that light: along the rim, the wheels, the caution panel, and the countermeasures' readout
    for name, x, y, ahead, long, wide in EYEBROW:
        cell = "lamp_" + name[2:] if name else ""
        if cell in SCREEN_CELLS:
            face(cell, [panel_at(px, py, EYEBROW_LIFT + 0.0006) for px, py in
                        eyebrow_corners(x, y, ahead, long - 0.003, wide - 0.003)], square)
    for u, v, _ in WHEEL_LIGHTS:
        at = V(F16C.aux_at(-1, u, v, 0.0087))
        disc("lamp_wheel", at, 0.0082, V((1, 0, 0)), V(F16C.AUX_ON))
    u0, v0, u1, v1 = CAUTION
    face("caution", [V(F16C.aux_at(1, u, v, 0.0102)) for u, v in ((u0, v0), (u1, v0), (u1, v1), (u0, v1))], square)
    face("cmds", [V(F16C.aux_at(-1, u, v, 0.0012)) for u, v in ((0.34, 0.578), (0.95, 0.578), (0.95, 0.616),
                                                              (0.34, 0.616))], square)
    face("pfld", [aux_at(PFLD[0] + 0.04 + u * (PFLD[2] - PFLD[0] - 0.08), PFLD[1] + 0.017 + v * (PFLD[3] - PFLD[1] - 0.034))
                  for u, v in square], square)
    return m


def switch_part(m, kind, at=(0, 0, 0), up=(0, 1, 0), on=(0, 0, 1), turn=0.0):
    """One moving switch standing at a point of a surface: up out of it, on along it. turn [deg] tips the lever
    toward on, or for a knob turns it about up."""
    at, up, on = V(at), V(up).normalized(), V(on).normalized()
    right = up.cross(on).normalized()
    c, s = math.cos(math.radians(turn)), math.sin(math.radians(turn))
    if kind == F16C.KNOB:
        # a grey knob on its black skirt, ribbed, with the pointer bar across the top
        mark = on * c + right * s
        across = up.cross(mark).normalized()
        m.tube([at, at + up * 0.0019], [0.0082, 0.0077], "black", 20)
        m.tube([at + up * 0.0019, at + up * 0.0093, at + up * 0.0106], [0.0061, 0.0058, 0.0046], "duct", 20)
        knurls(m, at + up * 0.0056, up, 0.0060, 0.0067, "metal")
        m.box(at + up * 0.0122, (0.0038, 0.0035, 0.0122), "duct", across, up)
        m.box(at + up * 0.0141 + mark * 0.0014, (0.0011, 0.0005, 0.0090), "white", across, up)
        return
    way = (up * c + on * s).normalized()
    # the nut that holds a switch in its panel
    m.tube([at, at + up * 0.0016], [0.0059, 0.0056], "steel", 6)
    m.tube([at + up * 0.0016, at + up * 0.0035], [0.0040, 0.0032], "metal", 12)
    if kind == F16C.TOGGLE:
        ball_lever(m, at + up * 0.0029, way, 0.0145)
    elif kind == F16C.GUARD:
        # the lever inside its red guard, an open frame that is lifted with it
        ball_lever(m, at + up * 0.0029, way, 0.0130)
        for side in (-1, 1):
            low = at + right * side * 0.0061 + up * 0.0029
            m.prism([low - on * 0.0065 - right * 0.0010, low + on * 0.0065 - right * 0.0010,
                     low + on * 0.0065 + right * 0.0010, low - on * 0.0065 + right * 0.0010],
                    [low + way * 0.0173 - on * 0.0029 - right * 0.0010, low + way * 0.0173 + on * 0.0022 - right * 0.0010,
                     low + way * 0.0173 + on * 0.0022 + right * 0.0010, low + way * 0.0173 - on * 0.0029 + right * 0.0010],
                    "red")
        m.box(at + up * 0.0029 + way * 0.0184, (0.0144, 0.0022, 0.0068), "red", right, way)
    elif kind == F16C.HANDLE:
        # the landing gear handle: a short arm, and the knob in the shape of a wheel close over the panel
        knob = at + way * 0.036
        m.tube([at, at + way * 0.008], [0.016, 0.012], "black", 16)
        m.tube([at + way * 0.006, at + way * 0.022, knob], [0.0085, 0.0075, 0.0075], "duct", 12)
        m.tube([knob - right * 0.009, knob - right * 0.007, knob, knob + right * 0.007, knob + right * 0.009],
               [0.013, 0.018, 0.019, 0.018, 0.013], "red", 24)
        knurls(m, knob, right, 0.0186, 0.009, "red", 20)
        for side in (-1, 1):
            m.tube([knob + right * side * 0.009, knob + right * side * 0.0125], [0.0085, 0.0065], "white", 18)


def switch_turn(kind, state, positions):
    """As ISA_FC_Switches.Turn()."""
    if kind == F16C.KNOB:
        return (state - (positions - 1) * 0.5) * 50.0
    if kind == F16C.HANDLE:
        return 45.0 if state == 0 else -5.0
    return (state / (positions - 1.0) - 0.5) * 52.0


SWITCH_PARTS = (("Toggle", F16C.TOGGLE), ("Knob", F16C.KNOB), ("Handle", F16C.HANDLE), ("Guard", F16C.GUARD))


def standing_switches():
    """All of them in their places, for the previews."""
    m = Mesh("Switches")
    for control in F16C.CONTROLS:
        if control["kind"] != F16C.BUTTON:
            switch_part(m, control["kind"], control["at"], control["up"], control["on"],
                        switch_turn(control["kind"], control["start"], control["positions"]))
    return m


def build_all():
    body = Mesh("F16C")
    meshes = {name: Mesh(name, hinge) for _, name, hinge, _, _ in D.drawn()}
    fuselage(body)
    intake(body)
    nozzle(body)
    wings(body)
    flap_parts(meshes)
    tails(body, meshes)
    brake_parts(meshes)
    canopy(body)
    cockpit(body)
    throttle(meshes["Throttle"])
    for name, _, _, _ in D.PEDALS:
        pedal(meshes[name])
    gears(meshes)
    engine_parts(meshes)
    arresting_hook(meshes["Hook"])
    details(body)
    return body, meshes


# ---------------------------------------------------------------- to Blender
def turned(p):
    return (p.x, p.z, p.y)


def make_object(mesh_data, materials, name, place=None, rotate=None):
    """One Blender object. place and rotate stand the part where it belongs, for the previews."""
    verts, faces, uvs, mats, smooth = [], [], [], [], []
    index = {}
    for points, mat, face_uvs, soft in mesh_data.faces:
        ids = []
        for p in points:
            q = p
            if rotate:
                q = rotate(q)
            if place:
                q = q + place
            key = (round(q.x, 4), round(q.y, 4), round(q.z, 4))
            if key not in index:
                index[key] = len(verts)
                verts.append(turned(q))
            ids.append(index[key])
        # turning the axes mirrors the winding
        pairs = list(zip(ids, face_uvs))[::-1]
        clean = []
        for i, uv in pairs:
            if i not in [c[0] for c in clean]:
                clean.append((i, uv))
        if len(clean) < 3:
            continue
        faces.append([c[0] for c in clean])
        uvs.append([c[1] for c in clean])
        mats.append(mat)
        smooth.append(soft)
    me = bpy.data.meshes.new(name)
    me.from_pydata(verts, [], faces)
    used = []
    for m in mats:
        if m not in used:
            used.append(m)
    for m in used:
        me.materials.append(materials[m])
    layer = me.uv_layers.new(name="UVMap")
    for i, poly in enumerate(me.polygons):
        poly.material_index = used.index(mats[i])
        poly.use_smooth = smooth[i]
        for k, loop in enumerate(poly.loop_indices):
            layer.data[loop].uv = uvs[i][k]
    me.set_sharp_from_angle(angle=math.radians(38))
    obj = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(obj)
    return obj


def new_materials():
    out = {}
    for name, texture in ((SKIN, "F16C_Skin_BCR.png"), (SIDE, "F16C_Side_BCR.png"), (DETAIL, "F16C_Detail_BCR.png"),
                          (GLASS, None), (CANOPY_GOLD, None), (SCREEN, None)):
        mat = bpy.data.materials.new(name)
        mat.use_nodes = True
        bsdf = mat.node_tree.nodes["Principled BSDF"]
        bsdf.inputs["Roughness"].default_value = 0.55
        if name == SCREEN:
            # only a preview: a still of the render target the game draws into
            mock = os.environ.get("ISA_FC_SCREEN_MOCK")
            bsdf.inputs["Base Color"].default_value = (0, 0, 0, 1)
            if mock:
                node = mat.node_tree.nodes.new("ShaderNodeTexImage")
                node.image = bpy.data.images.load(mock)
                mat.node_tree.links.new(node.outputs["Color"], bsdf.inputs["Emission Color"])
                bsdf.inputs["Emission Strength"].default_value = 1.0
        elif texture:
            node = mat.node_tree.nodes.new("ShaderNodeTexImage")
            node.image = bpy.data.images.load(os.fspath(f16_path(os.path.join(D.FOLDER, "Data", texture))))
            node.image.alpha_mode = "NONE"
            mat.node_tree.links.new(node.outputs["Color"], bsdf.inputs["Base Color"])
            if name == DETAIL:
                rough = mat.node_tree.nodes.new("ShaderNodeTexImage")
                rough.image = bpy.data.images.load(os.fspath(f16_path(os.path.join(D.FOLDER, "Data", texture))), check_existing=False)
                rough.image.alpha_mode = "CHANNEL_PACKED"
                mat.node_tree.links.new(rough.outputs["Alpha"], bsdf.inputs["Roughness"])
                shine = mat.node_tree.nodes.new("ShaderNodeTexImage")
                shine.image = bpy.data.images.load(os.fspath(f16_path(os.path.join(D.FOLDER, "Data", "F16C_Detail_NMO.png"))))
                shine.image.alpha_mode = "CHANNEL_PACKED"
                shine.image.colorspace_settings.name = "Non-Color"
                split = mat.node_tree.nodes.new("ShaderNodeSeparateColor")
                mat.node_tree.links.new(shine.outputs["Color"], split.inputs["Color"])
                mat.node_tree.links.new(split.outputs["Blue"], bsdf.inputs["Metallic"])
        else:
            gold = name == CANOPY_GOLD
            bsdf.inputs["Base Color"].default_value = (1.0, 0.56, 0.07, 1) if gold else (0.75, 0.52, 0.14, 1)
            bsdf.inputs["Metallic"].default_value = 0.10 if gold else 0.0
            bsdf.inputs["Roughness"].default_value = 0.08 if gold else 0.04
            bsdf.inputs["Alpha"].default_value = 0.11 if gold else 0.08
            if gold:
                # the coating glows a little in the preview, whose sky has nothing warm to mirror
                bsdf.inputs["Emission Color"].default_value = (0.55, 0.30, 0.03, 1)
                bsdf.inputs["Emission Strength"].default_value = 0.03
                mat.use_backface_culling = True
            mat.surface_render_method = "BLENDED"
        out[name] = mat
    return out


def clear():
    for obj in list(bpy.data.objects):
        bpy.data.objects.remove(obj)
    for me in list(bpy.data.meshes):
        bpy.data.meshes.remove(me)


def export(mesh_data, materials, name):
    clear()
    obj = make_object(mesh_data, materials, "Body")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    path = f16_path(os.path.join(D.FOLDER, name + ".fbx"))
    path.parent.mkdir(parents=True, exist_ok=True)
    bpy.ops.export_scene.fbx(filepath=os.fspath(path), object_types={"MESH"}, add_leaf_bones=False,
                             bake_anim=False)
    used = [m.name for m in obj.data.materials]
    print("WROTE %s faces %d materials %s" % (name, len(obj.data.polygons), used))
    return used


# ---------------------------------------------------------------- import settings and prefabs
PLATFORMS = ("PC", "XBOX_ONE", "XBOX_SERIES", "PS4", "PS5", "HEADLESS")
MESH_COMMON = ("0877E7C4BB2B2C9A", "9D5B6207F7628CE2", "DD9F02115C764647", "53EC476BC921D99A", "F62AA8E7B8EA9D26",
               "3A5B3356978039E8")
MATERIALS = (SKIN, SIDE, DETAIL, GLASS, CANOPY_GOLD, SCREEN)


def guid(n):
    return "{6C2F1A7E9B4D%04X}" % n


def write(rel, text):
    path = f16_path(rel)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8", newline="\n") as handle:
        handle.write(text)


def settings(index, name, used, kind="GenericEntity"):
    """The xob.meta of one FBX and, for a moving part, its prefab."""
    base = D.GUID_BASE + index * 0x40
    rel = "%s/%s.xob" % (D.FOLDER, name)
    out = ["MetaFileClass {", ' Name "%s%s"' % (D.part_guid(index, D.XOB), rel), " Configurations {",
           "  FBXResourceClass PC {", "   MaterialAssigns {"]
    for i, material in enumerate(used):
        n = MATERIALS.index(material)
        out += ['    MaterialAssignClass "%s" {' % guid(base + 0x10 + i), '     SourceMaterial "%s"' % material,
                '     AssignedMaterial "%s%s/Data/%s.emat"' % (guid(0xEE43 if material == "ISA_FC_Exhaust" else 0xE840 + n), D.FOLDER, material), "    }"]
    out += ["   }", "   MeshParams {", "    MeshParam Body {", "    }", "   }"]
    for i, (platform, config) in enumerate(zip(PLATFORMS, MESH_COMMON)):
        if i > 0:
            out.append("  FBXResourceClass %s : PC {" % platform)
        out += ['   Common TXOCommonClass "%s" : "{%s}Configs/System/ResourceTypes/%s/MeshObjectCommon.conf" {' % (
            guid(base + 0x20 + i), config, platform), "   }", "  }"]
    write(rel + ".meta", "\n".join(out + [" }", "}", ""]))
    if index == 0:
        return
    prefab = "%s/ISA_FC_%s.et" % (D.PART_PREFABS, name)
    write(prefab, "\n".join([
        kind + " {", ' ID "6C2F1A7E9B4D%04X"' % (base + 0x30), " components {",
        '  MeshObject "%s" {' % guid(base + 0x31), '   Object "%s%s"' % (D.part_guid(index, D.XOB), rel), "  }",
        '  Hierarchy "%s" {' % guid(base + 0x32), "  }", " }", "}", ""]))
    meta = ["MetaFileClass {", ' Name "%s%s"' % (D.part_guid(index, D.PREFAB), prefab), " Configurations {"]
    for platform in PLATFORMS:
        meta += ["  EntityTemplateResourceClass %s%s {" % (platform, "" if platform == "PC" else " : PC"), "  }"]
    write(prefab + ".meta", "\n".join(meta + [" }", "}", ""]))


# ---------------------------------------------------------------- previews
def deflected(axis, degrees):
    """The rotation the script in game applies (ISA_FC_Parts), so that signs can be seen here."""
    k = V(axis).normalized()
    a = math.radians(degrees)

    def turn(v):
        return v * math.cos(a) + k.cross(v) * math.sin(a) + k * (k.dot(v) * (1 - math.cos(a)))

    return turn


def eased(share):
    share = min(1.0, max(0.0, share))
    return share * share * (3 - 2 * share)


def angle_of(drive, state):
    """As ISA_FC_Airframe: the doors open over the first fifth of the way down, then the legs travel."""
    value = drive.get("offset", 0)
    for key in ("pitch", "roll", "yaw", "throttle", "flaps", "airbrake", "aoa", "hook"):
        value += drive.get(key, 0) * state.get(key, 0)
    value = min(drive.get("max", 90), max(drive.get("min", -90), value))
    gear = state.get("gear", 1)
    value += drive.get("nozzle", 0) * state.get("nozzle", 0.9)
    cycled = eased(gear / 0.2) * (1 - eased((gear - 0.9) / 0.1))
    return (value + drive.get("retract", 0) * (1 - eased((gear - 0.2) / 0.8)) + drive.get("door", 0) * eased(gear / 0.2)
            + drive.get("cycle", 0) * cycled)


def stand(body, meshes, materials, state):
    clear()
    make_object(body, materials, "Body")
    posed = {}
    for _, name, hinge, axis, drive, around in D.placed():
        turn = deflected(axis, angle_of(drive, state))
        if around:
            turn = (lambda r, t: lambda v: r(t(v)))(deflected((0, 0, 1), around), turn)
        place = V(hinge)
        if "parent" in drive:
            above, at, from_hinge = posed[drive["parent"]]
            place = at + above(V(hinge) - from_hinge)
            turn = (lambda p, c: lambda v: p(c(v)))(above, turn)
        posed[name] = (turn, place, V(hinge))
        if drive.get("gear") and state.get("gear", 1) <= 0.3:
            continue
        if drive.get("stowed") and state.get("gear", 1) >= 0.02:
            continue
        make_object(meshes[name], materials, name, place, turn)


def parked(meshes):
    """The moving parts as they stand on the ground, gear down, in one mesh: for the editor and the placing preview."""
    out = Mesh("Parked")
    state = {"gear": 1, "throttle": 0.2, "flaps": 0}
    posed = {}
    for _, name, hinge, axis, drive, around in D.placed():
        turn = deflected(axis, angle_of(drive, state))
        if around:
            turn = (lambda r, t: lambda v: r(t(v)))(deflected((0, 0, 1), around), turn)
        place = V(hinge)
        if "parent" in drive:
            above, at, from_hinge = posed[drive["parent"]]
            place = at + above(V(hinge) - from_hinge)
            turn = (lambda p, c: lambda v: p(c(v)))(above, turn)
        posed[name] = (turn, place, V(hinge))
        if drive.get("stowed"):
            continue
        for points, mat, uvs, smooth in meshes[name].faces:
            out.face([turn(p) + place for p in points], mat, uvs, smooth)
    return out


def export_parked(meshes, materials):
    used = export(parked(meshes), materials, "F16C_Parked")
    settings(D.PARKED, "F16C_Parked", used, "ISA_FC_ParkedParts")


def lights(scene):
    world = bpy.data.worlds.new("sky")
    world.use_nodes = True
    back = world.node_tree.nodes["Background"]
    back.inputs["Color"].default_value = (0.42, 0.55, 0.72, 1)
    back.inputs["Strength"].default_value = 0.85
    scene.world = world
    nodes, links = world.node_tree.nodes, world.node_tree.links
    grey = nodes.new("ShaderNodeBackground")
    grey.inputs["Color"].default_value = (0.55, 0.55, 0.55, 1)
    grey.inputs["Strength"].default_value = 0.85
    path = nodes.new("ShaderNodeLightPath")
    mix = nodes.new("ShaderNodeMixShader")
    links.new(path.outputs["Is Camera Ray"], mix.inputs["Fac"])
    links.new(grey.outputs["Background"], mix.inputs[1])
    links.new(back.outputs["Background"], mix.inputs[2])
    links.new(mix.outputs["Shader"], nodes["World Output"].inputs["Surface"])
    for direction, strength in (((-0.5, -0.4, -1.0), 2.6), ((0.8, -0.2, -0.35), 1.0), ((-0.2, 0.9, 0.5), 0.7)):
        lamp = bpy.data.lights.new("sun", "SUN")
        lamp.energy = strength
        lamp.angle = 0.2
        obj = bpy.data.objects.new("sun", lamp)
        obj.rotation_euler = V(direction).to_track_quat("-Z", "Y").to_euler()
        scene.collection.objects.link(obj)


def shot(path, eye, target, size=(1800, 1100), ortho=None, lens=70, clip=0.03):
    scene = bpy.context.scene
    camera = bpy.data.objects.new("camera", bpy.data.cameras.new("camera"))
    scene.collection.objects.link(camera)
    a, b = V(turned(V(eye))), V(turned(V(target)))
    camera.location = a
    camera.rotation_euler = (b - a).to_track_quat("-Z", "Y").to_euler()
    camera.data.clip_start = clip
    if ortho:
        camera.data.type = "ORTHO"
        camera.data.ortho_scale = ortho
    else:
        camera.data.lens = lens
    scene.camera = camera
    scene.render.engine = "BLENDER_EEVEE"
    scene.eevee.taa_render_samples = int(os.environ.get("ISA_FC_SAMPLES", scene.eevee.taa_render_samples))
    scene.eevee.use_raytracing = True
    scene.eevee.fast_gi_method = "GLOBAL_ILLUMINATION"
    scene.view_settings.view_transform = "Standard"
    scene.render.resolution_x, scene.render.resolution_y = size
    scene.render.filepath = path
    bpy.ops.render.render(write_still=True)
    bpy.data.objects.remove(camera)


LOADOUT = (("1", "AIM-120C"), ("2", "AIM-9M"), ("4", "Tank370"), ("5", "Tank300"), ("6", "Tank370"), ("8", "AIM-9M"),
           ("9", "AIM-120C"))


def hang(materials):
    """The stores of an ordinary air patrol on their stations."""
    tanks = build_tanks()
    for station, store in LOADOUT:
        at = V(D.STATIONS[station])
        if store in tanks:
            make_object(tanks[store], materials, store + station, at)
            continue
        before = set(bpy.data.objects)
        folder = os.path.join(ROOT, "Assets", "Weapons", "Ammo", store)
        bpy.ops.import_scene.fbx(filepath=os.path.join(folder, store + ".fbx"))
        mat = bpy.data.materials.new(store)
        mat.use_nodes = True
        node = mat.node_tree.nodes.new("ShaderNodeTexImage")
        node.image = bpy.data.images.load(os.path.join(folder, "Data", store + "_BCR.png"))
        node.image.alpha_mode = "NONE"
        mat.node_tree.links.new(node.outputs["Color"], mat.node_tree.nodes["Principled BSDF"].inputs["Base Color"])
        for obj in set(bpy.data.objects) - before:
            obj.location = turned(at)
            obj.data.materials.clear()
            obj.data.materials.append(mat)


def previews(body, meshes, materials, out):
    stand(body, meshes, materials, {"gear": 1, "throttle": 0.2, "flaps": 0})
    lights(bpy.context.scene)
    make_object(standing_switches(), materials, "Switches")
    if os.environ.get("ISA_FC_SCREEN_MOCK"):
        make_object(screens(), materials, "Screens")
    shot(os.path.join(out, "f16_side_bare.png"), (60, 2.4, 0.9), (0, 2.4, 0.9), (1764, 690), ortho=16.66)
    shot(os.path.join(out, "f16_eye.png"), D.EYE, (0, D.EYE[1] - 0.50, D.EYE[2] + 1.0), (1920, 1200), lens=15)
    shot(os.path.join(out, "f16_pit.png"), (0, 3.06, 3.82), (0, 2.47, 4.80), (1920, 1090), lens=22)
    shot(os.path.join(out, "f16_hudview.png"), D.EYE, (0, 2.62, 4.87), (1920, 1090), lens=22)
    shot(os.path.join(out, "f16_hudside.png"), (-0.95, 2.80, 4.80), (0.0, 2.74, 4.80), (1400, 1000), lens=50)
    shot(os.path.join(out, "f16_panel.png"), (0, 2.93, 4.10), (0, 2.44, 4.86), (1920, 1090), lens=34)
    shot(os.path.join(out, "f16_con_left.png"), (0.12, 3.02, 3.95), (-0.31, 2.17, 4.30), (1600, 1100), lens=28)
    shot(os.path.join(out, "f16_con_right.png"), (-0.12, 3.02, 3.95), (0.31, 2.17, 4.35), (1600, 1100), lens=28)
    shot(os.path.join(out, "f16_cmp_panel.png"), (-0.34, 2.93, 4.20), (0.0, 2.38, 4.84), (1760, 1150), lens=34)
    shot(os.path.join(out, "f16_cmp_icp.png"), (-0.06, 2.88, 4.12), (0.0, 2.44, 4.84), (1760, 1150), lens=32)
    shot(os.path.join(out, "f16_cmp_left.png"), (0.16, 2.94, 3.84), (-0.33, 2.16, 4.20), (2000, 1125), lens=34)
    shot(os.path.join(out, "f16_ref.png"), (-0.16, 2.93, 3.97), (0.01, 2.38, 4.80), (1766, 1150), lens=34)
    shot(os.path.join(out, "f16_ref_wide.png"), (-0.14, 3.04, 3.78), (0.01, 2.22, 4.66), (1766, 1150), lens=26)
    shot(os.path.join(out, "f16_dcs.png"), (-0.533, 2.953, 3.636), (-0.104, 2.443, 4.753), (1767, 1151), lens=58, clip=0.62)
    shot(os.path.join(out, "f16_seat.png"), (-1.25, 4.05, 3.05), (0.02, 2.2, 4.45), (1600, 1200), lens=38)
    shot(os.path.join(out, "f16_nose.png"), (-5.2, 3.7, 9.2), (0, 2.1, 3.4), lens=60)
    hang(materials)
    shot(os.path.join(out, "f16_side.png"), (60, 2.4, 0.9), (0, 2.4, 0.9), (1764, 690), ortho=16.66)
    shot(os.path.join(out, "f16_front.png"), (-12.5, 1.9, 17.5), (0, 2.25, 0.9), (1600, 900), lens=62)
    shot(os.path.join(out, "f16_front_right.png"), (11.5, 2.5, 19), (0, 2.3, 0.8), (1500, 1000), lens=76)
    shot(os.path.join(out, "f16_high.png"), (7.0, 6.0, 20), (0, 2.1, 0.4), (1500, 1000), lens=72)
    shot(os.path.join(out, "f16_top.png"), (0, 40, 0.75), (0, 0, 0.7501), (1100, 1800), ortho=16.4)
    shot(os.path.join(out, "f16_below.png"), (11, -6.0, 12), (0, 1.7, 0.2), lens=70)
    stand(body, meshes, materials, {"gear": 0, "airbrake": 1, "pitch": 0.6, "roll": 0.7, "yaw": 0.7, "aoa": 15,
                                    "throttle": 1})
    shot(os.path.join(out, "f16_rear.png"), (9, 6.5, -17), (0, 2.1, -1.0), lens=75)
    # the seat, with the canopy's glass taken off so that nothing veils it
    stand(body, meshes, materials, {"gear": 1})
    for item in bpy.context.scene.collection.objects:
        if item.type != "MESH":
            continue
        veil = [i for i, mat in enumerate(item.data.materials) if mat and ("Canopy" in mat.name or "Glass" in mat.name)]
        mesh = bmesh.new()
        mesh.from_mesh(item.data)
        bmesh.ops.delete(mesh, geom=[f for f in mesh.faces if f.material_index in veil], context="FACES")
        mesh.to_mesh(item.data)
        mesh.free()
    shot(os.path.join(out, "f16_harness.png"), (-0.52, 3.30, 5.10), (0.0, 2.38, 4.16), (1200, 1500), lens=40)
    shot(os.path.join(out, "f16_lap.png"), (0, 3.10, 3.98), (0, 2.12, 4.52), (1500, 1100), lens=28)
    shot(os.path.join(out, "f16_consoles.png"), (0, 4.45, 3.86), (0, 2.12, 4.14), (1500, 1200), lens=44)
    shot(os.path.join(out, "f16_lookback.png"), (-0.07, 2.90, 4.17), (-0.34, 2.12, 3.90), (1500, 1100), lens=22)


def main():
    args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    bpy.ops.wm.read_factory_settings(use_empty=True)
    materials = new_materials()
    body, meshes = build_all()
    for index, name, _, _, _ in D.drawn():
        settings(index, "F16C_" + name, export(meshes[name], materials, "F16C_" + name))
    for number, (name, mesh) in enumerate(build_tanks().items()):
        index = len(D.PARTS) + 1 + number
        settings(index, "F16C_" + name, export(mesh, materials, "F16C_" + name))
    settings(len(D.PARTS) + 3, "F16C_Screens", export(screens(), materials, "F16C_Screens"))
    for number, (name, kind) in enumerate(SWITCH_PARTS):
        part = Mesh(name)
        switch_part(part, kind)
        settings(len(D.PARTS) + 4 + number, "F16C_" + name, export(part, materials, "F16C_" + name))
    settings(0, "F16C", export(body, materials, "F16C"))
    export_parked(meshes, materials)
    if args:
        os.makedirs(args[0], exist_ok=True)
        previews(body, meshes, materials, args[0])


if __name__ == "__main__":
    main()
