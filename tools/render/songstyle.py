#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# THE RED PANEL – tools/render/songstyle.py: style metrics of a long piece (notes/demo-song.md).
#
#   python3 tools/render/songstyle.py ref <file.wav> <outprefix>          a recording: the general style metrics
#   python3 tools/render/songstyle.py song <prefix> <outprefix> [sections] a render of `render demo` with SONG=1
#        (<prefix>.mix/.pre/.gr/.dry.f32); sections = "0,35.6,71.1,…" section starts in seconds for the table
#
# Prints: duration; RMS / spectral centroid / 85 % roll-off / L-R correlation / side-to-mid every 0.5 s (summarised every
# 10 s); band shares; crest; the slope of the 3 s RMS; pulse (autocorrelation of a spectral-flux onset curve, 0.25 .. 2 s);
# onsets per second; for a song render also: peak before the clipper, the leveller's gain reduction, DC, the longest gap
# under -50 dBFS, what is left after the sequencer stopped. Writes <outprefix>_spec.png (log-frequency spectrogram) and
# <outprefix>_curves.png (RMS, centroid, S/M) when matplotlib is installed.
import sys, numpy as np

SR = 48000

def load_wav(fn):
    from scipy.io import wavfile
    sr, x = wavfile.read(fn)
    x = x.astype(np.float32) / (32768.0 if x.dtype == np.int16 else 1.0)
    if x.ndim == 1: x = np.stack([x, x], 1)
    return sr, x

def load_f32(fn):
    return np.fromfile(fn, dtype=np.float32).reshape(-1, 2)

def db(v): return 10 * np.log10(v + 1e-20)

def rows_of(x, sr, hop_s=0.5):
    L, R = x[:, 0], x[:, 1]; M = (L + R) / 2; S = (L - R) / 2
    hop = int(sr * hop_s); out = []
    win = np.hanning(hop)
    f = np.fft.rfftfreq(hop, 1 / sr)
    for i in range(0, len(M) - hop, hop):
        m = M[i:i + hop]; s = S[i:i + hop]; l = L[i:i + hop]; r = R[i:i + hop]
        e = np.mean(m * m)
        X = np.abs(np.fft.rfft(m * win)) ** 2
        tot = X.sum()
        cen = (f * X).sum() / tot if tot > 0 else 0.0
        c = np.cumsum(X); ro = f[np.searchsorted(c, 0.85 * c[-1])] if tot > 0 else 0.0
        corr = np.sum(l * r) / np.sqrt(np.sum(l * l) * np.sum(r * r) + 1e-30)
        out.append((i / sr, db(e), cen, ro, corr, db(np.mean(s * s)) - db(e)))
    return np.array(out)

def bands(m, sr):
    n = 1 << 15; P = np.zeros(n // 2 + 1); w = np.hanning(n)
    for i in range(0, len(m) - n, n // 2): P += np.abs(np.fft.rfft(m[i:i + n] * w)) ** 2
    f = np.fft.rfftfreq(n, 1 / sr); tot = P.sum() + 1e-30
    return [db(P[(f >= lo) & (f < hi)].sum() / tot) for lo, hi in ((20, 120), (120, 500), (500, 2000), (2000, 6000), (6000, 16000))]

def pulse(m, sr):
    # an 85 ms window: a short one turns the phase of a steady low tone into fake onsets (a 55 Hz sine read as a 0.4 s pulse)
    nfft, hp = 4096, 480; prev = None; flux = []
    w = np.hanning(nfft)
    for i in range(0, len(m) - nfft, hp):
        X = np.log1p(100 * np.abs(np.fft.rfft(m[i:i + nfft] * w)))
        flux.append(0.0 if prev is None else np.maximum(X - prev, 0).sum()); prev = X
    o = np.array(flux); fs = sr / hp
    o = np.maximum(o - np.convolve(o, np.ones(50) / 50, 'same'), 0)
    if len(o) < 4 * fs or o.max() <= 0: return 0.0, 0.0, 0.0
    ac = np.correlate(o, o, 'full')[len(o) - 1:]; ac /= ac[0]
    lags = np.arange(len(ac)) / fs; r = (lags > 0.25) & (lags < 2.0)
    k = np.argmax(ac[r])
    from scipy.signal import find_peaks
    pk, _ = find_peaks(o, height=np.percentile(o, 95), distance=int(0.08 * fs))
    return lags[r][k], ac[r][k], len(pk) / (len(m) / sr)

def plots(x, sr, rows, out, marks=()):
    try:
        import matplotlib; matplotlib.use('Agg'); import matplotlib.pyplot as plt
    except ImportError:
        return
    M = x.mean(1); nfft = 8192; hp = sr // 4; w = np.hanning(nfft)
    S = np.array([np.abs(np.fft.rfft(M[i:i + nfft] * w)) for i in range(0, len(M) - nfft, hp)]).T
    f = np.fft.rfftfreq(nfft, 1 / sr); fl = np.geomspace(30, 16000, 400)
    Sl = 20 * np.log10(S[np.searchsorted(f, fl)] + 1e-9); t = np.arange(Sl.shape[1]) * hp / sr
    plt.figure(figsize=(18, 7))
    plt.pcolormesh(t, fl, Sl, vmin=Sl.max() - 80, vmax=Sl.max(), shading='auto', cmap='magma'); plt.yscale('log'); plt.colorbar()
    for m in marks: plt.axvline(m, color='c', lw=0.8)
    plt.xticks(np.arange(0, t[-1], 15)); plt.grid(alpha=.3)
    plt.savefig(out + '_spec.png', dpi=70, bbox_inches='tight'); plt.close()
    fig, ax = plt.subplots(3, 1, figsize=(18, 8), sharex=True)
    ax[0].plot(rows[:, 0], rows[:, 1]); ax[0].set_ylabel('RMS dB (0.5 s)'); ax[0].grid()
    ax[1].plot(rows[:, 0], rows[:, 2]); ax[1].plot(rows[:, 0], rows[:, 3]); ax[1].set_yscale('log'); ax[1].set_ylabel('centroid / ro85 Hz'); ax[1].grid()
    ax[2].plot(rows[:, 0], np.maximum(rows[:, 5], -40)); ax[2].set_ylabel('S/M dB'); ax[2].grid()
    for a in ax:
        for m in marks: a.axvline(m, color='c', lw=0.8)
    ax[2].set_xticks(np.arange(0, rows[-1, 0], 15))
    plt.savefig(out + '_curves.png', dpi=70, bbox_inches='tight'); plt.close()

def summary(x, sr, out, sections=None, active_end=None):
    rows = rows_of(x, sr)
    M = x.mean(1)
    print("duration %.1f s, peak %.1f dBFS, RMS (whole) %.1f dBFS" % (len(M) / sr, 20 * np.log10(np.abs(x).max() + 1e-12), db(np.mean(M * M))))
    print("  t      RMS   centroid  ro85   corr   S/M")
    for i in range(0, len(rows), 20):
        r = rows[i]; print("%6.1f %6.1f %8.0f %6.0f %6.2f %6.1f" % tuple(r))
    act = rows[(rows[:, 1] > -60) & ((rows[:, 0] < active_end) if active_end else True)]
    if len(act):
        print("centroid (active part) 10/50/90 %%: %.0f / %.0f / %.0f Hz" % tuple(np.percentile(act[:, 2], [10, 50, 90])))
        print("L/R correlation median %.2f, S/M median %.1f dB" % (np.median(act[:, 4]), np.median(act[:, 5])))
        st = [db(np.mean(M[int(t * sr):int((t + 3) * sr)] ** 2)) for t in np.arange(act[0, 0], act[-1, 0] - 3, 3)]
        if len(st) > 2:
            p = np.polyfit(np.arange(len(st)) * 3.0, st, 1)
            print("3 s RMS: std %.1f dB, range %.1f .. %.1f, linear slope %.2f dB/min" % (np.std(st), min(st), max(st), p[0] * 60))
    secs = sections if sections else [0, len(M) / sr]
    print("section      RMS   crest  <120  120-500 0.5-2k 2-6k 6-16k (band share dB)   pulse lag/ac   onsets/s  centroid")
    for a, b in zip(secs[:-1], secs[1:]):
        m = M[int(a * sr):int(b * sr)]
        if len(m) < sr: continue
        e = np.mean(m * m); cr = 20 * np.log10(np.abs(m).max() / np.sqrt(e + 1e-30) + 1e-12)
        lag, ac, ons = pulse(m, sr)
        sel = rows[(rows[:, 0] >= a) & (rows[:, 0] < b)]
        print("%5.1f-%5.1f %6.1f %5.1f  %s   %.2f s / %.2f   %5.2f   %6.0f" % (a, b, db(e), cr, ' '.join('%6.1f' % v for v in bands(m, sr)), lag, ac, ons,
              np.median(sel[:, 2]) if len(sel) else 0))
    plots(x, sr, rows, out, secs[1:-1] if sections else ())
    np.save(out + '_rows.npy', rows)
    return rows

def main():
    if len(sys.argv) < 4: print(__doc__ if __doc__ else "see the header"); sys.exit(2)
    mode, src, out = sys.argv[1], sys.argv[2], sys.argv[3]
    if mode == 'ref':
        sr, x = load_wav(src); summary(x, sr, out); return
    mix = load_f32(src + '.mix.f32'); pre = load_f32(src + '.pre.f32'); gr = np.fromfile(src + '.gr.f32', dtype=np.float32)
    secs = [float(v) for v in sys.argv[4].split(',')] if len(sys.argv) > 4 else None
    M = mix.mean(1)
    env = np.sqrt(np.convolve(M * M, np.ones(4800) / 4800, 'same'))
    # the end of the music: the last 100 ms window above -60 dBFS
    on = np.where(env > 10 ** (-60 / 20))[0]; end = on[-1] / SR if len(on) else 0
    stop = secs[-1] if secs else end
    print("song render: %s" % src)
    print("peak before the soft clip %.2f dBFS, after %.2f dBFS; samples over 0.9 (the clipper's knee): %d" %
          (20 * np.log10(np.abs(pre).max() + 1e-12), 20 * np.log10(np.abs(mix).max() + 1e-12), int((np.abs(pre) > 0.9).sum())))
    print("DC L/R %.1e / %.1e; NaN %d" % (mix[:, 0].mean(), mix[:, 1].mean(), int(np.isnan(mix).sum())))
    act = gr[: int(stop * SR / 32)]
    print("leveller gain reduction while playing: mean %.1f, median %.1f, 10-90 %% %.1f .. %.1f, max %.1f dB; share 1-5 dB %.0f %%" %
          (act.mean(), np.median(act), np.percentile(act, 10), np.percentile(act, 90), act.max(), 100 * np.mean((act >= 1) & (act <= 5))))
    # gaps: runs under -50 dBFS (100 ms RMS) before the stop
    q = env[: int(stop * SR)] < 10 ** (-50 / 20); longest = 0; run = 0
    for v in q[::480]:
        run = run + 1 if v else 0; longest = max(longest, run)
    print("longest stretch under -50 dBFS before the stop: %.1f s" % (longest * 0.01))
    print("music audible (> -60 dBFS, 100 ms) until %.1f s; after the stop at %.1f s the level falls to %.1f dBFS at +2 s, %.1f at +4 s" %
          (end, stop, 20 * np.log10(env[min(len(env) - 1, int((stop + 2) * SR))] + 1e-12), 20 * np.log10(env[min(len(env) - 1, int((stop + 4) * SR))] + 1e-12)))
    if secs:
        for a, b in zip(secs[:-1], secs[1:]):
            m = mix[int(a * SR):int(b * SR)]
            g = gr[int(a * SR / 32):int(b * SR / 32)]
            print("  %6.1f - %6.1f  RMS %6.1f dBFS  peak(pre) %6.1f  GR mean %.1f dB" % (a, b, db(np.mean(m * m)), 20 * np.log10(np.abs(pre[int(a * SR):int(b * SR)]).max() + 1e-12), g.mean()))
    summary(mix, SR, out, secs, stop)

if __name__ == '__main__':
    main()
