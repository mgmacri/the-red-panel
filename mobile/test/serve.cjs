// A tiny static server for mobile/ – deliberately WITHOUT COOP/COEP headers, so the page is not cross-origin isolated
// (as in the artifact sandbox). Usage: node serve.cjs [port] ; or require('./serve.cjs').start(port) -> Promise<server>
const http = require('http'), fs = require('fs'), path = require('path');
const ROOT = path.resolve(__dirname, '..');
const TYPES = { '.html': 'text/html; charset=utf-8', '.wasm': 'application/wasm', '.png': 'image/png', '.js': 'text/javascript' };
function start(port = 0) {
  const srv = http.createServer((req, res) => {
    const u = decodeURIComponent(new URL(req.url, 'http://x').pathname);
    const f = path.join(ROOT, u === '/' ? 'index.html' : u);
    if (!f.startsWith(ROOT) || !fs.existsSync(f) || fs.statSync(f).isDirectory()) { res.writeHead(404); res.end('not found'); return; }
    res.writeHead(200, { 'Content-Type': TYPES[path.extname(f)] || 'application/octet-stream', 'Cache-Control': 'no-store',
      // the artifact host's strict CSP, approximated: inline scripts only, wasm-unsafe-eval, no other hosts
      'Content-Security-Policy': "default-src 'self'; script-src 'unsafe-inline' 'wasm-unsafe-eval'; style-src 'unsafe-inline'; img-src 'self' data: blob:; connect-src 'self'; worker-src blob:" });
    fs.createReadStream(f).pipe(res);
  });
  return new Promise((ok) => srv.listen(port, '127.0.0.1', () => ok(srv)));
}
module.exports = { start };
if (require.main === module) start(+process.argv[2] || 8790).then((s) => console.log('http://127.0.0.1:' + s.address().port + '/'));
