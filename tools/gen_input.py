# Writes Configs/System/chimeraInputCommon.conf for the flight controls.
# OUT OF DATE: the file has since gained actions that are not listed here (clicking).
# Do not run this over it.
import pathlib

# action -> (kind, inputs). "press": fires once, "hold": 1 while held, "axis": analogue value
# new actions go at the end, so that the ids of the older ones stay the same
# keys: what is used often stays by the left hand, the rest goes to the right of the keyboard. No number pad
# the user has a Japanese keyboard: KC_LBRACKET is its @ key, KC_RBRACKET its [ key
ACTIONS = [
    ("PitchUp", "hold", ["keyboard:KC_S"]),
    ("PitchDown", "hold", ["keyboard:KC_W"]),
    ("RollLeft", "hold", ["keyboard:KC_A"]),
    ("RollRight", "hold", ["keyboard:KC_D"]),
    ("YawLeft", "hold", ["keyboard:KC_Q", "gamepad0:shoulder_left"]),
    ("YawRight", "hold", ["keyboard:KC_E", "gamepad0:shoulder_right"]),
    ("ThrottleUp", "hold", ["keyboard:KC_LSHIFT", "gamepad0:right_trigger"]),
    ("ThrottleDown", "hold", ["keyboard:KC_LCONTROL", "gamepad0:left_trigger"]),
    ("PitchAxis", "axis", [("gamepad0:left_thumb_vertical-", 1), ("gamepad0:left_thumb_vertical+", -1)]),
    ("RollAxis", "axis", [("gamepad0:left_thumb_horizontal-", -1), ("gamepad0:left_thumb_horizontal+", 1)]),
    ("Brake", "hold", ["keyboard:KC_SPACE"]),
    ("Engine", "press", ["keyboard:KC_HOME"]),
    ("Gear", "press", ["keyboard:KC_PRIOR"]),
    ("Flaps", "press", ["keyboard:KC_NEXT"]),
    ("Airbrake", "press", ["keyboard:KC_B"]),
    ("ParkingBrake", "press", ["keyboard:KC_N"]),
    ("Hud", "press", ["keyboard:KC_INSERT"]),
    ("Trigger", "hold", ["mouse:button0"]),
    ("Release", "hold", ["keyboard:KC_X"]),
    ("MasterAA", "press", ["keyboard:KC_1"]),
    ("MasterAG", "press", ["keyboard:KC_2"]),
    ("Dogfight", "press", ["keyboard:KC_3"]),
    ("MissileOverride", "press", ["keyboard:KC_4"]),
    ("MasterArm", "press", ["keyboard:KC_0"]),
    ("Decoys", "hold", ["keyboard:KC_6"]),
    ("WeaponStep", "press", ["keyboard:KC_V"]),
    ("SubMode", "press", ["keyboard:KC_SEMICOLON"]),
    ("CursorUp", "hold", ["keyboard:KC_UP"]),
    ("CursorDown", "hold", ["keyboard:KC_DOWN"]),
    ("CursorLeft", "hold", ["keyboard:KC_LEFT"]),
    ("CursorRight", "hold", ["keyboard:KC_RIGHT"]),
    ("Designate", "press", ["keyboard:KC_U"]),
    ("Reject", "press", ["keyboard:KC_O"]),
    ("TargetStep", "hold", ["keyboard:KC_MINUS"]),
    ("RadarMode", "press", ["keyboard:KC_EQUALS"]),
    ("Azimuth", "press", ["keyboard:KC_COMMA"]),
    ("Bars", "press", ["keyboard:KC_PERIOD"]),
    ("AntennaUp", "hold", ["keyboard:KC_RBRACKET"]),
    ("AntennaDown", "hold", ["keyboard:KC_LBRACKET"]),
    ("Rearm", "press", ["keyboard:KC_DELETE"]),
    ("UiPick", "hold", ["mouse:button0"]),
    ("Lase", "hold", ["keyboard:KC_END"]),
    ("Soi", "press", ["keyboard:KC_RSHIFT"]),
    ("Snowplow", "press", ["keyboard:KC_APOSTROPHE"]),     # the : key
    ("PodStandby", "press", ["keyboard:KC_SLASH"]),
]

# only on the rearming screen; everything else works only in the cockpit
SCREEN = ["UiPick"]

n = 0


def guid():
    global n
    n += 1
    return "{6C2F1A7E9B4D%04X}" % (0x8000 + n)


out = ["ActionManager {", " Actions {"]
for name, kind, inputs in ACTIONS:
    out.append("  Action ISA_FC_%s {" % name)
    if kind == "axis":
        out.append("   Type AnalogRelative")
    out += ['   InputSource InputSourceSum "%s" {' % guid(), "    Sources {"]
    for item in inputs:
        key, mult = item if kind == "axis" else (item, 1)
        out.append('     InputSourceValue "%s" {' % guid())
        if kind == "press":
            out.append('      FilterPreset "click"')
        out.append('      Input "%s"' % key)
        flt = "InputFilterDown" if kind == "press" else "InputFilterValue"
        out.append('      Filter %s "%s" {' % (flt, guid()))
        if mult != 1:
            out.append("       Multiplier %d" % mult)
        out += ["      }", "     }"]
    out += ["    }", "   }", "  }"]
out += [" }", " Contexts {", "  ActionContext ISA_FC_FlightContext {", "   Priority 100", "   Flags 2", "   ActionRefs {"]
out += ['    "ISA_FC_%s"' % a[0] for a in ACTIONS if a[0] not in SCREEN]
out += ["   }", "  }", "  ActionContext ISA_FC_RearmContext {", "   Priority 100", "   ActionRefs {"]
out += ['    "ISA_FC_%s"' % name for name in SCREEN]
out += ["   }", "  }"]
# on foot, with the binoculars
out += ["  ActionContext ISA_FC_LaseContext {", "   Priority 20", "   Flags 2", "   ActionRefs {", '    "ISA_FC_Lase"',
        "   }", "  }", " }", "}", ""]

p = pathlib.Path(__file__).resolve().parent.parent / "Configs/System/chimeraInputCommon.conf"
p.parent.mkdir(parents=True, exist_ok=True)
p.write_text("\n".join(out), encoding="utf-8", newline="\n")

# without this meta (vanilla GUID) the game does not merge the actions into its input config
p.with_name(p.name + ".meta").write_text(
    'MetaFileClass {\n Name "{795184CF9AD764DB}Configs/System/chimeraInputCommon.conf"\n}\n', encoding="utf-8", newline="\n")
print("wrote", p)
