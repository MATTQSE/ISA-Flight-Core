# Blender: a picture of where the jet's effects sit and how they are shaped and coloured, read from the particle
# files themselves. An approximation: the game's own materials, glow and movement are not reproduced.
#   blender -b --factory-startup -P tools/preview_effects.py -- <folder>
import math
import os
import random
import re
import sys

import bpy

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import gen_f16_model as M

V = M.V
ROOT = os.path.dirname(HERE)
random.seed(3)


def emitters(name):
    text = open(os.path.join(ROOT, "Particles", "Jet", "ISA_FC_%s.ptc" % name), encoding="utf-8").read()
    out = []
    for block in re.findall(r"EmitterDef \w+ \{(.*?)\n  \}", text, re.S):
        def value(key, default):
            m = re.search(r"^   %s (.+)$" % key, block, re.M)
            return [float(a) for a in m.group(1).split()] if m else default

        def curve(key, default):
            m = re.search(r"^   %s \{\s*\n\s*([^\n]+)" % key, block, re.M)
            return [float(a) for a in m.group(1).split()] if m else default

        out.append({"offset": value("Offset", [0, 0, 0]), "size": value("SizeMultiplier", [1])[0],
                    "colour": curve("Color", [0, 1, 1, 1])[1:4], "glow": curve("Emissivity", [0, 0])[1],
                    "alpha": curve("AlphaMast", [0, None])[1], "fade": curve("Alpha", None),
                    "light": "EnableLight" in block})
    return out


def sprite(at, size, colour, glow, alpha, eye, soft=1.6):
    """a round soft patch facing the camera"""
    material = bpy.data.materials.new("puff")
    material.use_nodes = True
    material.surface_render_method = "BLENDED"
    nodes, links = material.node_tree.nodes, material.node_tree.links
    nodes.clear()
    uv = nodes.new("ShaderNodeTexCoord")
    gradient = nodes.new("ShaderNodeTexGradient")
    gradient.gradient_type = "SPHERICAL"
    links.new(uv.outputs["Object"], gradient.inputs["Vector"])
    power = nodes.new("ShaderNodeMath")
    power.operation = "POWER"
    links.new(gradient.outputs["Fac"], power.inputs[0])
    power.inputs[1].default_value = soft
    times = nodes.new("ShaderNodeMath")
    times.operation = "MULTIPLY"
    links.new(power.outputs[0], times.inputs[0])
    times.inputs[1].default_value = min(1.0, alpha * 1.8)
    shine = nodes.new("ShaderNodeEmission")
    shine.inputs["Color"].default_value = (colour[0], colour[1], colour[2], 1)
    shine.inputs["Strength"].default_value = 0.85 + glow * 0.17
    clear = nodes.new("ShaderNodeBsdfTransparent")
    mix = nodes.new("ShaderNodeMixShader")
    links.new(times.outputs[0], mix.inputs["Fac"])
    links.new(clear.outputs[0], mix.inputs[1])
    links.new(shine.outputs[0], mix.inputs[2])
    output = nodes.new("ShaderNodeOutputMaterial")
    links.new(mix.outputs[0], output.inputs["Surface"])

    mesh = bpy.data.meshes.new("puff")
    ring = [(math.cos(2 * math.pi * i / 20), math.sin(2 * math.pi * i / 20), 0) for i in range(20)]
    mesh.from_pydata(ring, [], [list(range(20))])
    mesh.materials.append(material)
    obj = bpy.data.objects.new("puff", mesh)
    bpy.context.scene.collection.objects.link(obj)
    a = V(M.turned(V(at)))
    obj.location = a
    obj.scale = (size * 0.6,) * 3
    obj.rotation_euler = (V(M.turned(V(eye))) - a).to_track_quat("Z", "Y").to_euler()


def show(name, at, eye, scale=1.0):
    for e in emitters(name):
        if e["light"]:
            continue
        where = [at[i] + e["offset"][i] for i in range(3)]
        sprite(where, e["size"] * scale, e["colour"], e["glow"], e["alpha"] if e["alpha"] is not None else 0.4, eye)


def trail(name, at, eye, long, count, grow=True):
    e = emitters(name)[0]
    alpha = max(e["fade"][1::2]) if e["fade"] else 0.3
    for i in range(count):
        f = i / count
        where = (at[0] + random.uniform(-0.05, 0.05), at[1] + random.uniform(-0.05, 0.05), at[2] - long * f)
        sprite(where, e["size"] * (0.5 + (1.2 * f if grow else 0.5)), e["colour"], 0, alpha * (1 - f * 0.8), eye, 1.2)


def sky(colour, strength):
    scene = bpy.context.scene
    back = scene.world.node_tree.nodes["Background"]
    back.inputs["Color"].default_value = colour + (1,)
    back.inputs["Strength"].default_value = strength


def main():
    out = sys.argv[sys.argv.index("--") + 1]
    os.makedirs(out, exist_ok=True)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    materials = M.new_materials()
    body, meshes = M.build_all()
    flying = {"gear": 0, "throttle": 1, "aoa": 15}
    nozzle, tip, strake, middle = (0, 1.965, -5.68), (4.83, 1.95, -1.9), (0.95, 2.18, 0.9), (0, 1.95, -0.4)

    def scene(back, strength, sun):
        M.stand(body, meshes, materials, flying)
        M.lights(bpy.context.scene)
        sky(back, strength)
        for obj in bpy.context.scene.objects:
            if obj.type == "LIGHT":
                obj.data.energy *= sun

    # the afterburner at dusk, from the side and from behind
    eye = (24, 3.2, -6.0)
    scene((0.05, 0.07, 0.12), 1.0, 0.25)
    for name in ("Burner", "Diamonds", "Nozzle"):
        show(name, nozzle, eye)
    M.shot(os.path.join(out, "fx_burner_side.png"), eye, (0, 2.1, -4.6), (1600, 800), lens=55)
    eye = (6.5, 4.2, -17.0)
    scene((0.05, 0.07, 0.12), 1.0, 0.25)
    for name in ("Burner", "Diamonds", "Nozzle"):
        show(name, nozzle, eye)
    M.shot(os.path.join(out, "fx_burner_rear.png"), eye, (0, 2.0, -4.0), (1600, 1000), lens=55)

    # vortices from the tips and vapour over the strakes in a hard pull
    eye = (13.0, 13.0, -17.0)
    scene((0.20, 0.34, 0.60), 0.9, 0.9)
    for side, name in ((-1, "StrakeLeft"), (1, "StrakeRight")):
        show(name, (side * strake[0], strake[1], strake[2]), eye)
        trail("Vortex", (side * tip[0], tip[1], tip[2]), eye, 14, 90)
    M.shot(os.path.join(out, "fx_vapour.png"), eye, (0, 1.5, -2.5), (1600, 1000), lens=48)

    # the transonic cone
    eye = (27.0, 7.0, 9.0)
    scene((0.20, 0.34, 0.60), 0.9, 0.9)
    show("Cone", middle, eye)
    M.shot(os.path.join(out, "fx_cone.png"), eye, (0, 2.2, -0.8), (1600, 1000), lens=60)


main()
