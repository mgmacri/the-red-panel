// Playwright check of the phone player (Chromium, iPhone 14 emulation, no cross-origin isolation).
//   NODE_PATH=$(npm root -g) node mobile/test/run.cjs [refdir]
// refdir: a wasmtest output with boot.png (the first PLAY page) – made by the caller, see notes/mobile.md
const { chromium, devices } = require('playwright');
const fs = require('fs'), path = require('path');
const { start } = require('./serve.cjs');
const OUT = path.join(__dirname, 'shots');
fs.mkdirSync(OUT, { recursive: true });
const REF = process.argv[2] || null;
const results = [];
function check(name, ok, info) { results.push({ name, ok: !!ok, info }); console.log((ok ? 'PASS ' : 'FAIL ') + name + (info !== undefined ? '  ' + JSON.stringify(info) : '')); }
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));

async function setup(browser, url, viewport, storageState) {
  const d = devices['iPhone 14'];
  const ctx = await browser.newContext({ userAgent: d.userAgent, viewport, screen: { width: 390, height: 844 }, deviceScaleFactor: 2,
    isMobile: true, hasTouch: true, ...(storageState ? { storageState } : {}) });
  const page = await ctx.newPage();
  const errors = [];
  page.on('pageerror', (e) => errors.push(String(e)));
  page.on('console', (m) => { if (m.type() === 'error' || m.type() === 'warning') errors.push(m.type() + ': ' + m.text()); });
  const requests = [];
  page.on('request', (r) => requests.push(r.url()));
  await page.goto(url);
  const cdp = await ctx.newCDPSession(page);
  return { ctx, page, cdp, errors, requests };
}
// multi-touch through CDP: pass the full set of active points each time
async function touches(cdp, type, pts) { await cdp.send('Input.dispatchTouchEvent', { type, touchPoints: pts.map((p, i) => ({ x: p.x, y: p.y, id: p.id ?? i })) }); }
async function center(page, sel) { return page.evaluate((s) => { const r = document.querySelector(s).getBoundingClientRect(); return { x: r.left + r.width / 2, y: r.top + r.height / 2 }; }, sel); }
async function lcdXY(page, x, y) { return page.evaluate(([x, y]) => { const r = document.getElementById('lcd').getBoundingClientRect(); return { x: r.left + x / 480 * r.width, y: r.top + y / 320 * r.height }; }, [x, y]); }
async function tapPt(cdp, p, hold = 80) { await touches(cdp, 'touchStart', [p]); await sleep(hold); await touches(cdp, 'touchEnd', []); }
async function tapSel(page, cdp, sel, hold = 80) { await tapPt(cdp, await center(page, sel), hold); }
// the display's pixels (480 x 320, sampled from the 960 x 640 canvas) for a region, as a compact signature
async function region(page, x, y, w, h) {
  return page.evaluate(([x, y, w, h]) => {
    const c = document.getElementById('lcd'), d = c.getContext('2d').getImageData(x * 2, y * 2, w * 2, h * 2).data, out = [];
    for (let j = 0; j < h; j++) for (let i = 0; i < w; i++) { const o = ((j * 2) * w * 2 + i * 2) * 4; out.push(d[o], d[o + 1], d[o + 2]); }
    return out;
  }, [x, y, w, h]);
}
function diff(a, b) { let n = 0; for (let i = 0; i < a.length; i += 3) if (Math.abs(a[i] - b[i]) + Math.abs(a[i + 1] - b[i + 1]) + Math.abs(a[i + 2] - b[i + 2]) > 48) n++; return n / (a.length / 3); }
async function meter(page) { return page.evaluate(() => ({ ...window.__rp })); }
async function waitAudio(page, ms) { const t0 = Date.now(); let best = { peak: 0, rms: 0 }; while (Date.now() - t0 < ms) { const m = await meter(page); if (m.peak > best.peak) best = m; await sleep(100); } return best; }
async function startPlayer(page, cdp) {
  await page.waitForFunction(() => document.getElementById('loadState').textContent === 'Ready.', null, { timeout: 15000 });
  await tapSel(page, cdp, '#startBtn');
  await page.waitForFunction(() => window.__rp && window.__rp.blocks > 50, null, { timeout: 10000 });
  await sleep(600);
}

(async () => {
  const srv = await start(0), url = 'http://127.0.0.1:' + srv.address().port + '/';
  const browser = await chromium.launch();
  try {
    /* ---------------- portrait ---------------- */
    let { ctx, page, cdp, errors, requests } = await setup(browser, url, { width: 390, height: 844 });
    check('not cross-origin isolated', (await page.evaluate(() => crossOriginIsolated)) === false);
    check('SharedArrayBuffer (info only)', true, await page.evaluate(() => typeof SharedArrayBuffer));
    await page.waitForFunction(() => document.getElementById('loadState').textContent === 'Ready.', null, { timeout: 15000 });
    await page.screenshot({ path: path.join(OUT, '01-portrait-start.png') });
    await startPlayer(page, cdp);
    check('start overlay gone', await page.evaluate(() => !document.getElementById('start').classList.contains('on')));
    const m0 = await meter(page);
    check('audio running (frames rendered)', m0.frames > 0, { sampleRate: m0.sampleRate, buffer: m0.bufferSize, storage: m0.storage });
    await page.screenshot({ path: path.join(OUT, '02-portrait-play.png') });
    const valsBoot = await region(page, 10, 215, 460, 67);
    if (REF && fs.existsSync(path.join(REF, 'boot.png'))) {
      // compare the first PLAY page with wasmtest's picture of the same firmware
      const b64 = fs.readFileSync(path.join(REF, 'boot.png')).toString('base64');
      const cmp = await page.evaluate(async (b64) => {
        const im = new Image(); im.src = 'data:image/png;base64,' + b64; await im.decode();
        const c = document.createElement('canvas'); c.width = 480; c.height = 320; const g = c.getContext('2d'); g.drawImage(im, 0, 0);
        const ref = g.getImageData(0, 0, 480, 320).data, live = document.getElementById('lcd').getContext('2d').getImageData(0, 0, 960, 640).data;
        let same = 0, n = 0, bodySame = 0, bodyN = 0;
        for (let y = 0; y < 320; y++) for (let x = 0; x < 480; x++) {
          const o = (y * 480 + x) * 4, p = ((y * 2) * 960 + x * 2) * 4;
          const ok = Math.abs(ref[o] - live[p]) + Math.abs(ref[o + 1] - live[p + 1]) + Math.abs(ref[o + 2] - live[p + 2]) <= 24;
          n++; same += ok; if (y >= 40) { bodyN++; bodySame += ok; }
        }
        return { identical_px: +(same / n * 100).toFixed(2), identical_below_header: +(bodySame / bodyN * 100).toFixed(2) };
      }, b64);
      check('first PLAY page matches wasmtest boot picture (>= 97 % px)', cmp.identical_px >= 97, cmp);
    }

    // silence first, then a pad
    const idle = await meter(page);
    check('idle level (info)', true, { peak: +idle.peak.toFixed(4), rms: +idle.rms.toFixed(5) });
    let pad = await center(page, '.pad[data-pad="0"]');
    await touches(cdp, 'touchStart', [pad]);
    const mp = await waitAudio(page, 700);
    await touches(cdp, 'touchEnd', []);
    check('pad 1 makes sound', mp.peak > 0.01 && mp.rms > 0.001, { peak: +mp.peak.toFixed(4), rms: +mp.rms.toFixed(5) });
    await sleep(1500);

    // two fingers at once: pads 6 and 11
    const p6 = await center(page, '.pad[data-pad="5"]'), p11 = await center(page, '.pad[data-pad="10"]');
    await touches(cdp, 'touchStart', [{ ...p6, id: 1 }]);
    await touches(cdp, 'touchStart', [{ ...p6, id: 1 }, { ...p11, id: 2 }]);
    await sleep(250);
    const both = await page.evaluate(() => [5, 10].map((i) => document.querySelector('.pad[data-pad="' + i + '"]').classList.contains('down')));
    const m2 = await waitAudio(page, 400);
    await page.screenshot({ path: path.join(OUT, '03-portrait-two-pads.png') });
    await touches(cdp, 'touchEnd', [{ ...p11, id: 2 }]);
    await touches(cdp, 'touchEnd', []);
    const released = await page.evaluate(() => document.querySelectorAll('.pad.down').length);
    check('two simultaneous touches hold two pads', both[0] && both[1] && released === 0, { both, peak: +m2.peak.toFixed(4), released });
    await sleep(1500);

    // keys: KEYS tab, hold a key
    await tapSel(page, cdp, '#tabs .t[data-view="keysView"]');
    await sleep(200);
    const k = await page.evaluate(() => { const r = document.querySelector('#pianoIn .wk:nth-child(1)').getBoundingClientRect(); return { x: r.left + r.width / 2, y: r.top + r.height * 0.8 }; });
    await touches(cdp, 'touchStart', [k]);
    const mk = await waitAudio(page, 700);
    await page.screenshot({ path: path.join(OUT, '04-portrait-keys.png') });
    await touches(cdp, 'touchEnd', []);
    check('key C makes sound', mk.peak > 0.01, { peak: +mk.peak.toFixed(4), rms: +mk.rms.toFixed(5) });
    // the keyboard window slides
    const mm = await page.evaluate(() => { const r = document.getElementById('minimap').getBoundingClientRect(); return { x: r.right - 10, y: r.top + r.height / 2 }; });
    await tapPt(cdp, mm);
    const offset = await page.evaluate(() => document.getElementById('pianoIn').style.transform);
    check('piano slides with the window', /-\d/.test(offset), offset);
    await page.screenshot({ path: path.join(OUT, '05-portrait-keys-slid.png') });
    await tapSel(page, cdp, '#tabs .t[data-view="padsView"]');
    await sleep(1500);

    // PLAY: the demo, MOTM FULL from song row 1 (song mode is on in a fresh project; its first second is near silence)
    await tapSel(page, cdp, '[data-btn="23"]');
    const mplay = await waitAudio(page, 4000);
    await page.screenshot({ path: path.join(OUT, '06-portrait-playing.png') });
    check('PLAY: the demo (MOTM FULL) sounds', mplay.rms > 0.005, { peak: +mplay.peak.toFixed(4), rms: +mplay.rms.toFixed(5) });
    await tapSel(page, cdp, '[data-btn="22"]');
    await sleep(300);

    // K3 -> MATRIX
    const tabRow = await region(page, 0, 0, 480, 40);
    await tapSel(page, cdp, '[data-btn="12"]');
    await sleep(400);
    await page.screenshot({ path: path.join(OUT, '07-portrait-matrix.png') });
    const tabRow2 = await region(page, 0, 0, 480, 40);
    check('K3 changes the page (header differs)', diff(tabRow, tabRow2) > 0.02, { changed: +diff(tabRow, tabRow2).toFixed(3) });
    const k3cap = await page.evaluate(() => document.querySelector('[data-btn="12"] small').textContent);
    check('K3 caption from the firmware', k3cap === 'MATRIX', k3cap);
    // RETURN to PLAY, then a drag in column 2 (FOLD)
    await tapSel(page, cdp, '[data-btn="16"]');
    await sleep(400);
    const vals0 = await region(page, 10, 215, 460, 67);
    const a = await lcdXY(page, 182, 255);
    await touches(cdp, 'touchStart', [a]);
    for (let i = 1; i <= 12; i++) { await touches(cdp, 'touchMove', [{ x: a.x, y: a.y - i * 8 }]); await sleep(16); }
    await touches(cdp, 'touchEnd', []);
    await sleep(400);
    const vals1 = await region(page, 10, 215, 460, 67);
    await page.screenshot({ path: path.join(OUT, '08-portrait-after-drag.png') });
    check('dragging a value column changes the value', diff(vals0, vals1) > 0.005, { changed: +diff(vals0, vals1).toFixed(4) });

    // a pad and a drag at the same time
    const pd = await center(page, '.pad[data-pad="3"]'), b0 = await lcdXY(page, 412, 255);
    const before2 = await region(page, 10, 215, 460, 67);
    await touches(cdp, 'touchStart', [{ ...pd, id: 1 }]);
    await touches(cdp, 'touchStart', [{ ...pd, id: 1 }, { ...b0, id: 2 }]);
    for (let i = 1; i <= 8; i++) { await touches(cdp, 'touchMove', [{ ...pd, id: 1 }, { x: b0.x, y: b0.y + i * 8, id: 2 }]); await sleep(16); }
    const padHeld = await page.evaluate(() => document.querySelector('.pad[data-pad="3"]').classList.contains('down'));
    await touches(cdp, 'touchEnd', [{ ...pd, id: 1 }]);
    await touches(cdp, 'touchEnd', []);
    await sleep(300);
    const after2 = await region(page, 10, 215, 460, 67);
    check('pad held while another finger drags a value', padHeld && diff(before2, after2) > 0.005, { padHeld, changed: +diff(before2, after2).toFixed(4) });

    // SHIFT: the firmware latches on a tap ("SHIFT LATCH"), a second tap lets go; held while another control is used = momentary
    await sleep(500);
    const SH = [400, 199, 75, 17];
    const sh0 = await region(page, ...SH);
    await tapSel(page, cdp, '#shiftBtn', 60);
    await sleep(500);
    const latched = await page.evaluate(() => document.getElementById('shiftBtn').classList.contains('latched'));
    const sh1 = await region(page, ...SH);
    await page.screenshot({ path: path.join(OUT, '09-portrait-shift-latched.png') });
    await tapSel(page, cdp, '#shiftBtn', 60);
    await sleep(500);
    const unl = await page.evaluate(() => !document.getElementById('shiftBtn').classList.contains('latched'));
    const sh2 = await region(page, ...SH);
    check('SHIFT tap latches, tap again releases (firmware box + button frame follow)', latched && unl && diff(sh0, sh1) > 0.05 && diff(sh0, sh2) < 0.02,
      { latched, unl, latchedDiff: +diff(sh0, sh1).toFixed(3), afterDiff: +diff(sh0, sh2).toFixed(3) });
    const shc = await center(page, '#shiftBtn'), t1 = await lcdXY(page, 67, 255);
    await touches(cdp, 'touchStart', [{ ...shc, id: 1 }]); await sleep(300);
    const sh3 = await region(page, ...SH);
    await touches(cdp, 'touchStart', [{ ...shc, id: 1 }, { ...t1, id: 2 }]);   // a fine turn of encoder 1 while SHIFT is held
    for (let i = 1; i <= 4; i++) { await touches(cdp, 'touchMove', [{ ...shc, id: 1 }, { x: t1.x, y: t1.y - i * 4, id: 2 }]); await sleep(16); }
    for (let i = 3; i >= 0; i--) { await touches(cdp, 'touchMove', [{ ...shc, id: 1 }, { x: t1.x, y: t1.y - i * 4, id: 2 }]); await sleep(16); }
    await touches(cdp, 'touchEnd', [{ ...shc, id: 1 }]);
    await touches(cdp, 'touchEnd', []); await sleep(500);
    const sh4 = await region(page, ...SH);
    const notLatched = await page.evaluate(() => !document.getElementById('shiftBtn').classList.contains('latched'));
    check('SHIFT held + another control = momentary', diff(sh0, sh3) > 0.05 && diff(sh0, sh4) < 0.02 && notLatched, { held: +diff(sh0, sh3).toFixed(3), after: +diff(sh0, sh4).toFixed(3), notLatched });

    // soft key F2 on the display (GATE on the play page) – a picture
    const f2 = await lcdXY(page, 120, 300);
    await tapPt(cdp, f2, 120); await sleep(400);
    await page.screenshot({ path: path.join(OUT, '10-portrait-softkey-f2.png') });
    await tapSel(page, cdp, '[data-btn="16"]'); await sleep(300);

    // KNOBS deck + help sheet pictures
    await tapSel(page, cdp, '#tabs .t[data-view="knobsView"]'); await sleep(300);
    await page.screenshot({ path: path.join(OUT, '11-portrait-knobs.png') });
    const e1 = await center(page, '[data-enc="4"][data-dir="1"]');
    await tapPt(cdp, e1, 60); await sleep(300);
    await page.screenshot({ path: path.join(OUT, '12-portrait-enc-a.png') });
    await tapSel(page, cdp, '[data-enc="4"][data-dir="-1"]', 60);
    await tapSel(page, cdp, '#tabs .t[data-view="padsView"]');
    await page.click('#infoBtn'); await sleep(200);
    await page.screenshot({ path: path.join(OUT, '13-portrait-help.png') });
    await page.click('#helpClose');

    // persistence: the FOLD value changed above; reload (pagehide -> VIBE_EV_SAVE), start again, value still there
    await sleep(500);
    const valsBeforeReload = await region(page, 10, 215, 460, 67);
    const factory = valsBoot;
    await page.reload();
    await startPlayer(page, cdp);
    const keys = await page.evaluate(() => Object.keys(localStorage).filter((k) => k.startsWith('redpanel-mobile.v1:')));
    const valsAfter = await region(page, 10, 215, 460, 67);
    await page.screenshot({ path: path.join(OUT, '14-portrait-after-reload.png') });
    check('storage persists across a reload', keys.length > 0 && diff(valsAfter, valsBeforeReload) < 0.01 && diff(valsAfter, factory) > 0.005,
      { files: keys.map((k) => k.slice(19)), vsBefore: +diff(valsAfter, valsBeforeReload).toFixed(4), vsFactory: +diff(valsAfter, factory).toFixed(4) });

    // PROJECT (ADR 0028): SAVE AS a slot, NEW by holding the wide key, an early release that does nothing, LOAD after a reload
    const soft = async (f, hold = 90) => tapPt(cdp, await lcdXY(page, f * 80 + 40, 300), hold);   // F1..F6 = 0..5 on the display
    const lcdTap = async (x, y) => tapPt(cdp, await lcdXY(page, x, y), 60);
    const toProject = async () => { await lcdTap(300, 208); await sleep(300); };      // the PROJECT chip, on any page
    const line = async (i) => { await tapSel(page, cdp, `.pad[data-pad="${i}"]`); await sleep(250); };   // the list's lines = pads 1-8
    const save = async () => { await page.evaluate(() => window.dispatchEvent(new Event('pagehide'))); await sleep(200); };
    const head = async (name) => page.evaluate((name) => {   // the head file as the firmware wrote it (rp_store.c's layout)
      const v = localStorage.getItem('redpanel-mobile.v1:' + name); if (!v) return null;
      const b = Uint8Array.from(atob(v), (c) => c.charCodeAt(0)); let p = 16;
      const nfx = b[p], nrows = b[p + 1], npat = b[p + 2], nkeys = b[p + 3]; p += 4 + 4 + nfx * 4 + nkeys;
      const songLen = b[p]; p += 8;
      let used = 0; for (let i = 0; i < (npat + 7) >> 3; i++) for (let k = 0; k < 8; k++) used += (b[p + i] >> k) & 1;
      p += (npat + 7) >> 3; p += nrows * 4; p += 1 + b[p];
      let meta = null;
      if (p < b.length) { const n = b[p]; meta = { slot: b[p + 1], changed: b[p + 2], name: String.fromCharCode(...b.slice(p + 7, p + 1 + n)).replace(/\0+$/, '') }; }
      return { used, songLen, meta };
    }, name);
    const slotFiles = async () => page.evaluate(() => Object.keys(localStorage).filter((k) => /:rp\/s1[ab]\//.test(k)).map((k) => k.slice(19)));
    await toProject();
    await page.screenshot({ path: path.join(OUT, '15-portrait-project.png') });
    await line(1);                                                     // SAVE AS
    await lcdTap(12 + 0 * 24 + 11, 163); await lcdTap(12 + 1 * 24 + 11, 163);   // A, B on the display's keyboard
    await page.screenshot({ path: path.join(OUT, '16-portrait-save-as.png') });
    await soft(5); await sleep(300);                                   // SAVE: slot 1 was empty
    const s1 = await slotFiles();
    await save(); const h0 = await head('rp/head.bin');
    check('SAVE AS writes slot 1 (its files in localStorage) and the project knows it', s1.some((f) => /head\.bin$/.test(f)) && h0 && h0.meta && h0.meta.slot === 1 && h0.meta.name === 'AB' && h0.used > 0,
      { slotFiles: s1.length, head: h0 });
    await line(4);                                                     // NEW (BLANK): the warning
    await page.screenshot({ path: path.join(OUT, '17-portrait-warn-new.png') });
    let key = await lcdXY(page, 280, 300);
    await touches(cdp, 'touchStart', [key]); await sleep(500); await touches(cdp, 'touchEnd', []); await sleep(200);
    await page.screenshot({ path: path.join(OUT, '18-portrait-let-go.png') });
    await soft(0); await sleep(200);                                   // CANCEL
    await save(); const h1 = await head('rp/head.bin');
    check('hold-to-confirm: an early release (0.5 s) cancels, the project is untouched', h1 && h1.used === h0.used && h1.songLen === h0.songLen, { before: h0, after: h1 });
    await line(4);
    key = await lcdXY(page, 280, 300);
    await touches(cdp, 'touchStart', [key]); await sleep(900);
    await page.screenshot({ path: path.join(OUT, '19-portrait-holding.png') });
    await sleep(900); await touches(cdp, 'touchEnd', []); await sleep(250);
    await page.screenshot({ path: path.join(OUT, '20-portrait-new-done.png') });
    await soft(0); await sleep(200);                                   // OK
    await save(); const h2 = await head('rp/head.bin');
    check('hold-to-confirm completes: NEW gives a blank project (no pattern in use, no song, no slot)', h2 && h2.used === 0 && h2.songLen === 0 && h2.meta.slot === 0, h2);
    await page.screenshot({ path: path.join(OUT, '20b-portrait-project-chip.png') });
    await page.reload();
    await startPlayer(page, cdp);
    await toProject();
    await line(2);                                                     // LOAD: slot 1 is chosen
    await page.screenshot({ path: path.join(OUT, '21-portrait-load.png') });
    await soft(5); await sleep(400);                                   // nothing unsaved: loads at once
    await save(); const h3 = await head('rp/head.bin');
    const same = await page.evaluate(() => {                           // every pattern file of the slot = the working one
      const ks = Object.keys(localStorage), side = ks.some((k) => k.endsWith(':rp/s1a/head.bin')) ? 's1a' : 's1b';
      const pats = ks.filter((k) => k.includes(':rp/' + side + '/p'));
      return { n: pats.length, equal: pats.every((k) => localStorage.getItem(k) === localStorage.getItem(k.replace('/' + side + '/', '/'))) };
    });
    check('SAVE AS + LOAD round trip survives a reload (slot 1 back, bit for bit)', h3 && h3.used === h0.used && h3.meta.slot === 1 && h3.meta.name === 'AB' && same.n === h0.used && same.equal,
      { head: h3, patterns: same });
    await tapSel(page, cdp, '[data-btn="16"]'); await sleep(200);     // RETURN: back where it came from (PLAY)
    await tapSel(page, cdp, '#tabs .t[data-view="knobsView"]'); await sleep(200);   // MENU lives on the KNOBS deck
    const onPlay = await region(page, 0, 0, 120, 38);
    await tapSel(page, cdp, '[data-btn="19"]'); await sleep(300);     // MENU: PROJECT
    const onProj = await region(page, 0, 0, 120, 38);
    await tapSel(page, cdp, '[data-btn="19"]'); await sleep(300);     // MENU again: back
    const after = await region(page, 0, 0, 120, 38);
    check('MENU opens PROJECT and MENU again goes back (the header changes and comes back)', diff(onPlay, onProj) > 0.05 && diff(onPlay, after) < 0.01,
      { open: +diff(onPlay, onProj).toFixed(3), back: +diff(onPlay, after).toFixed(3) });
    await tapSel(page, cdp, '#tabs .t[data-view="padsView"]'); await sleep(200);

    // DELETE EVERYTHING (the page's own dialog) follows the same rule: CANCEL first, HOLD 1.5 s; an early release does nothing
    await page.click('#infoBtn'); await page.click('#resetBtn'); await sleep(150);
    await page.screenshot({ path: path.join(OUT, '22-portrait-delete-confirm.png') });
    const hold = await center(page, '#confHold');
    await touches(cdp, 'touchStart', [hold]); await sleep(500); await touches(cdp, 'touchEnd', []); await sleep(150);
    const early = await page.evaluate(() => ({ fired: window.__rpConfirm.fired, state: document.getElementById('confState').textContent, keys: Object.keys(localStorage).filter((k) => k.startsWith('redpanel-mobile.v1:')).length }));
    check('DELETE EVERYTHING: an early release deletes nothing', early.fired === 0 && /too soon/.test(early.state) && early.keys > 0, early);
    await touches(cdp, 'touchStart', [hold]); await sleep(1800); await touches(cdp, 'touchEnd', []); await sleep(1200);   /* restarts in place */
    const valsReset = await region(page, 10, 215, 460, 67);
    const gone = await page.evaluate(() => ({ fired: window.__rpConfirm.fired, slots: Object.keys(localStorage).filter((k) => /:rp\/s\d/.test(k)).length }));
    check('DELETE EVERYTHING (held 1.5 s): factory values back, the slots gone, done once', diff(valsReset, factory) < 0.01 && gone.fired === 1 && gone.slots === 0,
      { vsFactory: +diff(valsReset, factory).toFixed(4), ...gone });

    const mfin = await meter(page);
    check('status (info)', true, { cpu: +mfin.cpu.toFixed(1), underruns: mfin.underruns, buffer: mfin.bufferSize });
    const foreign = requests.filter((u) => !u.startsWith(url) && !u.startsWith('data:'));
    check('no external requests', foreign.length === 0, foreign);
    const known = /ScriptProcessorNode is deprecated|willReadFrequently/;   /* the browser's own notice; the test's readback */
    check('no page errors / console warnings (besides the ScriptProcessor deprecation notice)', errors.filter((e) => !known.test(e)).length === 0, errors.filter((e) => !known.test(e)));
    await ctx.close();

    /* ---------------- 390 x 664 (Chrome's visible area) ---------------- */
    ({ ctx, page, cdp } = await setup(browser, url, { width: 390, height: 664 }));
    await startPlayer(page, cdp);
    await page.screenshot({ path: path.join(OUT, '30-portrait-664.png') });
    const small = await page.evaluate(() => { const r = document.querySelector('.pad[data-pad="15"]').getBoundingClientRect(); return { w: r.width, h: r.height, bottom: r.bottom, vh: innerHeight }; });
    check('pads >= 44 px and on screen at 390 x 664', small.w >= 44 && small.h >= 44 && small.bottom <= small.vh, small);
    await ctx.close();

    /* ---------------- landscape ---------------- */
    for (const vp of [{ width: 844, height: 390 }, { width: 750, height: 340 }]) {
      ({ ctx, page, cdp } = await setup(browser, url, vp));
      await startPlayer(page, cdp);
      await page.screenshot({ path: path.join(OUT, `31-landscape-${vp.width}.png`) });
      const lp = await center(page, '.pad[data-pad="0"]');
      await touches(cdp, 'touchStart', [lp]); const ml = await waitAudio(page, 600); await touches(cdp, 'touchEnd', []);
      await tapSel(page, cdp, '[data-btn="12"]'); await sleep(400);
      await page.screenshot({ path: path.join(OUT, `32-landscape-${vp.width}-matrix.png`) });
      const sz = await page.evaluate(() => [...document.querySelectorAll('.b, .pad, #tabs .t')].filter((e) => e.offsetParent).map((e) => { const r = e.getBoundingClientRect(); return Math.min(r.width, r.height); }));
      check(`landscape ${vp.width}x${vp.height}: smallest target, pad sound`, Math.min(...sz) >= 44 && ml.peak > 0.01, { minTarget: Math.round(Math.min(...sz)), peak: +ml.peak.toFixed(4) });
      await tapSel(page, cdp, '#tabs .t[data-view="knobsView"]'); await sleep(200);
      await page.screenshot({ path: path.join(OUT, `33-landscape-${vp.width}-knobs.png`) });
      await tapSel(page, cdp, '#tabs .t[data-view="keysView"]'); await sleep(200);
      await page.screenshot({ path: path.join(OUT, `34-landscape-${vp.width}-keys.png`) });
      await ctx.close();
    }
    /* ---------------- failure paths: no wasm file, a broken wasm ---------------- */
    for (const [name, body, status] of [['missing', 'nope', 404], ['broken', Buffer.from([0, 97, 115, 109, 9, 9, 9, 9]), 200]]) {
      const c2 = await browser.newContext({ viewport: { width: 390, height: 844 }, hasTouch: true, isMobile: true, deviceScaleFactor: 2 });
      const p2 = await c2.newPage();
      const errs = []; p2.on('pageerror', (e) => errs.push(String(e)));
      await p2.route('**/red-panel.wasm*', (r) => r.fulfill({ status, body, contentType: 'application/wasm' }));
      await p2.goto(url);
      await p2.waitForSelector('#err.on', { timeout: 10000 });
      const txt = await p2.evaluate(() => document.getElementById('errTitle').textContent + ' | ' + document.getElementById('errText').textContent + ' | ' + document.getElementById('errBrowser').textContent);
      await p2.screenshot({ path: path.join(OUT, `35-error-${name}.png`) });
      check(`clear error when the wasm is ${name}`, errs.length === 0 && /Browser: /.test(txt), txt);
      await c2.close();
    }
  } finally {
    await browser.close(); srv.close();
  }
  fs.writeFileSync(path.join(OUT, 'results.json'), JSON.stringify(results, null, 1));
  const bad = results.filter((r) => !r.ok);
  console.log(bad.length ? `${bad.length} FAILED` : 'ALL PASSED');
  process.exit(bad.length ? 1 : 0);
})().catch((e) => { console.error(e); process.exit(2); });
