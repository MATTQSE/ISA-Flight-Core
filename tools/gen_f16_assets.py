"""Textures and materials of the F-16C. The model and its import settings come from gen_f16_model.py.

    python -B tools/gen_f16_assets.py

BCR: base colour, roughness in alpha. NMO: normal in red and green, metalness in blue, occlusion in alpha.
"""
import math
import pathlib
import random

from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont

import f16_data as D
from f16_layout import *

ROOT = pathlib.Path(__file__).resolve().parent.parent
FOLDER = D.FOLDER

# the USAF grey scheme of the F-16: gunship grey above, two lighter greys on the sides and below
DARK_GREY = (82, 86, 88)         # FS36118
MID_GREY = (116, 120, 122)       # FS36270
LIGHT_GREY = (146, 150, 152)     # FS36375
LINE = (92, 95, 97)
RADOME = (98, 101, 103)
MARK = (62, 65, 68)

PLATFORMS = ("PC", "XBOX_ONE", "XBOX_SERIES", "PS4", "PS5", "HEADLESS")
COLOUR_MAP = ("EAB5DE3219F9CBA8", "91D862F89991BFBE", "5FEAED1642ECE679", "12273E1A0928F0C4", "531A0D167B1ABD97",
              "BEAF5CD0C438676E")
NORMAL_MAP = ("A968DA7F9A1E3A3E", "7F6A4D372443A88D", "065D289C7FF8B20D", "29DF4A6CBBABE916", "DED3C8CA8494EA99",
              "AFD658E4D0EB5FBC")


def font(size, bold=True):
    return ImageFont.truetype("C:/Windows/Fonts/%s.ttf" % ("arialbd" if bold else "arial"), size)


# ---------------------------------------------------------------- the exterior
class View:
    """One view painted in metres. to(a, b) turns the view's two coordinates into pixels."""

    def __init__(self, size, to, colour):
        self.size = size
        self.to = to
        self.image = Image.new("RGB", size, colour)
        self.height = Image.new("L", size, 200)

    def region(self, points, colour, soft=14):
        mask = Image.new("L", self.size, 0)
        ImageDraw.Draw(mask).polygon([self.to(*p) for p in points], fill=255)
        if soft:
            mask = mask.filter(ImageFilter.GaussianBlur(soft))
        self.image.paste(Image.new("RGB", self.size, colour), (0, 0), mask)

    def line(self, points, rivets=True, width=2):
        pts = [self.to(*p) for p in points]
        draw, deep = ImageDraw.Draw(self.image), ImageDraw.Draw(self.height)
        draw.line(pts, fill=LINE, width=width)
        deep.line(pts, fill=120, width=width + 1)
        if not rivets:
            return
        for (x0, y0), (x1, y1) in zip(pts, pts[1:]):
            long = math.hypot(x1 - x0, y1 - y0)
            if long < 1:
                continue
            nx, ny = -(y1 - y0) / long * 6, (x1 - x0) / long * 6
            for i in range(int(long / 13)):
                t = (i + 0.5) * 13 / long
                x, y = x0 + (x1 - x0) * t + nx, y0 + (y1 - y0) * t + ny
                draw.ellipse([x - 1, y - 1, x + 1, y + 1], fill=(106, 114, 122))
                deep.point((x, y), fill=150)

    def panel(self, a0, b0, a1, b1, screws=True):
        self.line([(a0, b0), (a1, b0), (a1, b1), (a0, b1), (a0, b0)], False, 2)
        if screws:
            draw = ImageDraw.Draw(self.image)
            for a in (a0 + (a1 - a0) * 0.1, (a0 + a1) * 0.5, a1 - (a1 - a0) * 0.1):
                for b in (b0 + (b1 - b0) * 0.12, b1 - (b1 - b0) * 0.12):
                    x, y = self.to(a, b)
                    draw.ellipse([x - 2, y - 2, x + 2, y + 2], outline=LINE)

    def text(self, a, b, words, metres, colour=MARK, turn=0, mirrored=False):
        """Upright to whoever looks at this view, its middle at (a, b)."""
        f = font(max(8, int(metres * D.PPM)))
        box = f.getbbox(words)
        stamp = Image.new("RGBA", (box[2] - box[0] + 8, box[3] - box[1] + 8), (0, 0, 0, 0))
        ImageDraw.Draw(stamp).text((4 - box[0], 4 - box[1]), words, font=f, fill=colour + (255,))
        if turn:
            stamp = stamp.rotate(turn, expand=True, resample=Image.BICUBIC)
        x, y = self.to(a, b)
        self.image.paste(stamp, (int(x - stamp.width / 2), int(y - stamp.height / 2)), stamp)

    def roundel(self, a, b, metres, turn=0):
        """The subdued national insignia: star in a disc with the bars beside it."""
        r = metres * D.PPM * 0.5
        size = int(r * 6)
        stamp = Image.new("RGBA", (size, size), (0, 0, 0, 0))
        draw = ImageDraw.Draw(stamp)
        c = size / 2
        draw.rectangle([c - r * 2.0, c - r * 0.42, c + r * 2.0, c + r * 0.42], outline=MARK + (255,), width=max(2, int(r * 0.12)))
        draw.line([c - r * 1.9, c, c - r, c], fill=MARK + (255,), width=max(2, int(r * 0.2)))
        draw.line([c + r, c, c + r * 1.9, c], fill=MARK + (255,), width=max(2, int(r * 0.2)))
        draw.ellipse([c - r, c - r, c + r, c + r], outline=MARK + (255,), width=max(2, int(r * 0.12)))
        star = []
        for i in range(10):
            angle = -math.pi / 2 + i * math.pi / 5
            long = r * (0.92 if i % 2 == 0 else 0.36)
            star.append((c + math.cos(angle) * long, c + math.sin(angle) * long))
        draw.polygon(star, fill=MARK + (255,))
        if turn:
            stamp = stamp.rotate(turn, resample=Image.BICUBIC)
        x, y = self.to(a, b)
        self.image.paste(stamp, (int(x - c), int(y - c)), stamp)

    def weather(self, seed):
        random.seed(seed)
        draw = ImageDraw.Draw(self.image, "RGBA")
        for _ in range(160):
            x, y = random.randrange(self.size[0]), random.randrange(self.size[1])
            w, h = random.randrange(20, 160), random.randrange(12, 70)
            shade = random.choice(((255, 255, 255), (0, 0, 0)))
            draw.rectangle([x, y, x + w, y + h], fill=shade + (random.randrange(4, 8),))
        grain = Image.effect_noise(self.size, 3).convert("L")
        self.image = ImageChops.add(self.image, Image.merge("RGB", (grain,) * 3), 1.0, -128)


def chine(z):
    """Half width of the fuselage with its strake, near enough for the lines."""
    rows = [(7.84, 0.0), (6.7, 0.31), (6.0, 0.40), (4.2, 0.72), (3.0, 0.95), (1.8, 1.2), (1.1, 1.32), (-2.4, 1.3),
            (-4.6, 1.04)]
    if z >= rows[0][0]:
        return 0.0
    for (za, a), (zb, b) in zip(rows, rows[1:]):
        if za >= z >= zb:
            return a + (b - a) * (za - z) / (za - zb)
    return rows[-1][1]


def upper_and_lower():
    ppm = D.PPM
    top = View((4096, 2048), lambda z, x: ((z - D.ZMIN) * ppm, (x - D.XMIN) * ppm), MID_GREY)
    low = View((4096, 2048), lambda z, x: ((z - D.ZMIN) * ppm, (D.XMAX - x) * ppm), LIGHT_GREY)

    # the dark grey of the upper side, and the anti glare panel ahead of the windscreen
    half = [(4.6, 0.42), (3.0, 0.72), (1.2, 1.35), (-0.4, 2.7), (-1.5, 3.5), (-2.4, 3.2), (-2.6, 1.4), (-4.9, 0.75)]
    top.region([(4.6, -0.42)] + half + [(z, -x) for z, x in reversed(half)], DARK_GREY)
    top.region([(7.0, -0.16), (7.0, 0.16), (5.75, 0.40), (3.4, 0.55), (3.4, -0.55), (5.75, -0.40)], (66, 70, 74), 4)

    for view, seed in ((top, 3), (low, 7)):
        view.weather(seed)
        view.region([(5.98, -0.6), (8.0, -0.6), (8.0, 0.6), (5.98, 0.6)], RADOME, 0)
        # frames across the fuselage
        for z in (6.00, 5.30, 3.20, 2.20, 1.10, 0.00, -0.90, -1.90, -2.90, -3.90, -4.55):
            view.line([(z, -chine(z) + 0.03), (z, chine(z) - 0.03)])
        for side in (-1, 1):
            view.line([(2.3, side * 0.36), (-4.5, side * 0.36)])
            view.line([(1.0, side * 0.78), (-3.5, side * 0.78)])
            # the strake and its joint
            view.line([(4.9, side * 0.62), (3.0, side * 0.86), (1.4, side * 1.12), (-1.9, side * 1.12)])
            # wing: spars along the sweep and along the trailing edge, ribs fore and aft
            for off in (0.46, 0.95):
                view.line([(D.wing_le(1.2) - off, side * 1.2), (D.wing_le(4.3) - off * 0.62, side * 4.3)])
            for z in (-1.62, -1.20, -0.50, 0.25):
                far = min(4.5, 4.65 - (z + 1.16) / math.tan(math.radians(40)) - 0.35)
                if far > 1.3:
                    view.line([(z, side * 1.2), (z, side * far)])
            for x in (1.45, 2.05, 2.70, 3.35, 3.95, 4.50):
                view.line([(D.wing_le(x) - 0.45, side * x), (D.WING_TE + (0.66 if x < 3.45 else 0.08), side * x)])
            # tailplane
            for x in (1.45, 2.0, 2.5):
                view.line([(-3.85 - (x - 1.02) * 0.95, side * x), (-5.72 - (x - 1.02) * 0.30, side * x)])
            view.line([(-4.85, side * 1.05), (-5.80, side * 2.7)])
            # hatches
            for z, x, long, wide in ((6.2, 0.10, 0.36, 0.22), (2.1, 0.08, 0.55, 0.24), (0.1, 0.45, 0.60, 0.26),
                                     (-1.7, 0.50, 0.50, 0.28), (-3.4, 0.42, 0.35, 0.20), (-0.5, 1.55, 0.45, 0.30),
                                     (-1.0, 2.20, 0.35, 0.40), (-0.9, 3.60, 0.28, 0.35), (4.1, 0.36, 0.50, 0.16)):
                view.panel(z, side * x, z - long, side * (x + wide), False)

    for side in (-1, 1):
        # the walkway on the wing root and the words by it
        top.line([(1.3, side * 1.45), (-1.45, side * 1.45)], False, 5)
        top.text(-0.35, side * 1.62, "NO STEP", 0.09, turn=90)
        top.text(-1.55, side * 2.9, "NO STEP", 0.09, turn=90)
        top.text(-4.9, side * 1.9, "NO STEP", 0.08, turn=90)
    top.roundel(-0.95, -2.95, 0.62, 0)
    top.text(-0.95, 2.95, "USAF", 0.50, turn=-90)
    low.roundel(-0.95, 2.95, 0.62, 0)
    low.text(-0.95, -2.95, "USAF", 0.50, turn=-90)
    # wells of the gear and the weapons doors seen from below
    low.panel(3.85, -0.30, 2.55, 0.30)
    low.panel(0.15, -0.70, -1.25, -0.08)
    low.panel(0.15, 0.08, -1.25, 0.70)
    return top, low


# A Block 52 of the 157th Fighter Squadron, South Carolina Air National Guard: tail code SC, serial 92-3909. The
# placing of the letters follows the earlier photograph; the unit's own art on the fin is not reproduced.
# False: the subdued tail of a line aircraft. True: the checks and the horse of the photographed one
FLAGSHIP_TAIL = False
TAIL_CODE = "SC"
TAIL_SERIAL = ("AF 92", "3909")
BLACK = (22, 24, 28)
WHITE_CHECK = (208, 210, 212)
TAIL_RED = (128, 30, 34)
# the running horse in parts, drawn on a grid 100 wide and 60 high, head to the right, y upward
HORSE = (
    # body and quarters
    ((26, 34), (30, 40), (38, 42), (48, 39), (58, 40), (66, 38), (68, 30), (62, 23), (52, 21), (42, 22), (34, 20),
     (27, 25)),
    # neck, head and ears
    ((56, 40), (66, 48), (75, 54), (80, 59), (82, 53), (88, 50), (95, 43), (93, 39), (87, 40), (81, 43), (76, 41),
     (72, 33), (66, 28)),
    # tail, streaming
    ((29, 39), (20, 43), (11, 41), (2, 33), (9, 35), (7, 28), (14, 33), (21, 35), (28, 32)),
    # fore legs: one reaching, one folded
    ((62, 28), (74, 21), (85, 20), (94, 14), (92, 11), (84, 16), (72, 16), (60, 23)),
    ((57, 24), (68, 14), (66, 8), (71, 2), (67, 1), (61, 8), (62, 13), (52, 22)),
    # hind legs: one thrust back, one gathering under
    ((34, 28), (24, 21), (15, 18), (7, 8), (11, 6), (18, 14), (29, 16), (40, 23)),
    ((41, 25), (37, 15), (43, 7), (50, 4), (49, 1), (41, 3), (32, 14), (33, 24)),
)


def tail_art(view):
    if not FLAGSHIP_TAIL:
        view.region([(-3.0, 4.93), (-6.6, 4.93), (-6.6, 5.05), (-3.0, 5.05)], MARK, 0)
        view.text(-4.25, 3.98, TAIL_CODE, 0.58, MARK)
        view.text(-4.62, 3.42, "AF", 0.13, MARK)
        view.text(-4.62, 3.26, TAIL_SERIAL[0].split()[-1], 0.13, MARK)
        view.text(-4.20, 3.34, TAIL_SERIAL[1][-3:], 0.30, MARK)
        return
    view.region([(-3.0, 4.96), (-6.6, 4.96), (-6.6, 5.35), (-3.0, 5.35)], TAIL_RED, 0)
    # the horse runs forward on both sides
    for part in HORSE:
        view.region([(-4.95 + (x - 50) * 0.0052, 4.70 + (y - 30) * 0.0052) for x, y in part], BLACK, 0)
    view.region([(-3.0, 4.35), (-6.6, 4.35), (-6.6, 4.24), (-3.0, 4.24)], BLACK, 0)
    size = 0.16
    for row in range(4):
        top = 4.24 - row * size
        for col in range(22):
            z = -3.0 - col * size
            colour = BLACK if (row + col) % 2 == 0 else WHITE_CHECK
            view.region([(z, top), (z - size, top), (z - size, top - size), (z, top - size)], colour, 0)
    view.text(-3.98, 3.30, TAIL_CODE, 0.40, BLACK)
    view.text(-4.55, 2.86, TAIL_SERIAL[0], 0.09)
    view.text(-4.55, 2.74, TAIL_SERIAL[1], 0.11)


def squadron_badge(view, z, y):
    view.region([(z - 0.13, y + 0.13), (z + 0.13, y + 0.13), (z + 0.12, y - 0.05), (z, y - 0.17), (z - 0.12, y - 0.05)],
                (62, 68, 76), 0)
    view.region([(z - 0.09, y + 0.09), (z + 0.09, y + 0.09), (z + 0.08, y - 0.04), (z, y - 0.11), (z - 0.08, y - 0.04)],
                (132, 140, 148), 0)
    view.region([(z - 0.05, y + 0.05), (z + 0.06, y + 0.01), (z - 0.01, y - 0.06)], (52, 58, 66), 0)


def sides():
    ppm = D.PPM
    left = View((4096, 1024), lambda z, y: ((D.ZMAX - z) * ppm, (D.YMAX - y) * ppm), MID_GREY)
    right = View((4096, 1024), lambda z, y: ((z - D.ZMIN) * ppm, (D.YMAX - y) * ppm), MID_GREY)
    for view, side in ((left, -1), (right, 1)):
        view.region([(9.0, 1.99), (6.4, 1.99), (4.5, 2.02), (0.0, 1.93), (-6.5, 1.93), (-6.5, 0.2), (9.0, 0.2)],
                    LIGHT_GREY, 9)
        # the darker grey from the cockpit aft, with its rounded front
        view.region([(3.95, 3.05), (4.02, 2.45), (3.88, 2.14), (3.55, 2.03), (1.0, 2.05), (-2.0, 2.12), (-4.7, 2.24),
                     (-5.3, 2.75), (-3.0, 3.05), (0.0, 3.05)], DARK_GREY, 5)
        view.weather(11 + side)
        view.region([(5.98, 1.0), (8.4, 1.0), (8.4, 3.0), (5.98, 3.0)], RADOME, 0)
        for z, low_, high in ((6.00, 1.70, 2.44), (5.30, 1.70, 2.59), (3.20, 1.68, 2.68), (2.20, 1.10, 2.86),
                              (1.10, 1.12, 2.80), (0.00, 1.17, 2.74), (-0.90, 1.24, 2.72), (-1.90, 1.33, 2.69),
                              (-2.90, 1.43, 2.62), (-3.90, 1.44, 2.55), (-4.55, 1.43, 2.50)):
            view.line([(z, low_), (z, high)])
        view.line([(5.6, 2.32), (1.0, 2.36), (-4.5, 2.30)])
        view.line([(5.9, 1.84), (3.9, 1.82), (-3.0, 1.66)])
        view.line([(3.8, 1.38), (0.0, 1.46), (-2.6, 1.57)])
        for z, y, long, high in ((5.9, 1.98, 0.45, 0.20), (4.6, 1.95, 0.55, 0.25),
                                 (2.7, 1.30, 0.50, 0.22), (1.5, 2.25, 0.45, 0.20), (0.2, 1.55, 0.65, 0.26),
                                 (-1.8, 2.20, 0.40, 0.22), (-3.1, 1.80, 0.55, 0.20), (-2.3, 3.35, 0.35, 0.28)):
            view.panel(z, y, z - long, y - high, False)
        # the fin: its spars, the tail code, the serial and the stripe at the top
        view.line([(-2.7, 2.75), (-5.12, 4.95)])
        view.line([(-4.2, 2.75), (-5.45, 5.1)])
        for y in (3.2, 3.9, 4.6):
            view.line([(-2.11 - (y - 2.45) * 1.07 - 0.15, y), (-4.72 - (y - 3.0) * 0.45, y)])
        tail_art(view)
        view.roundel(-3.40, 2.20, 0.30)
        squadron_badge(view, 3.00, 2.30)
        # rescue arrow below the canopy, the warning by the intake, small stencils
        a = 4.55 if side < 0 else 3.55
        b = 3.70 if side < 0 else 4.40
        view.region([(a, 2.215), (b, 2.215), (b, 2.185), (b - 0.14 * side, 2.225), (b, 2.265), (b, 2.235), (a, 2.235)],
                    (196, 170, 56), 0)
        view.text((a + b) * 0.5, 2.15, "RESCUE", 0.075, (196, 170, 56))
        view.region([(3.70, 1.52), (3.40, 1.38), (3.70, 1.24)], (150, 44, 36), 0)
        view.region([(3.67, 1.47), (3.49, 1.38), (3.67, 1.29)], (214, 214, 208), 0)
        view.text(2.95, 1.37, "DANGER  JET INTAKE", 0.075, (150, 44, 36))
        view.text(-4.1, 2.05, "DANGER ARRESTING HOOK", 0.055)
        view.text(4.7, 1.86, "CANOPY JETTISON", 0.055, (196, 170, 56))
        for z, y in ((6.9, 1.9), (2.0, 1.85), (-0.6, 2.4), (-2.8, 1.9), (4.0, 1.65)):
            view.text(z, y, "ACCESS", 0.045)
    return left, right


def normals(view_height):
    """Grooves from the height picture."""
    soft = view_height.filter(ImageFilter.GaussianBlur(1))
    red = ImageChops.subtract(ImageChops.offset(soft, 1, 0), ImageChops.offset(soft, -1, 0), 1.4, 128)
    green = ImageChops.subtract(ImageChops.offset(soft, 0, 1), ImageChops.offset(soft, 0, -1), 1.4, 128)
    return Image.merge("RGBA", (red, green, Image.new("L", soft.size, 0), Image.new("L", soft.size, 255)))


# ---------------------------------------------------------------- the cockpit
PLAIN = {
    "paint": (116, 120, 122, 140), "dark": (44, 46, 50, 170), "interior": (118, 123, 125, 190), "black": (14, 14, 16, 200),
    "seat": (84, 92, 72, 232), "metal": (116, 110, 102, 100), "steel": (96, 94, 92, 120), "tyre": (24, 24, 24, 235),
    "white": (208, 210, 206, 130), "yellow": (222, 184, 30, 140), "red": (170, 30, 26, 60), "green": (30, 140, 60, 60),
    "lens": (150, 180, 196, 10), "radome": (98, 101, 103, 150), "strap": (118, 126, 108, 238), "duct": (176, 178, 176, 110),
}
METALLIC = {"metal": 220, "steel": 200}
WHITE = (222, 226, 222)
GREEN = (80, 230, 110)
PANEL = (27, 29, 31)
LEGEND = (198, 224, 204)      # the lettering of the consoles
EDGE = (16, 17, 20)
YELLOW = (222, 184, 30)


# the cockpit's pictures are laid out in the dots of a 2048 sheet and drawn with SHARP times as many
SHARP = 2


def canvas(mode, size, colour):
    return Image.new(mode, (size[0] * SHARP, size[1] * SHARP), colour)


def _more(value):
    if isinstance(value, (list, tuple)):
        return [_more(v) for v in value] if isinstance(value, list) else tuple(_more(v) for v in value)
    return value * SHARP


class Pen:
    """ImageDraw in the layout's dots: places, widths and lettering are all made SHARP times as large."""
    def __init__(self, image):
        self.draw = ImageDraw.Draw(image)

    def __getattr__(self, name):
        def call(xy, *args, **kw):
            for key in ("width", "spacing"):
                if key in kw:
                    kw[key] = kw[key] * SHARP
            if name in ("line", "ellipse", "rectangle", "arc", "pieslice", "polygon") and "width" not in kw:
                if name in ("line", "arc") or "outline" in kw:
                    kw["width"] = SHARP
            if kw.get("font") is not None:
                kw["font"] = kw["font"].font_variant(size=kw["font"].size * SHARP)
            return getattr(self.draw, name)(_more(xy), *args, **kw)
        return call


def label(draw, x, y, words, size=15, colour=WHITE, anchor="mm"):
    draw.text((x, y), words, font=font(size), fill=colour, anchor=anchor)


def dial(draw, x, y, r, words, marks=10, needle=0.35, red=False):
    draw.ellipse([x - r - 4, y - r - 4, x + r + 4, y + r + 4], fill=(20, 21, 24))
    draw.ellipse([x - r, y - r, x + r, y + r], fill=(8, 8, 10), outline=(120, 124, 128), width=2)
    for i in range(marks * 5 + 1):
        a = math.radians(-225 + 270.0 * i / (marks * 5))
        inner = r * (0.74 if i % 5 == 0 else 0.84)
        draw.line([x + math.cos(a) * inner, y + math.sin(a) * inner, x + math.cos(a) * r * 0.94, y + math.sin(a) * r * 0.94],
                  fill=WHITE, width=2 if i % 5 == 0 else 1)
        if i % 5 == 0 and i % 10 == 0 and r > 30:
            label(draw, x + math.cos(a) * r * 0.57, y + math.sin(a) * r * 0.57, str(i // 5), max(9, int(r * 0.2)))
    if red:
        draw.arc([x - r * 0.96, y - r * 0.96, x + r * 0.96, y + r * 0.96], 10, 45, fill=(220, 40, 30), width=4)
    a = math.radians(-225 + 270.0 * needle)
    draw.line([x - math.cos(a) * r * 0.2, y - math.sin(a) * r * 0.2, x + math.cos(a) * r * 0.8, y + math.sin(a) * r * 0.8],
              fill=WHITE, width=max(2, int(r * 0.07)))
    draw.ellipse([x - r * 0.1, y - r * 0.1, x + r * 0.1, y + r * 0.1], fill=(70, 74, 78))
    label(draw, x, y + r * 0.34, words, max(9, int(r * 0.19)))


def screws(draw, box, r=4):
    x0, y0, x1, y1 = box
    for x in (x0 + r * 2, x1 - r * 2):
        for y in (y0 + r * 2, y1 - r * 2):
            draw.ellipse([x - r, y - r, x + r, y + r], fill=(104, 106, 106))
            draw.line([x - r + 1, y - r + 1, x + r - 1, y + r - 1], fill=(24, 24, 24))


def plate(draw, box, title=None, size=13, r=4):
    draw.rectangle(box, fill=PANEL, outline=EDGE, width=3)
    screws(draw, box, r)
    if title:
        label(draw, (box[0] + box[2]) / 2, box[1] + size, title, size)


def stripes(image, box, wide=7):
    """Black and yellow warning stripes."""
    x0, y0, x1, y1 = [int(v * SHARP) for v in box]
    wide *= SHARP
    patch = Image.new("RGB", (x1 - x0, y1 - y0), YELLOW)
    d = ImageDraw.Draw(patch)
    for k in range(-(y1 - y0), x1 - x0, wide * 2):
        d.polygon([(k, y1 - y0), (k + wide, y1 - y0), (k + wide + y1 - y0, 0), (k + y1 - y0, 0)], fill=(16, 16, 16))
    image.paste(patch, (x0, y0))


def panel_picture():
    image = canvas("RGB", (1024, 768), (44, 47, 52))
    d = Pen(image)

    def at(x, y):
        return ((x + 0.40) * 1280, (2.62 - y) * 1280)

    def area(x0, y0, x1, y1, title=None):
        a, b = at(x0, y1), at(x1, y0)
        plate(d, [a[0], a[1], b[0], b[1]], title)

    area(-0.374, 2.291, -0.292, 2.498)              # miscellaneous panel
    area(-0.300, 2.512, -0.112, 2.586)              # threat warning
    area(0.116, 2.495, 0.262, 2.610)                # display, standby attitude, fuel flow
    # engine instruments: a narrow strip that slants outward and widens with the dials
    d.polygon([at(x, y) for x, y in ((0.289, 2.505), (0.320, 2.505), (0.372, 2.376), (0.372, 2.322), (0.322, 2.322),
                                     (0.290, 2.440))], fill=PANEL, outline=EDGE, width=3)
    for side in (-1, 1):
        a, b = at(side * MFD[0] - MFD[2] - 0.004, MFD[1] + MFD[2] + 0.002), at(side * MFD[0] + MFD[2] + 0.004, MFD[1] - MFD[2] - 0.004)
        d.rectangle([a[0], a[1], b[0], b[1]], fill=EDGE)
    for key, (x, y, r, words, needle, red) in DIALS.items():
        if key == "flow":
            label(d, at(x, y + 0.019)[0], at(x, y + 0.019)[1], "FUEL FLOW", 10, LEGEND)
            label(d, at(x, y - 0.019)[0], at(x, y - 0.019)[1], "PPH", 10, LEGEND)
            continue
        px, py = at(x, y)
        dial(d, px, py, r * 1280, words, 10, needle, red)
    # the miscellaneous panel's lettering, as on the real one
    for words, x, y, size in (
            ("NORM", -0.333, 2.4875, 8),
            ("RF", -0.355, 2.4680, 10),
            ("Q\nU\nI\nE\nT", -0.311, 2.4680, 6),
            ("SILENT", -0.332, 2.4510, 7),
            ("LASER\nARM", -0.357, 2.4505, 7),
            ("OFF", -0.350, 2.4085, 7),
            ("ECM", -0.315, 2.4475, 8),
            ("ALT REL", -0.314, 2.4170, 8),
            ("MASTER ARM", -0.333, 2.3880, 8),
            ("OFF", -0.309, 2.3680, 7),
            ("SIMULATE", -0.333, 2.3505, 7),
            ("ADV\nMODE", -0.311, 2.3360, 7),
            ("ROLL", -0.352, 2.3262, 8),
            ("HDG SEL", -0.352, 2.3190, 6),
            ("STRG SEL", -0.352, 2.2945, 6),
            ("PITCH", -0.314, 2.3262, 8),
            ("ALT HOLD", -0.314, 2.3190, 6),
            ("ATT HOLD", -0.314, 2.2945, 6),
            ("ATT\nHOLD", -0.334, 2.3080, 5),
            ("A/P\nOFF", -0.298, 2.3080, 5),
            ("M\nI\nS\nC", -0.370, 2.3400, 8),
    ):
        d.multiline_text(at(x, y), words, font=font(size), fill=LEGEND, anchor="mm", align="center", spacing=0)
    return image


def pedestal_picture():
    w, h = 384, 600
    image = canvas("RGB", (w, h), (50, 53, 59))
    d = Pen(image)

    def at(x, y):
        return ((x + 0.105) / 0.21 * w, (PEDESTAL_BOX[3] - y) / (PEDESTAL_BOX[3] - PEDESTAL_BOX[1]) * h)

    plate(d, [0, 0, w - 1, 190])
    for x, y, r, words, needle, red in CENTRE_DIALS.values():
        px, py = at(x, y)
        dial(d, px, py, r * w / 0.21, words, 10, needle, red)
    plate(d, [26, 194, w - 27, h - 1])
    # attitude direction indicator
    cx, cy = at(ADI[0], ADI[1])
    r = ADI[2] * w / 0.21
    d.ellipse([cx - r - 8, cy - r - 8, cx + r + 8, cy + r + 8], fill=EDGE)
    d.pieslice([cx - r, cy - r, cx + r, cy + r], 180, 360, fill=(150, 156, 162))
    d.pieslice([cx - r, cy - r, cx + r, cy + r], 0, 180, fill=(30, 30, 32))
    d.line([cx - r, cy, cx + r, cy], fill=WHITE, width=3)
    for k in (-2, -1, 1, 2):
        colour = (20, 20, 22) if k < 0 else WHITE
        d.line([cx - 16, cy + k * 19, cx + 16, cy + k * 19], fill=colour, width=2)
    d.line([cx - 44, cy, cx - 14, cy], fill=(240, 150, 30), width=5)
    d.line([cx + 14, cy, cx + 44, cy], fill=(240, 150, 30), width=5)
    # angle of attack and vertical velocity tapes
    for side, title, marks in ((-1, "AOA", ("15", "13", "11", "9", "7")), (1, "VVI", ("2", "1", "0", "1", "2"))):
        x = cx + side * 122
        d.rectangle([x - 25, cy - 74, x + 25, cy + 74], fill=(10, 10, 12), outline=(110, 112, 116), width=2)
        for i, words in enumerate(marks):
            label(d, x, cy - 52 + i * 26, words, 15)
        d.line([x - 24, cy, x + 24, cy], fill=WHITE, width=2)
        label(d, x, cy - 86, title, 12)
    # electronic horizontal situation indicator
    d.rectangle([84, 372, 300, 580], fill=EDGE)
    d.rectangle([92, 380, 292, 572], fill=(8, 10, 14))
    cx, cy, r = 192, 478, 78
    for i in range(72):
        a = math.radians(i * 5 - 90)
        inner = r * (0.86 if i % 6 == 0 else 0.92)
        d.line([cx + math.cos(a) * inner, cy + math.sin(a) * inner, cx + math.cos(a) * r, cy + math.sin(a) * r],
               fill=WHITE, width=2 if i % 6 == 0 else 1)
    for i, words in enumerate(("N", "3", "6", "E", "12", "15", "S", "21", "24", "W", "30", "33")):
        a = math.radians(i * 30 - 90)
        label(d, cx + math.cos(a) * r * 0.72, cy + math.sin(a) * r * 0.72, words, 13)
    d.line([cx, cy - 46, cx, cy - 18], fill=(230, 90, 200), width=4)
    d.line([cx, cy + 18, cx, cy + 46], fill=(230, 90, 200), width=4)
    d.polygon([(cx, cy - 14), (cx - 15, cy + 10), (cx, cy + 4), (cx + 15, cy + 10)], outline=(240, 200, 40))
    label(d, 118, 392, "012", 15)
    label(d, 266, 392, "36.5", 15)
    # the fuel quantity selector and the external fuel transfer switch
    plate(d, [301, 382, 381, 582])
    for x, y, words in ((318, 392, "TEST"), (358, 392, "NORM"), (365, 420, "RSVR"), (358, 446, "INT"),
                        (318, 446, "EXT"), (341, 464, "FUEL QTY"), (341, 476, "SEL"), (341, 494, "EXT FUEL"),
                        (341, 505, "TRANS"), (324, 552, "NORM"), (354, 566, "WING 1ST")):
        label(d, x, y, words, 9)
    label(d, 36, 560, "HDG", 12)
    label(d, 316, 592, "CRS", 12)
    return image


def icp_picture():
    w, h = 384, 284
    image = canvas("RGB", (w, h), (52, 55, 60))
    d = Pen(image)

    def at(x, y):
        return ((x - ICP_BOX[0]) / (ICP_BOX[2] - ICP_BOX[0]) * w, (ICP_BOX[3] - y) / (ICP_BOX[3] - ICP_BOX[1]) * h)

    screws(d, [0, 0, w, h], 3)
    for i, words in enumerate(ICP_TOP):
        px, py = at(*icp_top(i))
        d.ellipse([px - 17, py - 17, px + 17, py + 17], fill=(16, 17, 19))
        if words.startswith("COM"):
            label(d, px, py - 6, "COM", 10)
            label(d, px, py + 6, words[3:], 12)
        else:
            label(d, px, py, words, 12 if len(words) < 4 else 10)
    # the faces of the keys: grey, with white legends
    compass = {"2": "N", "4": "W", "6": "E", "8": "S", "0": "-"}
    for row, names in enumerate(ICP_KEYS):
        for col, words in enumerate(names):
            px, py = at(*icp_key(row, col))
            d.rectangle([px - 21, py - 18, px + 21, py + 18], fill=(84, 90, 96))
            parts = words.split()
            if len(parts) == 2:
                label(d, px, py - 8, parts[0], 11)
                label(d, px - 2, py + 7, parts[1], 17)
                if parts[1] in compass:
                    label(d, px + 10, py + 10, compass[parts[1]], 9)
            else:
                label(d, px, py, words, 17 if len(words) == 1 else 12)

    def words_at(x, y, words, size=11):
        d.multiline_text(at(x, y), words, font=font(size), fill=WHITE, anchor="mm", align="center", spacing=1)

    words_at(-0.089, 2.598, "S\nY\nM", 10)
    words_at(-0.089, 2.540, "B\nR\nT", 10)
    words_at(0.092, 2.598, "D R\nE E\nP T\nR", 9)
    words_at(0.092, 2.540, "C\nO\nN\nT", 10)
    words_at(ICP_WX[0] - 0.001, ICP_WX[1] - 0.001, "WX", 10)
    words_at(ICP_FLIR[0] - 0.015, ICP_FLIR[1], "F\nL\nI\nR", 9)
    words_at(ICP_GAIN[0], ICP_GAIN[1] + 0.016, "GAIN LVL", 9)
    words_at(ICP_GAIN[0], ICP_GAIN[1] - 0.019, "AUTO", 9)
    words_at(ICP_DOBBER[0] - 0.020, ICP_DOBBER[1], "RTN", 9)
    words_at(ICP_DOBBER[0] + 0.018, ICP_DOBBER[1] - 0.008, "SEQ", 9)
    words_at(ICP_DRIFT[0], ICP_DRIFT[1] + 0.017, "DRIFT C/O", 9)
    words_at(ICP_DRIFT[0] + 0.022, ICP_DRIFT[1], "NORM", 9)
    words_at(ICP_DRIFT[0], ICP_DRIFT[1] - 0.021, "WARN RESET", 9)
    # the arrows of the two rockers
    for x, y in (ICP_ROCKER, ICP_FLIR):
        px, py = at(x, y)
        d.rectangle([px - 11, py - 25, px + 11, py + 25], fill=(196, 198, 196))
        d.polygon([(px, py - 19), (px - 7, py - 8), (px + 7, py - 8)], fill=(20, 20, 22))
        d.polygon([(px, py + 19), (px - 7, py + 8), (px + 7, py + 8)], fill=(20, 20, 22))
    return image


def ded_picture():
    # the still pictures are what is seen with nothing lit: black glass. What glows is drawn live
    return canvas("RGB", (384, 180), (3, 3, 3))


def rwr_picture():
    return canvas("RGB", (384, 384), (3, 3, 3))


def control_marks(d, x, y, kind, words, s, compact=False):
    if kind == "knob":
        # the arc of stops round a knob
        for k in range(9):
            a = math.radians(-215 + k * 31.25)
            d.line([x + math.cos(a) * 14 * s, y + math.sin(a) * 14 * s, x + math.cos(a) * 17 * s,
                    y + math.sin(a) * 17 * s], fill=LEGEND, width=1)
    elif kind == "window":
        d.rectangle([x - 16 * s, y - 9 * s, x + 16 * s, y + 9 * s], fill=(10, 14, 10))
        label(d, x, y, words, int(13 * s), (26, 34, 28))
        return
    elif kind == "light":
        d.rectangle([x - 14 * s, y - 10 * s, x + 14 * s, y + 10 * s], fill=(18, 19, 22), outline=(120, 122, 124))
        label(d, x, y, words[:5], int(8 * s))
        return
    elif kind == "button":
        d.ellipse([x - 9 * s, y - 9 * s, x + 9 * s, y + 9 * s], fill=(190, 192, 188))
    if compact:
        # the short aft consoles: one line close over the control, clear of the panel's title
        # no wider than the way to the next control: two words too long for that go one over the other
        words = words.replace("-", " ")
        size = 10
        while size > 8 and font(size).getlength(words) > 44:
            size -= 1
        if font(size).getlength(words) > 44 and " " in words:
            words, size = words.replace(" ", chr(10)), 8
        d.multiline_text((x, y + (8 if kind == "knob" else 9)), words, font=font(size), fill=LEGEND, anchor="ma",
                         align="center", spacing=0)
        return
    # as on the consoles: on the pilot's side of the switch, and large
    d.multiline_text((x, y + (9 if kind == "knob" else 10) * s), words.replace("-", chr(10)), font=font(int(9 * s)),
                     fill=LEGEND, anchor="ma", align="center", spacing=0)


def console_picture(name):
    left_, top_, right_, bottom_ = RECTS[name]
    w, h = right_ - left_, bottom_ - top_
    image = canvas("RGB", (w, h), PANEL)
    d = Pen(image)
    for title, left, top, right, bottom, _ in CONSOLES[name]:
        box = [left * w + 1, top * h + 1, right * w - 2, bottom * h - 2]
        plate(d, box, None, 10, 3)
        label(d, (box[0] + box[2]) / 2, box[1] + 7, title, 9, LEGEND)
        d.line([box[0] + 14, box[1] + 13, box[2] - 14, box[1] + 13], fill=LEGEND)
    for u, v, kind, words in controls(name):
        control_marks(d, u * w, v * h, kind, words, 0.7, True)
    return image


def aux_left_picture():
    w, h = 316, 600
    image = canvas("RGB", (w, h), PANEL)
    d = Pen(image)
    plate(d, [2, 2, w - 3, int(h * 0.55)])
    plate(d, [int(w * 0.28), int(h * 0.57), w - 3, int(h * 0.87)])
    plate(d, [2, int(h * 0.57), int(w * 0.27), int(h * 0.87)])
    plate(d, [int(w * 0.20), int(h * 0.885), w - 3, h - 3])
    x, y = JETTISON[0] * w, JETTISON[1] * h
    stripes(image, [x - 40, y - 38, x + 40, y + 38])
    d.ellipse([x - 24, y - 24, x + 24, y + 24], fill=(40, 42, 46))
    label(d, x, y - 52, "EMER STORES\nJETTISON", 11)
    # the wheels down lights on a drawing of the aircraft
    d.line([(0.67 * w, 0.02 * h), (0.67 * w, 0.20 * h)], fill=WHITE)
    d.line([(0.50 * w, 0.19 * h), (0.67 * w, 0.09 * h), (0.84 * w, 0.19 * h)], fill=WHITE)
    for u, v, words in WHEEL_LIGHTS:
        d.ellipse([u * w - 14, v * h - 14, u * w + 14, v * h + 14], fill=(16, 18, 18))
        label(d, u * w, v * h, words, 13, (110, 114, 112))
    label(d, 0.67 * w, 0.215 * h, "WHEELS", 11)
    x, y = GEAR_HANDLE[0] * w, GEAR_HANDLE[1] * h
    d.rectangle([x - 16, y - 38, x + 16, y + 38], fill=(10, 10, 12))
    label(d, x + 26, y - 30, "UP", 10)
    label(d, x + 26, y + 30, "DN", 10)
    x, y = DOWN_LOCK[0] * w, DOWN_LOCK[1] * h
    stripes(image, [x - 30, y - 28, x + 30, y + 28])
    label(d, x, y - 38, "DN LOCK REL", 10)
    for u, v, kind, words in AUX_LEFT:
        control_marks(d, u * w, v * h, kind, words, 1.15)
    label(d, 0.14 * w, 0.60 * h, "THREAT\nWARNING", 10)
    for i, words in enumerate(("SEARCH", "ACT/PWR", "ALTITUDE", "POWER")):
        x, y = w * (0.075 + 0.13 * (i % 2)), h * (0.655 + 0.055 * (i // 2))
        d.rectangle([x - 18, y - 14, x + 18, y + 14], fill=(18, 19, 22), outline=(130, 132, 134))
        label(d, x, y, words, 7, WHITE)
    d.rectangle([w * 0.34, h * 0.582, w * 0.95, h * 0.612], fill=(8, 12, 8))
    label(d, w * 0.92, h * 0.745, "CMDS", 13)
    label(d, w * 0.28, h * 0.94, "HMCS", 12)
    label(d, w * 0.16, h * 0.537, "SPEED BRAKE", 8, LEGEND)
    return image


def aux_right_picture():
    w, h = 316, 600
    image = canvas("RGB", (w, h), (92, 98, 103))
    d = Pen(image)
    screws(d, [0, 0, w, h])
    for u, v, r, words, needle in AUX_DIALS:
        dial(d, u * w, v * h, r * w, words, 10 if words != "CLOCK" else 12, needle)
    x, y = COMPASS[0] * w, COMPASS[1] * h
    d.rectangle([x - 52, y - 46, x + 52, y + 46], fill=(18, 19, 22))
    d.rectangle([x - 40, y - 20, x + 40, y + 20], fill=(10, 10, 12))
    label(d, x - 20, y - 5, "15", 21)
    label(d, x + 20, y - 5, "12", 21)
    for i in range(17):
        d.line([x - 40 + i * 5, y + 10, x - 40 + i * 5, y + (19 if i % 4 == 0 else 15)], fill=WHITE)
    d.line([x, y - 20, x, y + 20], fill=WHITE, width=2)
    box = [PFLD[0] * w, PFLD[1] * h, PFLD[2] * w, PFLD[3] * h]
    plate(d, box, None, 10, 3)
    d.rectangle([box[0] + 12, box[1] + 10, box[2] - 12, box[3] - 10], fill=(10, 16, 14))
    box = [CAUTION[0] * w, CAUTION[1] * h, CAUTION[2] * w, CAUTION[3] * h]
    plate(d, box, None, 10, 3)
    cw, ch = (box[2] - box[0] - 8) / 4, (box[3] - box[1] - 8) / 8
    for i, words in enumerate(CAUTION_NAMES):
        x0, y0 = box[0] + 4 + (i % 4) * cw, box[1] + 4 + (i // 4) * ch
        d.rectangle([x0 + 1, y0 + 1, x0 + cw - 2, y0 + ch - 2], fill=(20, 21, 22), outline=(90, 92, 90))
        d.multiline_text((x0 + cw / 2, y0 + ch / 2), words, font=font(7), fill=(150, 128, 60), anchor="mm",
                         align="center", spacing=0)
    label(d, 0.82 * w, 0.205 * h, "HYD PRESS", 11, (16, 16, 18))
    return image


def mfd_picture(page):
    return canvas("RGB", (512, 512), (3, 3, 3))


def detail():
    image = canvas("RGBA", (2048, 2048), PLAIN["interior"])
    metal = canvas("L", (2048, 2048), 0)
    eject = canvas("RGB", (300, 54), (222, 184, 30))
    d = Pen(eject)
    for x in range(-54, 300, 36):
        d.polygon([(x, 54), (x + 18, 54), (x + 30, 42), (x + 12, 42)], fill=(20, 20, 22))
    label(d, 150, 21, "PULL TO EJECT", 30, (20, 20, 22))
    pedal = canvas("RGB", (192, 44), (30, 32, 36))
    label(Pen(pedal), 96, 22, "PEDAL ADJ", 26)
    tiles = {}
    for name_, words, ink, face in TILES:
        tile = canvas("RGB", (104, 72), face)
        d = Pen(tile)
        d.rectangle([2, 2, 101, 69], outline=(150, 154, 150), width=2)
        if name_ == "t_stripes":
            for k in (-1, 1):
                d.line([52 - 30 + k * 13, 56, 52 + 30 + k * 13, 16], fill=ink, width=6)
        elif name_ == "t_adv":
            label(d, 52, 20, "ACTIVE", 19, (96, 100, 96))
            label(d, 52, 53, "STBY", 19, (110, 100, 70))
            d.line([4, 36, 99, 36], fill=(90, 90, 84), width=2)
        elif name_ == "t_caution":
            d.multiline_text((52, 29), words, font=font(18), fill=ink, anchor="mm", align="center", spacing=1)
            label(d, 52, 59, "PRESS TO RESET", 11, ink)
        elif name_ in EYEBROW_BLOCK:
            # two lamps in one: a word in each half
            for i, part in enumerate(words.split(chr(10))):
                label(d, 52, 20 + i * 33, part, 19, ink)
            d.line([4, 36, 99, 36], fill=(80, 60, 56), width=2)
        else:
            d.multiline_text((52, 36), words, font=font(19), fill=ink, anchor="mm", align="center", spacing=2)
        tiles[name_] = tile
    handle = canvas("RGB", (360, 60), (222, 184, 30))
    d = Pen(handle)
    for x in range(-60, 360, 46):
        d.polygon([(x, 60), (x + 22, 60), (x + 40, 38), (x + 18, 38)], fill=(18, 18, 20))
    label(d, 180, 20, "CANOPY JETTISON", 30, (18, 18, 20))
    pictures = {**tiles, "jettison": handle, "eject": eject, "pedal_adj": pedal, "panel": panel_picture(), "pedestal": pedestal_picture(), "icp": icp_picture(), "ded": ded_picture(),
                "rwr": rwr_picture(), "console_left": console_picture("console_left"),
                "console_right": console_picture("console_right"), "aux_left": aux_left_picture(),
                "aux_right": aux_right_picture(), "mfd_left": mfd_picture(True), "mfd_right": mfd_picture(False)}
    for name, picture in pictures.items():
        left, top, right, bottom = RECTS[name]
        rgba = picture.resize(((right - left) * SHARP, (bottom - top) * SHARP), Image.LANCZOS).convert("RGBA")
        rgba.putalpha(30 if name.startswith("mfd") or name in ("ded", "rwr") else 190)
        image.paste(rgba, (left * SHARP, top * SHARP))
    draw = Pen(image)
    shine = Pen(metal)
    for i, (name, colour) in enumerate(PLAIN.items()):
        draw.rectangle([i * 128, 1920, i * 128 + 127, 2047], fill=colour)
        shine.rectangle([i * 128, 1920, i * 128 + 127, 2047], fill=METALLIC.get(name, 0))
    flat = canvas("L", (2048, 2048), 128)
    return image, Image.merge("RGBA", (flat, flat, metal, canvas("L", (2048, 2048), 255)))


# ---------------------------------------------------------------- to disk
def write(rel, text):
    path = ROOT / rel
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding="utf-8", newline="\n")


def texture_meta(resource, rel, configs):
    out = ["MetaFileClass {", ' Name "%s%s"' % (resource, rel), " Configurations {"]
    kind = "TextureColorMap" if configs is COLOUR_MAP else "TextureNType"
    for platform, config in zip(PLATFORMS, configs):
        out += ['  PNGResourceClass %s : "{%s}Configs/System/ResourceTypes/%s/%s.conf" {' % (platform, config, platform, kind),
                "  }"]
    return "\n".join(out + [" }", "}", ""])


def plain_meta(resource, rel, kind):
    out = ["MetaFileClass {", ' Name "%s%s"' % (resource, rel), " Configurations {"]
    for platform in PLATFORMS:
        out += ["  %s %s%s {" % (kind, platform, "" if platform == "PC" else " : PC"), "  }"]
    return "\n".join(out + [" }", "}", ""])


def guid(n):
    return "{6C2F1A7E9B4D%04X}" % n


def save_texture(name, image, number, configs):
    rel = "%s/Data/%s.edds" % (FOLDER, name)
    (ROOT / FOLDER / "Data").mkdir(parents=True, exist_ok=True)
    image.save(ROOT / FOLDER / "Data" / (name + ".png"))
    write(rel + ".meta", texture_meta(guid(number), rel, configs))
    return guid(number) + rel


# the order of the ids of the materials: gen_f16_model.py counts on it
MATERIALS = ("ISA_FC_F16Skin", "ISA_FC_F16Side", "ISA_FC_F16Detail", "ISA_FC_F16Glass", "ISA_FC_F16Canopy")


def material(index, text):
    rel = "%s/Data/%s.emat" % (FOLDER, MATERIALS[index])
    write(rel, text)
    write(rel + ".meta", plain_meta(guid(0xE840 + index), rel, "EMATResourceClass"))


def screen_material():
    """Shows what the game draws into the render target, unlit, as a display does. Opaque: the render target's alpha
    is not kept (blended, what was not drawn showed white), so the lamps are drawn whole."""
    rel = D.FOLDER + "/Data/ISA_FC_F16Screen.emat"
    write(rel, "\n".join(["MatCommon {", " Color 1 1 1 1", " CastShadow 0", " ReceiveShadow 0", " OccludeRain 0",
                          " OccludeWetness 0", " NoDecals 1",
                          ' AlbedoMap "$rendertarget"', " DisablePrexposure 1", "}", ""]))
    write(rel + ".meta", plain_meta(guid(0xE845), rel, "EMATResourceClass"))


def main():
    screen_material()
    top, low = upper_and_lower()
    left, right = sides()

    def stacked(a, b):
        out = Image.new(a.mode, (a.width, a.height + b.height))
        out.paste(a, (0, 0))
        out.paste(b, (0, a.height))
        return out

    skins = []
    for name, first, second, base in (("F16C_Skin", top, low, 0xE800), ("F16C_Side", left, right, 0xE802)):
        colour = stacked(first.image, second.image).convert("RGBA")
        colour.putalpha(150)
        bcr = save_texture(name + "_BCR", colour, base, COLOUR_MAP)
        nmo = save_texture(name + "_NMO", normals(stacked(first.height, second.height)), base + 1, NORMAL_MAP)
        skins.append((bcr, nmo))
    image, shine = detail()
    skins.append((save_texture("F16C_Detail_BCR", image, 0xE804, COLOUR_MAP),
                  save_texture("F16C_Detail_NMO", shine, 0xE805, NORMAL_MAP)))
    for index, (bcr, nmo) in enumerate(skins):
        material(index, 'MatPBRBasic {\n BCRMap "%s"\n NMOMap "%s"\n}\n' % (bcr, nmo))

    # the transparency, after the glass materials of the game's helicopters. Outside: the gold coating, seen from
    # that side only. Inside (and the HUD): a faint warm tint from both sides
    for index, name, colour, veil, base, extra in (
            (3, "F16C_Glass", (190, 160, 96, 20), 4, 0xE806,
             (" Cull none", " MetalnessScale 0", " DielectricReflectance 0.08")),
            (4, "F16C_Canopy", (228, 164, 40, 12), 13, 0xE808,
             (" MetalnessScale 1", " DielectricReflectance 0.1"))):
        metal = 26 if index == 4 else 0
        tint = save_texture(name + "_BCR", Image.new("RGBA", (64, 64), colour), base, COLOUR_MAP)
        mask = save_texture(name + "_A", Image.new("RGBA", (64, 64), (veil, veil, veil, 255)), base + 1, COLOUR_MAP)
        lines = ["MatPBRBasicGlass {", " ZWrite 0", " Sort translucent", " CastShadow 0", " ReceiveShadow 1",
                 " DisablePriorityProbes 1", ' SurfaceProperties "{3DC7C8A918E3F4A5}Common/Materials/Game/glass.gamemat"',
                 " AlphaTest 0.001", " BlendMode AlphaBlend", " RoughnessScale 0.08"] + list(extra)
        if metal:
            # metalness comes from the blue of the NMO map
            shine = save_texture(name + "_NMO", Image.new("RGBA", (64, 64), (128, 128, metal, 255)), 0xE80A, NORMAL_MAP)
            lines.append(' NMOMap "%s"' % shine)
        material(index, "\n".join(lines + [' BCRMap "%s"' % tint, ' OpacityMap "%s"' % mask, "}", ""]))
    print("textures and materials written to", FOLDER)


if __name__ == "__main__":
    main()
