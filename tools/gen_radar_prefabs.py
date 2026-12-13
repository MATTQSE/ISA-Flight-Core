"""Radar sets an anti radiation missile can home on: the radar antenna of the game, radiating."""
import pathlib

ROOT = pathlib.Path(__file__).resolve().parent.parent
BASE = "{DED4DB7D08E6E0BE}Prefabs/Structures/Military/Radar/ApproachRadar_RPL5_01/ApproachRadar_RPL5_01.et"
PLATFORMS = ("PC", "XBOX_ONE", "XBOX_SERIES", "PS4", "PS5", "HEADLESS")

# name, kind (SEARCH SAM GUN UNKNOWN), model (ISA_FC_ERadarModel)
RADARS = (None, ("Nike", 1, 0), None, None,
          ("SA2", 1, 1), ("SA5", 1, 2), ("SA8", 1, 3), ("SA10", 1, 4), ("Patriot", 1, 5),
          ("SA3", 1, 6), ("SA6", 1, 7), ("SA11", 1, 8), ("SA15", 1, 9), ("Hawk", 1, 10))
for index, entry in enumerate(RADARS):
    # None: taken out, its numbers are not used again
    if not entry:
        continue
    name, kind, model = entry
    n = 0xB000 + index * 0x100
    rel = "Prefabs/Radar/ISA_FC_Radar_%s.et" % name
    path = ROOT / rel
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text("\n".join([
        'GenericEntity : "%s" {' % BASE, ' ID "6C2F1A7E9B4D%04X"' % (n + 1), " components {",
        '  ISA_FC_EmitterComponent "{6C2F1A7E9B4D%04X}" {' % (n + 2), "   m_eType %d" % kind] + (["   m_eModel %d" % model] if model else []) + ["  }",
        '  RplComponent "{5624A88DC2D9928D}" {', "   Enabled 1", "  }", " }", "}", ""]),
        encoding="utf-8", newline="\n")
    meta = ['MetaFileClass {', ' Name "{6C2F1A7E9B4D%04X}%s"' % (n + 0x50, rel), " Configurations {"]
    for platform in PLATFORMS:
        parent = "" if platform == "PC" else " : PC"
        meta += ["  EntityTemplateResourceClass %s%s {" % (platform, parent), "  }"]
    path.with_name(path.name + ".meta").write_text("\n".join(meta + [" }", "}", ""]), encoding="utf-8", newline="\n")
    print(rel)
