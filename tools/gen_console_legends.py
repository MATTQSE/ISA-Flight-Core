"""Build fixed markings for both aircraft in Blender, retaining the original plate cutouts.

Render tools/PanelPrint.svg at 4096 x 4096 after export. PanelLabels.json uses
centre X/Y, width, height in source pixels, text (| separates rows) and optional
clockwise rotation. ConsoleLegends.svg supplies the hand-drawn lighting panels.
"""
from pathlib import Path
import bpy
import json
from array import array
from html import escape
from statistics import median

SIZE = 4096
GUTTER = 8


def clip(poly, axis, bound, sign):
    """Clip in UV space, carrying the corresponding point on the original face."""
    result = []
    for a, b in zip(poly[-1:] + poly[:-1], poly):
        da, db = (a[axis] - bound) * sign, (b[axis] - bound) * sign
        if (da < 0) != (db < 0):
            f = da / (da - db)
            result.append(tuple(u + (v - u) * f for u, v in zip(a, b)))
        if db >= 0:
            result.append(b)
    return result


def swatch(image, left, top, right, bottom):
    # Measure the background of the existing plate, ignoring the light ink.
    px, n = image
    colors = []
    for i in range(9):
        for j in range(5):
            x = int(left + (right - left) * (i + .5) / 9)
            y = int(top + (bottom - top) * (j + .5) / 5)
            k = ((n - 1 - y) * n + x) * 4
            colors.append(tuple(round(c * 255) for c in px[k:k + 3]))
    colors.sort(key=sum)
    return '#%02x%02x%02x' % tuple(int(median(c)) for c in zip(*colors[:24]))


def lettering(base, prefix, n, folder):
    art = folder / 'tools'
    data = json.loads((art / 'PanelLabels.json').read_text(encoding='utf-8'))
    lights = (art / 'ConsoleLegends.svg').read_text(encoding='utf-8')
    ink = '#c4cdcd' if n == 1024 else '#bdc3be'
    svg = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{SIZE}" height="{SIZE}">',
           '<rect width="100%" height="100%" fill="#111519"/>', lights,
           f'<g font-family="Arial,sans-serif" font-weight="500" fill="{ink}" text-anchor="middle">']
    patches = {}
    images = {}
    records = []
    for group in data:
        mat = prefix + '_' + group['material']
        if mat not in images:
            image = bpy.data.images.load(str(base / 'Data' / (mat + '_BCR.png')))
            image.alpha_mode = 'CHANNEL_PACKED'
            image.colorspace_settings.name = 'Non-Color'
            assert tuple(image.size) == (n, n)
            channels = array('f', [0]) * (4 * n * n)
            image.pixels.foreach_get(channels)
            images[mat] = channels, n
        for x, y, w, h, label, *rot in group['legends']:
            angle = rot[0] if rot else 0
            assert angle in (0, -90, 90)
            lines = label.split('|')
            scale = min(6 if n == 1024 else 4, max(2, 48 * len(lines) / (w if angle else h)))
            W, H = round(w * scale), round(h * scale)
            records.append((H, W, x, y, w, h, mat, group['panel'], angle, lines))
    dx, dy, height = 1040, 0, 0
    for H, W, x, y, w, h, mat, panel, angle, lines in sorted(records, reverse=True):
        if dx + W + 2 * GUTTER > SIZE:
            dy += height
            dx, height = (1040 if dy < 2064 else 0), 0
        height = max(height, H + 2 * GUTTER)
        assert dy + height <= SIZE, 'Panel print atlas full'
        left, top = x - w / 2, y - h / 2
        bounds = left, top, left + w, top + h
        color = swatch(images[mat], *bounds)
        svg.append(f'<rect x="{dx}" y="{dy}" width="{W+2*GUTTER}" height="{H+2*GUTTER}" fill="{color}"/>')
        ax, ay = dx + GUTTER, dy + GUTTER
        svg.append(f'<g transform="translate({ax+W/2} {ay+H/2}) rotate({angle})">')
        width, full = (H, W) if angle else (W, H)
        row = full / len(lines)
        for i, line in enumerate(lines):
            length = min(width * .91, 1.08 * row * len(line))
            baseline = (i + (.79 if '(' in line else .865)) * row - full / 2
            svg.append(f'<text y="{baseline:.2f}" font-size="{row*(.93 if "(" in line else 1.05):.2f}" textLength="{length:.2f}" '
                       f'lengthAdjust="spacingAndGlyphs">{escape(line)}</text>')
        svg.append('</g>')
        patches.setdefault(mat, []).append([bounds, (ax, ay, W / w, H / h), panel, '|'.join(lines), 0.])
        dx += W + 2 * GUTTER
    svg.append('</g></svg>')
    (art / 'PanelPrint.svg').write_text('\n'.join(svg), encoding='utf-8')
    print('ATLAS', prefix, len(records), dy + height, flush=True)
    return patches


def place(surface, coords, mats, n, patches, vertices, faces, texcoords):
    for face in surface.polygons:
        regions = patches.get(mats[face.material_index])
        if not regions or abs(face.center.x) > .7 or face.center.y < 3.45 or face.center.z < 2.2:
            continue
        points = [(coords[i].uv.x * n, (1 - coords[i].uv.y) * n, surface.vertices[v].co.copy())
                  for i, v in zip(face.loop_indices, face.vertices)]
        xs, ys, _ = zip(*points)
        x0, y0, x1, y1 = min(xs), min(ys), max(xs), max(ys)
        for record in regions:
            (l, t, r, b), (ax, ay, sx, sy), panel, label, _ = record
            if x1 <= l or x0 >= r or y1 <= t or y0 >= b:
                continue
            polygon = points
            for axis, bound, sign in [(0,l,1), (0,r,-1), (1,t,1), (1,b,-1)]:
                polygon = clip(polygon, axis, bound, sign)
            for i in range(2, len(polygon)):
                tri = (polygon[0], polygon[i-1], polygon[i])
                (x,y,p), (u,v,q), (a,c,s) = tri
                uv_area = abs((u-x)*(c-y) - (a-x)*(v-y)) / 2
                area = (q-p).cross(s-p).length / 2
                if uv_area < .001 or area < 1e-11 or area / uv_area > .000004:
                    continue
                record[4] += uv_area / ((r-l)*(b-t))
                faces.append(tuple(range(len(vertices), len(vertices)+3)))
                for x,y,p in tri:
                    vertices.append(p + face.normal * .00032)
                    texcoords.append(((ax + (x-l)*sx)/SIZE, 1 - (ay + (y-t)*sy)/SIZE))
    for items in patches.values():
        for _, _, panel, label, coverage in items:
            if coverage < .97 or abs(round(coverage) - coverage) > .06:
                print('PARTIAL', panel, label, round(coverage, 3))
            assert coverage >= .97, (panel, label, coverage)


ROOT = Path(__file__).resolve().parents[2]


def build(folder, stem, source, prefix, size, width, regions):
    base = ROOT / folder / "Assets/Vehicles/Planes" / stem
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(base / (source + ".fbx")), use_image_search=False)
    src = next(o for o in bpy.context.selected_objects if o.type == "MESH")
    surface = src.data
    coords = surface.uv_layers.active.data
    mats = [m.name for m in surface.materials]
    vertices, faces, texcoords = [], [], []
    counts = [0] * len(regions)
    patches = lettering(base, prefix, size, ROOT / folder)
    place(surface, coords, mats, size, patches, vertices, faces, texcoords)
    for poly in surface.polygons:
        if poly.normal.z < .90:
            continue
        material = mats[poly.material_index]
        for slot, (name, x0, y0, x1, y1, dx, dy, seats) in enumerate(regions):
            if material != prefix + "_" + name:
                continue
            if not any(abs(poly.center.x - x) < .105 and abs(poly.center.y - y) < .14
                       and abs(poly.center.z - z) < .06 for x, y, z in seats):
                continue
            uv = [coords[i].uv for i in poly.loop_indices]
            px = [(p.x * size, (1 - p.y) * size) for p in uv]
            if not all(x0 <= x <= x1 and y0 <= y <= y1 for x, y in px):
                continue
            faces.append(tuple(range(len(vertices), len(vertices) + len(px))))
            for i, (x, y) in zip(poly.vertices, px):
                vertices.append(surface.vertices[i].co + poly.normal * .00032)
                texcoords.append(((x + dx) / (4 * width), 1 - (y + dy) / (4 * width)))
            counts[slot] += 1
    print("PLATES", stem, counts, flush=True)
    assert all(n >= 2 for n in counts) and all(0 <= min(p) <= max(p) <= 1 for p in texcoords)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    mesh = bpy.data.meshes.new("Body")
    mesh.from_pydata(vertices, [], faces)
    mesh.update()
    layer = mesh.uv_layers.new()
    for loop in mesh.loops:
        layer.data[loop.index].uv = texcoords[loop.vertex_index]
    mesh.materials.append(bpy.data.materials.new(prefix + "_ConsoleLegends"))
    bpy.context.scene.collection.objects.link(bpy.data.objects.new("Body", mesh))
    bpy.ops.export_scene.fbx(filepath=str(base / (stem + "_ConsoleLegends.fbx")),
                             object_types={"MESH"}, bake_anim=False)


if __name__ == "__main__":
    build("ISA F-14B", "F14A", "F14A", "Tomcat", 1024, 288, [
        ("VC8_T", 755, 0, 1023, 355, -746, 8, [(.51, 6.04, 2.50)]),
        ("RIO5_T", 261, 489, 529, 622, -252, -110, [(.53, 4.30, 2.61)]),
    ])
    build("ISA F-15E", "F15E", "F15E_Cockpit", "Eagle", 2048, 480, [
        ("F15_3_C", 1337, 0, 1791, 625, -1330, 16, [(.51, 7.28, 2.62), (.51, 5.68, 2.68)]),
        ("F15_2_C", 958, 1340, 1410, 1550, -943, -670, [(-.375, 7.16, 2.60)]),
    ])
