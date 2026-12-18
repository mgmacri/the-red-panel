# SPDX-License-Identifier: GPL-3.0-or-later
# THE RED PANEL – flash check (review R02, NFR-A11Y-003 / -010). Used by tests/a11y/flash-check.sh.
#
#   python3 tests/a11y/flash_check.py script <out.json> <full|calm> [seconds] [interval_ms]
#       writes a wasmtest script: PLAY (a fresh project: the demo MOTM FULL from song row 1, 95.9 BPM) on the PLAY
#       page and a screenshot every interval_ms for `seconds` (calm: F3 MOTION is pressed first, so the run is in MOTION CALM)
#   python3 tests/a11y/flash_check.py check <shot dir> <full|calm> [interval_ms]
#       measures the mean luminance of the regions below in every shot and counts bright <-> dark cycles
#   python3 tests/a11y/flash_check.py model
#       the smoothing helper (rpui_calm, same constants) on hostile inputs (square waves to 25 Hz, noise, 1/64
#       retrigs) at 31 / 60 / 120 fps and a jittery frame clock: at most 2 cycles in any 1 s window, by construction
#
# A REVERSAL is a move of at least SWING away from the last extreme against the direction before it (a swing
# detector: SWING = the larger of MIN_SWING luminance units of 255 and 15 % of the region's range over the run, so
# a ripple is not counted but a small flash is); a CYCLE (bright -> dark -> bright) is two reversals.
# The limit (WCAG 2.3.1 general flash, SRS NFR-A11Y-003): at most 2 cycles in ANY 1 s window in FULL; in CALM at
# most 1 cycle in the whole run (the still pose changes between "idle" and "playing" only).
# The shot interval (default 50 ms) is shorter than the 100 ms asked for, so a 4-5 Hz flicker cannot alias away.
import json, os, sys

REGIONS = {                                      # (x0, y0, x1, y1), inclusive-exclusive, display pixels
  # PLAY: rpw_possum(374, 100, 88). The mouth box sits on the gape of the authored opossum (ADR 0027, fourth drawing:
  # the first drawing's side view again, facing left, with the see-through mouth: the box sees the light jaw drop
  # away and the ground open up between the jaws): its mean luminance falls ~71 units of 255, monotonically, from
  # mood 0 to 1. It was (387, 124, 411, 148) for the third drawing, (382, 120, 406, 144) for the second, (386, 140,
  # 410, 164) for the first and (400, 140, 436, 188) for the front-on cartoon; the mouth moved with each drawing.
  "possum-mouth": (386, 139, 410, 163),
  "possum-whole": (374, 100, 472, 189),
  "lpg-lamp":     (331, 113, 362, 144),          # PLAY: rpw_led(346, 128, 13) – the vactrol lamp
  "header-possum": (442, 2, 478, 35),            # header: rpw_possum(442, 2, 32) – the header's mascot (on every page)
  "header-mouth": (444, 14, 454, 24),            # … its gape: ~54 units from mood 0 to 1 (was (450, 16, 460, 26), (445, 18, 455, 28), (444, 16, 454, 26))
}
MIN_SWING = 1.5
F_LIMIT, C_LIMIT = 2, 1
PLAY, F3 = 23, 2


def make_script(path, mode, seconds=8.0, interval_ms=50):
  steps = []
  t = 0.10
  if mode == "calm":
    steps += [{"t": t, "ev": [3, F3, 1, 0]}, {"t": t + 0.05, "ev": [3, F3, 0, 0]}]
  t = 0.25
  steps += [{"t": t, "ev": [3, PLAY, 1, 0]}, {"t": t + 0.05, "ev": [3, PLAY, 0, 0]}]
  n = int(seconds * 1000 / interval_ms)
  start = 0.5
  for i in range(n):
    steps.append({"t": round(start + i * interval_ms / 1000.0, 3), "shot": "f%03d" % i})
  json.dump({"about": "flash check (%s): the demo on PLAY, a shot every %d ms" % (mode, interval_ms),
             "seconds": round(start + seconds + 0.3, 2), "steps": steps}, open(path, "w"), separators=(",", ":"))


def luminance(img, box):
  x0, y0, x1, y1 = box
  b = img.crop(box).tobytes()
  s = 0.0
  for i in range(0, len(b), 3):
    s += 0.2126 * b[i] + 0.7152 * b[i + 1] + 0.0722 * b[i + 2]
  return s / ((x1 - x0) * (y1 - y0))


def cycles(series):
  """sample indices where a cycle completes (every second reversal), and the region's range"""
  rng = max(series) - min(series)
  d = max(MIN_SWING, 0.15 * rng)
  hi = lo = series[0]
  dirn, revs, done = 0, 0, []               # dirn: +1 rising (hi is the running peak), -1 falling (lo the trough)
  for i, v in enumerate(series):
    hi, lo = max(hi, v), min(lo, v)
    if dirn >= 0 and v <= hi - d:             # a fall of d from the peak
      if dirn > 0:
        revs += 1
        if revs % 2 == 0: done.append(i)
      dirn, lo = -1, v
    elif dirn <= 0 and v >= lo + d:           # a rise of d from the trough
      if dirn < 0:
        revs += 1
        if revs % 2 == 0: done.append(i)
      dirn, hi = 1, v
  return done, rng


def check(shot_dir, mode, interval_ms=50):
  from PIL import Image
  names = sorted(f for f in os.listdir(shot_dir) if f.startswith("f") and f.endswith(".png"))
  if not names:
    print("FAIL no shots in", shot_dir); return 1
  series = {k: [] for k in REGIONS}
  for n in names:
    img = Image.open(os.path.join(shot_dir, n)).convert("RGB")
    for k, box in REGIONS.items():
      series[k].append(luminance(img, box))
  secs = len(names) * interval_ms / 1000.0
  per_window = max(1, int(round(1000.0 / interval_ms)))
  bad = 0
  for k, s in series.items():
    done, rng = cycles(s)
    worst = 0
    for i in range(len(s)):
      worst = max(worst, sum(1 for d in done if i <= d < i + per_window))
    jump = max((abs(s[i + 1] - s[i]) for i in range(len(s) - 1)), default=0.0)
    if mode == "full":
      ok = worst <= F_LIMIT
      lim = "max %d in any 1 s" % F_LIMIT
    else:
      ok = len(done) <= C_LIMIT
      lim = "max %d in the run" % C_LIMIT
    bad += 0 if ok else 1
    print("%s %-6s %-14s cycles %2d in %.1f s = %.2f /s, worst 1 s window %d (%s); range %.1f, biggest step %.1f" %
          ("PASS" if ok else "FAIL", mode, k, len(done), secs, len(done) / secs, worst, lim, rng, jump))
  return 1 if bad else 0


def model():
  """rpui_calm (rp_ui.c) re-done in Python with the same constants, fed with hostile inputs at several frame rates
  (incl. jittery ones). Counts the turns of the OUTPUT and the cycles in every 1 s window: must be <= 2."""
  import math, random
  ATT, REL, TURN, HYST = 180.0, 350.0, 300, 0.03

  def run(inp, frame_ms):
    x = y = inp(0); t = t_turn = 0; dirn = 0; out = []; now = 0
    while now < 20000:
      now += frame_ms()
      i = min(1.0, max(0.0, inp(now)))
      dt = min(2000, now - t); t = now
      if dt:
        tau = ATT if i > x else REL
        x += (i - x) * (1.0 - 2.0 ** (-dt / (tau * 0.693147)))
      d = x - y
      want = 1 if d > 0 else (-1 if d < 0 else 0)
      if want:
        if want == dirn: y = x
        elif now - t_turn >= TURN and (abs(d) > HYST or x < 0.005):
          dirn = want; t_turn = now; y = x; out.append(now)
    return out

  rnd = random.Random(7)
  inputs = {
    "square %g Hz" % f: (lambda f: lambda t: 1.0 if (t * f / 1000.0) % 1.0 < 0.5 else 0.0)(f) for f in (0.5, 1, 2, 3, 4, 7, 12, 25)
  }
  inputs["108 BPM 16ths, pluck"] = lambda t: math.exp(-((t % 138.9) / 60.0))
  inputs["retrig 1/64"] = lambda t: math.exp(-((t % 34.7) / 15.0))
  noise = [rnd.random() for _ in range(25000)]
  inputs["white noise"] = lambda t: noise[int(t) % 25000]
  inputs["bursts"] = lambda t: (1.0 if (t // 37) % 3 == 0 else 0.0) if (t // 700) % 2 else 0.0
  rates = {"31 fps": lambda: 32, "60 fps": lambda: 16, "120 fps": lambda: 8, "jitter 5-90 ms": lambda: rnd.randint(5, 90)}
  bad = 0
  for name, f in inputs.items():
    for rn, fr in rates.items():
      turns = run(f, fr)
      worst = 0
      for a in range(0, 20000, 10):
        n = sum(1 for tt in turns if a <= tt < a + 1000)
        worst = max(worst, n // 2)
      bad += worst > F_LIMIT
      if rn == "31 fps" or worst > F_LIMIT:
        print("%s model  %-22s %-15s worst 1 s window: %d cycles (%d turns in 20 s)" %
              ("PASS" if worst <= F_LIMIT else "FAIL", name, rn, worst, len(turns)))
  print("%s model: %d inputs x %d frame rates" % ("PASS" if not bad else "FAIL", len(inputs), len(rates)))
  return 1 if bad else 0


if __name__ == "__main__":
  if len(sys.argv) >= 2 and sys.argv[1] == "model":
    sys.exit(model())
  if len(sys.argv) >= 4 and sys.argv[1] == "script":
    make_script(sys.argv[2], sys.argv[3], float(sys.argv[4]) if len(sys.argv) > 4 else 8.0,
                int(sys.argv[5]) if len(sys.argv) > 5 else 50)
    sys.exit(0)
  if len(sys.argv) >= 4 and sys.argv[1] == "check":
    sys.exit(check(sys.argv[2], sys.argv[3], int(sys.argv[4]) if len(sys.argv) > 4 else 50))
  print(__doc__ if __doc__ else "usage: see the top of this file"); sys.exit(2)
