"""The game's F-16C from F-16_PreFG_FG.blend as it was edited by hand: its ISA_PreFG objects for the airframe and its
FG_Cockpit objects for the FlightGear cockpit, each as it stands in the blend. Only this is done to them, as
gen_f16_exterior.py does it: the moving parts are split off (switches, throttle, pedals, control surfaces, gear), the
game's screens are laid on FlightGear's displays (what lies under them left out), FlightGear's HUD plate is left out.
Nothing is cut under the canopy, no inner wall, nothing of the cockpit pushed inside the skin.

blender -b --python-use-system-env --python tools/export_pfg_fg.py -- <F-16.blend> <textures folder> <F-16_PreFG_FG.blend>
F-16.blend says what each object is (gear by its vertex groups); the edited blend gives the shapes.
"""
import os
import sys

import bpy
from mathutils import Vector as V

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import f16_data as D  # noqa: E402
import gen_f16_cockpit as C  # noqa: E402
import gen_f16_exterior as X  # noqa: E402
import fg_cockpit_blend as FB  # noqa: E402

PRE = "ISA_PreFG"
# Material slots flattened in ISA_PreFG. Inclusive source polygon ranges for the JTS rubber trim.
# Keep the frame in one piece on the moving hinge. The rear glass and sill stay on the body.
SEAL_FACES = {
    "Canopy Frame": (1108, ((513, 513), (517, 517), (570, 604), (606, 644), (646, 693), (695, 706),
                            (708, 752), (754, 809), (811, 924), (926, 941), (944, 945), (947, 950),
                            (954, 954), (961, 961), (965, 965), (967, 968), (971, 971), (975, 1107))),
    "F-16-airframe_ISA": (13238, ((13153, 13215), (13220, 13233), (13236, 13237))),
    "F-16-cockpit.009_ISA": (8, ((0, 7),)),
}
MADE = ("Engine", "Fan", "Turbine", "Pylon")        # made again by gen_f16_exterior


def game(co):
    return V(D.ext_place(co.x, co.y, co.z))


def shapes(obj):
    """[(points, uvs, smooth)] of an object of the blend, in the aircraft's frame, loops as the blend has them."""
    me = obj.data.copy()
    me.transform(obj.matrix_world)
    if obj.name == "Canopy Frame":
        # Thicken the inner lip at the crown without moving the glass.
        for depth, indices in ((0.013, (401, 402)), (0.011, (400, 403, 497, 498)), (0.0065, (405, 406, 499, 501))):
            for index in indices:
                me.vertices[index].co.z -= depth
    uv = me.uv_layers.active
    out = []
    for poly in me.polygons:
        pts = [game(me.vertices[me.loops[i].vertex_index].co) for i in poly.loop_indices]
        uvs = [tuple(uv.data[i].uv) if uv else (0.0, 0.0) for i in poly.loop_indices]
        out.append((pts, uvs, poly.use_smooth))
    bpy.data.meshes.remove(me)
    return out


def fg_names():
    """The name fg_cockpit_blend.py gave each piece of C._cache["all"]: {object name: piece}."""
    bpy.ops.wm.read_factory_settings(use_empty=True)
    out = {}
    for piece in C._cache["all"]:
        if piece.texture and os.path.basename(piece.texture) in FB.PILOT:
            continue
        index, ok = {}, False
        for pts, _, _ in piece.faces:
            ids = set()
            for q in pts:
                ids.add(index.setdefault(tuple(round(v, 6) for v in q), len(index)))
            ok = ok or len(ids) >= 3
        if not ok:
            continue
        model = os.path.splitext(os.path.basename(piece.source))[0]
        obj = bpy.data.objects.new("%s_%s" % (model, piece.name), None)
        out[obj.name] = piece
    return out


# FlightGear models brought in after the blend was made, taken as they are: FGData's altimeter
NOT_IN_BLEND = ("altimeter.ac",)
# {object in ISA_PreFG: the F-16.blend object it stands for}
ALIAS = {"Canopy Frame": "Canopy_frame"}


def read(original, edited):
    model = X.read(original)
    C.load()
    names = fg_names()
    bpy.ops.wm.open_mainfile(filepath=edited)
    pre = {o.name[:-4]: o for o in bpy.data.collections[PRE].objects if o.type == "MESH" and o.name.endswith("_ISA")}
    # objects the user remade under a name of their own
    for own, name in ALIAS.items():
        if own in bpy.data.collections[PRE].objects:
            pre[name] = bpy.data.collections[PRE].objects[own]
            print("ALIAS", own, "->", name)
    out = {}
    for name, (what, _) in model.items():
        if name in pre:
            out[name] = (what, [(pts[::-1], uvs[::-1], smooth) for pts, uvs, smooth in shapes(pre[name])])
        elif D.EXT_OBJECTS.get(name) == "Canopy" and name in bpy.data.objects:
            # a canopy piece without its copy: the blend's own object, as edited, with its modifiers at rest
            obj = bpy.data.objects[name]
            for m in obj.modifiers:
                m.show_viewport = m.type != "ARMATURE"
            ev = obj.evaluated_get(bpy.context.evaluated_depsgraph_get())
            tmp = bpy.data.objects.new(name + "_tmp", bpy.data.meshes.new_from_object(ev))
            tmp.matrix_world = obj.matrix_world
            out[name] = (what, [(pts[::-1], uvs[::-1], smooth) for pts, uvs, smooth in shapes(tmp)])
            print("FROM ORIGINAL", name, len(out[name][1]))
        else:
            print("GONE", name)
    seals = {}
    for name, obj in pre.items():
        if obj.name not in SEAL_FACES or name not in out:
            continue
        what, faces = out[name]
        count, ranges = SEAL_FACES[obj.name]
        if len(faces) != count:
            raise ValueError("Check canopy seal indices after topology change: " + obj.name)
        rubber = {i for first, last in ranges for i in range(first, last + 1)}
        seals.setdefault(what, []).extend(f for i, f in enumerate(faces) if i in rubber)
        out[name] = (what, [f for i, f in enumerate(faces) if i not in rubber])
    for what, faces in seals.items():
        out[X.SEAL + "_" + what] = (what, faces)
    for name in sorted(set(pre) - set(model) - set(MADE)):
        print("NOT TAKEN", name)
    # the FlightGear pieces: the blend's shapes, the faces drawn from both sides as FlightGear has them
    fg = {o.name: o for o in bpy.data.objects if any(c.name.startswith("FG_") for c in o.users_collection)
          and o.type == "MESH"}
    gone = set()
    for name, piece in names.items():
        if name not in fg and os.path.basename(piece.source) in NOT_IN_BLEND:
            continue
        if name not in fg:
            gone.add(id(piece))
            print("FG GONE", name)
            continue
        two = {frozenset(tuple(round(v, 4) for v in q) for q in pts): t for pts, _, t in piece.faces}
        faces = []
        for pts, uvs, _ in shapes(fg[name]):
            q = [tuple(p) for p in pts]
            faces.append((q, uvs, two.get(frozenset(tuple(round(v, 4) for v in p) for p in q), False)))
        piece.faces = faces
    for key in ("all", "pieces"):
        C._cache[key][:] = [p for p in C._cache[key] if id(p) not in gone]
    for name in sorted(set(fg) - set(names)):
        print("FG NOT TAKEN", name)
    return out


def main():
    args = sys.argv[sys.argv.index("--") + 1:]
    original, folder, edited = args[0], args[1], args[2]
    X.DROP = ("F-16-hud", "F-16-instrGlass", "F-16-landingOnLight")
    X.DROP_PREFIX = ()
    X.inner_walls = lambda bm, sill_only=False: []
    X.fit_inside = lambda body, pieces: None
    model = read(original, edited)
    X.read = lambda path: model
    sys.argv[sys.argv.index("--") + 1:] = [original, folder] + args[3:]
    X.main()


if __name__ == "__main__":
    main()
