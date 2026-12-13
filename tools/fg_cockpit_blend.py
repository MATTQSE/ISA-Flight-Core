"""The F-16 blend with FlightGear's F-16 cockpit (GPL-2.0, github.com/NikolaiVChr/f16) put in as FlightGear has it:
every object of every model at its offsets, its own texture, colour and see-through, nothing of either cut, moved or
merged. The blend's own objects are left as they are (shown again only when save_f16_blend's collection is taken out); the cockpit goes in the collection FG_Cockpit, a collection
for each model under it. Written to a new file.

blender -b --python-use-system-env --python tools/fg_cockpit_blend.py -- <F-16.blend> <out.blend>
"""
import os
import sys

import bpy

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import f16_data as D  # noqa: E402
import gen_f16_cockpit as C  # noqa: E402

PILOT = ("Tex_0004_1.jpg",)     # the pilot sitting in it: not of the cockpit
OURS = "ISA_FC_Modified"


def blend_of(q):
    """A point of the aircraft's frame (gen_f16_cockpit.to_game) in the blend's: f16_data.ext_place undone."""
    return (q[0], q[2] - D.EXT_SHIFT_Z, q[1] - D.EXT_LIFT)


def material(cache, piece):
    key = (piece.texture, tuple(round(c, 3) for c in piece.colour), round(piece.alpha, 3))
    if key in cache:
        return cache[key]
    name = "FG_%s" % (os.path.splitext(os.path.basename(piece.texture))[0] if piece.texture else "colour")
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    nodes, links = mat.node_tree.nodes, mat.node_tree.links
    nodes.clear()
    bsdf = nodes.new("ShaderNodeBsdfPrincipled")
    links.new(bsdf.outputs["BSDF"], nodes.new("ShaderNodeOutputMaterial").inputs["Surface"])
    bsdf.inputs["Base Color"].default_value = tuple(piece.colour) + (1.0,)
    bsdf.inputs["Roughness"].default_value = 0.6
    if piece.texture and os.path.exists(piece.texture):
        tex = nodes.new("ShaderNodeTexImage")
        tex.image = bpy.data.images.load(piece.texture, check_existing=True)
        if tuple(piece.colour) == (1.0, 1.0, 1.0):
            links.new(tex.outputs["Color"], bsdf.inputs["Base Color"])
        else:
            mix = nodes.new("ShaderNodeMix")
            mix.data_type = "RGBA"
            mix.blend_type = "MULTIPLY"
            mix.inputs["Factor"].default_value = 1.0
            links.new(tex.outputs["Color"], mix.inputs["A"])
            mix.inputs["B"].default_value = tuple(piece.colour) + (1.0,)
            links.new(mix.outputs["Result"], bsdf.inputs["Base Color"])
        times = nodes.new("ShaderNodeMath")
        times.operation = "MULTIPLY"
        times.inputs[1].default_value = piece.alpha
        links.new(tex.outputs["Alpha"], times.inputs[0])
        links.new(times.outputs["Value"], bsdf.inputs["Alpha"])
    else:
        bsdf.inputs["Alpha"].default_value = piece.alpha
    if (piece.alpha < 1.0 or piece.texture) and hasattr(mat, "surface_render_method"):
        mat.surface_render_method = "DITHERED"
    cache[key] = mat
    return mat


def main():
    args = sys.argv[sys.argv.index("--") + 1:]
    source, out = args[0], args[1]
    bpy.ops.wm.open_mainfile(filepath=source)
    # what save_f16_blend.py put in: not the blend's own
    ours = bpy.data.collections.get(OURS)
    if ours:
        for obj in list(ours.objects):
            bpy.data.objects.remove(obj, do_unlink=True)
        bpy.data.collections.remove(ours)
        for layer in bpy.context.view_layer.layer_collection.children:
            layer.hide_viewport = False
        for obj in bpy.context.scene.objects:
            obj.hide_set(False)

    C.load()
    pieces = [p for p in C._cache["all"] if not (p.texture and os.path.basename(p.texture) in PILOT)]
    root = bpy.data.collections.new("FG_Cockpit")
    bpy.context.scene.collection.children.link(root)
    groups, mats = {}, {}
    for piece in pieces:
        model = os.path.splitext(os.path.basename(piece.source))[0]
        if model not in groups:
            groups[model] = bpy.data.collections.new("FG_" + model)
            root.children.link(groups[model])
        verts, faces, uvs, index = [], [], [], {}
        for pts, face_uvs, _ in piece.faces:
            ids = []
            for q in pts:
                key = tuple(round(v, 6) for v in q)
                if key not in index:
                    index[key] = len(verts)
                    verts.append(blend_of(q))
                ids.append(index[key])
            if len(set(ids)) < 3:
                continue
            faces.append(ids)
            uvs.append(face_uvs)
        if not faces:
            continue
        me = bpy.data.meshes.new(piece.name)
        me.from_pydata(verts, [], faces)
        layer = me.uv_layers.new(name="UVMap")
        for i, poly in enumerate(me.polygons):
            for k, loop in enumerate(poly.loop_indices):
                layer.data[loop].uv = uvs[i][k]
        me.materials.append(material(mats, piece))
        obj = bpy.data.objects.new("%s_%s" % (model, piece.name), me)
        groups[model].objects.link(obj)
    bpy.ops.wm.save_as_mainfile(filepath=out, copy=True)
    print("SAVED", out, len(pieces), "pieces", len(groups), "models", len(mats), "materials")


if __name__ == "__main__":
    main()
