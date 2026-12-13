"""Puts the pictures Blender made of the AGM models side by side, with their names.
    python -B tools/preview_agm.py <folder given to gen_missile_model.py>
"""
import os
import sys

from PIL import Image, ImageChops, ImageDraw, ImageFont

src = sys.argv[1]
rows = [("AGM-65D", "IIR  57 kg"), ("AGM-65G", "IIR  136 kg"), ("AGM-65H", "CCD  57 kg"), ("AGM-65K", "CCD  136 kg"),
        ("AGM-65E", "LASER  136 kg"), ("AGM-65L", "LASER  136 kg"), ("AGM-88C", "HARM"), ("AGM-88E", "AARGM"),
        ("AGM-88G", "AARGM-ER")]
font = ImageFont.truetype("C:/Windows/Fonts/segoeuib.ttf", 34)
small = ImageFont.truetype("C:/Windows/Fonts/segoeui.ttf", 26)
pictures = [Image.open(os.path.join(src, name + ".png")).convert("RGB") for name, _ in rows]
background = pictures[0].getpixel((2, 2))
# the background is dithered: only what differs clearly counts
boxes = [ImageChops.difference(p, Image.new("RGB", p.size, background)).convert("L").point(lambda v: 255 if v > 12 else 0).getbbox()
         for p in pictures]
left, right = min(b[0] for b in boxes) - 10, max(b[2] for b in boxes) + 10
top, bottom = min(b[1] for b in boxes) - 6, max(b[3] for b in boxes) + 6
w, h = right - left, bottom - top
out = Image.new("RGB", ((w + 20) * 2, 5 * (h + 60)), background)
draw = ImageDraw.Draw(out)
for i, ((name, note), picture) in enumerate(zip(rows, pictures)):
    column, row = (0, i) if i < 4 else (1, i - 4)
    if i >= 4:
        row = i - 4
    x, y = column * (w + 20), row * (h + 60)
    out.paste(picture.crop((left, top, right, bottom)), (x, y + 50))
    draw.text((x + 16, y + 8), name, font=font, fill=(255, 255, 255))
    draw.text((x + 210, y + 16), note, font=small, fill=(20, 30, 40))
out.save(os.path.join(os.path.dirname(os.path.abspath(__file__)), "preview", "agm.png"))
