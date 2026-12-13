"""Reads the 3D cockpit of the FlightGear F-16 (https://github.com/NikolaiVChr/f16, GPL-2.0, its Models/Cockpit)
as FlightGear puts it together: Main/cockpit.xml and the models it brings in, each at its offsets, with the
pieces of other blocks left out (the F-16C Block 50/52 is sim/variant-id 5).

    faces(root) -> [Piece], every face in FlightGear's aircraft frame: x aft, y right, z up, metres

No bpy here: gen_f16_cockpit.py turns the pieces into the model.
"""
import math
import os
import re
import xml.etree.ElementTree as ET

VARIANT = 5
# what the conditions ask about: the rest reads as 0
PROPERTIES = {"sim/variant-id": VARIANT, "sim/rendering/shaders/skydome": 1, "sim/rendering/als": 1,
              "sim/rendering/shaders/quality-level": 5, "sim/rendering/shaders/model": 3}


class Piece:
    def __init__(self, chain, texture, colour, alpha, faces, source, model):
        self.chain = chain              # its own name last, the groups it is in before
        self.name = chain[-1]
        self.texture, self.colour, self.alpha, self.faces, self.source = texture, colour, alpha, faces, source
        self.model = model              # the XML (or .ac) that brought it in, whose animations name it


class Anim:
    """An animation of FlightGear that moves objects: knob, rotate, translate, slider, pick."""
    def __init__(self, node, matrix, model):
        self.node, self.matrix, self.model = node, matrix, model
        self.kind = (node.findtext("type") or "").strip()
        self.objects = [o.text.strip() for o in node.findall("object-name")]
        self.property = (node.findtext("property") or "").strip()

    def _num(self, path, default=0.0):
        text = self.node.findtext(path)
        try:
            return float(text) if text is not None and text.strip() else default
        except ValueError:
            # as FlightGear reads it (atof): the number it begins with, as in a centre of "0.217x"
            lead = re.match(r"\s*[-+]?(\d+\.?\d*|\.\d+)([eE][-+]?\d+)?", text)
            return float(lead.group(0)) if lead else default

    def _line(self):
        name = self.node.findtext("axis/object-name")
        return LINES.get((self.model, name.strip())) if name else None

    def centre(self):
        """Its pivot in FlightGear's aircraft frame (None for a pick)."""
        line = self._line()
        if line:
            return tuple((line[0][i] + line[1][i]) / 2 for i in range(3))
        axis = self.node.find("axis")
        if axis is not None and axis.find("x1-m") is not None:
            a = [self._num("axis/%s1-m" % c) for c in "xyz"]
            b = [self._num("axis/%s2-m" % c) for c in "xyz"]
            return _apply(self.matrix, [(a[i] + b[i]) / 2 for i in range(3)])
        if self.node.find("center") is None:
            return None
        return _apply(self.matrix, [self._num("center/%s-m" % c) for c in "xyz"])

    def axis(self):
        """Its axis in FlightGear's aircraft frame, of unit length."""
        node = self.node.find("axis")
        line = self._line()
        if line:
            v = [line[1][i] - line[0][i] for i in range(3)]
            n = math.sqrt(sum(c * c for c in v)) or 1.0
            return tuple(c / n for c in v)
        if node is not None and node.find("x1-m") is not None:
            v = [self._num("axis/%s2-m" % c) - self._num("axis/%s1-m" % c) for c in "xyz"]
        elif node is not None:
            v = [self._num("axis/%s" % c) for c in "xyz"]
        else:
            return None
        v = [sum(self.matrix[i][k] * v[k] for k in range(3)) for i in range(3)]
        n = math.sqrt(sum(c * c for c in v)) or 1.0
        return tuple(c / n for c in v)

    def table(self):
        node = self.node.find("interpolation")
        if node is None:
            return None
        return [(float(e.findtext("ind")), float(e.findtext("dep"))) for e in node.findall("entry")]

    def amount(self, value):
        """Degrees (knob, rotate) or metres (translate, slider) for a value of its property."""
        table = self.table()
        if table:
            if value <= table[0][0]:
                return table[0][1]
            for (a, x), (b, y) in zip(table, table[1:]):
                if value <= b:
                    return x + (y - x) * (value - a) / ((b - a) or 1)
            return table[-1][1]
        lo, hi = self._num("min", -1e9), self._num("max", 1e9)
        value = min(max(value + self._num("offset", 0.0) * 0, value), value)
        value = min(max(value, lo), hi)
        offset = self._num("offset-deg") if self.kind in ("knob", "rotate") else self._num("offset-m")
        return self._num("factor", 1.0) * value + offset

    def span(self):
        """(lowest, highest, step) of the values its bindings set, when it has them."""
        for b in self.node.iter("binding"):
            lo, hi, step = b.findtext("min"), b.findtext("max"), b.findtext("step")
            if lo is not None and hi is not None:
                return float(lo), float(hi), abs(float(step)) if step else 1.0
        return None


def _matmul(a, b):
    return [[sum(a[i][k] * b[k][j] for k in range(4)) for j in range(4)] for i in range(4)]


def _apply(m, p):
    return tuple(m[i][0] * p[0] + m[i][1] * p[1] + m[i][2] * p[2] + m[i][3] for i in range(3))


IDENTITY = [[1.0 if i == j else 0.0 for j in range(4)] for i in range(4)]


def _rot(axis, degrees):
    c, s = math.cos(math.radians(degrees)), math.sin(math.radians(degrees))
    m = [row[:] for row in IDENTITY]
    i, j = [(1, 2), (2, 0), (0, 1)][axis]
    m[i][i], m[i][j], m[j][i], m[j][j] = c, -s, s, c
    return m


def offsets_matrix(node):
    """FlightGear's <offsets>: turned pitch (about y), roll (about x), heading (about z), then moved, as simgear's
    model loader makes it (osg::Matrix::makeRotate(pitch, y, roll, x, heading, z): the first turn first)."""
    m = IDENTITY
    if node is None:
        return m
    get = lambda tag: float(node.findtext(tag, "0") or 0)        # noqa: E731
    m = _matmul(_rot(2, get("heading-deg")), _matmul(_rot(0, get("roll-deg")), _rot(1, get("pitch-deg"))))
    m[0][3], m[1][3], m[2][3] = get("x-m"), get("y-m"), get("z-m")
    return m


# ---------------------------------------------------------------- conditions
def _value(node):
    if node.tag == "property":
        return PROPERTIES.get(node.text.strip(), 0)
    text = (node.text or "").strip()
    try:
        return float(text)
    except ValueError:
        return text


def condition(node):
    """The truth of a <condition> (or of one of its terms)."""
    if node is None:
        return True
    tag = node.tag
    kids = [k for k in node if k.tag is not ET.Comment]
    if tag in ("condition", "and"):
        return all(condition(k) for k in kids)
    if tag == "or":
        return any(condition(k) for k in kids)
    if tag == "not":
        return not all(condition(k) for k in kids)
    if tag == "property":
        return bool(_value(node))
    if tag in ("equals", "not-equals", "greater-than", "less-than", "greater-than-equals", "less-than-equals"):
        a, b = (_value(k) for k in kids[:2])
        try:
            a, b = float(a), float(b)
        except (TypeError, ValueError):
            pass
        return {"equals": a == b, "not-equals": a != b, "greater-than": a > b, "less-than": a < b,
                "greater-than-equals": a >= b, "less-than-equals": a <= b}[tag]
    return True


def asks_only_settings(node):
    """Whether a condition asks only about the variant and the renderer: those are known; the rest move."""
    props = [p.text.strip() for p in node.iter("property")]
    return bool(props) and all(p in PROPERTIES for p in props)


# ---------------------------------------------------------------- AC3D
def read_ac(path):
    """[(object name, texture path or None, (r, g, b), alpha, faces)], faces [(points, uvs, two sided)] in the AC
    file's own frame (y up)."""
    with open(path, encoding="latin-1") as f:
        lines = f.read().splitlines()
    materials = []
    i = 1
    out = []

    def obj(i, parent, chain):
        # "OBJECT kind"
        name, texture, rot, loc, texrep, texoff = "", None, None, (0.0, 0.0, 0.0), (1.0, 1.0), (0.0, 0.0)
        verts, surfs = [], []
        i += 1
        while i < len(lines):
            line = lines[i].strip()
            word = line.split(" ", 1)[0]
            if word == "name":
                name = line[5:].strip().strip('"')
            elif word == "data":
                i += 1             # one line of data
            elif word == "texture":
                texture = line[8:].strip().strip('"')
            elif word == "texrep":
                texrep = tuple(float(v) for v in line.split()[1:3])
            elif word == "texoff":
                texoff = tuple(float(v) for v in line.split()[1:3])
            elif word == "rot":
                rot = [float(v) for v in line.split()[1:10]]
            elif word == "loc":
                loc = tuple(float(v) for v in line.split()[1:4])
            elif word == "numvert":
                n = int(line.split()[1])
                verts = [tuple(float(v) for v in lines[i + 1 + k].split()[:3]) for k in range(n)]
                i += n
            elif word == "numsurf":
                n = int(line.split()[1])
                i += 1
                for _ in range(n):
                    flags = int(lines[i].split()[1], 16)
                    i += 1
                    mat = 0
                    while not lines[i].startswith("refs"):
                        if lines[i].startswith("mat"):
                            mat = int(lines[i].split()[1])
                        i += 1
                    count = int(lines[i].split()[1])
                    refs = []
                    for k in range(count):
                        bits = lines[i + 1 + k].split()
                        refs.append((int(bits[0]), float(bits[1]), float(bits[2])))
                    i += count + 1
                    surfs.append((flags, mat, refs))
                continue
            elif word == "kids":
                m = [row[:] for row in IDENTITY]
                if rot:
                    for r in range(3):
                        for c in range(3):
                            m[r][c] = rot[r * 3 + c]
                m[0][3], m[1][3], m[2][3] = loc
                here = _matmul(parent, m)
                faces_by_mat = {}
                for flags, mat, refs in surfs:
                    if flags & 0x0F and len(refs) >= 2:
                        # a line: FlightGear's animations may take their axis from one
                        out.append((chain + (name,), "__line__", (0, 0, 0), 1.0,
                                    [([_apply(here, verts[r[0]]) for r in refs[:2]], [], False)]))
                        continue
                    if flags & 0x0F or len(refs) < 3:
                        continue
                    pts = [_apply(here, verts[r[0]]) for r in refs]
                    uvs = [(texoff[0] + r[1] * texrep[0], texoff[1] + r[2] * texrep[1]) for r in refs]
                    faces_by_mat.setdefault(mat, []).append((pts, uvs, bool(flags & 0x20)))
                for mat, faces in faces_by_mat.items():
                    rgb, alpha = materials[mat] if mat < len(materials) else ((0.5, 0.5, 0.5), 1.0)
                    tex = os.path.normpath(os.path.join(os.path.dirname(path), texture)) if texture else None
                    out.append((chain + (name,), tex, rgb, alpha, faces))
                n = int(line.split()[1])
                i += 1
                for _ in range(n):
                    i = obj(i, here, chain + (name,))
                return i
            i += 1
        return i

    while i < len(lines):
        line = lines[i]
        if line.startswith("MATERIAL"):
            bits = line.split()
            k = bits.index("rgb")
            rgb = tuple(float(v) for v in bits[k + 1:k + 4])
            trans = float(bits[bits.index("trans") + 1]) if "trans" in bits else 0.0
            materials.append((rgb, 1.0 - trans))
            i += 1
        elif line.startswith("OBJECT"):
            i = obj(i, IDENTITY, ())
        else:
            i += 1
    return out


# AC3D is y up with z out of the screen; FlightGear turns it so: x stays, y = -z, z = y
AC_TO_FG = [[1, 0, 0, 0], [0, 0, -1, 0], [0, 1, 0, 0], [0, 0, 0, 1]]
LINES = {}          # (model, object name) -> the two ends of a line object, in FlightGear's aircraft frame


# ---------------------------------------------------------------- the XML
def _load(path):
    with open(path, encoding="utf-8", errors="replace") as f:
        text = f.read()
    text = re.sub(r"<!--.*?-->", "", text, flags=re.S)
    text = re.sub(r"<\?xml[^>]*\?>", "", text)
    return ET.fromstring(text)


def _resolve(repo, here, path):
    path = path.strip()
    if path.startswith("Aircraft/f16/"):
        return os.path.join(repo, path[len("Aircraft/f16/"):])
    return os.path.normpath(os.path.join(here, path))


def model(repo, path, matrix, pieces, hidden_log, anims=None, owner=None):
    """One model: an .ac or an .xml that names one, with the models it brings in."""
    if not os.path.exists(path):
        hidden_log.append(("", "missing " + path))
        return
    if path.endswith(".ac"):
        for name, tex, rgb, alpha, faces in read_ac(path):
            m = _matmul(matrix, AC_TO_FG)
            if tex == "__line__":
                LINES[(owner or path, name[-1])] = [_apply(m, p) for p in faces[0][0]]
                continue
            pieces.append(Piece(name, tex, rgb, alpha, [([_apply(m, p) for p in pts], uvs, two)
                                                        for pts, uvs, two in faces], path, owner or path))
        return
    root = _load(path)
    here = os.path.dirname(path)
    hidden = set()
    # a select that names a model brought in here picks a variant: its condition is read with the rest as 0
    names = {sub.findtext("name", "").strip() for sub in root.findall("model")}
    unpicked = set()
    for anim in root.findall("animation"):
        if (anim.findtext("type") or "").strip() == "select":
            objs = {o.text.strip() for o in anim.findall("object-name")}
            if objs & names and not condition(anim.find("condition")):
                unpicked |= objs & names
    for anim in root.findall("animation"):
        if anims is not None and (anim.findtext("type") or "").strip() in ("knob", "rotate", "translate", "slider",
                                                                           "pick", "spin"):
            anims.append(Anim(anim, _matmul(matrix, offsets_matrix(root.find("offsets"))), path))
        if (anim.findtext("type") or "").strip() != "select":
            continue
        cond = anim.find("condition")
        if cond is None or not asks_only_settings(cond) or condition(cond):
            continue
        for name in anim.findall("object-name"):
            hidden.add(name.text.strip())
    ac = root.findtext("path")
    if ac:
        first = len(pieces)
        model(repo, _resolve(repo, here, ac), _matmul(matrix, offsets_matrix(root.find("offsets"))), pieces,
              hidden_log, anims, path)
        kept = []
        for piece in pieces[first:]:
            if hidden & set(piece.chain):
                hidden_log.append((os.path.basename(path), piece.name))
            else:
                kept.append(piece)
        pieces[first:] = kept
    for sub in root.findall("model"):
        if not condition(sub.find("condition")) or sub.findtext("name", "").strip() in unpicked:
            hidden_log.append((os.path.basename(path), "model " + (sub.findtext("name") or "")))
            continue
        target = sub.findtext("path")
        if not target:
            continue
        target = _resolve(repo, here, target)
        if not os.path.exists(target):
            hidden_log.append((os.path.basename(path), "missing " + target))
            continue
        model(repo, target, _matmul(matrix, offsets_matrix(sub.find("offsets"))), pieces, hidden_log, anims)


def faces(repo, log=None, anims=None):
    """Every piece of the cockpit. repo: the f16 repository's folder (with Models/Cockpit)."""
    pieces, hidden = [], []
    model(repo, os.path.join(repo, "Models", "Cockpit", "Main", "cockpit.xml"), IDENTITY, pieces, hidden, anims)
    if log is not None:
        log.extend(hidden)
    return pieces


if __name__ == "__main__":
    import sys
    log = []
    ps = faces(sys.argv[1], log)
    lo = [min(p[i] for pc in ps for f in pc.faces for p in f[0]) for i in range(3)]
    hi = [max(p[i] for pc in ps for f in pc.faces for p in f[0]) for i in range(3)]
    print("pieces", len(ps), "faces", sum(len(p.faces) for p in ps), "box", lo, hi)
    for h in log:
        print("HIDDEN", h)
    tex = {}
    for p in ps:
        tex[p.texture] = tex.get(p.texture, 0) + len(p.faces)
    for t, n in sorted(tex.items(), key=lambda kv: -kv[1]):
        print("TEX", n, t)
