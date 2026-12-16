"""Every switch, knob and button of the F-16C cockpit that can be clicked: where it is, how it stands and what it is
called. Shared by the model (gen_f16_model, which makes the moving ones) and the config (gen_configs).
Aircraft frame: x right, y up, z forward."""
import math

from f16_layout import (STICK, AFT, EHSI_KEY, AUX, AUX_LEFT, AUX_X, CONSOLE_X, DOWN_LOCK, EYEBROW_LIFT, inward, PANEL_N, PANEL_T, panel_point, ICP_BOX, ICP_FOOT, ICP_SCALE, ICP_SLOPE, ICP_N, ICP_T, PED_OUT, PEDESTAL_BOX, GEAR_HANDLE, ICP_DEPTH, ICP_DOBBER, ICP_DRIFT,
                        ICP_KEYS, ICP_ROCKER, ICP_TOP, ICP_WHEELS, ICP_WX, JETTISON, MFD, MISC, RWR_KEYS,
                        controls, icp_key, icp_top)

# kinds, as ISA_FC_ESwitch
TOGGLE, KNOB, BUTTON, HANDLE, GUARD = range(5)

PANEL_UP = PANEL_N                     # out of the instrument panel, toward the pilot
PANEL_ON = PANEL_T                     # up the panel
FLOOR_UP = (0.0, 1.0, 0.0)
FLOOR_ON = (0.0, 0.0, 1.0)

# what has more than two positions, or does not start at the first: positions, start. The aircraft is found cold
# and dark: nothing that gives power starts switched on. A higher state is a lever
# further up or forward, a knob further clockwise
SETTINGS = {
    "RF": (3, 2), "LASER": (2, 0), "MASTER_ARM": (3, 1), "ROLL_AP": (3, 1), "PITCH_AP": (3, 1),
    "PARKING": (3, 2), "LIGHTS": (3, 1), "RWR": (2, 0), "JMR": (2, 0), "MWS": (2, 0), "O1": (2, 0), "O2": (2, 0),
    "CH": (2, 0), "FL": (2, 0), "JETT": (2, 0), "PRGM": (5, 1), "MODE": (6, 0),
    "STORES_CFG": (2, 1), "XMIT": (3, 1),
    "INS": (6, 0), "MASTER3": (5, 0), "ANTI_COLL": (4, 0), "FORM": (4, 0), "DED": (4, 3), "MAL": (2, 1), "AOA": (3, 2),
    "FUEL_SEL": (6, 1), "EXT_TRANS": (2, 0), "ROLL": (11, 5), "PITCH": (11, 5), "YAW": (11, 5),
    "FCR": (2, 0), "R_HDPT": (2, 0), "L_HDPT": (2, 0), "RDR_ALT": (3, 0),
    "VV_VAH": (3, 2), "ATT_FPM": (3, 2), "DED_DATA": (3, 0), "DEPR_RET": (3, 0), "SPEED": (3, 2), "ALT": (3, 1),
    "BRT": (3, 2), "TEST2": (3, 1),
    "MAIN_PWR": (3, 0), "MASTER": (2, 1), "ENG_FEED": (4, 1), "AIR_REFUEL": (2, 0),
    "JFS": (3, 1), "EPU": (3, 1), "PROBE_HEAT": (3, 1), "ENGINE": (3, 1), "IFF": (3, 1), "UHF": (3, 1),
    "EMERG": (3, 1),
    "MMC": (2, 0), "ST_STA": (2, 0), "MFD": (2, 0), "UFC": (2, 0), "MAP": (2, 0), "GPS": (2, 0), "DL": (2, 0),
}

# what each place is called, from state 0 up, shown with the name when pointed at. A two place switch without an
# entry is OFF / ON; a knob without one shows its number
_LEVELS = ("OFF", "1", "2", "BRT")
PLACES = {
    "DED_BRT": ("FREE", "CAGE"),
    "RF": ("SILENT", "QUIET", "NORM"), "LASER": ("OFF", "ARM"), "MASTER_ARM": ("SIMULATE", "OFF", "MASTER ARM"),
    "ROLL_AP": ("STRG SEL", "ATT HOLD", "HDG SEL"), "PITCH_AP": ("ATT HOLD", "A/P OFF", "ALT HOLD"),
    "DRIFT": ("WARN RESET", "NORM", "DRIFT C/O"), "FUEL_SEL": ("TEST", "NORM", "RSVR", "INT WING", "EXT WING", "EXT CTR"),
    "EXT_TRANS": ("NORM", "WING FIRST"), "GND_JETT": ("OFF", "ENABLE"), "BRAKES": ("CHAN 1", "CHAN 2"),
    "PARKING": ("ANTI-SKID OFF", "ANTI-SKID", "PARKING BRAKE"), "STORES_CFG": ("CAT III", "CAT I"),
    "LIGHTS": ("TAXI", "OFF", "LANDING"), "HOOK": ("UP", "DN"), "JETT": ("OFF", "JETT"),
    "PRGM": ("BIT", "1", "2", "3", "4"), "MODE": ("OFF", "STBY", "MAN", "SEMI", "AUTO", "BYP"), "GEAR": ("UP", "DN"),
    "MAIN_PWR": ("OFF", "BATT", "MAIN PWR"), "MASTER": ("OFF", "MASTER"), "ENG_FEED": ("OFF", "NORM", "AFT", "FWD"),
    "AIR_REFUEL": ("CLOSE", "OPEN"), "ALT_FLAPS": ("NORM", "EXTEND"), "LE_FLAPS": ("AUTO", "LOCK"),
    "DIGITAL": ("OFF", "BACKUP"), "FLCS_RESET": ("OFF", "RESET"), "BIT": ("OFF", "BIT"), "FIRE": ("OFF", "TEST"),
    "MAL_IND": ("OFF", "TEST"), "OXY_QTY": ("OFF", "TEST"), "EPU": ("OFF", "NORM", "ON"), "PROBE_HEAT": ("TEST", "OFF", "PROBE HEAT"),
    "ENGINE": ("OFF", "AUTO", "ON"), "IFF": ("LOWER", "NORM", "UPPER"), "UHF": ("LOWER", "NORM", "UPPER"),
    "EMERG": ("TEST MASK", "NORMAL", "EMERGENCY"), "ENG_CONT": ("PRI", "SEC"),
    "JFS": ("START 2", "OFF", "START 1"),
    "MASTER3": ("OFF", "ALL", "A-C", "FORM", "NORM"), "FLASH": ("STEADY", "FLASH"), "ANTI_COLL": ("OFF", "1", "2", "3"),
    "FORM": _LEVELS, "CONSOLES": _LEVELS, "INST_PNL": _LEVELS, "DED": _LEVELS, "FLOOD": _LEVELS, "MAL": ("DIM", "BRT"),
    "AOA": ("DIM", "CENTER", "BRT"), "SOURCE": ("OFF", "NORM", "DUMP", "RAM"), "RDR_ALT": ("OFF", "STBY", "ON"),
    "VV_VAH": ("OFF", "VAH", "VV/VAH"), "ATT_FPM": ("OFF", "FPM", "ATT/FPM"), "DED_DATA": ("OFF", "PFL", "DED"),
    "DEPR_RET": ("OFF", "PRI", "STBY"), "SPEED": ("GND SPD", "TAS", "CAS"), "ALT": ("AUTO", "BARO", "RADAR"),
    "BRT": ("NIGHT", "AUTO", "DAY"), "SYMBOLOGY": ("OFF", "DIM", "MID", "BRT"),
    "XMIT": ("1", "2", "3"), "INS": ("OFF", "STOR HDG", "NORM", "NAV", "INFLT ALIGN", "ATT"),
}


def places(code, positions, kind):
    """The places of one control as one string, empty for what has none to name."""
    if kind == BUTTON or code.startswith("EHSI_") or code == "FC_QNH":
        return ""
    if code in ("ROLL", "PITCH", "YAW"):
        names = ["%+d" % (i - 5) if i != 5 else "0" for i in range(positions)]
    elif code in PLACES:
        names = PLACES[code]
    elif positions == 2:
        names = ("OFF", "ON")
    else:
        names = ["%d/%d" % (i + 1, positions) for i in range(positions)]
    assert len(names) == positions, (code, positions, names)
    return "|".join(names)


def panel_at(x, y, lift=0.0):
    return panel_point(x, y, lift)


def icp_at(x, y, lift=0.0):
    """On the control panel under the head up display, which stands steeper than the instrument panel."""
    z = 4.84 + (y - 2.30) * ICP_SLOPE
    return (x, y + ICP_N[1] * lift, z + ICP_N[2] * lift)


def _unit(v):
    long = math.sqrt(sum(a * a for a in v))
    return tuple(a / long for a in v)


_zf, _za, _yf, _ya = AUX
AUX_UP = _unit((0, _zf - _za, -(_yf - _ya)))
AUX_ON = _unit((0, _yf - _ya, _zf - _za))


def aux_at(side, u, v, lift=0.0):
    inner, outer = AUX_X
    x = -outer + u * (outer - inner) if side < 0 else inner + u * (outer - inner)
    return (x, _yf + (_ya - _yf) * v + AUX_UP[1] * lift, _zf + (_za - _zf) * v + AUX_UP[2] * lift)


ENG_CONT_X = -0.3425     # the ENG CONT switch, between JFS and the throttle's slot


def hidden(side, at):
    """In the throttle's slot or under the stick's collar."""
    x, _, z = at
    if side < 0:
        return 4.275 < z < 4.445 and abs(x + 0.31) < 0.030
    return z > 4.43 and x < 0.35


def build():
    out = []
    used = {}

    def add(code, name, at, kind, positions=2, start=0, radius=0.012, up=PANEL_UP, on=PANEL_ON):
        used[code] = used.get(code, 0) + 1
        if used[code] > 1:
            code = "%s%d" % (code, used[code])
        out.append({"id": code, "name": name, "at": tuple(round(a, 4) for a in at), "kind": kind,
                    "positions": positions, "start": start, "radius": radius,
                    "up": tuple(round(a, 4) for a in up), "on": tuple(round(a, 4) for a in on)})

    # ---- miscellaneous panel
    for code, x, y, kind, words in MISC:
        name = words.replace(chr(10), " ")
        if kind == "button":
            add(code, name, panel_at(x, y, 0.010), BUTTON, radius=0.011)
        else:
            positions, start = SETTINGS.get(code, (3, 1))
            add(code, name, panel_at(x, y), TOGGLE, positions, start)
    add("DED_BRT", "SAI CAGE", panel_at(0.130, 2.497), TOGGLE, 2, 0)
    # ---- the glare shield's rim and the threat warning keys
    add("CAUTION", "MASTER CAUTION", panel_at(inward(-0.304, 2.593), 2.593, EYEBROW_LIFT), BUTTON, radius=0.020)
    add("F_ACK", "F-ACK", panel_at(inward(-0.385, 2.512), 2.512, EYEBROW_LIFT), BUTTON, radius=0.016)
    add("IFF_IDENT", "IFF IDENT", panel_at(inward(-0.407, 2.456), 2.456, EYEBROW_LIFT), BUTTON, radius=0.016)
    for _, code, name, x, y in RWR_KEYS:
        add(code, name, panel_at(x, y, 0.012), BUTTON, radius=0.011)

    # ---- integrated control panel
    depth = ICP_DEPTH
    first_key = len(out)
    for i, word in enumerate(ICP_TOP):
        x, y = icp_top(i)
        add("ICP_" + word, word, icp_at(x, y, depth + 0.017), BUTTON, radius=0.013)
    for row, words in enumerate(ICP_KEYS):
        for col, word in enumerate(words):
            x, y = icp_key(row, col)
            add("ICP_" + word.split()[-1], word, icp_at(x, y, depth + 0.010), BUTTON, radius=0.0125)
    add("ICP_WX", "WX", icp_at(ICP_WX[0], ICP_WX[1], depth + 0.012), BUTTON, radius=0.011)
    x, y = ICP_ROCKER
    add("ICP_INC", "INCREMENT", icp_at(x, y + 0.010, depth + 0.010), BUTTON, radius=0.0095)
    add("ICP_DEC", "DECREMENT", icp_at(x, y - 0.010, depth + 0.010), BUTTON, radius=0.0095)
    x, y = ICP_DOBBER
    for code, name, dx, dy in (("RTN", "RTN", -0.013, 0), ("SEQ", "SEQ", 0.013, 0), ("UP", "DCS UP", 0, 0.012),
                               ("DN", "DCS DOWN", 0, -0.012)):
        add("DCS_" + code, name, icp_at(x + dx, y + dy, depth + 0.016), BUTTON, radius=0.0075)
    add("DRIFT", "DRIFT C/O  WARN RESET", icp_at(ICP_DRIFT[0], ICP_DRIFT[1], depth), TOGGLE, 3, 1, 0.010, ICP_N, ICP_T)
    for code, x, y in ICP_WHEELS:
        name = {"SYM": "SYM", "BRT": "BRT", "RET": "RET DEPR", "CONT": "CONT"}[code]
        add("WHEEL_" + code, name, icp_at(x, y, depth + 0.008), BUTTON, radius=0.016)
    # the whole panel is built smaller and higher (see ICP_SCALE)
    was, now = icp_at(0, ICP_BOX[1], depth), icp_at(0, ICP_FOOT, depth)
    for key in out[first_key:]:
        key["at"] = tuple(n + (a - w) * ICP_SCALE for a, w, n in zip(key["at"], was, now))
        key["radius"] = key["radius"] * ICP_SCALE

    # ---- the twenty buttons of each multifunction display, numbered clockwise from the top left
    for side, tag in ((-1, "L"), (1, "R")):
        cx, cy, half, screen = side * MFD[0], MFD[1], MFD[2], MFD[3]
        mid = half - (half - screen) / 2
        for k in range(5):
            d = -0.044 + k * 0.022
            for number, dx, dy in ((1 + k, d, mid), (15 - k, d, -mid), (16 + k, -mid, d), (10 - k, mid, d)):
                add("MFD%s_%d" % (tag, number), "OSB %d" % number, panel_at(cx + dx, cy + dy, 0.020), BUTTON, radius=0.0105)
        for code, dx, dy in (("GAIN", -mid, mid), ("SYM", mid, mid), ("BRT", -mid, -mid), ("CON", mid, -mid)):
            add("MFD%s_%s" % (tag, code), code, panel_at(cx + dx, cy + dy, 0.024), BUTTON, radius=0.011)

    # ---- centre pedestal
    for code, name, x, y in (("EHSI_HDG", "HDG", -0.062, 2.123), ("EHSI_CRS", "CRS", 0.040, 2.105),
                             ("FUEL_SEL", "FUEL QTY SEL", 0.078, 2.205), ("EXT_TRANS", "EXT FUEL TRANS", 0.080, 2.145)):
        positions, start = SETTINGS.get(code, (4, 0))
        add(code, name, panel_at(x, y, 0.021), KNOB, positions, start)

    add("EHSI_MODE", "EHSI MODE", panel_at(EHSI_KEY[0], EHSI_KEY[1], 0.021), BUTTON, radius=0.009)

    # ---- forward left console
    for u, v, kind, word in AUX_LEFT:
        what = {"knob": KNOB, "button": BUTTON}.get(kind, TOGGLE)
        code = word.replace("-", "_")
        positions, start = SETTINGS.get(code, (4 if what == KNOB else 2, 0))
        add(code, word, aux_at(-1, u, v), what, positions, start, 0.014, AUX_UP, AUX_ON)
    u, v = GEAR_HANDLE
    add("GEAR", "LANDING GEAR", aux_at(-1, u, v + 0.05), HANDLE, 2, 1, 0.024, AUX_UP, AUX_ON)
    add("JETTISON", "EMER STORES JETTISON", aux_at(-1, JETTISON[0], JETTISON[1], 0.016), BUTTON, radius=0.017,
        up=AUX_UP, on=AUX_ON)
    add("DN_LOCK", "DN LOCK REL", aux_at(-1, DOWN_LOCK[0], DOWN_LOCK[1], 0.018), BUTTON, up=AUX_UP, on=AUX_ON)

    # ---- aft consoles
    front, rear, level = AFT
    inner, outer = CONSOLE_X
    for side, rect in ((-1, "console_left"), (1, "console_right")):
        x0, x1 = (-outer, -inner) if side < 0 else (inner, outer)
        for u, v, kind, word in controls(rect):
            at = (x0 + u * (x1 - x0), level, front + v * (rear - front))
            if word == "ENG-CONT":
                # its place on the panel is under the throttle: just inboard of JFS, guarded at PRI
                at, kind = (ENG_CONT_X, level, at[2]), "guard"
            if kind == "window" or hidden(side, at):
                continue
            what = {"knob": KNOB, "guard": GUARD, "light": BUTTON}.get(kind, TOGGLE)
            code = word.replace("-", "_").replace("/", "_")
            # the second of a name on a console is told apart by add(), and starts as its kind does
            key = code
            if used.get(code) and "%s%d" % (code, used[code] + 1) in SETTINGS:
                key = "%s%d" % (code, used[code] + 1)
            positions, start = SETTINGS.get(key, (4 if what == KNOB else 2, 0))
            if used.get(code) and key == code:
                positions, start = (4 if what == KNOB else 2), 0
            if what == BUTTON:
                at = (at[0], level + 0.008, at[2])
            label = {"MAL": "MAL & IND LTS", "AOA": "INDV LTG CONT"}.get(code, word.replace("-", " "))
            add(code, label, at, what, positions, start, 0.011, FLOOR_UP, FLOOR_ON)

    # ---- on the throttle
    add("SPD_BRK", "SPEED BRAKE", (-0.353, 2.344, 4.568), BUTTON, radius=0.010, up=FLOOR_UP, on=FLOOR_ON)
    # the other switches of the throttle go with it (THR_), those of the side stick stay put (STK_); on FlightGear's
    # throttle (throttle.ac) with the lever at half, where its model stands
    for code, name, at, radius in (("THR_DGFT", "DOGFIGHT / MSL OVRD", (-0.372, 2.345, 4.576), 0.009),
                                   ("THR_ANT", "ANT ELEV", (-0.342, 2.331, 4.587), 0.010),
                                   ("THR_CURSOR", "RDR CURSOR", (-0.363, 2.313, 4.548), 0.009),
                                   ("THR_UNCAGE", "MAN RNG / UNCAGE", (-0.373, 2.329, 4.601), 0.009),
                                   ("THR_IDLE", "THROTTLE IDLE / CUTOFF", (-0.345, 2.265, 4.525), 0.0)):
        add(code, name, at, BUTTON, radius=radius, up=FLOOR_UP, on=FLOOR_ON)
    x = CONSOLE_X[0] + STICK[0] * (CONSOLE_X[1] - CONSOLE_X[0])
    _, high, z = aux_at(1, 0, STICK[1])
    high -= 2.158
    for code, name, dx, y, dz, radius in (("STK_WPN", "WPN REL", -0.039, 2.418, -0.027, 0.010),
                                          ("STK_TMS_UP", "TMS FWD", -0.009, 2.434, -0.027, 0.007),
                                          ("STK_TMS_DN", "TMS AFT", -0.009, 2.410, -0.027, 0.007),
                                          ("STK_TMS_RT", "TMS RIGHT", 0.005, 2.422, -0.027, 0.007),
                                          ("STK_DMS", "DMS (SOI)", -0.030, 2.372, -0.033, 0.011),
                                          ("STK_MSL", "MSL STEP", -0.004, 2.368, -0.033, 0.011),
                                          ("STK_CMS", "CMS FWD", -0.040, 2.346, -0.033, 0.010),
                                          ("STK_FOV", "EXPAND / FOV", -0.008, 2.292, -0.012, 0.011)):
        add(code, name, (x + dx, y + high, z + dz), BUTTON, radius=radius, up=FLOOR_UP, on=FLOOR_ON)
    # Physical centre of the knob on the shared altimeter model, animated as a gauge.
    add("FC_QNH", "Altimeter setting", (0.0088, 2.45533, 4.96162), KNOB, 701, 492, radius=0.009)
    return out


def _on_pedestal(controls):
    """What sits on the centre pedestal stands out with it."""
    x0, y0, x1, y1 = PEDESTAL_BOX
    for control in controls:
        x, y, z = control["at"]
        if abs(x) <= x1 and 2.10 <= y <= 2.40 and 4.60 < z < 4.95:
            control["at"] = tuple(round(p + n * PED_OUT, 4) for p, n in zip(control["at"], PANEL_N))
    return controls


CONTROLS = _on_pedestal(build())
