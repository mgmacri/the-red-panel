#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# THE RED PANEL – tools/factory/factory.py: the content pipeline (ADR 0026, docs/CONTENT.md). Python standard library only.
#
#   python3 tools/factory/factory.py build [--force] [--data <folder> --out <file.c>]
#                                                     (new-project.txt, the blank project, becomes rp/new/head.bin)
#                                                     data/factory/*.txt -> store files (written by the firmware's own
#                                                     rp_store.c, through build/factory/rpfac) -> build/gen/rp_factory_data.c
#                                                     (skips the work when nothing it depends on has changed)
#   python3 tools/factory/factory.py check            the guard's data half: the data builds; build -> text -> build gives
#                                                     the same bytes; the generated file is what the data gives
#   python3 tools/factory/factory.py export <in> <out-folder>
#                                                     a saved project -> text in the data/factory format (project.txt +
#                                                     patterns/). <in> is a store folder (it holds rp/head.bin …) or a JSON
#                                                     file of the phone player's localStorage (docs/CONTENT.md)
#   python3 tools/factory/factory.py verify-export <in>
#                                                     export <in>, build the text again (with data/factory's library) and
#                                                     compare: every saved file must come back byte for byte
#   python3 tools/factory/factory.py store <project-folder> <out-store-folder> --library <folder>
#                                                     project.txt + patterns/ (with sounds.txt + blank.txt from the
#                                                     library folder) -> the store files of a saved project; the
#                                                     scripted tests start the firmware from these (tests/fixtures/project)
#   python3 tools/factory/factory.py import <ops> <folder>
#                                                     an ops listing (rp_ops.h) -> the text files (ONE-OFF use: extract.c)
#
# The text format is documented in docs/CONTENT.md. Every name is checked against the firmware's own tables (rpfac names):
# an unknown parameter, source, destination, effect, condition or sound is an error with its file and line.
import base64, hashlib, json, os, re, shutil, struct, subprocess, sys, tempfile, zlib

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
DATA = os.path.join(ROOT, "data", "factory")
GEN = os.path.join(ROOT, "build", "gen")
GEN_C = os.path.join(GEN, "rp_factory_data.c")
RPFAC = os.path.join(ROOT, "build", "factory", "rpfac")
FW = os.path.abspath(os.environ.get("FW") or os.path.join(ROOT, "firmware", "red-panel"))   # the firmware rpfac is built from
PHONE_PREFIX = "redpanel-mobile.v1:"          # mobile/index.html STORE_PREFIX (read only)
NOTES = ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"]


class DataError(Exception):
    pass


def fail(where, msg):
    raise DataError(f"{where}: {msg}")


# ---- floats: the firmware stores float32; the text holds the shortest decimal that reads back to the same 32 bits ----
def f32(x):
    return struct.unpack("<f", struct.pack("<f", x))[0]

def bits(x):
    return struct.unpack("<I", struct.pack("<f", x))[0]

def from_bits(h):
    return struct.unpack("<f", struct.pack("<I", int(h, 16)))[0]

def fstr(x):
    for p in range(1, 12):
        s = "%.*g" % (p, x)
        if bits(float(s)) == bits(x):
            if "e" in s and 1e-4 <= abs(x) < 1e9:              # 120, not 1.2e+02
                s = ("%.12f" % float(s)).rstrip("0").rstrip(".")
            return s
    return repr(x)


# ---- the firmware's names --------------------------------------------------------------------------------------------
def firmware_fingerprint():
    h = hashlib.sha256()
    for d, exts in ((FW, (".c", ".h")), (os.path.join(ROOT, "tools", "factory"), (".c", ".h", ".sh"))):
        for n in sorted(os.listdir(d)):
            if n.endswith(exts):
                h.update(n.encode()); h.update(open(os.path.join(d, n), "rb").read())
    return h.hexdigest()

def ensure_rpfac():
    stamp = RPFAC + ".stamp"
    fp = firmware_fingerprint()
    if os.path.exists(RPFAC) and os.path.exists(stamp) and open(stamp).read() == fp:
        return
    r = subprocess.run(["sh", os.path.join(ROOT, "tools", "factory", "build.sh")], cwd=ROOT, capture_output=True, text=True)
    if r.returncode:
        sys.stderr.write(r.stdout + r.stderr)
        raise DataError("tools/factory/build.sh: the host tool does not build")
    open(stamp, "w").write(fp)

_NAMES = None
def names():
    global _NAMES
    if _NAMES is None:
        ensure_rpfac()
        _NAMES = json.loads(subprocess.run([RPFAC, "names"], check=True, capture_output=True, text=True).stdout)
        N = _NAMES
        N["pidx"] = {p["id"]: i for i, p in enumerate(N["params"])}
        N["sidx"] = {s: i for i, s in enumerate(N["src"])}
        N["didx"] = {s: i for i, s in enumerate(N["dst"])}
        N["fidx"] = {s: i for i, s in enumerate(N["fx"])}
        N["cidx"] = {s: i for i, s in enumerate(N["cond"])}
    return _NAMES


# ---- small parsers --------------------------------------------------------------------------------------------------
def lines(path):
    """(where, words, text after the first word) for every line that is not empty or a comment"""
    rel = os.path.relpath(path, ROOT)
    for i, raw in enumerate(open(path, encoding="utf-8"), 1):
        t = re.split(r"(?:^|\s)#", raw, maxsplit=1)[0].strip()       # a comment starts at a '#' that begins a word (F#1 is a note)
        if t:
            w = t.split()
            yield f"{rel}:{i}", w, t[len(w[0]):].strip()

def num(where, s, lo, hi, what):
    try:
        v = int(s)
    except ValueError:
        fail(where, f"{what}: '{s}' is not a whole number")
    if not lo <= v <= hi:
        fail(where, f"{what} {v} is outside {lo} .. {hi}")
    return v

def onoff(where, s):
    if s in ("on", "off"):
        return 1 if s == "on" else 0
    fail(where, f"'{s}': write on or off")

def norm(where, s, what):
    try:
        v = float(s)
    except ValueError:
        fail(where, f"{what}: '{s}' is not a number")
    if not 0.0 <= v <= 1.0:
        fail(where, f"{what} {v} is outside 0 .. 1 (values are normalised, docs/CONTENT.md)")
    return f32(v)

def param_value(where, pid, s):
    p = names()["params"][names()["pidx"][pid]]
    if s in p["choices"]:
        n = p["steps"]
        return f32(p["choices"].index(s) / (n - 1) if n > 1 else 0.0)
    return norm(where, s, pid)

def param_text(i, v):
    p = names()["params"][i]
    if p["choices"]:
        n = p["steps"]
        for k, c in enumerate(p["choices"]):
            if bits(f32(k / (n - 1) if n > 1 else 0.0)) == bits(v):
                return c
    return fstr(v)

def param_index(where, s):
    if s not in names()["pidx"]:
        fail(where, f"unknown parameter '{s}' (the ids of rp_params.c: {', '.join(p['id'] for p in names()['params'])})")
    return names()["pidx"][s]

def src_dst(where, a, b):
    N = names()
    if a != "*" and a not in N["sidx"]:
        fail(where, f"unknown matrix source '{a}' ({', '.join(N['src'])})")
    if b != "*" and b not in N["didx"]:
        fail(where, f"unknown matrix destination '{b}' ({', '.join(N['dst'])})")
    return ([N["sidx"][a]] if a != "*" else range(len(N["src"]))), ([N["didx"][b]] if b != "*" else range(len(N["dst"])))

def note_num(where, s):
    m = re.fullmatch(r"([A-G]#?)(-?\d+)", s)
    if m and m.group(1) in NOTES:
        v = NOTES.index(m.group(1)) + 12 * (int(m.group(2)) + 1)
    elif re.fullmatch(r"\d+", s):
        v = int(s)
    else:
        fail(where, f"'{s}' is not a note (C-1 .. G9, or MIDI 0 .. 127)")
    if not 0 <= v <= 127:
        fail(where, f"note {s} is outside MIDI 0 .. 127")
    return v

def note_name(v):
    return f"{NOTES[v % 12]}{v // 12 - 1}"

def slot_index(where, s):
    m = re.fullmatch(r"([A-D])(\d\d)", s)
    if not m or not 1 <= int(m.group(2)) <= 16:
        fail(where, f"'{s}' is not a pattern slot (A01 .. D16)")
    return "ABCD".index(m.group(1)) * 16 + int(m.group(2)) - 1

def slot_name(i):
    return f"{'ABCD'[i // 16]}{i % 16 + 1:02d}"

def tracks_mask(where, ws):
    if ws in ([], ["-"]):
        return 0
    m = 0
    for w in ws:
        m |= 1 << (num(where, w, 1, names()["tracks"], "track") - 1)
    return m

def mask_tracks(m):
    t = [str(i + 1) for i in range(8) if m >> i & 1]
    return " ".join(t) if t else "-"

def sound_name(where, s):
    if not s or len(s) > names()["sound_name"] or not all(32 <= ord(c) <= 126 for c in s):
        fail(where, f"sound name '{s}': 1 .. {names()['sound_name']} printable characters")
    return s


# ---- the model: what the ops listing holds ---------------------------------------------------------------------------
def new_sound(name=""):
    N = names()
    return {"name": name, "p": [0.0] * len(N["params"]), "amt": [[0] * len(N["dst"]) for _ in N["src"]],
            "on": [[0] * len(N["dst"]) for _ in N["src"]], "pv": [0, 0, 0, 0]}

def copy_sound(s, name=None):
    return {"name": s["name"] if name is None else name, "p": list(s["p"]), "amt": [list(r) for r in s["amt"]],
            "on": [list(r) for r in s["on"]], "pv": list(s["pv"])}

def new_track():
    N = names()
    return {"sound": None, "length": 16, "scale": 4, "steps": {}, "lanes": [255] * N["lanes"], "locks": {}}


# ---- text -> model ---------------------------------------------------------------------------------------------------
def sound_line(where, s, w, rest):
    """one line of a sound body; False when the line is not a sound's"""
    N = names()
    k = w[0]
    if k in N["pidx"]:
        if len(w) != 2: fail(where, f"write: {k} <value>")
        s["p"][N["pidx"][k]] = param_value(where, k, w[1])
    elif k == "route":
        if len(w) != 4: fail(where, "write: route <SOURCE> <DESTINATION> <amount -100 .. 100>")
        a, d = src_dst(where, w[1], w[2])
        for x in a:
            for y in d:
                s["amt"][x][y] = num(where, w[3], -100, 100, "amount"); s["on"][x][y] = 1
    elif k == "amt":
        if len(w) != 4: fail(where, "write: amt <SOURCE|*> <DESTINATION|*> <amount> (the amount of a route that is off)")
        a, d = src_dst(where, w[1], w[2])
        for x in a:
            for y in d:
                s["amt"][x][y] = num(where, w[3], -100, 100, "amount"); s["on"][x][y] = 0
    elif k == "preset":
        if len(w) != 5: fail(where, "write: preset <a> <b> <c> <d> (0 .. 255 each)")
        s["pv"] = [num(where, x, 0, 255, "preset voltage") for x in w[1:]]
    else:
        return False
    return True

def read_sounds(path):
    """sounds.txt -> (init sound, [sounds]); a sound starts as the init sound and lists what differs"""
    init, lib, cur, seen_init = new_sound(), [], None, set()
    for where, w, rest in lines(path):
        if w[0] == "init":
            if lib: fail(where, "init comes before the first sound")
            cur = init
        elif w[0] == "sound":
            nm = sound_name(where, rest)
            if any(x["name"] == nm for x in lib): fail(where, f"the sound name '{nm}' is used twice (names are the key, ADR 0024)")
            cur = copy_sound(init, nm); lib.append(cur)
        elif cur is None:
            fail(where, "write 'init' or 'sound <name>' first")
        elif not sound_line(where, cur, w, rest):
            fail(where, f"'{w[0]}' is not a parameter id, route, amt or preset")
        if cur is init and w[0] in names()["pidx"]:
            seen_init.add(w[0])
    missing = [p["id"] for p in names()["params"] if p["id"] not in seen_init]
    if missing:
        fail(os.path.relpath(path, ROOT), f"init must set every parameter; missing: {', '.join(missing)}")
    if len(lib) > names()["sounds_max"]:
        fail(os.path.relpath(path, ROOT), f"{len(lib)} sounds; the firmware holds {names()['sounds_max']} (rp_factory.h)")
    return init, lib

def read_blank(path, lib):
    b = {"trk": [None] * names()["tracks"]}
    for where, w, rest in lines(path):
        k = w[0]
        if k in ("length", "swing", "scale", "bpm", "per_track") and len(w) != 2: fail(where, f"write: {k} <value>")
        if k == "length": b["length"] = num(where, w[1], 1, names()["steps"], "length")
        elif k == "per_track": b["per_track"] = onoff(where, w[1])
        elif k == "swing": b["swing"] = num(where, w[1], 50, 80, "swing")
        elif k == "scale": b["scale"] = num(where, w[1], 0, 6, "scale")
        elif k == "bpm": b["bpm"] = bpm_value(where, w[1])
        elif k == "track":
            m = re.fullmatch(r"track (\d+) length (\d+) scale (\d+) sound (.+)", " ".join(w))
            if not m: fail(where, "write: track <1-8> length <1-64> scale <0-6> sound <name>")
            t = num(where, m.group(1), 1, names()["tracks"], "track") - 1
            nm = sound_name(where, m.group(4))
            if not any(x["name"] == nm for x in lib): fail(where, f"the kit's sound '{nm}' is not in sounds.txt")
            b["trk"][t] = (num(where, m.group(2), 1, names()["steps"], "length"), num(where, m.group(3), 0, 6, "scale"), nm)
        else:
            fail(where, f"'{k}' is not a line of blank.txt")
    for k in ("length", "per_track", "swing", "scale", "bpm"):
        if k not in b: fail(os.path.relpath(path, ROOT), f"'{k}' is missing")
    if None in b["trk"]: fail(os.path.relpath(path, ROOT), "every track 1 .. 8 needs a 'track' line")
    return b

def bpm_value(where, s):
    try:
        v = f32(float(s))
    except ValueError:
        fail(where, f"tempo '{s}' is not a number")
    if not 30.0 <= v <= 300.0: fail(where, f"tempo {s} is outside 30 .. 300")
    return v

KEYS = [("arp", "on"), ("arp_mode", 0, 4), ("arp_rate", 0, 7), ("arp_octaves", 1, 4), ("arp_gate", 5, 100), ("hold", "on"),
        ("octave", -4, 4), ("transpose", -12, 12), ("preset", 0, 3), ("legato", "on"), ("midi_mode", ["OMNI", "MULTI"]),
        ("motion", ["FULL", "CALM"])]

def read_project(path):
    N = names()
    pr = {"fx": [None] * len(N["fx"]), "keys": [None] * len(KEYS), "rows": {}}
    req = ["tempo", "tempo_per_pattern", "song_mode", "song_loop", "metronome", "mute", "solo", "open", "view_track",
           "view_follow", "view_matrix", "song_length", "empty_row"]
    for where, w, rest in lines(path):
        k, a = w[0], w[1:]
        kk = [x[0] for x in KEYS]
        if k == "tempo": pr[k] = bpm_value(where, a[0] if len(a) == 1 else "")
        elif k in ("tempo_per_pattern", "song_mode", "song_loop", "metronome", "view_follow"): pr[k] = onoff(where, a[0] if len(a) == 1 else "")
        elif k in ("mute", "solo"): pr[k] = tracks_mask(where, a)
        elif k == "open": pr[k] = slot_index(where, a[0] if len(a) == 1 else "")
        elif k == "view_track": pr[k] = num(where, a[0] if len(a) == 1 else "", 1, N["tracks"], "track") - 1
        elif k == "view_matrix":
            if len(a) != 2: fail(where, "write: view_matrix <row 0-4> <column 0-4>")
            pr[k] = (num(where, a[0], 0, 4, "row"), num(where, a[1], 0, 4, "column"))
        elif k == "fx":
            if len(a) != 2 or a[0] not in N["fidx"]: fail(where, f"write: fx <id> <value>; the ids: {', '.join(N['fx'])}")
            pr["fx"][N["fidx"][a[0]]] = norm(where, a[1], a[0])
        elif k in kk:
            spec = KEYS[kk.index(k)]
            if len(a) != 1: fail(where, f"write: {k} <value>")
            if spec[1] == "on": v = onoff(where, a[0])
            elif isinstance(spec[1], list):
                if a[0] not in spec[1]: fail(where, f"{k}: write {' or '.join(spec[1])}")
                v = spec[1].index(a[0])
            else: v = num(where, a[0], spec[1], spec[2], k)
            pr["keys"][kk.index(k)] = v
        elif k == "song_length": pr[k] = num(where, a[0] if len(a) == 1 else "", 0, N["rows"], "song length")
        elif k in ("empty_row", "row"):
            m = re.fullmatch(r"(?:(\d+) )?([A-D]\d\d) (\d+)((?: mute(?: \d)+)?)( end)?", " ".join(a))
            if not m or (k == "row") != (m.group(1) is not None):
                fail(where, f"write: {'row <1-64> ' if k == 'row' else 'empty_row '}<slot> <repeats 1-64> [mute <tracks>] [end]")
            r = (slot_index(where, m.group(2)), num(where, m.group(3), 1, 64, "repeats"),
                 tracks_mask(where, m.group(4).split()[1:]), 1 if m.group(5) else 0)
            if k == "empty_row": pr[k] = r
            else:
                i = num(where, m.group(1), 1, N["rows"], "row") - 1
                if i in pr["rows"]: fail(where, f"row {i + 1} twice")
                pr["rows"][i] = r
        else:
            fail(where, f"'{k}' is not a line of project.txt")
    rel = os.path.relpath(path, ROOT)
    for k in req:
        if k not in pr: fail(rel, f"'{k}' is missing")
    if None in pr["fx"]: fail(rel, "every effect needs an 'fx' line: " + ", ".join(n for n, v in zip(N["fx"], pr["fx"]) if v is None))
    if None in pr["keys"]: fail(rel, "missing: " + ", ".join(KEYS[i][0] for i, v in enumerate(pr["keys"]) if v is None))
    for i in range(pr["song_length"]):
        if i not in pr["rows"]: fail(rel, f"row {i + 1} is missing (song_length is {pr['song_length']})")
    return pr

def read_pattern(path, init, lib):
    N = names()
    slot = slot_index(os.path.relpath(path, ROOT), os.path.basename(path)[:-4])
    p = {"tracks": [None] * N["tracks"]}
    tr, t = None, -1
    for where, w, rest in lines(path):
        k, a = w[0], w[1:]
        if k == "track":
            m = re.fullmatch(r"(\d+) (.+)", rest)
            if not m: fail(where, "write: track <1-8> <sound name>")
            t = num(where, m.group(1), 1, N["tracks"], "track") - 1
            if p["tracks"][t]: fail(where, f"track {t + 1} twice")
            if "empty_step" not in p: fail(where, "empty_step comes before the first track")
            tr = new_track(); p["tracks"][t] = tr
            nm = sound_name(where, m.group(2))
            base = next((x for x in lib if x["name"] == nm), None)
            tr["sound"] = copy_sound(base, nm) if base else None
            tr["sound_name"] = nm; tr["where"] = where
            tr["steps"] = {}
            continue
        if tr is None:                                   # the pattern's own lines
            if k == "name": p["name"] = rest; (len(rest) <= N["pattern_name"]) or fail(where, f"a pattern name has {N['pattern_name']} characters at most")
            elif k == "length": p["length"] = num(where, a[0] if len(a) == 1 else "", 1, N["steps"], "length")
            elif k == "per_track": p["per_track"] = onoff(where, a[0] if len(a) == 1 else "")
            elif k == "swing": p["swing"] = num(where, a[0] if len(a) == 1 else "", 50, 80, "swing")
            elif k == "scale": p["scale"] = num(where, a[0] if len(a) == 1 else "", 0, 6, "scale")
            elif k == "bpm": p["bpm"] = bpm_value(where, a[0] if len(a) == 1 else "")
            elif k == "empty_step":
                if len(a) != 3: fail(where, "write: empty_step <note> <vel> <len> (what a step with nothing on it holds)")
                p["empty_step"] = (num(where, a[0], 0, 127, "note"), num(where, a[1], 0, 127, "vel"), num(where, a[2], 0, 255, "len"))
            else: fail(where, f"'{k}' is not a pattern line (name, length, per_track, swing, scale, bpm, empty_step, track)")
            continue
        if k == "from":                                  # a sound the library does not have: from the init sound
            if a != ["init"]: fail(where, "write: from init")
            tr["sound"] = copy_sound(init, tr["sound_name"])
        elif tr["sound"] is None:
            fail(tr["where"], f"the sound '{tr['sound_name']}' is not in sounds.txt (or write 'from init' under the track line)")
        elif sound_line(where, tr["sound"], w, rest): pass
        elif k == "length": tr["length"] = num(where, a[0] if len(a) == 1 else "", 1, N["steps"], "track length")
        elif k == "scale": tr["scale"] = num(where, a[0] if len(a) == 1 else "", 0, 6, "track scale")
        elif k == "step": read_step(where, tr, a, p["empty_step"])
        elif k == "lane":
            if len(a) != 2: fail(where, "write: lane <1-8> <parameter id | ->")
            l = num(where, a[0], 1, N["lanes"], "lane") - 1
            tr["lanes"][l] = 255 if a[1] == "-" else param_index(where, a[1])
        elif k == "lock":
            if len(a) != 3: fail(where, "write: lock <lane 1-8> <step 1-64> <value 0 .. 1>")
            l, s = num(where, a[0], 1, N["lanes"], "lane") - 1, num(where, a[1], 1, N["steps"], "step") - 1
            tr["locks"][(l, s)] = 1 + round(norm(where, a[2], "lock value") * 254)
        else:
            fail(where, f"'{k}' is not a track line (a parameter id, route, amt, preset, from, length, scale, step, lane, lock)")
    rel = os.path.relpath(path, ROOT)
    for k in ("name", "length", "per_track", "swing", "scale", "bpm", "empty_step"):
        if k not in p: fail(rel, f"'{k}' is missing")
    for i, x in enumerate(p["tracks"]):
        if x is None: fail(rel, f"track {i + 1} is missing")
        if x["sound"] is None: fail(x["where"], f"the sound '{x['sound_name']}' is not in sounds.txt (or write 'from init')")
    return slot, p

def read_step(where, tr, a, empty):
    N = names()
    if not a: fail(where, "write: step <1-64> [trig] [lock] [slide] [accent] [<note>] [vel <v>] [len <l>] [micro <m>] [cond <c>] [retrig <r>]")
    s = num(where, a[0], 1, N["steps"], "step") - 1
    if s in tr["steps"]: fail(where, f"step {s + 1} twice")
    fl, note, vel, ln, micro, cond, rtg = 0, empty[0], empty[1], empty[2], 0, 0, 0
    i = 1
    while i < len(a):
        x = a[i]
        if x in N["flags"]: fl |= N["flags"][x]; i += 1; continue
        if x in ("vel", "len", "micro", "cond", "retrig"):
            if i + 1 >= len(a): fail(where, f"{x} needs a value")
            v = a[i + 1]
            if x == "vel": vel = num(where, v, 1, 127, "vel")
            elif x == "len": ln = 255 if v == "inf" else num(where, v, 1, 254, "len (1/4 steps; inf = to the next trig)")
            elif x == "micro": micro = num(where, v, -23, 23, "micro")
            elif x == "cond":
                if v not in N["cidx"]: fail(where, f"unknown condition '{v}' ({' '.join(N['cond'])})")
                cond = N["cidx"][v]
            else:
                rtg = N["retrig"].index(v) if v in N["retrig"] else num(where, v, 0, 8, "retrig")
            i += 2; continue
        note = note_num(where, x); i += 1
    tr["steps"][s] = (fl, note, vel, ln, micro, cond, rtg)

def read_data(d):
    for n in ("sounds.txt", "blank.txt", "project.txt"):
        if not os.path.isfile(os.path.join(d, n)): raise DataError(f"{os.path.relpath(os.path.join(d, n), ROOT)} is missing")
    init, lib = read_sounds(os.path.join(d, "sounds.txt"))
    blank = read_blank(os.path.join(d, "blank.txt"), lib)
    pr = read_project(os.path.join(d, "project.txt"))
    pr["patterns"] = {}
    pd = os.path.join(d, "patterns")
    for n in sorted(os.listdir(pd)) if os.path.isdir(pd) else []:
        if n.endswith(".txt"):
            slot, p = read_pattern(os.path.join(pd, n), init, lib)
            pr["patterns"][slot] = p
    return init, lib, blank, pr


# ---- model -> ops ---------------------------------------------------------------------------------------------------
def ops_sound(o, s):
    for i, v in enumerate(s["p"]): o.append(f"p {i} {bits(v):08x}")
    for a, row in enumerate(s["amt"]):
        for d, v in enumerate(row): o.append(f"m {a} {d} {v} {s['on'][a][d]}")
    o.append("pv " + " ".join(map(str, s["pv"])))

def to_ops(lib, blank, pr):
    N, o = names(), []
    if lib is not None:
        o.append(f"lib {len(lib)}")
        for i, s in enumerate(lib): o.append(f"snd {i} {s['name']}"); ops_sound(o, s)
    if blank is not None:
        o.append(f"blank {blank['length']} {blank['per_track']} {blank['swing']} {blank['scale']} {bits(blank['bpm']):08x}")
        for t, (ln, sc, nm) in enumerate(blank["trk"]): o.append(f"btrk {t} {ln} {sc} {nm}")
    v = pr
    o.append(f"head {bits(v['tempo']):08x} {v['song_length']} {v['song_loop']} {v['song_mode']} {v['tempo_per_pattern']} "
             f"{v['mute']} {v['solo']} {v['metronome']} {v['open']}")
    for i, x in enumerate(v["fx"]): o.append(f"fx {i} {bits(x):08x}")
    o.append("keys " + " ".join(map(str, v["keys"])))
    o.append(f"view {v['view_track']} {v['view_follow']} {v['view_matrix'][0]} {v['view_matrix'][1]}")
    for i in range(N["rows"]):
        r = v["rows"].get(i, v["empty_row"])
        o.append(f"row {i} {r[0]} {r[1]} {r[2]} {r[3]}")
    for slot in sorted(v["patterns"]):
        p = v["patterns"][slot]
        o.append(f"pat {slot} {p['length']} {p['per_track']} {p['swing']} {p['scale']} {bits(p['bpm']):08x} {p['name']}")
        e = p["empty_step"]
        for t, tr in enumerate(p["tracks"]):
            o.append(f"tsnd {slot} {t} {tr['sound']['name']}"); ops_sound(o, tr["sound"])
            o.append(f"trk {slot} {t} {tr['length']} {tr['scale']}")
            for s in range(N["steps"]):
                x = tr["steps"].get(s, (0, e[0], e[1], e[2], 0, 0, 0))
                if any(x): o.append(f"st {slot} {t} {s} " + " ".join(map(str, x)))
            for l, prm in enumerate(tr["lanes"]): o.append(f"lane {slot} {t} {l} {prm}")
            for (l, s), b in sorted(tr["locks"].items()): o.append(f"lv {slot} {t} {l} {s} {b}")
    return "\n".join(o) + "\n"


# ---- ops -> model ---------------------------------------------------------------------------------------------------
def from_ops(text):
    N = names()
    lib, blank, pr, cur = None, None, {"rows": {}, "patterns": {}, "fx": [0.0] * len(N["fx"])}, None
    for line in text.splitlines():
        w = line.split()
        if not w: continue
        k, a = w[0], w[1:]
        def rest(n): return line.split(" ", n)[n] if len(line.split(" ", n)) > n else ""
        if k == "lib": lib = [None] * int(a[0])
        elif k == "snd": cur = new_sound(rest(2)); lib[int(a[0])] = cur
        elif k == "tsnd":
            tr = pr["patterns"][int(a[0])]["tracks"][int(a[1])]
            cur = new_sound(rest(3)); tr["sound"] = cur
        elif k == "p": cur["p"][int(a[0])] = from_bits(a[1])
        elif k == "m": cur["amt"][int(a[0])][int(a[1])] = int(a[2]); cur["on"][int(a[0])][int(a[1])] = int(a[3])
        elif k == "pv": cur["pv"] = [int(x) for x in a]
        elif k == "blank": blank = {"length": int(a[0]), "per_track": int(a[1]), "swing": int(a[2]), "scale": int(a[3]), "bpm": from_bits(a[4]), "trk": [None] * N["tracks"]}
        elif k == "btrk": blank["trk"][int(a[0])] = (int(a[1]), int(a[2]), rest(4))
        elif k == "head":
            pr.update(tempo=from_bits(a[0]), song_length=int(a[1]), song_loop=int(a[2]), song_mode=int(a[3]),
                      tempo_per_pattern=int(a[4]), mute=int(a[5]), solo=int(a[6]), metronome=int(a[7]), open=int(a[8]))
        elif k == "fx": pr["fx"][int(a[0])] = from_bits(a[1])
        elif k == "keys": pr["keys"] = [int(x) for x in a]
        elif k == "view": pr.update(view_track=int(a[0]), view_follow=int(a[1]), view_matrix=(int(a[2]), int(a[3])))
        elif k == "row": pr["rows"][int(a[0])] = (int(a[1]), int(a[2]), int(a[3]), int(a[4]))
        elif k == "pat":
            pr["patterns"][int(a[0])] = {"length": int(a[1]), "per_track": int(a[2]), "swing": int(a[3]), "scale": int(a[4]),
                                         "bpm": from_bits(a[5]), "name": rest(7), "tracks": [new_track() for _ in range(N["tracks"])]}
        elif k == "trk":
            tr = pr["patterns"][int(a[0])]["tracks"][int(a[1])]; tr["length"] = int(a[2]); tr["scale"] = int(a[3])
        elif k == "st": pr["patterns"][int(a[0])]["tracks"][int(a[1])]["steps"][int(a[2])] = tuple(int(x) for x in a[3:])
        elif k == "lane": pr["patterns"][int(a[0])]["tracks"][int(a[1])]["lanes"][int(a[2])] = int(a[3])
        elif k == "lv": pr["patterns"][int(a[0])]["tracks"][int(a[1])]["locks"][(int(a[2]), int(a[3]))] = int(a[4])
        else: raise DataError(f"ops: unknown record '{k}'")
    for p in pr["patterns"].values():                  # every step that is not listed is all zero: an empty step
        for tr in p["tracks"]:
            full = {s: tr["steps"].get(s, (0, 0, 0, 0, 0, 0, 0)) for s in range(N["steps"])}
            tr["steps"] = full
    return lib, blank, pr


# ---- model -> text --------------------------------------------------------------------------------------------------
HEAD = "# THE RED PANEL – factory content (docs/CONTENT.md explains every line). Edit, then: sh tools/build.sh\n"

def mode(values):
    c = {}
    for v in values: c[v] = c.get(v, 0) + 1
    return max(c.items(), key=lambda kv: (kv[1], -list(c).index(kv[0])))[0]

def sound_diff(s, base, out, indent="  "):
    N = names()
    for i, v in enumerate(s["p"]):
        if bits(v) != bits(base["p"][i]): out.append(f"{indent}{N['params'][i]['id']} {param_text(i, v)}")
    for a in range(len(N["src"])):
        for d in range(len(N["dst"])):
            if s["on"][a][d]: out.append(f"{indent}route {N['src'][a]} {N['dst'][d]} {s['amt'][a][d]}")
    for a in range(len(N["src"])):
        for d in range(len(N["dst"])):
            if not s["on"][a][d] and (s["amt"][a][d] != base["amt"][a][d] or base["on"][a][d]):
                out.append(f"{indent}amt {N['src'][a]} {N['dst'][d]} {s['amt'][a][d]}")
    if s["pv"] != base["pv"]: out.append(f"{indent}preset " + " ".join(map(str, s["pv"])))

def make_init(lib):
    """the init block: the parameter table's defaults, the commonest amounts of routes that are off, the commonest presets"""
    N = names()
    init = new_sound()
    init["p"] = [from_bits(p["def"]) for p in N["params"]]
    allofff = [s["amt"][a][d] for s in lib for a in range(len(N["src"])) for d in range(len(N["dst"])) if not s["on"][a][d]]
    for a in range(len(N["src"])):
        for d in range(len(N["dst"])):
            col = [s["amt"][x][d] for s in lib for x in range(len(N["src"])) if not s["on"][x][d]]
            init["amt"][a][d] = mode([s["amt"][a][d] for s in lib if not s["on"][a][d]] or col or allofff or [0])
    init["pv"] = list(mode([tuple(s["pv"]) for s in lib]))
    return init

def write_sounds(path, init, lib, comments=None):
    N, o = names(), [HEAD + "# sounds.txt – the factory sound library: what the browse (SOUND page, encoder B) offers, in this order.\n"
                     "# Each sound starts as the 'init' sound and lists only what differs. Values are normalised 0 .. 1 (a\n"
                     "# parameter with named steps takes its step name). route = a matrix route that is ON; amt = the amount a\n"
                     "# route keeps while it is OFF. Names are the key (ADR 0024): unique, at most 11 characters."]
    o.append("\ninit")
    for i, v in enumerate(init["p"]): o.append(f"  {N['params'][i]['id']} {param_text(i, v)}")
    g = mode([init["amt"][a][d] for a in range(len(N["src"])) for d in range(len(N["dst"]))])
    o.append(f"  amt * * {g}")
    for d in range(len(N["dst"])):
        col = mode([init["amt"][a][d] for a in range(len(N["src"]))])
        if col != g: o.append(f"  amt * {N['dst'][d]} {col}")
        for a in range(len(N["src"])):
            if init["amt"][a][d] != col: o.append(f"  amt {N['src'][a]} {N['dst'][d]} {init['amt'][a][d]}")
    o.append("  preset " + " ".join(map(str, init["pv"])))
    for s in lib:
        o.append("")
        for c in (comments or {}).get(s["name"], []): o.append(f"# {c}")
        o.append(f"sound {s['name']}")
        sound_diff(s, init, o)
    open(path, "w").write("\n".join(o) + "\n")

def write_blank(path, b):
    o = [HEAD + "# blank.txt – the empty pattern: what every pattern slot that holds nothing starts as (and what CLEAR\n"
         "# PATTERN gives). scale is the speed index 0 .. 6 (4 = 1x). The kit names sounds of sounds.txt.\n",
         f"length {b['length']}", f"per_track {'on' if b['per_track'] else 'off'}", f"swing {b['swing']}", f"scale {b['scale']}",
         f"bpm {fstr(b['bpm'])}"]
    for t, (ln, sc, nm) in enumerate(b["trk"]): o.append(f"track {t + 1} length {ln} scale {sc} sound {nm}")
    open(path, "w").write("\n".join(o) + "\n")

def write_project(path, pr):
    N = names()
    o = [HEAD + "# project.txt – the project's settings in a fresh instrument, and the song.\n",
         f"tempo {fstr(pr['tempo'])}", f"tempo_per_pattern {'on' if pr['tempo_per_pattern'] else 'off'}",
         f"song_mode {'on' if pr['song_mode'] else 'off'}", f"song_loop {'on' if pr['song_loop'] else 'off'}",
         f"metronome {'on' if pr['metronome'] else 'off'}", f"mute {mask_tracks(pr['mute'])}", f"solo {mask_tracks(pr['solo'])}",
         f"open {slot_name(pr['open'])}", f"view_track {pr['view_track'] + 1}", f"view_follow {'on' if pr['view_follow'] else 'off'}",
         f"view_matrix {pr['view_matrix'][0]} {pr['view_matrix'][1]}", "", "# the two effects (normalised 0 .. 1)"]
    for i, v in enumerate(pr["fx"]): o.append(f"fx {N['fx'][i]} {fstr(v)}")
    o.append("\n# the keyboard (KEYS page)")
    for spec, v in zip(KEYS, pr["keys"]):
        if spec[1] == "on": t = "on" if v else "off"
        elif isinstance(spec[1], list): t = spec[1][v]
        else: t = str(v)
        o.append(f"{spec[0]} {t}")
    o.append("\n# the song: rows 1 .. song_length are played; every row not listed is the empty row")
    o.append(f"song_length {pr['song_length']}")
    rows = pr["rows"]
    er = mode([rows[i] for i in range(pr["song_length"], N["rows"])] or [rows.get(0, (0, 1, 0, 0))])
    o.append("empty_row " + row_text(er))
    for i in range(N["rows"]):
        if i < pr["song_length"] or rows[i] != er: o.append(f"row {i + 1} " + row_text(rows[i]))
    open(path, "w").write("\n".join(o) + "\n")

def row_text(r):
    s = f"{slot_name(r[0])} {r[1]}"
    if r[2]: s += " mute " + mask_tracks(r[2])
    if r[3] & 1: s += " end"
    return s

def write_pattern(path, slot, p, init, lib):
    N = names()
    allsteps = [x for tr in p["tracks"] for x in tr["steps"].values() if not x[0] and not any(x[4:])]
    e = mode([x[1:4] for x in allsteps]) if allsteps else (60, 100, 4)
    o = [HEAD + f"# pattern {slot_name(slot)}. Steps, lanes and tracks count from 1. A step that is not listed holds empty_step.\n",
         f"name {p['name']}", f"length {p['length']}", f"per_track {'on' if p['per_track'] else 'off'}", f"swing {p['swing']}",
         f"scale {p['scale']}", f"bpm {fstr(p['bpm'])}", f"empty_step {e[0]} {e[1]} {e[2]}"]
    for t, tr in enumerate(p["tracks"]):
        s = tr["sound"]
        base = next((x for x in lib if x["name"] == s["name"]), None)
        o.append(f"\ntrack {t + 1} {s['name']}")
        if base is None: o.append("  from init"); base = init
        sound_diff(s, base, o)
        o.append(f"  length {tr['length']}")
        o.append(f"  scale {tr['scale']}")
        for st in range(N["steps"]):
            x = tr["steps"].get(st, (0,) + e + (0, 0, 0))
            if x == (0,) + e + (0, 0, 0): continue
            fl, note, vel, ln, micro, cond, rtg = x
            w = [f"  step {st + 1}"] + [f for f, b in N["flags"].items() if fl & b]
            if note != e[0]: w.append(note_name(note))
            if vel != e[1]: w.append(f"vel {vel}")
            if ln != e[2]: w.append(f"len {'inf' if ln == 255 else ln}")
            if micro: w.append(f"micro {micro}")
            if cond: w.append(f"cond {N['cond'][cond]}")
            if rtg: w.append(f"retrig {N['retrig'][rtg]}")
            o.append(" ".join(w))
        for l, prm in enumerate(tr["lanes"]):
            locks = [(st, b) for (ll, st), b in sorted(tr["locks"].items()) if ll == l]
            if prm == 255 and not locks: continue
            o.append(f"  lane {l + 1} {'-' if prm == 255 else N['params'][prm]['id']}")
            for st, b in locks: o.append(f"  lock {l + 1} {st + 1} {(b - 1) / 254:.4f}")
    open(path, "w").write("\n".join(o) + "\n")

def write_project_files(d, pr, init, lib):
    os.makedirs(os.path.join(d, "patterns"), exist_ok=True)
    write_project(os.path.join(d, "project.txt"), pr)
    for slot, p in pr["patterns"].items(): write_pattern(os.path.join(d, "patterns", slot_name(slot) + ".txt"), slot, p, init, lib)


# ---- build ----------------------------------------------------------------------------------------------------------
def pack(ops_text, outdir):
    ensure_rpfac()
    with tempfile.NamedTemporaryFile("w", suffix=".ops", delete=False) as f:
        f.write(ops_text); tmp = f.name
    try:
        shutil.rmtree(outdir, ignore_errors=True)
        r = subprocess.run([RPFAC, "pack", tmp, outdir], capture_output=True, text=True)
        if r.returncode: raise DataError("rpfac pack: " + (r.stderr.strip() or "failed"))
    finally:
        os.unlink(tmp)
    rp = os.path.join(outdir, "rp")
    return {f"rp/{n}": open(os.path.join(rp, n), "rb").read() for n in sorted(os.listdir(rp))}

NEW_PROJECT = "new-project.txt"      # the blank project (ADR 0028): a project.txt without patterns -> rp/new/head.bin

def build_files(d=DATA):
    init, lib, blank, pr = read_data(d)
    with tempfile.TemporaryDirectory() as t:
        files = pack(to_ops(lib, blank, pr), os.path.join(t, "out"))
        np = os.path.join(d, NEW_PROJECT)
        if os.path.isfile(np):                                     # written by the same writer, read by the same loader
            nb = read_project(np); nb["patterns"] = {}
            new = pack(to_ops(None, None, nb), os.path.join(t, "new"))
            files["rp/new/head.bin"] = new["rp/head.bin"]
        return files

def gen_c(files, src="data/factory"):
    o = [f"/* GENERATED by tools/factory/factory.py from {src}/ (ADR 0026, docs/CONTENT.md). Do not edit; not committed.",
         " * The factory project as store files, written by the firmware's own rp_store.c writer. */",
         '#include "rp_factory.h"', ""]
    for i, (n, b) in enumerate(files.items()):
        o.append(f"static const uint8_t F{i}[{len(b)}] = {{  /* {n} */")
        for k in range(0, len(b), 24): o.append("  " + ",".join(str(x) for x in b[k:k + 24]) + ",")
        o.append("};")
    o.append("const rp_file RP_FACTORY_FILES[] = {")
    for i, (n, b) in enumerate(files.items()): o.append(f'  {{ "{n}", F{i}, {len(b)}u }},')
    o.append("};")
    o.append(f"const int RP_FACTORY_NFILES = {len(files)};")
    return "\n".join(o) + "\n"

def inputs_fingerprint(data=DATA):
    h = hashlib.sha256(firmware_fingerprint().encode())
    h.update(open(os.path.abspath(__file__), "rb").read())
    for base, _, fs in sorted(os.walk(data)):
        for n in sorted(fs):
            p = os.path.join(base, n); h.update(os.path.relpath(p, data).encode()); h.update(open(p, "rb").read())
    return h.hexdigest()

def cmd_build(force=False, data=DATA, gen_c_path=GEN_C):
    """data -> store files -> a generated C table. The default is data/factory -> build/gen/rp_factory_data.c (and the
    files themselves in build/gen/factory/rp/); the tests build their own data folder (tests/fixtures/factory) the same way"""
    data, gen_c_path = os.path.abspath(data), os.path.abspath(gen_c_path)
    stamp = gen_c_path + ".stamp"
    fp = inputs_fingerprint(data)
    if not force and os.path.exists(gen_c_path) and os.path.exists(stamp) and open(stamp).read() == fp:
        return 0
    files = build_files(data)
    os.makedirs(os.path.dirname(gen_c_path), exist_ok=True)
    if gen_c_path == os.path.abspath(GEN_C):
        out = os.path.join(GEN, "factory", "rp"); shutil.rmtree(os.path.dirname(out), ignore_errors=True); os.makedirs(out)
        for n, b in files.items():
            os.makedirs(os.path.dirname(os.path.join(GEN, "factory", n)), exist_ok=True); open(os.path.join(GEN, "factory", n), "wb").write(b)
    open(gen_c_path + ".tmp", "w").write(gen_c(files, os.path.relpath(data, ROOT))); os.replace(gen_c_path + ".tmp", gen_c_path)
    open(stamp, "w").write(fp)
    print(f"factory: {os.path.relpath(data, ROOT)}: {len(files)} files, {sum(len(b) for b in files.values())} bytes -> {os.path.relpath(gen_c_path, ROOT)}")
    return 0

def cmd_check():
    ok = True
    files = build_files()
    print(f"  data/factory builds: {len(files)} files, {sum(len(b) for b in files.values())} bytes")
    init, lib, blank, pr = read_data(DATA)
    with tempfile.TemporaryDirectory() as t:                      # build -> store files -> text -> build: the same bytes
        os.makedirs(os.path.join(t, "store", "rp"))
        for n, b in files.items():
            if n.startswith("rp/new/"): continue                  # the blank project: its own text, carried over below
            open(os.path.join(t, "store", n), "wb").write(b)
        lib2, blank2, pr2 = dump(os.path.join(t, "store"))
        d2 = os.path.join(t, "text"); os.makedirs(d2)
        write_sounds(os.path.join(d2, "sounds.txt"), init, lib2); write_blank(os.path.join(d2, "blank.txt"), blank2)
        write_project_files(d2, pr2, init, lib2)
        if os.path.isfile(os.path.join(DATA, NEW_PROJECT)): shutil.copy(os.path.join(DATA, NEW_PROJECT), d2)
        again = build_files(d2)
    if again != files:
        ok = False; print("  FAIL text written back from the bytes does not build to the same bytes")
    else:
        print("  build -> export -> build: the same bytes")
    if not os.path.exists(GEN_C) or open(GEN_C).read() != gen_c(files):
        ok = False; print("  FAIL build/gen/rp_factory_data.c is not what data/factory gives (run: python3 tools/factory/factory.py build)")
    else:
        print("  build/gen/rp_factory_data.c is what data/factory gives")
    return 0 if ok else 1

def dump(store_dir):
    ensure_rpfac()
    r = subprocess.run([RPFAC, "dump", store_dir], capture_output=True, text=True)
    if r.returncode: raise DataError("rpfac dump: " + (r.stderr.strip() or "failed"))
    return from_ops(r.stdout)

def store_from(src, t):
    """a store folder for <src>: the folder itself, or the phone player's localStorage JSON unpacked into <t>"""
    if not os.path.isfile(src):
        return src
    j = json.load(open(src))                                      # the phone player's localStorage, as JSON
    store = os.path.join(t, "store"); os.makedirs(os.path.join(store, "rp"))
    n = 0
    for k, v in j.items():
        name = k[len(PHONE_PREFIX):] if k.startswith(PHONE_PREFIX) else k
        if re.fullmatch(r"rp/[a-z0-9_.-]+\.bin", name):
            open(os.path.join(store, name), "wb").write(base64.b64decode(v)); n += 1
    if not n:
        raise DataError(f"{src}: no rp/*.bin entries (keys '{PHONE_PREFIX}rp/head.bin' …)")
    return store

def cmd_export(src, out):
    with tempfile.TemporaryDirectory() as t:
        lib2, blank2, pr = dump(store_from(src, t))
    init, lib = read_sounds(os.path.join(DATA, "sounds.txt"))
    write_project_files(out, pr, init, lib)
    print(f"wrote {out}/project.txt and {len(pr['patterns'])} pattern files (each track's sound as its changes to data/factory/sounds.txt)")
    return 0

def head_content(b):
    """a head file without its META block (ADR 0028: the project's slot, name and UNSAVED state – who the project is,
    not what it holds; the data/factory text has no place for it and a factory project is in no slot). The rest of the
    file, frame and checksum put right, is what an export must give back byte for byte."""
    pay = bytearray(b[16:])
    nfx, nrows, npat, nkeys = pay[0], pay[1], pay[2], pay[3]
    i = 4 + 4 + nfx * 4 + nkeys + 8 + (npat + 7) // 8 + nrows * 4
    if i < len(pay): i += 1 + pay[i]                               # the view block (length first)
    pay = pay[:i]                                                   # anything after it: the META block
    return b[:8] + struct.pack("<II", len(pay), zlib.crc32(bytes(pay)) & 0xFFFFFFFF) + bytes(pay)

def cmd_verify_export(src):
    """a saved project -> text -> built again with data/factory's library: the same head and pattern bytes
    (the head compared without its META block, head_content)"""
    with tempfile.TemporaryDirectory() as t:
        store = store_from(src, t)
        d = os.path.join(t, "data"); os.makedirs(d)
        for n in ("sounds.txt", "blank.txt"): shutil.copy(os.path.join(DATA, n), d)
        with open(os.devnull, "w") as quiet:
            old, sys.stdout = sys.stdout, quiet
            try: cmd_export(store, d)
            finally: sys.stdout = old
        again = build_files(d)
        rp = os.path.join(store, "rp")
        saved = {f"rp/{n}": open(os.path.join(rp, n), "rb").read() for n in sorted(os.listdir(rp)) if n.endswith(".bin")}
    same = lambda n, b: again.get(n) == b or (n == "rp/head.bin" and n in again and head_content(again[n]) == head_content(b))
    bad = [n for n, b in saved.items() if not same(n, b)]
    extra = [n for n in again if n not in saved and n not in ("rp/sounds.bin", "rp/blank.bin") and not n.startswith("rp/new/")]
    for n in bad: print(f"  FAIL {n}: the exported text does not build to the saved bytes")
    for n in extra: print(f"  FAIL {n}: built from the export, but the project did not save it")
    if not bad and not extra: print(f"  export -> build: the {len(saved)} saved files, byte for byte")
    return 1 if bad or extra else 0

def cmd_store(project, out, library):
    """a project folder (project.txt + patterns/) -> the store files a saved project has (rp/head.bin, rp/pNN.bin),
    written by the firmware's writer: a test can start the firmware from them as from a saved project"""
    with tempfile.TemporaryDirectory() as t:
        d = os.path.join(t, "data"); shutil.copytree(project, d)
        for n in ("sounds.txt", "blank.txt"): shutil.copy(os.path.join(library, n), d)
        files = build_files(d)
    shutil.rmtree(out, ignore_errors=True); os.makedirs(os.path.join(out, "rp"))
    n = 0
    for name, b in files.items():
        if name in ("rp/sounds.bin", "rp/blank.bin") or name.startswith("rp/new/"): continue   # never on a card (ADR 0026, 0028)
        open(os.path.join(out, name), "wb").write(b); n += 1
    print(f"factory: {os.path.relpath(os.path.abspath(project), ROOT)} -> {n} store files in {out}")
    return 0

def cmd_import(ops_path, out, comments_path=None):
    lib, blank, pr = from_ops(open(ops_path).read())
    init = make_init(lib)
    comments = json.load(open(comments_path)) if comments_path else None
    os.makedirs(out, exist_ok=True)
    write_sounds(os.path.join(out, "sounds.txt"), init, lib, comments)
    write_blank(os.path.join(out, "blank.txt"), blank)
    write_project_files(out, pr, init, lib)
    print(f"wrote {out}: {len(lib)} sounds, {len(pr['patterns'])} patterns")
    return 0

def main(a):
    try:
        if a[:1] == ["build"]:
            opt = {"--data": DATA, "--out": GEN_C}
            rest = [x for x in a[1:] if x != "--force"]
            while rest:
                if rest[0] not in opt or len(rest) < 2: raise DataError("build: options are --force, --data <folder>, --out <file.c>")
                opt[rest[0]] = rest[1]; rest = rest[2:]
            return cmd_build("--force" in a, opt["--data"], opt["--out"])
        if a[:1] == ["check"]: return cmd_check()
        if a[:1] == ["export"] and len(a) == 3: return cmd_export(a[1], a[2])
        if a[:1] == ["verify-export"] and len(a) == 2: return cmd_verify_export(a[1])
        if a[:1] == ["import"] and len(a) in (3, 4): return cmd_import(*a[1:])
        if a[:1] == ["store"] and len(a) == 5 and a[3] == "--library": return cmd_store(a[1], a[2], a[4])
    except DataError as e:
        print(f"factory: {e}", file=sys.stderr); return 1
    print(__doc__ or "usage: factory.py build | check | export <in> <out> | import <ops> <out>", file=sys.stderr)
    return 2

if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
