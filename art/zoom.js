// Usage: node art/zoom.js in.png out.png x y w h scale  – crops and enlarges (nearest neighbour) a preview for inspection.
const { chromium } = require('playwright'); const fs = require('fs');
(async () => {
  const [, , inp, out, x, y, w, h, k] = process.argv; const K = +k;
  const b = await chromium.launch(); const p = await b.newPage({ viewport: { width: w * K, height: h * K }, deviceScaleFactor: 1 });
  const data = fs.readFileSync(inp).toString('base64');
  await p.setContent(`<body style="margin:0;overflow:hidden"><div style="width:${w * K}px;height:${h * K}px;overflow:hidden"><img src="data:image/png;base64,${data}" style="image-rendering:pixelated;transform-origin:0 0;transform:scale(${K}) translate(${-x}px,${-y}px)"></div>`);
  await p.screenshot({ path: out }); await b.close();
})();
