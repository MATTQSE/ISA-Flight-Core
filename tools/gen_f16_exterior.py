"""The F-16C's outside from the user's F-16.blend (the free model "F-16 Fighting Falcon Fighter Jet" with bones and
empties added), with the cockpit of gen_f16_model.py inside it.

    python -I tools/gen_f16_exterior.py -- <F-16.blend> <its textures folder> [preview folder]

What it writes, over the files of the same names, so the ids already imported stay:
  F16C.fbx                 the airframe of the model and its canopy, with the cockpit built by gen_f16_model
  F16C_StabL/R, FlaperonL/R, LefL/R, Rudder.fbx   the blend's own objects of those surfaces, about their bones
  F16C_NoseGear, MainGearL/R, MainWheelL/R, NoseWheel.fbx   the legs and wheels, folding about their pivots
  F16C_NoseDoor, MainDoors (left), MainDoorR.fbx            the doors, opening while the gear travels
  F16C_Gear.fbx            what stays in the wells: drawn while the gear is out
  F16C_Rail.fbx            one launcher rail cut from F-16-rails, drawn under a wing while an air to air missile is on it
  F16C_Pylon.fbx           the pylon of stations 3, 4, 6 and 7, drawn while a bomb, tank or rack is on it
  F16C_Parked.fbx
  Data/F16C_Ext_BCR.png, F16C_Ext_NMO.png and ISA_FC_F16Ext.emat
The throttle, pedals, tanks, screens and switches stay as gen_f16_model.py made them.

The blend is metres with the nose on +Y; placed by f16_data.ext_place so that its head-up display stands where the
cockpit's does. The hinges, stations and muzzle are its bones and empties, written out in f16_data.py.
"""
import math
import os
import sys

import bpy  # noqa: I001  (bpy before bmesh)
import bmesh
from mathutils import Quaternion, Vector

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import f16_data as D  # noqa: E402
import gen_f16_model as G  # noqa: E402
import gen_f16_cockpit as C  # noqa: E402
import gen_exhaust  # noqa: E402

V = Vector
ROOT = G.ROOT
EXT = "ISA_FC_F16Ext"
SEAL = "ISA_FC_F16Seal"
SURFACES = [(name,) + D.EXTERIOR[name] for name in ("StabL", "StabR", "FlaperonL", "FlaperonR", "LefL", "LefR",
                                                     "Rudder") + tuple(D.EXT_GEAR) + tuple(D.EXT_NOZZLE) + tuple(D.EXT_ENGINE) + tuple(D.EXT_CANOPY)]
GEAR = D.EXT_PARTS[0]


def place(co):
    return V(D.ext_place(co.x, co.y, co.z))


# ---------------------------------------------------------------- reading the model
DROP = ("F-16-cockpit", "F-16-hud", "F-16-instrGlass", "F-16-landingOnLight", "Joystick", "Seat")
# the blend's own cockpit, in every piece: the FlightGear cockpit stands in its place
DROP_PREFIX = ("F-16-cockpit.",)
GLASS = ("Canopy_Glass_F", "Canopy_Glass_B", "F-16-canopy")
RAIL_FROM = D.EXT_EMPTIES["8"]
# the petals of the nozzle on top, and the strip 15 degrees round, turned back to the top
NOZZLE = {"F-16-airframe.002": "PetalFlap", "F-16-airframe.004": "PetalFlap", "F-16-airframe.003": "PetalSeal"}      # the rail kept is the one under this hard point


# the wheels and doors by the vertex groups of the blend
WHEEL_GROUPS = {"Main_gear_L": "MainWheelL", "Main_gear_R": "MainWheelR", "front_gear": "NoseWheel",
                "Front_gear": "NoseWheel", "Main_gear_door_L": "MainDoors", "Main_gear_door_R": "MainDoorR",
                "Nose_gear_door": "NoseDoor"}


def gear_part(obj, low, high):
    """Which part of the gear a piece of F-16-landingOn rides on, by its groups and where it is (blend frame):
    the wheels; the nose leg's pieces reach below its trunnion; the main legs' reach out to the struts. What hangs
    near the belly (actuators, fittings in the wells) stays: part Gear."""
    groups = {g.name for g in obj.vertex_groups}
    for group, part in WHEEL_GROUPS.items():
        if group in groups:
            return part
    if groups:
        return "Gear"
    if (low.y + high.y) * 0.5 > 3.0:
        if high.z + D.EXT_LIFT < D.EXT_GEAR["NoseGear"][0][1] - .58:
            return "NoseFork"
        return "NoseGear" if low.z < -0.95 else "Gear"
    if high.x > 0.6 or low.x < -0.6:
        return "MainGearR" if low.x + high.x > 0 else "MainGearL"
    return "Gear"


def kind(obj, low, high):
    """What an object of the blend is: a part's name, Gear, Rails, Body or None (left out)."""
    name = obj.name
    if name in DROP or name.startswith(DROP_PREFIX):
        return None
    if name in D.EXT_OBJECTS:
        return D.EXT_OBJECTS[name]
    if name.startswith("F-16-landingOn"):
        return gear_part(obj, low, high)
    if name.startswith("F-16-landingOff"):
        return None         # the same doors as the moving ones, shut
    if name.startswith("F-16-rails"):
        return "Rails"
    if name in NOZZLE:
        return NOZZLE[name]
    if name.startswith("F-16-airframe.") and name[14:].isdigit() and int(name[14:]) >= 2:
        return None         # the other petals: the ring hangs copies of the ones above
    return "Body"


# the cockpit's tub, where the blend's own inner walls give way to the FlightGear cockpit's
TUB = {"z": (3.55, 5.6), "y": (1.9, 3.2), "x": 0.12}


# under the canopy, along the FlightGear cockpit, nothing of the blend's airframe stays: sills, coaming, walls
UNDER_CANOPY = {"z": (3.6, 5.8), "y": 1.7}
CANOPY = []                     # BVH of the canopy (glass and frame), in the aircraft's frame
# the sills' inner faces (facing the centre line) at the cockpit's sides: the FlightGear cockpit has its own
SILL = {"x": 0.63, "y": 2.15, "n": 0}
MODIFIED = "ISA_FC_Modified"    # what save_f16_blend.py puts back in the blend: never read


def ours(obj):
    return any(c.name == MODIFIED for c in obj.users_collection)


def canopy_tree(path):
    from mathutils.bvhtree import BVHTree
    verts, polys = [], []
    for obj in bpy.data.objects:
        if ours(obj) or obj.type != "MESH" or not (obj.name in GLASS or obj.name.startswith("Canopy")):
            continue
        me = obj.data.copy()
        me.transform(obj.matrix_world)
        for poly in me.polygons:
            polys.append([len(verts) + i for i in range(len(poly.vertices))])
            verts.extend(place(me.vertices[i].co) for i in poly.vertices)
    CANOPY[:] = [BVHTree.FromPolygons(verts, polys)]


def inner_walls(bm, sill_only=False):
    """Faces of the cockpit's tub with the skin still beyond them, outward: the blend's own inner walls; and all
    that lies under the canopy beside the FlightGear cockpit."""
    from mathutils.bvhtree import BVHTree
    tree = BVHTree.FromBMesh(bm)
    bm.normal_update()
    out = []
    for f in bm.faces:
        c = f.calc_center_median()
        if (not sill_only and CANOPY and UNDER_CANOPY["z"][0] < c.z < UNDER_CANOPY["z"][1] and c.y > UNDER_CANOPY["y"]
                and CANOPY[0].ray_cast(c + V((0, 0.002, 0)), V((0, 1, 0)), 2.0)[0] is not None):
            out.append(f)
            continue
        if (abs(c.x) < SILL["x"] and c.y > SILL["y"] and UNDER_CANOPY["z"][0] < c.z < UNDER_CANOPY["z"][1]
                and f.normal.x * (1.0 if c.x > 0 else -1.0) > 0.2):     # the frame is a mirror: bm's normals point the other way
            out.append(f)
            SILL["n"] += 1
            continue
        if sill_only:
            continue
        if not (TUB["z"][0] < c.z < TUB["z"][1] and TUB["y"][0] < c.y < TUB["y"][1] and abs(c.x) > TUB["x"]):
            continue
        way = V((1.0 if c.x > 0 else -1.0, 0.0, 0.0))
        hit, _, index, _ = tree.ray_cast(c + way * 0.003, way, 0.4)
        if hit is not None and index != f.index:
            out.append(f)
    return out


def hard_points():
    """Writes D.EMPTIES_FILE: where every hard point's empty is, and how far it leans outboard about the fore and aft
    line (a turn of the empty about the blend's y) for the stores to hang square to it."""
    import json
    import math
    out = {}
    for obj in bpy.data.objects:
        name = D.EMPTY_NAMES.get(obj.name)
        if ours(obj) or obj.type != "EMPTY" or not name:
            continue
        m = obj.matrix_world
        at = m.translation
        down = -(m.to_3x3() @ V((0, 0, 1))).normalized()
        side = -1 if at.x < 0 else 1
        cant = 0.0 if name in ("1", "9") else math.degrees(math.atan2(down.x * side, -down.z))
        out[name] = {"at": [round(v, 4) for v in D.ext_place(at.x, at.y, at.z)], "cant": round(cant, 2)}
    with open(D.EMPTIES_FILE, "w", encoding="utf-8") as f:
        json.dump(out, f, indent=1, sort_keys=True)
    print("EMPTIES", out)


def read(path):
    """{object name: (kind, [(points, uvs, smooth)])} in the aircraft's frame."""
    bpy.ops.wm.open_mainfile(filepath=path)
    canopy_tree(path)
    hard_points()
    out = {}
    for obj in bpy.data.objects:
        if ours(obj) or obj.type != "MESH":
            continue
        # as it stands, without the bones bending it
        me = obj.data.copy()
        me.transform(obj.matrix_world)
        low = V([min(v.co[i] for v in me.vertices) for i in range(3)])
        high = V([max(v.co[i] for v in me.vertices) for i in range(3)])
        what = kind(obj, low, high)
        if not what:
            continue
        bm = bmesh.new()
        bm.from_mesh(me)
        for v in bm.verts:
            v.co = place(v.co)
        if what == "Body" and obj.name not in GLASS and not obj.name.startswith("Canopy"):
            walls = inner_walls(bm, not obj.name.startswith("F-16-airframe"))
            if walls:
                print("WALLS", obj.name, len(walls), "sill", SILL["n"])
                bmesh.ops.delete(bm, geom=walls, context="FACES")
        if what == "PetalSeal":
            centre = V((0, D.NOZZLE_CENTRE, 0))
            for v in bm.verts:
                d = v.co - centre
                v.co = centre + V(D.turn((d.x, d.y, d.z), (0, 0, 1), -D.EXT_NOZZLE["PetalSeal"][2]["phase"]))
        if what == "Rails":
            # one rail: the pieces about the hard point it hangs from, moved so that the hard point is its origin
            keep = [f for f in bm.faces if abs(f.calc_center_median().x - RAIL_FROM[0]) < 0.2]
            bmesh.ops.delete(bm, geom=[f for f in bm.faces if f not in keep], context="FACES")
            for v in bm.verts:
                v.co -= V(RAIL_FROM)
        uv = bm.loops.layers.uv.active
        faces = []
        for f in bm.faces:
            points = [V(loop.vert.co) for loop in f.loops][::-1]   # the frame is a mirror: the winding turns
            uvs = [tuple(loop[uv].uv) if uv else (0.0, 0.0) for loop in f.loops][::-1]
            faces.append((points, uvs, f.smooth))
        bm.free()
        out[obj.name] = (what, faces)
    return out


# ---------------------------------------------------------------- the skin's textures
def textures(folder):
    from PIL import Image
    base = Image.open(os.path.join(folder, "BaseColor.png")).convert("RGB")
    rough = Image.open(os.path.join(folder, "Metallic-Roughness@channels=G.png")).convert("L")
    metal = Image.open(os.path.join(folder, "Metallic-Roughness@channels=B.png")).convert("L")
    normal = Image.open(os.path.join(folder, "Normal.png")).convert("RGB")
    r, g, b = normal.split()
    g = g.point(lambda v: 255 - v)                                  # the engine reads the green the other way
    ao = Image.new("L", base.size, 255)
    import gen_f16_assets as A
    bcr = A.save_texture("F16C_Ext_BCR", Image.merge("RGBA", base.split() + (rough,)), 0xE80B, A.COLOUR_MAP)
    nmo = A.save_texture("F16C_Ext_NMO", Image.merge("RGBA", (r, g, metal, ao)), 0xE80C, A.NORMAL_MAP)
    rel = "%s/Data/%s.emat" % (D.FOLDER, EXT)
    G.write(rel, 'MatPBRBasic {\n BCRMap "%s"\n NMOMap "%s"\n}\n' % (bcr, nmo))
    G.write(rel + ".meta", A.plain_meta(G.guid(0xE846), rel, "EMATResourceClass"))
    rel = "%s/Data/%s.emat" % (D.FOLDER, SEAL)
    G.write(rel, "MatPBRBasic {\n Color 0.012 0.012 0.013 1\n RoughnessScale 0.65\n MetalnessScale 0\n}\n")
    G.write(rel + ".meta", A.plain_meta(G.guid(0xE84A), rel, "EMATResourceClass"))


def ext_material():
    mat = bpy.data.materials.new(EXT)
    mat.use_nodes = True
    bsdf = mat.node_tree.nodes["Principled BSDF"]
    node = mat.node_tree.nodes.new("ShaderNodeTexImage")
    node.image = bpy.data.images.load(os.fspath(G.f16_path(os.path.join(D.FOLDER, "Data", "F16C_Ext_BCR.png"))))
    node.image.alpha_mode = "CHANNEL_PACKED"
    mat.node_tree.links.new(node.outputs["Color"], bsdf.inputs["Base Color"])
    mat.node_tree.links.new(node.outputs["Alpha"], bsdf.inputs["Roughness"])
    return mat


# ---------------------------------------------------------------- building
def pylon():
    """The pylon of the wing stations: its top a little in the wing at the hard point. A station's point is 0.16 below
    the foot of its pylon, as the tanks and the bombs' lugs are made for (ISA_FC_Loadout.BOMB_TOP)."""
    m = G.Mesh("Pylon")
    depth, top, long = D.PYLON_DEPTH["4"] - D.PYLON_FOOT, 0.03, 1.9
    m.prism([(-0.045, -depth, -long * 0.42), (0.045, -depth, -long * 0.42), (0.045, -depth, long * 0.36),
             (-0.045, -depth, long * 0.36)],
            [(-0.032, top, -long * 0.50), (0.032, top, -long * 0.50), (0.032, top, long * 0.50),
             (-0.032, top, long * 0.50)], "paint")
    # the rack in its foot that the lugs hook into
    m.box((0, -depth - 0.012, -0.05), (0.07, 0.03, long * 0.28), "dark")
    return m


def engine_inside(body, meshes):
    """The fan, and what is seen up the jet pipe: the blend is hollow there."""
    import math
    at = lambda x, y, z: V(D.ext_place(x, y, z))     # noqa: E731

    def ring(y, cz, a, b, power, n=32):
        """A rounded box (power 2: an ellipse, more: squarer) across the duct at y."""
        out = []
        for k in range(n):
            t = 2 * math.pi * k / n
            c, s_ = math.cos(t), math.sin(t)
            out.append(at(a * math.copysign(abs(c) ** (2 / power), c), y, cz + b * math.copysign(abs(s_) ** (2 / power), s_)))
        return out

    def inner_wall(rings, patch):
        for r0, r1 in zip(rings, rings[1:]):
            mid = (sum(r0, V()) + sum(r1, V())) / (2 * len(r0))
            for k in range(len(r0)):
                j = (k + 1) % len(r0)
                body.plain([r0[k], r0[j], r1[j], r1[k]], patch, toward=mid)

    # the jet pipe: the liner from the nozzle's ring to the turbine, rippled, in bands
    pr, ty = D.ENGINE_PIPE_R, D.ENGINE_TURBINE_Y
    liner = []
    y = -3.62
    k = 0
    while y < ty - 0.05:
        liner.append(ring(y, 0.0, pr - 0.006 * (k % 2), pr - 0.006 * (k % 2), 2.0))
        y += 0.09
        k += 1
    liner.append(ring(ty - 0.05, 0.0, pr, pr, 2.0))
    for i in range(len(liner) - 1):
        inner_wall(liner[i:i + 2], "steel" if i % 4 < 2 else "dark")
    # flame holders: two rings of V gutter and the struts that bear them; spray bars ahead of them
    hy = -2.45
    for r in (0.20, 0.33):
        path = [at(math.cos(2 * math.pi * k / 24) * r, hy, math.sin(2 * math.pi * k / 24) * r) for k in range(25)]
        body.tube(path, 0.018, "dark", 6, caps=False)
    for k in range(8):
        t = 2 * math.pi * k / 8 + 0.2
        body.tube([at(math.cos(t) * 0.10, hy, math.sin(t) * 0.10), at(math.cos(t) * (pr - 0.01), hy, math.sin(t) * (pr - 0.01))],
                  0.012, "dark", 6)
    for k in range(16):
        t = 2 * math.pi * k / 16
        body.tube([at(math.cos(t) * 0.12, hy + 0.18, math.sin(t) * 0.12),
                   at(math.cos(t) * (pr - 0.02), hy + 0.18, math.sin(t) * (pr - 0.02))], 0.005, "steel", 5)
    # the tail cone behind the turbine
    body.tube([at(0, ty - 0.06, 0), at(0, ty - 0.35, 0), at(0, ty - 0.62, 0)], [0.17, 0.12, 0.015], "dark", 20)
    disc = [at(math.cos(2 * math.pi * k / 32) * (pr + 0.01), ty + 0.12, math.sin(2 * math.pi * k / 32) * (pr + 0.01))
            for k in range(32)]
    body.plain(disc, "black", toward=at(0, ty, 0))

    # the spinning parts, about their own z: the fan from the front, the last turbine stage from behind
    fr = D.ENGINE_FAN_R
    fan = meshes["Fan"]
    G.blades(fan, 30, 0.13, fr - 0.005, 0.35, 0.03, "steel", "metal")
    fan.tube([V((0, 0, -0.05)), V((0, 0, 0.05)), V((0, 0, 0.16)), V((0, 0, 0.22))], [0.13, 0.12, 0.05, 0.004], "metal", 24)
    fan.tube([V((0.02, 0, 0.20)), V((0.07, 0.03, 0.13)), V((0.07, 0.08, 0.06))], 0.007, "white", 6)
    turbine = meshes["Turbine"]
    G.blades(turbine, 48, 0.17, pr - 0.006, 0.20, 0.03, "dark", "metal")
    turbine.plain([V((math.cos(2 * math.pi * k / 32) * 0.17, math.sin(2 * math.pi * k / 32) * 0.17, 0.02))
                   for k in range(32)], "dark", toward=V((0, 0, -10)))


SKIN_GAP = 0.006    # [m] the cockpit stays this far inside the skin and canopy


def fit_inside(body, pieces):
    """Brings what of the FlightGear cockpit stands out of the blend's skin or canopy back in under it: its fuselage
    is not quite this one's. Along the ray from the cockpit's middle line (level below the sill, from a point
above the seat higher up), the outermost skin is found from outside."""
    from mathutils.bvhtree import BVHTree
    verts, polys = [], []
    for points, _, _, _ in body.faces:
        polys.append(list(range(len(verts), len(verts) + len(points))))
        verts.extend(V(p) for p in points)
    tree = BVHTree.FromPolygons(verts, polys)
    moved, most = 0, 0.0
    cache = {}
    for piece in pieces:
        faces = []
        for pts, uvs, two in piece.faces:
            out = []
            for q in pts:
                if q not in cache:
                    p = V(q)
                    # below the sill straight in across, so that nothing low is lifted: the consoles' rims
                    c = V((0.0, min(p.y, 2.45), p.z))
                    d = p - c
                    far = d.length
                    if far < 1e-4:
                        cache[q] = q
                    else:
                        d.normalize()
                        hit = tree.ray_cast(c + d * 3.0, -d, 3.0)[0]
                        reach = (hit - c).length - SKIN_GAP if hit is not None else far
                        if hit is not None and (hit - c).dot(d) > 0 and far > reach:
                            cache[q] = tuple(c + d * max(reach, 0.0))
                            moved += 1
                            most = max(most, far - reach)
                        else:
                            cache[q] = q
                out.append(cache[q])
            faces.append((out, uvs, two))
        piece.faces = faces
    print("FIT cockpit points brought inside %d, furthest %.3f m" % (moved, most))


def cockpit(body):
    """The FlightGear cockpit (gen_f16_cockpit): what stands still into the body, each switch that moves a mesh of
    its own about its pivot. \return {id: mesh}"""
    import f16_controls as K
    pieces, _ = C.load()
    fit_inside(body, pieces)
    moving = {}
    taken = set()
    for sid, entry in C.switches().items():
        if entry["static"]:
            continue
        mesh = G.Mesh(C.switch_name(sid))
        for piece in entry["pieces"]:
            C.add(mesh, ATLAS[0], piece, entry["pivot"])
            taken.add(id(piece))
        moving[sid] = mesh
    # the instruments' needles, dials and drums, each about its own pivot
    GAUGES[:] = []
    for index, gauge in enumerate(C.gauges()):
        mesh = G.Mesh(gauge["name"])
        for piece in gauge["pieces"]:
            if id(piece) not in taken:
                C.add(mesh, ATLAS[0], piece, gauge["pivot"])
                taken.add(id(piece))
        GAUGES.append((index, gauge["name"], mesh, gauge["pivot"]))
    _, hidden = C.screen_faces(D.EYE)
    for piece in pieces:
        if os.path.basename(piece.source) in RIDDEN:
            continue
        if id(piece) not in taken and (os.path.basename(piece.source), piece.name) not in hidden:
            C.add(body, ATLAS[0], piece)
    order = [c["id"] for c in K.CONTROLS]
    return [(order.index(sid), sid, mesh) for sid, mesh in moving.items()]


ATLAS = []
SWITCHES = []      # (number among the controls, id, mesh) of the switches that move
GAUGES = []        # (index among gen_f16_cockpit.GAUGES, name, mesh) of the instruments' moving parts
# the FlightGear models that are the aircraft's moving throttle and pedals, not of the body
RIDDEN = {"throttle.ac": "Throttle", "rudder_pedals.ac": None}
PEDAL_OBJECTS = {"PedalL": "LHPedal", "PedalR": "RHPedal"}


EXHAUST = "ISA_FC_Exhaust"


def exhaust_mesh(part, at=(0, 0, 0)):
    # Convert Blender's right/forward/up corners to the shared exporter convention.
    points, polygons, uv = gen_exhaust.geometry("F16C", part)
    mesh = G.Mesh(part)
    for polygon in polygons:
        order = polygon[::-1]
        mesh.face([V((points[i][0], points[i][2], points[i][1])) + V(at) for i in order],
                  EXHAUST, [uv[i] for i in order], smooth=part == "PetalFlap" and uv[order[0]][0] < .25 and uv[order[0]][1] > .75)
    return mesh


def build(model):
    body = G.Mesh("F16C")
    parts = {name: G.Mesh(name, hinge) for name, hinge, _, _ in SURFACES}
    hinges = {name: V(hinge) for name, hinge, _, _ in SURFACES}
    gear, rail = G.Mesh("Gear"), G.Mesh("Rail")
    for name, (what, faces) in model.items():
        mat = G.CANOPY_GOLD if name in GLASS else EXT
        if name == SEAL + "_" + what:
            mat = SEAL
        for points, uvs, smooth in faces:
            if what == "Gear":
                gear.face(points, mat, uvs, smooth)
            elif what == "Rails":
                rail.face(points, mat, uvs, smooth)
            elif what in parts:
                parts[what].face([p - hinges[what] for p in points], mat, uvs, smooth)
            else:
                body.face(points, mat, uvs, smooth)
    SWITCHES[:] = cockpit(body)
    engine_inside(body, parts)
    for name in D.EXT_NOZZLE:
        parts[name] = exhaust_mesh(name)
    body.faces.sort(key=lambda face: face[1] == SEAL)  # keep the existing cockpit material slots
    return body, parts, gear, rail


def screens():
    """The faces the game draws its live screens on, on FlightGear's displays (gen_f16_cockpit.SCREENS)."""
    import f16_layout as L
    mesh = G.Mesh("Screens")
    eye = V(D.EYE)
    for cell, points, shares in C.screen_faces(D.EYE)[0]:
        left, top, wide, high = L.SCREEN_CELLS[cell]
        pts = [V(p) for p in points]
        uvs = [((left + u * wide) / 1024.0, 1 - (top + v * high) / 1024.0) for u, v in shares]
        if mesh.normal(pts).dot(eye - sum(pts, V()) / len(pts)) < 0:
            pts.reverse()
            uvs.reverse()
        mesh.face(pts, G.SCREEN, uvs)
    return mesh


def export_to(mesh, materials, folder):
    """G.export into another folder of the mod."""
    keep = D.FOLDER
    D.FOLDER = folder
    try:
        return G.export(mesh, materials, mesh.name)
    finally:
        D.FOLDER = keep


def main():
    args = sys.argv[sys.argv.index("--") + 1:]
    blend, folder = args[0], args[1]
    model = read(blend)
    for name, faces in model.items():
        print("READ", name, faces[0], len(faces[1]))
    textures(folder)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    materials = G.new_materials()
    materials[EXT] = ext_material()
    materials[SEAL] = bpy.data.materials.new(SEAL)
    materials[SEAL].diffuse_color = (0.012, 0.012, 0.013, 1)
    materials[SEAL].roughness = 0.65
    materials[EXHAUST] = bpy.data.materials.new(EXHAUST)
    G.MATERIALS = G.MATERIALS + (EXT,) + C.PAGES + (SEAL, EXHAUST)
    ATLAS.append(C.Atlas(C.load()[0]))
    C.textures(ATLAS[0])
    materials.update(C.materials())
    body, parts, gear, rail = build(model)
    index = {part[1]: part[0] for part in D.moving()}
    for name, _, _, _ in SURFACES:
        G.settings(index[name], "F16C_" + name, G.export(parts[name], materials, "F16C_" + name))
    G.settings(GEAR[0], "F16C_Gear", G.export(gear, materials, "F16C_Gear"))
    G.settings(0, "F16C", G.export(body, materials, "F16C"))
    live = screens()
    G.settings(len(D.PARTS) + 3, "F16C_Screens", G.export(live, materials, "F16C_Screens"))
    for number, sid, mesh in SWITCHES:
        C.switch_meta(number, C.switch_name(sid), export_to(mesh, materials, C.SWITCH_FOLDER))
    for index, name, mesh, _ in GAUGES:
        C.gauge_meta(index, name, export_to(mesh, materials, C.GAUGE_FOLDER))
    G.settings(D.RAIL, "F16C_Rail", G.export(rail, materials, "F16C_Rail"))
    G.settings(D.PYLON, "F16C_Pylon", G.export(pylon(), materials, "F16C_Pylon"))
    meshes = dict(parts)
    meshes["Gear"] = gear
    # the throttle and pedals: FlightGear's, about their hinges; they ride in the parked model too
    hinge = {part[1]: part[2] for part in D.moving()}
    number = {part[1]: part[0] for part in D.moving()}
    pieces, _ = C.load()
    for name, take in [("Throttle", lambda p: os.path.basename(p.source) == "throttle.ac")] + [
            (n, lambda p, o=o: os.path.basename(p.source) == "rudder_pedals.ac" and o in p.chain)
            for n, o in PEDAL_OBJECTS.items()]:
        meshes[name] = G.Mesh(name, hinge[name])
        for piece in pieces:
            if take(piece):
                C.add(meshes[name], ATLAS[0], piece, hinge[name])
        G.settings(number[name], "F16C_" + name, G.export(meshes[name], materials, "F16C_" + name))
    liner = exhaust_mesh("Liner")
    G.settings(57, "F16C_Liner", G.export(liner, materials, "F16C_Liner"))
    parked = G.parked(meshes)
    parked.faces.extend(exhaust_mesh("Liner", (0, D.NOZZLE_CENTRE, -5.205)).faces)
    G.settings(D.PARKED, "F16C_Parked", G.export(parked, materials, "F16C_Parked"), "ISA_FC_ParkedParts")
    if len(args) > 2:
        meshes["Rail"], meshes["Pylon"] = rail, pylon()
        previews(body, meshes, materials, args[2])


def previews(body, meshes, materials, out):
    os.makedirs(out, exist_ok=True)
    G.clear()
    scene = bpy.context.scene
    G.lights(scene)
    G.stand(body, meshes, materials, {"gear": 1, "flaps": 1, "pitch": 0.6, "yaw": 0.6, "roll": 0.5})
    G.shot(os.path.join(out, "ext_front.png"), (9, 4.5, 13), (0, 1.8, 0), (1600, 1000), lens=40)
    G.shot(os.path.join(out, "ext_back.png"), (-10, 5, -13), (0, 1.8, -1), (1600, 1000), lens=40)
    G.shot(os.path.join(out, "ext_side.png"), (-22, 1.6, 0.5), (0, 1.6, 0.5), (1800, 700), ortho=17)
    G.shot(os.path.join(out, "ext_top.png"), (0, 30, 0.5), (0, 0, 0.5), (1400, 1400), ortho=16)
    G.shot(os.path.join(out, "ext_pit.png"), (-1.3, 3.6, 5.6), (0, 2.6, 4.3), (1400, 1000), lens=30)
    G.shot(os.path.join(out, "ext_eye.png"), D.EYE, (0, 2.62, 4.87), (1600, 1000), lens=22)
    # the stores as the game hangs them: rails with AIM-120s on 2, 3, 7, 8, AIM-9s on the tips, pylons with Mk-84s
    G.stand(body, meshes, materials, {"gear": 1})
    stores = G.Mesh("Stores")
    for st in ("2", "3", "7", "8"):
        G.make_object(meshes["Rail"], materials, "Rail" + st, V(D.EXT_EMPTIES[st]))
        c = V(D.EXT_EMPTIES[st]) + V((0, -D.RAIL_DROP - 0.089, D.RAIL_AHEAD))
        stores.tube([c + V((0, 0, -1.82)), c + V((0, 0, 1.82))], 0.089, "white", 12)
    for st in ("1", "9"):
        side = -1 if st == "1" else 1
        c = V(D.EXT_EMPTIES[st]) + V((side * (0.0635 + D.TIP_GAP), 0, D.TIP_AHEAD))
        stores.tube([c + V((0, 0, -1.43)), c + V((0, 0, 1.43))], 0.0635, "white", 12)
    for st in ("4", "6"):
        G.make_object(meshes["Pylon"], materials, "Pylon" + st, V(D.EXT_EMPTIES[st]))
        c = V(D.EXT_EMPTIES[st]) + V((0, -D.PYLON_DEPTH[st] + 0.105 - 0.229, 0))
        stores.tube([c + V((0, 0, -1.64)), c + V((0, 0, 1.64))], 0.229, "dark", 16)
    G.make_object(stores, materials, "Stores")
    G.shot(os.path.join(out, "ext_stores.png"), (7, -1.5, 9), (0, 1.5, -0.5), (1600, 1000), lens=40)
    G.shot(os.path.join(out, "ext_stores_front.png"), (0, 1.2, 14), (0, 1.6, 0), (1800, 800), ortho=11)
    G.stand(body, meshes, materials, {"gear": 0})
    G.shot(os.path.join(out, "ext_gearup.png"), (8, -2.5, 6), (0, 1.5, 0), (1600, 1000), lens=40)
    # the nozzle shut (full dry power) and wide (idle, burner)
    for n in (0.0, 1.0):
        G.stand(body, meshes, materials, {"gear": 1, "nozzle": n})
        G.shot(os.path.join(out, "ext_nozzle%d.png" % int(n)), (-1.8, 2.6, -11), (0, 1.93, -5.6), (1200, 900), lens=50)
    # down the intake and up the jet pipe
    G.stand(body, meshes, materials, {"gear": 1, "nozzle": 0.6})
    G.shot(os.path.join(out, "ext_intake.png"), (0, 0.6, 11.5), (0, 1.36, 2.0), (1200, 900), lens=70)
    G.shot(os.path.join(out, "ext_intake_in.png"), (0, 1.36, 5.6), (0, 1.75, 0.2), (1200, 900), lens=35)
    switches = C.switches()
    import f16_controls as K
    start = {c["id"]: c["start"] for c in K.CONTROLS}

    def stand_switches(state):
        for obj in [o for o in bpy.data.objects if o.name.startswith("SW ") and o.name != "SW Screens"]:
            bpy.data.objects.remove(obj, do_unlink=True)
        for number, sid, mesh in SWITCHES:
            e = switches[sid]
            k = start[sid] if state is None else (len(e["turns"]) - 1 if state else 0)
            turn = Quaternion(V(e["axis"]), math.radians(e["turns"][k]))
            slide = V(e["axis"]) * e["slides"][k]
            G.make_object(mesh, materials, "SW " + sid, V(e["pivot"]) + slide, lambda q, t=turn: t @ q)
        for index, name, mesh, pivot in GAUGES:
            G.make_object(mesh, materials, "SW " + name, V(pivot))

    stand_switches(None)
    G.make_object(screens(), materials, "SW Screens")
    if os.environ.get("ISA_FC_SCREENS_ONLY"):
        for obj in [o for o in bpy.data.objects if o.type == "MESH" and not o.name.startswith("SW Screens")]:
            obj.hide_render = True
        G.shot(os.path.join(out, "pit_screens.png"), (0, D.EYE[1], D.EYE[2]), (0, 2.45, 5.2), (1600, 1000), lens=18)
        for obj in bpy.data.objects:
            obj.hide_render = False
    G.shot(os.path.join(out, "pit_eye.png"), (0, D.EYE[1], D.EYE[2]), (0, 2.45, 5.2), (1600, 1000), lens=18)
    G.shot(os.path.join(out, "pit_above.png"), (1.6, 4.4, 2.6), (0, 2.3, 4.3), (1600, 1000), lens=35)
    # from outside, close along the sides and the nose: nothing of the cockpit through the skin
    G.shot(os.path.join(out, "skin_left.png"), (-2.2, 2.7, 4.6), (0, 2.4, 4.6), (1600, 1000), lens=35)
    G.shot(os.path.join(out, "skin_right.png"), (2.2, 2.7, 4.6), (0, 2.4, 4.6), (1600, 1000), lens=35)
    G.shot(os.path.join(out, "skin_below.png"), (-1.4, 0.9, 4.8), (0, 1.9, 4.7), (1600, 1000), lens=35)
    G.shot(os.path.join(out, "skin_front.png"), (0.8, 3.4, 6.6), (0, 2.6, 5.0), (1600, 1000), lens=35)
    for state in (False, True):
        stand_switches(state)
        G.shot(os.path.join(out, "pit_left%d.png" % state), (-0.15, 2.75, 4.3), (-0.42, 2.17, 4.35), (1600, 1000), lens=24)
        G.shot(os.path.join(out, "pit_right%d.png" % state), (0.15, 2.75, 4.3), (0.42, 2.17, 4.35), (1600, 1000), lens=24)
        G.shot(os.path.join(out, "pit_front%d.png" % state), (0, 2.7, 4.55), (0, 2.5, 5.0), (1600, 1000), lens=24)
    stand_switches(None)
    G.shot(os.path.join(out, "ext_fan.png"), (0, 1.40, 3.6), (0, 1.81, 0.1), (1200, 900), lens=30)
    G.shot(os.path.join(out, "ext_jetpipe.png"), (0, 1.7, -12.5), (0, 1.93, -4.0), (1200, 900), lens=80)
    # the gear on its way: the doors open over the first fifth, the legs fold, the doors shut over the last tenth
    for step in (0.95, 0.6, 0.32, 0.1):
        G.stand(body, meshes, materials, {"gear": step})
        G.shot(os.path.join(out, "ext_gear%02d.png" % int(step * 100)), (8, -1.5, 5), (0, 1.0, 0.8), (1600, 1000), lens=40)
        G.shot(os.path.join(out, "ext_gear%02d_side.png" % int(step * 100)), (-14, 0.8, 0.8), (0, 0.8, 0.8), (1600, 700),
               ortho=10)


if __name__ == "__main__":
    main()
