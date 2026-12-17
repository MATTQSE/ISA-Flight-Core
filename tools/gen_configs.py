# Writes the aircraft presets Configs/Aircraft/*.conf (+ .meta) and their prefabs.
# Running it again overwrites hand edits made to those files.
# Numbers of the F-16C and F-15C are rough values from open sources, tuned for the game; they are not data of record.
import pathlib

import f16_data as F16
import f16_layout as PIT
from f16_controls import places, CONTROLS as SWITCHES

ROOT = pathlib.Path(__file__).resolve().parent.parent
PREFIX = "6C2F1A7E9B4D"


def guid(n):
    return "{%s%04X}" % (PREFIX, n)


def num(v):
    if isinstance(v, bool):
        return "1" if v else "0"
    if isinstance(v, tuple):
        return " ".join(num(a) for a in v)
    return "%g" % v


TEST_JET = {
    "name": "ISA TEST JET",
    "Mass": {},
    "Aero": {},
    "Engine": {},
    "Control": {},
    "Gear": {},
    "Structure": {},
    "Placeholder": {},
    "wheels": [((0, 0, 3.2), 45, False), ((-1.2, 0, -0.8), 0, True), ((1.2, 0, -0.8), 0, True)],
    "points": [(0, 1.7, 7.4), (0, 1.8, -7.2), (-5, 1.9, -1.5), (5, 1.9, -1.5), (0, 0.9, 1), (0, 4.8, -5.5), (0, 3.1, 3)],
}

F16C = dict(TEST_JET)
F16C.update({
    # the gear of the free model (gen_f16_exterior.py): its tyres reach 0.04 m, 0.16 below the drawn ones
    "wheels": [((0, -0.16, 3.25), 45, False), ((-1.105, -0.16, -0.79), 0, True), ((1.105, -0.16, -0.79), 0, True)],
    "points": [(0, 1.75, 8.6), (0, 1.9, -6.4), (-4.7, 2.0, -1.5), (4.7, 2.0, -1.5), (0, 0.9, 1), (0, 0.65, -2.6), (0, 5.1, -6.0), (0, 3.1, 3.4)],
    "name": "F-16C Block 52",
    # in the Game Master among the vehicles of the US
    "editor": ("F-16C Block 52", "US"),
    "image": "{6C2F1A7E9B4DC0F0}UI/Textures/EditorPreviews/ISA_FC_F16C.edds",
    "Mass": {"m_fEmptyMass": 8900, "m_fFuelCapacity": 3200, "m_fPayload": 400, "m_vCentreOfGravity": (0, 1.64, 0),
             "m_fInertiaPitch": 75700, "m_fInertiaYaw": 85500, "m_fInertiaRoll": 12900},
    "Aero": {"m_fWingArea": 27.9, "m_fWingSpan": 9.96, "m_fLiftSlope": 5.4, "m_fLiftMax": 1.7, "m_fStallAngle": 28, "m_fStallWidth": 8, "m_fFlapLift": 0.55,
             "m_fDragZero": 0.0175, "m_fInducedDrag": 0.09,
             "m_bAutoFlaps": True},
    # F100-PW-229
    "Engine": {"m_iCount": 1, "m_fThrustMilitary": 90000, "m_fThrustAfterburner": 160000,
               # more push when slow than the real engine, the same when fast
               "m_fRamMilitaryA": -0.35, "m_fRamMilitaryB": 0.24, "m_fRamAfterburnerA": -0.25, "m_fRamAfterburnerB": 0.24, "m_fIdleRpm": 0.68,
               "m_fStartTime": 40, "m_fJfsTime": 8, "m_fShutdownTime": 9},
    # the F-16's flight control computer (cruise gains CAT I and III, takeoff and landing gains)
    "Control": {"m_fMaxG": 9, "m_fMaxAoa": 25.2, "m_fMaxRollRate": 308, "m_fAoaGStart": 15, "m_bLandingGains": True,
                "m_fCat3Aoa": 16, "m_fFullControlPressure": 2500, "m_fGearAoa": 21, "m_fGearAoaKnee": 18, "m_fCat3Roll": 0.6, "m_fGearRoll": 0.55, "m_fRudderFadeStart": 14,
                "m_bRollOnPath": True},
    "Gear": {"m_fMaxSinkRate": 9},
    "Structure": {"m_fRadarSection": 1.2, "m_fLoadedRadarSection": 3, "m_fCrashImpactSpeed": 5},
    "combat": True,
    # 50 NM peak against the clean nose, including VS. Search peaks at 1.1 times nominal.
    "radar": {"m_fDetectRange": 64.9418, "m_fMaxDetectRange": 71.436},
    # nozzle mouth, wing tips and strakes of the model, for flame and vapour
    "fx": {"nozzles": [(0, 1.931, -5.89)], "m_vWingtip": (4.83, 1.95, -1.9), "m_bStrakes": True,
           "m_vStrake": (0.95, 2.18, 0.9), "m_vBody": (0, 1.95, -0.4), "m_fContrailHeight": 8000, "m_fBingoFuel": 680},
    # the model of gen_f16_model.py, in place of the boxes
    "Placeholder": {"m_bShow": False, "m_fLength": 15.06},
    "model": True,
    # the wrists on the side stick and on the throttle of that model
    # on the FlightGear cockpit's stick and throttle grips (gen_f16_cockpit); the axle is the throttle's hinge
    "hands": {"m_vStick": (0.29, 2.30, 4.58), "m_vThrottle": (-0.41, 2.28, 4.49),
              "m_vThrottleAxle": (-0.491, 2.155, 4.547), "m_fThrottleSwing": 26},
    # the corners of that model that may strike the ground
    "points": [(0, 1.85, 7.8), (0, 1.38, -5.7), (-4.82, 1.95, -1.4), (4.82, 1.95, -1.4), (0, 1.05, 1), (0, 5.2, -5.9),
               (0, 3.23, 4.0)],
})

F15C = {
    "name": "F-15C",
    "Mass": {"m_fEmptyMass": 12700, "m_fFuelCapacity": 6100, "m_fPayload": 500, "m_vCentreOfGravity": (0, 2.3, 0),
             "m_fInertiaPitch": 220000, "m_fInertiaYaw": 250000, "m_fInertiaRoll": 38000},
    "Aero": {"m_fWingArea": 56.5, "m_fWingSpan": 13.05, "m_fLiftSlope": 3.8, "m_fLiftMax": 1.6, "m_fStallAngle": 33,
             "m_fDragZero": 0.022, "m_fInducedDrag": 0.13, "m_fDragGear": 0.02, "m_fWaveDrag": 0.025},
    "Engine": {"m_iCount": 2, "m_fThrustMilitary": 64900, "m_fThrustAfterburner": 105700, "m_fFuelMilitary": 1.3,
               "m_fFuelAfterburner": 5.5, "m_fSpoolUpTime": 2.0, "m_fRamAfterburnerB": 0.3},
    "Control": {"m_fMaxG": 9, "m_fMaxAoa": 30, "m_fMaxRollRate": 220, "m_fMaxPitchRate": 38},
    "Gear": {"m_fStaticCompression": 0.22},
    "Structure": {"m_fRadarSection": 5, "m_fLoadedRadarSection": 10},
    "Placeholder": {"m_fLength": 19.4},
    "wheels": [((0, 0, 4.4), 40, False), ((-1.38, 0, -1.0), 0, True), ((1.38, 0, -1.0), 0, True)],
    "points": [(0, 2.2, 9.8), (0, 2.4, -9.4), (-6.5, 2.7, -2), (6.5, 2.7, -2), (0, 1.2, 1), (-1.8, 5.7, -7), (1.8, 5.7, -7), (0, 4, 4)],
}


A10C = {
    "name": "A-10C",
    "Mass": {"m_fEmptyMass": 11300, "m_fFuelCapacity": 4900, "m_fPayload": 1200, "m_vCentreOfGravity": (0, 2.3, 0),
             "m_fInertiaPitch": 160000, "m_fInertiaYaw": 250000, "m_fInertiaRoll": 105000},
    "Aero": {"m_fWingArea": 47, "m_fWingSpan": 17.5, "m_fLiftSlope": 5.0, "m_fLiftMax": 1.6, "m_fStallAngle": 18,
             "m_fStallWidth": 8, "m_fDragZero": 0.03, "m_fInducedDrag": 0.058, "m_fWaveDragStart": 0.65,
             "m_fWaveDragPeak": 1.0, "m_fWaveDrag": 0.08, "m_fFlapLift": 0.7, "m_fFlapDrag": 0.07,
             "m_fDragAirbrake": 0.09},
    "Engine": {"m_iCount": 2, "m_fThrustMilitary": 40300, "m_fThrustAfterburner": 0, "m_fDensityPower": 0.75,
               "m_fRamMilitaryA": -0.55, "m_fRamMilitaryB": 0.1, "m_fFuelIdle": 0.08, "m_fFuelMilitary": 0.42,
               "m_fSpoolUpTime": 2.5},
    "Control": {"m_bFlyByWire": False, "m_fMaxG": 7.3, "m_fBreakingG": 11, "m_fMaxPitchRate": 24, "m_fMaxRollRate": 150,
                "m_fMaxRollAccel": 350, "m_fRollTime": 0.3, "m_fFullControlPressure": 6000},
    "Gear": {"m_fStaticCompression": 0.22, "m_fMaxSinkRate": 6},
    "Structure": {"m_fRadarSection": 4, "m_fLoadedRadarSection": 9},
    "Placeholder": {"m_fLength": 16.3},
    "wheels": [((0, 0, 4.8), 50, False), ((-2.6, 0, -0.6), 0, True), ((2.6, 0, -0.6), 0, True)],
    "points": [(0, 2.0, 8), (0, 2.4, -8), (-8.7, 2.3, -0.5), (8.7, 2.3, -0.5), (0, 1.2, 1), (-2.9, 4.4, -7), (2.9, 4.4, -7), (0, 3.8, 4)],
}

F14A = {
    "name": "F-14A",
    "Mass": {"m_fEmptyMass": 18200, "m_fFuelCapacity": 7300, "m_fPayload": 600, "m_vCentreOfGravity": (0, 2.4, 0),
             "m_fInertiaPitch": 330000, "m_fInertiaYaw": 400000, "m_fInertiaRoll": 95000},
    "Aero": {"m_fWingArea": 54, "m_fWingSpan": 19.5, "m_fLiftSlope": 4.6, "m_fLiftMax": 1.75, "m_fStallAngle": 30,
             "m_fDragZero": 0.025, "m_fInducedDrag": 0.075, "m_bVariableSweep": True, "m_fFlapLift": 0.6,
             "m_fFlapDrag": 0.07, "m_fWaveDrag": 0.032},
    "Engine": {"m_iCount": 2, "m_fThrustMilitary": 55000, "m_fThrustAfterburner": 93000, "m_fRamAfterburnerB": 0.3,
               "m_fSpoolUpTime": 2.8, "m_fFuelMilitary": 1.2, "m_fFuelAfterburner": 5.2},
    "Control": {"m_bFlyByWire": False, "m_fMaxG": 7.5, "m_fBreakingG": 12, "m_fMaxPitchRate": 28, "m_fMaxRollRate": 180,
                "m_fMaxRollAccel": 360, "m_fSupersonicControl": 0.7},
    "Gear": {"m_fStaticCompression": 0.25, "m_fMaxSinkRate": 7.5, "m_fTravel": 0.55},
    "Structure": {"m_fRadarSection": 7, "m_fLoadedRadarSection": 14},
    "Placeholder": {"m_fLength": 19.1},
    "wheels": [((0, 0, 5.6), 45, False), ((-2.5, 0, -1.0), 0, True), ((2.5, 0, -1.0), 0, True)],
    "points": [(0, 2.2, 9.5), (0, 2.5, -9.3), (-9.7, 2.8, -2), (9.7, 2.8, -2), (0, 1.3, 1), (-1.6, 5.0, -6.5), (1.6, 5.0, -6.5), (0, 4, 4.5)],
}

SU30 = {
    "name": "Su-30SM",
    "Mass": {"m_fEmptyMass": 18800, "m_fFuelCapacity": 6000, "m_fPayload": 600, "m_vCentreOfGravity": (0, 2.6, 0),
             "m_fInertiaPitch": 300000, "m_fInertiaYaw": 360000, "m_fInertiaRoll": 60000},
    "Aero": {"m_fWingArea": 62, "m_fWingSpan": 14.7, "m_fLiftSlope": 4.0, "m_fLiftMax": 1.85, "m_fStallAngle": 35,
             "m_fStallWidth": 20, "m_fDragZero": 0.022, "m_fInducedDrag": 0.115, "m_fWaveDrag": 0.028},
    "Engine": {"m_iCount": 2, "m_fThrustMilitary": 79000, "m_fThrustAfterburner": 123000, "m_fVectorAngle": 15,
               "m_fVectorArm": 8, "m_bVectorYaw": True, "m_fRamAfterburnerB": 0.28, "m_fFuelMilitary": 1.6, "m_fFuelAfterburner": 7},
    "Control": {"m_fMaxG": 9, "m_fMaxAoa": 35, "m_fMaxRollRate": 240, "m_fMaxPitchRate": 45},
    "Gear": {"m_fStaticCompression": 0.22},
    "Structure": {"m_fRadarSection": 6, "m_fLoadedRadarSection": 12},
    "Placeholder": {"m_fLength": 21.9},
    "wheels": [((0, 0, 4.9), 45, False), ((-2.2, 0, -0.9), 0, True), ((2.2, 0, -0.9), 0, True)],
    "points": [(0, 2.6, 11), (0, 2.6, -10.8), (-7.4, 2.8, -2.5), (7.4, 2.8, -2.5), (0, 1.3, 1), (-2.2, 6.3, -7), (2.2, 6.3, -7), (0, 4.4, 5)],
}

C17 = {
    "name": "C-17A",
    "Mass": {"m_fEmptyMass": 128000, "m_fFuelCapacity": 50000, "m_fPayload": 20000, "m_vCentreOfGravity": (0, 5, 0),
             "m_fInertiaPitch": 35000000, "m_fInertiaYaw": 50000000, "m_fInertiaRoll": 22000000},
    "Aero": {"m_fWingArea": 353, "m_fWingSpan": 51.8, "m_fLiftZero": 0.2, "m_fLiftSlope": 5.0, "m_fLiftMax": 1.7,
             "m_fStallAngle": 17, "m_fStallWidth": 8, "m_fDragZero": 0.022, "m_fInducedDrag": 0.05,
             "m_fWaveDragStart": 0.76, "m_fWaveDragPeak": 1.0, "m_fWaveDrag": 0.09, "m_fFlapLift": 1.1,
             "m_fFlapDrag": 0.09, "m_fDragGear": 0.018, "m_fDragAirbrake": 0.07, "m_fSpoilerLiftLoss": 0.6},
    "Engine": {"m_iCount": 4, "m_fThrustMilitary": 180000, "m_fThrustAfterburner": 0, "m_fDensityPower": 0.75,
               "m_fRamMilitaryA": -0.6, "m_fRamMilitaryB": 0.15, "m_fReverseThrust": 0.35, "m_fSpoolUpTime": 3.5,
               "m_fSpoolDownTime": 3, "m_fStartTime": 25, "m_fFuelIdle": 0.25, "m_fFuelMilitary": 1.8},
    "Control": {"m_fMaxG": 2.5, "m_fMinG": 0, "m_fMaxAoa": 14, "m_fMinAoa": -4, "m_fMaxPitchRate": 7,
                "m_fMaxPitchAccel": 14, "m_fPitchTime": 0.6, "m_fMaxRollRate": 20, "m_fMaxRollAccel": 20,
                "m_fRollTime": 0.7, "m_fMaxYawRate": 6, "m_fMaxYawAccel": 6, "m_fYawTime": 1, "m_fYawStability": 0.8,
                "m_fPitchStability": 0.6, "m_fFullControlPressure": 4500, "m_fStickRate": 1.5},
    "Gear": {"m_fStaticCompression": 0.35, "m_fTravel": 0.8, "m_fMaxSinkRate": 4.5, "m_fRetractTime": 10,
             "m_fSteerLoad": 0.2},
    "Structure": {"m_fRadarSection": 35, "m_fLoadedRadarSection": 35, "m_fCrashSlideSpeed": 30},
    "Placeholder": {"m_fLength": 53},
    "wheels": [((0, 0, 18), 60, False), ((-5.1, 0, -2.2), 0, True), ((5.1, 0, -2.2), 0, True)],
    "points": [(0, 4, 26), (0, 8, -27), (-25.9, 6.5, -5), (25.9, 6.5, -5), (0, 1.8, 0), (-10, 3.0, 2), (10, 3.0, 2), (0, 16.8, -24)],
}


def control_models(root):
    import json
    def vectors(fields):
        return {k: tuple(v) if k.startswith("m_v") else v for k, v in fields.items()}
    return json.loads((root / "tools/control_models.json").read_text(), object_hook=vectors)


def switch_block(sub, fields, models, static_ids=()):
    # A control with its own geometry replaces the corresponding part of the parked bank.
    values = {**fields, **models.get(fields["m_sId"], {})}
    if fields["m_sId"] in static_ids:
        values["m_bStaticOnly"] = True
    slides = values.pop("m_aSlides", None)
    entry = block(sub, "ISA_FC_SwitchData", values, 3)
    if slides:
        entry[-1:-1] = ["    m_aSlides {", "     " + num(tuple(slides)), "    }"]
    return entry


def block(sub, head, values, indent):
    pad = " " * indent
    out = ['%s%s "%s" {' % (pad, head, sub())]
    for key, value in values.items():
        if isinstance(value, str):
            out.append('%s %s "%s"' % (pad, key, value))
        else:
            out.append("%s %s %s" % (pad, key, num(value)))
    out.append(pad + "}")
    return out


# Armament of the F-16C: M61A1, APG-68(V)5, stations 1 (left tip) to 9 (right tip). Open figures, rounded
MAVERICKS = "AGM65D,AGM65E,AGM65G,AGM65H,AGM65K,AGM65L,AGM65DX2,AGM65DX3,AGM65HX2,AGM65HX3"
PAVEWAYS = "GBU12,GBU12X2,GBU10,GBU24"
HARMS = "AGM88C,AGM88E,AGM88G"

STATIONS = [
    (1, "AIM120C,AIM9M,AIM9X", (-4.9, 1.8, -1.6)),
    (2, "AIM120C,AIM9M,AIM9X", (-4.2, 1.5, -1.4)),
    (3, "AIM120C,AIM9M,AIM9X,MK82,MK82X3,MK84,GBU38,GBU31," + PAVEWAYS + "," + MAVERICKS + "," + HARMS, (-3.1, 1.3, -1.0)),
    (4, "MK82X3,MK84,GBU38,GBU31," + PAVEWAYS + ",TK370," + HARMS, (-1.9, 1.1, -0.7)),
    # the left chin station of the intake, for the HARM targeting system
    (5, "ASQ213", (-0.7, 1.0, 2.6), "5L"),
    (5, "TK300", (0, 0.9, -0.3)),
    # the right chin station of the intake, for the targeting pod
    (5, "AAQ33", (0.7, 1.0, 2.6), "5R"),
    (6, "MK82X3,MK84,GBU38,GBU31," + PAVEWAYS + ",TK370," + HARMS, (1.9, 1.1, -0.7)),
    (7, "AIM120C,AIM9M,AIM9X,MK82,MK82X3,MK84,GBU38,GBU31," + PAVEWAYS + "," + MAVERICKS + "," + HARMS, (3.1, 1.3, -1.0)),
    (8, "AIM120C,AIM9M,AIM9X", (4.2, 1.5, -1.4)),
    (9, "AIM120C,AIM9M,AIM9X", (4.9, 1.8, -1.6)),
]

# stations 1, 2, 3, 4, 5L, 5, 5R, 6, 7, 8, 9. As the USAF's F-16CM flies them: every one keeps two AIM-120C and two
# AIM-9X for itself, the targeting pod rides on the right chin, the 370 gal tanks on 4 and 6
PRESETS = [
    ("CAP: 4x AIM-120C, 2x AIM-9X, 2 tanks, TGP",
     "AIM120C,AIM9X,AIM120C,TK370,,,AAQ33,TK370,AIM120C,AIM9X,AIM120C"),
    ("CAP LONG: 4x AIM-120C, 2x AIM-9X, 3 tanks, TGP",
     "AIM120C,AIM9X,AIM120C,TK370,,TK300,AAQ33,TK370,AIM120C,AIM9X,AIM120C"),
    ("INTERCEPT: 4x AIM-120C, 2x AIM-9X, centre tank (light)",
     "AIM9X,AIM120C,AIM120C,,,TK300,,,AIM120C,AIM120C,AIM9X"),
    ("DOGFIGHT: 4x AIM-9X, 2x AIM-120C", "AIM120C,AIM9X,AIM9X,,,,,,AIM9X,AIM9X,AIM120C"),
    ("SWING: 2x GBU-12, 2x AIM-120C (+2 on 3/7), 2x AIM-9X, centre tank, TGP",
     "AIM120C,AIM9X,AIM120C,GBU12,,TK300,AAQ33,GBU12,AIM120C,AIM9X,AIM120C"),
    ("JDAM: 2x GBU-31, 2 tanks, TGP", "AIM120C,AIM9X,GBU31,TK370,,,AAQ33,TK370,GBU31,AIM9X,AIM120C"),
    ("JDAM LIGHT: 4x GBU-38, centre tank, TGP", "AIM120C,AIM9X,GBU38,GBU38,,TK300,AAQ33,GBU38,GBU38,AIM9X,AIM120C"),
    ("LASER: 4x GBU-12 (TER), 2 tanks, TGP", "AIM120C,AIM9X,GBU12X2,TK370,,,AAQ33,TK370,GBU12X2,AIM9X,AIM120C"),
    ("BUNKER: 2x GBU-24, 2 tanks, TGP", "AIM120C,AIM9X,GBU24,TK370,,,AAQ33,TK370,GBU24,AIM9X,AIM120C"),
    ("CAS: 2x AGM-65L, 2x GBU-12, centre tank, TGP",
     "AIM120C,AIM9X,AGM65L,GBU12,,TK300,AAQ33,GBU12,AGM65L,AIM9X,AIM120C"),
    ("ANTI ARMOUR: 6x AGM-65D (LAU-88), 2 tanks, TGP",
     "AIM120C,AIM9X,AGM65DX3,TK370,,,AAQ33,TK370,AGM65DX3,AIM9X,AIM120C"),
    ("SEAD: 2x AGM-88E, 2 tanks, HTS, TGP", "AIM120C,AIM9X,AGM88E,TK370,ASQ213,,AAQ33,TK370,AGM88E,AIM9X,AIM120C"),
    ("DEAD: 4x AGM-88G, centre tank, HTS, TGP",
     "AIM120C,AIM9X,AGM88G,AGM88G,ASQ213,TK300,AAQ33,AGM88G,AGM88G,AIM9X,AIM120C"),
    ("BOMBS: 6x Mk-82 (TER), 2 tanks", "AIM120C,AIM9X,MK82X3,TK370,,,AAQ33,TK370,MK82X3,AIM9X,AIM120C"),
    ("CLEAN", ",,,,,,,,,,"),
]


RAIL_PREFAB = F16.part_guid(F16.RAIL, F16.PREFAB) + F16.PART_PREFABS + "/ISA_FC_F16C_Rail.et"
PYLON_PREFAB = F16.part_guid(F16.PYLON, F16.PREFAB) + F16.PART_PREFABS + "/ISA_FC_F16C_Pylon.et"


def mount(name, position):
    """Where a station is on the F-16C's model (its hard points and tip launchers), with its rail and pylon."""
    if name not in F16.EXT_EMPTIES:
        return {"m_vPosition": position}
    at = tuple(round(v, 3) for v in F16.EXT_EMPTIES[name])
    values = {"m_vPosition": at}
    if name in ("1", "9"):
        # the launcher on the tip is part of the airframe: the missile hangs outboard of it
        side = -1 if at[0] < 0 else 1
        values.update({"m_vMissile": (side * F16.TIP_GAP, 0, F16.TIP_AHEAD), "m_vHang": (side, 0, 0)})
    if name in ("2", "3", "7", "8"):
        values.update({"m_sRail": RAIL_PREFAB, "m_vMissile": (0, -F16.RAIL_DROP, F16.RAIL_AHEAD), "m_vHang": (0, -1, 0)})
    if name in F16.PYLON_STATIONS:
        values["m_sPylon"] = PYLON_PREFAB
    if name in F16.PYLON_DEPTH:
        values["m_fDrop"] = F16.PYLON_DEPTH[name]
    if name in F16.CANT:
        values["m_fCant"] = F16.CANT[name]
    return values


def combat(sub, radar):
    out = [' m_Combat ISA_FC_CombatData "%s" {' % sub(),
           '  m_sArsenal "%s%s"' % (ARSENAL_GUID, ARSENAL)]
    out += block(sub, "m_Radar ISA_FC_RadarData", radar, 2)
    out += block(sub, "m_Gun ISA_FC_GunData", {"m_vMuzzle": tuple(round(v, 3) for v in F16.EXT_GUN)}, 2)
    out.append("  m_aStations {")
    for number, allowed, position, *label in STATIONS:
        name = label[0] if label else str(number)
        values = {"m_iNumber": number, "m_sAllowed": allowed}
        values.update(mount(name, position))
        if label:
            values["m_sLabel"] = label[0]
        out += block(sub, "ISA_FC_StationData", values, 3)
    out.append("  }")
    out.append("  m_aPresets {")
    for name, stores in PRESETS:
        out += block(sub, "ISA_FC_PresetData", {"m_sName": name, "m_sStores": stores}, 3)
    out += ["  }", " }"]
    return out


ARSENAL = "Configs/Weapons/ISA_FC_Weapons.conf"
ARSENAL_GUID = guid(0x1100)


def weapon(name, kind, **values):
    spec = {"m_sId": name, "m_eKind": kind}
    spec.update({"m_" + key: value for key, value in values.items()})
    return spec


def bomb_model(name, number):
    """A prefab of gen_missile_assets.py."""
    return "{6C2F1A7E9B4D%04X}Prefabs/Weapons/Ammo/%s/ISA_FC_Missile_%s.et" % (number, name, name.replace("-", ""))


# kind: 0 infrared missile, 1 radar missile, 2 bomb
WEAPONS = [
    weapon("AIM120C", sModel="{6C2F1A7E9B4DA250}Prefabs/Weapons/Ammo/AIM-120C/ISA_FC_Missile_AIM120C.et", fLength=3.65,
           kind=1, fMass=157, fDiameter=0.178, fDragCoefficient=0.56, fPropellant=51, fBoostThrust=24000,
           fBoostTime=3, fSustainThrust=10000, fSustainTime=5, fMaxG=35, fNavGain=4, fGuideDelay=0.6, fBattery=150,
           fSeekerRange=16000, fSeekerView=15, fSeekerGimbal=60, bAllAspect=True, fDecoyResistance=0.8, fArmTime=2,
           fFuze=10, fDamage=180, fBlastRadius=15, iCharges=1),
    weapon("AIM9M", sModel="{6C2F1A7E9B4DA050}Prefabs/Weapons/Ammo/AIM-9M/ISA_FC_Missile_AIM9M.et", fLength=2.87,
           kind=0, fMass=86, fDiameter=0.127, fDragCoefficient=0.62, fPropellant=27, fBoostThrust=12000,
           fBoostTime=5.2, fMaxG=35, fNavGain=4, fGuideDelay=0.4, fBattery=30, fSeekerRange=11000, fSeekerView=3,
           fSeekerGimbal=40, bAllAspect=True, fDecoyResistance=0.55, fArmTime=1, fFuze=9, fDamage=140,
           fBlastRadius=11, iCharges=1),
    weapon("AIM9X", sModel="{6C2F1A7E9B4DA150}Prefabs/Weapons/Ammo/AIM-9X/ISA_FC_Missile_AIM9X.et", fLength=3.02,
           kind=0, fMass=85, fDiameter=0.127, fDragCoefficient=0.63, fPropellant=27, fBoostThrust=12000,
           fBoostTime=5.2, fMaxG=55, fNavGain=4, fGuideDelay=0.25, fBattery=35, fSeekerRange=14000, fSeekerView=5,
           fSeekerGimbal=90, bAllAspect=True, fDecoyResistance=0.85, fArmTime=0.8, fFuze=9, fDamage=140,
           fBlastRadius=11, iCharges=1),
    weapon("MK82", 2, sModel=bomb_model("MK-82", 0x6050), fLength=2.22, fMass=227, fDiameter=0.273, fDragCoefficient=0.25, fArmTime=2, fDamage=250, fBlastRadius=25,
           iCharges=3),
    weapon("MK84", 2, sModel=bomb_model("MK-84", 0x6150), fLength=3.28, fMass=925, fDiameter=0.458, fDragCoefficient=0.22, fArmTime=2.5, fDamage=500, fBlastRadius=40,
           iCharges=8),
    weapon("GBU38", 2, sModel=bomb_model("GBU-38", 0x6250), fLength=2.36, bGps=True, fMass=253, fDiameter=0.273, fDragCoefficient=0.28, fMaxG=3, fNavGain=3,
           fGuideDelay=1, fArmTime=3, fDamage=250, fBlastRadius=25, iCharges=3),
    weapon("GBU31", 2, sModel=bomb_model("GBU-31", 0x6350), fLength=3.88, bGps=True, fMass=945, fDiameter=0.458, fDragCoefficient=0.24, fMaxG=3, fNavGain=3,
           fGuideDelay=1, fArmTime=3, fDamage=500, fBlastRadius=40, iCharges=8),
]


def paveway(name, models, length, mass, diameter, drag, turn, gain, gimbal, reach, damage, radius, charges, lead=False):
    # seeker 3: laser. The wings are folded until it has left
    short = name[:3] + "-" + name[3:]
    return weapon(name, 2, eSeeker=3, bLead=lead, sModel=bomb_model(short, models[0]),
                  sModelOut=bomb_model(short + "W", models[1]), fLength=length, fMass=mass, fDiameter=diameter,
                  fDragCoefficient=drag, fMaxG=turn, fNavGain=gain, fGuideDelay=1.5, fSeekerRange=reach,
                  fSeekerGimbal=gimbal, fArmTime=3, fDamage=damage, fBlastRadius=radius, iCharges=charges)


# GBU-12, GBU-10: Paveway II. GBU-24: Paveway III on the BLU-109, better seeker and glide
WEAPONS += [
    paveway("GBU12", (0x6450, 0x6650), 3.27, 277, 0.273, 0.32, 2.5, 3, 45, 12000, 250, 25, 3),
    paveway("GBU10", (0x6550, 0x6750), 4.32, 944, 0.458, 0.28, 2.5, 3, 45, 12000, 500, 40, 8),
    paveway("GBU24", (0x6850, 0x6950), 4.39, 1050, 0.370, 0.24, 4, 4, 55, 15000, 450, 30, 6, lead=True),
]


def maverick(letter, seeker, mass, reach, heavy, lead=False):
    # a shaped charge of 57 kg, or the penetrator of 136 kg
    damage, radius, charges = (450, 18, 5) if heavy else (220, 8, 2)
    return weapon("AGM65" + letter, 3, eSeeker=seeker, bLead=lead,
                  sModel="{6C2F1A7E9B4D%04X}Prefabs/Weapons/Ammo/AGM-65%s/ISA_FC_Missile_AGM65%s.et" % (
                      0xA350 + "DEGHKL".index(letter) * 0x100, letter, letter),
                  fLength=2.49, fMass=mass, fDiameter=0.305, fDragCoefficient=0.35, fPropellant=35,
                  fBoostThrust=30000, fBoostTime=0.6, fSustainThrust=9000, fSustainTime=3.6, fMaxG=16, fNavGain=4,
                  fGuideDelay=0.3, fBattery=105, fSeekerRange=reach, fSeekerGimbal=42, fArmTime=1, fDamage=damage,
                  fBlastRadius=radius, iCharges=charges)


def harm(letter, seeker, mass, reach, active, model, length, diameter, drag, propellant, boost, sustain, sustain_time,
         battery):
    return weapon("AGM88" + letter, 4, eSeeker=seeker, fActiveRange=active,
                  sModel="{6C2F1A7E9B4D%04X}Prefabs/Weapons/Ammo/AGM-88%s/ISA_FC_Missile_AGM88%s.et" % (
                      model, letter, letter),
                  fLength=length, fMass=mass, fDiameter=diameter, fDragCoefficient=drag, fPropellant=propellant,
                  fBoostThrust=boost, fBoostTime=3.8, fSustainThrust=sustain, fSustainTime=sustain_time, fMaxG=18,
                  fNavGain=4, fGuideDelay=0.8, fBattery=battery, fSeekerRange=reach, fSeekerGimbal=60, fArmTime=2,
                  fFuze=8, fDamage=300, fBlastRadius=22, iCharges=2)


# seeker: 1 heat image, 2 television (CCD), 3 laser, 4 anti radiation, 5 anti radiation with memory and own radar
WEAPONS += [
    maverick("D", 1, 220, 12000, False),
    maverick("E", 3, 293, 14000, True),
    maverick("G", 1, 304, 13000, True),
    maverick("H", 2, 211, 13000, False),
    maverick("K", 2, 306, 13000, True),
    maverick("L", 3, 293, 15000, True, lead=True),
    harm("C", 4, 361, 150000, 0, 0xA950, 4.17, 0.254, 0.45, 130, 55000, 12000, 14, 400),
    harm("E", 5, 361, 150000, 3000, 0xAA50, 4.17, 0.254, 0.45, 130, 55000, 12000, 14, 400),
    harm("G", 5, 467, 300000, 4000, 0xAB50, 4.06, 0.292, 0.21, 205, 66000, 14000, 26, 700),
]


def store(name, code, label, carried="", count=0, mass=0, fuel=0, drag=0, **more):
    spec = {"m_sId": name, "m_sCode": code, "m_sName": label, "m_sWeapon": carried, "m_iCount": count,
            "m_fMass": mass, "m_fFuel": fuel, "m_fDrag": drag}
    spec.update({"m_" + key: value for key, value in more.items()})
    return spec


# the triple ejector rack and its places: x outboard, y up, z forward
TER = bomb_model("TER-9A", 0x6A50)
TER_IN, TER_OUT, TER_LOW = (-0.215, -0.055, 0), (0.215, -0.055, 0), (0, -0.247, 0)
# the triple launcher of the Maverick. With two on it the inboard rail, by the wheel door, is left empty
LAU88 = bomb_model("LAU-88", 0x6D50)
LAU_IN, LAU_OUT, LAU_LOW = (-0.34, -0.15, 0), (0.34, -0.15, 0), (0, -0.52, 0)

STORES = [
    store("AIM120C", "A120C", "AIM-120C AMRAAM", "AIM120C", 1, mass=45, drag=0.0006),
    store("AIM9M", "A-9LM", "AIM-9M Sidewinder", "AIM9M", 1, mass=45, drag=0.0004),
    store("AIM9X", "A-9X", "AIM-9X Sidewinder", "AIM9X", 1, mass=45, drag=0.0003),
    store("MK82", "M82", "Mk-82 500 lb", "MK82", 1, mass=100, drag=0.0008),
    store("MK82X3", "TER M82", "3x Mk-82 on TER-9/A", "MK82", 3, mass=145, drag=0.0024, sRack=TER, vPlace1=TER_IN,
          vPlace2=TER_OUT, vPlace3=TER_LOW),
    store("MK84", "M84", "Mk-84 2000 lb", "MK84", 1, mass=100, drag=0.0018),
    store("GBU38", "GB38", "GBU-38 JDAM 500 lb", "GBU38", 1, mass=100, drag=0.0009),
    store("GBU31", "GB31", "GBU-31 JDAM 2000 lb", "GBU31", 1, mass=100, drag=0.002),
    store("GBU12", "GB12", "GBU-12 Paveway II 500 lb (laser)", "GBU12", 1, mass=100, drag=0.0010),
    store("GBU12X2", "TER GB12", "2x GBU-12 on TER-9/A", "GBU12", 2, mass=145, drag=0.0022, sRack=TER,
          vPlace1=TER_OUT, vPlace2=TER_LOW),
    store("GBU10", "GB10", "GBU-10 Paveway II 2000 lb (laser)", "GBU10", 1, mass=100, drag=0.0022),
    store("GBU24", "GB24", "GBU-24 Paveway III penetrator (laser)", "GBU24", 1, mass=100, drag=0.0024),
    store("AGM65D", "A65D", "AGM-65D Maverick (IIR, 57 kg)", "AGM65D", 1, mass=60, drag=0.0010),
    store("AGM65E", "A65E", "AGM-65E Maverick (laser, 136 kg)", "AGM65E", 1, mass=60, drag=0.0010),
    store("AGM65G", "A65G", "AGM-65G Maverick (IIR, 136 kg)", "AGM65G", 1, mass=60, drag=0.0010),
    store("AGM65H", "A65H", "AGM-65H Maverick (CCD, 57 kg)", "AGM65H", 1, mass=60, drag=0.0010),
    store("AGM65K", "A65K", "AGM-65K Maverick (CCD, 136 kg)", "AGM65K", 1, mass=60, drag=0.0010),
    store("AGM65L", "A65L", "AGM-65L Maverick (laser, 136 kg)", "AGM65L", 1, mass=60, drag=0.0010),
    store("AGM65DX2", "2 A65D", "2x AGM-65D Maverick (IIR) on LAU-88", "AGM65D", 2, mass=211, drag=0.0024,
          sRack=LAU88, vPlace1=LAU_OUT, vPlace2=LAU_LOW),
    store("AGM65DX3", "3 A65D", "3x AGM-65D Maverick (IIR) on LAU-88", "AGM65D", 3, mass=211, drag=0.0032,
          sRack=LAU88, vPlace1=LAU_IN, vPlace2=LAU_OUT, vPlace3=LAU_LOW),
    store("AGM65HX2", "2 A65H", "2x AGM-65H Maverick (CCD) on LAU-88", "AGM65H", 2, mass=211, drag=0.0024,
          sRack=LAU88, vPlace1=LAU_OUT, vPlace2=LAU_LOW),
    store("AGM65HX3", "3 A65H", "3x AGM-65H Maverick (CCD) on LAU-88", "AGM65H", 3, mass=211, drag=0.0032,
          sRack=LAU88, vPlace1=LAU_IN, vPlace2=LAU_OUT, vPlace3=LAU_LOW),
    store("AGM88C", "A88C", "AGM-88C HARM", "AGM88C", 1, mass=55, drag=0.0013),
    store("AGM88E", "A88E", "AGM-88E AARGM", "AGM88E", 1, mass=55, drag=0.0013),
    store("AGM88G", "A88G", "AGM-88G AARGM-ER", "AGM88G", 1, mass=55, drag=0.0012),
    store("AAQ33", "TGP", "AN/AAQ-33 Sniper targeting pod", mass=202, drag=0.0012, bPod=True, fStartTime=60,
          sModel="{6C2F1A7E9B4DAC50}Prefabs/Weapons/Ammo/AAQ-33/ISA_FC_Missile_AAQ33.et"),
    store("TK370", "TK370", "370 gal wing tank", mass=170, fuel=1120, drag=0.0025,
          sModel=F16.part_guid(16, F16.PREFAB) + F16.PART_PREFABS + "/ISA_FC_F16C_Tank370.et"),
    store("TK300", "TK300", "300 gal centerline tank", mass=180, fuel=910, drag=0.0018,
          sModel=F16.part_guid(17, F16.PREFAB) + F16.PART_PREFABS + "/ISA_FC_F16C_Tank300.et"),
    store("ASQ213", "HTS", "AN/ASQ-213 HARM targeting system", mass=39, drag=0.0006, bHts=True,
          sModel="{6C2F1A7E9B4DAD50}Prefabs/Weapons/Ammo/ASQ-213/ISA_FC_Missile_ASQ213.et"),
]

AMMO = [
    {"m_sName": "PGU-28A/B SAPHEI", "m_fMuzzleSpeed": 1050, "m_fDrag": 0.0004, "m_fDamage": 14},
    {"m_sName": "M56 HEI", "m_fMuzzleSpeed": 1030, "m_fDrag": 0.00058, "m_fDamage": 11},
]


def arsenal():
    n = [0x8000 - 0x800]

    def sub():
        n[0] += 1
        return guid(n[0])

    out = ["ISA_FC_Arsenal {"]
    for field, kind, items in (("m_aWeapons", "ISA_FC_WeaponData", WEAPONS), ("m_aStores", "ISA_FC_StoreData", STORES),
                               ("m_aAmmo", "ISA_FC_AmmoData", AMMO)):
        out.append(" %s {" % field)
        for item in items:
            out += block(sub, kind, item, 2)
        out.append(" }")
    out += ["}", ""]
    return "\n".join(out)


def parts():
    """The moving parts of the F-16C."""
    out = [" m_aParts {"]
    extra = 0
    names = [part[1] for part in F16.moving()]
    for index, name, hinge, axis, drive, around in F16.placed():
        values = {"m_sModel": F16.part_guid(index, F16.PREFAB) + F16.part_prefab(index),
                  "m_vHinge": tuple(round(v, 4) for v in hinge), "m_vAxis": tuple(round(v, 4) for v in axis)}
        for key, value in drive.items():
            if key in ("ring", "phase", "centre", "radius"):
                continue
            field = {"gear": "m_bGear", "stowed": "m_bStowed", "pilotControl": "m_bPilotControl",
                     "spinAxis": "m_vSpinAxis", "spinCenter": "m_vSpinCenter",
                     "pedalSlide": "m_fPedalSlide"}.get(key, "m_f" + key.capitalize())
            if key == "parent":
                field, value = "m_iParent", names.index(value)
            values[field] = value
        if "ring" in drive:
            values["m_fAround"] = round(around, 3)
            own = "{%s%04X}" % (PREFIX, 0xF400 + extra)
            extra += 1
        else:
            own = F16.part_guid(index, 0x38)
        out += block(lambda: own, "ISA_FC_PartData", values, 2)
    # The sleeve is stationary and surrounds the independently animated turbine.
    out += block(lambda: F16.part_guid(57, 0x38), "ISA_FC_PartData", {
        "m_sModel": F16.part_guid(57, F16.PREFAB) + F16.PART_PREFABS + "/ISA_FC_F16C_Liner.et",
        "m_vHinge": (0, F16.NOZZLE_CENTRE, -5.205), "m_vAxis": (1, 0, 0)}, 2)
    out.append(" }")
    return out


def cockpit():
    """Where the live screens of the F-16C are, and its combining glass."""
    index = len(F16.PARTS) + 3
    out = [' m_Cockpit ISA_FC_CockpitData "%s" {' % F16.part_guid(index, 0x38)]
    values = (("m_sScreens", '"%s%s/ISA_FC_F16C_Screens.et"' % (F16.part_guid(index, F16.PREFAB), F16.PART_PREFABS)),
              ("m_sLayout", '"{%sC010}UI/layouts/ISA_FC_Cockpit.layout"' % PREFIX),
              ("m_vEye", "%s %s %s" % F16.EYE), ("m_fHudHalf", 0.07), ("m_fHudBottom", 2.71),
              ("m_fHudTop", 2.9), ("m_fHudZ", PIT.HUD_Z), ("m_fHudBottomZ", 4.965),
              ("m_fHudTopZ", 4.79), ("m_fHudScale", PIT.HUD_LAYOUT), ("m_bStrokeDisplays", 1))
    out += ["  %s %s" % pair for pair in values]
    # no models of a kind: every switch is the FlightGear cockpit's own, moving or part of it
    out.append("  m_aSwitches {")
    # the FlightGear cockpit's own switches (gen_f16_cockpit): where they are and how they move
    import gen_f16_cockpit as FG
    fg = FG.switches()
    for number, c in enumerate(SWITCHES):
        e = fg.get(c["id"])
        at = c["at"]
        if e and e["source"] not in FG.OWN_PLACE:
            at = tuple(round(v, 4) for v in e["centre"])
        out += ['   ISA_FC_SwitchData "{%s%04X}" {' % (PREFIX, 0xF000 + number), '    m_sId "%s"' % c["id"],
                '    m_sName "%s"' % c["name"], "    m_vPosition %s %s %s" % at, "    m_vUp %s %s %s" % c["up"],
                "    m_vOn %s %s %s" % c["on"], "    m_fRadius %s" % c["radius"], "    m_iKind %d" % c["kind"],
                "    m_iPositions %d" % c["positions"], "    m_iStart %d" % c["start"],
                '    m_sPlaces "%s"' % places(c["id"], c["positions"], c["kind"])]
        if e and not e["static"]:
            out += ['    m_sModel "%s"' % FG.switch_prefab(number, c["id"]),
                    "    m_vPivot %s" % " ".join("%.5f" % v for v in e["pivot"]),
                    "    m_vAxis %s" % " ".join("%.5f" % v for v in e["axis"]),
                    "    m_aTurns {", "     %s" % " ".join("%.2f" % v for v in e["turns"]), "    }",
                    "    m_aSlides {", "     %s" % " ".join("%.5f" % v for v in e["slides"]), "    }"]
        out.append("   }")
    out.append("  }")
    # the instruments' needles, dials and drums, each turned as FlightGear turns it
    out.append("  m_aGauges {")
    for i, g in enumerate(FG.gauges()):
        out += ['   ISA_FC_GaugeData "{%s%04X}" {' % (PREFIX, 0xFA00 + i * 8), '    m_sName "%s"' % g["name"],
                '    m_sModel "%s"' % FG.gauge_prefab(i, g["name"]),
                "    m_vPivot %s" % " ".join("%.5f" % v for v in g["pivot"]), "    m_aTerms {"]
        for k, t in enumerate(g["terms"]):
            out += ['     ISA_FC_GaugeTerm "{%s%04X}" {' % (PREFIX, 0xFA00 + i * 8 + 1 + k),
                    "      m_iValue %d" % t["value"], "      m_bSlide %d" % int(t["slide"]),
                    "      m_vCentre %s" % " ".join("%.5f" % v for v in t["centre"]),
                    "      m_vAxis %s" % " ".join("%.5f" % v for v in t["axis"]),
                    "      m_aIn {", "       %s" % " ".join("%g" % v for v in t["in"]), "      }",
                    "      m_aOut {", "       %s" % " ".join("%g" % v for v in t["out"]), "      }", "     }"]
        out += ["    }", "   }"]
    out += ["  }", " }"]
    return out


def config(spec, base):
    out = ["ISA_FC_AircraftData {", ' m_sName "%s"' % spec["name"]]
    if spec.get("presentation"):
        out.append(' m_sPresentationId "%s"' % spec["presentation"])
    n = [base]

    def sub():
        n[0] += 1
        return guid(n[0])

    for part in ("Mass", "Aero", "Engine", "Control", "Gear", "Structure", "Placeholder"):
        out.append(' m_%s ISA_FC_%sData "%s" {' % (part, part, sub()))
        for key, value in spec[part].items():
            out.append("  %s %s" % (key, num(value)))
        if part == "Gear":
            out.append("  m_aWheels {")
            for pos, steer, brake in spec["wheels"]:
                out += ['   ISA_FC_Wheel "%s" {' % sub(), "    m_vPosition %s" % num(pos),
                        "    m_fSteer %s" % num(steer), "    m_bBrake %s" % num(brake), "   }"]
            out.append("  }")
        if part == "Structure":
            out.append("  m_aPoints {")
            for pos in spec["points"]:
                out += ['   ISA_FC_Point "%s" {' % sub(), "    m_vPosition %s" % num(pos), "   }"]
            out.append("  }")
        out.append(" }")
    if spec.get("fx"):
        out.append(' m_Fx ISA_FC_FxData "%s" {' % sub())
        out.append("  m_aNozzles {")
        for pos in spec["fx"]["nozzles"]:
            out += ['   ISA_FC_Point "%s" {' % sub(), "    m_vPosition %s" % num(pos), "   }"]
        out.append("  }")
        out += ["  %s %s" % (key, num(value)) for key, value in spec["fx"].items() if key != "nozzles"]
        out.append(" }")
    if spec.get("hands"):
        out.append(' m_Hands ISA_FC_HandsData "%s" {' % sub())
        out += ["  %s %s" % (key, num(value)) for key, value in spec["hands"].items()]
        out.append(" }")
    if spec.get("combat"):
        out += combat(sub, spec.get("radar", {}))
    if spec.get("model"):
        out += parts()
        out += cockpit()
    if spec.get("configure"):
        spec["configure"](out, sub)
    out += ["}", ""]
    return "\n".join(out)


def meta(path_guid, rel, resource_class):
    out = ["MetaFileClass {", ' Name "%s%s"' % (path_guid, rel), " Configurations {",
           "  %s PC {" % resource_class, "  }"]
    for platform in ("XBOX_ONE", "XBOX_SERIES", "PS4", "PS5", "HEADLESS"):
        out += ["  %s %s : PC {" % (resource_class, platform), "  }"]
    out += [" }", "}", ""]
    return "\n".join(out)


# the still model of the moving parts, for the editor and the placing preview (ISA_FC_ParkedParts)
PARKED_CHILD = ''' {
  ISA_FC_ParkedParts : "%s%s/ISA_FC_F16C_Parked.et" {
   ID "6C2F1A7E9B4DEB73"
  }
 }
''' % (F16.part_guid(F16.PARKED, F16.PREFAB), F16.PART_PREFABS)


def prefab(name, conf_guid, conf_rel, spec, base):
    n = [base]

    def sub():
        n[0] += 1
        return guid(n[0])

    cg = spec["Mass"].get("m_vCentreOfGravity", (0, 1.8, 0))
    long = spec["Placeholder"].get("m_fLength", 15)
    seat_z = round(long * 0.2, 2)
    seat_y = round(cg[1] + 0.2, 2)
    seat_x = 0
    mesh = ""
    if spec.get("model"):
        # the cockpit is built round the eye, so the seat follows it
        seat_z = F16.EYE[2]
        seat_x = F16.SEAT_ASIDE
        seat_y = round(F16.EYE[1] - F16.SEAT_BELOW_EYE, 2)
        mesh = '  MeshObject "{%sE8F0}" {\n   Object "%s%s/F16C.xob"\n  }\n' % (PREFIX, F16.part_guid(0, F16.XOB), F16.FOLDER)
    if spec.get("mesh"):
        seat_x, seat_y, seat_z = spec["seat"]
        mesh = spec["mesh"]
    editor = ""
    if spec.get("editor"):
        label, faction = spec["editor"]
        editor = "\n".join([
            '  SCR_EditableVehicleComponent "%s" {' % guid(base + 0xE0), "   m_EntityType VEHICLE",
            '   m_UIInfo SCR_EditableVehicleUIInfo "%s" {' % guid(base + 0xE1), '    Name "%s"' % label,
            '    m_sFaction "%s"' % faction] + (['    m_Image "%s"' % spec["image"]] if spec.get("image") else []) + [
            "    m_aAuthoredLabels {",
            "     ENTITYTYPE_VEHICLE FACTION_%s" % faction, "    }", "    m_aAutoLabels {",
            "     FACTION_%s ENTITYTYPE_VEHICLE" % faction, "    }", "    m_EntityBudgetCost {",
            '     SCR_EntityBudgetValue "%s" {' % guid(base + 0xE2), "      m_BudgetType VEHICLES", "      m_Value 1",
            "     }", '     SCR_EntityBudgetValue "%s" {' % guid(base + 0xE3), "      m_BudgetType CAMPAIGN",
            "     }", "    }", "   }", "   m_bAutoRegister ALWAYS", "   m_vIconPos 0 6 0", "   m_Flags 5", "  }", ""])
    doors, slots, contexts = [], [], []
    seats = [("Pilot", "cockpit", (seat_x, seat_y, seat_z))]
    if spec.get("rear_seat"):
        seats.append(("Rear", "rear_cockpit", spec["rear_seat"]))
    for door, (slot, context, position) in enumerate(seats):
        values = {"c%d" % i: guid(base + door * 0x40 + i) for i in (9, 10, 11, 12, 14, 15)}
        values.update(slot=slot, context=context, door=door, seat_x=position[0], seat_y=position[1], seat_z=position[2])
        doors.append("""    CompartmentDoorInfo "{c9}" {{
     ContextName "{context}"
     EntryPositionInfo PointInfo "{c10}" {{
      Offset -2.2 0 {seat_z}
     }}
     ExitPositionInfo PointInfo "{c11}" {{
      Offset -2.2 0 {seat_z}
     }}
     ExitTeleportPositionInfo PointInfo "{c12}" {{
      Offset -2.2 0.2 {seat_z}
     }}
    }}""".format(**values))
        slots.append("""    CargoCompartmentSlot {slot} : "{{9BD4548866DA1807}}Prefabs/Vehicles/Core/Configs/CargoCompartment_Base.conf" {{
     CompartmentAction SCR_GetInUserAction "{{5086CC2FCCAA457D}}" {{
      ParentContextList {{
       "{context}"
      }}
      VisibilityRange 5
     }}
     GetOutAction SCR_GetOutAction "{{509D56665A8C6923}}" {{
      ParentContextList {{
       "{context}"
      }}
     }}
     PassengerPositionInfo EntitySlotInfo "{{699366C6D607AD06}}" {{
      Offset {seat_x} {seat_y} {seat_z}
     }}
     SeatType 1
     DoorInfoList {{
      {door}
     }}
    }}""".format(**values))
        contexts.append("""    UserActionContext "{c14}" {{
     ContextName "{context}"
     Position PointInfo "{c15}" {{
      Offset -0.9 1.4 {seat_z}
     }}
     Radius 1.2
    }}""".format(**values))
    children = PARKED_CHILD if name == "F16C" else ""
    if spec.get("parked"):
        children = spec["parked"]
    sound_bank = spec.get("sound_bank", guid(0xD000) + "Sounds/Jet/ISA_FC_Jet.acp")
    if spec.get("twin_audio"):
        outlets = sorted(spec["fx"]["nozzles"])
        if len(outlets) != 2 or not outlets[0][0] < 0 < outlets[1][0]:
            raise ValueError("Twin sound needs one emitter on each side of the centreline")
        nodes = []
        for side, pos in enumerate(outlets):
            start = base + 0xD0 + side * 4
            nodes += ["  GenericEntity {", '   ID "%s"' % guid(start)[1:-1], "   components {",
                      '    Hierarchy "%s" {' % guid(start + 1), "    }",
                      '    SignalsManagerComponent "%s" {' % guid(start + 2), "    }",
                      '    ISA_FC_JetSoundComponent "%s" {' % guid(start + 3),
                      "     Filenames {", '      "%s"' % sound_bank, "     }", "     IncludeInactive 1",
                      "    }", "   }", "   coords " + num(pos), "  }"]
        if not children:
            children = " {\n }\n"
        opening, closing = children.rsplit("}", 1)
        children = opening.rstrip() + "\n" + "\n".join(nodes) + "\n }" + closing
    return """Vehicle {{
 ID "{eid}"
 components {{
{editor}  SignalsManagerComponent "{c1}" {{
  }}
  ISA_FC_JetSoundComponent "{c19}" {{
   Filenames {{
    "{sound_bank}"
   }}
   IncludeInactive 1
  }}
  ControllersManagerComponent "{c2}" {{
  }}
{mesh}  ISA_FC_AircraftComponent "{c3}" {{
   m_sData "{conf_guid}{conf_rel}"
  }}
  Hierarchy "{c4}" {{
  }}
  SCR_VehicleCameraDataComponent "{c5}" {{
   m_fHeight 3
   m_fBobScale 0
   m_fShakeScale 0
   m_fSpeedMax 600
   m_fDist_Max {dmax}
   m_fDist_Min {dmin}
   m_fDist_Desired {dist}
   m_fFOV_SpeedAdjustMax 0
   m_3rdPersonRollFactor 0.2
   m_3rdPersonPitchFactor 0.9
   m_fRollFactor 0
   m_fPitchFactor 0
   m_pCameraAlignData SCR_VehicleCameraAlignment "{c6}" {{
    m_bEnableGamepad 0
   }}
   m_pPivot PointInfo "{c7}" {{
    Offset 0 {pivot} 0
   }}
  }}
  SCR_BaseCompartmentManagerComponent "{c8}" {{
   DoorInfoList {{
{doors}
   }}
   CompartmentSlots {{
{slots}
   }}
  }}
  ActionsManagerComponent "{c13}" {{
   ActionContexts {{
{contexts}
   }}
  }}
  VehicleAnimationComponent "{c16}" {{
   AnimGraph "{{FA439A24DBFB7E5C}}Assets/Vehicles/Wheeled/UAZ469/workspaces/UAZ.agr"
   AnimInstance "{{8ABBE281172915CA}}Assets/Vehicles/Wheeled/UAZ469/workspaces/UAZ_vehicle.asi"
   StartNode "VehicleMasterControl"
   AnimInjection AnimationAttachmentInfo "{c17}" {{
    AnimGraph "{{FA439A24DBFB7E5C}}Assets/Vehicles/Wheeled/UAZ469/workspaces/UAZ.agr"
    AnimInstance "{{33E7ECD51715F4CE}}Assets/Vehicles/Wheeled/UAZ469/workspaces/UAZ_player.asi"
    BindingName "Vehicle"
   }}
   AutoVariablesBind 1
  }}
  SCR_DamageManagerComponent "{{6C2F1A7E9B4D{damage:04X}}}" {{
   "Additional hit zones" {{
    SCR_HitZone Airframe {{
     HZDefault 1
     MaxHealth 100000
     "Collision multiplier" 0
     "Melee multiplier" 0
     "Kinetic multiplier" 0.05
     "Fragmentation multiplier" 0.02
     "Explosive multiplier" 0.3
     "Incendiary multiplier" 0.1
    }}
   }}
  }}
  RplComponent "{c18}" {{
   "Rpl State Override" Runtime
   "Parent Node From Parent Entity" 0
  }}
 }}
{children} coords 0 0 0
}}
""".format(eid="%s%04X" % (PREFIX, base), conf_guid=conf_guid, conf_rel=conf_rel,
           dmax=round(long * 1.6), dmin=round(long * 1.2), dist=round(long * 1.4), pivot=round(cg[1] + 1.5, 2),
           doors="\n".join(doors), slots="\n".join(slots), contexts="\n".join(contexts), mesh=mesh, editor=editor,
           sound_bank=sound_bank,
           children=children, damage=0xF600 + (base - 0x5000) // 0x100, **{"c%d" % i: sub() for i in range(1, 20)})


def write(rel, text):
    path = ROOT / rel
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding="utf-8", newline="\n")


if __name__ == "__main__":
    write(ARSENAL, arsenal())
    write(ARSENAL + ".meta", meta(ARSENAL_GUID, ARSENAL, "CONFResourceClass"))

    for i, (key, spec) in enumerate((("TestJet", TEST_JET), ("F16C", F16C), ("F15C", F15C), ("A10C", A10C),
                                     ("F14A", F14A), ("Su30SM", SU30), ("C17A", C17))):
        if key == "F16C":
            continue  # its existing resource IDs are generated by the standalone addon
        conf_rel = "Configs/Aircraft/ISA_FC_%s.conf" % key
        conf_guid = guid(0x1000 + i)
        write(conf_rel, config(spec, 0x3000 + i * 0x100))
        write(conf_rel + ".meta", meta(conf_guid, conf_rel, "CONFResourceClass"))
        et_rel = "Prefabs/Vehicles/Planes/ISA_FC_%s.et" % key
        write(et_rel, prefab(key, conf_guid, conf_rel, spec, 0x5000 + i * 0x100))
        write(et_rel + ".meta", meta(guid(0x1020 + i), et_rel, "EntityTemplateResourceClass"))
        print("wrote", conf_rel, et_rel)
