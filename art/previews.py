#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# THE RED PANEL – art/previews.py: the owner's preview pictures of the mascot (notes/art.md). A dev tool: it needs
# Pillow (as tests/a11y/flash_check.py does), node and a built firmware; nothing in the build or CI runs it.
#
#   python3 art/previews.py [--before <rev>[,<rev>…]] [<out folder>]      (default: art/preview)
#
# writes
#   before-after.png  earlier drawings (from git; default: the first drawing the owner accepted) beside the current one:
#                     both sizes (88, 32), moods 0 / 0.5 / 1, on RPC_PANEL and RPC_BG, at 1x and enlarged
#   mouth-proof.png   the current drawing at moods 0, 0.5 and 1, both sizes, on a loud green ground at 1x and enlarged:
#                     the gap between the jaws is see-through, so the green shows there
#   mascot-in-ui.png  real screens of build/red-panel.wasm (sdk/tools/wasmtest.mjs): PLAY idle (mood 0), the demo
#                     playing in MOTION FULL at the shot whose panel mascot is nearest mood 0.5, and the demo in
#                     MOTION CALM (the playing pose: the full gape); the header and the panel enlarged below each.
#                     The mood shown is found by matching the screen against the frames, and printed on the sheet.
#   icon-240.png      firmware/red-panel/icon.png at the hub's tile size (240 x 135)
# The sweep of every frame is `python3 tools/art/art.py preview` (art/build-preview.sh runs both).
import json, os, subprocess, sys, tempfile

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
sys.path.insert(0, os.path.join(ROOT, "tools", "art"))
import art                                         # noqa: E402  (the art tool: the frames, the palette)
from PIL import Image, ImageDraw                   # noqa: E402

BEFORE = "5966cfd"           # the first drawing the owner accepted (side view, dark maw); --before a,b,… overrides
PROOF = (0x20, 0xF0, 0x20)   # mouth-proof.png's ground: a green that is nowhere in the palette
WASM = os.path.join(ROOT, "build", "red-panel.wasm")
WASMTEST = os.path.join(ROOT, "sdk", "tools", "wasmtest.mjs")
PANEL_AT, HEADER_AT = (374, 100, 88), (442, 2, 32)  # where the UI draws the mascot (rp_ui_pages.c, rp_ui.c)
PLAY, F3 = 23, 2                                    # the SDK's button ids (tests/a11y/flash_check.py)
GREY, WHITE = (40, 40, 40), (255, 255, 255)


def rgb(c):
    return ((c >> 16) & 255, (c >> 8) & 255, c & 255)


def q565(p):                                       # what the display shows: RGB565, as wasmtest writes it (low bits 0)
    r, g, b = p
    return (r & 0xF8, g & 0xFC, b & 0xF8)


def frame_img(m, s, f, ground):
    pal = {i + 1: rgb(c) for i, (_, c, _) in enumerate(m["colours"])}
    im = Image.new("RGB", (s["w"], s["h"]), ground)
    px = im.load()
    for y, line in enumerate(s["frames"][f]):
        for x, v in enumerate(line):
            if v:
                px[x, y] = pal[v]
    return im


def zoom(im, k):
    return im.resize((im.width * k, im.height * k), Image.NEAREST)


def label(img, xy, text):
    ImageDraw.Draw(img).text(xy, text, fill=WHITE)


# ---- before / after -------------------------------------------------------------------------------------------------
def build_rev(rev):
    d = tempfile.mkdtemp(prefix="rp-art-before-")
    names = subprocess.check_output(["git", "-C", ROOT, "ls-tree", "--name-only", rev, "data/art/possum/"], text=True).split()
    for n in names:
        open(os.path.join(d, os.path.basename(n)), "wb").write(subprocess.check_output(["git", "-C", ROOT, "show", "%s:%s" % (rev, n)]))
    return art.build_all(d)


def column(m, sizes, grounds, title):
    moods = (0.0, 0.5, 1.0)
    blocks = []
    for s in sorted(sizes, key=lambda s: -s["h"]):
        k = 4 if s["h"] <= 32 else 2
        for g in grounds:
            fr = [round(t * (len(s["frames"]) - 1)) for t in moods]
            one = [frame_img(m, s, f, g) for f in fr]
            row = Image.new("RGB", (3 * (s["w"] * k + 6) + 3 * (s["w"] + 4) + 10, s["h"] * k + 6), GREY)
            x = 0
            for im in one:
                row.paste(zoom(im, k), (x, 3)); x += s["w"] * k + 6
            x += 10
            for im in one:
                row.paste(im, (x, 3)); x += s["w"] + 4
            blocks.append(row)
    W = max(b.width for b in blocks)
    H = sum(b.height for b in blocks) + 24
    out = Image.new("RGB", (W, H), GREY)
    label(out, (2, 4), title)
    y = 24
    for b in blocks:
        out.paste(b, (0, y)); y += b.height
    return out


def before_after(out, revs):
    grounds = [rgb(art.ui_colour("RPC_PANEL")), rgb(art.ui_colour("RPC_BG"))]
    cols = []
    for i, rev in enumerate(revs):
        mb, sb = build_rev(rev)
        cols.append(column(mb, sb, grounds, "%d. git %s%s" % (i + 1, rev, ": moods 0 / 0.5 / 1, enlarged, then 1x; 88 px, then 32 px; red, dark" if i == 0 else "")))
    ma, sa = art.build_all(art.DATA)
    cols.append(column(ma, sa, grounds, "%d. this checkout" % (len(revs) + 1)))
    img = Image.new("RGB", (sum(c.width for c in cols) + 20 * len(cols) + 10, max(c.height for c in cols) + 10), GREY)
    x = 5
    for c in cols:
        img.paste(c, (x, 5)); x += c.width + 20
    img.save(os.path.join(out, "before-after.png"))


def mouth_proof(out):
    m, sizes = art.build_all(art.DATA)
    img = column(m, sizes, [PROOF], "the open mouth on green: moods 0 / 0.5 / 1, enlarged, then 1x; 88 px, then 32 px. "
                 "Green between the jaws = see-through")
    img.save(os.path.join(out, "mouth-proof.png"))


# ---- real screens --------------------------------------------------------------------------------------------------
def run_shots(work, mode):
    steps = []
    if mode == "calm":
        steps += [{"t": 0.1, "ev": [3, F3, 1, 0]}, {"t": 0.15, "ev": [3, F3, 0, 0]}]
    steps += [{"t": 0.2, "shot": "idle"}, {"t": 0.25, "ev": [3, PLAY, 1, 0]}, {"t": 0.3, "ev": [3, PLAY, 0, 0]}]
    steps += [{"t": round(0.5 + i * 0.05, 3), "shot": "p%03d" % i} for i in range(120)]
    sc = os.path.join(work, mode + ".json")
    json.dump({"seconds": 6.6, "steps": steps}, open(sc, "w"))
    od = os.path.join(work, mode)
    os.makedirs(od, exist_ok=True)
    subprocess.check_call(["node", WASMTEST, WASM, sc, od], stdout=subprocess.DEVNULL)
    return od


def which_frame(m, s, shot, at, ground_from):
    """the frame of size s the screen shows at (x, y): the one whose opaque pixels match best"""
    x0, y0, _ = at
    pal = {i + 1: q565(rgb(c)) for i, (_, c, _) in enumerate(m["colours"])}
    px = shot.load()
    best, bf = -1, 0
    for f, fr in enumerate(s["frames"]):
        hit = n = 0
        for y, line in enumerate(fr):
            for x, v in enumerate(line):
                if v:
                    n += 1
                    hit += px[x0 + x, y0 + y] == pal[v]
        if n and hit / n > best:
            best, bf = hit / n, f
    return bf, best


def in_ui(out):
    m, sizes = art.build_all(art.DATA)
    s32, s88 = sorted(sizes, key=lambda s: s["h"])
    work = tempfile.mkdtemp(prefix="rp-art-ui-")
    full, calm = run_shots(work, "full"), run_shots(work, "calm")

    def load(d, n):
        return Image.open(os.path.join(d, n + ".png")).convert("RGB")

    picks = [("PLAY, idle", load(full, "idle"))]
    best = None
    for i in range(120):
        im = load(full, "p%03d" % i)
        f, ok = which_frame(m, s88, im, PANEL_AT, None)
        d = abs(f / (len(s88["frames"]) - 1) - 0.5)
        if ok > 0.97 and (best is None or d < best[0]):
            best = (d, im)
    picks.append(("the demo playing, MOTION FULL", best[1]))
    picks.append(("the demo playing, MOTION CALM", load(calm, "p080")))
    img = Image.new("RGB", (3 * 520 + 10, 22 + 320 + 12 + 3 * 96 + 30), GREY)
    for k, (name, im) in enumerate(picks):
        X = 10 + k * 520
        f88, _ = which_frame(m, s88, im, PANEL_AT, None)
        f32, _ = which_frame(m, s32, im, HEADER_AT, None)
        label(img, (X, 4), "%s: panel mood %.2f (frame %d/%d), header %.2f" % (
            name, f88 / (len(s88["frames"]) - 1), f88 + 1, len(s88["frames"]), f32 / (len(s32["frames"]) - 1)))
        img.paste(im, (X, 22))
        img.paste(zoom(im.crop((420, 0, 480, 40)), 3), (X, 354))
        img.paste(zoom(im.crop((370, 96, 476, 192)), 3), (X + 190, 354))
    label(img, (10, img.height - 22), "Real screens of build/red-panel.wasm. Under each: the header (3x) and the PLAY panel (3x).")
    img.save(os.path.join(out, "mascot-in-ui.png"))


def icon_240(out):
    Image.open(art.ICON).convert("RGB").resize((240, 135), Image.LANCZOS).save(os.path.join(out, "icon-240.png"))


def main(a):
    revs = BEFORE
    if "--before" in a:
        i = a.index("--before"); revs = a[i + 1]; del a[i:i + 2]
    out = os.path.abspath(a[0]) if a else os.path.join(ROOT, "art", "preview")
    os.makedirs(out, exist_ok=True)
    before_after(out, revs.split(","))
    mouth_proof(out)
    in_ui(out)
    icon_240(out)
    print("art: before-after.png, mouth-proof.png, mascot-in-ui.png, icon-240.png in %s" % os.path.relpath(out, ROOT))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
