"""Builds the AN/PEQ-1 SOFLAM laser designator in Blender and bakes its textures. Run gen_soflam.py first.

    blender -b --factory-startup -P tools/gen_soflam_model.py [-- <folder for preview pictures> [quick]]

Shaped after photographs, not drawings: +x its right, +y forward (the windows), +z up. In front, from its left: the round
cover, the finned heat sink, the window of the laser, the day sight, the box of the battery. At the back: the controls
on the left, the eyepiece on the right.

Colour with roughness in alpha (4096) and normal, metalness and ambient occlusion (2048) are baked with Cycles, so that
dirt sits in the corners and paint is worn off the edges.
"""
import contextlib
import json
import math
import os
import random
import sys

import bmesh
import bpy
import numpy as np
from mathutils import Matrix, Vector

MOD = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FOLDER = os.path.join(MOD, "Assets", "Items", "SOFLAM")
PLACES = json.load(open(os.path.join(MOD, "tools", "soflam_labels.json"), encoding="utf-8"))
BOX = ((-0.159, -0.130, -0.094), (0.161, 0.139, 0.078))     # the collider
LABEL_SCALE = 3.0                                            # how much more of the texture a label gets
EYE_UP = math.radians(32.0)                                  # the eyepiece above the level

verts, faces, kinds, smooths, label_uvs, owners = [], [], [], [], [], []
# the parts that move: pivot of each, in the axes of this script (z up). Those of gen_soflam.py
DRUM = 0.0163                                   # from the axis of a code drum to the middle of a figure
PIVOTS = {"Knob": Vector((-0.1375, -0.112, 0.012)), "Wheel": Vector((-0.118, -0.112 + DRUM - 0.003, 0.0082)),
          "Return": Vector((0.074, -0.092, -0.0305)), "Light": Vector((0.100, -0.092, -0.0315)),
          "Fire": Vector((0.106, -0.038, 0.047))}
building = [None]
random.seed(472)


# ---------------------------------------------------------------- building blocks
@contextlib.contextmanager
def moving(name):
    """What is built inside belongs to the moving part."""
    building[0] = name
    yield
    building[0] = None


def aside(name):
    """Where a part waits while the textures are baked: alone, so that nothing shades the sides that come round."""
    return Vector((0, 0, 1.0 + 0.2 * list(PIVOTS).index(name)))


def take(bm, kind, smooth):
    """The faces of a closed piece, its normals turned outward, into the one mesh."""
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.verts.ensure_lookup_table()
    bm.verts.index_update()
    base = len(verts)
    verts.extend(v.co.copy() for v in bm.verts)
    for f in bm.faces:
        faces.append([base + v.index for v in f.verts])
        kinds.append(kind)
        smooths.append(smooth)
        label_uvs.append(None)
        owners.append(building[0])
    bm.free()


def solid(loop0, loop1, kind, bevel=0.0, smooth=False):
    """Between two loops with the same number of corners, closed at both ends."""
    bm = bmesh.new()
    a = [bm.verts.new(p) for p in loop0]
    b = [bm.verts.new(p) for p in loop1]
    bm.faces.new(a)
    bm.faces.new(b)
    for i in range(len(a)):
        j = (i + 1) % len(a)
        bm.faces.new((a[i], a[j], b[j], b[i]))
    if bevel > 0:
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
        bmesh.ops.bevel(bm, geom=list(bm.edges), offset=bevel, segments=2 if bevel > 0.002 else 1, profile=0.5, affect="EDGES", clamp_overlap=True)
        smooth = True
    take(bm, kind, smooth)


def box(x0, x1, y0, y1, z0, z1, kind="paint", bevel=0.0012):
    low = [Vector((x0, y0, z0)), Vector((x1, y0, z0)), Vector((x1, y1, z0)), Vector((x0, y1, z0))]
    solid(low, [Vector((p.x, p.y, z1)) for p in low], kind, min(bevel, (x1 - x0) * 0.3, (y1 - y0) * 0.3, (z1 - z0) * 0.3))


def frame_of(axis):
    axis = Vector(axis).normalized()
    side = axis.orthogonal().normalized()
    return axis, side, axis.cross(side)


def ring(centre, side, other, radius, count, ridges=0.0):
    out = []
    for i in range(count):
        a = 2 * math.pi * i / count
        r = radius * (1 - ridges * (i % 2))
        out.append(centre + (side * math.cos(a) + other * math.sin(a)) * r)
    return out


def cyl(at, axis, radius, high, kind, count=24, top=None, bevel=0.0006, ridges=0.0):
    """A cylinder or cone standing on `at` along `axis`. ridges: knurled round the side."""
    axis, side, other = frame_of(axis)
    at = Vector(at)
    top = radius if top is None else top
    if ridges:
        solid(ring(at, side, other, radius, count, ridges), ring(at + axis * high, side, other, top, count, ridges), kind)
        return
    bm = bmesh.new()
    a = [bm.verts.new(p) for p in ring(at, side, other, radius, count)]
    b = [bm.verts.new(p) for p in ring(at + axis * high, side, other, top, count)]
    caps = [bm.faces.new(a), bm.faces.new(b)]
    for i in range(count):
        j = (i + 1) % count
        bm.faces.new((a[i], a[j], b[j], b[i])).smooth = True
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    if bevel > 0:
        rims = [e for f in caps for e in f.edges]
        bmesh.ops.bevel(bm, geom=rims, offset=min(bevel, high * 0.3, radius * 0.3), segments=1, profile=0.5, affect="EDGES")
    take(bm, kind, True)


def lathe(at, axis, profile, kind, count=32):
    """A hollow shape of revolution: profile of (along, radius), closed back on itself."""
    axis, side, other = frame_of(axis)
    at = Vector(at)
    bm = bmesh.new()
    rings = [[bm.verts.new(p) for p in ring(at + axis * d, side, other, r, count)] for d, r in profile]
    for k in range(len(rings)):
        a, b = rings[k], rings[(k + 1) % len(rings)]
        for i in range(count):
            j = (i + 1) % count
            bm.faces.new((a[i], a[j], b[j], b[i]))
    take(bm, kind, True)


def rod(start, end, radius, kind, count=8):
    start, end = Vector(start), Vector(end)
    cyl(start, end - start, radius, (end - start).length, kind, count, bevel=0.0004)


def screw(at, normal, radius=0.0036, kind="steel", cross=True):
    """A pan head with its washer and the cross in it."""
    normal, side, other = frame_of(normal)
    at = Vector(at)
    cyl(at - normal * 0.0004, normal, radius * 1.35, 0.0012, "black", 10, bevel=0)
    cyl(at, normal, radius, 0.0026, kind, 12, radius * 0.82)
    turn = random.uniform(0, math.pi / 2)
    if not cross:
        cyl(at + normal * 0.0026, normal, radius * 0.46, 0.0003, "black", 6, bevel=0)
        return
    for angle in (turn, turn + math.pi / 2):
        u = side * math.cos(angle) + other * math.sin(angle)
        v = normal.cross(u)
        loop = [at + normal * 0.0024 + u * (a * radius * 0.72) + v * (b * radius * 0.13) for a, b in
                ((-1, -1), (1, -1), (1, 1), (-1, 1))]
        solid(loop, [p + normal * 0.0005 for p in loop], "black")


def label(name, centre, normal, up):
    """A printed plate lying on a face."""
    u0, v0, u1, v1, wide, high = PLACES[name]
    normal, up = Vector(normal).normalized(), Vector(up).normalized()
    right = up.cross(normal)
    c = Vector(centre) + normal * 0.0006
    corners = [c - right * wide / 2 - up * high / 2, c + right * wide / 2 - up * high / 2,
               c + right * wide / 2 + up * high / 2, c - right * wide / 2 + up * high / 2]
    base = len(verts)
    verts.extend(corners)
    faces.append([base, base + 1, base + 2, base + 3])
    kinds.append("label")
    smooths.append(False)
    label_uvs.append([(u0, v0), (u1, v0), (u1, v1), (u0, v1)])
    owners.append(building[0])


# ---------------------------------------------------------------- the device
def control_box():
    """Left: the housing with the round cover in front and the controls at the back."""
    box(-0.150, -0.079, -0.112, 0.092, -0.046, 0.050, bevel=0.006)
    # the rounded lid on the outer side, with its screws
    box(-0.1525, -0.149, -0.104, 0.084, -0.040, 0.044, bevel=0.0016)
    for k in range(7):
        screw((-0.144, -0.095 + k * 0.029, 0.050), (0, 0, 1), 0.0024, cross=False)
    for y in (-0.096, -0.040, 0.020, 0.076):
        screw((-0.1525, y, 0.036), (-1, 0, 0), 0.0026)
        screw((-0.1525, y, -0.032), (-1, 0, 0), 0.0026)
    label("plate_top", (-0.112, 0.036, 0.050), (0, 0, 1), (-1, 0, 0))
    box(-0.1385, -0.0855, 0.018, 0.054, 0.0498, 0.0501, "black", 0)

    # ---- the front: the round cover on its bolted ring
    at = Vector((-0.115, 0.092, 0.001))
    cyl(at, (0, 1, 0), 0.036, 0.008, "paint", 48, bevel=0.0015)
    cyl(at + Vector((0, 0.008, 0)), (0, 1, 0), 0.031, 0.010, "paint", 48, 0.029, 0.0018)
    cyl(at + Vector((0, 0.018, 0)), (0, 1, 0), 0.021, 0.006, "paint", 48, bevel=0.0015)
    for k in range(4):
        a = math.radians(45 + 90 * k)
        screw(at + Vector((math.cos(a) * 0.0335, 0.008, math.sin(a) * 0.0335)), (0, 1, 0), 0.0026)

    # ---- the back: the controls
    face = -0.112
    n = (0, -1, 0)
    label("controls", (-0.115, face, 0.036), n, (0, 0, 1))
    # the OFF / RANGE / MARK knob
    knob = Vector((-0.1375, face, 0.012))
    cyl(knob, n, 0.0105, 0.003, "aluminium")
    with moving("Knob"):
        cyl(knob + Vector((0, -0.003, 0)), n, 0.0085, 0.009, "black", 32, 0.0075)
        box(knob.x - 0.0028, knob.x + 0.0028, face - 0.018, face - 0.011, knob.z - 0.010, knob.z + 0.010, "black", 0.0012)
        box(knob.x - 0.0006, knob.x + 0.0006, face - 0.0183, face - 0.018, knob.z + 0.002, knob.z + 0.0095, "white", 0)
    # three thumbwheels of the code, with a screw above and a toggle below each
    for x in (-0.118, -0.104, -0.090):
        screw((x, face, 0.0235), n, 0.0030)
        # the window of the drum
        for x0, x1, z0, z1 in ((-0.0063, -0.0050, -0.0015, 0.0179), (0.0050, 0.0063, -0.0015, 0.0179),
                               (-0.0050, 0.0050, 0.0150, 0.0179), (-0.0050, 0.0050, -0.0015, 0.0014)):
            box(x + x0, x + x1, face - 0.0035, face, z0, z1, "black", 0.0004)
        for z in (0.0196, -0.0034):
            cyl((x - 0.004, face - 0.001, z), (1, 0, 0), 0.0021, 0.008, "black", 14, ridges=0.18)
        pivot = Vector((x, face, -0.0125))
        cyl(pivot, n, 0.0040, 0.0028, "steel", 6)
        rod(pivot, pivot + Vector((0, -0.011, 0.0035)), 0.0015, "steel")
        cyl(pivot + Vector((0, -0.010, 0.0032)), (0, -1, 0.32), 0.0027, 0.0045, "black", 16, 0.0021)
        screw((x, face, -0.0205), n, 0.0028)
    # one drum with the figures 1 to 8 round it: the same model serves all three
    with moving("Wheel"):
        pivot = PIVOTS["Wheel"]
        corner = DRUM / math.cos(math.radians(22.5))
        loop = []
        for k in range(8):
            a = math.radians(22.5 + 45 * k)
            loop.append(pivot + Vector((-0.0048, -math.cos(a) * corner, math.sin(a) * corner)))
        solid(loop, [p + Vector((0.0096, 0, 0)) for p in loop], "black")
        for k in range(8):
            a = math.radians(45 * k)
            out = Vector((0, -math.cos(a), math.sin(a)))
            label("d%d" % (k + 1), pivot + out * DRUM, out, (0, math.sin(a), math.cos(a)))
    label("override", (-0.104, face, -0.0285), n, (0, 0, 1))
    # the push button and a jack under it
    cyl((-0.100, face, -0.0375), n, 0.0055, 0.0030, "paint")
    cyl((-0.100, face - 0.003, -0.0375), n, 0.0033, 0.0035, "black", bevel=0.0012)
    lathe((-0.086, face, -0.036), n, [(0, 0.0068), (0.0035, 0.0068), (0.0035, 0.0036), (0, 0.0036)], "black")
    cyl((-0.086, face, -0.036), n, 0.0036, 0.0006, "black", bevel=0)
    # two capped connectors with their tethers
    for (x, z, r) in ((-0.1365, -0.0125, 0.0092), (-0.1310, -0.0345, 0.0118)):
        c = Vector((x, face, z))
        cyl(c, n, r * 1.08, 0.004, "black")
        cyl(c + Vector((0, -0.004, 0)), n, r, 0.007, "black", 44, ridges=0.07)
        cyl(c + Vector((0, -0.011, 0)), n, r * 0.86, 0.004, "black", bevel=0.0012)
        pin = c + Vector((r * 0.15, -0.016, -r * 0.35))
        rod(c + Vector((0, -0.015, 0)), pin, 0.0012, "steel")
        rod(pin, pin + Vector((0.006, 0.0, -0.007)), 0.0011, "steel")
        lathe(pin + Vector((0.0075, 0, -0.0088)), n, [(0, 0.0028), (0.0014, 0.0028), (0.0014, 0.0015), (0, 0.0015)], "steel", 16)


def heat_sink():
    """The deep fins between the two housings."""
    box(-0.080, -0.036, -0.104, 0.086, -0.040, 0.030, "aluminium", 0.001)
    for x in (-0.0775, -0.0610, -0.0450):
        loop = [Vector((x, y, z)) for y, z in ((-0.110, -0.040), (-0.104, -0.047), (0.084, -0.047), (0.092, -0.038),
                                               (0.092, 0.046), (0.084, 0.055), (-0.102, 0.055), (-0.110, 0.047))]
        solid(loop, [p + Vector((0.0050, 0, 0)) for p in loop], "aluminium", 0.0010)
    # the cross ribs in the two gaps
    for x0, x1 in ((-0.0725, -0.0610), (-0.0560, -0.0450)):
        y = -0.096
        while y < 0.078:
            box(x0, x1, y, y + 0.0032, 0.030, 0.045, "black", 0.0006)
            y += 0.0098
    for x in (-0.0750, -0.0585, -0.0425):
        for y in (-0.110, 0.092):
            screw((x, y, 0.040), (0, 1 if y > 0 else -1, 0), 0.0022, cross=False)
    for y in (-0.080, -0.020, 0.040):
        rod((-0.074, y, -0.044), (-0.042, y, -0.044), 0.0032, "steel")


def centre_housing():
    """The window of the laser, the plates, the bolted flange against the fins."""
    box(-0.036, 0.040, -0.108, 0.111, -0.050, 0.052, bevel=0.0050)
    # the flange and its bolts
    box(-0.041, -0.031, -0.110, 0.090, 0.044, 0.0545, "black", 0.0012)
    for k in range(8):
        screw((-0.036, -0.100 + k * 0.0262, 0.0545), (0, 0, 1), 0.0030, "steel", False)
    for z in (-0.034, 0.000, 0.034):
        screw((-0.032, -0.108, z), (0, -1, 0), 0.0032, "steel", False)
    box(-0.038, -0.027, -0.1095, -0.106, -0.042, 0.046, "black", 0.001)

    label("caution", (0.005, -0.048, 0.052), (0, 0, 1), (0, 1, 0))
    for x in (-0.0275, 0.0375):
        for y in (-0.070, -0.026):
            screw((x, y, 0.052), (0, 0, 1), 0.0013, "aluminium")
    label("danger", (0.004, 0.078, 0.052), (0, 0, 1), (0, 1, 0))
    label("plate_back", (0.001, -0.108, 0.010), (0, -1, 0), (0, 0, 1))
    lathe((-0.017, -0.108, -0.033), (0, -1, 0), [(0, 0.0075), (0.004, 0.0075), (0.004, 0.0042), (0, 0.0042)], "black")
    cyl((-0.017, -0.108, -0.033), (0, -1, 0), 0.0042, 0.0006, "black", bevel=0)
    # the raised seam of the top cover
    for y in (-0.092, 0.036):
        box(-0.030, 0.036, y, y + 0.002, 0.0515, 0.0530, "paint", 0.0006)


def window(x, z, front, outer, deep, glass):
    """A lens barrel standing out of the front: stepped tube, dark inside, coated glass set deep."""
    at = Vector((x, front, z))
    lathe(at, (0, 1, 0), [(0, outer), (deep * 0.55, outer), (deep * 0.62, outer - 0.0025), (deep, outer - 0.0025),
                          (deep, outer - 0.0065), (0, outer - 0.0065)], "paint")
    lathe(at, (0, 1, 0), [(deep - 0.001, outer - 0.0034), (deep + 0.003, outer - 0.0034), (deep + 0.003, outer - 0.0062),
                          (deep - 0.001, outer - 0.0062)], "black")
    # baffle rings and the glass, slightly domed
    for k in range(3):
        d = deep * (0.35 + 0.2 * k)
        lathe(at, (0, 1, 0), [(d, outer - 0.0064), (d + 0.0016, outer - 0.0064), (d + 0.0008, outer - 0.0095)], "black")
    r = outer - 0.0066
    cyl(at + Vector((0, 0.0012, 0)), (0, 1, 0), r, 0.0015, glass, 48, r * 0.97, 0)
    cyl(at + Vector((0, 0.0027, 0)), (0, 1, 0), r * 0.97, 0.0025, glass, 48, r * 0.55, 0)


def sight_housing():
    """Right: the day sight in front, the eyepiece at the back, the rail and the firing button on top. At the back the
    lower part with its panel is a step; above it the face lies further in, and the eyepiece comes out of that."""
    side = [Vector((0.040, y, z)) for y, z in ((-0.092, -0.046), (0.092, -0.046), (0.092, 0.040), (-0.060, 0.040),
                                               (-0.067, 0.034), (-0.069, -0.007), (-0.092, -0.013))]
    solid(side, [p + Vector((0.078, 0, 0)) for p in side], "paint", 0.0035)
    # the raised shoulder against the centre housing
    loop = [Vector((0.038, y, z)) for y, z in ((-0.034, 0.039), (0.084, 0.039), (0.084, 0.047), (-0.018, 0.047))]
    solid(loop, [p + Vector((0.020, 0, 0)) for p in loop], "paint", 0.0015)
    # the edge strip down the outer side of the back
    box(0.1165, 0.1205, -0.090, -0.042, -0.044, -0.014, "paint", 0.001)
    for z in (-0.039, -0.019):
        screw((0.1205, -0.080, z), (1, 0, 0), 0.0018, cross=False)

    window(0.002, -0.002, 0.111, 0.036, 0.020, "glass_laser")
    cyl((0.002, 0.1095, -0.002), (0, 1, 0), 0.042, 0.005, "paint", 48, bevel=0.0018)
    window(0.076, -0.002, 0.092, 0.029, 0.022, "glass_day")
    cyl((0.076, 0.0905, -0.002), (0, 1, 0), 0.0325, 0.004, "paint", 48, bevel=0.0012)
    for x, z in ((0.047, 0.033), (0.047, -0.037), (0.109, 0.033), (0.109, -0.038)):
        screw((x, 0.092, z), (0, 1, 0), 0.0030, cross=False)
    for x, z in ((-0.030, -0.043), (0.033, -0.043), (0.034, 0.043)):
        screw((x, 0.111, z), (0, 1, 0), 0.0030, cross=False)

    # ---- the toothed rail
    box(0.066, 0.090, -0.020, 0.082, 0.040, 0.047, bevel=0.0012)
    y = -0.018
    while y < 0.072:
        loop = [Vector((0.067, y + a, z)) for a, z in ((0.0, 0.047), (0.0125, 0.047), (0.0105, 0.0535), (0.002, 0.0535))]
        solid(loop, [p + Vector((0.022, 0, 0)) for p in loop], "paint", 0.0007)
        y += 0.0178
    for y in (-0.012, 0.030, 0.076):
        screw((0.095, y, 0.040), (0, 0, 1), 0.0022, cross=False)

    # ---- the firing button in its collar
    at = Vector((0.106, -0.038, 0.040))
    cyl(at, (0, 0, 1), 0.0082, 0.004, "black", 36, ridges=0.05)
    cyl(at + Vector((0, 0, 0.004)), (0, 0, 1), 0.0058, 0.003, "steel", 6)
    with moving("Fire"):
        cyl(at + Vector((0, 0, 0.007)), (0, 0, 1), 0.0040, 0.008, "red", 32, bevel=0.0022)
    label("fire", (0.087, -0.038, 0.040), (0, 0, 1), (0, 1, 0))

    # ---- the eyepiece: a collar, three fat folds of rubber, the wide cup with its thin lip, the lens deep inside
    eye = Vector((0.084, -0.062, 0.016))
    back = (0, -math.cos(EYE_UP), math.sin(EYE_UP))     # it looks back and up
    out = Vector(back)
    cyl(eye, back, 0.0235, 0.0045, "black", 48, bevel=0.0012)
    profile = [(0.003, 0.0245), (0.008, 0.0245)]
    for k in range(3):
        d = 0.008 + k * 0.0092
        profile += [(d + 0.0012, 0.0272), (d + 0.0030, 0.0290), (d + 0.0058, 0.0290), (d + 0.0074, 0.0272),
                    (d + 0.0082, 0.0236)]
    profile += [(0.038, 0.0252), (0.044, 0.0288), (0.050, 0.0338), (0.0545, 0.0368), (0.0570, 0.0366), (0.0578, 0.0350),
                (0.0565, 0.0334), (0.052, 0.0310), (0.044, 0.0245), (0.036, 0.0196), (0.022, 0.0182), (0.020, 0.0150),
                (0.003, 0.0145)]
    lathe(eye, back, [(d * 0.92, r * 0.87) for d, r in profile], "rubber", 56)
    lathe(eye, back, [(0.004, 0.0131), (0.016, 0.0131), (0.016, 0.0112), (0.004, 0.0112)], "black", 40)
    cyl(eye + out * 0.0075, back, 0.0116, 0.0016, "glass_day", 40, bevel=0)

    # ---- the panel on the step under it
    face = -0.092
    label("sight", (0.082, face, -0.0295), back, (0, 0, 1))
    knob = Vector((0.074, face, -0.0305))
    cyl(knob, back, 0.0065, 0.003, "steel", 6)
    with moving("Return"):
        cyl(knob + Vector((0, -0.003, 0)), back, 0.0052, 0.009, "black", 40, ridges=0.12)
        cyl(knob + Vector((0, -0.012, 0)), back, 0.0030, 0.0015, "steel")
        box(knob.x - 0.0006, knob.x + 0.0006, face - 0.0138, face - 0.0134, knob.z + 0.0004, knob.z + 0.0030, "white", 0)
    cyl((0.100, face, -0.0315), back, 0.0050, 0.0025, "black")
    with moving("Light"):
        cyl((0.100, face - 0.0025, -0.0315), back, 0.0033, 0.004, "rubber", bevel=0.0016)
        box(0.0996, 0.1004, face - 0.0068, face - 0.0064, -0.0310, -0.0288, "white", 0)
    screw((0.065, face, -0.0415), back, 0.0030)
    for x in (0.079, 0.107):
        screw((x, face, -0.042), back, 0.0015)


def battery_box():
    """On the right in front. It does not reach to the back."""
    box(0.116, 0.156, -0.036, 0.092, -0.045, 0.041, bevel=0.0060)
    # the lid with its seam, latch and screws
    box(0.154, 0.1585, -0.028, 0.084, -0.038, 0.034, bevel=0.0016)
    for y in (-0.020, 0.074):
        for z in (-0.030, 0.026):
            screw((0.1585, y, z), (1, 0, 0), 0.0028)
    box(0.1575, 0.1605, 0.012, 0.042, -0.012, 0.004, "black", 0.001)
    rod((0.1595, 0.014, -0.004), (0.1595, 0.040, -0.004), 0.0022, "steel")
    label("serial", (0.136, 0.056, 0.041), (0, 0, 1), (0, 1, 0))
    for x, y in ((0.123, -0.028), (0.149, -0.028), (0.123, 0.084), (0.149, 0.084), (0.136, 0.010)):
        screw((x, y, 0.041), (0, 0, 1), 0.0028, cross=False)
    for x, z in ((0.123, 0.032), (0.149, -0.036)):
        screw((x, 0.092, z), (0, 1, 0), 0.0028, cross=False)


def underside():
    box(-0.040, 0.046, -0.060, 0.046, -0.058, -0.049, "black", 0.0015)
    box(-0.026, 0.032, -0.042, 0.028, -0.063, -0.057, "aluminium", 0.0012)
    cyl((0.003, -0.007, -0.063), (0, 0, -1), 0.009, 0.002, "steel")
    for x in (-0.033, 0.039):
        for y in (-0.052, 0.038):
            screw((x, y, -0.058), (0, 0, -1), 0.0026)
    # lugs for the carrying strap
    for x, way, y in ((-0.1525, -1, -0.085), (0.1585, 1, -0.006)):
        box(min(x, x + way * 0.002), max(x, x + way * 0.002), y - 0.009, y + 0.009, 0.004, 0.022, "black", 0.0006)
        rod((x + way * 0.004, y - 0.007, 0.013), (x + way * 0.004, y + 0.007, 0.013), 0.0018, "steel")


def caps():
    """The covers of the two windows hanging from their straps."""
    for x, front, r in ((0.002, 0.119, 0.034), (0.076, 0.098, 0.028)):
        top = Vector((x, front - 0.006, -r - 0.006))
        screw(top + Vector((0, 0.002, 0.004)), (0, 1, 0), 0.0028)
        loop = [top + Vector((a, 0, 0)) for a in (-0.0045, 0.0045)]
        low = Vector((x, front + 0.010, -r - 0.019))
        solid([loop[0], loop[1], loop[1] + Vector((0, 0.0016, 0)), loop[0] + Vector((0, 0.0016, 0))],
              [low + Vector(v) for v in ((-0.0045, 0, 0), (0.0045, 0, 0), (0.0045, 0.0016, 0), (-0.0045, 0.0016, 0))],
              "rubber", 0.0004)
        # the cap, hanging flat, its rim and the dish inside it; no lower than the collider
        r *= 0.62
        c = Vector((x, front + 0.007, low.z - r * 0.92))
        lathe(c, (0, 1, 0), [(0, r), (0.0075, r), (0.0075, r * 0.84), (0.003, r * 0.80), (0.003, 0.004), (0, 0.004)],
              "rubber", 48)
        cyl(c + Vector((0, 0.0006, 0)), (0, 1, 0), 0.0045, 0.0022, "rubber", 20)


# ---------------------------------------------------------------- the look of each kind of surface
KINDS = {   # colour (sRGB), roughness, metalness, wear: colour under the edge, how much
    "paint": ((92, 96, 66), 0.62, 0.0, (150, 148, 136), 0.85),
    "black": ((28, 29, 30), 0.48, 0.15, (120, 118, 112), 0.70),
    "rubber": ((26, 26, 27), 0.72, 0.0, (60, 60, 60), 0.35),
    "aluminium": ((132, 134, 134), 0.42, 0.85, (196, 196, 192), 0.60),
    "steel": ((158, 156, 150), 0.34, 1.0, (210, 208, 200), 0.50),
    "red": ((176, 24, 18), 0.35, 0.0, (214, 120, 100), 0.45),
    "white": ((200, 200, 192), 0.55, 0.0, (160, 160, 150), 0.30),
    "glass_day": ((16, 30, 44), 0.04, 0.35, (16, 30, 44), 0.0),
    "glass_laser": ((46, 10, 18), 0.04, 0.35, (46, 10, 18), 0.0),
    "label": (None, 0.45, 0.0, (170, 160, 140), 0.45),
}


def linear(c):
    return tuple(((v / 255.0) / 12.92 if v / 255.0 <= 0.04045 else (((v / 255.0) + 0.055) / 1.055) ** 2.4) for v in c)


class Shader:
    def __init__(self, name):
        colour, rough, metal, worn, wear = KINDS[name]
        mat = bpy.data.materials.new(name)
        mat.use_nodes = True
        self.mat = mat
        self.tree = mat.node_tree
        self.tree.nodes.clear()
        new = self.tree.nodes.new
        link = self.tree.links.new
        self.out = new("ShaderNodeOutputMaterial")

        coords = new("ShaderNodeTexCoord")

        def noise(scale, detail=6.0, stretch=(1, 1, 1)):
            mapping = new("ShaderNodeMapping")
            mapping.inputs["Scale"].default_value = stretch
            link(coords.outputs["Object"], mapping.inputs["Vector"])
            n = new("ShaderNodeTexNoise")
            n.inputs["Scale"].default_value = scale
            n.inputs["Detail"].default_value = detail
            link(mapping.outputs["Vector"], n.inputs["Vector"])
            return n.outputs["Fac"]

        def remap(value, low, high, to0=0.0, to1=1.0):
            r = new("ShaderNodeMapRange")
            r.inputs["From Min"].default_value = low
            r.inputs["From Max"].default_value = high
            r.inputs["To Min"].default_value = to0
            r.inputs["To Max"].default_value = to1
            link(value, r.inputs["Value"])
            return r.outputs["Result"]

        def math_node(op, a, b):
            m = new("ShaderNodeMath")
            m.operation = op
            for socket, value in zip(m.inputs, (a, b)):
                if isinstance(value, (int, float)):
                    socket.default_value = value
                else:
                    link(value, socket)
            return m.outputs[0]

        def mix(a, b, factor):
            m = new("ShaderNodeMix")
            m.data_type = "RGBA"
            for socket, value in ((m.inputs[6], a), (m.inputs[7], b)):
                if isinstance(value, tuple):
                    socket.default_value = linear(value) + (1.0,)
                else:
                    link(value, socket)
            if isinstance(factor, (int, float)):
                m.inputs[0].default_value = factor
            else:
                link(factor, m.inputs[0])
            return m.outputs[2]

        if name == "label":
            image = new("ShaderNodeTexImage")
            image.image = bpy.data.images.load(os.path.join(MOD, "tools", "soflam_labels.png"), check_existing=True)
            image.extension = "EXTEND"
            uv = new("ShaderNodeUVMap")
            uv.uv_map = "label"
            link(uv.outputs["UV"], image.inputs["Vector"])
            base = image.outputs["Color"]
        else:
            rgb = new("ShaderNodeRGB")
            rgb.outputs[0].default_value = linear(colour) + (1.0,)
            base = rgb.outputs[0]

        # broad fading, fine grain of the paint
        if not name.startswith("glass"):
            lighter = new("ShaderNodeHueSaturation")
            link(base, lighter.inputs["Color"])
            shade = math_node("ADD", remap(noise(38.0), 0.3, 0.7, -0.16, 0.16), remap(noise(900.0, 2.0), 0.3, 0.7, -0.09, 0.09))
            link(math_node("ADD", shade, 1.0), lighter.inputs["Value"])
            base = lighter.outputs["Color"]

        # dirt where little light gets in
        ao = new("ShaderNodeAmbientOcclusion")
        ao.samples = 16
        ao.inputs["Distance"].default_value = 0.010
        grime = math_node("MULTIPLY", remap(ao.outputs["AO"], 0.35, 0.95, 1.0, 0.0), remap(noise(150.0), 0.35, 0.65, 0.3, 1.0))
        dusty = math_node("MAXIMUM", grime, remap(noise(23.0, 8.0), 0.60, 0.80, 0.0, 0.35))
        if not name.startswith("glass"):
            base = mix(base, (62, 52, 36), math_node("MULTIPLY", dusty, 0.75))

        # edges: where the rounded normal leaves the true one
        bevel = new("ShaderNodeBevel")
        bevel.samples = 8
        bevel.inputs["Radius"].default_value = 0.0013
        geometry = new("ShaderNodeNewGeometry")
        dot = new("ShaderNodeVectorMath")
        dot.operation = "DOT_PRODUCT"
        link(bevel.outputs["Normal"], dot.inputs[0])
        link(geometry.outputs["True Normal"], dot.inputs[1])
        edge = remap(dot.outputs["Value"], 0.985, 0.90, 0.0, 1.0)
        chips = remap(noise(260.0, 10.0), 0.47, 0.60)
        scratches = math_node("MULTIPLY", remap(noise(55.0, 12.0, (1.0, 9.0, 6.0)), 0.66, 0.70), remap(noise(30.0), 0.5, 0.65))
        worn_here = math_node("MULTIPLY", math_node("MAXIMUM", math_node("MULTIPLY", edge, chips), scratches), wear)
        if name == "label":
            worn_here = math_node("MULTIPLY", scratches, wear)
        self.colour = mix(base, worn, worn_here) if wear else base

        r = math_node("ADD", remap(noise(70.0), 0.35, 0.65, -0.10, 0.10), rough)
        if name.startswith("glass"):
            r = math_node("ADD", remap(noise(200.0), 0.55, 0.75, 0.0, 0.08), rough)
        r = math_node("ADD", r, math_node("MULTIPLY", dusty, 0.22))
        self.rough = math_node("SUBTRACT", r, math_node("MULTIPLY", worn_here, 0.18))
        self.metal = math_node("MAXIMUM", math_node("MULTIPLY", worn_here, 0.0 if name in ("label", "white", "rubber", "red") else 0.9), metal)

        grain = new("ShaderNodeBump")
        grain.inputs["Strength"].default_value = 0.35 if name in ("paint", "rubber") else 0.12
        grain.inputs["Distance"].default_value = 0.00025
        height = math_node("SUBTRACT", noise(1300.0 if name == "paint" else 800.0, 2.0), math_node("MULTIPLY", worn_here, 1.5))
        link(height, grain.inputs["Height"])
        link(bevel.outputs["Normal"], grain.inputs["Normal"])
        if name.startswith("glass") or name == "label":
            grain.inputs["Strength"].default_value = 0.0

        self.emission = new("ShaderNodeEmission")
        self.principled = new("ShaderNodeBsdfPrincipled")
        link(grain.outputs["Normal"], self.principled.inputs["Normal"])
        self.target = new("ShaderNodeTexImage")

    def pass_for(self, what, image):
        link = self.tree.links.new
        if what == "normal" or what == "ao":
            link(self.principled.outputs[0], self.out.inputs["Surface"])
        else:
            for old in list(self.emission.inputs["Color"].links):
                self.tree.links.remove(old)
            link({"colour": self.colour, "rough": self.rough, "metal": self.metal}[what], self.emission.inputs["Color"])
            link(self.emission.outputs[0], self.out.inputs["Surface"])
        self.target.image = image
        for node in self.tree.nodes:
            node.select = False
        self.target.select = True
        self.tree.nodes.active = self.target


# ---------------------------------------------------------------- mesh, unwrap, bake
def make_object():
    names = list(KINDS)
    mesh = bpy.data.meshes.new("Body")
    mesh.from_pydata(verts, [], faces)
    mesh.update()
    atlas = mesh.uv_layers.new(name="UVMap")
    printed = mesh.uv_layers.new(name="label")
    for polygon in mesh.polygons:
        polygon.material_index = names.index(kinds[polygon.index])
        polygon.use_smooth = smooths[polygon.index]
        uvs = label_uvs[polygon.index]
        if uvs:
            for k, loop in enumerate(polygon.loop_indices):
                mesh.uv_layers["label"].data[loop].uv = uvs[k]
    mesh.set_sharp_from_angle(angle=math.radians(35))
    shaders = [Shader(name) for name in names]
    for shader in shaders:
        mesh.materials.append(shader.mat)
    obj = bpy.data.objects.new("Body", mesh)
    bpy.context.scene.collection.objects.link(obj)

    bpy.context.view_layer.objects.active = obj
    obj.select_set(True)
    mesh.uv_layers.active = mesh.uv_layers["UVMap"]
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.smart_project(angle_limit=math.radians(66), island_margin=0.0, area_weight=0.0, scale_to_bounds=False)
    bpy.ops.object.mode_set(mode="OBJECT")
    # the labels are given more of the texture than their size would
    data = mesh.uv_layers["UVMap"].data
    for polygon in mesh.polygons:
        if label_uvs[polygon.index]:
            middle = sum((data[i].uv for i in polygon.loop_indices), Vector((0, 0))) / len(polygon.loop_indices)
            for i in polygon.loop_indices:
                data[i].uv = middle + (data[i].uv - middle) * LABEL_SCALE
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.select_all(action="SELECT")
    bpy.ops.uv.pack_islands(rotate=True, margin=0.0016, margin_method="FRACTION")
    bpy.ops.object.mode_set(mode="OBJECT")
    return obj, shaders


def bake(shaders, what, size, samples):
    image = bpy.data.images.new("bake_" + what, size, size, alpha=True)
    if what != "colour":
        image.colorspace_settings.name = "Non-Color"
    for shader in shaders:
        shader.pass_for(what, image)
    scene = bpy.context.scene
    scene.cycles.samples = samples
    kind = {"colour": "EMIT", "rough": "EMIT", "metal": "EMIT", "normal": "NORMAL", "ao": "AO"}[what]
    if what == "normal":
        # the engine reads green downward
        scene.render.bake.normal_g = "NEG_Y"
    bpy.ops.object.bake(type=kind, margin=max(2, size // 512), use_clear=True)
    out = np.empty(size * size * 4, dtype=np.float32)
    image.pixels.foreach_get(out)
    print("BAKED", what, flush=True)
    return out.reshape(size, size, 4)


def save(array, name):
    size = array.shape[0]
    image = bpy.data.images.new(name, size, size, alpha=True)
    image.colorspace_settings.name = "Non-Color"
    image.alpha_mode = "CHANNEL_PACKED"
    image.pixels.foreach_set(np.ascontiguousarray(np.clip(array, 0, 1), dtype=np.float32).ravel())
    image.filepath_raw = os.path.join(FOLDER, "Data", name + ".png")
    image.file_format = "PNG"
    image.save()


def main():
    rest = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    preview = rest[0] if rest else None
    quick = "quick" in rest
    bpy.ops.wm.read_factory_settings(use_empty=True)
    for part in (control_box, heat_sink, centre_housing, sight_housing, battery_box, underside, caps):
        part()
    for name in PIVOTS:
        for index in {i for face, owner in zip(faces, owners) if owner == name for i in face}:
            verts[index] = verts[index] + aside(name)
    obj, shaders = make_object()

    scene = bpy.context.scene
    scene.render.engine = "CYCLES"
    scene.cycles.device = "CPU"
    scene.world = bpy.data.worlds.new("World")
    scene.world.light_settings.distance = 0.03
    large, small = (1024, 1024) if quick else (4096, 2048)
    colour = bake(shaders, "colour", large, 4 if quick else 8)
    rough = bake(shaders, "rough", large, 4)
    metal = bake(shaders, "metal", small, 4)
    normal = bake(shaders, "normal", small, 4 if quick else 12)
    ao = bake(shaders, "ao", small, 8 if quick else 64)

    colour[:, :, 3] = rough[:, :, 0]
    save(colour, "SOFLAM_BCR")
    packed = np.empty((small, small, 4), dtype=np.float32)
    packed[:, :, 0] = normal[:, :, 0]
    packed[:, :, 1] = normal[:, :, 1]
    packed[:, :, 2] = metal[:, :, 0]
    packed[:, :, 3] = ao[:, :, 0]
    save(packed, "SOFLAM_NMO")

    # one material, one set of places on the texture
    mesh = obj.data
    mesh.uv_layers.remove(mesh.uv_layers["label"])
    mesh.materials.clear()
    final = bpy.data.materials.new("ISA_FC_SOFLAM")
    mesh.materials.append(final)
    for polygon in mesh.polygons:
        polygon.material_index = 0

    def piece(name, tag):
        """The faces of one part as an object of its own, its pivot at the origin."""
        copy = mesh.copy()
        bm = bmesh.new()
        bm.from_mesh(copy)
        bm.faces.ensure_lookup_table()
        bmesh.ops.delete(bm, geom=[f for i, f in enumerate(bm.faces) if owners[i] != tag], context="FACES")
        if tag:
            for v in bm.verts:
                v.co -= aside(tag) + PIVOTS[tag]
        bm.to_mesh(copy)
        bm.free()
        copy.name = name
        made = bpy.data.objects.new(name, copy)
        scene.collection.objects.link(made)
        return made

    os.makedirs(FOLDER, exist_ok=True)

    def export(objects, name):
        bpy.ops.object.select_all(action="DESELECT")
        for one in objects:
            one.select_set(True)
        bpy.ops.export_scene.fbx(filepath=os.path.join(FOLDER, name + ".fbx"), object_types={"MESH"}, use_selection=True,
                                 add_leaf_bones=False, bake_anim=False)

    obj.name = "Baked"
    moved = {}
    for name in PIVOTS:
        moved[name] = piece("Body", name)
        export([moved[name]], "SOFLAM_" + name)
        moved[name].name = name
        moved[name].hide_render = True
    body = piece("Body", None)
    body.name = "Body"
    bpy.data.objects.remove(obj)

    low, high = Vector(BOX[0]), Vector(BOX[1])
    shell = bpy.data.meshes.new("UBX_Body")
    hull = bmesh.new()
    bmesh.ops.create_cube(hull, size=1.0)
    for v in hull.verts:
        v.co = Vector([(low[i] + high[i]) / 2 + v.co[i] * (high[i] - low[i]) for i in range(3)])
    hull.to_mesh(shell)
    hull.free()
    collider = bpy.data.objects.new("UBX_Body", shell)
    scene.collection.objects.link(collider)
    export([body, collider], "SOFLAM")
    bpy.data.objects.remove(collider)

    # for the pictures: the parts back in their places, set to 688, MARK and FIRST
    def place(name, at, axis, degrees):
        shown = bpy.data.objects.new(name + "_shown", moved[name].data)
        scene.collection.objects.link(shown)
        shown.matrix_world = Matrix.Translation(at) @ Matrix.Rotation(math.radians(degrees), 4, axis)

    place("Knob", PIVOTS["Knob"], "Y", 50)
    for k, figure in enumerate((6, 8, 8)):
        place("Wheel", PIVOTS["Wheel"] + Vector((0.014 * k, 0, 0)), "X", 45 * (figure - 1))
    place("Return", PIVOTS["Return"], "Y", -45)
    place("Light", PIVOTS["Light"], "Y", 0)
    place("Fire", PIVOTS["Fire"], "Y", 0)
    mesh = body.data
    lo = [min(v.co[i] for v in mesh.vertices) for i in range(3)]
    hi = [max(v.co[i] for v in mesh.vertices) for i in range(3)]
    print("WROTE SOFLAM triangles %d x %.3f..%.3f y %.3f..%.3f z %.3f..%.3f" % (
        sum(len(p.vertices) - 2 for p in mesh.polygons), lo[0], hi[0], lo[1], hi[1], lo[2], hi[2]))
    if preview:
        pictures(final, preview, quick)


def pictures(material, out, quick):
    """Lit renders of the baked textures, to be looked at."""
    material.use_nodes = True
    tree = material.node_tree
    shader = tree.nodes.get("Principled BSDF")

    def texture(name, colour):
        node = tree.nodes.new("ShaderNodeTexImage")
        node.image = bpy.data.images.load(os.path.join(FOLDER, "Data", name + ".png"))
        node.image.alpha_mode = "CHANNEL_PACKED"
        if not colour:
            node.image.colorspace_settings.name = "Non-Color"
        return node

    bcr, nmo = texture("SOFLAM_BCR", True), texture("SOFLAM_NMO", False)
    tree.links.new(bcr.outputs["Color"], shader.inputs["Base Color"])
    tree.links.new(bcr.outputs["Alpha"], shader.inputs["Roughness"])
    split = tree.nodes.new("ShaderNodeSeparateColor")
    tree.links.new(nmo.outputs["Color"], split.inputs["Color"])
    tree.links.new(split.outputs["Blue"], shader.inputs["Metallic"])
    flip = tree.nodes.new("ShaderNodeMath")
    flip.operation = "SUBTRACT"
    flip.inputs[0].default_value = 1.0
    tree.links.new(split.outputs["Green"], flip.inputs[1])
    join = tree.nodes.new("ShaderNodeCombineColor")
    tree.links.new(split.outputs["Red"], join.inputs["Red"])
    tree.links.new(flip.outputs[0], join.inputs["Green"])
    join.inputs["Blue"].default_value = 1.0
    bumps = tree.nodes.new("ShaderNodeNormalMap")
    tree.links.new(join.outputs["Color"], bumps.inputs["Color"])
    tree.links.new(bumps.outputs["Normal"], shader.inputs["Normal"])

    scene = bpy.context.scene
    scene.cycles.samples = 24 if quick else 96
    scene.cycles.use_denoising = True
    scene.world.use_nodes = True
    back = scene.world.node_tree.nodes["Background"]
    back.inputs["Color"].default_value = (0.55, 0.57, 0.60, 1)
    back.inputs["Strength"].default_value = 0.75
    for direction, strength in (((-0.4, 0.5, -0.75), 2.6), ((0.8, -0.4, -0.4), 1.4), ((-0.2, -0.9, -0.3), 0.8)):
        lamp = bpy.data.lights.new("sun", "SUN")
        lamp.energy = strength
        lamp.angle = 0.3
        beam = bpy.data.objects.new("sun", lamp)
        beam.rotation_euler = Vector(direction).to_track_quat("-Z", "Y").to_euler()
        scene.collection.objects.link(beam)
    camera = bpy.data.objects.new("Camera", bpy.data.cameras.new("Camera"))
    camera.data.lens = 105
    scene.collection.objects.link(camera)
    scene.camera = camera
    scene.view_settings.view_transform = "Standard"
    scene.render.resolution_x, scene.render.resolution_y = (1000, 640) if quick else (1920, 1200)
    for name, where in (("back", Vector((-0.45, -1.0, 0.62))), ("front", Vector((0.50, 1.0, 0.55))), ("eye", Vector((1.0, -0.75, 0.45))),
                        ("top", Vector((0.05, -0.35, 1.0)))):
        camera.location = where.normalized() * 1.28
        camera.rotation_euler = (-where).to_track_quat("-Z", "Y").to_euler()
        scene.render.filepath = os.path.join(out, "SOFLAM_%s.png" % name)
        bpy.ops.render.render(write_still=True)


main()
