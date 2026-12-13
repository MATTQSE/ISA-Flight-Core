# Writes the jet's sounds: Sounds/Jet/*.wav (synthesised, no recordings; the gun is ISA Naval Core's), the signal file that hands the
# script's loudness and pitch to them, and the audio project ISA_FC_Jet.acp.
# The loops are built in the frequency domain, so each one closes on itself without a seam.
# Node numbers of an .acp tell their kind (number % 1024); learnt in ISA Naval Core, where it was checked in game.
import pathlib
import subprocess
import wave

import numpy as np

ROOT = pathlib.Path(__file__).resolve().parent.parent
FOLDER = "Sounds/Jet/"
PREVIEW = ROOT / "tools" / "preview"
RATE = 44100
PREFIX = "6C2F1A7E9B4D"
NL = chr(10)
rng = np.random.default_rng(16)


def guid(n):
    return "{%s%04X}" % (PREFIX, n)


ACP_GUID, SIG_GUID, WAV_BASE = guid(0xD000), guid(0xD001), 0xD010


# ---------------------------------------------------------------- building blocks
def times(seconds):
    return np.arange(int(round(seconds * RATE))) / RATE


def band(n, low, high, slope=0.25):
    """noise between two frequencies, periodic over n samples, unit rms"""
    f = np.fft.rfftfreq(n, 1 / RATE)
    gain = 1 / (1 + (low / np.maximum(f, 1e-3)) ** (2 / slope)) / (1 + (f / high) ** (2 / slope))
    gain[0] = 0
    spectrum = gain * np.exp(2j * np.pi * rng.random(len(f)))
    out = np.fft.irfft(spectrum, n)
    return out / (np.sqrt(np.mean(out ** 2)) + 1e-12)


def tone(n, pitch, phase=None):
    """a sine with a whole number of cycles in n samples"""
    cycles = max(1, int(round(pitch * n / RATE)))
    if phase is None:
        phase = rng.random() * 2 * np.pi
    return np.sin(2 * np.pi * cycles * np.arange(n) / n + phase)


def slow(n, rate):
    """a wandering value around 0, about 'rate' times a second"""
    return band(n, 0.2, rate, 0.4)


def crackle(n, per_second, long=0.006, low=150, high=3500):
    """the tearing of a supersonic exhaust: sharp random cracks"""
    out = np.zeros(n)
    count = int(per_second * n / RATE)
    size = int(long * RATE)
    decay = np.exp(-np.arange(size) / (size / 4))
    for start in rng.integers(0, n, count):
        shot = rng.standard_normal(size) * decay * rng.lognormal(0, 0.6)
        out[(start + np.arange(size)) % n] += shot
    f = np.fft.rfftfreq(n, 1 / RATE)
    out = np.fft.irfft(np.fft.rfft(out) * ((f > low) & (f < high)), n)
    return out / (np.sqrt(np.mean(out ** 2)) + 1e-12)


def fade(x, rise=0.005, fall=0.05):
    x = x.copy()
    a, b = int(rise * RATE), int(fall * RATE)
    x[:a] *= np.linspace(0, 1, a)
    x[-b:] *= np.linspace(1, 0, b)
    return x


# ---------------------------------------------------------------- loops
def whine():
    """the fan and compressor heard from ahead: the F100's rising howl"""
    n = len(times(4))
    out = np.zeros(n)
    for pitch, loud in ((1180, 0.35), (2230, 1.0), (2248, 0.7), (3340, 0.42), (4470, 0.30), (6710, 0.12)):
        out += loud * tone(n, pitch) * (1 + 0.15 * slow(n, 7))
    out += 0.55 * band(n, 1800, 5200) + 0.25 * band(n, 300, 900)
    return out


def roar():
    n = len(times(5))
    return (band(n, 45, 220) + 0.8 * band(n, 220, 900) + 0.35 * band(n, 900, 3000)) * (1 + 0.10 * slow(n, 9))


def burner():
    n = len(times(5))
    body = band(n, 25, 140) * 1.3 + band(n, 140, 700) * 0.9 + band(n, 700, 4000) * 0.25
    return body * (1 + 0.20 * slow(n, 14)) + 0.75 * crackle(n, 260)


def far():
    """what is left of it kilometres away: a rolling rumble"""
    n = len(times(6))
    return (band(n, 25, 110) + 0.5 * band(n, 110, 380)) * np.clip(1 + 0.35 * slow(n, 2.5), 0.2, 2)


def jfs():
    """the jet fuel starter, a small turbine that turns the big one"""
    n = len(times(3))
    out = np.zeros(n)
    for pitch, loud in ((880, 0.4), (2640, 1.0), (2661, 0.5), (4390, 0.6), (7050, 0.2)):
        out += loud * tone(n, pitch) * (1 + 0.1 * slow(n, 12))
    return out + 0.8 * band(n, 900, 8000) + 0.4 * band(n, 120, 500) * (1 + 0.5 * tone(n, 47))


def cabin():
    """the engine through the airframe and the helmet"""
    n = len(times(4))
    out = band(n, 40, 260) * 1.0 + band(n, 260, 900) * 0.25
    out += 0.30 * tone(n, 392) + 0.16 * tone(n, 784) + 0.08 * tone(n, 1960) * (1 + 0.2 * slow(n, 5))
    return out


def air():
    """cooling air and the slipstream over the canopy"""
    n = len(times(5))
    return (band(n, 500, 2600) + 0.45 * band(n, 2600, 7500) + 0.35 * band(n, 120, 500)) * (1 + 0.06 * slow(n, 6))


def buffet():
    n = len(times(3))
    thump = np.clip(1 + 0.9 * slow(n, 16), 0, 3)
    return (band(n, 28, 90) * 1.2 + 0.5 * band(n, 90, 300) + 0.1 * band(n, 600, 2000)) * thump


# the gun is the Phalanx of ISA Naval Core (the same M61 barrels), copied into tools/gun_raw
GUN_RAW = ROOT / "tools" / "gun_raw"
GUN_FASTER = 100 / 75          # that one fires 75 rounds a second, the F-16's 100


def borrowed(name):
    with wave.open(str(GUN_RAW / name), "rb") as f:
        return np.frombuffer(f.readframes(f.getnframes()), "<i2").astype(float) / 32768


def faster(x, share):
    return np.interp(np.arange(0, len(x) - 1, share), np.arange(len(x)), x)


def gun():
    """the steady middle of the burst, a whole number of rounds, its end folded over its beginning"""
    x = borrowed("ciws_burst.wav")
    period = RATE / 75
    start, long, over = int(0.03 * RATE), int(round(27 * period)), int(round(2 * period))
    piece = x[start:start + long + over].copy()
    mix = np.linspace(0, 1, over)
    piece[:over] = piece[:over] * mix + piece[long:] * (1 - mix)
    return faster(piece[:long], GUN_FASTER)


def gunstop():
    """the barrels running down"""
    return fade(faster(borrowed("ciws_spin_down.wav"), GUN_FASTER), 0.002, 0.2)


def growl():
    """the AIM-9 seeker searching: a low rough buzz"""
    n = len(times(2))
    buzz = sum(tone(n, 205 * k, 0) / k for k in range(1, 9))
    return buzz * np.clip(1 + 0.8 * slow(n, 28), 0, 2) + 0.2 * band(n, 200, 1500)


def lock():
    """the seeker on its target: higher, clean and steady"""
    n = len(times(1))
    sweep = 2 * np.pi * 760 * np.arange(n) / RATE + 2.2 * tone(n, 18, 0)
    return np.sin(sweep) + 0.35 * np.sin(2 * sweep) + 0.15 * np.sin(3 * sweep)


def rwr_lock():
    """a radar is tracking us: its own pulses as an old receiver gives them to the ear, deep in static. Chosen by ear.
    Every swell and wobble fits the 10 s a whole number of times, so that the loop does not show"""
    own = np.random.default_rng(7)
    n = len(times(10))
    t = np.arange(n) / RATE

    def narrow(x, low, high):
        s = np.fft.rfft(x)
        f = np.fft.rfftfreq(n, 1 / RATE)
        s *= np.clip((f - low * 0.6) / (low * 0.4), 0, 1) * np.clip((high * 1.4 - f) / (high * 0.4), 0, 1)
        return np.fft.irfft(s, n)

    def unit(x):
        return x / (np.sqrt(np.mean(x ** 2)) + 1e-12)

    pulses = np.zeros(n)
    for prf in (940, 1003):
        one = np.zeros(n)
        at = 0.0
        while at < n - 1:
            k = int(at)
            strength = 1 + 0.4 * own.standard_normal()
            one[k] += strength * (1 - (at - k))
            one[k + 1] += strength * (at - k)
            pace = prf * (1 + 0.03 * np.sin(2 * np.pi * 0.7 * at / RATE) + 0.03 * np.sin(2 * np.pi * 2.3 * at / RATE))
            at += RATE / pace * (1 + 0.03 * own.standard_normal())
        pulses += unit(one)
    pulses = unit(pulses) * (1 - 0.3 * (1 + np.sin(2 * np.pi * 6 * t + 2 * np.sin(2 * np.pi * 0.9 * t))))
    static = unit(narrow(own.standard_normal(n), 500, 3200))
    static *= 0.5 + 0.5 * np.abs(np.sin(np.pi * 6 * t)) + 0.4 * np.sin(2 * np.pi * 1.7 * t)
    hum = np.sin(2 * np.pi * 400 * t + 3 * np.sin(2 * np.pi * 5 * t)) + np.sin(2 * np.pi * 431 * t)
    mix = pulses + 1.4 * static + 0.25 * unit(hum)
    return np.tanh(narrow(unit(mix), 250, 3800) * 1.1)


def seek():
    """the seeker has caught something: the growl an octave up. A recording stands in for this"""
    n = len(times(2))
    buzz = sum(tone(n, 410 * k, 0) / k for k in range(1, 6))
    return buzz * np.clip(1 + 0.6 * slow(n, 28), 0, 2) + 0.2 * band(n, 800, 2500)


def horn():
    """the gear warning: the horn interrupted"""
    t = times(1)
    n = len(t)
    gate = np.clip(8 * np.sin(2 * np.pi * 4 * t), 0, 1)
    return (tone(n, 250, 0) + 0.5 * tone(n, 500, 0) + 0.3 * tone(n, 750, 0)) * gate


def lowspeed():
    """the low speed warning: the horn of the recording (240 Hz and its third) held steady"""
    n = len(times(1))
    return tone(n, 240, 0) + 0.12 * tone(n, 720, 0)


# The warning receiver's figures are the ones quoted for the F-16 on the Falcon BMS forum (topic 10668): a new radar
# is two 400 ms bursts chirped 25 ms on and off, 3000 Hz for an aircraft's and 500 Hz for one on the ground; a launch
# is 1000 Hz (515 Hz when it is repeated) 100 ms on and off for 2 s; a radar listened to closely ticks 75 ms in
# 1486 ms (airborne) or 48 ms in 800 ms (ground)
def pip(long, pitch, on, off):
    """a tone of the receiver, switched on and off"""
    t = times(long)
    # the harmonics measured on the recorded launch tone
    wave_ = sum(level * np.sin(2 * np.pi * k * pitch * t) for k, level in ((1, 1.0), (3, 0.31), (5, 0.17), (7, 0.12))
                if k * pitch < 8000)
    edge = 0.0015
    u = t % (on + off)
    return wave_ * np.clip(np.minimum(u, on - u) / edge, 0, 1)


def rwr_track():
    return pip(1.486, 3000, 0.075, 1.411)


def rwr_ground():
    return pip(0.8, 500, 0.048, 0.752)


def roll():
    """tyres and struts over concrete: rumble and the beat of the slab joints"""
    n = len(times(4))
    out = band(n, 25, 120) + 0.4 * band(n, 120, 700) + 0.1 * band(n, 700, 3000)
    out *= np.clip(1 + 0.25 * slow(n, 10), 0.2, 2)
    thud = np.exp(-np.arange(2600) / 500) * np.sin(2 * np.pi * 55 * np.arange(2600) / RATE) * 6
    for start in range(0, n - 2600, RATE // 3):
        out[start:start + 2600] += thud
    return out


# ---------------------------------------------------------------- each radar's own voice in the headset
# the clean pulses of the radar: for every kind one sound while it searches and one while it holds us.
# (cycle [ms], bursts (start, length) [ms], pitch [Hz], {harmonic: dB}). Pitches, harmonics and the search rhythms of
# fighter, unknown, sa2, sa5, sa8, sa10 and patriot were measured from a demonstration of the ALR-56M's sounds
# (youtu.be/SJi36xpZFf4); nothing of its audio is used. gun, and most tracking rhythms, are made to go with them
SQUARE = {1: 0, 3: -11, 5: -20, 7: -23, 9: -29}
BUZZ = {1: -18, 2: -24, 3: -20, 4: -24, 9: -31, 10: 0, 11: -35}
SA2 = {1: -1, 2: 0, 3: -14}
SA5 = {1: -15, 2: 0}
SA8 = {1: 0, 2: -7, 3: -12, 4: -15, 5: -13}
SA10 = {1: 0, 2: -11, 3: -18}
PAT = {1: 0, 2: -12}
SA10_CLUSTER = ((0, 6), (62, 12), (86, 14), (150, 16), (182, 20))
PAT_CLUSTER = ((0, 10), (32, 6), (52, 8), (92, 8), (130, 10), (168, 8))
# in the order of the numbers in ISA_FC_Warnings.Voice
RADARS = (
    ("sam", (900, ((0, 60), (90, 60)), 1100, SQUARE), (180, ((0, 60), (90, 60)), 1100, SQUARE)),
    ("fighter", (1472, ((0, 75),), 3000, {1: 0}), (110, ((0, 55),), 3000, {1: 0})),
    ("sa2", (1500, ((0, 90),), 1875, SA2), (1450, ((0, 830), (1430, 20)), 1875, SA2)),
    ("sa5", (2960, tuple((i * 23, 10) for i in range(6)), 2105, SA5), (23, ((0, 10),), 2105, SA5)),
    ("sa8", (900, ((0, 120),), 1359, SA8), (1000, ((0, 1000),), 1359, SA8)),
    ("sa10", (792, SA10_CLUSTER, 1562, SA10), (230, SA10_CLUSTER, 1562, SA10)),
    ("patriot", (920, PAT_CLUSTER, 2040, PAT), (220, PAT_CLUSTER, 2040, PAT)),
    # sa11 and the rhythm of sa6 follow fainter, less certain measurements; sa3, sa15 and hawk are made
    ("sa3", (1100, ((0, 35), (55, 35), (110, 35)), 650, SA10), (70, ((0, 45),), 650, SA10)),
    ("sa6", (1156, ((0, 22), (70, 38), (122, 10), (144, 10)), 780, SA8), (190, ((0, 22), (70, 38), (122, 10), (144, 10)), 780, SA8)),
    ("sa11", (730, ((0, 15), (30, 10), (45, 10)), 1300, SA10), (90, ((0, 15), (30, 10), (45, 10)), 1300, SA10)),
    ("sa15", (500, ((0, 25), (60, 25)), 2600, PAT), (60, ((0, 35),), 2600, PAT)),
    ("hawk", (1250, ((0, 140),), 1700, SQUARE), (260, ((0, 180),), 1700, SQUARE)),
    # aircraft the mod does not have: heard from recordings in tools/recorded, else as any fighter
) + tuple((name, (1472, ((0, 75),), 3000, {1: 0}), (110, ((0, 55),), 3000, {1: 0})) for name in
          ("mig21", "mig23", "mig25", "mig29", "mig31", "f4", "f5", "f14", "f15", "f18", "mirage")

)


def radar_voice(cycle, bursts, pitch, levels):
    one = int(round(cycle * RATE / 1000))
    count = max(1, int(np.ceil(3000 / cycle)))
    out = np.zeros(one * count)
    # a note that never stops has to close on itself
    steady = len(bursts) == 1 and bursts[0][1] >= cycle
    if steady:
        pitch = round(pitch * len(out) / RATE) * RATE / len(out)
    t = np.arange(len(out)) / RATE
    note = sum(10 ** (db / 20) * np.sin(2 * np.pi * pitch * h * t) for h, db in levels.items() if pitch * h < 8000)
    if steady:
        return note / np.max(np.abs(note))
    for c in range(count):
        for at, long in bursts:
            i = c * one + int(at * RATE / 1000)
            m = min(int(long * RATE / 1000), len(out) - i)
            edge = np.clip(np.minimum(np.arange(m), m - 1 - np.arange(m)) / (0.0012 * RATE), 0, 1)
            out[i:i + m] = note[i:i + m] * edge
    return out / np.max(np.abs(out))


RADAR_LOOPS = tuple(("v_%s_%s" % (name, way), (lambda spec: lambda: radar_voice(*spec))(spec),
                     0.17 if len(spec[1]) == 1 and spec[1][0][1] >= spec[0] else 0.3, None)
                    for name, search, track in RADARS for way, spec in (("s", search), ("t", track)))


# ---------------------------------------------------------------- the pilot's ears
def beeps(notes, long=0.06, gap=0.02):
    out = []
    for pitch in notes:
        u = times(long)
        out += [fade(np.sin(2 * np.pi * pitch * u) + 0.4 * np.sign(np.sin(2 * np.pi * pitch * u)), 0.003, 0.006),
                np.zeros(int(gap * RATE))]
    return np.concatenate(out)


def new_radar(pitch):
    # three bursts, the quiet between them 1.2 times as long as a burst
    burst = pip(0.3, pitch, 0.025, 0.025)
    quiet = np.zeros(6 * len(burst) // 5)
    return np.concatenate([burst, quiet, burst, quiet, burst])


def rwr_newu():
    """new, and not known to be airborne or on the ground: two bursts of 400 ms at the airborne pitch"""
    burst = pip(0.4, 3000, 0.025, 0.025)
    return np.concatenate([burst, np.zeros(len(burst)), burst])


def rwr_new():
    return new_radar(3000)


def rwr_newg():
    return new_radar(500)


def rwr_test():
    # the one beep of the receiver's self test
    return beeps((1500,), long=0.25, gap=0.0)


def rwr_status():
    """a radar already known has changed what it does: two beeps. Pitch and length are chosen, not measured"""
    beep = pip(0.12, 2000, 0.12, 0.001)
    return np.concatenate([beep, np.zeros(int(0.1 * RATE)), beep])


def rwr_launch():
    return pip(2.0, 1000, 0.1, 0.1)


def rwr_testlaunch():
    """the launch warning as the self test sounds it: 2.4 s, as long as the tracking tone before it"""
    x = recorded("rwr_launch")
    if x is None:
        x = rwr_launch()
    return np.resize(x[:int(2.0 * RATE)], int(2.4 * RATE))


def rwr_relaunch():
    return pip(2.0, 515, 0.1, 0.1)


def click():
    """a toggle going over"""
    t = times(0.09)
    n = len(t)
    return fade(band(n, 900, 6000) * np.exp(-t / 0.004) + 0.6 * np.sin(2 * np.pi * 420 * t) * np.exp(-t / 0.012)
                + 0.5 * band(n, 1500, 7000) * np.where(t > 0.022, np.exp(-np.maximum(t - 0.022, 0) / 0.003), 0), 0.001, 0.01)


def key():
    """a button of the data entry panel or a display"""
    t = times(0.06)
    n = len(t)
    return fade(band(n, 1200, 5000) * np.exp(-t / 0.0035) + 0.3 * np.sin(2 * np.pi * 700 * t) * np.exp(-t / 0.008),
                0.001, 0.01)


# the voice message system. Spoken by Windows' own voice, then made to sound like it comes through the headset
VOICES = (("pullup", "Pull up. Pull up."), ("altitude", "Altitude. Altitude."), ("warning", "Warning. Warning."),
          ("caution_voice", "Caution. Caution."), ("bingo", "Bingo. Bingo."), ("counter", "Counter."),
          ("chaffflare", "Chaff. Flare."), ("low", "Low."), ("out", "Out."))
RAW = ROOT / "tools" / "voice_raw"


def speak():
    missing = [(name, words) for name, words in VOICES if not (RAW / (name + ".wav")).exists()]
    if not missing:
        return
    RAW.mkdir(parents=True, exist_ok=True)
    script = ["Add-Type -AssemblyName System.Speech",
              "$v = New-Object System.Speech.Synthesis.SpeechSynthesizer",
              "$v.SelectVoice('Microsoft Zira Desktop')", "$v.Rate = 1",
              "$f = New-Object System.Speech.AudioFormat.SpeechAudioFormatInfo(44100, "
              "[System.Speech.AudioFormat.AudioBitsPerSample]::Sixteen, [System.Speech.AudioFormat.AudioChannel]::Mono)"]
    for name, words in missing:
        script += ["$v.SetOutputToWaveFile('%s', $f)" % (RAW / (name + ".wav")), "$v.Speak('%s')" % words]
    script.append("$v.Dispose()")
    subprocess.run(["powershell", "-NoProfile", "-Command", "; ".join(script)], check=True)


def spoken(name):
    def build():
        speak()
        with wave.open(str(RAW / (name + ".wav")), "rb") as f:
            x = np.frombuffer(f.readframes(f.getnframes()), "<i2").astype(float) / 32768
        loud = np.nonzero(np.abs(x) > 0.01)[0]
        x = x[max(0, loud[0] - 400):loud[-1] + 2000]
        f = np.fft.rfftfreq(len(x), 1 / RATE)
        x = np.fft.irfft(np.fft.rfft(x) * ((f > 380) & (f < 3400)), len(x))
        x = np.tanh(3.2 * x / np.max(np.abs(x)))
        return fade(x + 0.015 * band(len(x), 400, 3400), 0.004, 0.03)
    return build


# ---------------------------------------------------------------- single sounds
def lightoff():
    t = times(2.6)
    n = len(t)
    thump = band(n, 25, 160) * np.exp(-t / 0.35) * np.clip(t / 0.03, 0, 1) * 1.8
    rush = band(n, 200, 2500) * np.clip(t / 0.8, 0, 1) * np.exp(-np.maximum(t - 0.8, 0) / 0.8) * 0.7
    return fade(thump + rush, 0.003, 0.4)


def abstart():
    t = times(1.4)
    n = len(t)
    thump = band(n, 20, 130) * np.exp(-t / 0.16) * 2.4
    whoosh = band(n, 130, 2200) * np.clip(t / 0.08, 0, 1) * np.exp(-t / 0.5)
    return fade(thump + whoosh, 0.002, 0.2)


def boom():
    """a sonic boom: the two shock waves of nose and tail, a tenth of a second apart, and their rolling after"""
    t = times(2.4)
    n = len(t)
    out = np.zeros(n)
    for at, loud in ((0.05, 1.0), (0.16, 0.85)):
        u = t - at
        out += loud * np.where((u >= 0) & (u < 0.035), 1 - u / 0.0175, 0) * 3.5
        out += loud * band(n, 18, 120) * np.where(u >= 0, np.exp(-np.maximum(u, 0) / 0.22), 0)
    out += 0.35 * band(n, 25, 200) * np.exp(-t / 0.9)
    return fade(out, 0.001, 0.5)


def shutdown():
    t = times(3.0)
    n = len(t)
    clunk = (band(n, 80, 900) + 0.5 * tone(n, 310)) * np.exp(-t / 0.045)
    hiss = band(n, 900, 7000) * np.clip(t / 0.2, 0, 1) * np.exp(-t / 0.7) * 0.35
    return fade(clunk + hiss, 0.002, 0.4)


def touchdown():
    t = times(1.2)
    n = len(t)
    screech = np.sin(2 * np.pi * np.cumsum(1500 - 500 * np.clip(t / 0.35, 0, 1)) / RATE)
    screech = (screech * 0.7 + band(n, 900, 3500) * 0.6) * np.clip(t / 0.01, 0, 1) * np.exp(-t / 0.16)
    thud = band(n, 22, 110) * np.exp(-t / 0.18) * 1.6
    return fade(screech + thud, 0.002, 0.2)


def gear():
    t = times(4.2)
    n = len(t)
    pump = (tone(n, 430) * 0.4 + tone(n, 860) * 0.2 + band(n, 150, 1200) * 0.5) * np.clip(t / 0.15, 0, 1) \
        * np.clip((3.8 - t) / 0.1, 0, 1)
    clunk = (band(n, 50, 600) * 2.2) * np.where(t >= 3.8, np.exp(-np.maximum(t - 3.8, 0) / 0.07), 0)
    return fade(pump + clunk, 0.01, 0.1)


def missile():
    t = times(3.0)
    n = len(t)
    crack = band(n, 100, 5000) * np.exp(-t / 0.12) * 1.5
    rush = (band(n, 60, 600) + 0.5 * band(n, 600, 4000)) * np.clip(t / 0.05, 0, 1) * np.exp(-t / 0.8) \
        + 0.35 * crackle(n, 300) * np.exp(-t / 0.5)
    return fade(crack + rush, 0.002, 0.5)


def flare():
    """a cartridge fired out of the dispenser: the squib's crack, the knock through the airframe, a short fizz"""
    t = times(0.45)
    n = len(t)
    crack = band(n, 700, 6000) * np.exp(-t / 0.008)
    knock = (np.sin(2 * np.pi * 95 * t) + 0.6 * band(n, 60, 500)) * np.exp(-t / 0.045) * 1.4
    fizz = band(n, 1500, 7000) * np.clip(t / 0.03, 0, 1) * np.exp(-t / 0.09) * 0.22
    return fade(crack + knock + fizz, 0.001, 0.08)


# name, builder, level (rms of loops, peak of single sounds), where it is heard: (outer range, inner range) or None
# for a sound only in the pilot's ears
# the engine is heard far: a fighter at full power carries for kilometres (user's wish 2026-12-13, ranges about doubled
# and the full-loudness radius widened). ISA_FC_Audio.EARSHOT is the farthest of them
LOOPS = (("whine", whine, 0.11, (5000, 40)), ("roar", roar, 0.20, (9000, 80)), ("burner", burner, 0.24, (14000, 120)),
         ("far", far, 0.18, (20000, 600)), ("jfs", jfs, 0.12, (700, 8)), ("cabin", cabin, 0.12, None),
         ("air", air, 0.10, None), ("buffet", buffet, 0.16, None), ("gun", gun, 0.22, (2500, 20)),
         ("growl", growl, 0.07, None), ("lock", lock, 0.07, None), ("horn", horn, 0.09, None),
         ("rwr_track", rwr_track, 0.3, None), ("rwr_ground", rwr_ground, 0.3, None), ("roll", roll, 0.14, None),
         ("lowspeed", lowspeed, 0.08, None), ("seek", seek, 0.07, None),
         ("rwr_lock", rwr_lock, 0.3, None)) + RADAR_LOOPS
SINGLES = (("lightoff", lightoff, 0.8, (900, 12)), ("abstart", abstart, 0.95, (3000, 40)),
           ("boom", boom, 0.97, (20000, 3000)), ("shutdown", shutdown, 0.6, (300, 6)),
           ("touchdown", touchdown, 0.8, (500, 10)), ("gear", gear, 0.45, (150, 4)),
           ("missile", missile, 0.9, (2500, 20)), ("flare", flare, 0.7, (500, 8)), ("gunstop", gunstop, 0.4, (500, 8)),
           ("rwr_new", rwr_new, 0.3, None), ("rwr_newg", rwr_newg, 0.3, None), ("rwr_launch", rwr_launch, 0.35, None),
           ("rwr_relaunch", rwr_relaunch, 0.35, None),
           ("click", click, 0.5, None), ("key", key, 0.35, None)) \
    + tuple((name, spoken(name), 0.55, None) for name, _ in VOICES) \
    + (("knob", click, 0.5, None), ("rwr_test", rwr_test, 0.3, None), ("rwr_newu", rwr_newu, 0.3, None), ("rwr_status", rwr_status, 0.3, None), ("rwr_testlaunch", rwr_testlaunch, 0.35, None))       # last, so that the numbers of the others stay

# every sound of the jet by this much [dB]: -12 is a quarter of the loudness as made
MASTER = -12
LOUDER = {"boom": 12}     # [dB] over MASTER: the sonic boom, very loud

# these play recordings that come with the game, at the given level [dB], in place of a file of the mod
GAME = "Sounds/Vehicles/"
VANILLA = {
    "click": (-14, ("{8632AE606D810764}" + GAME + "Helicopters/UH1H/Samples/Sight/Vehicles_UH1H_Sight_CollimatorToggle.wav",
                    "{AFAB3CCA0B6BF731}" + GAME + "Wheeled/BTR70/Samples/Vehicles_BTR70_IgnitionSwitch1_On.wav",
                    "{A50E6C87BD7B04B6}" + GAME + "Wheeled/BTR70/Samples/Vehicles_BTR70_IgnitionSwitch2_On.wav")),
    "knob": (-12, tuple("{%s}Sounds/Items/Equipment/Radios/Samples/Items_Radio_Switch_%d.wav" % (g, i + 1) for i, g in
                        enumerate(("18F9AC8B74F3892E", "81E715126914B8BE", "F6ED7D9A9DB657CE")))),
}


# a recording put here under a sound's name (any rate, 16 bit) is used in place of the made one
RECORDED = ROOT / "tools" / "recorded"
SPARSE = ("rwr_track", "rwr_ground") + tuple(name for name, *_ in RADAR_LOOPS)      # mostly silence: their level is the peak


def recorded(name):
    path = RECORDED / (name + ".wav")
    if not path.exists():
        return None
    with wave.open(str(path), "rb") as f:
        assert f.getsampwidth() == 2, "%s: 16 bit needed" % path
        x = np.frombuffer(f.readframes(f.getnframes()), "<i2").astype(float) / 32768
        x = x.reshape(-1, f.getnchannels()).mean(axis=1)
        rate = f.getframerate()
    return np.interp(np.arange(0, len(x) - 1, rate / RATE), np.arange(len(x)), x)


def render():
    out = {}
    for name, build, level, _ in LOOPS:
        x = recorded(name)
        if x is not None and name.startswith("v_"):
            out[name] = x * 0.75      # a set of recordings keeps its own balance
            continue
        if x is None:
            x = build()
        if name in SPARSE:
            out[name] = x * level / (np.max(np.abs(x)) + 1e-12)
            continue
        x = x * level / (np.sqrt(np.mean(x ** 2)) + 1e-12)
        out[name] = np.tanh(x / 0.9) * 0.9
    for name, build, level, _ in SINGLES:
        x = recorded(name)
        if x is None:
            x = build()
        out[name] = x * level / (np.max(np.abs(x)) + 1e-12)
    return out


# ---------------------------------------------------------------- files
def write(rel, lines):
    path = ROOT / rel
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(NL.join(lines) + NL, encoding="utf-8", newline=NL)


def meta(rel, resource_guid, kind=None):
    lines = ["MetaFileClass {", ' Name "%s%s"' % (resource_guid, rel)]
    if kind:
        lines += [" Configurations {", "  %s PC {" % kind, "  }"]
        for platform in ("XBOX_ONE", "XBOX_SERIES", "PS4", "PS5", "HEADLESS"):
            lines += ["  %s %s : PC {" % (kind, platform), "  }"]
        lines += [" }"]
    write(rel + ".meta", lines + ["}"])


def save(path, x):
    path.parent.mkdir(parents=True, exist_ok=True)
    with wave.open(str(path), "wb") as f:
        f.setnchannels(1)
        f.setsampwidth(2)
        f.setframerate(RATE)
        f.writeframes((np.clip(x, -1, 1) * 32767).astype("<i2").tobytes())


# the radars in the order their files were first numbered: those since taken out keep their places
NUMBERED = ("search", "sam", "gun", "unknown", "fighter", "sa2", "sa5", "sa8", "sa10", "patriot", "sa3", "sa6", "sa11",
            "sa15", "hawk", "mig21", "mig23", "mig25", "mig29", "mig31", "f4", "f5", "f14", "f15", "f18",
            "mirage")


def wav_guid(name):
    """the number a sound's file has had from the start: loops added later take theirs after all the others"""
    late = ("seek", "rwr_newu", "rwr_status", "rwr_lock", "rwr_testlaunch") + tuple(
        "v_%s_%s" % (radar, way) for radar in NUMBERED for way in "st")
    order = [n for n, *_ in LOOPS if n not in late] + [n for n, *_ in SINGLES if n not in late] + list(late)
    return guid(WAV_BASE + order.index(name))


def signal_names():
    """the script sets these: a loudness and a pitch for every loop, in the order of LOOPS"""
    return [prefix + name for name, *_ in LOOPS for prefix in ("ISA_FC_G_", "ISA_FC_P_")]


def signal_file():
    """every input handed straight to an output of the same number. The compiled part follows the layout of the
    game's own pass-through file Sounds/RadioBroadcast/RadioBroadcast.sig"""
    names = signal_names()
    count = len(names)
    lines = ["AudioSignalResClass {", " Inputs {"]
    for i, name in enumerate(names):
        lines += ["  IOPItemInputClass {", "   id %d" % (2 * i + 1), '   name "%s"' % name, "   tl 0 %d" % (i * 110),
                  "   children {", "    %d" % (2 * i + 2), "   }", "   valueMax 10", "  }"]
    lines += [" }", " Outputs {"]
    for i, name in enumerate(names):
        lines += ["  IOPItemOutputClass {", "   id %d" % (2 * i + 2), '   name "%s"' % name, "   tl 250 %d" % (i * 110),
                  "   input %d" % (2 * i + 1), "  }"]
    visited = []
    for i in range(count - 1, -1, -1):
        visited += [i * 128 + 5, i * 128 + 6]
    lines += [" }", " compiled IOPCompiledClass {", "  visited {", "   " + " ".join(map(str, visited)), "  }", "  ins {"]
    for i in range(count):
        lines += ["   IOPCompiledIn {", "    data {", "     1 %d" % (i * 65536 + 2), "    }", "   }"]
    lines += ["  }", "  outs {"]
    for i in range(count):
        lines += ["   IOPCompiledOut {", "    data {", "     0", "    }", "   }"]
    return lines + ["  }", "  processed %d" % (2 * count), "  version 2", " }", "}"]


BANK, SOUND, MIXER, SIGNAL, SHADER, AMPLITUDE, SPATIALITY = 4, 9, 11, 13, 18, 19, 28


def node(kind, count):
    return count * 1024 + kind


def block(kind, number, body):
    return ['  %s "%d" {' % (kind, number), "   id %d" % number] + body + ["  }"]


def connections(pairs):
    lines = ["   ins {"]
    for slot, target, port in pairs:
        lines += ['    ConnectionsClass "con:%d" {' % slot, "     id %d" % slot, "     links {",
                  '      ConnectionClass "%d:%d" {' % (target, port), "       id %d" % target,
                  "       port %d" % port, "      }", "     }", "    }"]
    return lines + ["   }"]


MIX_INPUTS = ('"WPN_Handling" "WPN_Shots" "WPN_Explosions" "WNP_BulletHits" "CHAR" "ENV_AMB_2D" "VEH_Animations" '
              '"Impacts" "Dialog" "ENV_Doors" "VEH_Engine" "VEH_Tires" "VON" "SFX" "SFX_Reverb_OBSOLETE" '
              '"VON_Reverb_Small" "Dialog_Reverb" "Impacts_EXT" "ENV_AMB_3D" "WPN_SonicCracks" "CHAR_Gear" "PA" '
              '"SFX_Reverb_Exterior" "ENV_AMB_3D_Reverb_Exterior" "SFX_Direct" "SFX_Reverb_Small" '
              '"SFX_Reverb_Medium" "SFX_Reverb_Large" "WPN_Shots_Player" "Dialog_Reverb_Small" '
              '"Dialog_Reverb_Medium" "Dialog_Reverb_Large" "WPN_TravelingProjectile" "Dialog_Delay_Exterior" '
              '"SFX_Reverb_InCabin" "VON_Reverb_Medium" "VON_Reverb_Large"')


def event(name, looped):
    return "SOUND_ISA_FC_%s%s" % (name.upper(), "_LP" if looped else "")


def project():
    sig = "%s%sISA_FC_Jet.sig" % (SIG_GUID, FOLDER)
    signal_node = node(SIGNAL, 1)
    mixer = node(MIXER, 1)
    spatial = node(SPATIALITY, 1)
    sounds, shaders, amplitudes, banks, mixed = [], [], [], [], []
    ranges = {}
    everything = [(name, level, heard, True) for name, _, level, heard in LOOPS] \
        + [(name, level, heard, False) for name, _, level, heard in SINGLES]
    for k, (name, _, heard, looped) in enumerate(everything):
        sound_node, shader_node, bank_node = node(SOUND, k + 1), node(SHADER, k + 1), node(BANK, k + 1)
        source = bank_node
        if heard:
            if heard not in ranges:
                ranges[heard] = node(AMPLITUDE, len(ranges) + 1)
                amplitudes += block("AmplitudeClass", ranges[heard],
                                    ['   name "Range %d"' % heard[0], "   version 5", "   tl 1024 %d" % (len(ranges) * 90),
                                     '   curve "1/r"', "   innerRange %d" % heard[1], "   outerRange %d" % heard[0]])
            shaders += block("ShaderClass", shader_node,
                             ['   name "Shader %s"' % name, "   version 5", "   tl 1024 %d" % (k * 90)]
                             + connections([(0, spatial, 65), (1, ranges[heard], 65), (64, bank_node, 65)])
                             + ["   pi {", "    3 0", "   }"])
            source = shader_node
        sounds += block("SoundClass", sound_node,
                        ['   name "%s"' % event(name, looped), "   version 5", "   tl 1280 %d" % (k * 90)]
                        + connections([(64, source, 65)])
                        + ["   priority 100", "   outState %d" % mixer, "   outStatePort 79879"])
        body = ['   name "%s"' % name, "   version 7", "   tl 768 %d" % (k * 90)]
        if looped:
            # loudness is port 0 of a bank, pitch port 1
            body += connections([(0, signal_node, 4 * k + 2), (1, signal_node, 4 * k + 4)])
            body += ["   pi {", "    3 0", "   }", "   pu {", "    3 0", "   }", '   "Loop count" 255',
                     '   "Infinite loop" 1', '   "Termination Fade Out" 150', '   "Fade in time" 80']
        files = ["%s%sISA_FC_%s.wav" % (wav_guid(name), FOLDER, name)]
        volume = MASTER + LOUDER.get(name, 0)
        if name in VANILLA:
            own, files = VANILLA[name]
            volume += own
        body += ["   Volume %d" % volume]
        body += ['   "Disable streaming" 1', "   Samples {"]
        for i, path in enumerate(files):
            body += ['    AudioBankSampleClass "%s" {' % (path.rsplit("/", 1)[-1] if name in VANILLA else name + ".wav"), '     Filename "%s"' % path,
                     "     Probability 100", "     Index %d" % i, '     SampleMetadata ""', "    }"]
        body += ["   }"]
        banks += block("BankLocalClass", bank_node, body)
        mixed += ['      ConnectionClass "%d:65" {' % sound_node, "       id %d" % sound_node, "       port 65", "      }"]

    count = 2 * len(LOOPS)
    ports = ['   name "Signal Jet"', "   tl 256 0", '   res "%s"' % sig]
    for key, values in (("inputsport", [2 * i + 1 for i in range(count)]),
                        ("outputsport", [2 * i + 2 for i in range(count)]),
                        ("inputvalues", [i % 2 for i in range(count)]), ("inputvaluesmin", [0] * count),
                        ("inputvaluesmax", [10] * count)):
        ports += ["   %s {" % key, "    " + " ".join(map(str, values)), "   }"]
    lines = ["AudioClass {", " signals {"] + block("SignalClass", signal_node, ports + ['   path "%s"' % sig])
    lines += [" }", " sounds {"] + sounds + [" }", " mixers {"]
    lines += block("MixerClass", mixer,
                   ['   name "OutputState"', "   version 4", "   tl 1536 0",
                    '   res "{B764D803219C775E}Sounds/FinalMix.afm"', "   ins {",
                    '    ConnectionsClass "con:79879" {', "     id 79879", "     links {"] + mixed
                   + ["     }", "    }", "   }", "   pi {", "    8192 0", "   }",
                      '   path "{B764D803219C775E}Sounds/FinalMix.afm"', "   inputs {", "    " + MIX_INPUTS, "   }",
                      "   visiblePorts {", "    79879", "   }"])
    lines += [" }", " shaders {"] + shaders + [" }", " amplitudes {"] + amplitudes
    lines += [" }", " banks_local {"] + banks + [" }", " spatialities {"]
    lines += block("SpatialityClass", spatial, ['   name "Spatiality"', "   version 5", "   tl 1024 -155",
                                                "   spatialFactor 1"])
    return lines + [" }", " version 1", " sourcesLimit 32", "}"]


# ---------------------------------------------------------------- the preview: a run of the engine, to listen to
IDLE = 0.68
JFS_TIME, START_TIME, SHUTDOWN_TIME = 8.0, 40.0, 9.0


def demo(sounds):
    """start, idle, full dry power, afterburner, back, shut down, as heard standing beside the aircraft.
    The engine's numbers and the loudness laws are the script's (ISA_FC_Engine.c, ISA_FC_Audio.c)"""
    length = 66.0
    step = 1 / 60
    frames = int(length / step)
    rows = np.zeros((frames, 8))      # whine g,p  roar g,p  burner g,p  jfs g,p
    rpm, ab, timer = 0.0, 0.0, 0.0
    shots = []
    lit = burning = False
    for i in range(frames):
        now = i * step
        running = 1.0 <= now < 56.0
        throttle = 0.0
        if 44 <= now < 47:
            throttle = 0.8
        elif 47 <= now < 52:
            throttle = 1.0
        if running:
            timer += step
        if running and timer < START_TIME:
            crank = timer - JFS_TIME
            if crank > 0:
                share = crank / (START_TIME - JFS_TIME)
                rpm = 0.2 * share / 0.35 if share < 0.35 else 0.2 + (IDLE - 0.2) * (share - 0.35) / 0.65
        elif running:
            target = IDLE + (1 - IDLE) * min(1, throttle / 0.8)
            rpm += (target - rpm) * min(1, step / 1.8)
            wanted = 1.0 if throttle > 0.81 and rpm > 0.95 else 0.0
            ab += (wanted - ab) * min(1, step / 0.8)
        else:
            rpm += (0 - rpm) * min(1, step / SHUTDOWN_TIME)
            ab = 0
        if running and not lit and rpm >= 0.2:
            lit = True
            shots.append((now, "lightoff"))
        if not burning and ab > 0.05:
            burning = True
            shots.append((now, "abstart"))
        if now >= 56.0 and now - step < 56.0:
            shots.append((now, "shutdown"))
        spool = min(1, rpm / IDLE)
        power = max(0, min(1, (rpm - IDLE) / (1 - IDLE)))
        jfs_gain = jfs_pitch = 0.0
        if running and rpm < 0.55 and timer < START_TIME:
            up = min(1, timer / JFS_TIME)
            jfs_gain, jfs_pitch = 0.8 * up, 0.3 + 0.7 * up
        elif lit and rpm < 0.62 and timer < START_TIME and running:
            jfs_gain, jfs_pitch = max(0, 0.8 - (rpm - 0.55) * 12), 1.0
        rows[i] = (spool ** 1.3 * (0.6 + 0.25 * power), 0.3 + 0.7 * spool + 0.35 * power if rpm < IDLE else 1 + 0.35 * power,
                   spool ** 2 * (0.2 + 0.8 * power ** 1.5) * 0.8, 0.8 + 0.2 * spool + 0.2 * power,
                   ab, 0.92 + 0.1 * ab, jfs_gain, max(0.05, jfs_pitch))
    n = int(length * RATE)
    at = np.arange(n) / RATE
    frame_at = np.arange(frames) * step
    out = np.zeros(n)
    for column, name in ((0, "whine"), (2, "roar"), (4, "burner"), (6, "jfs")):
        gain = np.interp(at, frame_at, rows[:, column])
        pitch = np.interp(at, frame_at, rows[:, column + 1])
        loop = sounds[name]
        where = np.cumsum(pitch) % len(loop)
        out += gain * np.interp(where, np.arange(len(loop) + 1), np.append(loop, loop[0]))
    for when, name in shots:
        start = int(when * RATE)
        piece = sounds[name][:n - start]
        out[start:start + len(piece)] += piece * 0.7
    return out * 0.9 / np.max(np.abs(out))


# what the demo of the cockpit plays: second, sound, for how long (loops)
SEAT = ((0.5, "click", 0), (2.0, "rwr_newg", 0), (4.5, "rwr_new", 0), (7.0, "rwr_track", 3.0), (10.5, "rwr_launch", 0),
        (12.7, "counter", 0), (14.5, "flare", 0), (14.6, "chaffflare", 0), (15.0, "flare", 0), (15.5, "flare", 0),
        (16.0, "flare", 0), (17.5, "low", 0), (19.0, "out", 0), (20.5, "altitude", 0), (23.0, "pullup", 0),
        (25.5, "horn", 3.0), (29.0, "lowspeed", 2.5), (32.0, "bingo", 0), (34.0, "warning", 0), (36.0, "growl", 2.5),
        (38.5, "lock", 2.0))


def seat_demo(sounds):
    """from the seat: air and engine low underneath, the warnings one after another"""
    out = np.zeros(int(41 * RATE))

    def put(name, at, gain=1.0, long=None):
        piece = sounds[name]
        if long:
            piece = fade(np.tile(piece, int(np.ceil(long * RATE / len(piece))))[:int(long * RATE)], 0.01, 0.05)
        start = int(at * RATE)
        piece = piece[:len(out) - start]
        out[start:start + len(piece)] += piece * gain

    put("cabin", 0, 0.45, 41)
    put("air", 0, 0.4, 41)
    for at, name, long in SEAT:
        put(name, at, 1.0, long or None)
    return out * min(1, 0.95 / np.max(np.abs(out)))


def main():
    sounds = render()
    everything = [name for name, *_ in LOOPS] + [name for name, *_ in SINGLES]
    for k, name in enumerate(everything):
        if name in VANILLA:
            continue
        rel = "%sISA_FC_%s.wav" % (FOLDER, name)
        save(ROOT / rel, sounds[name])
        meta(rel, wav_guid(name), "WAVResourceClass")
    write(FOLDER + "ISA_FC_Jet.sig", signal_file())
    meta(FOLDER + "ISA_FC_Jet.sig", SIG_GUID)
    write(FOLDER + "ISA_FC_Jet.acp", project())
    meta(FOLDER + "ISA_FC_Jet.acp", ACP_GUID)
    save(PREVIEW / "engine_demo.wav", demo(sounds))
    save(PREVIEW / "cockpit_demo.wav", seat_demo(sounds))
    others = []
    shots = np.concatenate([fade(np.tile(sounds["gun"], 5)[:int(1.2 * RATE)], 0.01, 0.02), sounds["gunstop"],
                            np.zeros(int(0.6 * RATE))])
    save(PREVIEW / "gun_demo.wav", np.concatenate([shots, shots]) * 0.9)
    for name in ("abstart", "boom", "touchdown", "gear", "gun", "growl", "lock", "horn", "missile", "flare"):
        piece = sounds[name]
        if name in ("gun", "growl", "lock", "horn"):
            piece = fade(np.tile(piece, int(np.ceil(1.6 * RATE / len(piece))))[:int(1.6 * RATE)], 0.02, 0.1)
        others += [piece * 0.8, np.zeros(int(0.8 * RATE))]
    save(PREVIEW / "effects_demo.wav", np.concatenate(others))
    print("sounds written:", len(everything), "signals:", len(signal_names()))


if __name__ == "__main__":
    main()
