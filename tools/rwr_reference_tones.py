import numpy as np, wave, sys
R = 44100
def tone(m, f0, levels, start):
    """levels: {harmonic: dB}, as measured; phases run on from the start of the loop"""
    t = (start + np.arange(m)) / R
    x = sum(10 ** (db / 20) * np.sin(2 * np.pi * f0 * h * t) for h, db in levels.items() if f0 * h < 8000)
    return x
def make(name, cycle_ms, bursts, f0, levels, loud=1.0):
    count = max(1, int(np.ceil(5000 / cycle_ms)))
    one = int(round(cycle_ms * R / 1000))
    x = np.zeros(one * count)
    for c in range(count):
        for at, ms in bursts:
            i = c * one + int(at * R / 1000)
            m = min(int(ms * R / 1000), len(x) - i)
            edge = np.clip(np.minimum(np.arange(m), m - 1 - np.arange(m)) / (0.0012 * R), 0, 1)
            x[i:i + m] += tone(m, f0, levels, i) * edge
    x = x / np.max(np.abs(x)) * 0.55 * loud
    with wave.open(sys.argv[1] + "/" + name + ".wav", "wb") as f:
        f.setnchannels(1); f.setsampwidth(2); f.setframerate(R)
        f.writeframes((x * 32767).astype("<i2").tobytes())
SQUARE500 = {1: 0, 3: -11, 5: -20, 7: -23, 9: -29, 11: -32, 13: -36}
make("01_new_contact", 798, [(0, 50)], 500, SQUARE500)
make("02_launch", 197.5, [(0, 101)], 1000, {1: 0, 3: -9, 5: -14, 7: -17})
make("03_SA2", 1500, [(0, 830), (1430, 20)], 1875, {1: -1, 2: 0, 3: -14})
make("04_SA5", 2960, [(i * 23, 10) for i in range(6)], 2105, {1: -15, 2: 0})
make("05_SA8", 1000, [(0, 1000)], 1359, {1: 0, 2: -7, 3: -12, 4: -15, 5: -13})
make("06_SA10", 792, [(0, 6), (62, 12), (86, 14), (150, 16), (182, 20)], 1562, {1: 0, 2: -11, 3: -18})
make("07_Patriot", 920, [(0, 10), (32, 6), (52, 8), (92, 8), (130, 10), (168, 8)], 2040, {1: 0, 2: -12})
make("08_air_high", 1472, [(0, 75)], 3000, {1: 0})
make("09_air_buzz", 1470, [(0, 72)], 300, {1: -18, 2: -24, 3: -20, 4: -24, 9: -31, 10: 0, 11: -35})
make("10_air_mid", 1286, [(0, 110)], 875, {1: -2, 2: 0, 3: -15, 4: -26, 5: -31})
