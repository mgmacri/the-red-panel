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

CHIP = (300, 208)                 # rp_ui.c: the PROJECT chip in the legend strip (fixed place, every page)
REC, MENU, K1, K6 = 21, 19, 10, 15
ENC_B = 5

def line(dt, i): ev(dt, PAD, i, 1, 0.8); ev(0.06, PAD, i, 0, 0)   # the list's lines are pads 1-8

def build():
    press(0.0, PLAY)                                           # the test project plays: the actions stop it
    shot(0.4, "p01-play-chip", "PLAY: the PROJECT chip, bottom right, on every page")
    press(0.2, K1)
    shot(0.3, "p02-sound-chip", "SOUND: the same chip in the same place")
    press(0.2, K6)
    ev(0.2, BTN, SHIFT, 1, 0)
    shot(0.3, "p03-seq-shift", "SEQ, SHIFT held: the chip says its key, REC (SHIFT + REC opens PROJECT from any page)")
    tap(0.1, *CHIP)                                            # (a tap while SHIFT is held: SHIFT does not latch)
    ev(0.1, BTN, SHIFT, 0, 0)
    shot(0.3, "p04-section", "PROJECT: the name, slot and state on top; eight plain lines; what the chosen one does below")
    line(0.2, 1)
    shot(0.3, "p05-saveas", "SAVE AS: slot 1-7, the name (12 characters), a keyboard for touch")
    for c in "GROOVE":
        x, y = key_xy(c); tap(0.15, x, y)
    shot(0.3, "p06-saveas-named", "SAVE AS: GROOVE typed with taps (encoders, DATA and pads work too)")
    press(0.2, F6)
    shot(0.25, "p07-saved", "SAVED: the toast names slot and project; the top says SAVED IN ITS SLOT")
    press(0.6, OCT_UP)                                         # a change: the chip's star
    shot(0.2, "p08-unsaved", "A change after saving: PROJECT * (a star and a pencil tip) on the chip, UNSAVED on top")
    line(0.3, 2)
    shot(0.3, "p09-load", "LOAD: the slots with names, EMPTY ones, the factory demo")
    press(0.2, F6)
    shot(0.3, "p10-warn-load", "LOAD over unsaved changes: the warning (CANCEL first)")
    press(0.3, F1); press(0.3, F1)                             # CANCEL, then BACK to the list
    line(0.4, 4)
    shot(0.3, "p11-warn-new", "NEW (BLANK): everything resets but MOTION, MIDI mode and the slots; every track INIT")
    ev(0.2, BTN, F6, 1, 0)
    shot(0.75, "p12-hold-half", "Holding the wide key: the bar fills, KEEP HOLDING counts down (half way)")
    ev(0.05, BTN, F6, 0, 0)
    shot(0.2, "p13-let-go", "Let go too soon: nothing done, the state line says so")
    ev(0.3, BTN, F6, 1, 0)
    ev(1.7, BTN, F6, 0, 0)
    shot(0.2, "p14-done-new", "Held 1.5 s: done once. The result stays, with OK and UNDO")
    press(0.4, F1)
    press(0.2, K1)
    shot(0.3, "p15-new-sound", "The blank project on SOUND: INIT on every track, F6 INIT for one track")
    press(0.3, MENU)                                           # MENU opens PROJECT too
    press(0.3, F6)                                             # UNDO the NEW
    shot(0.2, "p16-undone", "UNDO on the list: the project is back (F6 again = REDO)")
    line(0.4, 5)
    shot(0.3, "p17-warn-clear-patterns", "CLEAR ALL PATTERNS: every trig and lock and the song; sounds stay")
    press(0.3, F1)
    line(0.3, 6)
    shot(0.3, "p18-warn-clear-tracks", "CLEAR ALL TRACKS: every sound back to INIT; notes stay")
    for _ in range(6): ev(0.06, ENC, DATA, 0, 1)
    shot(0.2, "p19-turn-half", "No hold needed: DATA turned right fills the bar (6 of 12)")
    for _ in range(6): ev(0.06, ENC, DATA, 0, 1)
    shot(0.2, "p20-turn-full", "Full: one press of DATA, ENTER or the key does it (FOCUS: one knob, one button)")
    press(0.2, DATA_PUSH)
    shot(0.3, "p21-done-clear-tracks", "Done: the sequencer stopped; UNDO brings the sounds back")
    press(0.3, F6)
    line(0.4, 1)                                               # SAVE AS into slot 2 (empty), then back onto slot 1
    tap(0.2, 10 + 66 + 30, 80)
    press(0.2, F6)
    line(0.4, 1)
    tap(0.2, 10 + 30, 80)
    press(0.2, F6)
    shot(0.3, "p22-warn-replace", "REPLACE SLOT 1: this cannot be undone - said plainly")
    ev(0.2, PAD, 15, 1, 0.8)
    shot(0.8, "p23-pad-hold", "Holding pad 16 does the same")
    ev(0.9, PAD, 15, 0, 0)
    press(0.3, F1)
    line(0.3, 4)
    ev(0.2, TOUCH, 0, 1, HOLD_XY[1] * 512 + HOLD_XY[0])
    shot(0.8, "p24-touch-hold", "A finger held on the wide key (the soft-key row): the same hold by touch")
    ev(0.2, TOUCH, 2, 0, HOLD_XY[1] * 512 + HOLD_XY[0])
    press(0.3, F1)
    press(0.3, F1)                                             # BACK: to the page it came from (SOUND)
    shot(0.3, "p25-back", "BACK (F1 or RETURN): the page it came from")
    for _ in range(40): ev(0.02, ENC, ENC_B, 0, 1)             # B browses to the library's end: INIT
    shot(0.3, "p26-browse-init", "B browses the sounds; INIT is the last of the library")
    press(0.3, F6)
    shot(0.2, "p27-init-sure", "SOUND F6 INIT: asks first (SURE?), as the small clears do; again = UNDO")
    press(0.3, F1)
    press(0.3, RETURN); press(0.2, F3)                         # PLAY, MOTION CALM (F3), then NEW again
    ev(0.2, BTN, SHIFT, 1, 0); press(0.1, REC); ev(0.1, BTN, SHIFT, 0, 0)
    line(0.3, 4)
    ev(0.2, BTN, F6, 1, 0)
    shot(0.75, "p28-calm-hold-half", "MOTION CALM: the bar moves in three still steps, half seconds")
    ev(0.05, BTN, F6, 0, 0)
    press(0.3, F1); press(0.3, F1)
    press(0.3, F3)                                             # MOTION FULL again
    return {
        "about": "PROJECT (ADR 0028): the chip on every page, SHIFT + REC, MENU, the section's list, SAVE AS, LOAD, each warning, "
                 "the hold by key, pad, touch and DATA, the result, UNDO, INIT, MOTION CALM. tools/preview/project_tour.py writes it.",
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
