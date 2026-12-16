"""The F-16C's cockpit from the FlightGear F-16 (https://github.com/NikolaiVChr/f16, GPL-2.0: see
docs/FlightGear_F16_Cockpit.md), read by fg_cockpit.py, put into the aircraft's frame and textured from three atlas
pages. Used by gen_f16_exterior.py in Blender.

The FlightGear frame (x aft, y right, z up) is turned into the aircraft's (x right, y up, z forward) and moved so
that the combining glass of its head-up display stands on the blend's.
"""
import math
import os

import f16_data as D
import fg_cockpit as F

REPO = os.environ.get("ISA_FC_FG_F16", r"C:/Claude/Arma Reforger/_downloads/fg_f16")
COCKPIT = os.path.join(REPO, "Models", "Cockpit")
PAGES = ("ISA_FC_F16Pit0", "ISA_FC_F16Pit1", "ISA_FC_F16Pit2")
PAGE = 4096
PAD = 6
TEXTURE_IDS = (0xE80D, 0xE80E, 0xE80F)

# the blend's combining glass, in the aircraft's frame (its F-16-hud object)
HUD_CENTRE = (0.0, 2.805, 4.8705)

# what is not drawn: pieces of the pilot, the placeholders FlightGear draws its canvases on
DROP_TEXTURES = ("Tex_0004_1.jpg", "canvas.png", "tranbg.png", "navFreq.png")

_cache = {}


def load():
    """(pieces, animations), each piece's faces already in the aircraft's frame."""
    if "pieces" in _cache:
        return _cache["pieces"], _cache["anims"]
    anims = []
    pieces = F.faces(REPO, None, anims)
    hud = [q for p in pieces if p.name == "HUDImage2" and p.source.endswith("hud.ac") for f in p.faces for q in f[0]]
    centre = [(min(q[i] for q in hud) + max(q[i] for q in hud)) / 2 for i in range(3)]
    _cache["shift"] = (HUD_CENTRE[0] - centre[1], HUD_CENTRE[1] - centre[2], HUD_CENTRE[2] + centre[0])
    for p in pieces:
        p.faces = [([to_game(q) for q in pts], uvs, two) for pts, uvs, two in p.faces]
        if p.texture and not os.path.exists(p.texture):
            p.texture = _find(os.path.basename(p.texture))
    pieces = altimeter(pieces)
    _cache["all"] = pieces
    pieces = [p for p in pieces if not (p.texture and os.path.basename(p.texture) in DROP_TEXTURES)]
    _cache["pieces"], _cache["anims"] = pieces, anims
    return pieces, anims


# ---------------------------------------------------------------- FlightGear's altimeter (FGData Instruments-3d)
# Its drums are flat strips whose texture FlightGear scrolls (textranslate), which the game cannot: each is made a drum
# of ten faces, a digit on each, turned a tenth of a turn per digit. The gauge terms also drive the pressure window.
ALTIMETER_DRUMS = {"drum-1": "alt_100", "drum-2": "alt_1000", "drum-3": "alt_10000",
                   "drum-inhg-1": "qnh_001", "drum-inhg-2": "qnh_01", "drum-inhg-3": "qnh_1", "drum-inhg-4": "qnh_10"}
# its flags, shown by FlightGear's select: hidden by sliding them behind the instrument
ALTIMETER_FLAGS = {"negativ-flag": "alt_neg", "below-1000-flag": "alt_below1000", "below-10000-flag": "alt_below10000"}
ALTIMETER_DROP = ("ingh-knob-left", "ingh-knob-right")   # FlightGear's unseen pick areas


def _altimeter_frame(piece):
    """(centre, dP/du, dP/dv, centre u, centre v, u span) of one flat strip, its corners' fit."""
    pts, uvs, _ = piece.faces[0]
    n = len(pts)
    c = [sum(q[i] for q in pts) / n for i in range(3)]
    cu = sum(u for u, _ in uvs) / n
    cv = sum(v for _, v in uvs) / n
    du = [sum((uv[0] - cu) * (q[i] - c[i]) for q, uv in zip(pts, uvs)) / sum((uv[0] - cu) ** 2 for uv in uvs)
          for i in range(3)]
    dv = [sum((uv[1] - cv) * (q[i] - c[i]) for q, uv in zip(pts, uvs)) / sum((uv[1] - cv) ** 2 for uv in uvs)
          for i in range(3)]
    return c, du, dv, cu, cv, (min(u for u, _ in uvs), max(u for u, _ in uvs))


def _unit(a):
    m = math.sqrt(sum(x * x for x in a))
    return tuple(x / m for x in a)


def _dot(a, b):
    return sum(a[i] * b[i] for i in range(3))


def altimeter(pieces):
    """The altimeter's drums made drums and its terms (EXTRA_TERMS); its pick areas left out."""
    out = []
    EXTRA_TERMS.clear()
    for p in pieces:
        if os.path.basename(p.source) != "altimeter.ac":
            out.append(p)
            continue
        if p.name in ALTIMETER_DROP:
            continue
        if p.name not in ALTIMETER_DRUMS:
            # the face's edge lies a hair past the texture's (u -0.0004), which the atlas would take for a wrap
            p.faces = [(pts, [(min(max(u, 0.0), 1.0), min(max(v, 0.0), 1.0)) for u, v in uvs], two)
                       for pts, uvs, two in p.faces]
            out.append(p)
            if p.name == "knob":
                EXTRA_TERMS[p.name] = [{"value": GAUGE_VALUES.index("qnh_knob"), "slide": False,
                                        "centre": _box_centre([p]), "axis": (0, 0.34202, -0.93969),
                                        "in": [-492, 208], "out": [-5904, 2496]}]
            if p.name in ALTIMETER_FLAGS:
                pts = p.faces[0][0]
                normal = _unit(_cross(_sub(pts[1], pts[0]), _sub(pts[2], pts[0])))
                if _dot(normal, _sub(D.EYE, pts[0])) < 0:
                    normal = tuple(-x for x in normal)
                EXTRA_TERMS[p.name] = [{"value": GAUGE_VALUES.index(ALTIMETER_FLAGS[p.name]), "slide": True,
                                        "centre": (0.0, 0.0, 0.0), "axis": tuple(-x for x in normal),
                                        "in": [0, 1], "out": [0.03, 0]}]
            continue
        c, du, dv, cu, cv, (u0, u1) = _altimeter_frame(p)
        across, up = _unit(du), _unit(dv)
        unit_u = math.sqrt(_dot(du, du))
        pitch = math.sqrt(_dot(dv, dv)) * 0.1        # a digit is a tenth of the texture
        n = _unit(_cross(across, up))
        if _dot(n, _sub(D.EYE, c)) < 0:
            n = tuple(-x for x in n)
        orig = p.faces[0][0]
        same = _dot(_cross(_sub(orig[1], orig[0]), _sub(orig[2], orig[0])), n) > 0
        apothem = pitch / (2 * math.tan(math.pi / 10))
        axis_point = tuple(c[i] - n[i] * apothem for i in range(3))
        faces = []
        for k in range(10):
            t = math.radians(36 * k)
            nk = tuple(math.cos(t) * n[i] - math.sin(t) * up[i] for i in range(3))
            tk = tuple(math.cos(t) * up[i] + math.sin(t) * n[i] for i in range(3))
            ck = tuple(axis_point[i] + nk[i] * apothem for i in range(3))
            vk = cv + 0.1 - 0.1 * k        # FlightGear's shift of digit k: 0.1 k - 0.1
            corners = [(u0, vk - 0.05), (u1, vk - 0.05), (u1, vk + 0.05), (u0, vk + 0.05)]
            pts = [tuple(ck[i] + across[i] * (u - cu) * unit_u + tk[i] * (v - vk) / 0.1 * pitch for i in range(3))
                   for u, v in corners]
            uvs = [(u, min(max(v, 0.0), 1.0)) for u, v in corners]
            if (_dot(_cross(_sub(pts[1], pts[0]), _sub(pts[2], pts[0])), nk) > 0) != same:
                pts, uvs = pts[::-1], uvs[::-1]
            faces.append((pts, uvs, False))
        drum = F.Piece(p.chain, p.texture, p.colour, p.alpha, faces, p.source, p.model)
        value = ALTIMETER_DRUMS[p.name]
        axis = _cross(n, up)     # turning by a about it takes the face of digit a / 36 to the front
        EXTRA_TERMS[p.name] = [{"value": GAUGE_VALUES.index(value), "slide": False, "centre": axis_point,
                                "axis": axis, "in": [0, 10], "out": [0, 360]}]
        out.append(drum)
    return out


EXTRA_TERMS = {}   # gauge object -> its terms, of what FlightGear moves otherwise than by rotate and translate


def to_game(q):
    """A point of FlightGear's frame in the aircraft's."""
    s = _cache["shift"]
    return (q[1] + s[0], q[2] + s[1], -q[0] + s[2])


def axis_to_game(a):
    return (a[1], a[2], -a[0])


def _find(name):
    for root, _, files in os.walk(os.path.join(REPO, "Models")):
        if name in files:
            return os.path.join(root, name)
    return None


# ---------------------------------------------------------------- the atlas
# FlightGear's textures whose metal is a lavender grey (136,136,159), which shows purple in the game: made neutral
GREYED = {"icp_panel.png", "pedaladj.png"}


def _grey(img):
    """The bluish greys of the image, its toggles and bolts, turned to plain greys of the same lightness."""
    px = img.load()
    for y in range(img.size[1]):
        for x in range(img.size[0]):
            r, g, b, a = px[x, y]
            if b - max(r, g) >= 8 and abs(r - g) <= 12:
                v = (r * 299 + g * 587 + b * 114) // 1000
                px[x, y] = (v, v, v, a)
    return img


class Atlas:
    """Every texture and plain colour of the cockpit packed onto the pages: where each lies."""

    def __init__(self, pieces):
        from PIL import Image
        self.images, self.rects = {}, {}
        keys = []
        for p in pieces:
            key = self.key(p)
            if key not in keys:
                keys.append(key)
        for key in keys:
            if key[0] == "tex":
                img = Image.open(key[1]).convert("RGBA")
                if os.path.basename(key[1]) in GREYED:
                    img = _grey(img)
            else:
                img = Image.new("RGBA", (8, 8), tuple(int(c * 255) for c in key[1]) + (255,))
            self.images[key] = img
        # shelves, tallest first
        order = sorted(keys, key=lambda k: (-self.images[k].size[1], -self.images[k].size[0]))
        page, x, y, shelf = 0, 0, 0, 0
        for key in order:
            w, h = (s + 2 * PAD for s in self.images[key].size)
            if x + w > PAGE:
                x, y, shelf = 0, y + shelf, 0
            if y + h > PAGE:
                page, x, y, shelf = page + 1, 0, 0, 0
            if page >= len(PAGES):
                raise RuntimeError("the cockpit's textures do not fit on %d pages" % len(PAGES))
            self.rects[key] = (page, x + PAD, y + PAD) + self.images[key].size
            x += w
            shelf = max(shelf, h)

    @staticmethod
    def key(piece):
        if piece.texture:
            return ("tex", piece.texture)
        return ("rgb", tuple(round(c, 3) for c in piece.colour))

    def paint(self):
        """The pages, their edges grown into the padding so that the mipmaps do not bleed."""
        from PIL import Image
        pages = [Image.new("RGBA", (PAGE, PAGE), (40, 40, 40, 255)) for _ in PAGES]
        for key, (page, x, y, w, h) in self.rects.items():
            img = self.images[key]
            for dx, dy in ((-PAD, 0), (PAD, 0), (0, -PAD), (0, PAD), (-PAD, -PAD), (PAD, PAD), (-PAD, PAD), (PAD, -PAD)):
                pages[page].paste(img, (x + dx, y + dy))
            pages[page].paste(img, (x, y))
        return pages

    def uv(self, piece, uvs):
        """The page and the atlas' coordinates of one face's own. A face that wraps is moved into one tile."""
        page, x, y, w, h = self.rects[self.key(piece)]
        if not piece.texture:
            return page, [((x + w / 2) / PAGE, 1 - (y + h / 2) / PAGE)] * len(uvs)
        shift_u = math.floor(min(u for u, _ in uvs) + 1e-4)
        shift_v = math.floor(min(v for _, v in uvs) + 1e-4)
        out = []
        for u, v in uvs:
            u, v = min(max(u - shift_u, 0.0), 1.0), min(max(v - shift_v, 0.0), 1.0)
            out.append(((x + u * w) / PAGE, 1 - (y + (1 - v) * h) / PAGE))
        return page, out


def textures(atlas):
    """Writes the pages and their materials."""
    import gen_f16_assets as A
    import gen_f16_model as G
    from PIL import Image
    for i, img in enumerate(atlas.paint()):
        r, g, b, _ = img.split()
        rough = img.convert("L").point(lambda v: 200)
        bcr = A.save_texture("F16C_Pit%d_BCR" % i, Image.merge("RGBA", (r, g, b, rough)), TEXTURE_IDS[i],
                             A.COLOUR_MAP)
        rel = "%s/Data/%s.emat" % (D.FOLDER, PAGES[i])
        G.write(rel, 'MatPBRBasic {\n BCRMap "%s"\n}\n' % bcr)
        G.write(rel + ".meta", A.plain_meta(G.guid(0xE847 + i), rel, "EMATResourceClass"))


def materials():
    """Blender materials of the pages, for the previews."""
    import bpy
    import gen_f16_model as G
    out = {}
    for i, name in enumerate(PAGES):
        mat = bpy.data.materials.new(name)
        mat.use_nodes = True
        bsdf = mat.node_tree.nodes["Principled BSDF"]
        node = mat.node_tree.nodes.new("ShaderNodeTexImage")
        node.image = bpy.data.images.load(os.fspath(G.f16_path(os.path.join(D.FOLDER, "Data", "F16C_Pit%d_BCR.png" % i))))
        node.image.alpha_mode = "CHANNEL_PACKED"
        mat.node_tree.links.new(node.outputs["Color"], bsdf.inputs["Base Color"])
        bsdf.inputs["Roughness"].default_value = 0.8
        out[name] = mat
    return out


def add(mesh, atlas, piece, origin=(0.0, 0.0, 0.0)):
    """One piece's faces into a mesh of gen_f16_model, less origin. Faces FlightGear draws from both sides twice."""
    import gen_f16_model as G
    from mathutils import Vector
    o = Vector(origin)
    glass = piece.alpha < 0.6
    for pts, uvs, two in piece.faces:
        page, coords = atlas.uv(piece, uvs)
        points = [Vector(q) - o for q in pts]
        # the turn into the aircraft's frame is a mirror: the winding turns
        points, coords = points[::-1], coords[::-1]
        if glass:
            mesh.face(points, G.GLASS, [(0.5, 0.5)] * len(points), False)
            continue
        mesh.face(points, PAGES[page], coords, False)
        if two:
            mesh.face(points[::-1], PAGES[page], coords[::-1], False)


# ---------------------------------------------------------------- the switches
MOVES_TURN = ("knob", "rotate")
# whose FlightGear values already run as the game's states do, though not clockwise: trim (nose up, right) and the
# endless heading and course knobs
KEEP_ORDER = ("ROLL", "PITCH", "YAW", "EHSI_HDG", "EHSI_CRS")
MOVES_SLIDE = ("translate", "slider")
SWITCH_PREFIX = "{6C2F1A7E9B4E%04X}"
SWITCH_FOLDER = D.FOLDER + "/Switches"
SWITCH_PREFABS = D.PART_PREFABS + "/Switches"
# what is kept from the controls' own throttle and stick until those are FlightGear's too
OWN_PLACE = ("throttle.ac", "F-16-FS.ac")


def switch_name(sid):
    return "F16C_SW_" + "".join(ch if ch.isalnum() else "_" for ch in sid)


def switch_guid(number, what):
    return SWITCH_PREFIX % (number * 0x40 + what)


def _box_centre(pieces):
    pts = [q for p in pieces for f in p.faces for q in f[0]]
    return tuple((min(q[i] for q in pts) + max(q[i] for q in pts)) / 2 for i in range(3))


def _values(anim, count):
    span = anim.span()
    if span:
        lo, hi = span[0], span[1]
    elif anim.table():
        lo, hi = anim.table()[0][0], anim.table()[-1][0]
    elif anim.node.find("min") is not None and anim.node.find("max") is not None:
        lo, hi = anim._num("min"), anim._num("max")
    else:
        lo, hi = 0.0, float(max(count - 1, 1))
    if count <= 1:
        return [lo]
    return [lo + (hi - lo) * i / (count - 1) for i in range(count)]


def _sub(a, b):
    return tuple(a[i] - b[i] for i in range(3))


def _add(a, b):
    return tuple(a[i] + b[i] for i in range(3))


def _cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def _moves(entry):
    return max(entry["turns"]) - min(entry["turns"]) > 0.5 or max(entry["slides"]) - min(entry["slides"]) > 1e-4


def _picks(anims, chain):
    """{property: (pressed value, released value) or "toggle"} of the picks on these objects."""
    out = {}
    for a in anims:
        if a.kind != "pick" or not set(a.objects) & chain:
            continue
        for act in a.node.findall("action"):
            up = {}
            mod = act.find("mod-up")
            if mod is not None:
                for b in mod.findall("binding"):
                    if (b.findtext("command") or "").strip() == "property-assign":
                        up[(b.findtext("property") or "").strip()] = b.findtext("value")
            for b in act.findall("binding"):
                cmd, prop = (b.findtext("command") or "").strip(), (b.findtext("property") or "").strip()
                if cmd == "property-toggle":
                    out.setdefault(prop, "toggle")
                elif cmd == "property-assign" and prop in up:
                    try:
                        out.setdefault(prop, (float(b.findtext("value")), float(up[prop])))
                    except (TypeError, ValueError):
                        pass
    return out


def _from_fg(entry, obj, own, anims, count, kind):
    """The movement of a switch from FlightGear: the animation of its objects and the values its bindings give the
    property: pressed and let go for a button, 0 and 1 for a toggle, min..max for a lever or knob."""
    chain = set()
    for p in own:
        chain |= set(p.chain)
    model = own[0].model
    picks = _picks(anims, chain)
    found = [a for a in anims if a.kind in MOVES_TURN + MOVES_SLIDE and a.model == model and a.axis() is not None
             and (obj in a.objects or set(a.objects) & chain)]
    # its own object first, then those its pick sets
    found.sort(key=lambda a: (obj not in a.objects, a.property not in picks))
    for anim in found:
        bound = picks.get(anim.property)
        if isinstance(bound, tuple):
            values = [bound[1], bound[0]] + [bound[0]] * (count - 2)
            how = "pressed %g" % bound[0]
        elif bound == "toggle" and count == 2:
            values, how = [0.0, 1.0], "toggle"
        else:
            values, how = _values(anim, count), "span"
        centre = anim.centre()
        entry["pivot"] = to_game(centre) if centre is not None else entry["centre"]
        entry["axis"] = axis_to_game(anim.axis())
        if anim.kind in MOVES_TURN:
            # the turn into the aircraft's frame is a mirror: the turns go the other way
            entry["turns"] = [-anim.amount(v) for v in values]
            entry["slides"] = [0.0] * count
        else:
            entry["turns"] = [0.0] * count
            entry["slides"] = [anim.amount(v) for v in values]
        entry["from"] = "%s %s %s" % (anim.kind, anim.property, how)
        if _moves(entry):
            return
    for key in ("pivot", "axis", "turns", "slides", "from"):
        entry.pop(key, None)


def _turn(v, axis, degrees):
    """v turned about axis (Rodrigues), as ISA_FC_Switches.Pose turns the model."""
    a = math.radians(degrees)
    c, s = math.cos(a), math.sin(a)
    k = axis
    d = sum(k[i] * v[i] for i in range(3))
    x = _cross(k, v)
    return tuple(v[i] * c + x[i] * s + k[i] * d * (1 - c) for i in range(3))


def _backward(entry, c):
    """Whether the states go anticlockwise as seen from the pilot (a knob), or down or back (a lever)."""
    n = math.sqrt(sum(a * a for a in entry["axis"])) or 1.0
    axis = tuple(a / n for a in entry["axis"])
    first, last = 0, len(entry["turns"]) - 1
    if c["kind"] == 1:
        # a positive turn about an axis toward the eye is clockwise in the game's frame
        toward = sum(axis[i] * (D.EYE[i] - entry["pivot"][i]) for i in range(3))
        return (entry["turns"][last] - entry["turns"][first]) * toward < 0
    arm = _sub(entry["centre"], entry["pivot"])
    a = _add(_turn(arm, axis, entry["turns"][first]), tuple(x * entry["slides"][first] for x in axis))
    b = _add(_turn(arm, axis, entry["turns"][last]), tuple(x * entry["slides"][last] for x in axis))
    moved = _sub(b, a)
    return sum(moved[i] * c["on"][i] for i in range(3)) < 0


def switches():
    """Our id -> what of the FlightGear cockpit it is: {"pieces", "centre", and when it moves "pivot", "axis",
    "turns" (degrees by state, about the axis), "slides" (metres by state, along it), "from" (the FlightGear
    animation, or the switch whose it copies)}. Cached."""
    if "switches" in _cache:
        return _cache["switches"]
    import f16_controls as K
    import f16_fg_map as M
    pieces, anims = load()
    controls = {c["id"]: c for c in K.CONTROLS}
    # each piece to the switch object nearest it in its chain
    wanted = {(src, obj): sid for sid, (src, obj, *_) in M.SWITCHES.items()}
    owners = {}
    for p in pieces:
        src = os.path.basename(p.source)
        for name in reversed(p.chain):
            name = M.COMPANIONS.get((src, name), name)
            if (src, name) in wanted:
                owners.setdefault((src, name), []).append(p)
                break
    out = {}
    for sid, (src, obj, *how) in M.SWITCHES.items():
        own = owners.get((src, obj), [])
        if not own:
            raise ValueError("no faces for %s (%s %s)" % (sid, src, obj))
        entry = {"pieces": own, "centre": _box_centre(own), "static": bool(how), "source": src}
        if not how:
            _from_fg(entry, obj, own, anims, max(2, controls[sid]["positions"]), controls[sid]["kind"])
        out[sid] = entry
    # those FlightGear leaves still move as the nearest of the same make on the same panel that it moves
    for sid, entry in out.items():
        if entry["static"] or "axis" in entry:
            continue
        c = controls[sid]
        like = [(sum(d * d for d in _sub(o["centre"], entry["centre"])), k) for k, o in out.items()
                if "axis" in o and o.get("from", "").split()[0] != "like" and o["source"] == entry["source"]
                and controls[k]["kind"] == c["kind"]]
        count = max(2, c["positions"])
        if sid in M.LIKE:
            like = [(0, M.LIKE[sid])]
        if like:
            k = min(like)[1]
            o = out[k]
            entry["pivot"] = _add(entry["centre"], _sub(o["pivot"], o["centre"]))
            entry["axis"] = o["axis"]
            pick = lambda seq: [seq[min(i, len(seq) - 1)] for i in range(count)]
            entry["turns"], entry["slides"] = pick(o["turns"]), pick(o["slides"])
            if count == 3 and len(o["turns"]) == 2:
                # a three place switch like a two place one: the middle half way
                entry["turns"] = [o["turns"][0], (o["turns"][0] + o["turns"][1]) / 2, o["turns"][1]]
                entry["slides"] = [o["slides"][0], (o["slides"][0] + o["slides"][1]) / 2, o["slides"][1]]
            entry["from"] = "like " + k
            continue
        up, on = c["up"], c["on"]
        entry["pivot"] = entry["centre"]
        if c["kind"] == 2:
            entry["axis"] = tuple(-u for u in up)
            entry["turns"], entry["slides"] = [0.0] * count, [0.0] + [0.002] * (count - 1)
        elif c["kind"] == 1:
            entry["axis"] = up
            entry["turns"], entry["slides"] = [(i - (count - 1) / 2) * 30 for i in range(count)], [0.0] * count
        else:
            entry["axis"] = _cross(up, on)
            entry["turns"] = [(i / (count - 1) - 0.5) * 52 for i in range(count)]
            entry["slides"] = [0.0] * count
        entry["from"] = "made"
    # a higher state is a lever further up (or forward), a knob further clockwise, whichever way FlightGear counts
    for sid, entry in out.items():
        c = controls[sid]
        if ("axis" in entry and (c["kind"] == 1 or c["kind"] == 0 and c["positions"] > 2)
                and sid not in KEEP_ORDER and _backward(entry, c)):
            for key in ("turns", "slides"):
                entry[key] = entry[key][::-1]
            entry["from"] += " (reversed)"
    # a button goes in a little, however far the FlightGear property that moves it reaches
    for sid, entry in out.items():
        if "slides" in entry and controls[sid]["kind"] == 2:
            deepest = max(entry["slides"], key=abs)
            if 0 < abs(deepest) < 0.0015:
                entry["slides"] = [v * 0.0015 / abs(deepest) for v in entry["slides"]]
    # Keep the original switch id and pivot. Pull the standby indicator knob to cage it.
    cage = out["DED_BRT"]
    cage.update(pivot=cage["centre"], axis=(0.0, 0.25882, -0.96593), turns=[0.0, 0.0], slides=[0.0, 0.004])
    _cache["switches"] = out
    return out


def switch_meta(number, name, used):
    """The xob.meta of one switch's FBX and its prefab, with ids of their own."""
    import gen_f16_model as G
    rel = "%s/%s.xob" % (SWITCH_FOLDER, name)
    out = ["MetaFileClass {", ' Name "%s%s"' % (switch_guid(number, 0x01), rel), " Configurations {",
           "  FBXResourceClass PC {", "   MaterialAssigns {"]
    for i, material in enumerate(used):
        n = G.MATERIALS.index(material)
        out += ['    MaterialAssignClass "%s" {' % switch_guid(number, 0x10 + i), '     SourceMaterial "%s"' % material,
                '     AssignedMaterial "%s%s/Data/%s.emat"' % (G.guid(0xE840 + n), D.FOLDER, material), "    }"]
    out += ["   }", "   MeshParams {", "    MeshParam Body {", "    }", "   }"]
    for i, (platform, config) in enumerate(zip(G.PLATFORMS, G.MESH_COMMON)):
        if i > 0:
            out.append("  FBXResourceClass %s : PC {" % platform)
        out += ['   Common TXOCommonClass "%s" : "{%s}Configs/System/ResourceTypes/%s/MeshObjectCommon.conf" {' % (
            switch_guid(number, 0x20 + i), config, platform), "   }", "  }"]
    G.write(rel + ".meta", "\n".join(out + [" }", "}", ""]))
    prefab = "%s/ISA_FC_%s.et" % (SWITCH_PREFABS, name)
    G.write(prefab, "\n".join([
        "GenericEntity {", ' ID "%s"' % switch_guid(number, 0x30)[1:-1], " components {",
        '  MeshObject "%s" {' % switch_guid(number, 0x31), '   Object "%s%s"' % (switch_guid(number, 0x01), rel), "  }",
        '  Hierarchy "%s" {' % switch_guid(number, 0x32), "  }", " }", "}", ""]))
    meta = ["MetaFileClass {", ' Name "%s%s"' % (switch_guid(number, 0x02), prefab), " Configurations {"]
    for platform in G.PLATFORMS:
        meta += ["  EntityTemplateResourceClass %s%s {" % (platform, "" if platform == "PC" else " : PC"), "  }"]
    G.write(prefab + ".meta", "\n".join(meta + [" }", "}", ""]))


def switch_prefab(number, sid):
    return "%s%s/ISA_FC_%s.et" % (switch_guid(number, 0x02), SWITCH_PREFABS, switch_name(sid))


# ---------------------------------------------------------------- the instruments: FlightGear's own needles and dials
# Each moves as FlightGear moves it (its rotate and translate animations), driven by what the game reads, by
# ISA_FC_Gauges. The order of the values is that of ISA_FC_EGauge
GAUGE_VALUES = ("kias", "mach", "rpm", "ftit", "noz", "fuel_fr", "fuel_al", "fuel_10", "fuel_100", "fuel_1000",
                "fuel_10000", "fuel_100000", "flow_100", "flow_1000", "flow_10000", "roll", "pitch", "heading",
                "alt", "alt_100", "alt_1000", "alt_10000", "alt_neg", "alt_below1000", "alt_below10000",
                "qnh_001", "qnh_01", "qnh_1", "qnh_10", "qnh_knob", "standby_roll", "standby_pitch")
# FlightGear's property -> (value, its lowest and highest)
GAUGE_PROPERTIES = {
    "instrumentation/airspeed-indicator/indicated-speed-kt": ("kias", 0, 800),
    "velocities/mach": ("mach", 0, 2.6),
    "engines/engine[0]/n2": ("rpm", 0, 110),
    "engines/engine[0]/ftit-degc": ("ftit", 0, 1200),
    "engines/engine[0]/nozzle-pos-norm-lag": ("noz", 0, 1),
    "f16/fuel/hand-fwd-lag": ("fuel_fr", 0, 5000),
    "f16/fuel/hand-aft-lag": ("fuel_al", 0, 5000),
    "consumables/fuel/total-fuel-lbs-1": ("fuel_10", 0, 10),
    "consumables/fuel/total-fuel-lbs-10": ("fuel_100", 0, 100),
    "consumables/fuel/total-fuel-lbs-100": ("fuel_1000", 0, 1000),
    "consumables/fuel/total-fuel-lbs-1000": ("fuel_10000", 0, 10000),
    "consumables/fuel/total-fuel-lbs-10000": ("fuel_100000", 0, 100000),
    "f16/cockpit/fuel-flow-digit-3": ("flow_100", 0, 10),
    "f16/cockpit/fuel-flow-digit-4": ("flow_1000", 0, 10),
    "f16/cockpit/fuel-flow-digit-5": ("flow_10000", 0, 10),
    "orientation/roll-deg": ("roll", -180, 180),
    "instrumentation/attitude-indicator[2]/indicated-roll-deg": ("standby_roll", -180, 180),
    "instrumentation/attitude-indicator[2]/indicated-pitch-deg": ("standby_pitch", -90, 90),
    "orientation/pitch-deg": ("pitch", -90, 90),
    "instrumentation/magnetic-compass/indicated-heading-deg": ("heading", 0, 360),
    "instrumentation/altimeter/indicated-altitude-ft": ("alt", 0, 1000),    # the feet modulo 1000
}
# (model, objects) of each that moves; an object stands for the pieces in it
GAUGES = [("asi.ac", ["ASI_face"]), ("asi.ac", ["ASI_mach-scale"]),
          ("engine.ac", ["RPM_needle"]), ("engine.ac", ["FTIT_needle"]), ("engine.ac", ["NOZ_POS_needle"]),
          ("panels_mlu_right-aux-console.ac", ["FUEL_FR_needle_grp"]),
          ("panels_mlu_right-aux-console.ac", ["FUEL_AL_needle_grp"])] + [
          ("panels_mlu_right-aux-console.ac", ["FUEL_drum%d" % i]) for i in range(1, 6)] + [
          ("fuelflow.ac", ["drum%d" % i]) for i in range(1, 4)] + [
          ("adi.ac", ["ADI_sphere"]), ("adi.ac", ["ADI_bank-index"]), ("mag-compass.ac", ["ring"]),
          ("altimeter.ac", ["needle"])] + [
          ("altimeter.ac", [n]) for n in ("drum-1", "drum-2", "drum-3", "negativ-flag", "below-1000-flag",
                                         "below-10000-flag", "drum-inhg-1", "drum-inhg-2", "drum-inhg-3",
                                         "drum-inhg-4", "knob")] + [
          ("stdby-adi.ac", ["drum"]), ("stdby-adi.ac", ["bkg", "bank-index"])]
# what FlightGear shows only with no power or with a navigation source, which the game has not: left out
GAUGE_HIDDEN = [("adi.ac", n) for n in ("ADI_pitch-strg-bar", "ADI_yaw-steering-bar", "ADI_glide-slope-index",
                                        "ADI_gs-flag", "ADI_loc-flag", "ADI_off-flag", "ADI_aux-flag")] + [
               ("asi.ac", "ASI_safe-speed-bug")]
GAUGE_FIRST = 0x300    # their ids follow the switches' (switch_guid)
GAUGE_FOLDER = SWITCH_FOLDER
GAUGE_PREFABS = SWITCH_PREFABS


def gauge_name(model, objects):
    if model == "stdby-adi.ac":
        return "F16C_G_StandbyDrum" if objects[0] == "drum" else "F16C_G_StandbyBank"
    return "F16C_G_" + "".join(ch if ch.isalnum() else "_" for ch in objects[0])


def gauges():
    """[{"name", "pieces", "pivot", "terms": [{"value", "centre", "axis", "slide", "in", "out"}]}] of the moving
    instruments, in the aircraft's frame. The terms in FlightGear's order: the first the outermost."""
    pieces, anims = load()
    out = []
    for model, objects in GAUGES:
        own = [p for p in pieces if os.path.basename(p.source) == model and set(p.chain) & set(objects)]
        if not own:
            raise ValueError("no pieces for the instrument %s" % objects)
        box = _box_centre(own)
        if objects[0] in EXTRA_TERMS:
            out.append({"name": gauge_name(model, objects), "pieces": own, "pivot": box,
                        "terms": [dict(t, centre=t["centre"] if not t["slide"] else box) for t in
                                  EXTRA_TERMS[objects[0]]]})
            continue
        terms = []
        for a in anims:
            if a.kind not in ("rotate", "translate") or a.model != own[0].model or not set(a.objects) & set(objects):
                continue
            if a.property not in GAUGE_PROPERTIES:
                continue
            value, lo, hi = GAUGE_PROPERTIES[a.property]
            table = a.table()
            ins = [lo] + [x for x, _ in table if lo < x < hi] + [hi] if table else [lo, hi]
            if not table and value in ("roll", "pitch", "standby_roll", "standby_pitch"):
                ins = [lo, 0.0, hi]
            outs = []
            for v in ins:
                amount = a.amount(v)
                if a.kind == "rotate":
                    if a.node.find("min-deg") is not None:
                        amount = max(amount, a._num("min-deg"))
                    if a.node.find("max-deg") is not None:
                        amount = min(amount, a._num("max-deg"))
                    amount = -amount           # the turn into the aircraft's frame is a mirror
                outs.append(round(amount, 5))
            # with no centre FlightGear turns it about its model's origin
            centre = a.centre()
            if centre is None:
                centre = F._apply(a.matrix, (0.0, 0.0, 0.0))
            terms.append({"value": GAUGE_VALUES.index(value), "slide": a.kind == "translate",
                          "centre": to_game(centre),
                          "axis": axis_to_game(a.axis()), "in": [round(v, 5) for v in ins], "out": outs})
        if not terms:
            raise ValueError("no animation for the instrument %s" % objects)
        # The background and its bank pointer have the same rotation. Apply it once to their shared mesh.
        if model == "stdby-adi.ac" and len(objects) > 1:
            assert len(terms) == 2 and terms[0] == terms[1]
            terms = terms[:1]
        out.append({"name": gauge_name(model, objects), "pieces": own, "pivot": box, "terms": terms})
    return out


def gauge_meta(index, name, used):
    """The xob.meta and prefab of one instrument's FBX: a switch's, with ids after theirs."""
    switch_meta(GAUGE_FIRST + index, name, used)


def gauge_prefab(index, name):
    return "%s%s/ISA_FC_%s.et" % (switch_guid(GAUGE_FIRST + index, 0x02), GAUGE_PREFABS, name)


# ---------------------------------------------------------------- the live screens on FlightGear's displays
# cell of the screens' render target -> how it lies on the FlightGear cockpit:
#   ("quad", [(source, object), ...])        the rectangle round those objects, in their plane
#   ("disc", [(source, object), ...], share)  the circle in that rectangle, its radius by share of the half width
# and the FlightGear objects it stands for, which are left out (needles, drums and flags the game draws itself)
SCREENS = {
    "mfd_left": (("quad", [("mfd.ac", "MFDimage1")]), []),
    "mfd_right": (("quad", [("mfd-r.ac", "MFDimage2")]), []),
    "ded": (("quad", [("ded.ac", "poly.003")]), []),
    "pfld": (("quad", [("pfd.ac", "PFDscreen")]), []),
    "ehsi": (("quad", [("EHSI.ac", "EHSI-Display")]), []),
    "rwr": (("disc", [("rwr.ac", "bkg")], 0.9), []),
    # FlightGear's airspeed indicator moves itself (GAUGES): its outline only places the altimeter, which it lacks
    "kias": (("disc", [("asi.ac", "ASI_bkg")], 1.0), []),
    "caution": (("lens", [("panels_mlu_right-aux-console.ac", "CAUTION_PANEL_0")]), []),
    # the lamps and keys: laid on FlightGear's own lens, square with its legend (its texture's axes), so that its own
    # lettering shows through; the game draws only the light of what is lit
    "key_handoff": (("lens", [("US_threat_warning_prime.ac", "handoff")]), []),
    "key_launch": (("lens", [("US_threat_warning_prime.ac", "launch")]), []),
    "key_priority": (("lens", [("US_threat_warning_prime.ac", "pri")]), []),
    "key_unknown": (("lens", [("US_threat_warning_prime.ac", "unk")]), []),
    "key_systest": (("lens", [("US_threat_warning_prime.ac", "test")]), []),
    "key_tgtsep": (("lens", [("US_threat_warning_prime.ac", "sep")]), []),
    "lamp_caution": (("lens", [("eyebrow_left.ac", "master_caution")]), []),
    "lamp_tffail": (("lens", [("eyebrow_left.ac", "tf_fail")]), []),
    "lamp_ecm": (("lens", [("misc.ac", "ecm-enbl")]), []),
    "lamp_stripes": (("lens", [("eyebrow_left.ac", "none")]), []),
    # two lamps in one cell, the upper (higher in the texture) drawn in its top half
    "lamp_fire": (("lens", [("eyebrow_right.ac", "eng_fire"), ("eyebrow_right.ac", "engine")]), []),
    "lamp_hyd": (("lens", [("eyebrow_right.ac", "hyd_oil_press")]), []),
    "lamp_flcs": (("lens", [("eyebrow_right.ac", "flcs"), ("eyebrow_right.ac", "dbu_on")]), []),
    "lamp_config": (("lens", [("eyebrow_right.ac", "to_ldg_config")]), []),
    "lamp_canopy": (("lens", [("eyebrow_right.ac", "canopy"), ("eyebrow_right.ac", "unused")]), []),
    # the AoA indexer and the AR status / NWS indicator either side of the HUD: FlightGear's are painted lit
    "aoa_index": (("lens", [("cockpit.ac", n) for n in ("down", "steady", "up")]), []),
    "ar_nws": (("lens", [("cockpit.ac", n) for n in ("rdy", "ar_nws", "disc")]), []),
}
RAISE = {}   # [m] up the lens: none, the lamps lie on FlightGear's own lenses
# the CMDS panel's display windows, painted lit on FlightGear's panel: each laid on its own window.
# (a0, b0, a1, b1) on the panel's texture, from its top left; (x, y, wide, high) in the 192 x 64 cell "cmds"
CMDS_LENS = [("panels_mlu_left-aux-console.ac", "EW_RIGHT_50_1")]
CMDS_WINDOWS = (((0.273, 0.046, 0.386, 0.125), (0, 0, 44, 20)),       # NO GO
                ((0.4045, 0.046, 0.4757, 0.125), (44, 0, 28, 20)),    # GO
                ((0.565, 0.046, 0.849, 0.125), (72, 0, 110, 20)),     # DISPENSE RDY
                ((0.263, 0.176, 0.833, 0.256), (0, 24, 192, 18)))     # O1 O2 CH FL
WHEEL_LAMPS = [("panels_mlu_left-aux-console.ac", n) for n in ("GEAR-nose", "GEAR-left", "GEAR-right")]
LIFT = 0.0008       # [m] the screens stand this far out of what they lie on


def _object_points(pieces, keys):
    keys = set(keys)
    return [(q, f) for p in pieces if (os.path.basename(p.source), p.name) in keys for f in p.faces for q in f[0]]


# screens whose own faces are no plane (the fuel flow's drums): the plane is that of the largest face of these
PLANES = {"flow": [("fuelflow.ac", "housing")]}


def _frame(pts_faces, eye, plane=None):
    """(centre, right, up, normal, half wide, half high) of the rectangle round some faces, in the plane of the
    largest of them (or of plane's), its normal toward the eye."""
    faces = {id(f): f for _, f in (plane or pts_faces)}.values()
    best, normal = 0.0, (0.0, 0.0, 1.0)
    for f in faces:
        pts = f[0]
        n = [0.0, 0.0, 0.0]
        for i, a in enumerate(pts):
            b = pts[(i + 1) % len(pts)]
            n[0] += (a[1] - b[1]) * (a[2] + b[2])
            n[1] += (a[2] - b[2]) * (a[0] + b[0])
            n[2] += (a[0] - b[0]) * (a[1] + b[1])
        size = math.sqrt(sum(c * c for c in n))
        if size > best:
            best, normal = size, tuple(c / size for c in n)
    pts = [q for q, _ in pts_faces]
    mid = tuple(sum(q[i] for q in pts) / len(pts) for i in range(3))
    if sum(normal[i] * (eye[i] - mid[i]) for i in range(3)) < 0:
        normal = tuple(-c for c in normal)
    across = (1.0, 0.0, 0.0)
    d = sum(across[i] * normal[i] for i in range(3))
    right = tuple(across[i] - d * normal[i] for i in range(3))
    size = math.sqrt(sum(c * c for c in right))
    right = tuple(c / size for c in right)
    up = _cross(normal, right)
    if up[1] < 0:
        up = tuple(-c for c in up)
    us = [sum((q[i] - mid[i]) * right[i] for i in range(3)) for q in pts]
    vs = [sum((q[i] - mid[i]) * up[i] for i in range(3)) for q in pts]
    ns = [sum((q[i] - mid[i]) * normal[i] for i in range(3)) for q in pts]
    cu, cv = (min(us) + max(us)) / 2, (min(vs) + max(vs)) / 2
    centre = tuple(mid[i] + right[i] * cu + up[i] * cv + normal[i] * max(ns) for i in range(3))
    return centre, right, up, normal, (max(us) - min(us)) / 2, (max(vs) - min(vs)) / 2


def _lens(keys, eye):
    """(centre, right, up, normal, half wide, half high) of the rectangle round some textured faces, square with their
    texture: right the way its u grows, up the way its v grows; the normal toward the eye."""
    pieces = _cache["all"]
    faces = [f for p in pieces if (os.path.basename(p.source), p.name) in set(keys) for f in p.faces]
    gu, gv = [0.0] * 3, [0.0] * 3
    for pts, uvs, *_ in faces:
        for k in range(1, len(pts) - 1):
            a, b, c = pts[0], pts[k], pts[k + 1]
            e1 = [b[i] - a[i] for i in range(3)]
            e2 = [c[i] - a[i] for i in range(3)]
            du1, dv1 = uvs[k][0] - uvs[0][0], uvs[k][1] - uvs[0][1]
            du2, dv2 = uvs[k + 1][0] - uvs[0][0], uvs[k + 1][1] - uvs[0][1]
            det = du1 * dv2 - du2 * dv1
            if abs(det) < 1e-12:
                continue
            for i in range(3):
                gu[i] += (e1[i] * dv2 - e2[i] * dv1) / det * abs(det)
                gv[i] += (e2[i] * du1 - e1[i] * du2) / det * abs(det)

    def unit(v):
        size = math.sqrt(sum(c * c for c in v))
        return tuple(c / size for c in v)
    right = unit(gu)
    normal = unit(_cross(right, unit(gv)))
    pts = [q for f in faces for q in f[0]]
    mid = tuple(sum(q[i] for q in pts) / len(pts) for i in range(3))
    if sum(normal[i] * (eye[i] - mid[i]) for i in range(3)) < 0:
        normal = tuple(-c for c in normal)
    up = _cross(normal, right)
    if sum(up[i] * gv[i] for i in range(3)) < 0:
        up = tuple(-c for c in up)
    us = [sum((q[i] - mid[i]) * right[i] for i in range(3)) for q in pts]
    vs = [sum((q[i] - mid[i]) * up[i] for i in range(3)) for q in pts]
    ns = [sum((q[i] - mid[i]) * normal[i] for i in range(3)) for q in pts]
    cu, cv = (min(us) + max(us)) / 2, (min(vs) + max(vs)) / 2
    centre = tuple(mid[i] + right[i] * cu + up[i] * cv + normal[i] * (max(ns) + LIFT) for i in range(3))
    return centre, right, up, normal, (max(us) - min(us)) / 2, (max(vs) - min(vs)) / 2


def _over(c, r, u, n, hw, hh, round_, hidden, reach=0.03):
    """The centre brought out over whatever of the cockpit lies within the screen's outline, a little in from its
    edge: FlightGear sometimes draws a picture of the instrument in front of it."""
    pieces, _ = load()
    top = 0.0
    for p in pieces:
        if p.alpha < 0.6 or (os.path.basename(p.source), p.name) in hidden:
            continue
        for f in p.faces:
            for q in f[0]:
                d = [q[i] - c[i] for i in range(3)]
                a = sum(d[i] * r[i] for i in range(3)) / max(hw, 1e-6)
                b = sum(d[i] * u[i] for i in range(3)) / max(hh, 1e-6)
                inside = (a * a + b * b < 0.8 * 0.8) if round_ else (abs(a) < 0.85 and abs(b) < 0.85)
                if inside:
                    h = sum(d[i] * n[i] for i in range(3))
                    if top < h < reach:
                        top = h
    return tuple(c[i] + n[i] * (top + LIFT) for i in range(3))


def screen_faces(eye):
    """[(cell, points, shares)] of the faces the live screens are drawn on, and the FlightGear objects they hide."""
    load()
    pieces = _cache["all"]
    out, hidden = [], set()
    square = ((0, 0), (1, 0), (1, 1), (0, 1))
    for _, hide in SCREENS.values():
        hidden.update(hide)
    hidden.update(GAUGE_HIDDEN)
    for cell, ((shape, keys, *share), hide) in SCREENS.items():
        found = _object_points(pieces, keys)
        if not found:
            raise ValueError("no faces for the screen %s" % cell)
        if shape == "lens":
            c, r, u, n, hw, hh = _lens(keys, eye)
            # the seated eye is lower than FlightGear's: the glare shield hides the lower third of the indexers.
            # They are drawn higher up their posts, all above it
            c = tuple(c[i] + u[i] * RAISE.get(cell, 0.0) for i in range(3))
            # read from the eye, right and up turn the way a page does: a lens whose texture is laid mirrored
            # (FlightGear's caution panel) would show its words backward
            # (the game's frame is left handed: right x up points away from the eye on a readable face)
            if sum(_cross(r, u)[i] * (eye[i] - c[i]) for i in range(3)) > 0:
                r = tuple(-x for x in r)
                print("lens %s mirrored: turned" % cell)
            pts = [tuple(c[i] + r[i] * (2 * a - 1) * hw + u[i] * (1 - 2 * b) * hh for i in range(3)) for a, b in square]
            out.append((cell, pts, square))
            continue
        c, r, u, n, hw, hh = _frame(found, eye, _object_points(pieces, PLANES[cell]) if cell in PLANES else None)
        c = _over(c, r, u, n, hw, hh, shape == "disc", hidden)
        if shape == "quad":
            pts = [tuple(c[i] + r[i] * (2 * a - 1) * hw + u[i] * (1 - 2 * b) * hh for i in range(3)) for a, b in square]
            out.append((cell, pts, square))
        else:
            radius = min(hw, hh) * share[0]
            turn = [2 * math.pi * k / 28 for k in range(28)]
            pts = [tuple(c[i] + r[i] * math.cos(a) * radius + u[i] * math.sin(a) * radius for i in range(3)) for a in turn]
            out.append((cell, pts, [(0.5 + math.cos(a) * 0.5, 0.5 - math.sin(a) * 0.5) for a in turn]))
    c, r, u, n, hw, hh = _lens(CMDS_LENS, eye)
    turned = sum(_cross(r, u)[i] * (eye[i] - c[i]) for i in range(3)) > 0
    for (a0, b0, a1, b1), (x, y, w, h) in CMDS_WINDOWS:
        corners = ((a0, b0), (a1, b0), (a1, b1), (a0, b1))
        pts = [tuple(c[i] + r[i] * (2 * a - 1) * hw + u[i] * (1 - 2 * b) * hh for i in range(3)) for a, b in corners]
        left, right = x / 192.0, (x + w) / 192.0
        if turned:
            left, right = right, left
        top, bottom = y / 64.0, (y + h) / 64.0
        out.append(("cmds", pts, ((left, top), (right, top), (right, bottom), (left, bottom))))
    # the airspeed indicator is FlightGear's own, moved by ISA_FC_Gauges, and so is the altimeter (FGData's)
    kias = next(o for o in out if o[0] == "kias")
    out.remove(kias)
    for key in WHEEL_LAMPS:
        c, r, u, n, hw, hh = _frame(_object_points(pieces, [key]), eye)
        c = _over(c, r, u, n, hw, hh, True, hidden)
        radius = max(hw, hh)
        turn = [2 * math.pi * k / 20 for k in range(20)]
        out.append(("lamp_wheel", [tuple(c[i] + r[i] * math.cos(a) * radius + u[i] * math.sin(a) * radius
                                         for i in range(3)) for a in turn],
                    [(0.5 + math.cos(a) * 0.5, 0.5 - math.sin(a) * 0.5) for a in turn]))
    return out, hidden
