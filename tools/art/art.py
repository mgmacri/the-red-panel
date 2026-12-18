#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# THE RED PANEL – tools/art/art.py: the art pipeline (ADR 0027, docs/CONTENT.md "The mascot"). Python standard library only.
#
#   python3 tools/art/art.py build [--force] [--data <folder> --out <file.c>]
#        data/art/possum/art.txt + its drawings -> every frame of every authored size, rasterised here (a small
#        supersampled scanline rasteriser below), packed as 4-bit palette runs -> build/gen/rp_art_data.c
#        (skips the work when nothing it depends on has changed)
#   python3 tools/art/art.py icon [--data <folder>] [--out <file.png>]
#        the hub tile (960 x 540) from the same data: icon.txt places the same drawing at a large size
#   python3 tools/art/art.py check
#        the guard's half: the data builds twice to the same bytes, the mouth opens monotonically over the frames (its
#        inside grows, and the see-through gap between the jaws grows where the manifest names a gap box), and
#        firmware/red-panel/icon.png holds exactly the pixels the data gives
#   python3 tools/art/art.py preview <out-folder>
#        PNG sheets for the eye: every frame of every size on RPC_PANEL and RPC_BG, at 1x and 4x
#
# The formats (the manifest and the drawing language) are documented in docs/CONTENT.md, "The mascot". Everything
# here is generic: no shape, colour or size of any picture lives in this file.
import hashlib, math, os, struct, sys, zlib

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
DATA = os.path.join(ROOT, "data", "art", "possum")
GEN_C = os.path.join(ROOT, "build", "gen", "rp_art_data.c")
ICON = os.path.join(ROOT, "firmware", "red-panel", "icon.png")
UI_H = os.path.join(ROOT, "firmware", "red-panel", "rp_ui.h")    # the grounds of the preview sheets (RPC_PANEL, RPC_BG)
FORMAT_VERSION = 1      # bump with rp_art.h when the packed layout changes
BOX_W_NUM, BOX_W_DEN = 11, 10    # rpw_possum's box: width = h * 11 / 10 (rp_ui.h): the API, not content
UNITS = 100.0                    # drawing units per box height (docs/CONTENT.md)
BAYER4 = [[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]   # the ordered-dither matrix (Bayer 1973)
NONE = "none"                    # the colour word for index 0: `fill none …` / `line none …` cut a see-through hole


class ArtError(Exception):
    pass


def fail(where, msg):
    raise ArtError("%s: %s" % (where, msg))


# ---- a deterministic generator (xorshift32): the same fur on every machine and every Python ---------------------------
class Rng:
    def __init__(self, seed):
        self.s = (int(seed) * 2654435761 + 0x9E3779B9) & 0xFFFFFFFF or 1

    def u(self):
        s = self.s
        s ^= (s << 13) & 0xFFFFFFFF; s ^= s >> 17; s ^= (s << 5) & 0xFFFFFFFF
        self.s = s
        return s / 4294967296.0

    def pm(self):
        return self.u() * 2.0 - 1.0


def hash01(x, y, seed):
    h = (x * 374761393 + y * 668265263 + seed * 2246822519) & 0xFFFFFFFF
    h = ((h ^ (h >> 13)) * 1274126177) & 0xFFFFFFFF
    return ((h ^ (h >> 16)) & 0xFFFF) / 65536.0


# ---- the manifest --------------------------------------------------------------------------------------------------
def kv(tokens, where):
    out = {}
    for t in tokens:
        if "=" not in t:
            fail(where, "expected name=value, got '%s'" % t)
        k, v = t.split("=", 1)
        out[k] = v
    return out


def strip(line):
    i = line.find("#")
    return (line if i < 0 else line[:i]).strip()


def read_manifest(folder):
    path = os.path.join(folder, "art.txt")
    if not os.path.exists(path):
        fail(path, "missing")
    m = {"colours": [], "cmap": {}, "name": None, "sizes": [], "icon": None, "folder": folder, "files": [path]}
    for n, raw in enumerate(open(path, encoding="utf-8"), 1):
        line = strip(raw)
        where = "%s:%d" % (os.path.relpath(path, ROOT), n)
        if not line:
            continue
        t = line.split()
        if t[0] == "colour":
            if len(t) not in (3, 4):
                fail(where, "colour <name> <RRGGBB> [alpha 0..255]")
            if t[1] in m["cmap"]:
                fail(where, "colour '%s' twice" % t[1])
            if t[1] == NONE:
                fail(where, "'%s' is reserved: it means transparent (fill none / line none)" % NONE)
            a = int(t[3]) if len(t) == 4 else 255
            if not (1 <= a <= 255):
                fail(where, "alpha 1..255")
            m["cmap"][t[1]] = len(m["colours"]) + 1      # index 0 is transparent
            m["colours"].append((t[1], int(t[2], 16), a))
        elif t[0] == "art":
            if len(t) != 2 or not t[1].isidentifier():
                fail(where, "art <name> (the C symbol RP_ART_<NAME>)")
            m["name"] = t[1]
        elif t[0] == "size":
            if len(t) < 2:
                fail(where, "size <h> frames=<n> draw=<file> [supersample=<n>] [detail=<x>]")
            o = kv(t[2:], where)
            s = {"h": int(t[1]), "frames": int(o.get("frames", 1)), "draw": o.get("draw"),
                 "ss": int(o.get("supersample", 4)), "detail": float(o.get("detail", 1)), "where": where,
                 "keepout": [tuple(float(v) for v in k.split(",")) for k in o.get("keepout", "").split(";") if k],
                 "gap": tuple(float(v) for v in o["gap"].split(",")) if "gap" in o else None}
            if s["gap"] is not None and len(s["gap"]) != 4:
                fail(where, "gap=<x0>,<y0>,<x1>,<y1> in drawing units")
            if any(len(k) != 4 for k in s["keepout"]):
                fail(where, "keepout=<x0>,<y0>,<x1>,<y1>[;…] in drawing units")
            if not s["draw"]:
                fail(where, "draw=<file> missing")
            if not (8 <= s["h"] <= 200):
                fail(where, "h 8..200")
            if s["frames"] < 1 or s["frames"] > 64:
                fail(where, "frames 1..64")
            m["sizes"].append(s)
        elif t[0] == "icon":
            o = kv(t[1:], where)
            m["icon"] = {"scene": o.get("scene"), "w": int(o.get("w", 960)), "h": int(o.get("h", 540)),
                         "ss": int(o.get("supersample", 2)), "where": where}
        else:
            fail(where, "unknown line '%s'" % t[0])
    if not m["name"]:
        fail(path, "no 'art <name>' line")
    if not m["sizes"]:
        fail(path, "no 'size' line")
    if len(m["colours"]) > 15:
        fail(path, "at most 15 colours (4 bits a pixel, 0 = transparent)")
    hs = [s["h"] for s in m["sizes"]]
    if hs != sorted(set(hs)):
        fail(path, "sizes must be listed smallest first, each once")
    return m


# ---- the drawing language -------------------------------------------------------------------------------------------
def parse_point(tok, where):
    grp = None
    if ":" in tok:
        grp, tok = tok.split(":", 1)
    parts = tok.split(">")
    try:
        a = tuple(float(v) for v in parts[0].split(","))
        b = tuple(float(v) for v in parts[1].split(",")) if len(parts) > 1 else a
    except ValueError:
        fail(where, "bad point '%s'" % tok)
    if len(a) != 2 or len(b) != 2:
        fail(where, "bad point '%s'" % tok)
    return (grp, a, b)


def read_drawing(path, cmap, files):
    if not os.path.exists(path):
        fail(path, "missing")
    files.append(path)
    groups, regions, ops = {}, {}, []
    text = open(path, encoding="utf-8").read().split("\n")
    n = 0
    lines = []
    while n < len(text):       # a trailing backslash continues a line
        where = "%s:%d" % (os.path.relpath(path, ROOT), n + 1)
        line = strip(text[n]); n += 1
        while line.endswith("\\") and n < len(text):
            line = line[:-1] + " " + strip(text[n]); n += 1
        if line:
            lines.append((where, line))
    for where, line in lines:
        head, _, pts = line.partition(":") if line.split()[0] in ("region", "fill", "line", "dots", "teeth") else (line, "", "")
        t = head.split()
        if t[0] == "group":
            o = kv(t[2:], where)
            g = {"parent": o.get("parent"), "pivot": tuple(float(v) for v in o.get("pivot", "0,0").split(",")),
                 "rot": tuple(float(v) for v in o.get("rot", "0,0").split(",")),
                 "move": tuple(float(v) for v in o.get("move", "0,0,0,0").split(","))}
            if g["parent"] and g["parent"] not in groups:
                fail(where, "unknown parent group '%s'" % g["parent"])
            if len(g["rot"]) != 2 or len(g["move"]) != 4:
                fail(where, "rot=<a0>,<a1> move=<dx0>,<dy0>,<dx1>,<dy1>")
            groups[t[1]] = g
            continue
        if t[0] in ("region", "fill", "line", "dots", "teeth"):
            o = kv([x for x in t[1:] if "=" in x], where)
            words = [x for x in t[1:] if "=" not in x]
            pl = [parse_point(p, where) for p in pts.split()]
            grp = o.get("g")
            if grp and grp not in groups:
                fail(where, "unknown group '%s'" % grp)
            for p in pl:
                if p[0] and p[0] not in groups:
                    fail(where, "unknown group '%s'" % p[0])
            op = {"kind": t[0], "g": grp, "pts": pl, "smooth": o.get("smooth", "0") == "1", "where": where, "o": o}
            if t[0] == "region":
                if len(words) != 1:
                    fail(where, "region <name> [g=<group>] [smooth=1] : points")
                if len(pl) < 3:
                    fail(where, "a region needs 3 points")
                regions[words[0]] = op
                continue
            if words and words[0] == NONE and t[0] in ("fill", "line"):
                op["c"] = 0                               # transparent: a hole through everything drawn before
            elif len(words) < 1 or words[0] not in cmap:
                fail(where, "unknown colour '%s'" % (words[0] if words else ""))
            else:
                op["c"] = cmap[words[0]]
            if t[0] == "fill":
                if len(words) == 2:
                    if words[1] not in regions:
                        fail(where, "unknown region '%s'" % words[1])
                    op["region"] = words[1]
                elif len(pl) < 3:
                    fail(where, "fill <colour> [region] or fill <colour> : 3+ points")
                op["pattern"] = o.get("pattern", "solid")
                op["density"] = float(o.get("density", 1))
                op["clip"] = o.get("clip")
                if op["clip"] and op["clip"] not in regions:
                    fail(where, "unknown region '%s'" % op["clip"])
            elif t[0] == "line":
                if len(pl) < 2:
                    fail(where, "a line needs 2 points")
                op["w"] = tuple(float(v) for v in o.get("w", "1,1").split(","))
                op["clip"] = o.get("clip")
                if op["clip"] and op["clip"] not in regions:
                    fail(where, "unknown region '%s'" % op["clip"])
            elif t[0] == "dots":
                op["r"] = float(o.get("r", 1))
            elif t[0] == "teeth":
                try:
                    op["n"] = int(o.get("n", 8))
                    op["len"] = tuple(float(v) for v in o.get("len", "3,3").split(","))
                    op["w"] = tuple(float(v) for v in o.get("w", "1,1").split(","))
                    op["lean"] = tuple(float(v) for v in o.get("lean", "0,-1").split(","))
                    op["canine"] = float(o.get("canine", 1))
                    op["halo"] = float(o.get("halo", 0))
                    op["jit"] = float(o.get("jit", 0))
                    op["seed"] = int(o.get("seed", 1))
                except ValueError:
                    fail(where, "teeth: bad number")
                if len(pl) < 2 or op["n"] < 1 or len(op["len"]) != 2 or len(op["w"]) != 2 or len(op["lean"]) != 2:
                    fail(where, "teeth <colour> n=<count> len=<front>,<back> w=<front>,<back> lean=<dx>,<dy> "
                                "[canine=<scale>] [halo=<extra width>] [edge=<colour>] [jit=<share> seed=<n>] : a gum line of 2+ points")
                if "edge" in o and o["edge"] not in cmap:
                    fail(where, "unknown colour '%s'" % o["edge"])
                op["edge"] = cmap.get(o.get("edge", ""), 0)
            ops.append(op)
            continue
        if t[0] in ("fur", "speck", "shade"):
            if len(t) < 3 or t[1] not in cmap or t[2] not in regions:
                fail(where, "%s <colour> <region> name=value …" % t[0])
            o = kv(t[3:], where)
            if o.get("clip") and o["clip"] not in regions:
                fail(where, "unknown region '%s'" % o["clip"])
            ops.append({"kind": t[0], "c": cmap[t[1]], "region": t[2], "o": o, "where": where})
            continue
        if t[0] == "outline":
            if len(t) < 2 or t[1] not in cmap:
                fail(where, "outline <colour> [on=<colour>,<colour>…]")
            o = kv(t[2:], where)
            on = [cmap[c] for c in o["on"].split(",")] if "on" in o else None
            ops.append({"kind": "outline", "c": cmap[t[1]], "on": on, "where": where})
            continue
        if t[0] == "use":
            fail(where, "'use' belongs in a scene (icon.txt), not in a drawing")
        fail(where, "unknown instruction '%s'" % t[0])
    return {"groups": groups, "regions": regions, "ops": ops, "path": path}


# ---- geometry -------------------------------------------------------------------------------------------------------
def catmull(pts, closed, k=6):
    n = len(pts)
    if n < 3:
        return pts
    out = []
    rng = range(n) if closed else range(n - 1)
    for i in rng:
        p0 = pts[(i - 1) % n] if closed else pts[max(i - 1, 0)]
        p1 = pts[i]
        p2 = pts[(i + 1) % n]
        p3 = pts[(i + 2) % n] if closed else pts[min(i + 2, n - 1)]
        for s in range(k):
            t = s / k; t2 = t * t; t3 = t2 * t
            out.append(tuple(0.5 * ((2 * p1[j]) + (-p0[j] + p2[j]) * t + (2 * p0[j] - 5 * p1[j] + 4 * p2[j] - p3[j]) * t2 +
                                    (-p0[j] + 3 * p1[j] - 3 * p2[j] + p3[j]) * t3) for j in (0, 1)))
    if not closed:
        out.append(pts[-1])
    return out


class Pose:
    """where each group is at a given mood: a chain of rotations about pivots and moves, in drawing units"""

    def __init__(self, groups, mood):
        self.groups, self.mood, self.cache = groups, mood, {}

    def xf(self, g, x, y):
        while g:
            G = self.groups[g]
            m = self.mood
            a = math.radians(G["rot"][0] + (G["rot"][1] - G["rot"][0]) * m)
            px, py = G["pivot"]
            dx, dy = x - px, y - py
            c, s = math.cos(a), math.sin(a)          # positive = counter-clockwise on the screen (y points down)
            x = px + dx * c + dy * s
            y = py - dx * s + dy * c
            x += G["move"][0] + (G["move"][2] - G["move"][0]) * m
            y += G["move"][1] + (G["move"][3] - G["move"][1]) * m
            g = G["parent"]
        return x, y


class Canvas:
    """an index picture W x H pixels, drawn S x S supersampled; index 0 = transparent"""

    def __init__(self, w, h, ss):
        self.W, self.H, self.S = w, h, ss
        self.w, self.h = w * ss, h * ss
        self.rows = [bytearray(self.w) for _ in range(self.h)]

    # the spans of a polygon (in sample coordinates), row by row: {row: [(x0, x1), …]} (even-odd rule)
    def spans(self, pts):
        if len(pts) < 3:
            return {}
        ys = [p[1] for p in pts]
        j0 = max(0, int(math.floor(min(ys) - 0.5)))
        j1 = min(self.h - 1, int(math.ceil(max(ys) + 0.5)))
        edges = []
        n = len(pts)
        for i in range(n):
            (x0, y0), (x1, y1) = pts[i], pts[(i + 1) % n]
            if y0 == y1:
                continue
            if y0 > y1:
                x0, y0, x1, y1 = x1, y1, x0, y0
            edges.append((y0, y1, x0, (x1 - x0) / (y1 - y0)))
        out = {}
        for j in range(j0, j1 + 1):
            yc = j + 0.5
            xs = sorted(x0 + (yc - y0) * k for (y0, y1, x0, k) in edges if y0 <= yc < y1)
            row = []
            for i in range(0, len(xs) - 1, 2):
                a = max(0, int(math.ceil(xs[i] - 0.5)))
                b = min(self.w, int(math.ceil(xs[i + 1] - 0.5)))
                if b > a:
                    row.append((a, b))
            if row:
                out[j] = row
        return out

    @staticmethod
    def clip(sp, clip):
        if clip is None:
            return sp
        out = {}
        for j, row in sp.items():
            c = clip.get(j)
            if not c:
                continue
            r = []
            for a, b in row:
                for ca, cb in c:
                    x0, x1 = max(a, ca), min(b, cb)
                    if x1 > x0:
                        r.append((x0, x1))
            if r:
                out[j] = r
        return out

    def paint(self, sp, c, pattern="solid", density=1.0, seed=0):
        S = self.S
        if pattern == "solid":
            for j, row in sp.items():
                R = self.rows[j]
                for a, b in row:
                    R[a:b] = bytes((c,)) * (b - a)
            return
        if pattern == "dither":         # ordered dither at the PIXEL's scale: a screen of whole pixels, never mush
            th = density * 16.0
            for j, row in sp.items():
                R = self.rows[j]
                B = BAYER4[(j // S) & 3]
                for a, b in row:
                    for x in range(a, b):
                        if B[(x // S) & 3] < th:
                            R[x] = c
            return
        if pattern == "grain":          # random whole pixels (a photocopy's toner): density = the share of pixels
            for j, row in sp.items():
                R = self.rows[j]
                py = j // S
                for a, b in row:
                    for x in range(a, b):
                        if hash01(x // S, py, seed) < density:
                            R[x] = c
            return
        raise ArtError("unknown pattern '%s'" % pattern)

    def to_pixels(self):
        """S x S samples -> one pixel: transparent when most samples are, else the commonest colour (no blending: the
        palette stays the palette, edges stay hard like ink)"""
        S, out = self.S, []
        half = S * S / 2.0
        for py in range(self.H):
            rows = self.rows[py * S:(py + 1) * S]
            line = bytearray(self.W)
            for px in range(self.W):
                a = px * S
                b = b"".join(bytes(r[a:a + S]) for r in rows)
                z = b.count(0)
                if z > half:
                    continue
                best, bc = 0, -1
                for v in set(b):
                    if v:
                        k = b.count(v)
                        if k > bc or (k == bc and v < best):
                            best, bc = v, k
                line[px] = best
            out.append(line)
        return out


def stroke_outline(pts, w0, w1):
    """a tapered open stroke as one polygon: width w0 at the first point, w1 at the last (a hair, a crack, a lip)"""
    n = len(pts)
    L = [0.0]
    for i in range(1, n):
        L.append(L[-1] + math.hypot(pts[i][0] - pts[i - 1][0], pts[i][1] - pts[i - 1][1]))
    tot = L[-1] or 1.0
    left, right = [], []
    for i in range(n):
        if i == 0:
            dx, dy = pts[1][0] - pts[0][0], pts[1][1] - pts[0][1]
        elif i == n - 1:
            dx, dy = pts[i][0] - pts[i - 1][0], pts[i][1] - pts[i - 1][1]
        else:
            dx, dy = pts[i + 1][0] - pts[i - 1][0], pts[i + 1][1] - pts[i - 1][1]
        d = math.hypot(dx, dy) or 1.0
        nx, ny = -dy / d, dx / d
        w = (w0 + (w1 - w0) * L[i] / tot) / 2.0
        left.append((pts[i][0] + nx * w, pts[i][1] + ny * w))
        right.append((pts[i][0] - nx * w, pts[i][1] - ny * w))
    return left + right[::-1]


def stroke_parts(pts, w0, w1, smooth):
    """a line as polygons: a smooth one is one tapered outline; a straight-segment one (letters, lips) is a quad per
    segment and a disc at each inner corner, so a sharp corner never folds the outline over itself"""
    if smooth or len(pts) < 3:
        return [stroke_outline(pts, w0, w1)]
    L = [0.0]
    for i in range(1, len(pts)):
        L.append(L[-1] + math.hypot(pts[i][0] - pts[i - 1][0], pts[i][1] - pts[i - 1][1]))
    tot = L[-1] or 1.0
    wa = [w0 + (w1 - w0) * l / tot for l in L]
    out = [stroke_outline([pts[i], pts[i + 1]], wa[i], wa[i + 1]) for i in range(len(pts) - 1)]
    for i in range(1, len(pts) - 1):
        r = wa[i] / 2.0
        if r > 0:
            out.append([(pts[i][0] + r * math.cos(t * math.pi / 8), pts[i][1] + r * math.sin(t * math.pi / 8)) for t in range(16)])
    return out


# ---- rendering one drawing at one size and mood ----------------------------------------------------------------------
def render_drawing(dr, cv, ox, oy, h, mood, detail=1.0, minw=0.0):
    """draw `dr` into canvas `cv` with its box at (ox, oy) pixels, h pixels tall, at `mood`. detail > 1: finer fur
    (more, thinner, shorter strokes) for a large rendering of a drawing authored for a small one. minw: the thinnest
    stroke in pixels."""
    pose = Pose(dr["groups"], mood)
    S = cv.S
    k = h / UNITS * S

    def P(grp, pt):
        g = pt[0] or grp
        a, b = pt[1], pt[2]
        x, y = a[0] + (b[0] - a[0]) * mood, a[1] + (b[1] - a[1]) * mood
        x, y = pose.xf(g, x, y)
        return ((ox * S) + x * k, (oy * S) + y * k)

    def poly(op, closed=True):
        pts = [P(op["g"], p) for p in op["pts"]]
        return catmull(pts, closed) if op.get("smooth") else pts

    region_sp = {}

    def rsp(name):
        if name not in region_sp:
            region_sp[name] = cv.spans(poly(dr["regions"][name]))
        return region_sp[name]

    def region_poly(name):
        return poly(dr["regions"][name])

    def minpx(w):
        return max(w, minw * S)

    for op in dr["ops"]:
        kind = op["kind"]
        if kind == "fill":
            sp = rsp(op["region"]) if "region" in op else cv.spans(poly(op))
            if op.get("clip"):
                sp = cv.clip(sp, rsp(op["clip"]))
            cv.paint(sp, op["c"], op["pattern"], op["density"], seed=int(op["o"].get("seed", 1)))
        elif kind == "line":
            pts = poly(op, closed=False)
            w0, w1 = op["w"][0] * k, op["w"][-1] * k
            w0, w1 = (minpx(w0) if w0 > 0 else 0), (minpx(w1) if w1 > 0 else 0)
            clip = rsp(op["clip"]) if op.get("clip") else None
            for part in stroke_parts(pts, w0, w1, op.get("smooth")):
                sp = cv.spans(part)
                cv.paint(cv.clip(sp, clip) if clip is not None else sp, op["c"])
        elif kind == "teeth":
            teeth(cv, op, P, k, minpx, mood)
        elif kind == "dots":
            r = max(op["r"] * k, 0.5 * S)
            for p in op["pts"]:
                cx, cy = P(op["g"], p)
                cv.paint(cv.spans([(cx + r * math.cos(t * math.pi / 8), cy + r * math.sin(t * math.pi / 8)) for t in range(16)]), op["c"])
        elif kind == "shade":
            o = op["o"]
            sp = rsp(op["region"])
            if o.get("clip"):
                sp = cv.clip(sp, rsp(o["clip"]))
            cv.paint(sp, op["c"], o.get("pattern", "dither"), float(o.get("density", 0.5)), int(o.get("seed", 1)))
        elif kind == "speck":
            o = op["o"]
            sp = rsp(op["region"])
            cv.paint(sp, op["c"], "grain", float(o.get("density", 0.1)), int(o.get("seed", 1)))
        elif kind == "fur":
            fur(cv, op, region_poly(op["region"]), rsp(o_clip) if (o_clip := op["o"].get("clip")) else None, k, detail, minpx)
        elif kind == "outline":
            pass                                  # done on the pixels, after the downsampling (render_frame)
    return pose


def teeth(cv, op, P, k, minpx, mood):
    """a row of teeth: n tapered points spaced evenly along a gum line (drawing units, in the line's group), each
    standing out along `lean`; the first (the front) scaled by `canine`; `len` and `w` go from the front to the back;
    jit = a share by which each tooth's length differs, the same in every frame (seeded, never shimmering).
    halo > 0 draws each tooth first in the `edge` colour that much wider, so a white tooth reads on pale flesh."""
    g = op["g"]
    pts = [(p[1][0] + (p[2][0] - p[1][0]) * mood, p[1][1] + (p[2][1] - p[1][1]) * mood) for p in op["pts"]]
    L = [0.0]
    for i in range(1, len(pts)):
        L.append(L[-1] + math.hypot(pts[i][0] - pts[i - 1][0], pts[i][1] - pts[i - 1][1]))
    tot = L[-1] or 1.0
    d = math.hypot(*op["lean"]) or 1.0
    lx, ly = op["lean"][0] / d, op["lean"][1] / d
    n = op["n"]
    for i in range(n):
        f = i / (n - 1) if n > 1 else 0.0
        at = f * tot
        j = 1
        while j < len(L) - 1 and L[j] < at:
            j += 1
        seg = (L[j] - L[j - 1]) or 1.0
        u = (at - L[j - 1]) / seg
        bx = pts[j - 1][0] + (pts[j][0] - pts[j - 1][0]) * u
        by = pts[j - 1][1] + (pts[j][1] - pts[j - 1][1]) * u
        sc = op["canine"] if i == 0 else 1.0
        ln = (op["len"][0] + (op["len"][1] - op["len"][0]) * f) * sc * (1.0 + op["jit"] * (2.0 * hash01(i, 7, op["seed"]) - 1.0))
        w = (op["w"][0] + (op["w"][1] - op["w"][0]) * f) * (sc if sc > 1 else 1.0)
        base = P(g, (None, (bx, by), (bx, by)))
        tip = P(g, (None, (bx + lx * ln, by + ly * ln), (bx + lx * ln, by + ly * ln)))
        for c, extra in ((op["edge"], op["halo"]), (op["c"], 0.0)):
            if not c or (extra <= 0 and c == op["edge"]):
                continue
            ww = minpx((w + extra) * k)
            cv.paint(cv.spans(stroke_outline([base, tip], ww, extra * k * 0.6)), c)


def point_in(poly, x, y):
    inside = False
    n = len(poly)
    for i in range(n):
        (x0, y0), (x1, y1) = poly[i], poly[(i + 1) % n]
        if (y0 > y) != (y1 > y) and x < x0 + (y - y0) * (x1 - x0) / (y1 - y0):
            inside = not inside
    return inside


def fur(cv, op, rpoly, clip, k, detail, minpx):
    """wiry guard hairs: tapered strokes rooted on a jittered grid inside the region, all leaning one way. Fixed seed:
    the same hairs in every frame (they move with their group, they never shimmer). Values in drawing units:
      angle (degrees, 0 = right, 90 = down) ajit (± degrees) len ljit (± share) step (grid) w (root width) bend (±
      degrees of curl along the hair) seed keep (share of grid points used)"""
    o = op["o"]
    ang = float(o.get("angle", 90)); ajit = float(o.get("ajit", 15))
    ln = float(o.get("len", 4)) / math.sqrt(detail); ljit = float(o.get("ljit", 0.3))
    step = float(o.get("step", 2)) / detail; w = float(o.get("w", 0.8)) / detail
    bend = float(o.get("bend", 10)); keep = float(o.get("keep", 1)); seed = int(o.get("seed", 1))
    xs = [p[0] for p in rpoly]; ys = [p[1] for p in rpoly]
    st = step * k
    if st <= 0:
        return
    rng = Rng(seed)
    y = min(ys)
    row = 0
    while y <= max(ys):
        x = min(xs) + (st * 0.5 if row & 1 else 0)
        while x <= max(xs):
            jx, jy, ja, jl, jk, jb = rng.pm(), rng.pm(), rng.pm(), rng.pm(), rng.u(), rng.pm()
            if jk < keep:
                rx, ry = x + jx * st * 0.45, y + jy * st * 0.45
                if point_in(rpoly, rx, ry):
                    a = math.radians(ang + ja * ajit)
                    L = ln * (1.0 + jl * ljit) * k
                    b = math.radians(bend * jb)
                    pts = [(rx, ry)]
                    cx, cy = rx, ry
                    for s in range(3):
                        cx += math.cos(a) * L / 3; cy += math.sin(a) * L / 3
                        pts.append((cx, cy)); a += b
                    sp = cv.spans(stroke_outline(pts, minpx(w * k), 0))
                    if clip is not None:
                        sp = cv.clip(sp, clip)
                    cv.paint(sp, op["c"])
            x += st
        y += st * 0.866
        row += 1


def outline_pixels(px, c, on):
    """a one-pixel ink rim on the transparent side of the silhouette (where it touches the colours `on`, or any)"""
    H, W = len(px), len(px[0])
    add = []
    for y in range(H):
        for x in range(W):
            if px[y][x]:
                continue
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                X, Y = x + dx, y + dy
                if 0 <= X < W and 0 <= Y < H and px[Y][X] and px[Y][X] != c and (on is None or px[Y][X] in on):
                    add.append((x, y)); break
    for x, y in add:
        px[y][x] = c


def render_frame(dr, w, h, ss, mood, detail=1.0):
    cv = Canvas(w, h, ss)
    render_drawing(dr, cv, 0, 0, h, mood, detail)
    px = cv.to_pixels()
    for op in dr["ops"]:
        if op["kind"] == "outline":
            outline_pixels(px, op["c"], op["on"])
    return px


def frame_moods(n):
    return [i / (n - 1) if n > 1 else 0.0 for i in range(n)]


# ---- packing: 4-bit palette runs, row by row (rp_art.h) ---------------------------------------------------------------
def pack_frame(px):
    """each row: [skip u8][len u8][len pixels, two a byte, high nibble first] … [0][0]. skip = transparent pixels before
    the run; a row ends with a zero run."""
    rows = []
    for line in px:
        out = bytearray()
        x, W = 0, len(line)
        while x < W:
            s = x
            while x < W and line[x] == 0:
                x += 1
            if x >= W:
                break
            e = x
            while e < W and line[e] != 0:
                e += 1
            out += bytes((x - s, e - x))
            run = line[x:e]
            for i in range(0, len(run), 2):
                out.append((run[i] << 4) | (run[i + 1] if i + 1 < len(run) else 0))
            x = e
        out += b"\0\0"
        rows.append(bytes(out))
    return rows


def mouth_measure(px, colours, mouth_names):
    idx = {i + 1 for i, c in enumerate(colours) if c[0] in mouth_names}
    return sum(1 for line in px for v in line if v in idx)


def build_all(folder):
    m = read_manifest(folder)
    sizes = []
    for s in m["sizes"]:
        dr = read_drawing(os.path.join(folder, s["draw"]), m["cmap"], m["files"])
        w = s["h"] * BOX_W_NUM // BOX_W_DEN
        if w > 255:
            fail(s["where"], "too wide for the packed format (255 px)")
        frames = [render_frame(dr, w, s["h"], s["ss"], mo, s["detail"]) for mo in frame_moods(s["frames"])]
        sizes.append({"h": s["h"], "w": w, "frames": frames, "keepout": s["keepout"], "gap": s["gap"]})
    return m, sizes


def emit_c(m, sizes):
    name = m["name"].upper()
    L = ["/* GENERATED by tools/art/art.py from %s – never edit, never commit (ADR 0027, docs/CONTENT.md). */" %
         os.path.relpath(m["folder"], ROOT).replace(os.sep, "/"),
         '#include "rp_art.h"', "",
         "#if RP_ART_FORMAT != %d" % FORMAT_VERSION, "#error rp_art.h and tools/art/art.py disagree on the format", "#endif", ""]
    pal = ", ".join("0x%02X%06X" % (a, rgb) for (_, rgb, a) in m["colours"])
    L.append("static const uint32_t PAL[%d] = { 0x00000000, %s };   /* %s */" %
             (len(m["colours"]) + 1, pal, " ".join(c[0] for c in m["colours"])))
    total = 0
    for si, s in enumerate(sizes):
        data, offs = bytearray(), []
        for f in s["frames"]:
            for r in pack_frame(f):
                offs.append(len(data)); data += r
        total += len(data) + 4 * len(offs)
        L.append("static const uint32_t ROW%d[%d] = {" % (si, len(offs)))
        for i in range(0, len(offs), 16):
            L.append("  " + ", ".join(str(v) for v in offs[i:i + 16]) + ",")
        L.append("};")
        L.append("static const uint8_t DATA%d[%d] = {" % (si, len(data)))
        for i in range(0, len(data), 32):
            L.append("  " + ",".join(str(v) for v in data[i:i + 32]) + ",")
        L.append("};")
    L.append("static const rp_art_size SIZES[%d] = {" % len(sizes))
    for si, s in enumerate(sizes):
        L.append("  { %d, %d, %d, %d, PAL, ROW%d, DATA%d }," % (s["h"], s["w"], len(s["frames"]), len(m["colours"]) + 1, si, si))
    L.append("};")
    L.append("const rp_art RP_ART_%s = { %d, SIZES };" % (name, len(sizes)))
    L.append("/* %d bytes of pixel data and row offsets */" % total)
    return "\n".join(L) + "\n", total


def fingerprint(paths):
    h = hashlib.sha256()
    for p in [os.path.abspath(__file__)] + sorted(paths):
        h.update(p.encode()); h.update(open(p, "rb").read())
    return h.hexdigest()


def dep_files(folder):
    out = []
    for dp, _, fs in os.walk(folder):
        out += [os.path.join(dp, f) for f in fs if f.endswith(".txt")]
    return out


def cmd_build(force=False, data=DATA, out=GEN_C):
    fp = fingerprint(dep_files(data))
    stamp = out + ".stamp"
    if not force and os.path.exists(out) and os.path.exists(stamp) and open(stamp).read() == fp:
        print("art: %s is up to date" % os.path.relpath(out, ROOT))
        return 0
    m, sizes = build_all(data)
    src, total = emit_c(m, sizes)
    os.makedirs(os.path.dirname(out), exist_ok=True)
    open(out, "w").write(src)
    open(stamp, "w").write(fp)
    print("art: %s (%s: %s, %d bytes)" % (os.path.relpath(out, ROOT), m["name"],
          ", ".join("%d px x %d frames" % (s["h"], len(s["frames"])) for s in sizes), total))
    return 0


# ---- PNG (write and read), standard library only --------------------------------------------------------------------
def png_write(path, w, h, rgb_rows):
    raw = b"".join(b"\0" + bytes(r) for r in rgb_rows)
    def chunk(t, d):
        return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d) & 0xFFFFFFFF)
    data = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)) + \
        chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b"")
    os.makedirs(os.path.dirname(os.path.abspath(path)), exist_ok=True)
    open(path, "wb").write(data)


def png_read(path):
    """8-bit RGB / RGBA PNG -> (w, h, [bytes rows of RGB])"""
    d = open(path, "rb").read()
    if d[:8] != b"\x89PNG\r\n\x1a\n":
        raise ArtError("%s: not a PNG" % path)
    i, idat, w = 8, b"", 0
    while i < len(d):
        n = struct.unpack(">I", d[i:i + 4])[0]; t = d[i + 4:i + 8]; c = d[i + 8:i + 8 + n]; i += 12 + n
        if t == b"IHDR":
            w, h, bd, ct, _, _, il = struct.unpack(">IIBBBBB", c)
            if bd != 8 or ct not in (2, 6) or il:
                raise ArtError("%s: only 8-bit RGB/RGBA, not interlaced" % path)
            bpp = 3 if ct == 2 else 4
        elif t == b"IDAT":
            idat += c
    raw = zlib.decompress(idat)
    stride = w * bpp
    rows, prev = [], bytearray(stride)
    for y in range(h):
        f = raw[y * (stride + 1)]
        line = bytearray(raw[y * (stride + 1) + 1:(y + 1) * (stride + 1)])
        for x in range(stride):
            a = line[x - bpp] if x >= bpp else 0
            b = prev[x]
            c = prev[x - bpp] if x >= bpp else 0
            if f == 1: line[x] = (line[x] + a) & 255
            elif f == 2: line[x] = (line[x] + b) & 255
            elif f == 3: line[x] = (line[x] + (a + b) // 2) & 255
            elif f == 4:
                p = a + b - c; pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                line[x] = (line[x] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255
        prev = line
        rows.append(bytes(line) if bpp == 3 else bytes(v for k, v in enumerate(line) if k % 4 != 3))
    return w, h, rows


# ---- the icon: a scene that places the same drawing large ------------------------------------------------------------
def render_icon(folder):
    m = read_manifest(folder)
    ic = m["icon"]
    if not ic or not ic["scene"]:
        fail(os.path.join(folder, "art.txt"), "no 'icon scene=…' line")
    scene = read_drawing_scene(os.path.join(folder, ic["scene"]), m)
    W, H = ic["w"], ic["h"]
    px = [bytearray(W) for _ in range(H)]
    for item in scene:
        if item[0] == "draw":                       # the setting: units of the tile's height
            cv = Canvas(W, H, ic["ss"])
            render_drawing(item[1], cv, 0, 0, H, 0.0)
            layer, x0, y0 = cv.to_pixels(), 0, 0
        else:                                       # the mascot: its own box, its own outline, then laid on the tile
            _, dr, x, y, hh, mood, detail = item
            bw, bh = int(hh * BOX_W_NUM / BOX_W_DEN), int(hh)
            cv = Canvas(bw, bh, ic["ss"])
            render_drawing(dr, cv, 0, 0, hh, mood, detail)
            layer = cv.to_pixels()
            for op in dr["ops"]:
                if op["kind"] == "outline":
                    outline_pixels(layer, op["c"], op["on"])
            x0, y0 = int(x), int(y)
        for j, line in enumerate(layer):
            Y = y0 + j
            if 0 <= Y < H:
                R = px[Y]
                for i, v in enumerate(line):
                    if v and 0 <= x0 + i < W:
                        R[x0 + i] = v
    rgb = {0: (0, 0, 0)}
    for i, (_, c, _) in enumerate(m["colours"]):
        rgb[i + 1] = ((c >> 16) & 255, (c >> 8) & 255, c & 255)
    return W, H, [bytes(v for p in line for v in rgb[p]) for line in px]


def read_drawing_scene(path, m):
    """icon.txt: drawing instructions for the setting (units: 100 = the tile's height), and
         use <drawing file> x=<px> y=<px> h=<px> mood=<0..1> detail=<x>
       to place a drawing of the mascot"""
    if not os.path.exists(path):
        fail(path, "missing")
    m["files"].append(path)
    setting, items = [], []
    for n, raw in enumerate(open(path, encoding="utf-8"), 1):
        line = strip(raw)
        if line.startswith("use "):
            t = line.split()
            o = kv(t[2:], "%s:%d" % (os.path.relpath(path, ROOT), n))
            if setting:
                items.append(("setting", setting)); setting = []
            items.append(("use", t[1], float(o["x"]), float(o["y"]), float(o["h"]), float(o.get("mood", 1)), float(o.get("detail", 1))))
        else:
            setting.append(raw)
    if setting:
        items.append(("setting", setting))
    out = []
    tmp = 0
    for it in items:
        if it[0] == "setting":
            tmp += 1
            tp = path + ".part%d" % tmp
            open(tp, "w", encoding="utf-8").write("".join(it[1]))
            try:
                out.append(("draw", read_drawing(tp, m["cmap"], [])))
            finally:
                os.remove(tp)
        else:
            dr = read_drawing(os.path.join(os.path.dirname(path), it[1]), m["cmap"], m["files"])
            out.append(("use", dr, it[2], it[3], it[4], it[5], it[6]))
    return out


def cmd_icon(data=DATA, out=ICON):
    w, h, rows = render_icon(data)
    png_write(out, w, h, rows)
    print("art: %s (%d x %d, %d bytes)" % (os.path.relpath(out, ROOT), w, h, os.path.getsize(out)))
    return 0


# ---- the guard's half ------------------------------------------------------------------------------------------------
def cmd_check(data=DATA):
    bad = 0
    m, sizes = build_all(data)
    a, _ = emit_c(m, sizes)
    m2, sizes2 = build_all(data)
    b, _ = emit_c(m2, sizes2)
    if a != b:
        print("FAIL art: two builds of the same data differ"); bad += 1
    else:
        print("ok   art: the data builds, twice to the same bytes (%d sizes)" % len(sizes))
    mouth = [c[0] for c in m["colours"] if c[0].startswith("mouth")]
    for s in sizes:
        ms = [mouth_measure(f, m["colours"], mouth) for f in s["frames"]]
        ok = all(ms[i + 1] >= ms[i] for i in range(len(ms) - 1)) and (len(ms) == 1 or ms[-1] > ms[0])
        print("%s art: h=%d, the mouth (colours %s) opens monotonically over %d frames: %s" %
              ("ok  " if ok else "FAIL", s["h"], ",".join(mouth) or "-", len(ms), " ".join(str(v) for v in ms)))
        bad += 0 if ok else 1
    for s in sizes:                     # the open gap between the jaws: transparent pixels in the gap box must grow
        if s["gap"]:
            k = s["h"] / UNITS
            x0, y0, x1, y1 = s["gap"]
            X0, Y0, X1, Y1 = int(x0 * k), int(y0 * k), int(math.ceil(x1 * k)), int(math.ceil(y1 * k))
            gs = [sum(1 for y in range(Y0, min(Y1, s["h"])) for x in range(X0, min(X1, s["w"])) if f[y][x] == 0)
                  for f in s["frames"]]
            ok = all(gs[i + 1] >= gs[i] for i in range(len(gs) - 1)) and (len(gs) == 1 or gs[-1] > gs[0])
            print("%s art: h=%d, the gap between the jaws (see-through pixels in %g,%g..%g,%g) opens monotonically: %s" %
                  ("ok  " if ok else "FAIL", s["h"], x0, y0, x1, y1, " ".join(str(v) for v in gs)))
            bad += 0 if ok else 1
    for s in sizes:
        for (x0, y0, x1, y1) in s["keepout"]:
            k = s["h"] / UNITS
            X0, Y0, X1, Y1 = int(x0 * k), int(y0 * k), int(math.ceil(x1 * k)), int(math.ceil(y1 * k))
            hits = [fi for fi, f in enumerate(s["frames"]) if any(f[y][x] for y in range(Y0, min(Y1, s["h"])) for x in range(X0, min(X1, s["w"])))]
            print("%s art: h=%d, nothing drawn in the keep-out %g,%g..%g,%g (pixels %d,%d..%d,%d)%s" %
                  ("FAIL" if hits else "ok  ", s["h"], x0, y0, x1, y1, X0, Y0, X1, Y1, ": frames " + " ".join(map(str, hits)) if hits else ""))
            bad += 1 if hits else 0
    if os.path.exists(GEN_C) and data == DATA:
        if open(GEN_C).read() != a:
            print("FAIL art: %s is not what the data gives (run: python3 tools/art/art.py build --force)" % os.path.relpath(GEN_C, ROOT)); bad += 1
        else:
            print("ok   art: %s is what the data gives" % os.path.relpath(GEN_C, ROOT))
    if m["icon"] and data == DATA:
        w, h, rows = render_icon(data)
        if not os.path.exists(ICON):
            print("FAIL art: %s missing (python3 tools/art/art.py icon)" % os.path.relpath(ICON, ROOT)); bad += 1
        else:
            iw, ih, irows = png_read(ICON)
            if (iw, ih) != (w, h) or irows != rows:
                print("FAIL art: %s is not what the data gives (python3 tools/art/art.py icon)" % os.path.relpath(ICON, ROOT)); bad += 1
            else:
                print("ok   art: %s is what the data gives (%d x %d)" % (os.path.relpath(ICON, ROOT), w, h))
    return 1 if bad else 0


# ---- preview sheets --------------------------------------------------------------------------------------------------
def ui_colour(name):
    for line in open(UI_H, encoding="utf-8"):
        t = line.split()
        if len(t) >= 3 and t[0] == "#define" and t[1] == name:
            return int(t[2], 16)
    raise ArtError("%s not in rp_ui.h" % name)


def compose(px, colours, ground):
    rgb = {0: ground}
    for i, (_, c, a) in enumerate(colours):
        rgb[i + 1] = c
    return [[rgb[v] for v in line] for line in px]


def cmd_preview(outdir, data=DATA):
    m, sizes = build_all(data)
    grounds = [ui_colour("RPC_PANEL"), ui_colour("RPC_BG")]
    gap = 6
    # one band per size: for each ground, all frames at 4x, then all at 1x
    bands = []
    for s in sizes:
        for g in grounds:
            Z = 4
            n = len(s["frames"])
            cols = min(n, max(1, 1600 // (s["w"] * Z + gap)))
            rowsN = (n + cols - 1) // cols
            bw = cols * (s["w"] * Z + gap) + gap
            bh = rowsN * (s["h"] * Z + gap) + gap + s["h"] + gap
            band = [[g] * bw for _ in range(bh)]
            for i, f in enumerate(s["frames"]):
                img = compose(f, m["colours"], g)
                X = gap + (i % cols) * (s["w"] * Z + gap); Y = gap + (i // cols) * (s["h"] * Z + gap)
                for y in range(s["h"] * Z):
                    src = img[y // Z]
                    band[Y + y][X:X + s["w"] * Z] = [src[x // Z] for x in range(s["w"] * Z)]
                X1 = gap + i * (s["w"] + 2)
                if X1 + s["w"] <= bw:
                    for y in range(s["h"]):
                        band[rowsN * (s["h"] * Z + gap) + gap + y][X1:X1 + s["w"]] = img[y]
            bands.append(band)
    W = max(len(b[0]) for b in bands)
    rows = []
    for b in bands:
        for line in b:
            rows.append(line + [0x404040] * (W - len(line)))
        rows.append([0x404040] * W)
    os.makedirs(outdir, exist_ok=True)
    png_write(os.path.join(outdir, "mascot-sweep.png"), W, len(rows),
              [bytes(v for c in line for v in ((c >> 16) & 255, (c >> 8) & 255, c & 255)) for line in rows])
    print("art: %s (%d x %d)" % (os.path.join(outdir, "mascot-sweep.png"), W, len(rows)))
    return 0


def main(a):
    def opt(name, default):
        if name in a:
            i = a.index(name); v = a[i + 1]; del a[i:i + 2]; return os.path.abspath(v)
        return default
    try:
        if not a:
            print(open(__file__).read().split("\nimport ")[0]); return 2
        cmd = a.pop(0)
        if cmd == "build":
            force = "--force" in a
            if force: a.remove("--force")
            data = opt("--data", DATA); out = opt("--out", GEN_C)
            return cmd_build(force, data, out)
        if cmd == "icon":
            data = opt("--data", DATA); out = opt("--out", ICON)
            return cmd_icon(data, out)
        if cmd == "check":
            return cmd_check(opt("--data", DATA))
        if cmd == "preview":
            data = opt("--data", DATA)
            return cmd_preview(os.path.abspath(a[0]) if a else os.path.join(ROOT, "art", "preview"), data)
        print("unknown command '%s'" % cmd); return 2
    except ArtError as e:
        print("art: ERROR %s" % e); return 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
