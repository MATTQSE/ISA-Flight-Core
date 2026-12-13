"""The F-16C as it was before the FlightGear cockpit, in a blend of its own: the blend's objects with the exterior's
changes (nozzle, engine, gear, rails, pylon), the blend's own cockpit, seat and stick kept, and ISA's own cockpit,
throttle, pedals and screens of gen_f16_model at the eye of then (D.EYE 4.15). Nothing of FlightGear and none of the
cuts made for it (under the canopy, inner walls, fit_inside). In the collection ISA_PreFG; the blend's own objects stay,
hidden. F-16.blend is not changed.

blender -b --python-use-system-env --python tools/pre_fg_blend.py -- <F-16.blend> <textures folder> <out.blend>
"""
import os
import sys
import tempfile

import bpy
from mathutils import Vector as V

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import f16_data as D  # noqa: E402

D.EYE = (0.0, 2.90, 4.15)          # the eye before FlightGear's
import gen_f16_model as G  # noqa: E402
import gen_f16_exterior as X  # noqa: E402
import save_f16_blend as S  # noqa: E402

COLLECTION = "ISA_PreFG"


def build(model):
    body = S.Tagged("F16C")
    own = []
    for name, (what, faces) in model.items():
        mat = G.CANOPY_GOLD if name in X.GLASS else X.EXT
        if what == "Body":
            S.Tagged.tag = name
            target = body
        else:
            target = G.Mesh(name)
            own.append((target, None))
        for points, uvs, smooth in faces:
            target.face(points, mat, uvs, smooth)
    S.Tagged.tag = "Cockpit"
    G.cockpit(body)
    parts = {name: G.Mesh(name, hinge) for name, hinge, _, _ in X.SURFACES}
    S.Tagged.tag = "Engine"
    X.engine_inside(body, parts)
    out = [(mesh, None) for mesh in body.split()] + own
    out += [(mesh, mesh.origin) for mesh in parts.values() if mesh.faces]
    out += [(X.pylon(), None), (G.screens(), None)]
    hinge = {part[1]: part[2] for part in D.moving()}
    throttle = G.Mesh("Throttle", hinge["Throttle"])
    G.throttle(throttle)
    out.append((throttle, throttle.origin))
    for name in ("PedalL", "PedalR"):
        mesh = G.Mesh(name, hinge[name])
        G.pedal(mesh)
        out.append((mesh, mesh.origin))
    return out


def main():
    args = sys.argv[sys.argv.index("--") + 1:]
    blend, folder, out = args[0], args[1], args[2]
    X.DROP = ("F-16-hud", "F-16-instrGlass", "F-16-landingOnLight")
    X.DROP_PREFIX = ()
    X.inner_walls = lambda bm, sill_only=False: []
    model = X.read(blend)
    X.textures(folder)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    materials = G.new_materials()
    materials[X.EXT] = X.ext_material()
    G.MATERIALS = G.MATERIALS + (X.EXT,)
    made = set()
    for mesh, origin in build(model):
        if not mesh.faces:
            continue
        name = mesh.name + "_ISA"
        if origin is None or origin.length == 0:
            obj = G.make_object(mesh, materials, name, place=V((0, -D.EXT_LIFT, -D.EXT_SHIFT_Z)))
        else:
            obj = G.make_object(mesh, materials, name)
            obj.location = S.blend_of(origin)
        made.add(obj)
    for image in bpy.data.images:
        if image.source == "FILE" and not image.packed_file and image.filepath:
            image.filepath = bpy.path.abspath(image.filepath)
    temp = os.path.join(tempfile.gettempdir(), "isa_fc_f16_prefg.blend")
    bpy.data.libraries.write(temp, made, fake_user=False)

    bpy.ops.wm.open_mainfile(filepath=blend)
    ours = bpy.data.collections.get(S.MODIFIED)
    if ours:
        for obj in list(ours.objects):
            bpy.data.objects.remove(obj, do_unlink=True)
        bpy.data.collections.remove(ours)
    for obj in bpy.context.scene.objects:
        obj.hide_set(True)
    target = bpy.data.collections.new(COLLECTION)
    bpy.context.scene.collection.children.link(target)
    with bpy.data.libraries.load(temp, link=False) as (src, dst):
        dst.objects = list(src.objects)
    for obj in dst.objects:
        target.objects.link(obj)
    bpy.ops.wm.save_as_mainfile(filepath=out, copy=True)
    os.remove(temp)
    print("SAVED", out, len(dst.objects))


if __name__ == "__main__":
    main()
