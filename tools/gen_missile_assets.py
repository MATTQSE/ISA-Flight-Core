"""Textures, materials, import settings and prefabs of the missiles whose shapes gen_missile_model.py builds.

    python -B tools/gen_missile_assets.py

<name>_BCR.png: base colour, roughness in alpha. <name>_NMO.png: normal in red and green, metalness in blue, ambient
occlusion in alpha. 1024 x 1024: rows 0..255 the body unrolled (left tail, right nose), rows 300..399 plain patches
(paint, dark, metal, seeker glass).
"""
import pathlib

import sys
from PIL import Image, ImageDraw

ROOT = pathlib.Path(__file__).resolve().parent.parent
SIZE, STRIP = 1024, 256

PAINT = (176, 182, 186, 135)
DOME_PAINT = (196, 198, 196, 150)
DARK = (24, 24, 26, 200)
METAL = (112, 108, 102, 100)
GLASS = (22, 30, 40, 30)
LINE = (98, 102, 106, 150)
YELLOW = (214, 178, 36, 135)
BROWN = (112, 66, 36, 135)

# name: length, joints of the sections and colour bands, both in metres from the middle (+ toward the nose)
MISSILES = {
    "AIM-9M": {"length": 2.87, "joints": (1.13, 0.80, 0.45, -0.95), "radome": None,
               "bands": ((0.56, 0.60, YELLOW), (-0.25, -0.21, BROWN))},
    "AIM-9X": {"length": 3.02, "joints": (1.20, 0.82, 0.45, -1.37), "radome": None,
               "bands": ((0.56, 0.60, YELLOW), (-0.20, -0.16, BROWN))},
    "AIM-120C": {"length": 3.65, "joints": (1.305, 0.80, 0.35, -1.20), "radome": 1.305,
                 "bands": ((0.55, 0.60, YELLOW), (-0.55, -0.50, BROWN))},
}

# paint of the body, of the nose where it differs, and the seeker window
OLIVE = (92, 98, 76, 150)
GREY = (128, 134, 138, 140)
LIGHT = (186, 188, 186, 135)
GERMANIUM = (92, 96, 92, 25)
CLEAR = (30, 46, 66, 20)
FROSTED = (96, 62, 40, 45)
for letter, paint, window, heavy in (("D", OLIVE, GERMANIUM, False), ("E", GREY, FROSTED, True),
                                     ("G", GREY, GERMANIUM, True), ("H", LIGHT, CLEAR, False),
                                     ("K", GREY, CLEAR, True), ("L", LIGHT, FROSTED, True)):
    # the heavy warhead is marked by a second yellow band
    bands = ((0.50, 0.55, YELLOW), (-0.62, -0.57, BROWN)) + (((0.38, 0.43, YELLOW),) if heavy else ())
    MISSILES["AGM-65" + letter] = {"length": 2.49, "joints": (1.04, 0.70, 0.15, -0.84), "radome": None,
                                   "paint": paint, "glass": window, "bands": bands}
for letter, length, paint, dome in (("C", 4.17, LIGHT, (214, 212, 204, 150)), ("E", 4.17, LIGHT, (108, 108, 104, 150)),
                                    ("G", 4.06, GREY, (170, 160, 140, 150))):
    nose = length * 0.5 - (0.66 if letter == "G" else 0.78)
    MISSILES["AGM-88" + letter] = {"length": length, "joints": (nose, 0.85, 0.05, -1.30), "radome": nose,
                                   "paint": paint, "dome": dome,
                                   "bands": ((0.95, 1.00, YELLOW), (-0.55, -0.50, BROWN))}

# the targeting pod. Last, so that the ids of the missiles stay
MISSILES["AAQ-33"] = {"length": 2.39, "joints": (0.58, 0.20, -0.02, -0.42), "radome": None, "paint": (166, 168, 163, 140),
                      "glass": (120, 92, 38, 12), "optic": (196, 176, 128, 90), "sheen": True, "bands": (),
                      "panes": (140, 104, 36, 12)}      # the see-through windows

# the HARM targeting system: a slim grey pod with a pale radome
MISSILES["ASQ-213"] = {"length": 1.42, "joints": (0.49, 0.18, -0.22, -0.50), "radome": 0.49, "paint": (130, 135, 138, 140),
                       "dome": (196, 192, 178, 150), "bands": ()}

# the bombs: olive drab, grey guidance kits, a yellow band for high explosive. They have a range of ids of their own,
# the ones after the pods are taken by the radars
DRAB = (82, 86, 58, 175)
KITGREY = (136, 140, 138, 145)
SEEKER = (34, 40, 52, 20)


def bomb(name, length, joints, zones=(), **more):
    spec = {"length": length, "joints": joints, "radome": None, "paint": DRAB, "optic": KITGREY, "glass": SEEKER,
            "bands": tuple(zones), "base": 0x6000 + len([s for s in MISSILES.values() if "base" in s]) * 0x100}
    spec.update(more)
    MISSILES[name] = spec


def hazard(front):
    return (front - 0.045, front, YELLOW)


bomb("MK-82", 2.22, (0.62, -0.45), (hazard(0.52),))
bomb("MK-84", 3.28, (0.85, -0.69), (hazard(0.74),))
bomb("GBU-38", 2.36, (0.60, -0.38), ((-1.18, -0.38, KITGREY), hazard(0.50)))
bomb("GBU-31", 3.88, (1.04, -0.79), ((-1.94, -0.79, KITGREY), hazard(0.90)))
# GBU-12 and GBU-10: grey control group in front, grey tail; then the same with the wings out
for tag in ("", "W"):
    bomb("GBU-12" + tag, 3.27, (0.855, -1.015), ((0.855, 1.635, KITGREY), (-1.635, -1.015, KITGREY), hazard(0.30)))
    bomb("GBU-10" + tag, 4.32, (1.185, -1.385), ((1.185, 2.16, KITGREY), (-2.16, -1.385, KITGREY), hazard(0.50)))
for tag in ("", "W"):
    bomb("GBU-24" + tag, 4.39, (0.835, -1.395), ((0.835, 2.195, KITGREY), (-2.195, -1.395, KITGREY), hazard(0.50)))
bomb("TER-9A", 1.30, (0.46, -0.48), paint=(150, 154, 152, 150))
# the launcher of the Maverick; the ids after those of the bombs belong to the designator
bomb("LAU-88", 1.80, (0.68, -0.68), paint=(150, 154, 152, 150), base=0x6D00)

PLATFORMS = ("PC", "XBOX_ONE", "XBOX_SERIES", "PS4", "PS5", "HEADLESS")
COLOUR_MAP = ("EAB5DE3219F9CBA8", "91D862F89991BFBE", "5FEAED1642ECE679", "12273E1A0928F0C4", "531A0D167B1ABD97",
              "BEAF5CD0C438676E")
NORMAL_MAP = ("A968DA7F9A1E3A3E", "7F6A4D372443A88D", "065D289C7FF8B20D", "29DF4A6CBBABE916", "DED3C8CA8494EA99",
              "AFD658E4D0EB5FBC")
MESH_COMMON = ("0877E7C4BB2B2C9A", "9D5B6207F7628CE2", "DD9F02115C764647", "53EC476BC921D99A", "F62AA8E7B8EA9D26",
               "3A5B3356978039E8")


def guid(n):
    return "{6C2F1A7E9B4D%04X}" % n


def write(path, text):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding="utf-8", newline="\n")


def textures(folder, name, spec):
    half = spec["length"] * 0.5

    def col(y):
        return int(round((y + half) / (2 * half) * (SIZE - 1)))

    paint = spec.get("paint", PAINT)
    glass = spec.get("glass", GLASS)
    bcr = Image.new("RGBA", (SIZE, SIZE), paint)
    draw = ImageDraw.Draw(bcr)
    if spec["radome"] is not None:
        draw.rectangle([col(spec["radome"]), 0, SIZE - 1, STRIP - 1], fill=spec.get("dome", DOME_PAINT))
    for low, high, colour in spec["bands"]:
        draw.rectangle([col(low), 0, col(high), STRIP - 1], fill=colour)
    for y in spec["joints"]:
        draw.line([col(y), 0, col(y), STRIP - 1], fill=LINE, width=2)
        for row in range(8, STRIP, 32):
            draw.ellipse([col(y) - 7, row - 2, col(y) - 3, row + 2], fill=LINE)
    nmo = Image.new("RGBA", (SIZE, SIZE), (128, 128, 0, 255))
    shine = ImageDraw.Draw(nmo)
    for left, colour, metal in ((0, paint, 0), (128, DARK, 0), (256, METAL, 220), (384, glass, 0),
                                (512, spec.get("optic", paint), 0)):
        draw.rectangle([left, 300, left + 99, 399], fill=colour)
        shine.rectangle([left, 300, left + 99, 399], fill=(128, 128, metal, 255))
    if spec.get("sheen"):
        # coated glass: the upper edge of a pane catches more light than the lower
        for row in range(300, 400):
            k = 0.72 + 0.55 * min(1.0, max(0.0, (row - 310) / 80.0))
            draw.line([384, row, 483, row], fill=tuple(min(255, int(v * k)) for v in glass[:3]) + (glass[3],))
    folder.mkdir(parents=True, exist_ok=True)
    bcr.save(folder / (name + "_BCR.png"))
    nmo.save(folder / (name + "_NMO.png"))


def texture_meta(resource, rel, configs):
    out = ["MetaFileClass {", ' Name "%s%s"' % (resource, rel), " Configurations {"]
    kind = "TextureColorMap" if configs is COLOUR_MAP else "TextureNType"
    for platform, config in zip(PLATFORMS, configs):
        out.append('  PNGResourceClass %s : "{%s}Configs/System/ResourceTypes/%s/%s.conf" {' % (
            platform, config, platform, kind))
        out.append("  }")
    return "\n".join(out + [" }", "}", ""])


def plain_meta(resource, rel, kind):
    out = ["MetaFileClass {", ' Name "%s%s"' % (resource, rel), " Configurations {"]
    for platform in PLATFORMS:
        parent = "" if platform == "PC" else " : PC"
        out += ["  %s %s%s {" % (kind, platform, parent), "  }"]
    return "\n".join(out + [" }", "}", ""])


def model_meta(resource, rel, material, emat, base, glass=None):
    out = ["MetaFileClass {", ' Name "%s%s"' % (resource, rel), " Configurations {", "  FBXResourceClass PC {",
           "   MaterialAssigns {", '    MaterialAssignClass "%s" {' % guid(base + 1),
           '     SourceMaterial "%s"' % material, '     AssignedMaterial "%s"' % emat, "    }"]
    if glass:
        out += ['    MaterialAssignClass "%s" {' % guid(base + 9), '     SourceMaterial "%sGlass"' % material,
                '     AssignedMaterial "%s"' % glass, "    }"]
    out += ["   }",
           "   MeshParams {", "    MeshParam Body {", "    }", "   }"]
    for i, (platform, config) in enumerate(zip(PLATFORMS, MESH_COMMON)):
        if i > 0:
            out.append("  FBXResourceClass %s : PC {" % platform)
        out += ['   Common TXOCommonClass "%s" : "{%s}Configs/System/ResourceTypes/%s/MeshObjectCommon.conf" {' % (
            guid(base + 2 + i), config, platform), "   }", "  }"]
    return "\n".join(out + [" }", "}", ""])


def glass_material(folder, name, short, colour, base):
    """Tinted glass the inside is seen through, set up like the F-16's canopy"""
    maps = []
    for offset, (suffix, pixel) in enumerate((("Glass_BCR", colour), ("Glass_A", (105, 105, 105, 255)))):
        Image.new("RGBA", (64, 64), pixel).save(ROOT / folder / "Data" / ("%s_%s.png" % (name, suffix)))
        rel = "%s/Data/%s_%s.edds" % (folder, name, suffix)
        maps.append(guid(base + 0x21 + offset) + rel)
        write(ROOT / (rel + ".meta"), texture_meta(guid(base + 0x21 + offset), rel, COLOUR_MAP))
    emat = "%s/Data/ISA_FC_%sGlass.emat" % (folder, short)
    write(ROOT / emat, "\n".join([
        "MatPBRBasicGlass {", " ZWrite 0", " Sort translucent", " CastShadow 0", " ReceiveShadow 1", " Cull none",
        " DisablePriorityProbes 1", ' SurfaceProperties "{3DC7C8A918E3F4A5}Common/Materials/Game/glass.gamemat"',
        " AlphaTest 0.001", " BlendMode AlphaBlend", " RoughnessScale 0.08", " MetalnessScale 0",
        " DielectricReflectance 0.15", ' BCRMap "%s"' % maps[0], ' OpacityMap "%s"' % maps[1], "}", ""]))
    write(ROOT / (emat + ".meta"), plain_meta(guid(base + 0x23), emat, "EMATResourceClass"))
    return guid(base + 0x23) + emat


def main():
    for index, (name, spec) in enumerate(MISSILES.items()):
        base = spec.get("base", 0xA000 + index * 0x100)
        # names on the command line: only those, so that the others need no import again
        if len(sys.argv) > 1 and name not in sys.argv[1:]:
            continue
        short = name.replace("-", "")
        folder = "Assets/Weapons/Ammo/%s" % name
        textures(ROOT / folder / "Data", name, spec)

        maps = {}
        for offset, (suffix, configs) in enumerate((("BCR", COLOUR_MAP), ("NMO", NORMAL_MAP))):
            rel = "%s/Data/%s_%s.edds" % (folder, name, suffix)
            maps[suffix] = guid(base + 0x10 + offset) + rel
            write(ROOT / (rel + ".meta"), texture_meta(guid(base + 0x10 + offset), rel, configs))

        emat = "%s/Data/ISA_FC_%s.emat" % (folder, short)
        write(ROOT / emat, 'MatPBRBasic {\n BCRMap "%s"\n NMOMap "%s"\n}\n' % (maps["BCR"], maps["NMO"]))
        write(ROOT / (emat + ".meta"), plain_meta(guid(base + 0x20), emat, "EMATResourceClass"))

        glass = None
        if "panes" in spec:
            glass = glass_material(folder, name, short, spec["panes"], base)
        xob = "%s/%s.xob" % (folder, name)
        write(ROOT / (xob + ".meta"), model_meta(guid(base + 0x30), xob, "ISA_FC_" + short, guid(base + 0x20) + emat,
                                                 base + 0x30, glass))

        prefab = "Prefabs/Weapons/Ammo/%s/ISA_FC_Missile_%s.et" % (name, short)
        write(ROOT / prefab, "\n".join([
            "GenericEntity {", ' ID "6C2F1A7E9B4D%04X"' % (base + 0x40), " components {",
            '  MeshObject "%s" {' % guid(base + 0x41), '   Object "%s%s"' % (guid(base + 0x30), xob), "  }",
            '  Hierarchy "%s" {' % guid(base + 0x42), "  }", " }", "}", ""]))
        write(ROOT / (prefab + ".meta"), plain_meta(guid(base + 0x50), prefab, "EntityTemplateResourceClass"))
        print(name, guid(base + 0x50) + prefab)


if __name__ == "__main__":
    main()
