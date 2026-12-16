"""Numbers of the F-16C shared by the model (gen_f16_model.py), its textures (gen_f16_assets.py) and the
configuration (gen_configs.py). Metres in the aircraft's own frame: x right, y up, z forward; the centre of gravity
is at (0, 1.8, 0) and the ground under the standing aircraft at y = 0.2.
"""
import json
import math
import os

FOLDER = "Assets/Vehicles/Planes/F16C"
PART_PREFABS = "Prefabs/Vehicles/Planes/F16C"
GUID_BASE = 0xE000
PARKED = 45                      # id number of the still model of all moving parts

GROUND = 0.2
EYE = (0.0, 2.893, 4.362)        # the pilot's eye: FlightGear's own cockpit view (f16-base.xml), in the aircraft's frame
SEAT_BELOW_EYE = 0.87            # origin to eye, sitting. Larger sits her lower: at 0.79 the view was too high
SEAT_ASIDE = 0.011               # the head of the sitting pose is this far left of the seat point

# the views the exterior is painted in, pixels per metre and the corner of each
PPM = 200.0
ZMIN, ZMAX = -6.8, 9.2
XMIN, XMAX = -5.12, 5.12
YMIN, YMAX = 0.20, 5.32


def wing_le(x):
    """The leading edge, swept 40 degrees."""
    return -1.16 + (4.65 - abs(x)) * math.tan(math.radians(40.0))


WING_TE = -2.30
WING_Y = 1.95
LEF = (1.50, 4.55)               # span of the leading edge flap
FLAPERON = (1.22, 3.45)
FLAPERON_CHORD = 0.62


def lef_chord(x):
    return 0.40 - (abs(x) - LEF[0]) / (LEF[1] - LEF[0]) * 0.14


MUZZLE = (-0.84, 2.095, 2.55)

# where the stores hang, by station of gen_configs.STATIONS: label -> position
STATIONS = {
    "1": (-4.88, 1.90, -1.45), "2": (-3.95, 1.60, -1.30), "3": (-2.90, 1.52, -1.00), "4": (-1.85, 1.46, -0.70),
    "5L": (-0.48, 0.86, 2.30), "5": (0.0, 0.94, -0.40), "5R": (0.48, 0.86, 2.30), "6": (1.85, 1.46, -0.70), "7": (2.90, 1.52, -1.00),
    "8": (3.95, 1.60, -1.30), "9": (4.88, 1.90, -1.45),
}

_T = math.tan(math.radians(10.0))
_LEF_AXIS = (LEF[1] - LEF[0], 0.0, (wing_le(LEF[1]) - lef_chord(LEF[1])) - (wing_le(LEF[0]) - lef_chord(LEF[0])))

# The moving parts: name, hinge, axis, and degrees per unit of what drives them.
# A positive angle about +x lifts a trailing edge, droops a leading edge and swings a leg aft.
def turn(v, axis, degrees):
    """v turned about axis as the script in game turns it."""
    n = math.sqrt(sum(a * a for a in axis))
    k = [a / n for a in axis]
    c, s = math.cos(math.radians(degrees)), math.sin(math.radians(degrees))
    along = sum(a * b for a, b in zip(k, v))
    cross = (k[1] * v[2] - k[2] * v[1], k[2] * v[0] - k[0] * v[2], k[0] * v[1] - k[1] * v[0])
    return tuple(v[i] * c + cross[i] * s + k[i] * along * (1 - c) for i in range(3))


def _leg(side):
    """A main leg folds forward and inward into the belly: (axis, degrees) of the one turn that takes the axle there,
    and the twist about the leg that lays the wheel as flat as it goes."""
    down = (side * 0.56, -0.85, 0.0)
    stowed = (side * -0.27, 0.16, 0.95)

    def unit(v):
        n = math.sqrt(sum(a * a for a in v))
        return tuple(a / n for a in v)

    a, b = unit(down), unit(stowed)
    axis = unit((a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]))
    angle = math.degrees(math.acos(sum(p * q for p, q in zip(a, b))))
    flat = max(range(-180, 181), key=lambda t: (round(abs(turn(turn((1, 0, 0), a, t), axis, angle)[1]), 3), -abs(t)))
    return tuple(round(v, 4) for v in axis), round(angle, 2), tuple(round(v, 4) for v in a), flat


_LEG_L, _LEG_R = _leg(-1), _leg(1)

PARTS = [
    ("StabL", (-1.02, 1.93, -5.00), (1.0, _T, 0.0), {"pitch": 21, "roll": -5}),
    ("StabR", (1.02, 1.93, -5.00), (1.0, -_T, 0.0), {"pitch": 21, "roll": 5}),
    ("FlaperonL", (-2.33, WING_Y, WING_TE + FLAPERON_CHORD), (1.0, 0.0, 0.0), {"roll": -20, "flaps": -20}),
    ("FlaperonR", (2.33, WING_Y, WING_TE + FLAPERON_CHORD), (1.0, 0.0, 0.0), {"roll": 20, "flaps": -20}),
    # the left axis runs from the tip in to the root, so that it too points to the right
    ("LefL", (-LEF[0], WING_Y, wing_le(LEF[0]) - lef_chord(LEF[0])), (_LEF_AXIS[0], 0.0, -_LEF_AXIS[2]),
     {"aoa": 1.38, "min": -2, "max": 25}),
    ("LefR", (LEF[0], WING_Y, wing_le(LEF[0]) - lef_chord(LEF[0])), _LEF_AXIS, {"aoa": 1.38, "min": -2, "max": 25}),
    ("Rudder", (0.0, 3.00, -4.72), (0.0, 1.0, -0.45), {"yaw": -28}),
    ("BrakeUpper", (0.0, 1.95, -4.72), (1.0, 0.0, 0.0), {"airbrake": 43}),
    ("BrakeLower", (0.0, 1.95, -4.72), (1.0, 0.0, 0.0), {"airbrake": -43}),
    ("NoseGear", (0.0, 1.12, 3.20), (1.0, 0.0, 0.0), {"retract": 106, "gear": True}),
    ("MainGearL", (-0.62, 1.40, -0.80), _LEG_L[0], {"retract": _LEG_L[1], "gear": True}),
    ("MainGearR", (0.62, 1.40, -0.80), _LEG_R[0], {"retract": _LEG_R[1], "gear": True}),
    ("NoseDoor", (0.26, 1.115, 2.70), (0.0, 0.0, 1.0), {"door": 92}),
    ("MainDoors", (-0.11, 1.235, 0.10), (0.0, 0.0, 1.0), {"door": 92}),
    # idle at the back, full power forward; the side stick senses force and hardly moves, so it stays
    # the hinge is FlightGear's throttle.xml's
    ("Throttle", (-0.491, 2.155, 4.547), (1.0, 0.0, 0.0), {"throttle": 26, "offset": -13}),
]

# The rudder pedals, hinged at the floor; the right one goes forward for right rudder. The real ones sense force
# and travel very little. Their ids follow the switches' parts, so the ids already imported do not move
PEDALS = [
    # hinged where FlightGear's rudder_pedals.xml turns them for the brakes
    ("PedalL", (-0.124, 2.195, 5.247), (1.0, 0.0, 0.0), {"pilotControl": True, "pedalSlide": -0.018, "brake": 10}),
    ("PedalR", (0.122, 2.195, 5.247), (1.0, 0.0, 0.0), {"pilotControl": True, "pedalSlide": 0.018, "brake": 10}),
]


# What hangs on the legs and what came later: their ids follow the pedals', so the ids already imported do not move.
# "parent" is the part they ride on; "spin" the radius of a wheel that rolls
WHEELS = [
    ("MainWheelL", (-1.18, 0.55, -0.80), _LEG_L[2], {"parent": "MainGearL", "retract": _LEG_L[3], "spin": 0.35,
                                                    "gear": True}),
    ("MainWheelR", (1.18, 0.55, -0.80), _LEG_R[2], {"parent": "MainGearR", "retract": _LEG_R[3], "spin": 0.35,
                                                    "gear": True}),
    ("NoseFork", (0.0, 0.66, 3.20), (0.0, 1.0, 0.0), {"parent": "NoseGear", "retract": 90, "steer": 30, "gear": True}),
    ("NoseWheel", (0.0, 0.43, 3.20), (1.0, 0.0, 0.0), {"parent": "NoseFork", "spin": 0.23, "gear": True}),
    ("MainDoorR", (0.11, 1.235, 0.10), (0.0, 0.0, 1.0), {"door": -92}),
    ("Bays", (0.0, 1.20, 0.0), (1.0, 0.0, 0.0), {}),
]


# The engine: the fan seen down the intake, the turbine seen up the jet pipe, and the nozzle. A petal is drawn once
# and hung "ring" times round the axis; "nozzle" is its degrees from shut to wide open, "turns" deg/s at full rpm.
# Their numbers are given, as the ids from E800 to E8FF are taken by the textures and materials
NOZZLE_Y, NOZZLE_HINGE, NOZZLE_Z = 1.965, 0.565, -5.05
ENGINE = [
    (31, "Fan", (0.0, 1.44, 2.45), (0.0, 0.0, 1.0), {"turns": 150}),
    (42, "Turbine", (0.0, NOZZLE_Y, -3.80), (0.0, 0.0, 1.0), {"turns": -130}),
    (40, "PetalFlap", (0.0, NOZZLE_Y + NOZZLE_HINGE, NOZZLE_Z), (1.0, 0.0, 0.0),
     {"offset": -15.5, "nozzle": 14.5, "ring": 15}),
    (41, "PetalSeal", (0.0, NOZZLE_Y + NOZZLE_HINGE, NOZZLE_Z), (1.0, 0.0, 0.0),
     {"offset": -15.5, "nozzle": 14.5, "ring": 15, "phase": 12}),
]


# The arresting hook for emergencies, under the belly: "hook" is its degrees from stowed to down, where the shoe
# reaches the runway
HOOK = [
    (46, "Hook", (0.0, 1.40, -2.75), (1.0, 0.0, 0.0), {"hook": -42}),
]




# ---- The outside is the free model "F-16 Fighting Falcon Fighter Jet" since 2026-12 (gen_f16_exterior.py). Its
# control surfaces are cut along these hinge lines and keep the ids of the ones above; its gear is one part shown
# while the gear is out, and its shut doors one shown while it is up. The drawn legs, wheels, doors, bays, engine
# parts, speed brakes and hook of gen_f16_model.py are left out
# The bones and empties of the user's F-16.blend (D:/Blender/Projects/Arma Reforger/F-16C, 2026-12-13) in the
# aircraft's frame: x right, y up, z forward; the blend is metres with y forward, z up, placed with EXT_LIFT/EXT_SHIFT_Z.
# Each moving surface is its own object there and turns about the line of its bone: head and direction
EXT_LIFT, EXT_SHIFT_Z = 1.931, -1.52


def ext_place(x, y, z):
    """A point of the blend in the aircraft's frame."""
    return (x, z + EXT_LIFT, y + EXT_SHIFT_Z)


def _unit(v):
    n = math.sqrt(sum(a * a for a in v))
    return tuple(a / n for a in v)


def _on_line(head, direction, x):
    """The point of a hinge line at a given distance out from the middle."""
    t = (x - head[0]) / direction[0]
    return tuple(round(head[i] + direction[i] * t, 4) for i in range(3))


def _mirror(axis):
    """The axis of the left one: mirrored, and turned to point right as all axes do, so the same angle moves both alike"""
    return (axis[0], -axis[1], -axis[2])


_FLAPERON = (ext_place(0.104, -0.004, 0.067), _unit((0.988, 0.010, -0.155)))
_LEF = (ext_place(0.803, 2.590, 0.099), _unit((0.805, 0.007, -0.593)))
_STAB = (ext_place(0.877, -3.227, 0.024), (1.0, 0.0, 0.0))
EXT_RUDDER = (ext_place(0, -3.162, 1.145), ext_place(0, -4.494, 3.054))      # front edge of the rudder, bottom and top
_EXT_RUD = _unit(tuple(EXT_RUDDER[1][i] - EXT_RUDDER[0][i] for i in range(3)))
_FLAP_AT = _on_line(_FLAPERON[0], _FLAPERON[1], 2.26)
_LEF_AT = _on_line(_LEF[0], _LEF[1], 2.95)
_STAB_AT = _on_line(_STAB[0], _STAB[1], 1.90)


def _left(point):
    return (-point[0], point[1], point[2])


EXTERIOR = {
    "StabL": (_left(_STAB_AT), _mirror(_STAB[1]), {"pitch": 21, "roll": -5}),
    "StabR": (_STAB_AT, _STAB[1], {"pitch": 21, "roll": 5}),
    "FlaperonL": (_left(_FLAP_AT), _mirror(_FLAPERON[1]), {"roll": -20, "flaps": -20}),
    "FlaperonR": (_FLAP_AT, _FLAPERON[1], {"roll": 20, "flaps": -20}),
    "LefL": (_left(_LEF_AT), _mirror(_LEF[1]), {"aoa": 1.38, "min": -2, "max": 25}),
    "LefR": (_LEF_AT, _LEF[1], {"aoa": 1.38, "min": -2, "max": 25}),
    "Rudder": (EXT_RUDDER[0], _EXT_RUD, {"yaw": -28}),
}
# The gear of the blend folds as the F-16's does: each main leg forward and inward into the belly about the top of its
# strut, its wheel laid flat; the nose leg aft into the intake. Its bones are the axles, so the pivots are read off the
# struts. The doors are left as they were: shown open with the gear out (part Gear) and shut once it is up
# (GearDoors), since the blend's door bones do not turn its open doors onto its shut ones
_MAIN_PIVOT = ext_place(0.58, 0.734, -0.72)
_MAIN_AXLE = ext_place(1.11, 0.734, -1.567)
_NOSE_PIVOT = ext_place(0.0, 4.45, -0.79)
_NOSE_AXLE = ext_place(0.0, 4.775, -1.67)


def _ext_leg(side):
    down = _unit((side * (_MAIN_AXLE[0] - _MAIN_PIVOT[0]), _MAIN_AXLE[1] - _MAIN_PIVOT[1], 0.0))
    stowed = _unit((side * -0.27, 0.30, 0.92))      # up into the belly, so that the wheel is inside it
    axis = _unit((down[1] * stowed[2] - down[2] * stowed[1], down[2] * stowed[0] - down[0] * stowed[2],
                  down[0] * stowed[1] - down[1] * stowed[0]))
    angle = math.degrees(math.acos(sum(p * q for p, q in zip(down, stowed))))
    flat = max(range(-180, 181), key=lambda t: (round(abs(turn(turn((1, 0, 0), down, t), axis, angle)[1]), 3), -abs(t)))
    return tuple(round(v, 4) for v in axis), round(angle, 2), tuple(round(v, 4) for v in down), flat


_EXT_LEG = {-1: _ext_leg(-1), 1: _ext_leg(1)}
EXT_GEAR = {
    "NoseGear": (_NOSE_PIVOT, (1.0, 0.0, 0.0), {"retract": 125, "gear": True}),     # past level: the wheel up inside
    "MainGearL": (_left(_MAIN_PIVOT), _EXT_LEG[-1][0], {"retract": _EXT_LEG[-1][1], "gear": True}),
    "MainGearR": (_MAIN_PIVOT, _EXT_LEG[1][0], {"retract": _EXT_LEG[1][1], "gear": True}),
    "MainWheelL": (_left(_MAIN_AXLE), _EXT_LEG[-1][2], {
        "parent": "MainGearL", "retract": _EXT_LEG[-1][3], "spin": 0.32, "gear": True,
        "spinAxis": (0.9963514, 0.0853452, 0.0), "spinCenter": (0.00587, -0.000374, -0.000561)}),
    "MainWheelR": (_MAIN_AXLE, _EXT_LEG[1][2], {
        "parent": "MainGearR", "retract": _EXT_LEG[1][3], "spin": 0.32, "gear": True,
        "spinAxis": (0.9963514, -0.0853452, 0.0), "spinCenter": (-0.00587, -0.000374, -0.000561)}),
    "NoseFork": ((0.0, 0.521, 3.146), (0.0, 1.0, 0.0), {"parent": "NoseGear", "steer": 45, "gear": True}),
    "NoseWheel": (_NOSE_AXLE, (1.0, 0.0, 0.0), {
        "parent": "NoseFork", "spin": 0.217, "gear": True,
        "spinCenter": (0.0, -8e-06, -7.5e-05)}),
}
# The doors: the blend has them shut. They open about their bones before the legs move and stay open while the gear
# is down (user's wish 2026-12-13); "cycle" would shut them again once the legs are down
_MAIN_DOOR = (ext_place(0.644, 1.053, -0.31), _unit((0.083, 0.0, 0.997)))
_NOSE_DOOR = (ext_place(0.272, 3.72, -0.784), _unit((0.0, 0.021, 1.0)))
EXT_GEAR.update({
    "NoseDoor": (_NOSE_DOOR[0], _NOSE_DOOR[1], {"door": 90}),
    "MainDoors": (_left(_MAIN_DOOR[0]), _mirror(_MAIN_DOOR[1]), {"door": 65}),      # the left one
    "MainDoorR": (_MAIN_DOOR[0], _MAIN_DOOR[1], {"door": 65}),
})
EXTERIOR.update(EXT_GEAR)

# The nozzle of the blend: twelve outer flaps with an inner strip each (F-16-airframe.002 and .004 on top) and twelve
# inner strips between them (.003, 15 degrees round). One of each is hung round the axis twelve times, each about the
# front edge where it meets the ring; "nozzle" opens them from shut, as at full dry power, to wide, as at idle and
# with the burner
NOZZLE_CENTRE = EXT_LIFT              # height of the nozzle's axis: the blend's z 0
EXT_NOZZLE = {
    "PetalFlap": ((0.0, NOZZLE_CENTRE + 0.555, -3.685 + EXT_SHIFT_Z), (1.0, 0.0, 0.0),
                  {"offset": -6, "nozzle": 10, "ring": 12, "centre": NOZZLE_CENTRE, "radius": 0.555}),
    "PetalSeal": ((0.0, NOZZLE_CENTRE + 0.352, -3.621 + EXT_SHIFT_Z), (1.0, 0.0, 0.0),
                  {"offset": -6, "nozzle": 10, "ring": 12, "phase": -15, "centre": NOZZLE_CENTRE, "radius": 0.352}),
}
EXTERIOR.update(EXT_NOZZLE)

# The engine inside (gen_f16_exterior.engine_inside): the fan, and behind the nozzle the afterburner's liner, flame holders, spray
# bars, tail cone and the last turbine stage. Blend frame: y forward, z up
ENGINE_FAN_Y, ENGINE_FAN_Z, ENGINE_FAN_R = 1.65, -0.12, 0.44
ENGINE_TURBINE_Y, ENGINE_PIPE_R = -1.95, 0.452


EXT_ENGINE = {
    "Fan": (ext_place(0.0, ENGINE_FAN_Y, ENGINE_FAN_Z), (0.0, 0.0, 1.0), {"turns": 150}),
    "Turbine": (ext_place(0.0, ENGINE_TURBINE_Y, 0.0), (0.0, 0.0, 1.0), {"turns": -130}),
}
EXTERIOR.update(EXT_ENGINE)

# The canopy: its frame and front glass ride the blend's bone "canopy", turning about its head (the hinge at the back)
# about x, 0..35 degrees. The whole frame moves with the front glass. The rear glass stays on the body.
EXT_CANOPY = {"Canopy": (ext_place(0.0, 4.712, 0.7601), (1.0, 0.0, 0.0), {"canopy": -35})}
EXTERIOR.update(EXT_CANOPY)

# the objects of the blend that are these parts
EXT_OBJECTS = {"Elevator_L": "StabL", "Elevator_R": "StabR", "flaperon_L": "FlaperonL", "flaperon_R": "FlaperonR",
               "LEF_L": "LefL", "LEF_R": "LefR", "Rudder": "Rudder", "Canopy_frame": "Canopy", "Canopy_Glass_F": "Canopy"}

# The empties: MR1/MR2 the launchers on the wing tips, HP1..HP7 the hard points under the wings and the belly
# (HP1 = station 2 ... HP7 = station 8), HP4L/HP4R the chin stations of the intake, Gun the muzzle
EXT_EMPTIES = {
    "1": ext_place(-4.697, 0.213, 0.048), "2": ext_place(-3.983, -0.030, 0.039), "3": ext_place(-3.037, 0.521, 0.027),
    "4": ext_place(-2.000, 0.640, 0.017), "5L": ext_place(-0.493, 4.220, -0.736), "5": ext_place(0.0, 0.929, -0.822),
    "5R": ext_place(0.492, 4.220, -0.736), "6": ext_place(2.000, 0.640, 0.017), "7": ext_place(3.038, 0.521, 0.028),
    "8": ext_place(3.982, -0.030, 0.039), "9": ext_place(4.697, 0.213, 0.048),
}
EXT_GUN = ext_place(-0.759, 4.579, 0.233)
# The launcher rail of the stations under the wings, cut from the blend's F-16-rails (the one of station 8) and hung
# from the hard point; an air to air missile's top touches its rails RAIL_DROP below the hard point, with its middle
# RAIL_AHEAD ahead of it. On the tips the launcher is part of the airframe: the missile hangs outboard of its face
RAIL_DROP, RAIL_AHEAD = 0.425, 0.37
TIP_AHEAD, TIP_GAP = -0.10, 0.01
# below the hard points of the wings and the belly, where the feet of bombs, tanks and racks are: the depth of the
# pylon. The pylon is drawn while one of those is on the station
PYLON_DEPTH = {"3": 0.46, "4": 0.46, "5": 0.17, "5L": 0.335, "5R": 0.335, "6": 0.46, "7": 0.46}
PYLON_STATIONS = ("3", "4", "6", "7")      # the ones with a drawn pylon
PYLON_FOOT = 0.16
# The hard points as the blend's empties have them (gen_f16_exterior.hard_points writes the file): where, and how far
# a station leans outboard [deg], turned about the blend's y in Blender. Without the file, EXT_EMPTIES and no lean
EMPTIES_FILE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "f16_empties.json")
EMPTY_NAMES = {"MR1": "1", "HP1": "2", "HP2": "3", "HP3": "4", "HP4L": "5L", "HP4L.001": "5", "HP4R": "5R",
               "HP5": "6", "HP6": "7", "HP7": "8", "MR2": "9"}
CANT = {}
if os.path.exists(EMPTIES_FILE):
    with open(EMPTIES_FILE, encoding="utf-8") as _f:
        for _name, _e in json.load(_f).items():
            EXT_EMPTIES[_name] = tuple(_e["at"])
            if abs(_e["cant"]) > 0.05:
                CANT[_name] = _e["cant"]
# the chin stations of the intake: their pylons lean on the intake's side, but the pods (AAQ-33, ASQ-213) hang square
for _name in ("5L", "5R"):
    CANT.pop(_name, None)
RAIL, PYLON = 54, 55
EXT_DROPPED = ("BrakeUpper", "BrakeLower", "Bays",
               "Hook")
EXT_PARTS = [
    (52, "Gear", (0.0, 0.0, 0.0), (1.0, 0.0, 0.0), {"gear": True}),
    # 53 GearDoors, the shut doors shown once the gear was up, is no longer used: the doors move
    (56, "Canopy") + EXT_CANOPY["Canopy"],
]


def drawn():
    """(id number, name, hinge, axis, drive) of every part gen_f16_model.py draws."""
    return ([(i + 1,) + part for i, part in enumerate(PARTS)]
            + [(len(PARTS) + 8 + i,) + part for i, part in enumerate(PEDALS)]
            + [(len(PARTS) + 8 + len(PEDALS) + i,) + part for i, part in enumerate(WHEELS)]
            + ENGINE + HOOK)


def moving():
    """(id number, name, hinge, axis, drive) of every moving part of the aircraft as it is now."""
    out = []
    for index, name, hinge, axis, drive in drawn():
        if name in EXT_DROPPED:
            continue
        if name in EXTERIOR:
            hinge, axis, drive = EXTERIOR[name]
        out.append((index, name, hinge, axis, drive))
    return out + EXT_PARTS


def placed():
    """moving() with every ring hung out: (number of the model, name, hinge, axis, drive, around)."""
    out = []
    for index, name, hinge, axis, drive in moving():
        count = drive.get("ring", 1)
        for k in range(count):
            around = drive.get("phase", 0) + 360.0 * k / count if count > 1 else 0.0
            at = hinge
            if around:
                a = math.radians(around)
                r, y = drive.get("radius", NOZZLE_HINGE), drive.get("centre", NOZZLE_Y)
                at = (-r * math.sin(a), y + r * math.cos(a), hinge[2])
            out.append((index, name, at, axis, drive, around))
    return out


def part_guid(index, what):
    return "{6C2F1A7E9B4D%04X}" % (GUID_BASE + index * 0x40 + what)


# what within a part's block of ids
XOB, PREFAB = 0x01, 0x02


def part_prefab(index):
    name = {part[0]: part[1] for part in drawn() + EXT_PARTS}[index]
    return "%s/ISA_FC_F16C_%s.et" % (PART_PREFABS, name)
