# Writes the test world on Arland (the Game Master world with two F-16s at the western end of the runway, a US spawn
# point and a search radar to be heard by the warning receiver), its mission header, and the entry that puts the F-16
# into the game's list of US vehicles.
#   python -B tools/gen_world.py
import math
import pathlib

ROOT = pathlib.Path(__file__).resolve().parent.parent
PLATFORMS = ("XBOX_ONE", "XBOX_SERIES", "PS4", "PS5", "HEADLESS")

F16 = "{6C2F1A7E9B4D1021}Prefabs/Vehicles/Planes/ISA_FC_F16C.et"
RADAR = "{6C2F1A7E9B4DB450}Prefabs/Radar/ISA_FC_Radar_SA2.et"
SPAWN = "{5A2220DD0C16958B}Prefabs/MP/Spawning/SpawnPoint_US.et"
WORLD_GUID = "{6C2F1A7E9B4DF800}"
MISSION_GUID = "{6C2F1A7E9B4DF801}"
# the vanilla list of US vehicles (same path and id: only the added entry is written)
CATALOG_GUID = "{D83A5EFEEF6CBF61}"
CATALOG = "Configs/EntityCatalog/US/Vehicles_EntityCatalog_US.conf"

# the runway of Arland's airfield, measured from the world file: its middle, its heading and its height
MIDDLE = (1181.5, 2706.9)
HEADING = 75.1
GROUND = 39.05


def at(along, right):
    """a place on the field: metres along the runway eastward from its middle, and to the right of that"""
    a = math.radians(HEADING)
    x = MIDDLE[0] + math.sin(a) * along + math.cos(a) * right
    z = MIDDLE[1] + math.cos(a) * along - math.sin(a) * right
    return "%.1f %.2f %.1f" % (x, GROUND, z)


def put(rel, lines):
    path = ROOT / rel
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text("\n".join(lines) + "\n", encoding="utf-8", newline="\n")


def meta(rel, resource_guid, kind):
    lines = ["MetaFileClass {", ' Name "%s%s"' % (resource_guid, rel), " Configurations {", "  %s PC {" % kind, "  }"]
    for platform in PLATFORMS:
        lines += ["  %s %s : PC {" % (kind, platform), "  }"]
    put(rel + ".meta", lines + [" }", "}"])


world = "Worlds/ISA_FC_Arland.ent"
put(world, ["SubScene {", ' Parent "{77C41EA429B6AC35}worlds/GameMaster/GM_Arland.ent"', "}",
            "Layer default {", " Index 0", "}"])
meta(world, WORLD_GUID, "ENTResourceClass")

layer = []
for name, along, right in (("ISA_FC_Viper1", -580, 7), ("ISA_FC_Viper2", -600, -9)):
    layer += ['Vehicle %s : "%s" {' % (name, F16), " coords %s" % at(along, right), " angleY %s" % HEADING, "}"]
layer += ['SCR_SpawnPoint ISA_FC_SpawnUS : "%s" {' % SPAWN, " coords %s" % at(-575, 22), "}"]
# south of the middle of the runway, well clear of it
layer += ['GenericEntity ISA_FC_SearchRadar : "%s" {' % RADAR, " coords %s" % at(300, 85), "}"]
put("Worlds/ISA_FC_Arland_Layers/default.layer", layer)

mission = "Missions/ISA_FC_Arland.conf"
put(mission, ["SCR_MissionHeader {",
              ' World "%s%s"' % (WORLD_GUID, world),
              ' SystemsConfig "{8DDC2A311929D52F}Configs/Systems/GameMasterSystems.conf"',
              ' m_sName "ISA Flight Core - Arland"',
              ' m_sAuthor "ISA"',
              ' m_sDescription "F-16C Block 52 on the runway of Arland"',
              ' m_sGameMode "Game Master"',
              " m_iPlayerCount 8",
              "}"])
meta(mission, MISSION_GUID, "CONFResourceClass")

put(CATALOG, ["SCR_EntityCatalogMultiList {", " m_aMultiLists {",
              '  SCR_EntityCatalogMultiListEntry "{60569780DE4EE17A}" {', "   m_aEntities {",
              '    SCR_EntityCatalogEntry "{6C2F1A7E9B4DF810}" {',
              '     m_sEntityPrefab "%s"' % F16, "     m_aEntityDataList {",
              '      SCR_EntityCatalogEditorData "{6C2F1A7E9B4DF811}" {', "       m_eValidEditorModes EDIT",
              "      }", "     }", "    }", "   }", "  }", " }", "}"])
put(CATALOG + ".meta", ["MetaFileClass {", ' Name "%s%s"' % (CATALOG_GUID, CATALOG), "}"])
print("world, mission and catalog written; first aircraft at", at(-580, 7))
