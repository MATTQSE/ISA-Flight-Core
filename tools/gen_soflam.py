"""Textures, material, import settings, item prefab and arsenal entry of the AN/PEQ-1 laser designator whose shape
gen_soflam_model.py builds, and the sheet of printed labels that script bakes into the textures. Run this first:

    python -E -P -B tools/gen_soflam.py
    blender -b --factory-startup -P tools/gen_soflam_model.py
"""
import importlib.util
import json
import math
import pathlib

from PIL import Image, ImageDraw, ImageFont

ROOT = pathlib.Path(__file__).resolve().parent.parent
spec = importlib.util.spec_from_file_location("assets", ROOT / "tools" / "gen_missile_assets.py")
assets = importlib.util.module_from_spec(spec)
spec.loader.exec_module(assets)
guid, write = assets.guid, assets.write

NAME = "SOFLAM"
BASE = 0x6B00
FOLDER = "Assets/Items/SOFLAM"
PREFAB = "Prefabs/Items/SOFLAM/ISA_FC_SOFLAM.et"
CATALOG = "Configs/EntityCatalog/US/InventoryItems_EntityCatalog_US.conf"
# the game's own M22 binoculars: the way they are held and looked through
M22 = "{E4E4CA52CCB2D22C}Prefabs/Items/Equipment/Binoculars/Binoculars_M22/Binoculars_M22_base.et"
METAL = "{CE9253778DD8FBDE}Common/Materials/Game/metal.gamemat"


# ------------------------------------------------------------------ the printed plates and panels
PER_METRE = 12000                       # pixels in the label sheet
SHEET = 2048
TAN, BLACK, GREY, WHITE, YELLOW = (178, 146, 78), (22, 22, 22), (140, 142, 140), (214, 214, 206), (214, 180, 40)
INK = (24, 22, 18)


def font(size, bold=True):
    return ImageFont.truetype("C:/Windows/Fonts/%s" % ("arialbd.ttf" if bold else "arial.ttf"), size)


def put(draw, x, y, text, size, colour, bold=True, anchor="mm"):
    draw.text((x, y), text, font=font(size, bold), fill=colour, anchor=anchor)


def nameplate(draw, w, h):
    draw.rectangle([0, 0, w - 1, h - 1], outline=(60, 48, 20), width=6)
    for i, letter in enumerate("soflam"):
        x = w * (0.17 + 0.132 * i)
        draw.text((x + 7, h * 0.33 + 9), letter, font=font(int(h * 0.20)), fill=(150, 122, 66), anchor="mm")
        draw.text((x, h * 0.31), letter, font=font(int(h * 0.20)), fill=TAN, anchor="mm", stroke_width=4, stroke_fill=INK)
    put(draw, w / 2, h * 0.66, "AN/PEQ-1, Laser Marker (SOFLAM)", int(w * 0.054), INK)
    put(draw, w / 2, h * 0.84, "NSN 5860-01-398-3441   SER 0472", int(w * 0.040), INK, False)


def caution(draw, w, h):
    draw.rectangle([8, 8, w - 9, h - 9], outline=INK, width=4)
    put(draw, w / 2, h * 0.14, "CAUTION", int(h * 0.12), INK)
    for i, line in enumerate(("LASER RANGE FINDER / DESIGNATOR", "EXEMPT FROM RADIATION SAFETY",
                              "PERFORMANCE STANDARDS FOR", "MILITARY USE. DO NOT OPERATE",
                              "WITHOUT ADEQUATE PROTECTIVE", "DEVICES OR PROCEDURES.")):
        put(draw, w / 2, h * (0.30 + 0.115 * i), line, int(h * 0.082), INK, False)


def controls(draw, w, h):
    s = int(h * 0.27)
    put(draw, w * 0.22, h * 0.28, "RANGE", s, WHITE)
    put(draw, w * 0.09, h * 0.72, "OFF", s, WHITE)
    put(draw, w * 0.35, h * 0.62, "MARK", s, WHITE)
    put(draw, w * 0.73, h * 0.40, "PRF  CODE", s, WHITE)


def word(text):
    def paint(draw, w, h):
        put(draw, w / 2, h / 2, text, int(h * 0.66), WHITE)
    return paint


def sight(draw, w, h):
    s = int(h * 0.15)
    put(draw, w * 0.24, h * 0.18, "FIRST", s, WHITE)
    put(draw, w * 0.43, h * 0.30, "LAST", s, WHITE)
    put(draw, w * 0.78, h * 0.14, "RETICLE", s, WHITE)
    put(draw, w * 0.78, h * 0.31, "LIGHT", s, WHITE)
    put(draw, w * 0.13, h * 0.78, "PURGE", s, WHITE)


def digit(number):
    def paint(draw, w, h):
        put(draw, w / 2, h / 2, number, int(h * 0.55), WHITE)
        for y in (0.06, 0.94):
            draw.line([w * 0.2, h * y, w * 0.8, h * y], fill=(110, 110, 110), width=4)
    return paint


def danger(draw, w, h):
    draw.rectangle([4, 4, w - 5, h - 5], outline=INK, width=6)
    cx, cy = w * 0.14, h * 0.5
    for k in range(16):
        a = math.pi * k / 8
        long = h * (0.34 if k else 0.40)
        draw.line([cx, cy, cx + math.cos(a) * long, cy + math.sin(a) * long], fill=INK, width=5)
    draw.ellipse([cx - h * 0.07, cy - h * 0.07, cx + h * 0.07, cy + h * 0.07], fill=INK)
    put(draw, w * 0.62, h * 0.20, "DANGER", int(h * 0.22), INK)
    put(draw, w * 0.62, h * 0.47, "INVISIBLE LASER RADIATION", int(h * 0.12), INK)
    put(draw, w * 0.62, h * 0.66, "AVOID EYE OR SKIN EXPOSURE", int(h * 0.12), INK)
    put(draw, w * 0.62, h * 0.85, "1064 nm   CLASS 4 LASER PRODUCT", int(h * 0.11), INK, False)


def serial(draw, w, h):
    x = w * 0.05
    for i in range(60):
        wide = (3, 6, 3, 11, 5)[(i * 7 + i // 3) % 5]
        if x + wide > w * 0.60:
            break
        draw.rectangle([x, h * 0.12, x + wide, h * 0.66], fill=INK)
        x += wide + (5, 4, 8)[(i * 5) % 3]
    put(draw, w * 0.32, h * 0.83, "PEQ1-0472-US", int(h * 0.22), INK, False)
    put(draw, w * 0.80, h * 0.40, "21518", int(h * 0.36), INK)


# name: width and height [m], background (None: the paint under it shows), what is printed
LABELS = {
    "plate_top": (0.050, 0.034, TAN, nameplate),
    "plate_back": (0.058, 0.046, TAN, nameplate),
    "caution": (0.060, 0.040, GREY, caution),
    "controls": (0.064, 0.016, BLACK, controls),
    "override": (0.038, 0.007, BLACK, word("OVERRIDE")),
    "sight": (0.058, 0.028, BLACK, sight),
    "fire": (0.018, 0.008, BLACK, word("FIRE")),
    # the figures round the three drums of the code
    **{"d%d" % n: (0.008, 0.012, BLACK, digit(str(n))) for n in range(1, 9)},
    "danger": (0.046, 0.020, YELLOW, danger),
    "serial": (0.038, 0.012, WHITE, serial),
}


def labels():
    sheet = Image.new("RGB", (SHEET, SHEET), BLACK)
    places = {}
    x = y = row = 0
    for name, (wide, high, back, paint) in LABELS.items():
        w, h = int(wide * PER_METRE), int(high * PER_METRE)
        if x + w > SHEET:
            x, y, row = 0, y + row + 8, 0
        tile = Image.new("RGB", (w, h), back)
        paint(ImageDraw.Draw(tile), w, h)
        sheet.paste(tile, (x, y))
        places[name] = (x / SHEET, 1 - (y + h) / SHEET, (x + w) / SHEET, 1 - y / SHEET, wide, high)
        x += w + 8
        row = max(row, h)
    assert y + row <= SHEET, "the label sheet is too small"
    sheet.save(ROOT / "tools" / "soflam_labels.png")
    (ROOT / "tools" / "soflam_labels.json").write_text(json.dumps(places), encoding="utf-8")


# name, place on the model (x right, y up, z forward)
CONTROLS = (("mode", (-0.1375, 0.012, -0.122)), ("code1", (-0.118, 0.008, -0.116)), ("code2", (-0.104, 0.008, -0.116)),
            ("code3", (-0.090, 0.008, -0.116)), ("return", (0.074, -0.0305, -0.102)), ("light", (0.100, -0.0315, -0.098)))


# the parts that move, each a model of its own in a slot of the item: model, then the slots that carry it with their
# pivots (x right, y up, z forward). Those of gen_soflam_model.py
PARTS = (("Knob", (("mode", (-0.1375, 0.012, -0.112)),)),
         ("Wheel", (("code1", (-0.118, 0.0082, -0.0987)), ("code2", (-0.104, 0.0082, -0.0987)),
                    ("code3", (-0.090, 0.0082, -0.0987)))),
         ("Return", (("return", (0.074, -0.0305, -0.092)),)),
         ("Light", (("light", (0.100, -0.0315, -0.092)),)),
         ("Fire", (("fire", (0.106, 0.047, -0.038)),)))


def parts(emat):
    """Import settings and prefab of every moving part. \\return the slots of the item that carry them"""
    slots = ['  SlotManagerComponent "%s" {' % guid(0x6EF0), "   Slots {"]
    for i, (name, carried) in enumerate(PARTS):
        base = 0x6E00 + i * 0x10
        xob = "%s/%s_%s.xob" % (FOLDER, NAME, name)
        write(ROOT / (xob + ".meta"), assets.model_meta(guid(base), xob, "ISA_FC_" + NAME, emat, base))
        prefab = "Prefabs/Items/SOFLAM/ISA_FC_SOFLAM_%s.et" % name
        write(ROOT / prefab, "\n".join([
            "GenericEntity {", ' ID "6C2F1A7E9B4D%04X"' % (base + 0x0A), " components {",
            '  MeshObject "%s" {' % guid(base + 0x0B), '   Object "%s%s"' % (guid(base), xob), "  }",
            '  Hierarchy "%s" {' % guid(base + 0x0C), "  }", " }", "}", ""]))
        write(ROOT / (prefab + ".meta"), assets.plain_meta(guid(base + 0x0D), prefab, "EntityTemplateResourceClass"))
        for slot, place in carried:
            slots += ["    EntitySlotInfo %s {" % slot, "     Offset %g %g %g" % place,
                      '     Prefab "%s%s"' % (guid(base + 0x0D), prefab), "    }"]
    return slots + ["   }", "  }"]


def places():
    """The places on it that are worked while it is inspected."""
    out = ['  ActionsManagerComponent "{508AB5952B584B2E}" {', "   ActionContexts {"]
    for i, (name, place) in enumerate(CONTROLS):
        out += ['    UserActionContext "%s" {' % guid(BASE + 0x70 + i * 4), '     ContextName "%s"' % name,
                '     Position PointInfo "%s" {' % guid(BASE + 0x71 + i * 4), "      Offset %g %g %g" % place, "     }",
                "     Radius 0.1", "    }"]
    out += ["   }", "   additionalActions {"]
    for i, (name, place) in enumerate(CONTROLS):
        out += ['    ISA_FC_DesignatorAction "%s" {' % guid(BASE + 0x72 + i * 4), "     ParentContextList {",
                '      "%s"' % name, "     }", '     UIInfo UIInfo "%s" {' % guid(BASE + 0x73 + i * 4), "     }",
                "     m_iControl %d" % i, "    }"]
    return out + ["   }", "  }"]


def main():
    labels()
    (ROOT / FOLDER / "Data").mkdir(parents=True, exist_ok=True)
    maps = {}
    for offset, (suffix, configs) in enumerate((("BCR", assets.COLOUR_MAP), ("NMO", assets.NORMAL_MAP))):
        rel = "%s/Data/%s_%s.edds" % (FOLDER, NAME, suffix)
        maps[suffix] = guid(BASE + 0x10 + offset) + rel
        write(ROOT / (rel + ".meta"), assets.texture_meta(guid(BASE + 0x10 + offset), rel, configs))

    emat = "%s/Data/ISA_FC_%s.emat" % (FOLDER, NAME)
    write(ROOT / emat, 'MatPBRBasic {\n BCRMap "%s"\n NMOMap "%s"\n}\n' % (maps["BCR"], maps["NMO"]))
    write(ROOT / (emat + ".meta"), assets.plain_meta(guid(BASE + 0x20), emat, "EMATResourceClass"))

    xob = "%s/%s.xob" % (FOLDER, NAME)
    meta = assets.model_meta(guid(BASE + 0x30), xob, "ISA_FC_" + NAME, guid(BASE + 0x20) + emat, BASE + 0x30)
    meta = meta.replace("   MeshParams {", "\n".join([
        "   GeometryParams {", "    GeometryParam UBX_Body {", '     LayerPreset "ItemFireView"', "     SurfaceProperties {",
        '      "%s"' % METAL, "     }", "     Mass 0", "     Margin 0", "    }", "   }", "   MeshParams {"]), 1)
    write(ROOT / (xob + ".meta"), meta)

    write(ROOT / PREFAB, "\n".join([
        'GenericEntity : "%s" {' % M22,
        ' ID "508AB2013EEE1E00"',
        " components {",
        '  InventoryItemComponent "{5222EB4D0C73006B}" {',
        '   Attributes SCR_ItemAttributeCollection "{5222EB4D0A2B466B}" {',
        '    ItemDisplayName UIInfo "{5222EB4D07D865FA}" {',
        '     Name "AN/PEQ-1 SOFLAM"',
        '     Description "Laser designator and range finder."',
        "    }",
        "    ItemPhysAttributes ItemPhysicalAttributes PhysicalAttributes {",
        "     Weight 5.2",
        "    }",
        # held to the face and turned over with the inspect key, as the radios are
        '    ItemAnimationAttributes ItemAnimationAttributes "{5D0CB09DD1352E60}" {',
        "     AllowInspection 1",
        "    }",
        "   }",
        "  }",
        '  MeshObject "{5D0CB09DD1352E70}" {',
        '   Object "%s%s"' % (guid(BASE + 0x30), xob),
        "  }",
        '  SCR_2DOpticsComponent "{5D0CB09DD1352E4A}" {',
        "   m_fObjectiveFov 12.5",
        "   m_fMagnification 4",
        # the reticle is drawn by script, that of the binoculars is hidden
        "   m_ReticleColor 0 0 0 0",
        "   m_ReticleOutlineColor 0 0 0 0",
        "  }",
        '  ISA_FC_DesignatorComponent "%s" {' % guid(BASE + 0x42),
        "  }",
        *places(),
        *parts(guid(BASE + 0x20) + emat),
        " }",
        "}", ""]))
    write(ROOT / (PREFAB + ".meta"), assets.plain_meta(guid(BASE + 0x50), PREFAB, "EntityTemplateResourceClass"))

    # added to the items of the US arsenal, under Equipment
    write(ROOT / CATALOG, "\n".join([
        "SCR_EntityCatalogMultiList {",
        " m_aMultiLists {",
        '  SCR_EntityCatalogMultiListEntry "{5C68AD59F0753ABE}" {',
        "   m_aEntities {",
        '    SCR_EntityCatalogInventoryItem "%s" {' % guid(BASE + 0x60),
        '     m_sEntityPrefab "%s%s"' % (guid(BASE + 0x50), PREFAB),
        "     m_aEntityDataList {",
        '      SCR_ArsenalItem "%s" {' % guid(BASE + 0x61),
        "       m_eItemType EQUIPMENT",
        "       m_iSupplyCost 30",
        "      }",
        "     }",
        "    }",
        "   }",
        "  }",
        " }",
        "}", ""]))
    write(ROOT / (CATALOG + ".meta"), 'MetaFileClass {\n Name "{5F7EC52FC40A03E2}%s"\n}\n' % CATALOG)
    print(guid(BASE + 0x50) + PREFAB)


main()
