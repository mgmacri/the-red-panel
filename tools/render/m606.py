#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# THE RED PANEL – tools/render/m606.py: MOTM FULL (the reference's whole synth segment) and the additive 606 kit
# (notes/motm-full.md). numpy (+ scipy for a few filters) + the reference scorer score.py (outside the tree, $MOTM_REF).
#
#   python3 tools/render/m606.py reftab                 the reference's per-step cutoff (90th pct of the 2-pole fits) ->
#                                                       build/render/out/m606_ref_steps.npy + the per-bar table
#   python3 tools/render/m606.py gen [iter]             rewrite MOTM FULL's bass (data/factory/patterns/C01 .. D03) from the targets, the calibration
#                                                       and (iter) the last measured per-step error (closed loop)
#   python3 tools/render/m606.py refit                  the velocity refit (notes/accent.md "Velocity refit"): closed loop on
#                                                       the bass's trig velocities only, then the per-step report
#   python3 tools/render/m606.py refit-report           the per-step cutoff error of the current data (no change)
#   python3 tools/render/m606.py bar-table              the per-bar summary of it (notes/motm-full.md s. 1)
#   python3 tools/render/m606.py chain [secs]           render the chain (bass solo + full mix) and measure the per-bar
#                                                       sweep against the reference -> table + rms error in octaves
#   python3 tools/render/m606.py kit [voice …]          render each 606 voice alone and print its measurements next to
#                                                       the reference's (notes/motm-full.md, kit scores)
#   python3 tools/render/m606.py drums                  the drum transcription of the reference and of our chain
#   python3 tools/render/m606.py level                  levels: sections RMS / true peak, drum / bass balance
#   python3 tools/render/m606.py listen                 build/listen/motm-full*.wav (+ .m4a), motm-ab-drums.wav, 606-kit.wav,
#                                                       606-kit-before-after.wav (M606_OLD = a build of the kit before;
#                                                       or its pattern cached in build/render/out/m606_old_kit.npy), noise-fg-demo.wav
#   python3 tools/render/m606.py score                  the kit's before -> after table (notes/noise-fg.md): every voice
#                                                       through the same cost as the search; "before" from M606_OLD
# Build first: sh tools/render/m606_build.sh  (-> build/render/m606)
import os, subprocess, sys, json
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from analyse import ROOT, OUT, SR, db, load, write_wav

REFDIR = os.environ.get("MOTM_REF", "/tmp/claude-0/s/837901047886/scratchpad/ref")
M606 = os.environ.get("M606_BIN", os.path.join(ROOT, "build/render/m606"))
HERE = os.path.dirname(os.path.abspath(__file__))
STEP = 0.15645                      # s per 16th in the reference (95.88 bpm)
OSTEP = 15.0 / 95.9                 # s per 16th in our chain (the patterns store 95.9 bpm: 44 ms shorter over 185 s)
K0 = 398                            # the reference step index of bar 0 (t = K0 * STEP = 62.27 s); 16-step position 0
NB = 74                             # bars 0 .. 73 = 62.27 .. 247.5 s
GATE = "O.O.OH.OHH.O.OH."
ONS = [0, 2, 4, 7, 11, 13]
PITCH_HZ = [45.43, 129.35, 45.43, 91.06, 64.40, 91.06, 91.06, 38.40]
MF_AMT = 72
LISTEN = os.path.join(ROOT, "build", "listen")

# ---- the arc: the bass's regime per bar (notes/reference-analysis.md s. 1, checked bar by bar here) ---------------
# H = legato (static, every step a full-length trig), P = a ping on every step, G = the 16-step gate pattern
REGIME = "HHHHHGGGGGGGGGGGGPPPPPPPPPPPPPPPPPPGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGGG"
assert len(REGIME) == NB
# the drums per bar (as data/factory/patterns/C01 .. D03 hold them): 0 none 1 entry 2 kick+hat 3 +snare on 12 4 +snare 4/12 5 +open-hat pickup
# 6 cymbal section 7 four on the floor 8 the last two kicks
DRUM = [0] * 24 + [1] + [2] * 14 + [3] + [4] * 5 + [5] + [6] * 12 + [7] * 5 + [8] + [0] * 10
assert len(DRUM) == NB

def bar_t(b, p=0): return (K0 + 16 * b + p) * STEP

def score_mod():
    sys.path.insert(0, REFDIR)
    import score
    return score

def ref_mono():
    sc = score_mod()
    return sc.load(os.path.join(REFDIR, "ref.wav")).mean(axis=1)

# ---- per-step cutoff, the reference's method (score.py frame fits on the known pitch loop) ------------------------
def step_fc(m, t0_bar0, nbars, cache=None, step=STEP):
    """m mono 48 k; bar 0 starts at t0_bar0 in m. Returns P90[nbars,16] (90th pct of the frame cutoffs in the step)."""
    if cache and os.path.exists(cache): return np.load(cache)
    sc = score_mod()
    f0map = {}
    for b in range(-1, nbars + 1):
        for p in range(16): f0map[16 * b + p] = PITCH_HZ[p % 8]
    FR = sc.frame_features(m, step, t0_bar0, f0map, hop=0.005, t0=max(0.0, t0_bar0 - 0.1), t1=t0_bar0 + nbars * 16 * step + 0.1)
    P = np.full((nbars, 16), np.nan)
    if len(FR):
        t, k, f0, H1, lv, fc, Q, G, e, sl = FR.T
        for b in range(nbars):
            for p in range(16):
                s = (k == 16 * b + p) & (e < 3.5)
                if s.sum() >= 3: P[b, p] = np.percentile(fc[s], 90)
    if cache: np.save(cache, P)
    return P

# ---- the refit's estimator (notes/accent.md, "Velocity refit"): the same harmonic bands and 2-pole fit as score.py,
# applied identically to the reference and to our render, with three changes:
#   - the cutoff grid is 1/24 octave and the best fit is refined by a parabola through its neighbours (the 1/12-octave
#     grid alone quantised every step's error to 0.083 octave);
#   - in the drum bars the bands under 250 Hz (the kick) are left out on both sides, as the reference fit always did;
#   - the fit returns the 2-pole's resonant-peak frequency fc * sqrt(1 - 1/(2 Q^2)) next to fc.
# The source is the full-bandwidth render (bands to 15 kHz, the reference codec's usable top).
FC2 = 60 * 2 ** np.arange(0, np.log2(16000 / 60), 1 / 24)
_MOD2 = None
def _fit2(sc, B):
    global _MOD2
    if _MOD2 is None: _MOD2 = np.array([[sc.lp2(sc.CB, fc, q) for q in sc.QS] for fc in FC2])
    ok = np.isfinite(B)
    if ok.sum() < 6: return None
    idx = np.where(ok)[0]; bb = B[idx]; ip = int(np.argmax(bb))
    below = np.where(bb[ip:] < bb[ip] - 30)[0]
    if len(below): ok = ok & (np.arange(len(B)) <= idx[ip + below[0]])
    if ok.sum() < 4: return None
    b = B[ok]; Mo = _MOD2[:, :, ok]; fl = b.max() - 60; unc = b > fl
    G = ((b - Mo) * unc).sum(-1) / max(unc.sum(), 1)
    err = ((np.maximum(b, fl) - np.maximum(Mo + G[..., None], fl)) ** 2).mean(-1)
    i, j = np.unravel_index(np.argmin(err), err.shape)
    d = 0.0
    if 0 < i < len(FC2) - 1:
        a, c, e2 = err[i - 1, j], err[i, j], err[i + 1, j]; den = a - 2 * c + e2
        if den > 0: d = float(np.clip(0.5 * (a - e2) / den, -0.5, 0.5))
    fc = FC2[i] * 2 ** (d / 24); Q = sc.QS[j]
    return fc, Q, float(np.sqrt(err[i, j])), fc * np.sqrt(max(1 - 1 / (2 * Q * Q), 0.0))

# Drum masking: a frame that overlaps a drum hit's ring is dropped, on both sides alike. The reference's hats read as a
# ~11 kHz "cutoff" for the first ~55 ms of their step (C09 step 51, C10 step 3), and the 90th percentile picked that.
# Ring lengths from the reference's own hits (REF_VOICE, the -20 / -30 dB times, plus a margin); the kick's body is
# already outside the fit (bands under 250 Hz dropped), only its 2-8 kHz click (-20 dB at 10 ms) is masked.
DRUM_RING = {1: 0.020, 2: 0.130, 3: 0.070, 4: 0.140, 5: 0.100}      # kick, snare, hat, open hat, cymbal (s)
def _drum_masked(a, z, t0_bar0, step):
    k0 = int(np.floor((a - t0_bar0) / step)) - 1
    for k in (k0, k0 + 1, k0 + 2):
        b, st = divmod(k, 16)
        if not (0 <= b < NB) or not DRUM[b]: continue
        h = t0_bar0 + k * step
        for tr, ring in DRUM_RING.items():
            if expect_mask(tr, b) >> st & 1 and a < h + ring and z > h - 0.002: return True
    return False

_M2 = None                                       # the signal, shared with the forked workers
def _frames2(args):
    step, t0_bar0, b0, b1, hop = args
    m = _M2; sc = score_mod(); out = []
    t = t0_bar0 + 16 * b0 * step + 0.5 * hop
    while t < t0_bar0 + 16 * b1 * step:
        k = int(np.floor((t - t0_bar0) / step)); b, p = divmod(k, 16)
        f0 = PITCH_HZ[p % 8]; s0 = t0_bar0 + k * step; s1 = s0 + step; Lw = 2 / f0
        if PITCH_HZ[(p + 1) % 8] == f0: s1 += step          # ties: the same pitch on the next / previous step (score.py)
        if PITCH_HZ[(p - 1) % 8] == f0: s0 -= step
        if t - Lw / 2 >= s0 + 0.003 and t + Lw / 2 <= s1 - 0.003 and not _drum_masked(t - Lw / 2, t + Lw / 2, t0_bar0, step):
            H = sc.harmonics(m, t, f0)
            if H is not None and H[0] > 0:
                B = sc.bands(H, f0)
                if DRUM[b]: B[sc.CB < 250] = np.nan
                r = _fit2(sc, B)
                if r is not None: out.append((t, k, f0) + r)
        t += hop
    return out

def step_fc2(m, t0_bar0, step, cache=None, hop=0.005, pct=90):
    """per-step 90th percentile of the refined fits -> (FC[NB,16], PEAK[NB,16], NFRAMES[NB,16]). A frame belongs to the
    step whose time span holds its centre (score.py's rule); ties extend the window as score.py does."""
    if cache and os.path.exists(cache): return tuple(np.load(cache))
    import multiprocessing as mp
    global _M2; _M2 = m
    chunks = [(step, t0_bar0, b, min(NB, b + 2), hop) for b in range(0, NB, 2)]
    with mp.get_context("fork").Pool(min(4, os.cpu_count() or 1)) as pool: rows = [r for c in pool.map(_frames2, chunks) for r in c]
    R = np.array(rows); FCo = np.full((NB, 16), np.nan); PK = FCo.copy(); N = np.zeros((NB, 16))
    t, k, f0, fc, Q, e, pk = R.T
    for i in range(NB * 16):
        s = (k == i) & (e < 3.5)
        N.flat[i] = s.sum()
        if s.sum() >= 3: FCo.flat[i] = np.percentile(fc[s], pct); PK.flat[i] = np.percentile(pk[s], pct)
    out = np.array([FCo, PK, N])
    if cache: np.save(cache, out)
    return FCo, PK, N

def ref_steps2():
    c = os.path.join(OUT, "m606_ref_steps2.npy")
    return step_fc2(ref_mono(), bar_t(0), STEP, cache=c)

def ref_steps():
    c = os.path.join(OUT, "m606_ref_steps.npy")
    if os.path.exists(c): return np.load(c)
    # the cached 2-pole fits of the reference (scratchpad ref/fit_clean.npy + fit_drum.npy: the drum section fitted above
    # 250 Hz only, the kick's band), 90th percentile per step
    R = np.vstack([np.load(os.path.join(REFDIR, "fit_clean.npy")), np.load(os.path.join(REFDIR, "fit_drum.npy"))])
    t, k, j, f0, H1, lv, fc, Q, G, e = R.T
    P = np.full((NB, 16), np.nan)
    for b in range(NB):
        for p in range(16):
            s = (k == K0 + 16 * b + p) & (e < 3.5)
            if s.sum() >= 3: P[b, p] = np.percentile(fc[s], 90)
    np.save(c, P)
    return P

def bar_value(P, b, regime=None):
    """the per-bar sweep figure: gated bars -> median of the ON-step peaks; others -> median of every step"""
    regime = regime or REGIME[b]
    v = P[b, ONS] if regime == "G" else P[b]
    v = v[np.isfinite(v)]
    return float(np.median(v)) if len(v) else np.nan

# ---- targets: what each step should reach ------------------------------------------------------------------------
# Steps whose reference value is lost (voice-overs 74.5-79 s and 100-103.7 s, the edit at 62.3-63.4 s) or obviously a
# drum hit (> 2 oct above both neighbours of the same kind) are interpolated in log-f from their neighbours.
VOICE = [(74.3, 79.0), (99.9, 104.0)]
def targets():
    P = ref_steps().copy()
    L = np.log2(np.maximum(P, 20.0))
    flat = L.reshape(-1).copy()
    bad = ~np.isfinite(P.reshape(-1))
    for i in range(len(flat)):
        b, p = divmod(i, 16); tt = bar_t(b, p)
        if any(a <= tt < c for a, c in VOICE): bad[i] = True
        if b == 0 and p < 7: bad[i] = True
    # drum-hit outliers: in the drum bars, a step more than 1.5 oct above the median of its 5 neighbours
    for i in range(len(flat)):
        b = i // 16
        if DRUM[b] and np.isfinite(flat[i]):
            nb = flat[max(0, i - 3): i + 4]; nb = nb[np.isfinite(nb)]
            if len(nb) >= 3 and flat[i] - np.median(nb) > 1.5: bad[i] = True
    x = np.arange(len(flat))
    flat[bad] = np.interp(x[bad], x[~bad], flat[~bad])
    T = 2 ** flat.reshape(NB, 16)
    T[0, :7] = np.nan                              # silence before the synth enters
    return T, bad.reshape(NB, 16)

# ---- calibration: sweep amount -> per-step peak cutoff, per regime (measured on our chain sound) ------------------
CAL = os.path.join(OUT, "m606_cal.json")
def calib():
    if os.path.exists(CAL): return json.load(open(CAL))
    # first guess (notes/acid-tuning.md s. 4, ON-step peaks in the gated loop)
    a = [6, 8, 12, 16, 20, 25, 30, 36, 42, 48, 55, 70]
    f = [80, 120, 214, 381, 641, 1078, 1711, 2715, 4068, 5431, 6842, 15360]
    return {r: [a, f] for r in "GHP"}

def amount_for(fc, regime):
    a, f = calib()[regime]
    return float(np.interp(np.log2(max(fc, 1.0)), np.log2(f), a))

def gen(corr=None, ping=3):
    T, bad = targets()
    vel = np.zeros((NB, 16), int)
    for b in range(NB):
        r = REGIME[b]
        for p in range(16):
            if not np.isfinite(T[b, p]): continue
            if r == "G" and p not in ONS: continue
            fc = T[b, p] * (2 ** corr[b, p] if corr is not None and np.isfinite(corr[b, p]) else 1.0)
            a = amount_for(fc, r)
            vel[b, p] = int(np.clip(round(a * 127 / MF_AMT), 1, 127))
    write_bass(vel, ping)
    np.save(os.path.join(OUT, "m606_vel.npy"), vel)
    return vel


# The bass line of MOTM FULL lives in data/factory/patterns/C01 .. D03 (track 1, ADR 0026): `gen` rewrites its steps and its
# TUNE locks there through the content pipeline's own reader and writer (tools/factory/factory.py), from the per-bar
# regime (REGIME) and the velocities: G = the 16-step gate pattern (trigs on the gate's ON steps, a lock trig on every
# other step, a TUNE lock on every step), P = a ping of `ping` quarter steps on every step, H = a full step on every step.
# The drum tracks are not touched. Review the diff of data/factory before you keep it (CLAUDE.md rule 3).
GATE16 = [1, 0, 1, 0, 2, -1, 0, 3, -1, -1, 0, 1, 0, 2, -1, 0]   # GATE as lengths: n = a gate of n steps starts, -1 = held
PITCH8 = [30, 48, 30, 42, 36, 42, 42, 27]                       # F#1 C3 F#1 F#2 C2 F#2 F#2 D#1
MF_FIRST = 32                                                   # C01: the chain's first slot
def write_bass(vel, ping):
    sys.path.insert(0, os.path.join(ROOT, "tools", "factory"))
    import factory as fac
    f32 = fac.f32
    init, lib = fac.read_sounds(os.path.join(fac.DATA, "sounds.txt"))
    tune = fac.names()["pidx"]["tune"]
    for sec in range((NB + 3) // 4):
        path = os.path.join(fac.DATA, "patterns", fac.slot_name(MF_FIRST + sec) + ".txt")
        slot, p = fac.read_pattern(path, init, lib)
        tr, e = p["tracks"][0], p["empty_step"]
        if tune not in tr["lanes"]: raise SystemExit(f"{path}: track 1 has no TUNE lane")
        lane = tr["lanes"].index(tune)
        tr["steps"] = {}
        tr["locks"] = {k: v for k, v in tr["locks"].items() if k[0] != lane}
        def lock(step, v):                      # rp_edit.c's byte for a normalised value, in float32 as the firmware
            tr["locks"][(lane, step)] = int(f32(f32(1.0 + f32(f32(v) * 254.0)) + 0.5))
        for i in range(min(4, NB - 4 * sec)):
            b, o, base = 4 * sec + i, 16 * i, PITCH8[0]
            for st in range(16):
                pitch, v = PITCH8[st & 7], int(vel[b][st])
                if REGIME[b] == "G":
                    if GATE16[st] > 0 and v: tr["steps"][o + st] = (1, pitch, v, GATE16[st] * 4, 0, 0, 0); base = pitch
                    else: tr["steps"][o + st] = (2,) + tuple(e) + (0, 0, 0)
                    lock(o + st, f32(0.5 + f32((pitch - base) / 48.0)))
                elif v:
                    tr["steps"][o + st] = (1, pitch, v, ping if REGIME[b] == "P" else 4, 0, 0, 0)
                    lock(o + st, 0.5)
        fac.write_pattern(path, slot, p, init, lib)
    print(f"wrote the bass of {fac.slot_name(MF_FIRST)} .. {fac.slot_name(MF_FIRST + (NB + 3) // 4 - 1)} in data/factory/patterns")


# ---- the velocity refit (18 Dec 2026, notes/accent.md "Velocity refit") --------------------------------------------
# `refit` changes nothing but the `vel` of the bass's existing trigs in C01 .. D03: it reads the patterns through
# factory.py, sets the velocities and writes them back, so every other line stays as it is. The loop works in velocity
# space: each round renders the chain, measures every trig step with step_fc2 (ours and the reference alike), and moves
# each reliably measured step by -err / slope (slope = the measured d log2(fc) / d vel of that step), at most MAX_DV
# per round, never below half a velocity quantum. It keeps the best round and stops when the rms stops improving.
VOICE2 = [(74.3, 79.0), (99.9, 104.0)]     # speech over the reference (notes/motm-full.md s. 1)
DARK = (224.0, 231.5)                      # the dark gated passage: the cutoff sits at the fundamental
CEIL = 13500.0                             # above this the fit has no skirt left under the 15 kHz band top
KICK_FLOOR = 400.0                         # drum bars: the bands under 250 Hz are dropped (the kick), so a cutoff
                                           # under ~1.6 x 250 Hz has no peak left in the fit (C10 step 33, C12 step 3)
def _pat_files():
    sys.path.insert(0, os.path.join(ROOT, "tools", "factory"))
    import factory as fac
    init, lib = fac.read_sounds(os.path.join(fac.DATA, "sounds.txt"))
    return fac, init, lib, [os.path.join(fac.DATA, "patterns", fac.slot_name(MF_FIRST + s) + ".txt") for s in range((NB + 3) // 4)]

def bass_vel_read():
    """(NB,16) velocities of the bass's trigs (0 where the step holds no trig)"""
    fac, init, lib, files = _pat_files(); vel = np.zeros((NB, 16), int)
    for sec, path in enumerate(files):
        slot, p = fac.read_pattern(path, init, lib)
        for st, x in p["tracks"][0]["steps"].items():
            b = 4 * sec + st // 16
            if b < NB and x[0] & 1: vel[b, st % 16] = x[2]
    return vel

def bass_vel_write(vel):
    fac, init, lib, files = _pat_files(); n = 0
    for sec, path in enumerate(files):
        slot, p = fac.read_pattern(path, init, lib); tr = p["tracks"][0]
        for st, x in sorted(tr["steps"].items()):
            b = 4 * sec + st // 16
            if b >= NB or not x[0] & 1: continue
            v = int(np.clip(vel[b, st % 16], 1, 127))
            if v != x[2]: tr["steps"][st] = x[:2] + (v,) + x[3:]; n += 1
        fac.write_pattern(path, slot, p, init, lib)
    return n

def trig_steps(vel):
    return [(b, p) for b in range(NB) for p in range(16) if vel[b, p] > 0]

def measure_ours(px):
    base = render_chain(px, solos="1,62")
    b1 = load(base + ".solo1.f32").mean(axis=1); d = load(base + ".solo62.f32").mean(axis=1)
    return step_fc2(b1, 0.0, OSTEP)[0], step_fc2(b1 + d, 0.0, OSTEP)[0]

def reliability(steps, RF, RN, S, X):
    """per trig step: '' (reliable) or the reason the reference's value cannot be read there. S, X: our bass solo and our
    bass + drums, measured on the data BEFORE the refit (prior_fc), so the set of readable steps does not move with the
    velocities."""
    why = {}
    L = np.log2(np.maximum(RF, 1.0))
    for i, (b, p) in enumerate(steps):
        t = bar_t(b, p); r = ""
        if any(a <= t < c for a, c in VOICE2): r = "voice"
        elif DARK[0] <= t < DARK[1]: r = "dark"
        elif RN[b, p] < 5 or not np.isfinite(RF[b, p]): r = "frames"
        elif RF[b, p] > CEIL: r = "ceiling"
        elif DRUM[b] and not (np.isfinite(X[b, p]) and abs(np.log2(X[b, p] / S[b, p])) <= 0.1): r = "drums"
        elif DRUM[b] and RF[b, p] < KICK_FLOOR: r = "kick band"
        else:
            nb = [L[bb, pp] for bb, pp in steps[max(0, i - 3):i] + steps[i + 1:i + 4]
                  if RN[bb, pp] >= 5 and np.isfinite(RF[bb, pp]) and not any(a <= bar_t(bb, pp) < c for a, c in VOICE2)]
            # a drum hit or a glitch: more than 1.5 octaves from the reference's own neighbours AND from the previous fit
            if len(nb) >= 3 and abs(L[b, p] - np.median(nb)) > 1.5 and abs(L[b, p] - np.log2(S[b, p])) > 1.5:
                r = "outlier"
        why[(b, p)] = r
    return why

def fit_stats(steps, why, RF, S):
    e = np.array([np.log2(S[b, p] / RF[b, p]) for b, p in steps if not why[(b, p)] and np.isfinite(S[b, p])])
    return float(np.sqrt(np.mean(e ** 2))), float(np.abs(e).max()), len(e)

def step_slope(px, vel, dv=6):
    """d log2(fc) / d vel per trig step, from one render with every bass velocity moved by dv (down where it would clip)"""
    S0 = measure_ours(px)[0]
    v1 = vel.copy(); up = vel + dv <= 127; v1[vel > 0] = np.where(up, vel + dv, vel - dv)[vel > 0]
    bass_vel_write(v1); build(); S1 = measure_ours(px + "_d")[0]; bass_vel_write(vel); build()
    with np.errstate(invalid="ignore", divide="ignore"):
        sl = np.log2(S1 / S0) / np.where(up, dv, -dv)
    # a smooth law of slope vs cutoff (pooled over every step), for steps whose own slope is not usable
    steps = trig_steps(vel); xs = np.array([np.log2(S0[b, p]) for b, p in steps]); ys = np.array([sl[b, p] for b, p in steps])
    ok = np.isfinite(xs) & np.isfinite(ys) & (ys > 0.003) & (S0[vel > 0] < 14000) & (S1[vel > 0] < 14000)
    edges = np.arange(6, 14.5, 0.5); law = []
    for a in edges:
        s = ok & (xs >= a - 0.5) & (xs < a + 0.5)
        law.append(np.median(ys[s]) if s.sum() >= 4 else np.nan)
    law = np.array(law); g = np.isfinite(law); law = np.interp(edges, edges[g], law[g])
    np.save(os.path.join(OUT, "m606_slope.npy"), np.array([sl, S0]))
    return sl, S0, (edges, law)

def prior_fc(S, X):
    """the reliability judgement is made once, on the data before the refit, and kept: (S, X) of that first run"""
    c = os.path.join(OUT, "m606_prior.npy")
    if not os.path.exists(c): np.save(c, np.array([S, X]))
    return tuple(np.load(c))

def step_name(b, p):
    n = b // 4
    return (f"C{n + 1:02d}" if n < 16 else f"D{n - 15:02d}") + f" step {16 * (b % 4) + p + 1}"

def refit_report(px="rrep", lim=0.15):
    """the per-step error table of the current data (every trig step) -> rms / max over the reliable steps"""
    RF, RP, RN = ref_steps2(); vel = bass_vel_read(); steps = trig_steps(vel)
    S, X = measure_ours(px); why = reliability(steps, RF, RN, *prior_fc(S, X))
    rms, mx, n = fit_stats(steps, why, RF, S)
    from collections import Counter
    print(f"{len(steps)} trig steps; reliable {n}: rms {rms:.3f} oct, max |err| {mx:.2f} oct; "
          f"over {lim} oct: {sum(1 for b, p in steps if not why[(b, p)] and abs(np.log2(S[b, p] / RF[b, p])) > lim)}")
    print("not readable:", dict(Counter(w for w in why.values() if w)))
    for b, p in steps:
        e = np.log2(S[b, p] / RF[b, p]) if np.isfinite(S[b, p]) and np.isfinite(RF[b, p]) else np.nan
        if why[(b, p)] or abs(e) > lim:
            if why[(b, p)] and not (np.isfinite(e) and abs(e) > lim): continue
            print(f"  {step_name(b, p):14s} {bar_t(b, p):6.2f} s vel {vel[b, p]:3d}  ref {RF[b, p]:6.0f} Hz  ours {S[b, p]:6.0f} Hz"
                  f"  {e:+.2f} oct  {why[(b, p)] or 'reliable'}")
    return S, why

def bar_table(px="rbar"):
    """the per-bar summary for notes/motm-full.md s. 1 (markdown): the median of the readable trig steps' cutoffs"""
    RF, RP, RN = ref_steps2(); vel = bass_vel_read(); steps = trig_steps(vel)
    S, X = measure_ours(px); why = reliability(steps, RF, RN, *prior_fc(S, X))
    names = {"H": "legato", "G": "gated", "P": "pings"}
    print("| bar | ref time | pattern | bass | ref cutoff | ours | error (oct) | readable steps | velocity | sweep (ENV→LPG = v·72/127) |")
    print("|---|---|---|---|---|---|---|---|---|---|")
    for b in range(NB):
        st = [(bb, p) for bb, p in steps if bb == b]; ok = [(bb, p) for bb, p in st if not why[(bb, p)] and np.isfinite(S[bb, p])]
        v = [vel[bb, p] for bb, p in st]
        r = np.median([RF[x] for x in ok]) if ok else np.nan; o = np.median([S[x] for x in ok]) if ok else np.nan
        e = f"{np.log2(o / r):+.2f}" if ok else "–"
        n = b // 4; pat = f"C{n + 1:02d}" if n < 16 else f"D{n - 15:02d}"
        rs = f"{r:.0f}" if ok else "–"; os_ = f"{o:.0f}" if ok else "–"
        print(f"| {b} | {bar_t(b):.1f} s | {pat} | {names[REGIME[b]]} | {rs} | {os_} | {e} | {len(ok)} / {len(st)} | {min(v)}–{max(v)} |"
              f" {round(min(v) * MF_AMT / 127)}–{round(max(v) * MF_AMT / 127)} |")

def borrowed_targets(steps, why, RF, S0):
    """a target for a step the reference cannot be read at, borrowed from readable steps: the median of their own
    before-refit error log2(RF / S0), applied to this step's before-refit cutoff S0. First the readable trig steps around
    it (three on each side, same bar or the next / previous one, within an octave of its cutoff); if none, every readable
    step whose before-refit cutoff was within a quarter octave of its own (at least five; the overshoot depended on
    brightness: -1.0 oct for steps read at 14 kHz or more, -0.5 at 10 kHz, -0.2 at 7 kHz, ~0 under 6 kHz). The dark
    passage gets none (its check is the band-energy ratio, notes/accent.md)."""
    T = {}; src = {}
    ok = [(b, p) for b, p in steps if not why[(b, p)] and np.isfinite(S0[b, p])]
    for i, (b, p) in enumerate(steps):
        if not why[(b, p)] or why[(b, p)] == "dark" or not np.isfinite(S0[b, p]): continue
        nb = [(bb, pp) for bb, pp in steps[max(0, i - 3):i] + steps[i + 1:i + 4] if (bb, pp) in ok and abs(bb - b) <= 1
              and abs(np.log2(S0[bb, pp] / S0[b, p])) <= 1.0]
        how = "neighbours"
        if not nb: nb = [x for x in ok if abs(np.log2(S0[x] / S0[b, p])) <= 0.25]; how = "brightness"
        if len(nb) >= (1 if how == "neighbours" else 5):
            T[(b, p)] = S0[b, p] * 2 ** float(np.median([np.log2(RF[x] / S0[x]) for x in nb])); src[(b, p)] = how
    return T, src

def refit(rounds=10, gain=0.8, max_dv=16):
    RF, RP, RN = ref_steps2()
    vel = bass_vel_read(); steps = trig_steps(vel); v0 = vel.copy()
    sl, S, (le, law) = step_slope("rfit", vel)
    S, X = measure_ours("rfit")
    S0, X0 = prior_fc(S, X)
    why = reliability(steps, RF, RN, S0, X0)
    BT, src = borrowed_targets(steps, why, RF, S0)
    tgt = {x: RF[x] for x in steps if not why[x]}; tgt.update(BT)
    from collections import Counter
    print(f"targets: {len(steps) - len(tgt)} steps keep their velocity; borrowed: {dict(Counter(src.values()))}")
    hist = []; best = (fit_stats(steps, why, RF, S)[0], vel.copy(), S.copy())
    print(f"round 0: rms {best[0]:.3f} max {fit_stats(steps, why, RF, S)[1]:.2f} over {fit_stats(steps, why, RF, S)[2]} reliable steps")
    lawf = lambda f: float(np.interp(np.log2(max(f, 64.0)), le, law))
    stall = 0
    for r in range(1, rounds + 1):
        nv = vel.copy()
        for (b, p), t in tgt.items():
            if not np.isfinite(S[b, p]): continue
            e = np.log2(S[b, p] / t); k = lawf(S[b, p])
            if abs(e) < 0.5 * k: continue                       # inside half a velocity quantum: leave it
            d = int(np.clip(np.round(-gain * e / k), -max_dv, max_dv)) or int(-np.sign(e))
            nv[b, p] = int(np.clip(vel[b, p] + d, 1, 127))
        if (nv == vel).all(): print(f"round {r}: nothing moves"); break
        bass_vel_write(nv); build(); S2, X2 = measure_ours("rfit")
        rms, mx, n = fit_stats(steps, why, RF, S2)
        eb = [np.log2(S2[x] / t) for x, t in BT.items()]
        print(f"round {r}: rms {rms:.3f} max {mx:.2f} over {n}; borrowed targets rms {np.sqrt(np.mean(np.square(eb))):.3f};"
              f" {int((nv != vel).sum())} steps moved", flush=True)
        hist.append((r, rms, mx))
        vel, S, X = nv, S2, X2
        if rms < best[0] - 0.002: best = (rms, vel.copy(), S.copy()); stall = 0
        else:
            stall += 1
            if stall >= 2: break
    bass_vel_write(best[1]); build()
    np.save(os.path.join(OUT, "m606_refit.npy"), np.array([v0, best[1]]))
    print(f"kept rms {best[0]:.3f}; {int((best[1] != v0).sum())} of {len(steps)} trig velocities changed")
    return v0, best[1]


# ---- the 606 voices: measurements (the same functions on the reference's averaged hits and on our renders) ---------
TOB = 100 * 2 ** (np.arange(0, 21) / 3)          # 1/3-octave centres 100 Hz .. 10.2 kHz, then 12.9 / 16 k
TOB = np.r_[TOB, 12900.0]
def third_oct(S, f):
    e = []
    for c in TOB:
        lo, hi = c / 2 ** (1 / 6), c * 2 ** (1 / 6); s = (f >= lo) & (f < hi)
        e.append(10 * np.log10(S[s].sum() + 1e-15))
    e = np.array(e); return e - e.max()

def env_band(x, lo, hi, hop=0.002, win=0.005):
    n = int(win * SR); w = np.hanning(n); f = np.fft.rfftfreq(n, 1 / SR); s = (f >= lo) & (f < hi)
    h = int(hop * SR)
    return np.array([10 * np.log10((np.abs(np.fft.rfft(x[i:i + n] * w)) ** 2)[s].sum() + 1e-20) for i in range(0, len(x) - n, h)])

def decay_times(e, hop=0.002, ths=(-6, -10, -20, -30)):
    ip = int(np.argmax(e)); out = {}
    for th in ths:
        j = np.where(e[ip:] < e[ip] + th)[0]
        out[th] = round((ip + j[0]) * hop * 1000, 1) if len(j) else None
    return out

def pitch_track(x, ms_list=(1, 5, 10, 15, 20, 30, 40, 60, 80, 100, 130, 160, 200)):
    """our renders are clean: the period between upward zero crossings of the low band (< 700 Hz)"""
    from scipy.signal import butter, sosfiltfilt
    y = sosfiltfilt(butter(4, 700, "lp", fs=SR, output="sos"), x)
    z = np.where((y[:-1] <= 0) & (y[1:] > 0))[0].astype(float)
    z += -y[z.astype(int)] / (y[z.astype(int) + 1] - y[z.astype(int)])
    if len(z) < 3: return [0.0] * len(ms_list)
    tm = 0.5 * (z[1:] + z[:-1]) / SR * 1000; fr = SR / np.diff(z)
    return [float(np.interp(ms, tm, fr)) for ms in ms_list]

def pitch_track_fft(x, ms_list=(1, 5, 10, 15, 20, 30, 40, 60, 80, 100, 130, 160, 200)):
    N = int(0.016 * SR); w = np.hanning(N); f = np.fft.rfftfreq(1 << 15, 1 / SR); s = (f > 30) & (f < 600)
    out = []
    for ms in ms_list:
        i = max(0, int(ms * SR / 1000) - N // 2)
        S = np.abs(np.fft.rfft(x[i:i + N] * w, 1 << 15)) ** 2
        out.append(float(f[s][np.argmax(S[s])]))
    return out

def voice_metrics(x, lo=150, hi=16000):
    """x: mono, the hit at t = 0 (onset at the first sample above -40 dB of the peak)"""
    i0 = int(np.argmax(np.abs(x) > np.abs(x).max() * 0.01)); x = x[max(0, i0 - 24):]
    seg = x[:int(0.05 * SR)]; w = np.hanning(len(seg)); S = np.abs(np.fft.rfft(seg * w)) ** 2; f = np.fft.rfftfreq(len(seg), 1 / SR)
    sel = (f >= lo) & (f < hi)
    cen = float((f[sel] * S[sel]).sum() / max(S[sel].sum(), 1e-30))
    return dict(peak=db(np.abs(x).max()), centroid=cen, toct=third_oct(S, f), x=x)

# the reference, measured on its own averaged hits (scratchpad m6/ scripts, notes/motm-full.md s. A2)
REF_VOICE = {
    "kick": dict(pitch={1: 226, 5: 217, 10: 202, 15: 150, 30: 100, 60: 85, 100: 56, 160: 47},
                 decay={-6: 17, -10: 20, -20: 84}, click_db=-12),
    "snare": dict(centroid=3782, decay={-6: 24, -10: 66, -20: 126}, band=(1000, 16000),
                  toct={897: 0.0, 1131: -8.5, 1425: -9.5, 1795: -8.3, 2262: -7.7, 2850: -6.5, 3591: -5.7, 4525: -4.6,
                        5701: -3.8, 7183: -4.1, 9050: -3.9, 11403: -6.2}),
    "hat": dict(centroid=5832, decay={-6: 12, -10: 18, -20: 42, -30: 54}, band=(4000, 16000),
                toct={2850: -19.0, 3591: -11.2, 4525: -8.1, 5701: -4.4, 7183: -2.8, 9050: -0.2, 11403: -3.5}),
    "ohat": dict(centroid=5800, decay={-6: 36, -10: 60, -20: 132}, band=(5000, 6500),
                 toct={2262: -8.9, 2850: -11.5, 3591: -10.1, 4525: -8.5, 5701: 0.0, 7183: -8.6, 9050: -12.4, 11403: -15.0}),
    "cym": dict(centroid=5767, decay={-20: 90}, band=(8500, 9000), linec=14.0,
                toct={2262: -9.2, 2850: -13.3, 3591: -12.5, 4525: -6.2, 5701: -2.9, 7183: -6.7, 9050: 0.0, 11403: -1.3},
                lines=[2666, 2848, 3032, 3410, 4099, 4374, 5080, 5540, 8748, 9920, 10233, 11520, 12296, 13122]),
}
VOICES = {"kick": (0, 30), "snare": (1, 55), "hat": (2, 66), "ohat": (3, 66), "cym": (4, 54), "tom": (5, 42)}

def render_voice(name, vel=1.0, total=0.6, extra=None):
    ids = [l.split("\t") for l in subprocess.run([M606, "list"], capture_output=True, text=True).stdout.strip().split("\n")]
    idx = [int(l[0]) for l in ids if len(l) > 1 and l[1] == "606 KICK"][0] + VOICES[name][0]
    p = os.path.join(OUT, f"v606_{name}.{os.getpid()}.f32")            # per process: searches run side by side
    env = dict(os.environ); env.update(extra or {})
    subprocess.run([M606, "sound", str(idx), str(VOICES[name][1]), str(vel), "0.05", str(total), p], check=True, env=env)
    x = load(p).mean(axis=1); os.remove(p)
    return x

def kit_report(names=None, extra=None):
    for nm in names or ["kick", "snare", "hat", "ohat", "cym", "tom"]:
        x = render_voice(nm, extra=extra); m = voice_metrics(x); r = REF_VOICE.get(nm, {})
        print(f"== {nm}: peak {m['peak']:.1f} dBFS, centroid {m['centroid']:.0f} Hz" + (f" (ref {r['centroid']})" if 'centroid' in r else ""))
        band = r.get("band", (20, 20000))
        print("   decay", decay_times(env_band(m['x'], *band)), " ref", r.get("decay"))
        if nm in ("kick", "tom"):
            ms = (1, 5, 10, 15, 30, 60, 100, 160)
            print("   pitch", [round(v) for v in pitch_track(m['x'], ms)], " ref", list(r.get("pitch", {}).values()) if r else "")
            e_all = env_band(m['x'], 30, 16000); e_hf = env_band(m['x'], 2000, 8000)
            print(f"   click (2-8 kHz re all, first 5 ms) {np.max(e_hf[:3]) - np.max(e_all[:3]):.1f} dB  ref {r.get('click_db')}")
            print("   decay all-band", decay_times(env_band(m['x'], 30, 16000)), " HF 2-8k", decay_times(env_band(m['x'], 2000, 8000)), " ref HF {-6: 5, -10: 6.5, -20: 10}")
        if "toct" in r:
            ours = dict(zip(TOB.round(), m['toct']))
            print("   1/3 oct  " + " ".join(f"{int(c):>6d}" for c in r['toct']))
            print("     ref    " + " ".join(f"{v:6.1f}" for v in r['toct'].values()))
            print("     ours   " + " ".join(f"{np.interp(np.log2(c), np.log2(TOB), m['toct']):6.1f}" for c in r['toct']))
        else:
            print("   1/3 oct " + " ".join(f"{int(c)}:{v:.0f}" for c, v in zip(TOB, m['toct']) if c >= 1000))

# ---- a small random search for a voice's recipe (the kit was found this way, then rounded by hand) -----------------
def line_contrast(x, a=0.01, b=0.11):
    """metal: the mean height (dB) of the 15 strongest spectral lines over their local median, 2.5 - 15.5 kHz"""
    from scipy.signal import find_peaks
    seg = x[int(a * SR):int(b * SR)]; w = np.hanning(len(seg)); NF = 1 << 14
    D = 10 * np.log10(np.abs(np.fft.rfft(seg * w, NF)) ** 2 + 1e-15); f = np.fft.rfftfreq(NF, 1 / SR)
    med = np.convolve(D, np.ones(81) / 81, "same")
    pk, _ = find_peaks(D - med, distance=40); pk = [p for p in pk if 2500 < f[p] < 15500]
    h = np.sort((D - med)[pk])[::-1][:15]
    return float(h.mean()) if len(h) else 0.0

def voice_cost(nm, x):
    m = voice_metrics(x); r = REF_VOICE[nm]; c = 0.0; parts = {}
    if "toct" in r:
        ours = np.array([np.interp(np.log2(k), np.log2(TOB), m['toct']) for k in r['toct']]); ref = np.array(list(r['toct'].values()))
        d = (ours - ours.max()) - (ref - ref.max()); parts['spec'] = float(np.sqrt(np.mean((d - d.mean()) ** 2))); c += parts['spec'] / 3
    if "centroid" in r: parts['cen'] = float(abs(np.log2(m['centroid'] / r['centroid']))); c += 2 * parts['cen']
    if "linec" in r: parts['lines'] = line_contrast(m['x']); c += abs(parts['lines'] - r['linec']) / 4
    dt = decay_times(env_band(m['x'], *r['band']), ths=tuple(r['decay']))
    parts['dec'] = float(sum(abs(np.log2((dt[k] or 400) / v)) for k, v in r['decay'].items()) / len(r['decay'])); c += 2 * parts['dec']
    if nm in PEAK_MIN: parts['peak'] = m['peak']; c += max(0.0, PEAK_MIN[nm] - m['peak']) / 3   # loud enough at LEVEL 1
    return c, parts, m, dt

PEAK_MIN = {"snare": -12.0, "hat": -20.0, "ohat": -22.0, "cym": -20.0}

SPACE = {   # param: (lo, hi)
    "h1": (0, 1), "h2": (0, 1), "h3": (0, 1), "h4": (0, 1), "h5": (0, 1), "h6": (0, 1), "h7": (0, 1), "h8": (0, 1),
    "series": (0, 1), "scan_tilt": (0.3, 1), "fold": (0, 0.8), "sym": (0.3, 0.7), "mod_rate": (0.35, 1.0),
    "mod_shape": (0, 1), "fm": (0, 1), "am": (0, 0.6), "lpg_decay": (0.1, 0.85), "env_dec": (0.05, 0.6), "tune": (0.25, 0.75), "wood": (0, 0.6), "wood_tone": (0, 1),
}
def search(nm, n=200, seed=1, fixed=None, routes=None, space=None):
    rng = np.random.default_rng(seed); best = (1e9, None)
    space = dict(space or SPACE)
    if os.environ.get("START"):    # START="h1=..,..": begin the local search from this recipe
        v0 = {k: float(x) for k, x in (kv.split("=") for kv in os.environ["START"].split(","))}
        best = (1e9, {k: v0.get(k, (b[0] + b[1]) / 2) for k, b in space.items()})
    for i in range(n):
        if best[1] is None or rng.random() < 0.4:
            v = {k: float(rng.uniform(*b)) for k, b in space.items()}
        else:
            v = {k: float(np.clip(best[1][k] + rng.normal(0, 0.08 * (b[1] - b[0])), *b)) for k, b in space.items()}
        if "tune" in v: v["tune"] = round(v["tune"] * 48) / 48
        if "series" in v: v["series"] = float(v["series"] > 0.5)
        v2 = dict(v); v2.update(fixed or {})
        e = {"OVR": ",".join(f"{k}={x:.4f}" for k, x in v2.items())}
        if routes: e["ROUTES"] = routes
        try: x = render_voice(nm, extra=e)
        except subprocess.CalledProcessError: continue
        if np.abs(x).max() < 1e-4: continue
        c, parts, m, dt = voice_cost(nm, x)
        if c < best[0]:
            best = (c, v); print(f"{i:4d} cost {c:.3f} {parts} decay {dt} cen {m['centroid']:.0f}\n      OVR={e['OVR']}", flush=True)
    return best

# ---- the chain: render it and measure the per-bar sweep against the reference ------------------------------------
SECS = NB * 16 * STEP + 1.5
def render_chain(px="mf", solos="1", extra=None):
    env = dict(os.environ); env.update(extra or {})
    if solos: env["SOLOS"] = solos
    subprocess.run([M606, "chain", f"{SECS:.2f}", os.path.join(OUT, px)], check=True, env=env)
    return os.path.join(OUT, px)

def chain_measure(px="mf", rerender=True, save_corr=False):
    base = render_chain(px) if rerender else os.path.join(OUT, px)
    x = load(base + ".solo1.f32").mean(axis=1)
    cache = base + ".steps.npy"
    if os.path.exists(cache): os.remove(cache)
    P = step_fc(x, 0.0, NB, cache, step=OSTEP)
    T, bad = targets()
    err_bar = np.full(NB, np.nan); rows = []
    for b in range(NB):
        sel = ONS if REGIME[b] == "G" else list(range(16))
        t = np.array([T[b, k] for k in sel]); o = np.array([P[b, k] for k in sel])
        ok = np.isfinite(t) & np.isfinite(o)
        if ok.sum():
            err_bar[b] = float(np.log2(np.median(o[ok]) / np.median(t[ok])))
        rows.append((b, REGIME[b], np.median(t[ok]) if ok.sum() else np.nan, np.median(o[ok]) if ok.sum() else np.nan, err_bar[b]))
    for b, r, t, o, e in rows:
        print(f"bar {b:2d} {bar_t(b):6.1f}s {r}  ref {t:7.0f} Hz  ours {o:7.0f} Hz  err {e:+.2f} oct")
    e = err_bar[np.isfinite(err_bar)]
    print(f"per-bar error: rms {np.sqrt(np.mean(e ** 2)):.3f} oct, max |e| {np.abs(e).max():.2f} oct, bars > 0.3 oct: {int((np.abs(e) > 0.3).sum())} / {len(e)}")
    # per-step error for the closed loop
    D = np.log2(np.where(np.isfinite(T) & np.isfinite(P), T / np.maximum(P, 1.0), 1.0))
    if save_corr:
        cp = os.path.join(OUT, "m606_corr.npy")
        C = np.load(cp) if os.path.exists(cp) else np.zeros((NB, 16))
        C = C + 0.8 * np.clip(D, -1.5, 1.5)
        np.save(cp, C)
    return err_bar, P

# ---- levels: the chain through spring, leveller, master and soft clip (the default effects) ----------------------
SECTIONS = [("bass alone, legato", 0, 5), ("bass alone, gated", 5, 17), ("pings", 17, 24), ("drums: kick + hat", 25, 39),
            ("+ snare", 39, 46), ("+ cymbal (peak)", 46, 58), ("four on the floor", 58, 64), ("after the drums", 64, 74)]
def level(px="mfl", rerender=True):
    from scipy.signal import resample_poly
    base = render_chain(px, solos="1,62") if rerender else os.path.join(OUT, px)
    mix = load(base + ".mix.f32"); pre = load(base + ".pre.f32"); gr = np.fromfile(base + ".gr.f32", dtype=np.float32)
    b1, d = load(base + ".solo1.f32").mean(axis=1), load(base + ".solo62.f32").mean(axis=1)
    e = lambda x: 10 * np.log10(np.mean(x ** 2) + 1e-20)
    sl = lambda x, a, b: x[int(16 * a * OSTEP * SR):int(16 * b * OSTEP * SR)]
    end = int(NB * 16 * OSTEP * SR)
    res = {}
    for nm, a, b in SECTIONS:
        r = e(sl(mix, a, b)); res[nm] = r
        extra = f", drums {e(sl(d, a, b)) - e(sl(b1, a, b)):+.1f} dB re the bass (dry)" if a >= 25 and b <= 64 else ""
        print(f"{nm:22s} bars {a:2d}-{b - 1:2d}: RMS {r:6.1f} dBFS{extra}")
    tp = 20 * np.log10(np.abs(resample_poly(pre[:end], 4, 1, axis=0)).max())
    print(f"whole: RMS {e(mix[:end]):.1f} dBFS; pre-clip sample peak {20 * np.log10(np.abs(pre[:end]).max()):.2f} dBFS, true peak (4x) {tp:.2f} dBFS;"
          f" out peak {20 * np.log10(np.abs(mix).max()):.2f}; NaN {int((~np.isfinite(mix)).sum())}; mean GR {gr.mean():.1f} dB;"
          f" after the END {e(mix[end + int(0.5 * SR):]) if len(mix) > end + SR else float('nan'):.1f} dBFS")
    return res

# ---- the drums of our render, transcribed per track (each track solo) against the reference's transcription ------
def expect_mask(t, b):
    """the reference's drum machine in bar b (notes/motm-full.md s. 2), t = 1 kick 2 snare 3 hat 4 open hat 5 cymbal"""
    M = lambda *st: sum(1 << x for x in st)
    if t == 1:
        return M(8, 11, 12) if b == 24 else M(0, 4, 8, 11, 12) if 25 <= b <= 57 else M(0, 4, 8, 12) if 58 <= b <= 62 else M(0, 4) if b == 63 else 0
    if t == 2: return M(12) if b == 39 else M(4, 12) if 40 <= b <= 57 else 0
    if t == 3: return M(10, 14) if b == 24 else M(2, 6, 10, 14) if 25 <= b <= 57 else 0
    if t == 4: return M(13, 15) if b == 45 else M(1, 7, 9, 15) if 46 <= b <= 57 else 0
    if t == 5: return M(3, 5, 11, 13) if 46 <= b <= 57 else 0
    return 0

def drums(px="mfd"):
    base = render_chain(px, solos="2,4,8,16,32")
    ok = tot = 0; offs = []
    for t in range(1, 6):
        x = load(base + f".solo{1 << t}.f32").mean(axis=1); e = x ** 2
        thr = e.max() * 10 ** (-30 / 10); bad = []
        for b in range(NB):
            m = 0
            for st in range(16):
                a = int((16 * b + st) * OSTEP * SR)
                pre = e[max(0, a - 960):max(1, a - 480)].mean()            # 20 .. 10 ms before the step
                seg = e[a:a + 720]                                        # the first 15 ms of the step
                post = np.convolve(seg, np.ones(48) / 48, "same")
                if seg.max() > thr and post.max() > 10 * pre:            # a new hit: 10 dB over what rang before
                    m |= 1 << st
                    env = np.convolve(e[a - 480:a + 720], np.ones(24) / 24, "same")
                    on = np.argmax(env > 4 * max(pre, 1e-12)) - 480; offs.append(on / SR * 1000)
            tot += 1; ok += m == expect_mask(t, b)
            if m != expect_mask(t, b): bad.append(b)
        print(f"track {t + 1}: {NB - len(bad)} / {NB} bars as the reference" + (f"; differ: {bad}" if bad else ""))
    print(f"drum bars right: {ok} / {tot}; onsets re the grid: median {np.median(offs):+.1f} ms, max |.| {np.abs(offs).max():.1f} ms")

# ---- the listening files (build/listen/, 48 kHz 16-bit) ------------------------------------------------------------
def listen():
    os.makedirs(LISTEN, exist_ok=True)
    base = render_chain("mfl", solos="1,62")
    end = int(NB * 16 * OSTEP * SR) + int(1.0 * SR)
    dry = load(base + ".dry.f32").mean(axis=1)[:end]; mix = load(base + ".mix.f32")[:end]; drm = load(base + ".solo62.f32").mean(axis=1)
    g = 10 ** (-1 / 20) / np.abs(dry).max()                 # the dry sum peaks over full scale: normalised to -1 dBFS
    write_wav(os.path.join(LISTEN, "motm-full.wav"), dry * g, ch=1)
    write_wav(os.path.join(LISTEN, "motm-full-fx.wav"), mix, ch=2)
    # A/B: bars 46 .. 50 (the fullest kit, 177.4 s in the reference), loudness (RMS) matched
    ref = ref_mono(); a, b = int(bar_t(46) * SR), int(bar_t(51) * SR)
    r = ref[a:b]; o = dry[int(16 * 46 * OSTEP * SR):int(16 * 51 * OSTEP * SR)]
    o = o * np.sqrt(np.mean(r ** 2) / np.mean(o ** 2))
    pk = max(np.abs(r).max(), np.abs(o).max()); k = min(1.0, 10 ** (-1 / 20) / pk)
    write_wav(os.path.join(LISTEN, "motm-ab-drums.wav"), np.concatenate([r * k, np.zeros(int(0.5 * SR)), o * k]), ch=1)
    # the kit: each voice alone, four hits a beat apart, then the kit's pattern alone for four bars (bars 46 .. 49)
    parts = []
    for nm in ["kick", "snare", "hat", "ohat", "cym", "tom"]:
        x = render_voice(nm, total=4 * 4 * OSTEP)
        hit = x[:int(4 * OSTEP * SR)]
        parts += [np.tile(hit, 4), np.zeros(int(0.4 * SR))]
    parts.append(drm[int(16 * 46 * OSTEP * SR):int(16 * 50 * OSTEP * SR)])
    kit = np.concatenate(parts); kit *= min(1.0, 10 ** (-1 / 20) / np.abs(kit).max())
    write_wav(os.path.join(LISTEN, "606-kit.wav"), kit, ch=1)
    # before -> after: the kit's pattern (bars 46 .. 49) as it was, 0.5 s, as it is now; one gain for both
    new = drm[int(16 * 46 * OSTEP * SR):int(16 * 50 * OSTEP * SR)]
    cache = os.path.join(OUT, "m606_old_kit.npy")
    old = kit_pattern(os.environ["M606_OLD"]) if os.environ.get("M606_OLD") else (np.load(cache) if os.path.exists(cache) else None)
    files = ["motm-full.wav", "motm-full.m4a", "motm-full-fx.wav", "motm-full-fx.m4a", "motm-ab-drums.wav", "606-kit.wav"]
    if old is not None:
        np.save(cache, old)
        ba = np.concatenate([old, np.zeros(int(0.5 * SR)), new]); ba *= min(1.0, 10 ** (-1 / 20) / np.abs(ba).max())
        write_wav(os.path.join(LISTEN, "606-kit-before-after.wav"), ba, ch=1); files.append("606-kit-before-after.wav")
    write_wav(os.path.join(LISTEN, "noise-fg-demo.wav"), noise_fg_demo(), ch=1); files.append("noise-fg-demo.wav")
    m4a(os.path.join(LISTEN, "motm-full.wav")); m4a(os.path.join(LISTEN, "motm-full-fx.wav"))
    for f in files:
        print(os.path.join(LISTEN, f), f"{os.path.getsize(os.path.join(LISTEN, f)) / 1e6:.1f} MB")

# ---- the kit's score, before -> after (notes/noise-fg.md) ----------------------------------------------------------
def kick_figures(x):
    m = voice_metrics(x); xx = m['x']
    pt = pitch_track(xx, (1, 5, 10, 15, 30, 60, 100, 160))
    e_all = env_band(xx, 30, 16000); e_hf = env_band(xx, 2000, 8000)
    return dict(peak=m['peak'], pitch=[round(v) for v in pt], decay=decay_times(e_all, ths=(-6, -10, -20)),
                click=float(np.max(e_hf[:3]) - np.max(e_all[:3])), hf=decay_times(e_hf, ths=(-6, -10, -20)))

def score(old=None):
    old = old or os.environ.get("M606_OLD")
    global M606
    rows = []
    for tag, binary in (("before", old), ("after", M606)):
        if not binary or not os.path.exists(binary): continue
        keep = M606; M606 = binary
        for nm in ["kick", "snare", "hat", "ohat", "cym", "tom"]:
            x = render_voice(nm)
            if nm in ("kick", "tom"):
                k = kick_figures(x)
                print(f"{tag:6s} {nm:5s} peak {k['peak']:.1f} pitch {k['pitch']} decay {k['decay']} click {k['click']:.1f} dB HF {k['hf']}")
            else:
                c, parts, m, dt = voice_cost(nm, x)
                r = REF_VOICE[nm]
                ours = [float(np.interp(np.log2(c_), np.log2(TOB), m['toct'])) for c_ in r['toct']]
                print(f"{tag:6s} {nm:5s} cost {c:.3f} " + " ".join(f"{k_} {float(v):.2f}" for k_, v in parts.items()) +
                      f" centroid {m['centroid']:.0f} decay {dt}\n        1/3 oct " + " ".join(f"{int(c_)}:{o:.1f}" for c_, o in zip(r['toct'], ours)))
        M606 = keep

# ---- the listening files of the noise / FG pass (notes/noise-fg.md) -------------------------------------------------
def render_notes(idx, total, events, ovr="", routes=None):
    """`m606 notes`: one factory sound on track 1, dry; events (t, note, vel, len)"""
    p = os.path.join(OUT, f"nfg_{os.getpid()}.f32")
    env = dict(os.environ); env.pop("ROUTES", None); env["OVR"] = ovr
    if routes: env["ROUTES"] = routes
    subprocess.run([M606, "notes", str(idx), f"{total:.3f}", p] + [f"{t:.4f}:{n}:{v:.3f}:{l:.4f}:0" for t, n, v, l in events], check=True, env=env)
    x = load(p).mean(axis=1); os.remove(p); return x

def noise_fg_demo():
    """the three noise colours through the gate (held open, then struck), an FG pitch sweep at three decays, FG CYCLE as an LFO"""
    mute = "h1=0,h2=0,h3=0,h4=0,h5=0,h6=0,h7=0,h8=0,fold=0,wood=0,level=1,pan=0.5"
    parts = []
    for col in (0.0, 0.5, 1.0):                               # LOW, FLAT, HIGH: 1.5 s through the open gate, 4 strikes
        parts.append(render_notes(0, 1.5, [(9.0, 60, 0.0, 0.01)],          # (a note after the end: `notes` wants one)
                                  f"{mute},noise=1,noise_color={col},lpg_mode=0.5,lpg_level=0.75,lpg_decay=0.5"))
        parts.append(render_notes(0, 2.2, [(0.05 + 0.5 * i, 60, 1.0, 0.05) for i in range(4)],
                                  f"{mute},noise=1,noise_color={col},lpg_mode=0.5,lpg_decay=0.62,lpg_vel=1", "ENV:LPG:50"))
        parts.append(np.zeros(int(0.4 * SR)))
    sine = "h1=1,h2=0,h3=0,h4=0,h5=0,h6=0,h7=0,h8=0,fold=0,wood=0,fm=0,level=1,lpg_mode=1,lpg_vel=1,lpg_decay=0.7,lpg_reso=0"
    for dec in (0.05, 0.2, 1.0):                              # FG -> PITCH +24 st, decay 50 ms / 200 ms / 1 s
        v = np.log2(dec / 0.001) / np.log2(10000.0)
        parts.append(render_notes(0, 2.6, [(0.05 + 0.65 * i, 36, 1.0, 0.3) for i in range(4)],
                                  f"{sine},fg_pitch=0.8536,fg_dec={v:.4f},fg_atk=0", "ENV:LPG:60"))
    parts.append(np.zeros(int(0.4 * SR)))
    # FG CYCLE as an LFO: 150 ms up / 250 ms down, +2 st of vibrato and a tremolo through the gate, one held note
    parts.append(render_notes(0, 4.5, [(0.05, 57, 1.0, 4.0)],
                              f"{sine},lpg_level=0.35,lpg_mode=0.5,fg_mode=1,fg_atk={np.log2(150) / np.log2(10000):.4f},"
                              f"fg_dec={np.log2(250) / np.log2(10000):.4f},fg_pitch={0.5 + 0.5 * np.sqrt(2 / 48):.4f},fg_lpg=0.8"))
    x = np.concatenate(parts)
    return x * min(1.0, 10 ** (-1 / 20) / np.abs(x).max())

def kit_pattern(m606_bin):
    """the drums alone for bars 46 .. 49 of the chain (the full kit), dry and mono"""
    global M606
    keep = M606; M606 = m606_bin
    base = render_chain("kitp", solos="62")
    M606 = keep
    d = load(base + ".solo62.f32").mean(axis=1)
    return d[int(16 * 46 * OSTEP * SR):int(16 * 50 * OSTEP * SR)]

def m4a(wav):
    out = wav[:-4] + ".m4a"
    subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-i", wav, "-c:a", "aac", "-b:a", "160k", out], check=True)
    return out

def build():
    subprocess.run(["sh", os.path.join(HERE, "m606_build.sh")], check=True)

if __name__ == "__main__":
    c = sys.argv[1] if len(sys.argv) > 1 else ""
    if c == "gen":
        cp = os.path.join(OUT, "m606_corr.npy")
        gen(np.load(cp) if len(sys.argv) > 2 and os.path.exists(cp) else None, ping=int(os.environ.get("PING", "3"))); build()
    elif c == "refit": refit(); refit_report()
    elif c == "refit-report": refit_report()
    elif c == "bar-table": bar_table()
    elif c == "level": level()
    elif c == "drums": drums()
    elif c == "listen": listen()
    elif c == "chain": chain_measure(save_corr=len(sys.argv) > 2 and sys.argv[2] == "iter")
    elif c == "kit": kit_report(sys.argv[2:] or None)
    elif c == "score": score()
    elif c == "search": search(sys.argv[2], int(sys.argv[3]) if len(sys.argv) > 3 else 200, seed=int(os.environ.get("SEED", "1")), routes=os.environ.get("ROUTES"),
                                     fixed={k: float(x) for k, x in (kv.split("=") for kv in os.environ["FIXED"].split(","))} if os.environ.get("FIXED") else None)
    else: print(open(__file__).read().split("import os")[0])
