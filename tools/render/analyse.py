#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# THE RED PANEL – tools/render/analyse.py: measurements for sound design QA (numpy only).
#
#   python3 tools/render/analyse.py sounds [idx …]      every factory sound (or the given ones): 3 pitches x 2 velocities
#                                                       + note 60 / vel 0.8, pressure and random responses -> a table
#   python3 tools/render/analyse.py demo [seconds] [pattern] [fill_from]   a fresh project's PLAY through spring + leveller
#                                       (the demo, MOTM FULL, from row 1); with a pattern > 0, that pattern looped (song mode off)
#   python3 tools/render/analyse.py wav <in.f32> <out.wav> [channels]      16-bit WAV for listening
#   python3 tools/render/analyse.py tour [out.wav]     every sound: 3 notes at velocity 0.3, then 1.0 (build/listen/sounds-tour.wav)
# Renders with build/render/render (sh tools/render/build.sh first). Scratch files go to build/render/out/.
import os, subprocess, sys, struct
import numpy as np

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
REN = os.path.join(ROOT, "build/render/render")
OUT = os.path.join(ROOT, "build/render/out")
SR = 48000.0
os.makedirs(OUT, exist_ok=True)

def db(x): return 20.0 * np.log10(max(float(x), 1e-12))

def load(path, ch=2):
    a = np.fromfile(path, dtype="<f4")
    return a.reshape(-1, ch) if ch > 1 else a

def write_wav(path, x, ch=2):
    x = np.clip(np.asarray(x).reshape(-1), -1, 1)
    d = (x * 32767).astype("<i2").tobytes()
    with open(path, "wb") as f:
        f.write(b"RIFF" + struct.pack("<I", 36 + len(d)) + b"WAVEfmt " + struct.pack("<IHHIIHH", 16, 1, ch, int(SR), int(SR) * 2 * ch, 2 * ch, 16))
        f.write(b"data" + struct.pack("<I", len(d)) + d)

def render_sound(idx, note, vel, hold=0.2, total=3.0, press=0.0, prior=0):
    p = os.path.join(OUT, f"s{idx}_{note}_{vel}_{hold}_{press}_{prior}.f32")
    env = dict(os.environ, PRIOR=str(prior))
    subprocess.run([REN, "sound", str(idx), str(note), str(vel), str(hold), str(total), p, str(press)], check=True, env=env)
    return load(p)

def frames_rms(m, hop):
    n = len(m) // hop
    return np.sqrt(np.mean(m[: n * hop].reshape(n, hop) ** 2, axis=1) + 1e-30)

def centroid(seg):
    w = np.hanning(len(seg)); s = np.abs(np.fft.rfft(seg * w)); f = np.fft.rfftfreq(len(seg), 1 / SR)
    e = s ** 2
    return float((f * e).sum() / max(e.sum(), 1e-30))

def measure(x, note):
    """x: stereo, the note starts at frame 0"""
    pk = float(np.abs(x).max()); m = x.mean(axis=1)
    r = {"peak": db(pk)}
    if pk < 1e-5:
        r.update(rms=-200, atk=0, t60=0, c10=0, c100=0, c300=0, bright_ratio=0, partials=0, even=0, body=0, dc=0, clip=0)
        return r
    # 10 ms moving RMS at a 1 ms hop (shorter windows ride on the waveform of low notes)
    c2 = np.cumsum(np.r_[0, m ** 2]); n1 = (len(m) - 480) // 48
    env = np.sqrt(np.maximum((c2[np.arange(n1) * 48 + 480] - c2[np.arange(n1) * 48]) / 480, 1e-30))
    ip = int(np.argmax(env)); epk = env[ip]
    r["atk"] = float(np.argmax(env >= 0.9 * epk))             # ms to 90 % of the peak
    below = np.where(env[ip:] < epk * 1e-3)[0]
    r["t60"] = float(below[0]) if len(below) else float(len(env) - ip)   # ms from peak to -60 dB
    act = env[: ip + int(r["t60"]) + 1]
    # loudness: RMS of the loudest 300 ms window (what a meter would show for one note)
    w = 300
    cs = np.cumsum(np.r_[0, env ** 2])
    win = (cs[w:] - cs[:-w]) / w if len(env) > w else np.array([np.mean(env ** 2)])
    r["rms"] = db(np.sqrt(win.max()))
    # brightness vs loudness: centroid at +10 / +100 / +300 ms after the peak (40 ms windows)
    def cat(ms):
        a = (ip + ms) * 48; seg = m[a: a + 960]
        return centroid(seg) if len(seg) == 960 and np.sqrt(np.mean(seg ** 2)) > 1e-6 else 0.0
    r["c10"], r["c100"], r["c300"] = cat(10), cat(100), cat(300)
    # time to half centroid vs time to -6 dB (ms after the peak) – < 1: brightness goes first
    cts = []; t = 0
    c0 = cat(0); tc = None
    for ms in range(0, 1500, 2):
        c = cat(ms)
        if c == 0: break
        if c < c0 / 2 and tc is None: tc = ms
    l6 = np.where(env[ip:] < epk / 2)[0]
    tl = float(l6[0]) if len(l6) else 1e9
    # brightness when the level has fallen 20 dB, re. the brightness at the peak (< 1: the gate darkens as it closes)
    i20 = np.where(env[ip:] < epk * 0.1)[0]
    r["t20"] = float(i20[0]) if len(i20) else -1.0
    r["c20"] = cat(int(i20[0])) if len(i20) else 0.0
    r["c0"] = c0
    r["bdrop"] = r["c20"] / max(c0, 1e-9) if c0 > 0 else 0.0
    r["tc"] = tc if tc is not None else -1
    r["tl6"] = tl
    r["bright_ratio"] = (tc / tl) if (tc is not None and tl > 0) else 99.0
    # harmonic content: 85 ms Hann window starting 15 ms after the peak
    a = (ip + 15) * 48; seg = m[a: a + 4096]
    if len(seg) < 4096: seg = np.r_[seg, np.zeros(4096 - len(seg))]
    S = np.abs(np.fft.rfft(seg * np.hanning(4096))); f = np.fft.rfftfreq(4096, 1 / SR)
    f0 = 440.0 * 2 ** ((note - 69) / 12.0)
    hs = []
    for k in range(1, 41):
        fk = k * f0
        if fk > 20000: break
        b = int(round(fk / (SR / 4096)))
        hs.append(S[max(b - 2, 0): b + 3].max())
    hs = np.array(hs); top = S.max()
    r["partials"] = int((hs > top * 0.01).sum())               # harmonics within 40 dB of the strongest line
    odd = (hs[0::2] ** 2).sum(); even = (hs[1::2] ** 2).sum()
    r["even"] = db(np.sqrt(even / max(odd, 1e-30)))            # even vs odd harmonic energy, dB
    # body: energy NOT on harmonics (wood modes, FM sidebands, noise), dB re. the harmonic energy
    mask = np.zeros(len(S), bool)
    for k in range(1, 200):
        b = int(round(k * f0 / (SR / 4096)))
        if b >= len(S): break
        mask[max(b - 3, 0): b + 4] = True
    r["body"] = db(np.sqrt((S[~mask] ** 2).sum() / max((S[mask] ** 2).sum(), 1e-30)))
    r["dc"] = db(abs(x.mean(axis=0)).max() / pk) if pk > 0 else -200
    r["clip"] = int((np.abs(x) >= 0.999).sum())
    return r

FIELDS = ["peak", "rms", "atk", "t60", "c10", "c100", "c300", "tc", "tl6", "partials", "even", "body", "dc", "clip"]

def names():
    out = subprocess.run([REN, "list"], capture_output=True, text=True, check=True).stdout
    return [(l.split("\t")[1], int(l.split("\t")[2])) for l in out.strip().split("\n")]

def sounds(sel=None):
    nm = names()
    sel = sel or range(len(nm))
    print("idx name        note vel  peak   rms   atk   t60   c10   c100  c300   t20 bdrop parts even  body  dc    clip | press(dB,dc) rnd(diff)")
    for i in sel:
        for note in (48, 60, 72):
            for vel in (0.5, 1.0) if note != 60 else (0.5, 0.8, 1.0):
                x = render_sound(i, note, vel)
                r = measure(x, note + nm[i][1])
                extra = ""
                if note == 60 and vel == 0.8:
                    xp = render_sound(i, note, vel, press=1.0); rp_ = measure(xp, note + nm[i][1])
                    cs_ = [measure(render_sound(i, note, vel, prior=k), note + nm[i][1]) for k in range(4)]
                    cc = np.array([c["c10"] for c in cs_]); pp = np.array([c["peak"] for c in cs_])
                    d = 100.0 * cc.std() / max(cc.mean(), 1e-9)
                    extra = f"| {rp_['rms'] - r['rms']:+5.1f},{rp_['c10'] - r['c10']:+6.0f}  {d:5.1f}%/{pp.max() - pp.min():4.1f}dB"
                print(f"{i:3d} {nm[i][0]:<11s} {note:3d} {vel:3.1f} {r['peak']:6.1f} {r['rms']:6.1f} {r['atk']:4.0f} {r['t60']:5.0f} "
                      f"{r['c10']:5.0f} {r['c100']:5.0f} {r['c300']:5.0f} {r.get('t20',0):5.0f} {r.get('bdrop',0):4.2f} "
                      f"{r['partials']:4d} {r['even']:5.1f} {r['body']:5.1f} {r['dc']:6.1f} {r['clip']:3d} {extra}", flush=True)

def demo(secs=17.8, pattern=0, fill=0.0):
    px = os.path.join(OUT, f"demo{pattern}")
    env = dict(os.environ, SONG="0") if pattern else None
    subprocess.run([REN, "demo", str(secs), px, str(pattern), str(fill)], check=True, env=env)
    mix = load(px + ".mix.f32"); pre = load(px + ".pre.f32"); gr = load(px + ".gr.f32", 1); dry = load(px + ".dry.f32")
    snd = load(px + ".send.f32", 1)
    write_wav(px + ".wav", mix)
    skip = int(1.0 * SR)                                      # ignore the first second for integrated values
    m = mix[skip:]
    print(f"mix: RMS {db(np.sqrt(np.mean(m ** 2))):6.1f} dBFS  peak {db(np.abs(mix).max()):5.1f}  pre-clip peak {db(np.abs(pre).max()):5.1f} dBFS"
          f"  samples over the knee (0.9) {(np.abs(pre) > 0.9).sum()}")
    l, r = m[:, 0], m[:, 1]
    print(f"     L {db(np.sqrt(np.mean(l ** 2))):6.1f}  R {db(np.sqrt(np.mean(r ** 2))):6.1f}  L/R corr {np.corrcoef(l, r)[0, 1]:.2f}"
          f"  side/mid {db(np.sqrt(np.mean((l - r) ** 2)) / np.sqrt(np.mean((l + r) ** 2))):6.1f} dB  DC {db(abs(m.mean(axis=0)).max()):6.1f}")
    g = gr[int(skip / 32):]
    print(f"gain reduction: mean {g.mean():4.1f} dB, median {np.median(g):4.1f}, 10..90 % {np.percentile(g, 10):4.1f}..{np.percentile(g, 90):4.1f}, max {g.max():4.1f}")
    print(f"dry: RMS {db(np.sqrt(np.mean(dry[skip:] ** 2))):6.1f} peak {db(np.abs(dry).max()):5.1f}; send RMS {db(np.sqrt(np.mean(snd[skip:] ** 2))):6.1f}")
    nm = ["T1", "T2", "T3", "T4", "T5", "T6", "T7", "T8"]
    for t in range(8):
        x = load(px + f".trk{t}.f32")[skip:]
        mm = x.mean(axis=1)
        print(f"  track {t + 1}: RMS {db(np.sqrt(np.mean(x ** 2))):6.1f}  peak {db(np.abs(x).max()):6.1f}  pan(L-R) {db(np.sqrt(np.mean(x[:, 0] ** 2))) - db(np.sqrt(np.mean(x[:, 1] ** 2))):+5.1f} dB"
              f"  centroid {centroid(mm[: 1 << 18] if len(mm) >= 1 << 18 else mm):6.0f} Hz")
    # loudness over time (1 s windows)
    e = frames_rms(m.mean(axis=1), int(SR))
    print("1 s RMS:", " ".join(f"{db(v):.0f}" for v in e))

if __name__ == "__main__":
    a = sys.argv[1:]
    if not a: print(__doc__ or open(__file__).read().split("import")[0]); sys.exit(2)
    if a[0] == "sounds": sounds([int(v) for v in a[1:]] or None)
    elif a[0] == "demo": demo(float(a[1]) if len(a) > 1 else 17.8, int(a[2]) if len(a) > 2 else 0, float(a[3]) if len(a) > 3 else 0.0)
    elif a[0] == "wav": write_wav(a[2], load(a[1], int(a[3]) if len(a) > 3 else 2), int(a[3]) if len(a) > 3 else 2)

def trace(idx, note=60, vel=0.8, hold=0.2, total=2.0, press=0.0):
    """level and centroid over time for one note: what a pluck does"""
    x = render_sound(idx, note, vel, hold, total, press); m = x.mean(axis=1)
    pk = np.abs(m).max()
    print(f"sound {idx} note {note} vel {vel}: peak {db(np.abs(x).max()):.1f} dBFS")
    for ms in list(range(0, 50, 2)) + list(range(50, 300, 25)) + list(range(300, int(total * 1000) - 50, 150)):
        a = ms * 48; seg = m[a: a + 480]
        if len(seg) < 480: break
        r = np.sqrt(np.mean(seg ** 2))
        print(f"  {ms:5d} ms  {db(r):6.1f} dB  centroid {centroid(m[a: a + 960]) if len(m[a:a+960]) == 960 else 0:6.0f} Hz")

if __name__ == "__main__" and len(sys.argv) > 1 and sys.argv[1] == "trace":
    a = sys.argv[2:]
    trace(int(a[0]), int(a[1]) if len(a) > 1 else 60, float(a[2]) if len(a) > 2 else 0.8, float(a[3]) if len(a) > 3 else 0.2,
          float(a[4]) if len(a) > 4 else 2.0, float(a[5]) if len(a) > 5 else 0.0)

def spectrum(idx, note=60, vel=0.8, at_ms=100, hold=0.5, total=0.6):
    """harmonic levels (dB re. the strongest) + the strongest non-harmonic peaks, at_ms after the note"""
    x = render_sound(idx, note, vel, hold, total).mean(axis=1)
    a = int(at_ms * 48); seg = x[a: a + 8192]
    S = np.abs(np.fft.rfft(seg * np.hanning(len(seg)))); f = np.fft.rfftfreq(len(seg), 1 / SR); top = S.max()
    f0 = 440.0 * 2 ** ((note - 69) / 12.0); bw = SR / len(seg)
    hs = [db(S[max(int(round(k * f0 / bw)) - 2, 0): int(round(k * f0 / bw)) + 3].max() / top) for k in range(1, 17)]
    print("harmonics 1..16:", " ".join(f"{h:4.0f}" for h in hs))
    mask = np.zeros(len(S), bool)
    for k in range(1, 400):
        b = int(round(k * f0 / bw)); mask[max(b - 4, 0): b + 5] = True
    T = S.copy(); T[mask] = 0
    pk = [i for i in range(2, len(T) - 2) if T[i] > T[i - 1] and T[i] >= T[i + 1] and T[i] > top * 0.01]
    pk = sorted(pk, key=lambda i: -T[i])[:8]
    print("non-harmonic peaks:", ", ".join(f"{f[i]:.0f} Hz {db(T[i] / top):.0f}" for i in sorted(pk)))

if __name__ == "__main__" and len(sys.argv) > 1 and sys.argv[1] == "spec":
    a = sys.argv[2:]
    spectrum(int(a[0]), int(a[1]) if len(a) > 1 else 60, float(a[2]) if len(a) > 2 else 0.8, float(a[3]) if len(a) > 3 else 100)

def quick(idx, notes=(48, 60, 72), vel=0.8, hold=0.2):
    """one line per note: the numbers that matter while voicing (use with OVR / ROUTES)"""
    nm = names()
    for note in notes:
        x = render_sound(idx, note, vel, hold, 3.0)
        r = measure(x, note + nm[idx][1])
        print(f"{nm[idx][0]:<11s} {note:3d} pk {r['peak']:6.1f} rms {r['rms']:6.1f} atk {r['atk']:3.0f} t20 {r.get('t20',0):4.0f} t60 {r['t60']:5.0f} "
              f"c0 {r.get("c0",0):5.0f}->{r.get('c20',0):5.0f} ({r.get('bdrop',0):4.2f}) parts {r['partials']:2d} even {r['even']:5.1f} body {r['body']:5.1f}")

if __name__ == "__main__" and len(sys.argv) > 1 and sys.argv[1] == "quick":
    a = sys.argv[2:]
    quick(int(a[0]), tuple(int(v) for v in a[1].split(",")) if len(a) > 1 else (48, 60, 72), float(a[2]) if len(a) > 2 else 0.8,
          float(a[3]) if len(a) > 3 else 0.2)

def wavstats(path, t0=1.5, t1=8.0):
    """level of a WAV that sdk/tools/wasmtest.mjs wrote (the real firmware), between t0 and t1 seconds"""
    d = open(path, "rb").read()
    i = 12; fmt = None; data = None
    while i < len(d):
        cid, sz = d[i:i + 4], struct.unpack("<I", d[i + 4:i + 8])[0]
        if cid == b"fmt ": fmt = struct.unpack("<HHIIHH", d[i + 8:i + 24])
        if cid == b"data": data = d[i + 8:i + 8 + sz]
        i += 8 + sz + (sz & 1)
    tag, ch, sr, _, _, bits = fmt
    x = np.frombuffer(data, "<f4" if tag == 3 else "<i2").astype(np.float64)
    if tag != 3: x /= 32768.0
    x = x.reshape(-1, ch)[int(t0 * sr): int(t1 * sr)]
    print(f"{path}: {sr} Hz, {t0}..{t1} s: RMS {db(np.sqrt(np.mean(x ** 2))):.1f} dBFS, peak {db(np.abs(x).max()):.1f} dBFS, "
          f"L/R corr {np.corrcoef(x[:, 0], x[:, 1])[0, 1]:.2f}")

if __name__ == "__main__" and len(sys.argv) > 1 and sys.argv[1] == "wavstats":
    wavstats(sys.argv[2], *(float(v) for v in sys.argv[3:5]))

# each sound's own register (the notes the demo / a player would use) for the level balance
REG = {0: (45, 50, 57), 1: (57, 62, 64), 2: (74, 79, 81), 3: (36, 38, 45), 4: (62, 69, 76), 5: (74, 79, 84), 6: (55, 62, 69),
       7: (38, 50, 62), 8: (48, 60, 72), 9: (60, 72, 84), 10: (62, 74, 86), 11: (48, 60, 72), 12: (48, 60, 72), 13: (36, 48, 60),
       14: (48, 60, 72), 15: (48, 60, 72), 16: (48, 60, 72), 17: (48, 60, 72), 18: (36, 48, 60),
       19: (30, 42, 48), 20: (30, 42, 48), 21: (30, 42, 48)}   # the acid sounds: F#1, F#2, C3 (notes/acid.md)

def balance():
    nm = names()
    print("idx name        peak vel 0.8 (min..max over its register)  rms(300 ms)")
    for i in range(len(nm)):
        pk = []; rm = []
        for n in REG.get(i, (48, 60, 72)):
            r = measure(render_sound(i, n, 0.8), n + nm[i][1]); pk.append(r["peak"]); rm.append(r["rms"])
        print(f"{i:3d} {nm[i][0]:<11s} {np.mean(pk):6.1f} ({min(pk):6.1f}..{max(pk):6.1f})   {np.mean(rm):6.1f}")

if __name__ == "__main__" and len(sys.argv) > 1 and sys.argv[1] == "balance":
    balance()

# the level targets of notes/sound-qa.md: plucks by their peak (velocity 0.8, own register), sustained sounds by RMS
TARGET = {0: ("pk", -7.0), 1: ("pk", -7.0), 2: ("pk", -6.0), 3: ("pk", -9.0), 4: ("pk", -7.5), 5: ("pk", -7.5), 6: ("rms", -17.5),
          7: ("rms", -22.0), 8: ("rms", -19.5), 9: ("rms", -20.0), 10: ("pk", -7.0), 11: ("pk", -7.5), 12: ("rms", -18.5),
          13: ("pk", -10.0), 14: ("pk", -7.5), 15: ("pk", -7.5), 16: ("pk", -7.0), 17: ("pk", -7.5), 18: ("rms", -18.5),
          19: ("pk", -9.0), 20: ("pk", -9.0), 21: ("pk", -9.0)}   # the acid sounds: level with LOG BASS

def autolevel(apply=False):
    """suggest (and with apply, write into data/factory/sounds.txt, ADR 0026) the LEVEL that puts each sound on its target"""
    import re
    nm = names(); src = os.path.join(ROOT, "data/factory/sounds.txt"); lines = open(src).read().split("\n")
    def block(name):                                   # the lines of `sound <name>`: [first, end)
        a = next(k for k, l in enumerate(lines) if l.strip() == "sound " + name)
        b = next((k for k in range(a + 1, len(lines)) if lines[k] and not lines[k].startswith((" ", "#"))), len(lines))
        return a, b
    ia, ib = 0, next(k for k, l in enumerate(lines) if l.startswith("sound "))
    init_lv = next((float(l.split()[1]) for l in lines[ia:ib] if l.split()[:1] == ["level"]), 0.8)
    for i in range(len(nm)):
        kind, tgt = TARGET[i]
        v = [measure(render_sound(i, n, 0.8), n + nm[i][1]) for n in REG.get(i, (48, 60, 72))]
        now = np.mean([r["peak" if kind == "pk" else "rms"] for r in v])
        a, b = block(nm[i][0])
        k = next((k for k in range(a + 1, b) if lines[k].split()[:1] == ["level"]), None)
        lv = float(lines[k].split()[1]) if k is not None else init_lv
        new = min(1.0, round(lv * 10 ** ((tgt - now) / 40.0), 2))
        print(f"{i:3d} {nm[i][0]:<11s} {kind} {now:6.1f} -> {tgt:6.1f}: level {lv:.2f} -> {new:.2f}")
        if apply and abs(new - lv) >= 0.015:
            if k is not None: lines[k] = re.sub(r"level\s+\S+", "level %g" % new, lines[k])
            else: lines.insert(a + 1, "  level %g" % new)
    if apply: open(src, "w").write("\n".join(lines))

if __name__ == "__main__" and len(sys.argv) > 1 and sys.argv[1] == "autolevel":
    autolevel(len(sys.argv) > 2 and sys.argv[2] == "apply")

# the sounds tour for the owner's listening (build/listen/sounds-tour.wav): every factory sound, its three register notes
# at velocity 0.3, then the same three at 1.0; dry voice (no spring, no leveller), mono (L+R)/2, 16-bit / 48 kHz
SUSTAINED = (6, 7, 8, 12, 18)
def tour(path):
    nm = names(); out = []; t = 0.0; table = []
    for i in range(len(nm)):
        sus = i in SUSTAINED
        step, hold, gap = (0.7, 0.4, 0.6) if sus else (0.42, 0.2, 0.6)
        notes = REG.get(i, (48, 60, 72)); start = t
        for k, (v, n) in enumerate([(v, n) for v in (0.3, 1.0) for n in notes]):
            x = render_sound(i, n, v, hold, 2.0).mean(axis=1)
            a = int((t + k * step) * SR)
            if len(out) < a + len(x): out.extend([0.0] * (a + len(x) - len(out)))
            seg = np.asarray(out[a: a + len(x)]) + x; out[a: a + len(x)] = seg.tolist()
        t += 6 * step + gap
        table.append((start, start + 3 * step, nm[i][0]))
    y = np.asarray(out[: int(t * SR)])
    write_wav(path, y, 1)
    print(f"{path}: {len(y) / SR:.1f} s, peak {db(np.abs(y).max()):.1f} dBFS")
    for s, l, n in table: print(f"  {s:5.1f} s  {n:<11s} (velocity 1.0 from {l:5.1f} s)")

if __name__ == "__main__" and len(sys.argv) > 1 and sys.argv[1] == "tour":
    tour(sys.argv[2] if len(sys.argv) > 2 else os.path.join(ROOT, "build/listen/sounds-tour.wav"))
