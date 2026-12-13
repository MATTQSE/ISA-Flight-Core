"""Where things sit in the F-16C cockpit: shared by the textures (gen_f16_assets) and the model (gen_f16_model).
Arrangement after the cockpit pictures of the DCS F-16C guide; sizes are estimates."""

# the pictures in the cockpit texture (2048 x 2048): left, top, right, bottom. Rows 1920 and down hold plain colours.
RECTS = {
    "panel": (0, 0, 1024, 768),           # x -0.40..0.40, y 2.62..2.02
    "pedestal": (1040, 0, 1424, 600),     # x -0.105..0.105, y 2.43..2.10
    "icp": (1456, 0, 1840, 284),          # x -0.115..0.115, y 2.615..2.445
    "ded": (1456, 300, 1840, 480),
    "rwr": (1456, 496, 1840, 880),
    "console_left": (0, 784, 208, 1380),  # aft consoles: top of the picture is forward
    "console_right": (208, 784, 416, 1380),
    "mfd_left": (432, 784, 944, 1296),
    "mfd_right": (960, 784, 1472, 1296),
    "aux_left": (432, 1310, 748, 1910),
    "aux_right": (764, 1310, 1080, 1910),
    "eject": (1100, 1320, 1400, 1374),
    "pedal_adj": (1100, 1390, 1292, 1434),
}

# the instrument panel faces the pilot and upward, square to the line from the design eye: PANEL_SLOPE further
# away for every metre of height. The control panel under the head up display stands steeper, at ICP_SLOPE
PANEL_SLOPE = 0.70
_k = (1 + PANEL_SLOPE * PANEL_SLOPE) ** 0.5
PANEL_N = (0.0, PANEL_SLOPE / _k, -1.0 / _k)       # out of the panel
PANEL_T = (0.0, 1.0 / _k, PANEL_SLOPE / _k)        # up the panel
# y on the panel is measured along its face from this point (height, z), so that what is round stays round
PANEL_PIVOT = (2.45, 4.894)


def panel_point(x, y, lift=0.0):
    """x, the panel's own height y, how far out of its face: to the aircraft."""
    along = y - PANEL_PIVOT[0]
    return (x, PANEL_PIVOT[0] + PANEL_T[1] * along + PANEL_N[1] * lift,
            PANEL_PIVOT[1] + PANEL_T[2] * along + PANEL_N[2] * lift)


ICP_SLOPE = 0.36
_i = (1 + ICP_SLOPE * ICP_SLOPE) ** 0.5
ICP_N = (0.0, ICP_SLOPE / _i, -1.0 / _i)
ICP_T = (0.0, 1.0 / _i, ICP_SLOPE / _i)
ICP_BOX = (-0.115, 2.480, 0.115, 2.650)
ICP_DEPTH = 0.190                          # how far its face stands out of the panel
PEDESTAL_BOX = (-0.105, 2.105, 0.105, 2.435)
CONSOLE_X = (0.205, 0.390)                # inner and outer edge
# the forward consoles stand further out, so the legs go under the displays
AUX_X = (0.272, 0.445)
AFT = (4.45, 3.92, 2.150)                 # z front, z rear, height; the switches end beside the hips
AFT_DECK = 3.62                           # a bare shelf from there to behind the seat
AUX = (4.802, 4.45, 2.319, 2.150)         # z front, z rear, height front, height rear; the front meets the panel

# round instruments on the main panel: x, y, radius, words, needle 0..1, red band
DIALS = {
    "flow": (0.226, 2.516, 0.023, "FUEL FLOW", 0.30, False),
    "oil": (0.304, 2.488, 0.0135, "OIL", 0.42, False),
    "noz": (0.314, 2.452, 0.0180, "NOZ POS", 0.18, False),
    "rpm": (0.327, 2.404, 0.0230, "RPM", 0.68, True),
    "ftit": (0.343, 2.352, 0.0240, "FTIT", 0.55, True),
}
# on the centre pedestal
CENTRE_DIALS = {
    "kias": (-0.047, 2.383, 0.043, "KNOTS", 0.10, False),
    "alt": (0.047, 2.383, 0.043, "ALT", 0.22, False),
}
ADI = (0.0, 2.277, 0.040)
SAI = (0.160, 2.517, 0.023)
RWR = (-0.170, 2.552, 0.047)
MFD = (0.206, 2.410, 0.082, 0.063)        # centre x, centre y, half of the bezel, half of the screen
DED_BOX = (0.146, 2.546, 0.258, 2.604)

# The control panel is laid out in ICP_BOX and then built smaller and higher: ICP_SCALE of that size, its foot at
# ICP_FOOT. Its face stays ICP_DEPTH out of the panel
ICP_SCALE = 0.70
ICP_FOOT = 2.540
PED_OUT = 0.045                            # the centre pedestal stands this far out of the panel
# ICP: names of the keys, rows of the pad, and the round buttons above it
ICP_TOP = ("COM1", "COM2", "IFF", "LIST", "A-A", "A-G")
ICP_KEYS = (("T-ILS 1", "ALOW 2", "3", "RCL"), ("STPT 4", "CRUS 5", "TIME 6", "ENTR"),
            ("MARK 7", "FIX 8", "A-CAL 9", "M-SEL 0"))
# the rest of the control panel
ICP_WX = (0.073, 2.600)
ICP_FLIR = (0.075, 2.566)
ICP_GAIN = (0.075, 2.514)
ICP_ROCKER = (-0.064, 2.508)               # increment up, decrement down
ICP_DOBBER = (-0.018, 2.508)               # RTN left, SEQ right
ICP_DRIFT = (0.030, 2.508)                 # DRIFT C/O up, NORM, WARN RESET down
ICP_WHEELS = (("SYM", -0.105, 2.598), ("BRT", -0.105, 2.540), ("RET", 0.105, 2.598), ("CONT", 0.105, 2.540))


def icp_top(i):
    return (-0.0825 + i * 0.033, 2.630)


def icp_key(row, col):
    return ((-0.064, -0.032, 0.000, 0.040)[col], 2.598 - row * 0.027)


# the aft consoles: title, left, top, right, bottom (fractions of the console), what is on it
CONSOLES = {
    # u 0 is the left edge: outboard on the left console, inboard on the right. v 0 is the front. After the
    # drawings of the cockpit overview of the DCS F-16C guide, pages 62 and 75
    "console_left": (
        ("MANUAL PITCH", 0.0, 0.000, 0.5, 0.093, "OVRD NORM"),
        ("ENG & JET START", 0.0, 0.093, 0.5, 0.243, "JFS ENG-CONT MAX-POWER AB-RESET"),
        ("EPU", 0.0, 0.243, 0.5, 0.336, "!EPU TEST"),
        ("ELEC", 0.0, 0.336, 0.5, 0.486, "#FLCS #BATT MAIN-PWR CAUTION"),
        ("FUEL", 0.0, 0.486, 0.5, 0.636, "!MASTER TANK-INERT *ENG-FEED AIR-REFUEL"),
        ("FLT CONTROL", 0.0, 0.636, 0.5, 0.850, "DIGITAL ALT-FLAPS MANUAL-TF LE-FLAPS FLCS-RESET BIT"),
        ("TEST", 0.0, 0.850, 0.5, 1.000, "FIRE OXY-QTY MAL-IND PROBE-HEAT"),
        ("UHF", 0.5, 0.000, 1.0, 0.138, "=00 =04 *FUNCTION *MODE"),
        ("AUDIO 1", 0.5, 0.138, 1.0, 0.225, "*COMM1 *COMM2"),
        ("AUDIO 2", 0.5, 0.225, 1.0, 0.312, "*INTERCOM *TACAN"),
        ("ECM", 0.5, 0.312, 1.0, 0.501, "#1 #2 #3 #FRM #SPL XMIT"),
        ("AVTR", 0.5, 0.501, 1.0, 0.588, "*HUD-FWD AVTR"),
        ("IFF", 0.5, 0.588, 1.0, 0.726, "*MASTER *M-4 ENABLE REPLY"),
        ("EXT LIGHTING", 0.5, 0.726, 1.0, 0.864, "*ANTI-COLL FLASH *FORM *MASTER"),
        ("MANUAL TRIM", 0.5, 0.864, 1.0, 1.000, "*ROLL *PITCH *YAW AP-DISC"),
    ),
    "console_right": (
        ("SNSR PWR", 0.0, 0.000, 1.0, 0.083, "L-HDPT R-HDPT FCR RDR-ALT"),
        ("ZEROIZE", 0.0, 0.083, 0.26, 0.306, "!ZEROIZE VOICE"),
        ("HUD", 0.26, 0.083, 0.76, 0.306, "VV/VAH SPEED ATT/FPM ALT DED-DATA BRT DEPR-RET TEST"),
        ("NUCLEAR", 0.76, 0.083, 1.0, 0.306, "!CONSENT PLAIN"),
        ("LIGHTING", 0.0, 0.306, 1.0, 0.482, "*CONSOLES *INST-PNL *DED *FLOOD *MAL *AOA"),
        ("AIR COND", 0.0, 0.482, 1.0, 0.565, "*TEMP *SOURCE"),
        ("OXYGEN", 0.0, 0.565, 0.55, 0.695, "SUPPLY DILUTER EMERG =FLOW"),
        ("KY-58", 0.55, 0.565, 1.0, 0.695, "*MODE *FILL *VOL PLAIN"),
        ("AVIONICS PWR", 0.0, 0.695, 0.64, 0.918, "MMC ST-STA MFD UFC MAP GPS DL *INS"),
        ("ANTI ICE", 0.64, 0.695, 1.0, 0.918, "ENGINE IFF UHF"),
        ("DTU", 0.0, 0.918, 1.0, 1.000, "#DTU #LOCK"),
    ),
}
# how many stand beside each other, and where one panel needs it otherwise than two
COLUMNS = {"SNSR PWR": 4, "ZEROIZE": 1, "NUCLEAR": 1}


def controls(name):
    """Where each switch or knob of an aft console is: u, v, kind, words. Kinds: switch, *knob, !guard,
    #light, =window."""
    out = []
    for title, left, top, right, bottom, things in CONSOLES[name]:
        words = things.split()
        if not words:
            continue
        cols = COLUMNS.get(title, 2)
        rows = (len(words) + cols - 1) // cols
        for i, word in enumerate(words):
            edge = 0.17 if cols > 2 else 0.26
            u = left + (right - left) * (0.50 if cols == 1 else edge + (1 - 2 * edge) * (i % cols) / (cols - 1))
            v = top + 0.024 + (bottom - top - 0.030) * ((i // cols) + 0.42) / rows
            kind = {"*": "knob", "!": "guard", "#": "light", "=": "window"}.get(word[0], "switch")
            out.append((u, v, kind, word.lstrip("*!#=")))
    return out


# the forward, sloped consoles: u, v, kind, words
AUX_LEFT = (
    (0.17, 0.31, "switch", "GND-JETT"), (0.39, 0.31, "switch", "BRAKES"), (0.60, 0.31, "switch", "PARKING"),
    (0.17, 0.46, "switch", "STORES-CFG"), (0.39, 0.46, "button", "HORN"), (0.60, 0.46, "switch", "LIGHTS"),
    (0.91, 0.09, "switch", "HOOK"),
    (0.36, 0.63, "switch", "RWR"), (0.36, 0.71, "switch", "JMR"), (0.36, 0.79, "switch", "MWS"),
    (0.50, 0.69, "switch", "O1"), (0.62, 0.69, "switch", "O2"), (0.74, 0.69, "switch", "CH"), (0.86, 0.69, "switch", "FL"),
    (0.49, 0.80, "switch", "JETT"), (0.65, 0.80, "knob", "PRGM"), (0.84, 0.80, "knob", "MODE"), (0.55, 0.94, "knob", "SYMBOLOGY"),
    (0.09, 0.81, "knob", "3-AMP"), (0.21, 0.81, "knob", "DIM"),
)
WHEEL_LIGHTS = ((0.67, 0.055, "N"), (0.58, 0.155, "L"), (0.76, 0.155, "R"))
JETTISON = (0.36, 0.13)
GEAR_HANDLE = (0.91, 0.28)
DOWN_LOCK = (0.85, 0.47)
# right: round gauges u, v, radius (fraction of the width), words, needle
AUX_DIALS = (
    (0.70, 0.095, 0.17, "FUEL x1000", 0.72), (0.82, 0.265, 0.09, "HYD A", 0.60), (0.82, 0.375, 0.09, "HYD B", 0.60),
    (0.78, 0.545, 0.15, "EPU FUEL", 0.96), (0.76, 0.770, 0.16, "CLOCK", 0.35), (0.40, 0.790, 0.14, "CAB PRESS", 0.25),
)
COMPASS = (0.25, 0.095)
PFLD = (0.06, 0.215, 0.62, 0.305)
CAUTION = (0.04, 0.345, 0.62, 0.665)
# ahead of the sensor power switches and behind the caution lamps, clear of both
STICK = (0.378, 0.80)

# ---------------- the live screens
# cells of the 1024 x 1024 render target: left, top, width, height. ISA_FC_Mfd.DrawCockpit draws into the same.
SCREEN_CELLS = {
    "mfd_left": (0, 0, 512, 512), "mfd_right": (512, 0, 512, 512),
    "kias": (0, 512, 192, 192), "alt": (192, 512, 192, 192), "adi": (384, 512, 192, 192), "ehsi": (576, 512, 192, 192),
    "ded": (768, 512, 256, 120), "pfld": (768, 640, 256, 80),
    "noz": (0, 704, 128, 128), "rpm": (128, 704, 128, 128), "ftit": (256, 704, 128, 128), "flow": (384, 704, 128, 128),
    "fuel": (512, 704, 128, 128),
    "rwr": (640, 704, 192, 192),
    "cmds": (832, 704, 192, 64), "caution": (0, 896, 256, 128),
    # the lamps that light, each 96 x 64
    "lamp_caution": (256, 896, 96, 64), "lamp_fire": (352, 896, 96, 64), "lamp_hyd": (448, 896, 96, 64),
    "lamp_flcs": (544, 896, 96, 64), "lamp_config": (640, 896, 96, 64), "lamp_canopy": (736, 896, 96, 64),
    "lamp_wheel": (832, 896, 64, 64),
    "aoa_index": (896, 896, 64, 128), "ar_nws": (960, 896, 64, 128),
    "lamp_tffail": (384, 832, 64, 64), "lamp_stripes": (448, 832, 64, 64),
    # the faces of the buttons beside the threat warning scope, each 64 x 48
    "key_handoff": (0, 832, 64, 48), "key_launch": (64, 832, 64, 48), "key_priority": (128, 832, 64, 48),
    "key_unknown": (192, 832, 64, 48), "key_systest": (256, 832, 64, 48), "key_tgtsep": (320, 832, 64, 48),
}
EHSI_KEY = (-0.030, 2.111)                 # its mode button
EHSI = (0.0, 2.173, 0.054, 0.053)         # centre x, centre y, half width, half height
HUD_HALF = 0.104                          # half width of what the combining glass shows
HUD_GLASS = (2.712, 2.934)                # bottom and top of it, both on an upright plane at HUD_Z
HUD_Z = 4.870
# the glass itself, leaning back 45 degrees (gen_f16_model: z = 7.6 - y): (height, distance ahead) of its lower and
# upper edge, a little inside the frame. The HUD is cut to it as seen from wherever the eye really is
HUD_EDGE_LOW = (2.660, 4.940)
HUD_EDGE_HIGH = (2.915, 4.685)
HUD_LAYOUT = 0.74                         # size of the HUD's layout in the cockpit

# small legends of lamps and buttons: name, words, colour of the words, of the face
TILES = (
    ("t_caution", "MASTER\nCAUTION", (255, 208, 40), (22, 22, 20)), ("t_tffail", "TF-FAIL", (255, 96, 40), (22, 20, 20)),
    ("t_fack", "F-ACK", (222, 226, 222), (26, 28, 30)), ("t_iff", "IFF\nIDENT", (222, 226, 222), (26, 28, 30)),
    ("t_fire", "ENG FIRE\nENGINE", (255, 96, 40), (24, 18, 18)), ("t_hyd", "HYD/OIL\nPRESS", (255, 96, 40), (24, 18, 18)),
    ("t_flcs", "FLCS\nDBU ON", (255, 96, 40), (24, 18, 18)), ("t_config", "TO/LDG\nCONFIG", (255, 96, 40), (24, 18, 18)),
    ("t_canopy", "CANOPY\nOXY LOW", (255, 96, 40), (24, 18, 18)),
    ("t_stripes", "", (255, 128, 40), (24, 20, 18)), ("t_adv", "ACTIVE\nSTBY", (222, 226, 222), (22, 24, 22)),
    ("t_gain", "GAIN\n\u25bc", (230, 232, 228), (96, 98, 100)), ("t_sym", "SYM\n\u25bc", (230, 232, 228), (96, 98, 100)),
    ("t_brt", "BRT\n\u25bc", (230, 232, 228), (96, 98, 100)), ("t_con", "CON\n\u25bc", (230, 232, 228), (96, 98, 100)),
    ("t_handoff", "HANDOFF", (104, 110, 106), (16, 18, 18)), ("t_launch", "MISSILE\nLAUNCH", (255, 96, 40), (24, 18, 18)),
    ("t_priority", "PRIORITY\nMODE", (104, 110, 106), (16, 18, 18)), ("t_unknown", "UNKNOWN", (104, 110, 106), (16, 18, 18)),
    ("t_systest", "SYS TEST", (104, 110, 106), (16, 18, 18)), ("t_tgtsep", "TGT SEP", (104, 110, 106), (16, 18, 18)),
)
for _i, _tile in enumerate(TILES):
    _x, _y = 1100 + (_i % 8) * 112, 1450 + (_i // 8) * 80
    RECTS[_tile[0]] = (_x, _y, _x + 104, _y + 72)
RECTS["jettison"] = (1100, 1720, 1460, 1780)

# the miscellaneous panel beside the left display: id, x, y, kind, words, where the words go
MISC = (
    ("RF", -0.333, 2.468, "switch", "RF"),
    ("LASER", -0.350, 2.428, "switch", "LASER\nARM"),
    ("ECM", -0.315, 2.432, "button", "ECM"),
    ("ALT_REL", -0.314, 2.401, "button", "ALT REL"),
    ("MASTER_ARM", -0.333, 2.368, "switch", "MASTER ARM"),
    ("ADV_MODE", -0.341, 2.336, "button", "ADV MODE"),
    ("ROLL_AP", -0.352, 2.307, "switch", "ROLL"),
    ("PITCH_AP", -0.314, 2.307, "switch", "PITCH"),
)
# the keys beside the threat warning scope, a stair of one, two and three flush on the right: picture, id, name, x, y
RWR_KEYS = (
    ("t_handoff", "RWR_MODE", "HANDOFF", -0.238, 2.571), ("t_launch", "RWR_LAUNCH", "MISSILE LAUNCH", -0.262, 2.550),
    ("t_priority", "RWR_PRI", "PRIORITY MODE", -0.238, 2.550), ("t_unknown", "RWR_UNK", "UNKNOWN", -0.286, 2.529),
    ("t_systest", "RWR_TEST", "SYS TEST", -0.262, 2.529), ("t_tgtsep", "RWR_T", "TGT SEP", -0.238, 2.529),
)

# the caution light panel, four across
CAUTION_NAMES = (
    "FLCS\nFAULT", "ENGINE\nFAULT", "AVIONICS\nFAULT", "SEAT NOT\nARMED",
    "ELEC SYS", "SEC", "EQUIP\nHOT", "NWS\nFAIL",
    "PROBE HEAT", "FUEL/OIL\nHOT", "RADAR\nALT", "ANTI\nSKID",
    "CADC", "INLET\nICING", "IFF", "HOOK",
    "STORES\nCONFIG", "OVERHEAT", "NUCLEAR", "OBOGS",
    "ATF NOT\nENGAGED", "EEC", "", "CABIN\nPRESS",
    "FWD\nFUEL LOW", "BUC", "", "",
    "AFT\nFUEL LOW", "", "", "",
)

# the lamps set on the flat face of the glare shield's rim: picture (None: a blank one), x, y, which way its words
# run, its length that way and across it. Left: separate square keys in their collars. Right: five split lamps in one
# block. After pages 45 and 46 of the DCS F-16C guide
EYEBROW = (
    ("t_caution", -0.304, 2.593, (0.707, 0.707), 0.042, 0.031),
    ("t_stripes", -0.3380, 2.5590, (0.707, 0.707), 0.027, 0.029),
    ("t_tffail", -0.3590, 2.5380, (0.707, 0.707), 0.027, 0.029),
    ("t_fack", -0.3850, 2.5120, (0.707, 0.707), 0.027, 0.029),
    ("t_iff", -0.4070, 2.4560, (1.0, 0.0), 0.027, 0.029),
    ("t_fire", 0.2940, 2.6030, (0.707, -0.707), 0.0305, 0.033),
    ("t_hyd", 0.3160, 2.5810, (0.707, -0.707), 0.0305, 0.033),
    ("t_flcs", 0.3380, 2.5590, (0.707, -0.707), 0.0305, 0.033),
    ("t_config", 0.3600, 2.5370, (0.707, -0.707), 0.0305, 0.033),
    ("t_canopy", 0.3820, 2.5150, (0.707, -0.707), 0.0305, 0.033),
)
EYEBROW_BLOCK = ("t_fire", "t_hyd", "t_flcs", "t_config", "t_canopy")
EYEBROW_LIFT = 0.062                       # the lamps' faces: all but flush with the rim's, at 0.060
BROW_DEPTH = 0.70                          # how far the rim stands out of the panel, as a share of its first shape
# the left half of the rim, from its foot to the head up display; the right half is its mirror
COAMING = ((-0.386, 2.292), (-0.388, 2.440), (-0.378, 2.492), (-0.340, 2.531), (-0.280, 2.590), (-0.225, 2.612),
           (-0.120, 2.618))


def inward(x, y):
    """The glare shield's rim and all on it are set toward the middle: less at its foot, beside the side panel."""
    shift = 0.004 + 0.006 * min(max((y - 2.30) / 0.14, 0.0), 1.0)
    return x + (shift if x < 0 else -shift)


COAMING = tuple((round(inward(x, y), 4), y) for x, y in COAMING)
EYEBROW = tuple((name, round(inward(x, y), 4), y, ahead, long, wide) for name, x, y, ahead, long, wide in EYEBROW)


def eyebrow_corners(x, y, ahead, long, wide):
    """The four corners of a lamp on the panel's x and y: top left, top right, bottom right, bottom left."""
    tx, ty = ahead
    along, rise = (tx * long / 2, ty * long / 2), (-ty * wide / 2, tx * wide / 2)
    return [(x + r * rise[0] + a * along[0], y + r * rise[1] + a * along[1])
            for r, a in ((1, -1), (1, 1), (-1, 1), (-1, -1))]
