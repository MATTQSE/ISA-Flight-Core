"""Which object of the FlightGear cockpit (gen_f16_cockpit) each switch of f16_controls is.

SWITCHES: our id -> (the .ac file the object comes from, the object's name[, how]).
how, when given:
  "static"  the object stays in the cockpit as it is and only the place to click moves onto it (the buttons of the
            stick and the throttle, which ride on those; lamps and legends FlightGear draws flat)
otherwise the object is cut out and moves: as FlightGear's own animation of it says, or, where FlightGear leaves it
still, like the nearest switch of the same make on the same panel that it does move (a press into the panel for a
button, a turn about the face for a knob).
"""

_MFD_OSB = {}
for _i in range(5):
    _MFD_OSB[1 + _i] = "MFDButtonT%d" % (1 + _i)
    _MFD_OSB[6 + _i] = "MFDButtonR%d" % (1 + _i)
    _MFD_OSB[11 + _i] = "MFDButtonB%d" % (5 - _i)
    _MFD_OSB[16 + _i] = "MFDButtonL%d" % (5 - _i)

LC, LA = "panels_mlu_left-console.ac", "panels_mlu_left-aux-console.ac"
RC, RA = "panels_mlu_right-console.ac", "panels_mlu_right-aux-console.ac"

SWITCHES = {
    # the glare shield's left side, the eyebrow and the threat warning
    "RF": ("misc.ac", "quiet-switch"), "LASER": ("misc.ac", "laser-arm-switch"), "ECM": ("misc.ac", "ecm-enbl"),
    "ALT_REL": ("misc.ac", "alt-rel-button"), "MASTER_ARM": ("misc.ac", "master-arm-switch"),
    "ADV_MODE": ("misc.ac", "adv-mode-button"), "ROLL_AP": ("misc.ac", "roll-hold-switch"),
    "PITCH_AP": ("misc.ac", "pitch-hold-switch"),
    "DED_BRT": ("stdby-adi.ac", "button"),
    "CAUTION": ("eyebrow_left.ac", "master_reset"), "F_ACK": ("eyebrow_left.ac", "f-ack"),
    "IFF_IDENT": ("eyebrow_left.ac", "iff"),
    "RWR_MODE": ("US_threat_warning_prime.ac", "handoff", "static"),
    "RWR_LAUNCH": ("US_threat_warning_prime.ac", "launch", "static"),
    "RWR_PRI": ("US_threat_warning_prime.ac", "pri", "static"),
    "RWR_UNK": ("US_threat_warning_prime.ac", "unk", "static"),
    "RWR_TEST": ("US_threat_warning_prime.ac", "test", "static"),
    "RWR_T": ("US_threat_warning_prime.ac", "sep", "static"),
    # the up-front controls
    "ICP_COM1": ("icp.ac", "com1"), "ICP_COM2": ("icp.ac", "com2"), "ICP_IFF": ("icp.ac", "iff"),
    "ICP_LIST": ("icp.ac", "list"), "ICP_A-A": ("icp.ac", "a-a"), "ICP_A-G": ("icp.ac", "a-g"),
    "ICP_1": ("icp.ac", "1"), "ICP_2": ("icp.ac", "2"), "ICP_3": ("icp.ac", "3"), "ICP_RCL": ("icp.ac", "rcl"),
    "ICP_4": ("icp.ac", "4"), "ICP_5": ("icp.ac", "5"), "ICP_6": ("icp.ac", "6"), "ICP_ENTR": ("icp.ac", "entr"),
    "ICP_7": ("icp.ac", "7"), "ICP_8": ("icp.ac", "8"), "ICP_9": ("icp.ac", "9"), "ICP_0": ("icp.ac", "0"),
    "ICP_WX": ("icp.ac", "wx"), "ICP_INC": ("icp.ac", "cursor-up"), "ICP_DEC": ("icp.ac", "cursor-down"),
    # the four-way switch is one rocker: it tips for up and down; return and sequence are clicked beside it
    "DCS_UP": ("icp.ac", "rtn_seq", "static"), "DCS_DN": ("icp.ac", "switchSquareDown", "static"),
    "DCS_RTN": ("icp.ac", "switchSquareLeft", "static"), "DCS_SEQ": ("icp.ac", "switchSquareRight", "static"),
    "DRIFT": ("icp.ac", "drift"), "WHEEL_SYM": ("icp.ac", "sym"), "WHEEL_BRT": ("icp.ac", "brt"),
    "WHEEL_RET": ("icp.ac", "depr_ret"), "WHEEL_CONT": ("icp.ac", "cont"),
    # the centre pedestal
    "EHSI_HDG": ("EHSI.ac", "HSI_hdg-knob"), "EHSI_CRS": ("EHSI.ac", "HSI_course-knob"),
    "EHSI_MODE": ("EHSI.ac", "button"),
    "FUEL_SEL": ("fuel-qty-sel.ac", "FQS_sel-knob"), "EXT_TRANS": ("fuel-qty-sel.ac", "FQS_fuel-trans-switch"),
    # the left auxiliary console
    "GND_JETT": (LA, "SW_GND_JETT"), "BRAKES": (LA, "SW_BRAKES_CHAN"), "PARKING": (LA, "SW_PARKING_BRAKE"),
    "STORES_CFG": (LA, "SW_STORES_CONFIG"), "HORN": (LA, "horn_silencer"), "LIGHTS": (LA, "light-land-switch"),
    "HOOK": (LA, "SW_HOOK"), "RWR": (LA, "RWR_50_switch"), "JMR": (LA, "JMR_50_switch"),
    "MWS": (LA, "MWS_50_switch"), "O1": (LA, "01_50_switch"), "O2": (LA, "02_50_switch"),
    "CH": (LA, "CH_50_switch"), "FL": (LA, "FL_50_switch"), "JETT": (LA, "JETT_50_switch"),
    "PRGM": (LA, "EW_RIGHT_50_0", "static"), "MODE": (LA, "MODE_50_knob"),
    "SYMBOLOGY": (LA, "HMCS_SYM_INT_KNOB"),
    "3_AMP": (LA, "TWA_POWER", "static"), "DIM": (LA, "TWA_ALTITUDE", "static"),
    "GEAR": (LA, "gear_lever"), "JETTISON": (LA, "EMER_JETT"), "DN_LOCK": (LA, "DN-LOCK-REL", "static"),
    # the left console
    "OVRD": (LC, "SW_MPO"), "JFS": (LC, "SW_JET_FUEL"), "ENG_CONT": (LC, "eec-switch"),
    "MAX_POWER": (LC, "SW_MAX_POWER"), "EPU": (LC, "SW_EPU"), "FLCS": (LC, "SW_FLCS_TEST"),
    "BATT": (LC, "dim-reset"), "MAIN_PWR": (LC, "SW_MAIN_POWER"), "CAUTION2": (LC, "CAUTION_RESET"),
    "MASTER": (LC, "SW_MASTER_FUEL"), "TANK_INERT": (LC, "SW_TANK_INERTING"), "ENG_FEED": (LC, "SW_KNOB_ENG_FEED"),
    "AIR_REFUEL": (LC, "SW_AIR_REFUEL"), "DIGITAL": (LC, "SW_DBU"), "ALT_FLAPS": (LC, "SW_ALT_FLAPS_50"),
    "MANUAL_TF": (LC, "SW_MAN_TF_FLYUP"), "LE_FLAPS": (LC, "SW_LE_FLAPS_50"), "FLCS_RESET": (LC, "SW_FLCS-RESET"),
    "BIT": (LC, "SW_FLCS_BIT"), "FIRE": (LC, "FIRE_OHEAT_DETECT"), "OXY_QTY": (LC, "SW_TEST_OXY"),
    "MAL_IND": (LC, "MAL_IND_LTS"), "PROBE_HEAT": (LC, "SW_PROBE_HEAT"),
    "FUNCTION": (LC, "uhf-knob.01"), "MODE2": (LC, "uhf-knob.02"), "COMM1": (LC, "COMM1_KNOB"),
    "COMM2": (LC, "COMM2_KNOB"), "INTERCOM": (LC, "intercom-knob"), "TACAN": (LC, "tacan-vol-knob"),
    "1": (LC, "ecm-1", "static"), "2": (LC, "ecm-2", "static"), "3": (LC, "ecm-3", "static"),
    "FRM": (LC, "ecm-frm", "static"), "SPL": (LC, "ecm-spl", "static"), "XMIT": (LC, "SW_ECM_XMIT"),
    "HUD_FWD": (LC, "AVTR_DISP-SEL"), "AVTR": (LC, "AVTR_SW"),
    "MASTER2": (LC, "SW_KNOB_IFF_MASTER_50"), "M_4": (LC, "SW_KNOB_IFF_C_AND_I"),
    "ENABLE": (LC, "SW_IFF_CODE_50"), "REPLY": (LC, "SW_IFF_REPLY_50"),
    "ANTI_COLL": (LC, "SW_ANTI_COLLISION_50"), "FLASH": (LC, "SW_POS_LIGHTS_50"),
    "FORM": (LC, "SW_KNOB_EXT_FORM_LIGHT_50"), "MASTER3": (LC, "SW_MASTER_50"),
    "ROLL": (LC, "roll-trim-wheel_50"), "PITCH": (LC, "pitch-trim-wheel_50"),
    "YAW": (LC, "SW_KNOB_MAN_TRIM_YAW_50"), "AP_DISC": (LC, "SW_TRIM_DISC_50"),
    # the right console
    "L_HDPT": (RC, "l-hdpt-switch"), "R_HDPT": (RC, "r-hdpt-switch"), "FCR": (RC, "fcr-switch"),
    "RDR_ALT": (RC, "rdr-alt-switch"), "ZEROIZE": (RC, "zeroize-switch"), "VOICE": (RC, "voice-msg-switch"),
    "VV_VAH": (RC, "w_vah-switch"), "SPEED": (RC, "tas-switch"), "ATT_FPM": (RC, "att_fpm-switch"),
    "ALT": (RC, "altrad-switch"), "DED_DATA": (RC, "deddata-switch"), "BRT": (RC, "autobrt-switch"),
    "DEPR_RET": (RC, "depr-ret-switch"), "TEST": (RC, "test-step-switch"), "CONSENT": (RC, "nuke-consent-switch"),
    "PLAIN": (RC, "plain-switch"), "CONSOLES": (RC, "console-primary-knob"), "INST_PNL": (RC, "inst-pnl-primary-knob"),
    "DED": (RC, "data-entry-display-knob"), "FLOOD": (RC, "console-flood-knob"), "MAL": (RC, "mal-ind-lts-switch"),
    "AOA": (RC, "indv-lgt-cont"), "TEMP": (RC, "TEMP_knob"), "SOURCE": (RC, "AirSource_knob"),
    "SUPPLY": (RC, "O2"), "DILUTER": (RC, "EM-NO-TE"), "EMERG": (RC, "PBG"),
    "MODE3": (RC, "KY_58_KNOB_MODE"), "FILL": (RC, "KY_58_KNOB_PULL"), "VOL": (RC, "KY_58_VOL_KNOB"),
    "PLAIN2": (RC, "TD_knob"), "MMC": (RC, "mmc-switch"), "ST_STA": (RC, "st-sta-switch"), "MFD": (RC, "mfd-switch"),
    "UFC": (RC, "ufc-switch"), "MAP": (RC, "mms-switch"), "GPS": (RC, "gps-switch"), "DL": (RC, "dl-switch"),
    "INS": (RC, "INS_knob"), "ENGINE": (RC, "anti-ice-switch"), "IFF": (RC, "ant-sel-iff-switch"),
    "UHF": (RC, "ant-sel-uhf-switch"), "DTU": (RC, "DTU_1", "static"), "LOCK": (RC, "DTU_0", "static"),
    # on the throttle and the stick: they ride on those, so only the place to click is theirs
    "SPD_BRK": ("throttle.ac", "speed_brake", "static"), "THR_DGFT": ("throttle.ac", "dogfight", "static"),
    "THR_ANT": ("throttle.ac", "antenna", "static"), "THR_CURSOR": ("throttle.ac", "cursor", "static"),
    "THR_UNCAGE": ("throttle.ac", "range", "static"), "THR_IDLE": ("throttle.ac", "PINKY_SWITCH_HANDLE", "static"),
    "STK_WPN": ("F-16-FS.ac", "Pickle", "static"), "STK_TMS_UP": ("F-16-FS.ac", "Target-Man", "static"),
    "STK_TMS_DN": ("F-16-FS.ac", "Target-Man", "static"), "STK_TMS_RT": ("F-16-FS.ac", "Target-Man", "static"),
    "STK_DMS": ("F-16-FS.ac", "Display-Man", "static"), "STK_MSL": ("F-16-FS.ac", "Missile-Step", "static"),
    "STK_CMS": ("F-16-FS.ac", "Counter-Measures", "static"), "STK_FOV": ("F-16-FS.ac", "Pinky", "static"),
}

for _side, _src in (("L", "mfd.ac"), ("R", "mfd-r.ac")):
    for _n, _obj in _MFD_OSB.items():
        SWITCHES["MFD%s_%d" % (_side, _n)] = (_src, _obj)
    SWITCHES["MFD%s_GAIN" % _side] = (_src, "MFDButtonGain")
    SWITCHES["MFD%s_SYM" % _side] = (_src, "MFDButtonSym")
    SWITCHES["MFD%s_BRT" % _side] = (_src, "MFDButtonBrightness")
    SWITCHES["MFD%s_CON" % _side] = (_src, "MFDButtonCon")

# objects that move with a switch they are part of: (source, object) -> the object it rides with
COMPANIONS = {
    (LA, "gear_lever_light"): "gear_lever",
    (LA, "light-land-switch.01"): "light-land-switch",
    ("misc.ac", "ecm-enbl-on"): "ecm-enbl", ("misc.ac", "ecm-enbl-off"): "ecm-enbl",
}

# those FlightGear leaves still that move like another rather than like the nearest of their make
LIKE = {"ICP_WX": "ICP_ENTR"}
