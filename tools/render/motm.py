#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# THE RED PANEL – tools/render/motm.py: matching "MOTM ACID" / pattern A01 "MOTM" (A04 until 2026-12-17) to the measured
# reference (notes/acid-tuning.md).
# numpy only (+ the reference scorer score.py, which lives with the reference audio, outside the project tree).
#
#   python3 tools/render/motm.py golden <dir>            render every factory sound (4 notes x 2 velocities) and the
#                                                        A01 loop and the MOTM FULL song (a fresh project's PLAY) mixes
#                                                        into <dir> (a snapshot before a DSP change)
#   python3 tools/render/motm.py cmpgolden <dir>         the same now, compared with the snapshot: bit-identical, or
#                                                        peak / RMS / centroid moves per render
#   python3 tools/render/motm.py render <name> <secs> [start_step]   pattern A01 (MOTM), dry mono, from 16-step
#                                                        position start_step -> build/render/out/<name>.wav
#                                                        (SND / OVR / ROUTES / AUTO / PRESS as in render.c)
#   python3 tools/render/motm.py score <ours.wav> <ref.wav>   both through score.py (step forced to 156.45 ms) side by side
#   python3 tools/render/motm.py steps <wav> <start_step>     per-step cutoff on the 16-step gate grid (ON / hold / off)
#   python3 tools/render/motm.py excerpt <dark|open|tail> [AUTO-override]   render our matching passage + score + steps
#   python3 tools/render/motm.py listen                  build/listen/motm-*.wav (A/B, sweep, the A01 loop)
# The reference directory: $MOTM_REF (default: the session scratchpad's ref/ folder, see notes/acid-tuning.md).
import os, subprocess, sys, json
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from analyse import ROOT, REN, OUT, SR, db, load, write_wav

REFDIR = os.environ.get("MOTM_REF", "/tmp/claude-0/s/837901047886/scratchpad/ref")
STEP = 0.15645                     # s per 16th in the reference (95.9 bpm)
LOOP = 0                           # pattern index of A01 "MOTM" (it was A04, index 3, until 2026-12-17)
# the reference's 16-step gate (ON = a gate begins, H = held, . = low) and its 8-step pitch loop (Hz, ~25 c flat)
GATE = "O.O.OH.OHH.O.OH."
PITCH_HZ = [45.43, 129.35, 45.43, 91.06, 64.40, 91.06, 91.06, 38.40]
# where each excerpt starts on the 16-step grid (the cycle starts at 79.79 + 2.5032 n s in st.wav)
EXC = {"dark": (224.0, 8.0), "open": (79.8, 10.0), "tail": (235.5, 12.0)}
def exc_step(name):
    t0 = EXC[name][0]
    return ((t0 - 79.79) / STEP) % 16.0

def score_mod():
    sys.path.insert(0, REFDIR)
    import score
    return score

# ---------------------------------------------------------------------------------------------------------------------
GOLD_NOTES = (36, 48, 60, 72)
GOLD_VELS = (0.5, 1.0)

def golden_renders(d):
    os.makedirs(d, exist_ok=True)
    # keyed by the sound's NAME, not its place in the pool: places can move (ADR 0024 removed seven sounds)
    rows = [l.split("\t") for l in subprocess.run([REN, "list"], capture_output=True, text=True, check=True).stdout.strip().split("\n")]
    files = []
    env = {k: v for k, v in os.environ.items() if k not in ("OVR", "ROUTES", "AUTO", "SND", "PRESS")}
    for r in rows:
        i, key = int(r[0]), r[1].replace(" ", "_")
        for note in GOLD_NOTES:
            for v in GOLD_VELS:
                p = os.path.join(d, f"s_{key}_{note}_{v}.f32")
                subprocess.run([REN, "sound", str(i), str(note), str(v), "0.3", "2.0", p], check=True, env=env)
                files.append(p)
    for name, song in (("loop", "0"), ("song", "1")):       # A01 looped (song mode off); a fresh project's PLAY (the song)
        px = os.path.join(d, f"pat-{name}")
        e = dict(env, NOSOLO="1", SONG=song)
        subprocess.run([REN, "demo", "8", px, str(LOOP)], check=True, env=e)
        files += [px + ".mix.f32", px + ".dry.f32"]
    return files

def golden(d): golden_renders(d); print("snapshot in", d)

def centroid(m):
    S = np.abs(np.fft.rfft(m * np.hanning(len(m)))) ** 2; f = np.fft.rfftfreq(len(m), 1 / SR)
    return float((f * S).sum() / max(S.sum(), 1e-30))

def cmpgolden(d):
    new = d.rstrip("/") + "_now"
    files = golden_renders(new)
    same = 0; worst = []
    files = [p for p in files if os.path.exists(os.path.join(d, os.path.basename(p)))]
    for p in files:
        q = os.path.join(d, os.path.basename(p))
        if not os.path.exists(q): continue                     # a sound appended since the snapshot
        a, b = np.fromfile(q, "<f4"), np.fromfile(p, "<f4")
        if len(a) == len(b) and np.array_equal(a, b): same += 1; continue
        a = a.reshape(-1, 2).mean(1); b = b.reshape(-1, 2).mean(1)
        dp = db(np.abs(b).max()) - db(np.abs(a).max())
        dr = db(np.sqrt(np.mean(b ** 2))) - db(np.sqrt(np.mean(a ** 2)))
        ca, cb = centroid(a), centroid(b)
        dc = (cb / ca - 1) * 100 if ca > 0 else 0
        worst.append((max(abs(dp), abs(dr)), os.path.basename(p), dp, dr, dc))
    print(f"{same} of {len(files)} renders bit-identical")
    for w in sorted(worst, reverse=True)[:40]:
        print(f"  {w[1]:24s} peak {w[2]:+.2f} dB  rms {w[3]:+.2f} dB  centroid {w[4]:+.1f} %")
    return same, len(files), worst

# ---------------------------------------------------------------------------------------------------------------------
def render(name, secs, start_step=0.0, extra_env=None, pattern=LOOP, mono=True, fx=False):
    """pattern at its own tempo; the first `start_step` steps are cut off (so step 0 of the file = that 16-step position)"""
    e = dict(os.environ, TEMPO_PP="1", NOSOLO="1", SONG="0"); e.update(extra_env or {})   # song mode off: loop the pattern
    px = os.path.join(OUT, name)
    lead = start_step * STEP
    if e.get("AUTO"):                                       # AUTO times count from the file's t = 0: shift by the lead-in
        e["AUTO"] = ";".join(k.split(":", 1)[0] + ":" + ",".join(
            f"{float(p.split(':')[0]) + lead:.4f}:{p.split(':')[1]}" for p in k.split(":", 1)[1].split(","))
            for k in e["AUTO"].split(";"))
    subprocess.run([REN, "demo", str(secs + lead + 0.05), px, str(pattern)], check=True, env=e)
    x = load(px + (".mix.f32" if fx else ".dry.f32"))
    x = x[int(round(lead * SR)): int(round((lead + secs) * SR))]
    if mono: x = x.mean(axis=1)
    return x

def wav_out(path, x, ch=1): write_wav(path, x, ch)

def wavread(path):
    return score_mod().load(path).mean(axis=1)

# ---- per-step cutoff on the gate grid -------------------------------------------------------------------------------
def step_table(m, start_step, quiet=False):
    """m: mono at 48 kHz whose t = 0 sits at 16-step position start_step. Frame fits (score.py) with the KNOWN pitch
       loop; per step: max / min cutoff, H1. Returns rows (abs step, pos16, kind, fc_max, fc_min, H1 dB)."""
    sc = score_mod()
    P = STEP; ph = (-(start_step % 1.0)) * P            # time of the first full step boundary minus one step
    if ph < 0: ph += P
    k0 = int(np.floor(start_step)) + (1 if ph > 0 else 0)
    # step k (counted from t = ph) has 16-step position (k0 + k) % 16
    nst = int((len(m) / SR - ph) / P)
    f0map = {k: PITCH_HZ[(k0 + k) % 8] for k in range(-1, nst + 1)}
    FR = sc.frame_features(m, P, ph, f0map, hop=0.005)
    rows = []
    if not len(FR): return rows
    t, k, f0, H1, lv, fc, Q, G, e, sl = FR.T
    for K in range(nst):
        s = (k == K) & (e < 3.5)
        if s.sum() < 2: continue
        pos = (k0 + K) % 16
        rows.append((K, pos, GATE[pos], float(fc[s].max()), float(fc[s].min()), float(np.median(H1[s])), float(np.median(Q[s]))))
    if not quiet:
        print(" step pos gate   fc max   fc min   H1 dB   Q")
        for r in rows: print(f" {r[0]:4d} {r[1]:3d}   {r[2]}  {r[3]:7.0f}  {r[4]:7.0f}  {r[5]:6.1f}  {r[6]:4.1f}")
    return rows

def step_summary(rows):
    on = [r[3] for r in rows if r[2] == "O"]; off = [r[4] for r in rows if r[2] == "."]
    g = lambda a, q: float(np.percentile(a, q)) if len(a) else float("nan")
    return dict(open_med=g(on, 50), open_p90=g(on, 90), open_max=g(on, 100), rest_med=g(off, 50), rest_p10=g(off, 10),
                ratio_oct=float(np.log2(g(on, 50) / g(off, 50))) if len(on) and len(off) else float("nan"))

# ---- side-by-side scores ---------------------------------------------------------------------------------------------
KEYS = [("tempo bpm", "tempo.bpm16", "{:.2f}"), ("pattern consistency", "pattern_consistency", "{:.2f}"),
        ("RMS dBFS", "rms_dbfs", "{:.1f}"), ("crest dB", "crest_db", "{:.1f}"),
        ("cutoff p5 Hz", "fc_p5", "{:.0f}"), ("cutoff median Hz", "fc_p50", "{:.0f}"), ("cutoff p95 Hz", "fc_p95", "{:.0f}"),
        ("cutoff max (p99) Hz", "fc_max", "{:.0f}"),
        ("per-step max med Hz", "fc_open_med", "{:.0f}"), ("per-step max p90 Hz", "fc_open_p90", "{:.0f}"),
        ("per-step min med Hz", "fc_rest_med", "{:.0f}"),
        ("Q median", "Q_med", "{:.2f}"), ("boost dB", "res_boost_db", "{:.1f}"), ("roll-off dB/oct", "slope_db_oct", "{:.1f}"),
        ("cut decay oct/s", "cut_decay_oct_s", "{:.1f}"), ("  n decays", "cut_decay_events", "{:.0f}"),
        ("amp -6 dB ms", "amp_t6_ms", "{:.0f}"), ("amp -10 dB ms", "amp_t10_ms", "{:.0f}"), ("amp -20 dB ms", "amp_t20_ms", "{:.0f}"),
        ("amp -30 dB ms", "amp_t30_ms", "{:.0f}"),
        ("H1 dBFS", "H1_dbfs_med", "{:.1f}"), ("H1 dB/oct of fc", "H1_per_oct", "{:.2f}"), ("H1 spread dB", "H1_spread_db", "{:.1f}")]

def analyse_wav(m):
    sc = score_mod(); sc.FORCE_STEP = STEP
    x = m.reshape(-1, 1)
    import warnings; warnings.simplefilter("ignore")
    return sc.analyse(x)

def compare(o, r, title="", out=print):
    sc = score_mod()
    out(f"{'':26s} {'ours':>9s} {'ref':>9s}  diff")
    for name, key, fmt in KEYS:
        a, b = sc.getk(o, key), sc.getk(r, key)
        fa = fmt.format(a) if isinstance(a, (int, float)) and np.isfinite(a) else "-"
        fb = fmt.format(b) if isinstance(b, (int, float)) and np.isfinite(b) else "-"
        d = ""
        if fa != "-" and fb != "-":
            tol = sc.TOL.get(key)
            if tol and tol[1] == "oct" and a / b > 0: d = f"{np.log2(a / b):+.2f} oct" + ("" if abs(np.log2(a / b)) <= tol[0] else "  OFF")
            else: d = f"{a - b:+.2f}" + ("" if not tol or abs(a - b) <= tol[0] else "  OFF")
        out(f"{name:26s} {fa:>9s} {fb:>9s}  {d}")
    ga = o["cut_attack_oct_re_final"]; gb = r["cut_attack_oct_re_final"]
    out("cutoff attack (oct re final) @ " + " ".join(f"{v:5d}" for v in o["cut_attack_grid_ms"]))
    out("   ours " + " ".join(f"{v:5.2f}" for v in ga)); out("   ref  " + " ".join(f"{v:5.2f}" for v in gb))
    ha, hb = np.array(o["harm_profile_db"]), np.array(r["harm_profile_db"])
    out("harmonics k2-24 rms diff (open frames): " + (f"{np.sqrt(np.nanmean((ha[1:] - hb[1:]) ** 2)):.1f} dB" if np.isfinite(ha).any() and np.isfinite(hb).any() else "-"))
    la, lb = np.array(o["ltas"]), np.array(r["ltas"]); cent = np.array(sc.CENT)
    sel = (cent >= 40) & (cent <= 12000)
    d = la - lb
    out("LTAS Hz   " + " ".join(f"{c:5.0f}" for c in cent[sel]))
    out("   diff   " + " ".join(f"{v:5.1f}" for v in d[sel]))
    ltas = float(np.sqrt(np.mean(d[sel] ** 2)))
    out(f"LTAS rms difference 40 Hz - 12 kHz: {ltas:.1f} dB")
    return ltas

def cmd_score(a, b):
    o, r = analyse_wav(wavread(a)), analyse_wav(wavread(b))
    compare(o, r)

# ---- excerpts --------------------------------------------------------------------------------------------------------
def match_loudness(ours, ref):
    """ours scaled to the reference's RMS (the absolute level is only gain)"""
    ro, rr = np.sqrt(np.mean(ours ** 2)), np.sqrt(np.mean(ref ** 2))
    return ours * (rr / max(ro, 1e-12))

def excerpt(name, extra=None, quiet=False):
    ref = wavread(os.path.join(REFDIR, f"ref-{name}.wav"))
    st = exc_step(name)
    env = dict(EXC_ENV.get(name, {})); env.update(extra or {})
    ours = render(f"exc-{name}", EXC[name][1], st, env)
    ours = match_loudness(ours, ref)
    write_wav(os.path.join(OUT, f"exc-{name}.wav"), ours, 1)
    o, r = analyse_wav(ours), analyse_wav(ref)
    lines = []
    lt = compare(o, r, out=lines.append)
    sc = score_mod(); cent = np.array(sc.CENT); sel = (cent >= 40) & (cent <= 12000)
    lf = np.array(sc.ltas(add_floor(ours, floor_psd(ref)))) - np.array(r["ltas"])
    lo = np.array(o["ltas"]) - np.array(r["ltas"])
    lines.append(f"LTAS rms with the reference's recording floor added to ours: {np.sqrt(np.mean(lf[sel] ** 2)):.1f} dB"
                 f"   | 40 Hz - 1 kHz alone: {np.sqrt(np.mean(lo[sel & (cent <= 1000)] ** 2)):.1f} dB")
    so, sr_ = step_summary(step_table(ours, st, True)), step_summary(step_table(ref, st, True))
    lines.append("gate grid: " + "  ".join(f"{k} {so[k]:.0f}/{sr_[k]:.0f}" if "oct" not in k else f"{k} {so[k]:.2f}/{sr_[k]:.2f}" for k in so) + "   (ours/ref)")
    if not quiet: print("\n".join(lines))
    return o, r, so, sr_, lines

# The reference's stationary recording floor (AAC / interface hiss): in the dark passage it IS the reference above ~1.5 kHz,
# which a clean render cannot match. Minimum statistics: the 10th percentile of a noise periodogram is -ln(0.9) = 0.105 x
# its mean. add_floor() adds noise of that spectrum to ours, so the LTAS compares like with like (notes/acid-tuning.md s. 9).
def floor_psd(ref, n=4096):
    w = np.hanning(n)
    fr = np.array([np.abs(np.fft.rfft(ref[i:i + n] * w)) ** 2 for i in range(0, len(ref) - n, n // 2)])
    return np.percentile(fr, 10, axis=0) / 0.10536 / (w ** 2).sum()
def add_floor(ours, psd, n=4096, seed=1):
    rng = np.random.default_rng(seed)
    N = len(ours); F = np.fft.rfftfreq(N, 1 / SR)
    P = np.interp(F, np.fft.rfftfreq(n, 1 / SR), psd)
    return ours + np.fft.irfft(np.sqrt(P * N) * np.exp(2j * np.pi * rng.random(len(F))), N)

# the knob positions used for each excerpt (filled in by the tuning; see notes/acid-tuning.md)
EXC_ENV = {}
try:
    from motm_knobs import EXC_ENV        # noqa: F401  (optional, kept next to this file)
except ImportError:
    pass

# ---- the vactrol probe: the lamp (glow) per chunk -> LOWPASS cutoff, against the reference's attack / decay tables --
REF_ATT = ([12, 20, 30, 50, 75, 100, 150, 200], [-1.13, -0.87, -0.59, -0.37, -0.19, -0.17, -0.08, 0.0])
REF_DEC = ([5, 10, 20, 30, 40, 60, 80, 100, 120], [-0.63, -0.84, -1.29, -1.65, -1.93, -2.43, -3.00, -3.39, -3.73])
LP_F1_ACID = float(os.environ.get("MOTM_F1", "1000"))   # rp_lpg.c's acid law in force at RESO 0.70: the linear term ...
LP_XK = float(os.environ.get("MOTM_XK", "0.08"))        # ... faded out below this lamp level
def fc_lowpass(x, sr=48000.0):
    raw = 60000.0 * x ** 3; ser = raw * 40000.0 / (raw + 40000.0)
    return np.minimum(ser + LP_F1_ACID * x * x * x / (x * x + LP_XK * LP_XK + 1e-12), 0.46 * sr)
def probe(extra=None, cycles=3, quiet=False):
    gp = os.path.join(OUT, "probe.glow")
    env = dict(extra or {}); env["GLOW"] = gp
    render("probe", cycles * 16 * STEP + 0.1, 0.0, env)
    g = np.fromfile(gp, "<f4").reshape(-1, 2)
    t = np.cumsum(g[:, 0]) / SR; f = fc_lowpass(np.maximum(g[:, 1], 1e-6))
    lf = np.log2(f)
    at = lambda s: np.interp(s, t, lf)
    c0 = (cycles - 1) * 16 * STEP                       # the last cycle (the memory has settled)
    on = c0 + 13 * STEP; fin = at(on + 2 * STEP - 0.004)
    att = [at(on + ms / 1000) - fin for ms in REF_ATT[0]]
    off = c0 + 6 * STEP; pre = at(off - 0.002)
    dec = [at(off + ms / 1000) - pre for ms in REF_DEC[0]]
    rest = [2 ** at(c0 + k * STEP - 0.002) for k in (2, 4, 7, 11, 13)]    # end of the off steps 1, 3, 6, 10, 12
    peak = [2 ** at(c0 + k * STEP - 0.002) for k in (1, 3, 6, 10, 12, 15)]   # end of the gates
    if not quiet:
        print("attack ms   " + " ".join(f"{v:6d}" for v in REF_ATT[0]))
        print("  ours      " + " ".join(f"{v:6.2f}" for v in att)); print("  ref       " + " ".join(f"{v:6.2f}" for v in REF_ATT[1]))
        print("decay ms    " + " ".join(f"{v:6d}" for v in REF_DEC[0]))
        print("  ours      " + " ".join(f"{v:6.2f}" for v in dec)); print("  ref       " + " ".join(f"{v:6.2f}" for v in REF_DEC[1]))
        print(f"cutoff at the end of each gate {' '.join(f'{v:.0f}' for v in peak)} Hz; at the end of each rest {' '.join(f'{v:.0f}' for v in rest)} Hz")
    ea = float(np.sqrt(np.mean((np.array(att) - REF_ATT[1]) ** 2))); ed = float(np.sqrt(np.mean((np.array(dec) - REF_DEC[1]) ** 2)))
    if not quiet: print(f"rms error attack {ea:.2f} oct, decay {ed:.2f} oct")
    return att, dec, peak, rest, ea, ed

# ---- listening files -------------------------------------------------------------------------------------------------
LISTEN = os.path.join(ROOT, "build", "listen")
def listen():
    """build/listen/: motm-ab-<dark|open|tail>.wav = the reference excerpt, 0.5 s silence, our render of the same passage
       (dry, mono, loudness-matched, the knob positions of motm_knobs.py); motm-sweep.wav = A01 with the sweep knob
       closed -> open -> closed over 40 s (default effects, summed to mono); motm-a04.wav = A01 (the old A04) as it plays
       (effects)."""
    os.makedirs(LISTEN, exist_ok=True)
    for name in ("dark", "open", "tail"):
        ref = wavread(os.path.join(REFDIR, f"ref-{name}.wav"))
        excerpt(name, quiet=True)
        ours = wavread(os.path.join(OUT, f"exc-{name}.wav"))
        x = np.concatenate([ref, np.zeros(int(SR) // 2), ours])
        x *= 0.89 / max(np.abs(x).max(), 1e-9) if np.abs(x).max() > 0.89 else 1.0
        write_wav(os.path.join(LISTEN, f"motm-ab-{name}.wav"), x, 1)
    sw = render("motm-sweep", 44.0, 0.0, dict(AUTO="env_lpg:0:8,2:8,22:70,42:8"), mono=True, fx=True)
    write_wav(os.path.join(LISTEN, "motm-sweep.wav"), sw / max(np.abs(sw).max(), 1e-9) * 0.89, 1)
    a4 = render("motm-a04", 24.0, 0.0, None, mono=False, fx=True)
    write_wav(os.path.join(LISTEN, "motm-a04.wav"), a4, 2)
    for f in sorted(os.listdir(LISTEN)):
        if f.startswith("motm"): print(os.path.join(LISTEN, f), os.path.getsize(os.path.join(LISTEN, f)) // 1024, "kB")

if __name__ == "__main__":
    c = sys.argv[1] if len(sys.argv) > 1 else ""
    if c == "golden": golden(sys.argv[2])
    elif c == "cmpgolden": cmpgolden(sys.argv[2])
    elif c == "render":
        x = render(sys.argv[2], float(sys.argv[3]), float(sys.argv[4]) if len(sys.argv) > 4 else 0.0)
        p = os.path.join(OUT, sys.argv[2] + ".wav"); write_wav(p, x / max(np.abs(x).max(), 1e-9) * 0.5, 1); print(p)
    elif c == "score": cmd_score(sys.argv[2], sys.argv[3])
    elif c == "probe": probe()
    elif c == "steps": step_table(wavread(sys.argv[2]), float(sys.argv[3]))
    elif c == "excerpt": excerpt(sys.argv[2], dict(AUTO=sys.argv[3]) if len(sys.argv) > 3 else None)
    elif c == "listen": listen()
    else: print(__doc__ if __doc__ else open(__file__).read().split("import os")[0])
