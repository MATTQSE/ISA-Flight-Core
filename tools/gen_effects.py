# Writes the jet's particle effects, Particles/Jet/*.ptc (+ .meta). All use materials of the game.
# Effect axes are the aircraft's: x right, y up, z forward. ISA_FC_Effects.c scales birth rate, size and the
# offsets from there.
import math
import pathlib
import random

ROOT = pathlib.Path(__file__).resolve().parent.parent
FOLDER = "Particles/Jet/"
NL = chr(10)
GLOW = "{4392655F611C4B81}Particles/_Materials/Fire/Explosion_Base_03_Rocket.emat"
CLOUD = "{B6B47613FF3B9485}Particles/_Materials/Gas/Smoke_heavy_white_sheet.emat"
PUFF = "{6717581547F2F2B2}Particles/_Materials/Gas/Smoke_Cloud_Anim_2.emat"
# a soft round dot added to what is behind it: our own, over the game's glow picture
SOFT = "{6C2F1A7E9B4DD140}Particles/Jet/ISA_FC_Soft.emat"
random.seed(16)


def number(v):
    return "%g" % round(v, 4)


def emitter(name, fields, curves):
    lines = ["  EmitterDef %s {" % name]
    for key, value in fields:
        if isinstance(value, tuple):
            value = " ".join(number(a) for a in value)
        elif isinstance(value, float):
            value = number(value)
        lines.append("   %s %s" % (key, value))
    for key, values in curves:
        lines += ["   %s {" % key, "    " + " ".join(number(a) for a in values), "   }"]
    return lines + ["  }"]


def still(name, offset, size, colour, glow, alpha=1.0, material=GLOW, jitter=0.12):
    """one glowing sprite that stays where it is on the aircraft, renewed all the time"""
    fields = [("ShapeType", "Point"), ("ShapeSize", (0.01, 0.01, 0.01)), ("MaxNum", 1), ("BirthRate", 200),
              ("Offset", offset), ("LocalTransform", 1), ("LodMin", 0), ("LodMax", 2), ("Material", '"%s"' % material),
              ("SizeMultiplier", float(size)), ("SizeRND", float(size * jitter)), ("RandomAngle", 1), ("Velocity", 0),
              ("RandomFrame", 1), ("Lifetime", 0.04), ("LifetimeRND", 0), ("EmittingTime", 1), ("Repeat", 1)]
    curves = [("Color", (0,) + colour), ("Emissivity", (0, glow)), ("AlphaMast", (0, alpha))]
    return emitter(name, fields, curves)


def drift(name, rate, per_metre, most, size, grow, life, colour, alpha, material=CLOUD, spread=0.0, local=0,
          offset=(0, 0, 0), glow=0.0, once=None, speed=0.0):
    """puffs left behind in the air"""
    fields = [("ShapeType", "Sphere"), ("ShapeSize", (spread, spread, spread)), ("ConeAngle", (360, 360, 0)),
              ("MaxNum", most), ("BirthRate", rate), ("BirthRateVel", float(per_metre)), ("Offset", offset),
              ("LocalTransform", local), ("LodMin", 0), ("LodMax", 2), ("Material", '"%s"' % material),
              ("SizeMultiplier", float(size)), ("SizeRND", float(size * 0.25)), ("RandomRotDir", 1), ("RandomAngle", 1),
              ("RotMultiplier", 10), ("Velocity", float(speed)), ("AirResistance", 0.4), ("WindInfluence", 0.3),
              ("ParentVelRelToAir", 0), ("GravityMultiply", 0), ("RandomFrame", 1), ("Lifetime", float(life)),
              ("LifetimeRND", float(life * 0.2)), ("EmittingTime", float(once or 1)), ("Repeat", 0 if once else 1)]
    curves = [("Color", (0,) + colour), ("Alpha", (0, 0, 0.08, alpha, 0.5, alpha * 0.6, 1, 0)),
              ("Size", (0, 1.0 / grow, 1, 1)), ("Emissivity", (0, glow))]
    return emitter(name, fields, curves)


def along(points, f):
    """the value at f of a list of (place, value...) knots"""
    for a, b in zip(points, points[1:]):
        if f <= b[0]:
            t = (f - a[0]) / (b[0] - a[0])
            return tuple(p + (q - p) * t for p, q in zip(a[1:], b[1:]))
    return tuple(points[-1][1:])


def burner():
    """the F100's flame: a long, thin, see-through plume as wide as the nozzle's mouth, blue-violet at the root,
    pale orange further aft and fading to a dull red. Soft round sprites set close enough to run into one another"""
    out = []
    steps = 64
    for i in range(steps):
        f = i / (steps - 1)
        z = -0.05 - 6.2 * f
        size, glow, alpha = along(((0, 1.05, 3.2, 0.20), (0.18, 0.92, 2.8, 0.17), (0.55, 0.70, 1.9, 0.12),
                                   (1, 0.30, 0.8, 0.03)), f)
        colour = along(((0, 0.36, 0.42, 1.0), (0.16, 0.62, 0.45, 0.95), (0.34, 1.0, 0.55, 0.40), (0.7, 1.0, 0.42, 0.20),
                        (1, 0.75, 0.22, 0.12)), f)
        out += still("flame%d" % i, (0, 0, z), size, colour, glow, alpha, SOFT, 0.06)
    # the hot core running down the middle of the first third
    for i in range(18):
        f = i / 17.0
        out += still("core%d" % i, (0, 0, -0.1 - 2.2 * f), 0.52 - 0.26 * f, (0.80, 0.76, 1.0 - 0.3 * f), 6 - 4 * f,
                     0.40 - 0.28 * f, SOFT, 0.05)
    # the light it throws on the ground and the airframe
    light = [("MaxNum", 1), ("BirthRate", 20), ("Offset", (0, 0, -1.2)), ("LocalTransform", 1), ("LodMin", 0),
             ("LodMax", 2), ("Material", '"%s"' % SOFT), ("SizeMultiplier", 0.05), ("Velocity", 0),
             ("Lifetime", 0.06), ("EmittingTime", 1), ("Repeat", 1), ("EnableLight", 1), ("MaxLV", 5), ("RelativeLV", 1)]
    out += emitter("light", light, [("LightColorMast", (0, 1, 0.55, 0.3)), ("LightIntensityMast", (0, 1, 1, 1))])
    return out


def diamonds():
    """shock diamonds: where the exhaust is squeezed again and again it flares into a flat bright disc with a hot
    middle, each fainter than the last and a little closer to it"""
    out = []
    z = -0.60
    gap = 0.66
    for i in range(7):
        fade = 1 - i / 8.0
        wide = 0.50 - 0.035 * i
        # the disc across the flow, as a ring of small sprites, and its middle, drawn out along the flow
        for k in range(6):
            a = math.pi * 2 * k / 6
            out += still("disc%d_%d" % (i, k), (math.cos(a) * wide * 0.18, math.sin(a) * wide * 0.18, z), wide * 0.42,
                         (1.0, 0.62, 0.38), 7 * fade, 0.55 * fade, SOFT, 0.04)
        out += still("heart%d" % i, (0, 0, z), wide * 0.46, (1.0, 0.92, 0.76), 14 * fade, 0.90 * fade, SOFT, 0.04)
        for k, (along_, share) in enumerate(((0.10, 0.34), (0.19, 0.22), (-0.09, 0.30))):
            out += still("point%d_%d" % (i, k), (0, 0, z - along_), wide * share, (1.0, 0.80, 0.62), 8 * fade,
                         0.70 * fade, SOFT, 0.04)
        z -= gap
        gap *= 0.95
    return out


def nozzle():
    """deep in the pipe: the flame holder's gutters glowing orange. The offsets are from the nozzle's mouth to the
    rings of the model, 1.3 m in"""
    out = still("inside", (0, 0, 1.25), 0.8, (1.0, 0.40, 0.12), 2.0, 0.30, SOFT)
    for ring, radius, count, size in (("outer", 0.41, 20, 0.14), ("middle", 0.29, 16, 0.13), ("inner", 0.17, 10, 0.11)):
        for k in range(count):
            a = math.pi * 2 * k / count
            out += still("%s%d" % (ring, k), (math.cos(a) * radius, math.sin(a) * radius, 1.31), size,
                         (1.0, 0.55, 0.18), 4.0, 0.45, SOFT, 0.15)
    return out


def cone():
    """a thin disc of cloud standing round the fuselage, opening aft"""
    out = []
    n = 0
    for radius, back, size, count in ((1.5, 0.0, 1.5, 14), (2.5, -0.9, 1.9, 20), (3.4, -1.9, 2.0, 24)):
        for i in range(count):
            a = 2 * math.pi * (i + random.random() * 0.3) / count
            offset = (math.cos(a) * radius, math.sin(a) * radius * 0.85, back)
            out += still("ring%d" % n, offset, size, (0.93, 0.95, 0.97), 0, 0.10, CLOUD, 0.3)
            n += 1
    return out


def strake(side):
    """the sheet of vapour that stands over the strake and the wing's root when pulling hard"""
    out = []
    n = 0
    for row in range(7):
        f = row / 6.0
        for across in range(1 + int(3 * f)):
            offset = (side * (0.55 * f * across + random.random() * 0.15), 0.12 + 0.5 * f + random.random() * 0.1,
                      1.6 - 4.2 * f + random.random() * 0.3)
            out += still("vapour%d" % n, offset, 0.5 + 1.1 * f, (0.94, 0.95, 0.97), 0, 0.24 - 0.14 * f, CLOUD, 0.35)
            n += 1
    return out


ROCKET_FIRE = "{4392655F611C4B81}Particles/_Materials/Fire/Explosion_Base_03_Rocket.emat"
JET_FIRE = "{E6D017C82E09CA29}Particles/_Materials/Fire/Muzzle_Front.emat"


def flash_part(name, back, size, material, rate, colour, glow, extra=()):
    """a part of a rocket's flame: lives for a moment and is renewed as long as the motor burns, riding with it"""
    fields = [("ShapeType", "Point"), ("ShapeSize", (0.02, 0.02, 0.02)), ("MaxNum", 1), ("BirthRate", rate),
              ("Offset", (0, 0, -back)), ("LocalTransform", 1), ("LodMin", 0), ("LodMax", 2),
              ("Material", '"%s"' % material), ("SizeMultiplier", float(size)), ("SizeRND", float(size * 0.3)),
              ("RandomAngle", 1), ("RandomRotDir", 0), ("Velocity", 0), ("AnimOnce", 0), ("RandomFrame", 1),
              ("Lifetime", 0.03), ("LifetimeRND", 0), ("EmittingTime", 1), ("Repeat", 1)] + list(extra)
    return emitter(name, fields, [("Color", (0,) + colour), ("Emissivity", (0, glow)), ("AlphaMast", (0, 1))])


def missile():
    """The motor of an air launched missile, after the naval mod's rocket trail (ISA Naval Core, gen_trail.py) made
    to the size of a 13 to 25 cm motor: a short white-hot flame at the nozzle and a trail of white smoke left hanging
    in the air. The script stops it when the motor burns out; the smoke already in the air stays"""
    out = flash_part("halo", 0.35, 0.9, ROCKET_FIRE, 1000, (1, 1, 1, 1), 12)
    out += flash_part("flare", 0.8, 1.5, ROCKET_FIRE, 1000, (1, 0.95, 0.85, 1), 10)
    out += flash_part("jet", 1.1, 2.6, JET_FIRE, 5000, (1, 0.75, 0.2, 1), 14,
                      [("Angles", (90, 0, 0)), ("ScaleX", 0.35), ("BillboardingType", "LockedAxis")])
    out += flash_part("tail", 2.2, 2.2, JET_FIRE, 5000, (1, 0.6, 0.15, 1), 10,
                      [("Angles", (90, 0, 0)), ("ScaleX", 0.3), ("BillboardingType", "LockedAxis")])
    light = [("MaxNum", 1), ("BirthRate", 20), ("Offset", (0, 0, -0.8)), ("LocalTransform", 1), ("LodMin", 0),
             ("LodMax", 2), ("Material", '"%s"' % SOFT), ("SizeMultiplier", 0.05), ("Velocity", 0),
             ("Lifetime", 0.06), ("EmittingTime", 1), ("Repeat", 1), ("EnableLight", 1), ("MaxLV", 7), ("RelativeLV", 1)]
    out += emitter("light", light, [("LightColorMast", (0, 1, 0.62, 0.25)), ("LightIntensityMast", (0, 1, 1, 1))])
    # the trail: so much smoke per metre flown, puffs that swell and drift with the wind
    # the missile is moved by the script, not by physics: the emitter has no speed of its own (BirthRateVel gives
    # nothing) and jumps some ten metres a frame. So the puffs are born anywhere along a box that long behind the
    # nozzle, at a rate the script sets from the speed
    smoke = [("ShapeType", "Box"), ("ShapeSize", (0.3, 0.3, 12)), ("ConeAngle", (360, 10, 40)), ("MaxNum", 4000),
             ("BirthRate", 250), ("BirthRateRND", 0), ("BirthRateVel", 0), ("Offset", (0, 0, -8)),
             ("LocalTransform", 0), ("LodMin", 0), ("LodMax", 2), ("Material", '"%s"' % CLOUD),
             ("SizeMultiplier", 4.0), ("SizeRND", 1.4), ("RotMultiplier", 30), ("RotRND", 60), ("RandomRotDir", 1),
             ("RandomAngle", 1), ("FlipU", "Random"), ("Velocity", 3), ("VelocityRND", 2), ("VelAffect", 0.02),
             ("AirResistance", 0.05), ("AirResistanceRND", 5), ("WindInfluence", 0.5), ("ParentVelRelToAir", 0),
             ("GravityMultiply", 0.01), ("AnimOnce", 1), ("AnimFPS", 5), ("LifetimeByAnim", 0), ("RandomFrame", 1),
             ("Lifetime", 12), ("LifetimeRND", 2), ("EmittingTime", 120), ("Repeat", 0)]
    out += emitter("Smoke_Trail", smoke, [("Color", (0, 1, 1, 1)), ("Alpha", (0, 0, 0.02, 1, 0.6, 0.8, 1, 0)),
                                          ("RotationSpeed", (0, 1, 1, 0.2)), ("Size", (0, 0.3, 0.12, 0.5, 0.45, 0.78, 1, 1)),
                                          ("AlphaMast", (0, 0.7, 0.3, 0.3, 1, 0))])
    return out


def flare():
    """an MJU-7 flare: a white-hot ball, its light on what is near, a thick white smoke trail. The script moves it
    (ISA_FC_Flares) with its z along its way and stops it when it has burnt out"""
    out = still("core", (0, 0, 0), 2.4, (1, 0.97, 0.9, 1), 18, 1.0, GLOW, 0.3)
    out += still("halo", (0, 0, 0), 5.0, (1, 0.85, 0.55, 1), 6, 0.5, SOFT, 0.2)
    light = [("MaxNum", 1), ("BirthRate", 20), ("LocalTransform", 1), ("LodMin", 0), ("LodMax", 2),
             ("Material", '"%s"' % SOFT), ("SizeMultiplier", 0.05), ("Velocity", 0), ("Lifetime", 0.06),
             ("EmittingTime", 1), ("Repeat", 1), ("EnableLight", 1), ("MaxLV", 8), ("RelativeLV", 1)]
    out += emitter("light", light, [("LightColorMast", (0, 1, 0.9, 0.7)), ("LightIntensityMast", (0, 1, 1, 1))])
    smoke = [("ShapeType", "Box"), ("ShapeSize", (0.2, 0.2, 4)), ("ConeAngle", (360, 360, 0)), ("MaxNum", 1500),
             ("BirthRate", 160), ("BirthRateVel", 0), ("Offset", (0, 0, -2)), ("LocalTransform", 0), ("LodMin", 0),
             ("LodMax", 2), ("Material", '"%s"' % CLOUD), ("SizeMultiplier", 2.4), ("SizeRND", 0.8),
             ("RandomRotDir", 1), ("RandomAngle", 1), ("RotMultiplier", 20), ("Velocity", 0.8), ("AirResistance", 0.4),
             ("WindInfluence", 0.6), ("ParentVelRelToAir", 0), ("GravityMultiply", 0), ("RandomFrame", 1),
             ("Lifetime", 7), ("LifetimeRND", 1.5), ("EmittingTime", 60), ("Repeat", 0)]
    out += emitter("trail", smoke, [("Color", (0, 0.96, 0.96, 0.97)), ("Alpha", (0, 0, 0.03, 0.8, 0.5, 0.5, 1, 0)),
                                    ("Size", (0, 0.25, 0.3, 0.6, 1, 1))])
    return out


def chaff():
    """a bundle of chaff bursting behind the aircraft: a faint grey glitter that spreads and hangs"""
    return drift("cloud", 400, 0, 60, 3.0, 4.0, 4.0, (0.75, 0.76, 0.8), 0.35, PUFF, 1.0, once=0.15, speed=6)


def touchdown():
    """the tyres touching the runway faster than they turn: a burst of white-grey rubber smoke left on the runway"""
    out = drift("burst", 280, 0, 150, 4.2, 3.5, 4.0, (0.80, 0.80, 0.82), 0.60, PUFF, 0.35, once=0.45, speed=2.5)
    out += drift("rubber", 120, 0, 60, 2.2, 2.5, 2.2, (0.45, 0.44, 0.44), 0.45, PUFF, 0.15, once=0.25, speed=1.2)
    return out


def spray():
    """the sea whipped up under a jet flying very low: mist thrown up behind where the aircraft passes. The script
    keeps the effect on the water under it"""
    out = drift("mist", 120, 0.6, 2500, 7.0, 3.0, 3.5, (0.90, 0.93, 0.96), 0.45, CLOUD, 3.0, speed=7)
    out += drift("sheet", 60, 0.3, 1200, 3.0, 2.0, 1.6, (0.95, 0.97, 1.0), 0.55, PUFF, 1.5, speed=10)
    return out


def lamp(colour, size, glow, along=0.0):
    """the bulb of an outside light as it is seen: a glowing dot (with along, a strip of them). The script turns
    its birth rate to 0 to put it out; each sprite lives only a moment"""
    out = []
    count = 1 if along == 0 else 4
    for i in range(count):
        z = 0 if count == 1 else along * (i / (count - 1) - 0.5)
        out += still("bulb%d" % i, (0, 0, z), size, colour, glow, 1.0, SOFT, 0.03)
    return out


EFFECTS = (
    ("Burner", burner()),
    ("Diamonds", diamonds()),
    ("Nozzle", nozzle()),
    # the F100 leaves little smoke: only a faint brown haze at full dry power
    ("Smoke", drift("haze", 8, 0.12, 500, 2.0, 3.0, 2.5, (0.30, 0.28, 0.26), 0.07, PUFF)),
    ("Contrail", drift("ice", 6, 0.22, 5000, 7.0, 4.0, 35, (0.95, 0.96, 0.98), 0.45, CLOUD, 0.2)),
    ("StartPuff", drift("fuel", 40, 0, 120, 1.6, 4.0, 3.5, (0.75, 0.75, 0.76), 0.35, PUFF, 0.4, once=1.6, speed=4)),
    ("Vortex", drift("core", 60, 1.6, 900, 0.55, 2.2, 0.5, (0.94, 0.95, 0.97), 0.30)),
    ("StrakeLeft", strake(-1)),
    ("StrakeRight", strake(1)),
    ("Cone", cone()),
    ("Tyre", touchdown()),
    ("Missile", missile()),
    ("Spray", spray()),
    ("LampRed", lamp((1.0, 0.06, 0.04), 0.30, 14)),
    ("LampGreen", lamp((0.10, 1.0, 0.35), 0.30, 14)),
    ("LampWhite", lamp((1.0, 0.97, 0.90), 0.30, 14)),
    ("LampForm", lamp((0.55, 1.0, 0.30), 0.16, 4, 0.6)),
    ("LampStrobe", lamp((1.0, 1.0, 1.0), 0.70, 40)),
    ("Flare", flare()),
    ("Chaff", chaff()),
)


def write(rel, lines):
    path = ROOT / rel
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(NL.join(lines) + NL, encoding="utf-8", newline=NL)


write(FOLDER + "ISA_FC_Soft.emat", ["Particle {",
      ' AlbedoMap "{8E8D09E6F3B55FBD}Particles/_Textures/Glow_01_BCA.edds"', " Emissive 1 1 1 0", " EmissiveLV 12",
      " AlphaToEmissiveLV FromAlphaCurves", " BlendMode Additive_AlphaModulate", " SphereSizeMultiplier 0",
      " Softness 0.3", "}"])
soft = ["MetaFileClass {", ' Name "%s"' % SOFT, " Configurations {", "  EMATResourceClass PC {", "  }"]
for platform in ("XBOX_ONE", "XBOX_SERIES", "PS4", "PS5", "HEADLESS"):
    soft += ["  EMATResourceClass %s : PC {" % platform, "  }"]
write(FOLDER + "ISA_FC_Soft.emat.meta", soft + [" }", "}"])

for index, (name, body) in enumerate(EFFECTS):
    rel = "%sISA_FC_%s.ptc" % (FOLDER, name)
    write(rel, ["EffectDef {", " Version 2", " Emitters {"] + body + [" }", "}"])
    resource_guid = "{6C2F1A7E9B4D%04X}" % (0xD100 + index)
    meta = ["MetaFileClass {", ' Name "%s%s"' % (resource_guid, rel), " Configurations {", "  PTCResourceClass PC {", "  }"]
    for platform in ("XBOX_ONE", "XBOX_SERIES", "PS4", "PS5", "HEADLESS"):
        meta += ["  PTCResourceClass %s : PC {" % platform, "  }"]
    write(rel + ".meta", meta + [" }", "}"])
print("effects written:", len(EFFECTS))
