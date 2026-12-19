// SPDX-License-Identifier: GPL-3.0-or-later
// THE RED PANEL – the audio CPU of vibe-check's random run, with the noise of a shared machine taken out (ADR 0028).
//   node tools/perf/fuzz-cpu.mjs <firmware.wasm> [runs]          (default 5 runs)
// The same random run as sdk/tools/vibe-check.mjs (its seed, its event mix, 0-2 events per 128-frame block, a draw every
// 12 blocks, 60 s at 48 kHz), timing vibe_wasm_audio per block like the checker. The random run is deterministic, so
// block b does the same work in every run: the LEAST time per block over the runs is the work, the rest is the machine
// (other processes, the JIT, timers). Prints the single runs' 99.9th percentile (as vibe-check reports it) and the
// percentile of the per-block minimum, both in % of a 128-frame block, plus the longest control event (not timed by the
// checker: with VIBE_PARALLEL_AUDIO the control flow has no audio deadline).
import fs from 'fs';
const [, , file, runs = '5'] = process.argv;
const mod = new WebAssembly.Module(fs.readFileSync(file));
const SR = 48000, BLOCK = 128, SECONDS = 60;
function once() {
  let seed = 0x2545F491; const rnd = () => { seed ^= seed << 13; seed ^= seed >>> 17; seed ^= seed << 5; return (seed >>> 0) / 4294967296; };
  const pick = (n) => Math.floor(rnd() * n);
  const files = new Map(), logs = []; let inst, writes = 0;
  const mem = () => inst.exports.memory.buffer, str = (p, n) => Buffer.from(mem(), p, n).toString();
  inst = new WebAssembly.Instance(mod, { env: {
    vibe_host_log: (p, n) => { logs.push(str(p, n)); },
    vibe_host_request: () => {},
    vibe_host_store: (op, np, nl, dp, len) => {
      if (op >= 4) return -1;
      const name = str(np, nl), f = files.get(name);
      if (op === 0) { if (!f) return -1; const n = Math.min(len, f.length); new Uint8Array(mem(), dp, n).set(f.subarray(0, n)); return n; }
      if (op === 1) { writes++; files.set(name, Buffer.from(new Uint8Array(mem(), dp, len))); return 0; }
      if (op === 2) return f ? f.length : -1;
      if (op === 3) { if (!f) return -1; files.delete(name); return 0; }
      return -1;
    } } });
  const x = inst.exports;
  x.vibe_wasm_init(SR);
  const held = [], ms = [], evms = [];
  const E = (...a) => { const t0 = performance.now(); x.vibe_wasm_event(...a); evms.push(performance.now() - t0); };
  function fuzzEvent() {
    const r = rnd();
    if (r < 0.04) { E(8 + pick(250), pick(256), pick(2), rnd() * 4 - 2, pick(1 << 24)); return; }
    if (r < 0.08) { E(1 + pick(7), 25 + pick(230), pick(2), rnd(), 0); return; }
    if (r < 0.12) { E(1 + pick(3), pick(16), 0, 0, 0); return; }
    if (r < 0.30 && held.length) { const [t, i] = held.splice(pick(held.length), 1)[0]; E(t, i, 0, 0, 0); return; }
    const t = [1, 2, 3, 4, 4, 5, 6, 7][pick(8)];
    if (t === 1 || t === 2) { const i = pick(t === 1 ? 16 : 25); E(t, i, 1, 0.05 + rnd() * 0.95, 0); held.push([t, i]); }
    else if (t === 3) { const i = pick(25); if (i === 17 && rnd() < 0.9) return; E(3, i, 1, 0, 0); held.push([3, i]); }
    else if (t === 4) E(4, pick(7), 0, (rnd() < 0.8 ? (pick(2) ? 1 : -1) : rnd() * 8 - 4), 0);
    else if (t === 5) { const st = [0x80, 0x90, 0xA0, 0xB0, 0xC0, 0xD0, 0xE0][pick(7)] | pick(16); E(5, 0, 0, 0, st | pick(128) << 8 | pick(128) << 16); }
    else if (t === 6) { const i = pick(2); E(6, i, i ? 0 : pick(2), rnd(), 0); }
    else E(7, 0, 0, 0.1 + rnd() * 0.2, 0);
  }
  const io = x.vibe_wasm_io(), blocks = Math.ceil(SECONDS * SR / BLOCK);
  let drawms = 0;
  for (let b = 0; b < blocks; b++) {
    for (let k = pick(3); k > 0; k--) fuzzEvent();
    if (rnd() < 0.05) { const io4 = new Float32Array(x.memory.buffer, io, 1024); for (let i = 0; i < BLOCK; i++) { io4[i] = rnd() * 2 - 1; io4[768 + i] = rnd() * 2 - 1; } }
    const has = pick(4);
    const t0 = performance.now(); x.vibe_wasm_audio(BLOCK, has); ms.push(performance.now() - t0);
    if (b % 12 === 0) { const t1 = performance.now(); x.vibe_wasm_draw(); x.vibe_wasm_leds && x.vibe_wasm_leds(); drawms = Math.max(drawms, performance.now() - t1); }
  }
  const budget = BLOCK / SR * 1000, s = ms.slice(Math.floor(ms.length * 0.02)).sort((a, b) => a - b);
  const mean = s.reduce((a, b) => a + b, 0) / s.length;
  const ev = evms.slice().sort((a, b) => a - b);
  const tags = {}; for (const l of logs) tags[l] = (tags[l] || 0) + 1;
  return { ms, mean: +(mean / budget * 100).toFixed(1), p999: +(s[Math.floor(s.length * 0.999)] / budget * 100).toFixed(1), peak: +(s[s.length - 1] / budget * 100).toFixed(0),
           ev_max_ms: +ev[ev.length - 1].toFixed(2), draw_max_ms: +drawms.toFixed(2), writes, logs: tags };
}
// per block, the least time over the runs: the noise of a shared machine is added, never removed
const all = []; for (let i = 0; i < +runs; i++) all.push(once());
const n = all[0].ms.length, mn = new Array(n);
for (let b = 0; b < n; b++) mn[b] = Math.min(...all.map((r) => r.ms[b]));
const budget = BLOCK / SR * 1000, s = mn.slice(Math.floor(n * 0.02)).sort((a, b) => a - b), mean = s.reduce((a, b) => a + b, 0) / s.length;
const slow = mn.map((t, b) => [t, b]).sort((a, b) => b[0] - a[0]).slice(0, 5).map(([t, b]) => `${b}:${(t / budget * 100).toFixed(0)}%`);
console.log(JSON.stringify({ runs: +runs, ev_max_ms: Math.max(...all.map((r) => r.ev_max_ms)), min_mean: +(mean / budget * 100).toFixed(2), min_p999: +(s[Math.floor(s.length * 0.999)] / budget * 100).toFixed(2), min_peak: +(s[s.length - 1] / budget * 100).toFixed(1), slowest: slow, each_p999: all.map((r) => r.p999) }));
