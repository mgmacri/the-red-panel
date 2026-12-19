#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# THE RED PANEL – the PROJECT screens as a scripted performance (ADR 0028).
#   python3 tools/preview/project_tour.py script tests/scripts/project-tour.json   writes the wasmtest script
#   python3 tools/preview/project_tour.py sheet <shots dir> <out.png>              the captioned contact sheet
# The script walks every new screen with the controls a player uses (keys, pads, touch, DATA), from the TEST project
# (tools/test.sh runs it from tests/fixtures/project), and takes a picture of each. tools/test.sh checks it like any
# script ("expect": every picture taken, all of them different where they must be).
import json, sys

BTN, PAD, ENC, TOUCH = 3, 1, 4, 16
F1, F2, F3, F4, F5, F6, SHIFT, OCT_UP, ENTER, K6, RETURN, PLAY, DATA_PUSH = 0, 1, 2, 3, 4, 5, 6, 8, 9, 15, 16, 23, 24
DATA = 6
CHARS = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -"
HOLD_XY = (280, 300)              # rp_ui_hold.c: the wide confirm key on the soft-key row (F2-F6)

# (shot name, caption) in the order they are taken – the contact sheet's captions
SHOTS = []
steps, t = [], 0.3
def at(dt):
    global t
    t = round(t + dt, 3)
    return t
def ev(dt, *e): steps.append({"t": at(dt), "ev": list(e)})
def press(dt, b): ev(dt, BTN, b, 1, 0); ev(0.06, BTN, b, 0, 0)
def shot(dt, name, caption): steps.append({"t": at(dt), "shot": name}); SHOTS.append((name, caption))
def tap(dt, x, y): ev(dt, TOUCH, 0, 1, y * 512 + x); ev(0.05, TOUCH, 2, 0, y * 512 + x)
def key_xy(c):
    i = CHARS.index(c)
    return 12 + (i % 19) * 24 + 11, 152 + (i // 19) * 24 + 11

def build():
    press(0.0, PLAY)                                           # the test project plays: the actions stop it
    shot(0.4, "p01-play", "PLAY: the start page, the sequencer running")
    ev(0.3, BTN, SHIFT, 1, 0)
    shot(0.2, "p02-play-shift", "SHIFT held: F1 reads PROJECT (2 presses from PLAY)")
    press(0.1, F1); ev(0.1, BTN, SHIFT, 0, 0)
    shot(0.3, "p03-menu", "SEQ > PROJECT: the project, the seven actions, the same on F1-F6")
    press(0.2, F2)
    shot(0.3, "p04-saveas", "SAVE AS: slot 1-7, the name (12 characters), a keyboard for touch")
    for c in "GROOVE":
        x, y = key_xy(c); tap(0.15, x, y)
    ev(0.2, ENC, DATA, 0, 1)                                   # DATA turns the letter at the cursor: a space -> A
    ev(0.05, ENC, DATA, 0, -1)
    shot(0.3, "p05-saveas-named", "SAVE AS: GROOVE typed with taps (encoders, DATA and pads work too)")
    press(0.2, F6)
    shot(0.25, "p06-saved", "SAVED: the toast names slot and project; the list says SAVED IN ITS SLOT")
    press(0.6, OCT_UP)                                         # a change: UNSAVED again
    shot(0.2, "p06b-unsaved", "A change after saving: the UNSAVED chip (word + pencil mark) on every page")
    press(0.2, F3)
    shot(0.3, "p07-load", "LOAD: the slots with names, EMPTY ones, the factory demo")
    press(0.2, F6)
    shot(0.3, "p08-warn-load", "LOAD over unsaved changes: the warning (CANCEL first)")
    press(0.3, F1)
    shot(0.2, "p09-cancelled", "CANCEL: one press, nothing changed (the toast says so)")
    press(0.3, F1)                                             # LOAD's own CANCEL: back to the list
    press(0.4, F4)
    shot(0.3, "p10-warn-new", "NEW PROJECT: what is erased, what is kept, UNDO")
    ev(0.2, BTN, F6, 1, 0)
    shot(0.75, "p11-hold-half", "Holding F6: the bar fills, KEEP HOLDING counts down (half way)")
    ev(0.05, BTN, F6, 0, 0)
    shot(0.2, "p12-let-go", "Let go too soon: nothing done, the state line says so")
    ev(0.3, BTN, F6, 1, 0)
    ev(1.7, BTN, F6, 0, 0)
    shot(0.2, "p13-done-new", "Held 1.5 s: done once. The result stays, with OK and UNDO")
    press(0.4, F1)
    shot(0.2, "p14-menu-undo", "The list keeps UNDO: NEW PROJECT can be taken back")
    press(0.3, F6)                                             # UNDO the NEW
    shot(0.2, "p15-undone", "UNDO: the project is back (F6 again = REDO)")
    press(0.2, PLAY)
    press(0.4, F5)
    shot(0.3, "p16-warn-clear-patterns", "CLEAR ALL PATTERNS: every trig and lock and the song; sounds stay")
    press(0.3, F1)
    ev(0.3, BTN, SHIFT, 1, 0); press(0.1, F5); ev(0.1, BTN, SHIFT, 0, 0)
    shot(0.3, "p17-warn-clear-tracks", "CLEAR ALL TRACKS (SHIFT + F5): every sound back to the blank kit; notes stay")
    for _ in range(6): ev(0.06, ENC, DATA, 0, 1)
    shot(0.2, "p18-turn-half", "No hold needed: DATA turned right fills the bar (6 of 12)")
    for _ in range(6): ev(0.06, ENC, DATA, 0, 1)
    shot(0.2, "p19-turn-full", "Full: one press of DATA, ENTER or F6 does it (FOCUS: one knob, one button)")
    press(0.2, DATA_PUSH)
    shot(0.3, "p20-done-clear-tracks", "Done: the sequencer stopped (square in the header); UNDO brings the sounds back")
    press(0.3, F6)
    shot(0.2, "p21-undo-from-result", "UNDO straight from the result screen")
    press(0.4, F2)                                             # SAVE AS into slot 2 (empty), then back onto slot 1
    tap(0.2, 10 + 66 + 30, 80)
    press(0.2, F6)
    press(0.4, F2)
    tap(0.2, 10 + 30, 80)
    shot(0.25, "p22-saveas-occupied", "SAVE AS onto slot 1, which holds another project")
    press(0.2, F6)
    shot(0.3, "p23-warn-replace", "REPLACE SLOT 1: this cannot be undone - said plainly")
    ev(0.2, PAD, 15, 1, 0.8)
    shot(0.8, "p24-pad-hold", "Holding pad 16 does the same as F6")
    ev(0.9, PAD, 15, 0, 0)
    shot(0.2, "p25-done-replace", "Replaced: no UNDO here, and the screen does not offer one")
    press(0.3, F1)
    press(0.3, F4)
    ev(0.2, TOUCH, 0, 1, HOLD_XY[1] * 512 + HOLD_XY[0])
    shot(0.8, "p26-touch-hold", "A finger held on the wide key (the soft-key row): the same hold by touch")
    ev(0.2, TOUCH, 2, 0, HOLD_XY[1] * 512 + HOLD_XY[0])
    press(0.3, F1)
    press(0.3, RETURN)                                         # PLAY, MOTION CALM (F3), then NEW again
    press(0.2, F3)
    ev(0.2, BTN, SHIFT, 1, 0); press(0.1, F1); ev(0.1, BTN, SHIFT, 0, 0)
    press(0.3, F4)
    ev(0.2, BTN, F6, 1, 0)
    shot(0.75, "p27-calm-hold-half", "MOTION CALM: the bar moves in three still steps, half seconds")
    ev(0.05, BTN, F6, 0, 0)
    press(0.3, F1)
    press(0.3, RETURN); press(0.2, F3)                         # MOTION FULL again
    return {
        "about": "PROJECT (ADR 0028): every new screen - the entry, the menu, SAVE AS, LOAD, each warning, the hold by key, "
                 "pad, touch and DATA, the result, UNDO, MOTION CALM. tools/preview/project_tour.py writes it.",
        "seconds": round(t + 0.5, 2),
        "expect": {"shots": [s for s, _ in SHOTS], "distinct_shots": len(SHOTS) - 2},
        "steps": steps,
    }

def sheet(shots_dir, out):
    from PIL import Image, ImageDraw, ImageFont
    build()
    cols, w, h, cap = 4, 480, 320, 44
    rows = (len(SHOTS) + cols - 1) // cols
    img = Image.new("RGB", (cols * (w + 16) + 16, rows * (h + cap + 16) + 70), (26, 7, 6))
    d = ImageDraw.Draw(img)
    try: font = ImageFont.truetype("DejaVuSans.ttf", 15); big = ImageFont.truetype("DejaVuSans-Bold.ttf", 24)
    except OSError: font = big = ImageFont.load_default()
    d.text((16, 18), "THE RED PANEL - PROJECT: new, save, save as, load, clear, hold to confirm (ADR 0028)", fill=(243, 233, 210), font=big)
    for i, (name, caption) in enumerate(SHOTS):
        x, y = 16 + (i % cols) * (w + 16), 70 + (i // cols) * (h + cap + 16)
        img.paste(Image.open(f"{shots_dir}/{name}.png").convert("RGB"), (x, y))
        words, line, lines = caption.split(), "", []
        for wd in words:
            if d.textlength(line + " " + wd, font=font) > w - 24 and line: lines.append(line); line = wd
            else: line = (line + " " + wd).strip()
        lines.append(line)
        for k, l in enumerate(lines[:2]): d.text((x, y + h + 4 + k * 19), (f"{i + 1}. " if k == 0 else "") + l, fill=(243, 233, 210), font=font)
    img.save(out)

if __name__ == "__main__":
    if sys.argv[1] == "script":
        s = build()
        with open(sys.argv[2], "w") as f:
            f.write("{ \"about\": " + json.dumps(s["about"]) + ",\n  \"seconds\": " + json.dumps(s["seconds"]) +
                    ",\n  \"expect\": " + json.dumps(s["expect"]) + ",\n  \"steps\": [\n" +
                    ",\n".join("    " + json.dumps(x) for x in s["steps"]) + " ] }\n")
    elif sys.argv[1] == "sheet":
        sheet(sys.argv[2], sys.argv[3])
