"""Puts the F-16C as the game has it (gen_f16_exterior.py's build) back into the blend, in the collection MODIFIED,
in the blend's own frame, an object for each of the blend's (name_ISA) and for each piece made; the blend's own
objects are kept, hidden. gen_f16_exterior.py leaves MODIFIED out.

blender -b --python-use-system-env --python tools/save_f16_blend.py -- <F-16.blend> <textures folder>
"""
import os
import sys
import tempfile

import bpy
from mathutils import Vector as V

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import f16_data as D  # noqa: E402
import gen_f16_model as G  # noqa: E402
import gen_f16_cockpit as C  # noqa: E402
import gen_f16_exterior as X  # noqa: E402

MODIFIED = X.MODIFIED


def blend_of(p):
    """A vector of the aircraft's frame as make_object turns it, in the blend's frame (D.ext_place undone)."""
    return V((p[0], p[2] - D.EXT_SHIFT_Z, p[1] - D.EXT_LIFT))


class Tagged(G.Mesh):
    """A mesh that remembers, face by face, what TAG was when the face came in."""
    tag = "Generated"

    def __init__(self, *args):
        super().__init__(*args)
        self.tags = []

    def face(self, points, mat, uvs, smooth=False):
        super().face(points, mat, uvs, smooth)
        self.tags.append(Tagged.tag)

    def split(self):
        out = {}
        for tag, f in zip(self.tags, self.faces):
            out.setdefault(tag, G.Mesh(tag)).faces.append(f)
        return list(out.values())


def build(model):
    """X.build, but every object of the blend stays an object of its own, and so does what was made for it: each
    FlightGear piece of the cockpit, the engine. \return [(mesh, origin or None)]"""
    body = Tagged("F16C")
    own = []
    for name, (what, faces) in model.items():
        mat = G.CANOPY_GOLD if name in X.GLASS else X.EXT
        if what == "Body":
            Tagged.tag = name
            target = body
        else:
            target = G.Mesh(name)
            own.append((target, None))
        for points, uvs, smooth in faces:
            target.face(points, mat, uvs, smooth)
    add = C.add

    def tagged_add(mesh, atlas, piece, *rest):
        if mesh is body:
            Tagged.tag = "FG_%s_%s" % (os.path.splitext(os.path.basename(piece.source))[0], piece.name)
        return add(mesh, atlas, piece, *rest)

    C.add = tagged_add
    try:
        X.SWITCHES[:] = X.cockpit(body)
    finally:
        C.add = add
    parts = {name: G.Mesh(name, hinge) for name, hinge, _, _ in X.SURFACES}
    Tagged.tag = "Engine"
    X.engine_inside(body, parts)
    out = [(mesh, None) for mesh in body.split()] + own
    out += [(mesh, mesh.origin) for mesh in parts.values() if mesh.faces]
    out += [(X.pylon(), None), (X.screens(), None)]
    hinge = {part[1]: part[2] for part in D.moving()}
    pieces, _ = C.load()
    for name, take in [("Throttle", lambda p: os.path.basename(p.source) == "throttle.ac")] + [
            (n, lambda p, o=o: os.path.basename(p.source) == "rudder_pedals.ac" and o in p.chain)
            for n, o in X.PEDAL_OBJECTS.items()]:
        mesh = G.Mesh(name, hinge[name])
        for piece in pieces:
            if take(piece):
                C.add(mesh, X.ATLAS[0], piece, hinge[name])
        out.append((mesh, mesh.origin))
    switches = C.switches()
    for number, sid, mesh in X.SWITCHES:
        out.append((mesh, V(switches[sid]["pivot"])))
    return out


def main():
    args = sys.argv[sys.argv.index("--") + 1:]
    blend, folder = args[0], args[1]
    model = X.read(blend)
    X.textures(folder)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    materials = G.new_materials()
    materials[X.EXT] = X.ext_material()
    G.MATERIALS = G.MATERIALS + (X.EXT,) + C.PAGES
    X.ATLAS.append(C.Atlas(C.load()[0]))
    C.textures(X.ATLAS[0])
    materials.update(C.materials())
    meshes = build(model)
    made = set()
    for mesh, origin in meshes:
        if not mesh.faces:
            continue
        name = mesh.name + "_ISA"
        if origin is None or origin.length == 0:
            obj = G.make_object(mesh, materials, name, place=V((0, -D.EXT_LIFT, -D.EXT_SHIFT_Z)))
        else:
            obj = G.make_object(mesh, materials, name)
            obj.location = blend_of(origin)
        made.add(obj)
    for image in bpy.data.images:
        if image.source == "FILE" and not image.packed_file and image.filepath:
            image.filepath = bpy.path.abspath(image.filepath)
    temp = os.path.join(tempfile.gettempdir(), "isa_fc_f16_modified.blend")
    bpy.data.libraries.write(temp, made, fake_user=False)
    print("MADE", len(made))

    bpy.ops.wm.open_mainfile(filepath=blend)
    old = bpy.data.collections.get(MODIFIED)
    if old:
        for obj in list(old.objects):
            bpy.data.objects.remove(obj, do_unlink=True)
        bpy.data.collections.remove(old)
    target = bpy.data.collections.new(MODIFIED)
    bpy.context.scene.collection.children.link(target)
    with bpy.data.libraries.load(temp, link=False) as (src, dst):
        dst.objects = list(src.objects)
    for obj in dst.objects:
        target.objects.link(obj)
    # the blend's own objects stay, hidden: the generator still reads them
    for layer in bpy.context.view_layer.layer_collection.children:
        layer.hide_viewport = layer.name != MODIFIED
    for obj in bpy.context.scene.collection.objects:
        obj.hide_set(True)
    bpy.ops.wm.save_mainfile()
    os.remove(temp)
    print("SAVED", blend, len(dst.objects))


if __name__ == "__main__":
    main()
