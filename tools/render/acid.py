#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# THE RED PANEL – tools/render/acid.py: measurements for the acid sounds (notes/acid.md). numpy only.
#
#   python3 tools/render/acid.py osc [note]                 oscillator recipes, gate held wide open: harmonics within 30 dB to 4 kHz
#   python3 tools/render/acid.py sweep <idx> [note vel]     the resonant peak's trajectory of one note (5 ms hop)
#   python3 tools/render/acid.py table [idx …]              plain / accent / slide: sweep start, end, time to half, level
#   python3 tools/render/acid.py decay <idx> [note]         sweep time vs RP_LPG_DECAY
#   python3 tools/render/acid.py memory <idx> [note]        repeated accents: does the vactrol open further?
#   python3 tools/render/acid.py listen                     build/listen/acid-notes.wav, acid-a03.wav, acid-dry.wav
#   python3 tools/render/acid.py sawfid [note]              the additive saw vs an ideal 1/n saw, by FOLD (dB per harmonic)
# OVR / ROUTES (render.c) work on every command. Renders with build/render/render (sh tools/render/build.sh).
import os, subprocess, sys
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from analyse import REN, OUT, SR, db, load, write_wav, names

def notes(idx, total, evs, env=None):
    """evs: (t_s, note, vel, len_s, flags) – flags 1 = SLIDE, 2 = ACCENT; mono result"""
    p = os.path.join(OUT, f"acid_{idx}_{abs(hash((total, tuple(evs), str(env)))) % 10**9}.f32")
    e = dict(os.environ); e.update(env or {})
    subprocess.run([REN, "notes", str(idx), str(total), p] + [f"{t}:{n}:{v}:{l}:{f}" for t, n, v, l, f in evs], check=True, env=e)
    return load(p).mean(axis=1)

# ---- the resonant peak ----------------------------------------------------------------------------------------------
NFFT, WIN, HOP = 8192, 2048, 240                   # 43 ms Hann (zero padded), 5 ms hop
BANDS = 80.0 * 2.0 ** (np.arange(0, 7.0 * 6 + 1) / 6.0)    # 1/6-octave band centres 80 Hz .. 10 kHz
_f = np.fft.rfftfreq(NFFT, 1 / SR)
_bi = [np.where((_f >= c * 2 ** (-1 / 12)) & (_f < c * 2 ** (1 / 12)))[0] for c in BANDS]

def frame_stats(seg):
    """-> rms dB, centroid Hz, resonant peak Hz, its prominence (dB above the straight-line trend of the spectrum)"""
    w = np.hanning(len(seg)); S = np.abs(np.fft.rfft(seg * w, NFFT)) ** 2
    rms = db(np.sqrt(np.mean(seg ** 2)))
    tot = S.sum()
    cen = float((_f * S).sum() / tot) if tot > 0 else 0.0
    bp = np.array([S[i].sum() for i in _bi]) + 1e-30
    L = 10 * np.log10(bp); o = np.arange(len(L)) / 6.0
    ok = L > L.max() - 70
    if ok.sum() < 6: return rms, cen, 0.0, 0.0
    # trend: a straight line in dB per octave through the bands (two passes, the peak itself left out of the 2nd fit)
    a, b = np.polyfit(o[ok], L[ok], 1); r = L - (a * o + b)
    keep = ok & (r < np.percentile(r[ok], 85))
    a, b = np.polyfit(o[keep], L[keep], 1); r = L - (a * o + b)
    r[~ok] = -99; r[BANDS < 110] = -99                 # the fundamental is not a resonance
    k = int(np.argmax(r))
    j = _bi[max(k - 1, 0)][0], _bi[min(k + 1, len(_bi) - 1)][-1]
    s = S[j[0]: j[1] + 1]; ff = _f[j[0]: j[1] + 1]
    pf = float((ff * s).sum() / s.sum())
    return rms, cen, pf, float(r[k])

def trajectory(m, t0=0.0, t1=None):
    t1 = len(m) / SR if t1 is None else t1
    out = []
    for a in range(int(t0 * SR), int(t1 * SR) - WIN, HOP):
        out.append(((a + WIN / 2) / SR - t0,) + frame_stats(m[a: a + WIN]))
    return np.array(out)        # columns: t (centre, s from t0), rms, centroid, peak Hz, prominence

def sweep_summary(tr, prom_min=8.0, floor_db=40.0):
    """the resonant peak's path: its frequency is median-smoothed over 5 frames (25 ms) where it stands >= prom_min dB
       above the spectrum's trend. start = the falling hull (from each frame on, the highest the peak still gets) at the
       first window centred >= 25 ms after the key; end = the last frame where the peak still stands out (level within floor_db of the note's maximum);
       t_half = from the start frame until the peak first falls below half the start frequency (one octave down)."""
    lv = tr[:, 1]; mx = lv.max()
    live = np.where(lv > mx - floor_db)[0]
    tr = tr[: live[-1] + 1] if len(live) else tr
    f = np.where(tr[:, 4] >= prom_min, tr[:, 3], np.nan)
    sm = np.array([np.nanmedian(f[max(i - 2, 0): i + 3]) if np.isfinite(f[max(i - 2, 0): i + 3]).sum() >= 2 else np.nan for i in range(len(f))])
    win = np.where((tr[:, 0] >= 0.025) & np.isfinite(sm))[0]
    ok = np.where(np.isfinite(sm))[0]
    if not len(win) or not len(ok):
        return dict(start=0.0, end=0.0, t_half=-1.0, octaves=0.0, prom=0.0, t_end=0.0)
    # the falling hull: from each frame on, the highest the peak will still be (robust to single-frame dips)
    g = np.where(np.isfinite(sm), sm, 0.0)[::-1]; g = np.maximum.accumulate(g)[::-1]
    i0 = win[0]; f0 = float(g[i0])
    f1 = float(sm[ok[-1]])
    h = np.where((g < f0 / 2) & (np.arange(len(g)) > i0))[0]
    th = float(tr[h[0], 0] - tr[i0, 0]) if len(h) else -1.0
    return dict(start=f0, end=f1, t_half=th, octaves=float(np.log2(f0 / max(f1, 1.0))),
                prom=float(np.nanmedian(tr[ok, 4])), t_end=float(tr[ok[-1], 0]))

def peak_db(m): return db(np.abs(m).max())
def onset_centroid(m, a, ms=30):
    seg = m[a: a + int(ms * 48)]; w = np.hanning(len(seg)); S = np.abs(np.fft.rfft(seg * w, NFFT)) ** 2
    return float((_f * S).sum() / S.sum())

# ---- commands --------------------------------------------------------------------------------------------------------
OSC = [   # name, OVR (the gate held wide open in GATE mode, no resonance, no envelope: the oscillator alone)
  ("INIT sliders", ""),
  ("saw sliders 1/k", "h1=1,h2=0.6,h3=0.45,h4=0.37,h5=0.31,h6=0.27,h7=0.24,h8=0.22"),
  ("all sliders up", "h1=1,h2=1,h3=1,h4=1,h5=1,h6=1,h7=1,h8=1"),
  ("all up + tilt +0.3", "h1=1,h2=1,h3=1,h4=1,h5=1,h6=1,h7=1,h8=1,scan_tilt=0.65"),
  ("saw + fold 0.3", "h1=1,h2=0.6,h3=0.45,h4=0.37,h5=0.31,h6=0.27,h7=0.24,h8=0.22,fold=0.3"),
  ("saw + fold 0.45", "h1=1,h2=0.6,h3=0.45,h4=0.37,h5=0.31,h6=0.27,h7=0.24,h8=0.22,fold=0.45"),
  ("saw + fold 0.6", "h1=1,h2=0.6,h3=0.45,h4=0.37,h5=0.31,h6=0.27,h7=0.24,h8=0.22,fold=0.6"),
  ("saw + fold 0.45 sym 0.65", "h1=1,h2=0.6,h3=0.45,h4=0.37,h5=0.31,h6=0.27,h7=0.24,h8=0.22,fold=0.45,sym=0.65"),
  ("saw + fold 0.6 sym 0.7", "h1=1,h2=0.6,h3=0.45,h4=0.37,h5=0.31,h6=0.27,h7=0.24,h8=0.22,fold=0.6,sym=0.7"),
  ("saw + fold 0.8 sym 0.7", "h1=1,h2=0.6,h3=0.45,h4=0.37,h5=0.31,h6=0.27,h7=0.24,h8=0.22,fold=0.8,sym=0.7"),
  ("all up + fold 0.45 sym 0.65", "h1=1,h2=1,h3=1,h4=1,h5=1,h6=1,h7=1,h8=1,fold=0.45,sym=0.65"),
  ("saw + FM 1:1 0.3", "h1=1,h2=0.6,h3=0.45,h4=0.37,h5=0.31,h6=0.27,h7=0.24,h8=0.22,mod_rate=0.333,fm=0.3"),
  ("saw + FM 1:1 0.45", "h1=1,h2=0.6,h3=0.45,h4=0.37,h5=0.31,h6=0.27,h7=0.24,h8=0.22,mod_rate=0.333,fm=0.45"),
  ("saw + FM 1:2 0.35", "h1=1,h2=0.6,h3=0.45,h4=0.37,h5=0.31,h6=0.27,h7=0.24,h8=0.22,mod_rate=0.5,fm=0.35"),
  ("saw + FM 1:1 saw-shape 0.35", "h1=1,h2=0.6,h3=0.45,h4=0.37,h5=0.31,h6=0.27,h7=0.24,h8=0.22,mod_rate=0.333,mod_shape=0.667,fm=0.35"),
  ("saw + fold 0.45 + FM 1:1 0.25", "h1=1,h2=0.6,h3=0.45,h4=0.37,h5=0.31,h6=0.27,h7=0.24,h8=0.22,fold=0.45,sym=0.65,mod_rate=0.333,fm=0.25"),
  ("saw + fold 0.6 + FM 1:1 0.3", "h1=1,h2=0.6,h3=0.45,h4=0.37,h5=0.31,h6=0.27,h7=0.24,h8=0.22,fold=0.6,sym=0.7,mod_rate=0.333,fm=0.3"),
  ("square-ish odd + fold 0.45", "h1=1,h2=0,h3=0.55,h4=0,h5=0.42,h6=0,h7=0.36,h8=0,fold=0.45,sym=0.6"),
  ("saw-ish 1/sqrt k + fold 0.45 sym 0.65", "h1=1,h2=0.8,h3=0.7,h4=0.62,h5=0.56,h6=0.52,h7=0.48,h8=0.45,fold=0.45,sym=0.65"),
  ("saw-ish 1/sqrt k + fold 0.5 + FM 1:1 0.25", "h1=1,h2=0.8,h3=0.7,h4=0.62,h5=0.56,h6=0.52,h7=0.48,h8=0.45,fold=0.5,sym=0.65,mod_rate=0.333,fm=0.25"),
  ("saw-ish 1/sqrt k + fold 0.6 + FM 1:1 0.3", "h1=1,h2=0.8,h3=0.7,h4=0.62,h5=0.56,h6=0.52,h7=0.48,h8=0.45,fold=0.6,sym=0.65,mod_rate=0.333,fm=0.3"),
  ("all up + fold 0.45 + FM 1:1 0.2", "h1=1,h2=1,h3=1,h4=1,h5=1,h6=1,h7=1,h8=1,fold=0.45,sym=0.65,mod_rate=0.333,fm=0.2"),
  ("all up + fold 0.3 sym 0.65", "h1=1,h2=1,h3=1,h4=1,h5=1,h6=1,h7=1,h8=1,fold=0.3,sym=0.65"),
]
OPEN = "wood=0,lpg_mode=1,lpg_level=1,lpg_reso=0,env_dec=0.9,env_sus=0.5"

def osc(note=36):
    f0 = 440 * 2 ** ((note - 69) / 12)
    print(f"note {note} ({f0:.0f} Hz), gate held open: harmonics within 30 dB of the strongest up to 4 kHz (of {int(4000 // f0)}), "
          "the highest such harmonic, centroid, RMS")
    for name, o in OSC:
        ov = OPEN + ("," + o if o else "")
        m = notes(0, 0.6, [(0.0, note, 1.0, 0.5, 0)], {"OVR": ov, "ROUTES": "ENV:LPG:50"})
        seg = m[int(0.2 * SR): int(0.2 * SR) + 16384]
        S = np.abs(np.fft.rfft(seg * np.hanning(len(seg))))
        bw = SR / len(seg); K = int(4000 // f0)
        h = np.array([S[max(int(round(k * f0 / bw)) - 3, 0): int(round(k * f0 / bw)) + 4].max() for k in range(1, K + 1)])
        hd = 20 * np.log10(h / h.max() + 1e-12)
        n30 = int((hd > -30).sum()); top = int(np.max(np.where(hd > -30)[0]) + 1)
        ww = np.hanning(len(seg)); P = np.abs(np.fft.rfft(seg * ww)) ** 2; ff = np.fft.rfftfreq(len(seg), 1 / SR)
        cen = (ff * P).sum() / P.sum()
        sub = P[ff < 2.5 * f0].sum() / P.sum()
        print(f"  {name:<42s} h1 {hd[0]:4.0f} sub {10*np.log10(sub):5.1f} {n30:3d}/{K:<3d} top {top * f0:6.0f} Hz  centroid {cen:6.0f} Hz  RMS {db(np.sqrt(np.mean(seg ** 2))):6.1f}"
              f"  levels k=4,8,12,16,24,32: " + " ".join(f"{hd[k - 1]:4.0f}" if k <= K else "   -" for k in (4, 8, 12, 16, 24, 32)))

def sweep(idx, note=36, vel=0.6, flags=0):
    m = notes(idx, 1.2, [(0.05, note, vel, 0.12, flags)])
    tr = trajectory(m, 0.05)
    print(f"sound {idx} note {note} vel {vel} flags {flags}: peak {peak_db(m):.1f} dBFS")
    for r in tr[:: 3]:
        if r[0] > 0.9: break
        print(f"  {r[0] * 1000:5.0f} ms  {r[1]:6.1f} dB  centroid {r[2]:6.0f}  peak {r[3]:6.0f} Hz  +{r[4]:4.1f} dB")
    s = sweep_summary(tr)
    print("  summary: start %(start).0f Hz  end %(end).0f Hz  %(octaves).1f octaves  half after %(t_half).3f s  prominence %(prom).1f dB" % s)

STEP = 60 / 126 / 4                                 # a 16th at A03's 126 bpm

def env10(m):
    c2 = np.cumsum(np.r_[0, m ** 2]); n = (len(m) - 480) // 48
    return 10 * np.log10(np.maximum((c2[np.arange(n) * 48 + 480] - c2[np.arange(n) * 48]) / 480, 1e-30))   # dB, 1 ms hop

def jump(m, t):
    """attack transient at t: the loudest 10 ms in the 40 ms after t re. the 10 ms just before it (dB)"""
    e = env10(m); i = int(t * 1000)
    return float(e[i: i + 40].max() - e[i - 10])

def cases(idx, note, vel=0.3, acc_vel=0.4):
    """plain (vel), accent (acc_vel + the sequencer's +0.25), and a SLIDE / a plain retrig a fifth up after two steps"""
    out = {}
    out["plain"] = (notes(idx, 1.5, [(0.05, note, vel, STEP * 2, 0)]), 0.05)
    out["accent"] = (notes(idx, 1.5, [(0.05, note, acc_vel, STEP * 2, 2)]), 0.05)
    ts = 0.05 + STEP * 2
    out["slide"] = (notes(idx, 1.5, [(0.05, note, vel, STEP * 2 + 0.01, 0), (ts, note + 7, vel, STEP * 2, 1)]), ts)
    out["retrig"] = (notes(idx, 1.5, [(0.05, note, vel, STEP * 2, 0), (ts, note + 7, vel, STEP * 2, 0)]), ts)
    return out

def table(sel=None, regs=(30, 37, 42, 48)):
    nm = names()
    sel = sel or [i for i, (n, _) in enumerate(nm) if n.startswith("ACID")]
    print("sound       note  case    peak dBFS  rms100  onset-c(amp)  jump dB  sweep start Hz  end Hz  oct  t_half ms  prom dB")
    rows = []
    for i in sel:
        for note in regs:
            for k, (m, t0) in cases(i, note).items():
                tr = trajectory(m, t0); s = sweep_summary(tr)
                a = int(t0 * SR)
                seg = m[a: a + 1440]; S = np.abs(np.fft.rfft(seg * np.hanning(len(seg)), NFFT)); ca = float((_f * S).sum() / S.sum())
                r100 = db(np.sqrt(np.mean(m[a: a + 4800] ** 2)))
                pk = peak_db(m[a:])
                j = jump(m, t0) if k in ("slide", "retrig") else 0.0
                rows.append((nm[i][0], note, k, pk, r100, ca, j, s))
                print(f"{nm[i][0]:<11s} {note:3d}  {k:<7s} {pk:8.1f} {r100:7.1f} {ca:10.0f} {j:9.1f} {s['start']:12.0f} {s['end']:9.0f}"
                      f" {s['octaves']:4.1f} {s['t_half'] * 1000:9.0f} {s['prom']:7.1f}", flush=True)
    return rows

def decay(idx, note=36):
    print(f"sound {idx} note {note}: sweep vs RP_LPG_DECAY (velocity 0.8)")
    for d in (0.0, 0.2, 0.4, 0.5, 0.6, 0.7, 0.8, 0.9, 1.0):
        m = notes(idx, 3.0, [(0.05, note, 0.8, 0.12, 0)], {"OVR": f"lpg_decay={d}"})
        tr = trajectory(m, 0.05); s = sweep_summary(tr)
        lv = tr[:, 1]; i40 = np.where(lv < lv.max() - 40)[0]
        print(f"  decay {d:3.1f}: start {s['start']:6.0f} end {s['end']:6.0f} Hz  half {s['t_half'] * 1000:5.0f} ms  "
              f"peak visible for {s.get('t_end', 0) * 1000:5.0f} ms  level -40 dB at {tr[i40[0], 0] * 1000 if len(i40) else -1:5.0f} ms")

def memory(idx, note=36, step=60 / 126 / 4):
    """four accents in a row (8ths) vs four plain notes: the vactrol's memory"""
    for fl, nmx in ((0, "plain"), (2, "accent")):
        evs = [(0.05 + k * step * 2, note, 0.3 if not fl else 0.4, step, fl) for k in range(4)]
        m = notes(idx, 2.0, evs)
        row = []
        for k in range(4):
            t0 = 0.05 + k * step * 2
            tr = trajectory(m, t0, t0 + step * 2); s = sweep_summary(tr)
            row.append(f"{s['start']:5.0f}/{s['t_half'] * 1000:4.0f}ms/{peak_db(m[int(t0 * SR): int((t0 + step * 2) * SR)]):5.1f}dB")
        print(f"  {nmx:<7s} 4 in a row (start Hz / time to half / peak): " + "  ".join(row))

if __name__ == "__main__":
    a = sys.argv[1:]
    if not a: print(open(__file__).read().split("import")[0]); sys.exit(2)
    if a[0] == "osc": osc(int(a[1]) if len(a) > 1 else 36)
    elif a[0] == "sweep": sweep(int(a[1]), int(a[2]) if len(a) > 2 else 36, float(a[3]) if len(a) > 3 else 0.6, int(a[4]) if len(a) > 4 else 0)
    elif a[0] == "table": table([int(v) for v in a[1:]] or None)
    elif a[0] == "decay": decay(int(a[1]), int(a[2]) if len(a) > 2 else 36)
    elif a[0] == "memory": memory(int(a[1]), int(a[2]) if len(a) > 2 else 36)

# ---- saw fidelity: the additive 1/n saw (the owner's choice) and the folder as a bandwidth extender -------------------
def slider_for(amp):
    """the slider that gives a harmonic amplitude `amp` through rp_osc.c's taper amp = L (0.2 + 0.8 L)"""
    return float((-0.2 + np.sqrt(0.04 + 3.2 * amp)) / 1.6)
SAW = ",".join(f"h{k}={slider_for(1.0 / k):.3f}" for k in range(1, 9))

def harmonics(m, f0, K, at=0.2, n=32768):
    seg = m[int(at * SR): int(at * SR) + n]
    S = np.abs(np.fft.rfft(seg * np.hanning(len(seg)))); bw = SR / len(seg)
    h = np.array([S[max(int(round(k * f0 / bw)) - 3, 0): int(round(k * f0 / bw)) + 4].max() for k in range(1, K + 1)])
    return 20 * np.log10(h / h[0] + 1e-12)

def sawfid(note=30, extra=("fold=0", "fold=0.2", "fold=0.3", "fold=0.4", "fold=0.42", "fold=0.45", "fold=0.5")):
    """deviation in dB per harmonic from an ideal saw (-20 log k re. the fundamental), gate held open"""
    f0 = 440 * 2 ** ((note - 69) / 12); K = int(5000 // f0)
    ideal = -20 * np.log10(np.arange(1, K + 1))
    print(f"note {note} ({f0:.1f} Hz), sliders {SAW}; deviation from a 1/n saw in dB (harmonic 1..8 | 9..16 | 17..{K} mean, worst)")
    for e in extra:
        m = notes(0, 0.8, [(0.0, note, 1.0, 0.7, 0)], {"OVR": OPEN + ",fm=0," + SAW + "," + e, "ROUTES": "ENV:LPG:50"})
        d = harmonics(m, f0, K) - ideal
        hi = d[16:]
        sat = np.where(harmonics(m, f0, K) > -40)[0]
        print(f"  {e:<20s} 1-8: " + " ".join(f"{v:+4.0f}" for v in d[:8]) + "  9-16: " + " ".join(f"{v:+4.0f}" for v in d[8:16])
              + f"  17-{K}: mean {hi.mean():+5.1f} worst {hi.min():+5.1f}  | within 40 dB up to {(sat.max() + 1) * f0:5.0f} Hz")

if __name__ == "__main__" and len(sys.argv) > 1 and sys.argv[1] == "sawfid":
    sawfid(int(sys.argv[2]) if len(sys.argv) > 2 else 30)

# ---- the listening files (build/listen/) -----------------------------------------------------------------------------
LISTEN = os.path.join(os.path.dirname(os.path.dirname(OUT)), "listen")

def listen_notes(path=None):
    """acid-notes.wav: each ACID sound at F#1 / F#2 / C3: plain, accent, a slide pair (plain, then a tied glide a fifth
       up); then ACID 292 struck again and again (accent velocity) while RP_LPG_DECAY goes 0 -> 1 in 0.1 steps"""
    path = path or os.path.join(LISTEN, "acid-notes.wav")
    os.makedirs(LISTEN, exist_ok=True)
    nm = names(); out = np.zeros(int(60 * SR)); t = 0.0; cue = []
    def put(m, at):
        a = int(at * SR); out[a: a + len(m)] += m
    for i in [k for k, (n, _) in enumerate(nm) if n.startswith("ACID")]:
        cue.append((t, nm[i][0] + ": F#1, F#2, C3 x (plain, accent, slide pair)"))
        for note in (30, 42, 48):
            put(notes(i, 0.7, [(0.0, note, 0.3, STEP * 2, 0)]), t); t += 0.7
            put(notes(i, 0.8, [(0.0, note, 0.4, STEP * 2, 2)]), t); t += 0.8
            put(notes(i, 1.2, [(0.0, note, 0.3, STEP * 2 + 0.01, 0), (STEP * 2, note + 7, 0.3, STEP * 4, 1)]), t); t += 1.3
        t += 0.5
    cue.append((t, "ACID 292, F#1 accented, DECAY 0.0 -> 1.0 in steps of 0.1"))
    i292 = [n for n, _ in nm].index("ACID 292")
    for k in range(11):
        d = k / 10.0
        put(notes(i292, 2.0, [(0.0, 30, 0.4, STEP * 2, 2)], {"OVR": f"lpg_decay={d}"}), t)
        t += 0.45 + 1.4 * d
    y = out[: int((t + 1.5) * SR)]
    write_wav(path, y, 1)
    print(f"{path}: {len(y) / SR:.1f} s, peak {db(np.abs(y).max()):.1f} dBFS, {os.path.getsize(path) / 1e6:.1f} MB")
    for a, n in cue: print(f"  {a:5.1f} s  {n}")

def listen_pattern():
    """acid-a03.wav (16 passes of A03 at 126 bpm: 8 plain, then 8 with FILL held in the last pass of each 4) through the
       spring and leveller, and acid-dry.wav (the same voices, spring and leveller bypassed, the master gain applied)"""
    bar = 16 * STEP; secs = 16 * bar + 1.5
    fills = f"{11 * bar:.4f}:{12 * bar:.4f},{15 * bar:.4f}:{16 * bar:.4f}"
    px = os.path.join(OUT, "a03")
    env = dict(os.environ, TEMPO_PP="1", FILLS=fills)
    subprocess.run([REN, "demo", str(secs), px, "2", "0"], check=True, env=env)
    mix = load(px + ".mix.f32"); pre = load(px + ".pre.f32"); dry = load(px + ".dry.f32"); gr = load(px + ".gr.f32", 1)
    m = 0.88 ** 2                                            # RP_FX_MASTER's default 0.88, squared as main.c does
    os.makedirs(LISTEN, exist_ok=True)
    a = os.path.join(LISTEN, "acid-a03.wav"); d = os.path.join(LISTEN, "acid-dry.wav")
    write_wav(a, mix); write_wav(d, dry * m)
    s = int(SR)
    print(f"{a}: {len(mix) / SR:.1f} s, RMS {db(np.sqrt(np.mean(mix[s:] ** 2))):.1f} dBFS, pre-clip peak {db(np.abs(pre).max()):.1f}, "
          f"GR mean {gr[s // 32:].mean():.1f} dB, {os.path.getsize(a) / 1e6:.1f} MB; FILL held {fills} s")
    print(f"{d}: RMS {db(np.sqrt(np.mean((dry[s:] * m) ** 2))):.1f} dBFS, peak {db(np.abs(dry * m).max()):.1f} dBFS, {os.path.getsize(d) / 1e6:.1f} MB")

if __name__ == "__main__" and len(sys.argv) > 1 and sys.argv[1] == "listen":
    listen_notes(); listen_pattern()
