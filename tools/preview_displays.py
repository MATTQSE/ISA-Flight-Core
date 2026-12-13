"""Pictures of the HUD and the radar page without the game: the drawing of ISA_FC_Hud.c and ISA_FC_Mfd.c
done over with sample values. Not a screenshot. Change it along with those two files.
    python tools/preview_displays.py
"""
import math, os, random
from PIL import Image, ImageDraw, ImageFont

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "preview")
K = 2                                  # drawn larger, then reduced
FONT = "C:/Windows/Fonts/segoeui.ttf"
GREEN, DIM, WHITE, RED = (64, 255, 96), (30, 107, 48), (224, 232, 224), (255, 64, 64)
CYAN, YELLOW, BACK, FRAME = (64, 224, 255), (255, 224, 64), (5, 8, 5), (58, 70, 64)


def font(size):
    return ImageFont.truetype(FONT, int(size * K))


def text(d, x, y, s, colour, size, side=0.5):
    f = font(size)
    d.text((x * K - d.textlength(s, font=f) * side, y * K), s, font=f, fill=colour, anchor="lm")


# ---------------------------------------------------------------- HUD
W, H = 760, 660
FOCAL = 540 / math.tan(math.radians(27.5))   # 1080 lines, 55 degrees upright
CX, CY = W / 2, 120
TX, TY, TH, HY = 8.5, -6.5, 4, -13


class Hud:
    def __init__(self, d):
        self.d = d
        self.glass()

    def window(self, l, r, b, t):
        self.l, self.r, self.b, self.t = l, r, b, t

    def glass(self):
        self.window(-12.5, 12.5, -19, 2)

    def pt(self, x, y):
        return ((CX + math.tan(math.radians(x)) * FOCAL) * K, (CY - math.tan(math.radians(y)) * FOCAL) * K)

    def line(self, x0, y0, x1, y1):
        a, z = 0.0, 1.0
        dx, dy = x1 - x0, y1 - y0
        for p, q in ((-dx, x0 - self.l), (dx, self.r - x0), (-dy, y0 - self.b), (dy, self.t - y0)):
            if abs(p) < 1e-5:
                if q < 0:
                    return
                continue
            u = q / p
            if p < 0:
                a = max(a, u)
            else:
                z = min(z, u)
        if a > z:
            return
        self.d.line([self.pt(x0 + dx * a, y0 + dy * a), self.pt(x0 + dx * z, y0 + dy * z)], fill=GREEN, width=2 * K)

    def label(self, x, y, s, side=0.5):
        if self.l <= x <= self.r and self.b <= y <= self.t:
            px, py = self.pt(x, y)
            text(self.d, px / K, py / K, s, GREEN, 17, side)

    def box(self, x, y, w, h):
        self.line(x - w, y - h, x + w, y - h)
        self.line(x + w, y - h, x + w, y + h)
        self.line(x + w, y + h, x - w, y + h)
        self.line(x - w, y + h, x - w, y - h)

    def ring(self, x, y, r, n):
        for i in range(n):
            a, b = i * 2 * math.pi / n, (i + 1) * 2 * math.pi / n
            self.line(x + r * math.cos(a), y + r * math.sin(a), x + r * math.cos(b), y + r * math.sin(b))

    def basics(self, knots, feet, heading, bank, pitch, path, load, mach, most, mode, radar_alt):
        for a, b in ((-0.7, -0.2), (0.2, 0.7)):
            self.line(a, 0, b, 0)
            self.line(0, a, 0, b)
        # pitch ladder
        self.window(-6.8, 6.8, -11.5, 1.2)
        for p in range(-20, 25, 5):
            y = p - pitch
            if p == 0:
                self.line(1.8, y, 9, y)
                self.line(-9, y, -1.8, y)
                continue
            tick = -0.5 if p > 0 else 0.5
            for s in (-1, 1):
                if p > 0:
                    self.line(s * 1.8, y, s * 4.2, y)
                else:
                    for k in range(3):
                        self.line(s * (1.8 + k * 0.9), y, s * (2.4 + k * 0.9), y)
                self.line(s * 4.2, y, s * 4.2, y + tick)
                self.label(s * 5, y, str(abs(p)))
        self.glass()
        # flight path marker
        x, y = path
        self.ring(x, y, 0.4, 12)
        self.line(x - 1.2, y, x - 0.4, y)
        self.line(x + 0.4, y, x + 1.2, y)
        self.line(x, y + 0.4, x, y + 0.9)
        # speed
        for i in range(math.ceil((knots - 100) / 10), math.floor((knots + 100) / 10) + 1):
            yy = TY + (i * 10 - knots) * 0.04
            self.line(-TX, yy, -TX + (0.8 if i % 5 == 0 else 0.4), yy)
            if i % 5 == 0 and abs(yy - TY) > 1.2:
                self.label(-TX - 0.3, yy, str(i), 1)
        tip = -TX - 0.1
        for s in ((0, 0, -0.7, 0.7), (-0.7, 0.7, -3.4, 0.7), (-3.4, 0.7, -3.4, -0.7), (-3.4, -0.7, -0.7, -0.7), (-0.7, -0.7, 0, 0)):
            self.line(tip + s[0], TY + s[1], tip + s[2], TY + s[3])
        self.label(tip - 0.9, TY, str(knots), 1)
        self.label(-TX + 1.4, TY, "C")
        # altitude
        for i in range(math.ceil((feet - 1000) / 100), math.floor((feet + 1000) / 100) + 1):
            yy = TY + (i * 100 - feet) * 0.004
            self.line(TX - (0.8 if i % 5 == 0 else 0.4), yy, TX, yy)
            if i % 5 == 0 and i >= 0 and abs(yy - TY) > 1.2:
                self.label(TX + 0.3, yy, f"{i // 10},{i % 10}", 0)
        tip = TX + 0.1
        for s in ((0, 0, 0.7, 0.7), (0.7, 0.7, 3.9, 0.7), (3.9, 0.7, 3.9, -0.7), (3.9, -0.7, 0.7, -0.7), (0.7, -0.7, 0, 0)):
            self.line(tip + s[0], TY + s[1], tip + s[2], TY + s[3])
        self.label(tip + 3.7, TY, f"{feet:,}", 1)
        # heading
        for i in range(math.ceil((heading - 5 / 0.35) / 5), math.floor((heading + 5 / 0.35) / 5) + 1):
            xx = (i * 5 - heading) * 0.35
            self.line(xx, HY, xx, HY + (0.6 if i % 2 == 0 else 0.35))
            if i % 2 == 0 and abs(xx) >= 1.8:
                self.label(xx, HY - 0.9, f"{(i // 2 + 36) % 36:02d}")
        self.line(0, HY + 0.8, 0, HY + 1.7)
        self.box(0, HY - 0.9, 1.4, 0.65)
        self.label(0, HY - 0.9, f"{heading:03d}")
        # roll
        if mode != "DGFT":
            for m in (-45, -30, -20, -10, 0, 10, 20, 30, 45):
                a = math.radians(m)
                n = 0.8 if m in (0, 30, -30) else 0.4
                self.line(7.5 * math.sin(a), -10.5 - 7.5 * math.cos(a), (7.5 + n) * math.sin(a), -10.5 - (7.5 + n) * math.cos(a))
            b = math.radians(bank)
            tx, ty = 7.4 * math.sin(b), -10.5 - 7.4 * math.cos(b)
            bx, by = 6.6 * math.sin(b), -10.5 - 6.6 * math.cos(b)
            wx, wy = 0.4 * math.cos(b), 0.4 * math.sin(b)
            self.line(tx, ty, bx + wx, by + wy)
            self.line(bx + wx, by + wy, bx - wx, by - wy)
            self.line(bx - wx, by - wy, tx, ty)
        self.label(-TX - 1, TY + TH + 1, f"{load:.1f}")
        self.label(-TX - 1, TY - TH - 1.2, f"{mach:.2f}")
        self.label(-TX - 1, TY - TH - 2.5, f"{most:.1f}")
        self.label(-TX - 1, TY - TH - 3.8, mode)
        self.label(TX - 0.5, TY - TH - 1.2, "R")
        self.box(TX + 2, TY - TH - 1.2, 2, 0.65)
        self.label(TX + 3.8, TY - TH - 1.2, f"{radar_alt:,}", 1)

    def missile(self, target, rng, closing, rmax, resc, rmin, timers):
        self.label(-TX - 1, TY - TH - 5.1, "ARM")
        self.box(target[0], target[1], 0.8, 0.8)
        self.label(TX - 0.5, TY - TH - 2.5, f"F {rng:.1f}", 0)
        self.label(TX - 0.5, TY - TH - 5.1, str(closing), 0)
        self.ring(0, -6, 4, 32)
        top, bot, side = TY + 3, TY - 3, TX - 1.4
        most = max(rng, rmax) * 1.1
        at_ = lambda v: bot + (top - bot) * v / most
        self.line(side, bot, side, top)
        for v in (rmax, resc, rmin):
            self.line(side - 0.7, at_(v), side, at_(v))
        self.line(side - 0.7, at_(rmin), side - 0.7, at_(resc))
        at = at_(rng)
        self.line(side - 1.6, at + 0.4, side - 0.9, at)
        self.line(side - 1.6, at - 0.4, side - 0.9, at)
        if rng < resc:
            self.label(0, -10.7, "SHOOT")
        self.label(TX - 0.5, TY - TH - 6.4, timers[0], 0)
        self.label(TX - 0.5, TY - TH - 7.7, timers[1], 0)


def sky():
    img = Image.new("RGB", (W * K, H * K))
    d = ImageDraw.Draw(img)
    for y in range(H * K):
        t = y / (H * K)
        c = (int(40 + 60 * t), int(60 + 70 * t), int(90 + 70 * t)) if y < CY * K else (int(52 - 20 * t), int(62 - 18 * t), int(48 - 20 * t))
        d.line([(0, y), (W * K, y)], fill=c)
    return img, d


def hud_picture():
    shots = []
    for title, armed in (("NAV", False), ("AMRAAM (A-A)", True)):
        img, d = sky()
        h = Hud(d)
        h.basics(412, 15230, 87, -8 if armed else 0, 2.0, (0.3, -2.2), 1.2, 0.82, 4.3, "4 MRM" if armed else "NAV", 14870)
        if armed:
            h.missile((-2.4, -3.8), 14.2, 910, 24.0, 15.5, 1.2, ("A14", "M 8.3"))
        text(d, 12, 20, title, WHITE, 18, 0)
        shots.append(img.resize((W, H), Image.LANCZOS))
    out = Image.new("RGB", (W * 2 + 8, H), (0, 0, 0))
    out.paste(shots[0], (0, 0))
    out.paste(shots[1], (W + 8, 0))
    out.save(os.path.join(OUT, "hud.png"))


# ---------------------------------------------------------------- radar page, 400 x 400
S = 400
LEFT, TOP, SIDE = 34, 40, S - 68
BOT, MID = TOP + SIDE, LEFT + SIDE / 2


class Page:
    def __init__(self):
        self.img = Image.new("RGB", (S * K, S * K), BACK)
        self.d = ImageDraw.Draw(self.img)
        self.frame(1, 1, S - 2, S - 2, FRAME)

    def line(self, x0, y0, x1, y1, c, w):
        self.d.line([(x0 * K, y0 * K), (x1 * K, y1 * K)], fill=c, width=int(w * K))

    def rect(self, x, y, w, h, c):
        self.d.rectangle([x * K, y * K, (x + w) * K, (y + h) * K], fill=c)

    def frame(self, x, y, w, h, c):
        for a in ((x, y, x + w, y), (x + w, y, x + w, y + h), (x + w, y + h, x, y + h), (x, y + h, x, y)):
            self.line(*a, c, 2)

    def arc(self, x, y, r, a, b, c):
        n = math.ceil((b - a) / 12)
        for i in range(n):
            p, q = (math.radians(a + (b - a) / n * j) for j in (i, i + 1))
            self.line(x + math.cos(p) * r, y + math.sin(p) * r, x + math.cos(q) * r, y + math.sin(q) * r, c, 2)

    def label(self, x, y, s, c, size, side=0.5):
        text(self.d, x, y, s, c, size, side)

    def side_marks(self, miles, az, bars, antenna, elevation):
        self.label(8, 60, str(miles), GREEN, 15, 0)
        self.label(8, S - 80, f"A{az}", GREEN, 15, 0)
        self.label(8, S - 56, f"{bars}B", GREEN, 15, 0)
        ax = MID + antenna / 120 * SIDE
        self.line(ax, BOT + 10, ax, BOT + 22, WHITE, 3)
        self.line(ax - 6, BOT + 10, ax + 6, BOT + 10, WHITE, 3)
        ey = TOP + SIDE / 2 - elevation / 120 * SIDE
        self.line(20, ey, 30, ey, WHITE, 3)
        self.line(30, ey - 6, 30, ey + 6, WHITE, 3)

    def air(self):
        for m in (1, 2, 3):
            self.line(S - 30, BOT - SIDE * m / 4, S - 18, BOT - SIDE * m / 4, GREEN, 2)
        hy = TOP + SIDE / 2
        self.line(MID - 80, hy, MID - 20, hy, CYAN, 1)
        self.line(MID + 20, hy, MID + 80, hy, CYAN, 1)

    def at(self, az, share):
        return MID + az / 120 * SIDE, BOT - share * SIDE

    def held(self, az, share, course, thousands, under=16):
        px, py = self.at(az, share)
        self.rect(px - 4, py - 4, 8, 8, YELLOW)
        c = math.radians(course)
        self.line(px, py, px + math.sin(c) * 18, py - math.cos(c) * 18, YELLOW, 2)
        self.label(px, py + under, f"{thousands:02d}", YELLOW, 12)
        return px, py

    def bug_data(self, zone):
        self.label(180, 14, "16R", WHITE, 14, 0)
        self.label(226, 14, "262", WHITE, 14, 0)
        self.label(270, 14, "480K", WHITE, 14, 0)
        self.label(S - 8, 14, "910", WHITE, 14, 1)
        rmax, resc, rmin, rng = (BOT - v / 40 * SIDE for v in zone)
        x = S - 12
        self.line(x, rmin, x, rmax, GREEN, 2)
        self.line(x - 5, resc, x, resc, GREEN, 2)
        self.line(x - 5, rmin, x - 5, resc, GREEN, 2)
        self.line(x - 14, rng, x - 6, rng, WHITE, 3)

    def cursor(self, ux, uy, cover=None):
        self.line(ux - 7, uy - 9, ux - 7, uy + 9, WHITE, 2)
        self.line(ux + 7, uy - 9, ux + 7, uy + 9, WHITE, 2)
        if cover:
            self.label(ux + 22, uy - 8, cover[0], CYAN, 13)
            self.label(ux + 22, uy + 8, cover[1], WHITE, 13)

    def done(self):
        return self.img.resize((S, S), Image.LANCZOS)


def rws():
    p = Page()
    p.label(8, 14, "CRM RWS", GREEN, 16, 0)
    p.label(140, 14, "SAM", WHITE, 16)
    p.side_marks(40, 6, 4, 23, 2)
    p.air()
    for az, share, coming in ((-31, 0.72, True), (-6, 0.86, True), (28, 0.55, False), (41, 0.31, True)):
        x, y = p.at(az, share)
        p.rect(x - 4, y - 4, 8, 8, WHITE)
        p.line(x, y + (4 if coming else -4), x, y + (13 if coming else -13), WHITE, 2)
    x, y = p.held(-14, 14.2 / 40, 215, 18)
    p.arc(x, y, 11, 0, 360, RED)
    p.bug_data((24.0, 15.5, 1.2, 14.2))
    p.cursor(*p.at(10, 0.6), ("38", "02"))
    return p.done()


def tws():
    p = Page()
    p.label(8, 14, "CRM TWS", GREEN, 16, 0)
    p.side_marks(40, 2, 3, -9, 3)
    p.air()
    for az in (-39, 11):
        x = MID + az / 120 * SIDE
        p.line(x, TOP, x, BOT, DIM, 2)
    x, y = p.held(-14, 14.2 / 40, 215, 18, 28)
    p.arc(x, y, 11, 0, 360, RED)
    p.rect(x - 3, y + 6, 6, 14, WHITE)          # a missile on its way
    x, y = p.held(-30, 0.22, 140, 11)
    p.line(x - 10, y - 10, x + 10, y + 10, RED, 3)   # one in its last seconds
    p.line(x - 10, y + 10, x + 10, y - 10, RED, 3)
    p.held(2, 0.64, 190, 24)
    p.bug_data((24.0, 15.5, 1.2, 14.2))
    p.cursor(*p.at(8, 0.5), ("41", "09"))
    return p.done()


def phosphor(level):
    g = max(0, min(level * 26, 208))
    return (g // 4, g, g // 4)


def ground():
    p = Page()
    p.label(8, 14, "GM", GREEN, 16, 0)
    p.side_marks(20, 6, 4, 14, -8)
    random.seed(3)
    for col in range(40):
        a, b = math.radians(col * 3 - 60), math.radians(col * 3 - 57)
        for r in range(32):
            v = 0.34 + 0.2 * math.sin(col * 0.31 + r * 0.22) + 0.15 * math.sin(r * 0.55 - col * 0.17) + random.uniform(-0.07, 0.07)
            if 17 <= r <= 23 and 6 <= col <= 17:
                v = 0.03                                  # behind a hill
            if r in (14, 15, 16) and 6 <= col <= 17:
                v = 0.85
            if (r - 0.4 * col) % 32 < 1.4 and col > 22:
                v = 0.02                                  # water
            level = round(v * 8)
            if level <= 0:
                continue
            n, f = r * SIDE / 32, (r + 1) * SIDE / 32
            half = SIDE / 2
            if all(math.sin(t) * n > half for t in (a, b)) or all(math.sin(t) * n < -half for t in (a, b)):
                continue
            p.d.polygon([((MID + max(-half, min(half, math.sin(t) * q))) * K, (BOT - math.cos(t) * q) * K)
                         for t, q in ((a, n), (a, f), (b, f), (b, n))], fill=phosphor(level))
    for ring in (1, 2, 3):
        r = SIDE * ring / 4
        open_ = math.degrees(math.asin(min(0.866, SIDE / 2 / r)))
        p.arc(MID, BOT, r, 270 - open_, 270 + open_, DIM)
    edge = SIDE / 2 / 0.866
    p.line(MID, BOT, MID - edge * 0.866, BOT - edge * 0.5, DIM, 1)
    p.line(MID, BOT, MID + edge * 0.866, BOT - edge * 0.5, DIM, 1)
    a = math.radians(18)
    p.cursor(MID + math.sin(a) * 0.55 * SIDE, BOT - math.cos(a) * 0.55 * SIDE)
    return p.done()


def sar():
    p = Page()
    p.label(8, 14, "GM SAR", GREEN, 16, 0)
    p.frame(LEFT, TOP, SIDE, SIDE, DIM)
    random.seed(7)
    n = 56
    size = SIDE / n
    houses = [(12, 30), (14, 33), (17, 29), (21, 36), (24, 31), (15, 39), (27, 38)]
    for row in range(n):
        for col in range(n):
            v = 0.3 + 0.08 * math.sin(col * 0.2) + 0.08 * math.sin(row * 0.13 + 1) + random.uniform(-0.08, 0.08)
            if abs(row - (0.5 * col + 8)) < 1.2:
                v = 0.12                                  # a road
            if any(abs(col - hc) <= 1 and abs(row - hr) <= 1 for hc, hr in houses):
                v = 0.95
            if (col, row) in ((40, 20), (42, 21), (44, 19)):
                v = 1.0                                   # vehicles
            level = round(v * 8)
            if level > 0:
                p.rect(LEFT + col * size, TOP + SIDE - (row + 1) * size, size, size, phosphor(level))
    ux, uy = LEFT + 41 * size, TOP + SIDE - 20 * size
    for a in ((-14, 0, -4, 0), (4, 0, 14, 0), (0, -14, 0, -4), (0, 4, 0, 14)):
        p.line(ux + a[0], uy + a[1], ux + a[2], uy + a[3], WHITE, 2)
    p.label(LEFT + SIDE / 2, TOP + SIDE + 14, "12.4", WHITE, 14)
    return p.done()


def radar_picture():
    out = Image.new("RGB", (808, 808), (40, 40, 40))
    for i, page in enumerate((rws(), tws(), ground(), sar())):
        out.paste(page, ((i % 2) * 408, (i // 2) * 408))
    out.save(os.path.join(OUT, "radar.png"))


# ---------------------------------------------------------------- rearming screen: the pylon map and the table
def pylon_picture():
    panel, cell, lit, ink = (42, 56, 70), (110, 135, 148), (62, 84, 104), (22, 34, 46)
    edge, white, head, bg = (138, 154, 168), (240, 244, 246), (138, 146, 152), (28, 40, 51)
    img = Image.new("RGB", (572 * K, 398 * K), panel)
    d = ImageDraw.Draw(img)

    def rect(x, y, w, h, c):
        d.rectangle([x * K, y * K, (x + w) * K, (y + h) * K], fill=c)

    def line(x0, y0, x1, y1, c, w):
        d.line([(x0 * K, y0 * K), (x1 * K, y1 * K)], fill=c, width=w * K)

    stations = [(-4.9, -1.6, "A120C"), (-4.2, -1.4, "A-9LM"), (-3.1, -1.0, "A65D"), (-1.9, -0.7, "TK370"),
                (0.0, -0.3, "TK300"), (0.7, 2.6, "TGP"), (1.9, -0.7, "TK370"), (3.1, -1.0, "A88C"), (4.2, -1.4, "A-9LM"),
                (4.9, -1.6, None)]
    names = ["1", "2", "3", "4", "5", "5R", "6", "7", "8", "9"]
    count, x, y, cx = len(stations), 16, 16, 286
    rect(x, y, 540, 270, bg)
    widest = max(abs(s[0]) for s in stations)
    front, back = max(s[1] for s in stations), min(s[1] for s in stations)
    wide = min(54, 500 // count - 3)
    gap = wide + 4
    across = [cx + s[0] / widest * 232 for s in stations]
    down = [y + 80 + (front - s[1]) / (front - back) * 120 for s in stations]
    pushed = list(across)
    for i in range(1, count):
        pushed[i] = max(pushed[i], pushed[i - 1] + gap)
    for i in range(count - 2, -1, -1):
        across[i] = min(across[i], across[i + 1] - gap)
    across = [(a + b) / 2 for a, b in zip(across, pushed)]
    line(cx, y + 22, cx, y + 248, edge, 1)
    line(cx - 8, y + 34, cx, y + 20, white, 3)
    line(cx, y + 20, cx + 8, y + 34, white, 3)
    text(d, x + 14, y + 20, "L", edge, 16)
    text(d, x + 526, y + 20, "R", edge, 16)
    wing = [i for i in range(count) if names[i] != "5R"]
    for a, b in zip(wing, wing[1:]):
        line(across[a], down[a], across[b], down[b], edge, 2)
    chosen = 2
    for i, (_, _, code) in enumerate(stations):
        left, top = across[i] - wide / 2, down[i] - 24
        rect(left, top, wide, 48, lit if i == chosen else cell if code else ink)
        d.rectangle([left * K, top * K, (left + wide) * K, (top + 48) * K], outline=edge, width=2 * K)
        text(d, across[i], top + 13, names[i], white, 15)
        if code:
            text(d, across[i], top + 34, code, white, 11)
    width = 540 / count
    for i, (_, _, code) in enumerate(stations):
        at, ty = x + i * width, 292
        rect(at + 1, ty, width - 2, 24, head)
        text(d, at + width / 2, ty + 12, names[i], white, 15)
        rect(at + 1, ty + 25, width - 2, 70, lit if i == chosen else cell)
        if code:
            text(d, at + width / 2, ty + 48, code, white, 12)
            if not code.startswith("T"):
                text(d, at + width / 2, ty + 72, "x1", white, 14)
    img.resize((572, 398), Image.LANCZOS).save(os.path.join(OUT, "rearm.png"))


# ---------------------------------------------------------------- targeting pod page
def pod_page(state):
    """The ground behind the symbols is made up: in the game it is the camera's picture."""
    size, left, top, side = 400, 34, 40, 332
    cx, cy, bottom = left + side / 2, top + side / 2, top + side
    img = Image.new("RGB", (size * K, size * K), BACK)
    d = ImageDraw.Draw(img)

    def line(x0, y0, x1, y1, c=GREEN, w=2):
        d.line([(x0 * K, y0 * K), (x1 * K, y1 * K)], fill=c, width=w * K)

    def frame(x, y, w, h, c):
        d.rectangle([x * K, y * K, (x + w) * K, (y + h) * K], outline=c, width=2 * K)

    random.seed(5)
    hot = state["sensor"] == "WHOT"
    d.rectangle([left * K, top * K, (left + side) * K, bottom * K], fill=(72, 72, 72) if hot else (120, 120, 120))
    for _ in range(900):
        x, y = random.uniform(left, left + side - 8), random.uniform(top, bottom - 6)
        v = random.randint(-14, 14) + (72 if hot else 120)
        d.rectangle([x * K, y * K, (x + 8) * K, (y + 6) * K], fill=(v, v, v))
    d.line([(left * K, (cy + 90) * K), ((left + side) * K, (cy - 40) * K)], fill=(105, 105, 105) if hot else (160, 160, 160), width=14 * K)
    body = (235, 235, 235) if hot else (45, 45, 45)
    for dx, dy in ((0, 0), (54, -26), (-78, 30)):
        d.rectangle([(cx + dx - 11) * K, (cy + dy - 6) * K, (cx + dx + 11) * K, (cy + dy + 6) * K], fill=body)

    frame(0, 0, size - 1, size - 1, FRAME)
    frame(4, 4, size - 8, size - 8, WHITE)
    text(d, 12, 18, "A-G", GREEN, 16, 0)
    text(d, cx, 18, state["sensor"], GREEN, 16)
    text(d, size - 12, 18, state["view"], GREEN, 16, 1)
    tracking = state["track"] != ""
    reach = 40 if tracking else side * 0.46
    for a, b, c, e in ((-reach, 0, -12, 0), (12, 0, reach, 0), (0, -reach, 0, -12), (0, 12, 0, reach)):
        line(cx + a, cy + b, cx + c, cy + e)
    if state["track"] == "POINT":
        frame(cx - 18, cy - 18, 36, 36, WHITE)
    sx, sy = cx + 40, cy - 78
    for a, b, c, e in ((-6, 0, 0, -6), (0, -6, 6, 0), (6, 0, 0, 6), (0, 6, -6, 0)):
        line(sx + a, sy + b, sx + c, sy + e, WHITE)
    px, py = left + side - 36, bottom - 62
    line(px, py, px - 10, py - 22, WHITE)
    text(d, px - 14, py - 31, "N", WHITE, 13)
    text(d, left + 6, top + 12, "0482 0731", WHITE, 14, 0)
    text(d, left + 6, top + 30, "412 FT", WHITE, 14, 0)
    text(d, left + side - 6, top + 12, "1.0X", WHITE, 14, 1)
    text(d, cx, bottom - 12, state["stick"], WHITE, 13)
    text(d, 8, bottom + 14, state["track"], WHITE, 16, 0)
    text(d, cx, bottom + 14, state["range"], WHITE, 16)
    if state["laser"]:
        text(d, size - 8, bottom + 14, "L", (255, 176, 32), 18, 1)
    return img.resize((size, size), Image.LANCZOS)


def pod_picture():
    out = Image.new("RGB", (808, 400), (40, 40, 40))
    out.paste(pod_page({"sensor": "WHOT", "view": "WIDE", "track": "", "range": "E 6.8", "stick": "54 M", "laser": False}), (0, 0))
    out.paste(pod_page({"sensor": "BHOT", "view": "NARO", "track": "POINT", "range": "L 4.2", "stick": "9 M", "laser": True}), (408, 0))
    out.save(os.path.join(OUT, "tgp.png"))


hud_picture()
pod_picture()
radar_picture()
pylon_picture()
