// Checks that the draft page's engine matches the plugin's: node tests/test_browser.js engine.wasm
const fs = require('fs'), os = require('os'), path = require('path'), { execFileSync } = require('child_process');
const page = fs.readFileSync(path.join(__dirname, '../web/page/index.html'), 'utf8');
const { Core } = new Function(page.match(/id="core">([\s\S]*?)<\/script>/)[1] + ';return{Core}')();
const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'fx-')), f = n => path.join(dir, n), sr = 44100, n = sr * 4;
execFileSync('g++', ['-std=c++17', '-O2', path.join(__dirname, 'render.cpp'), '-o', f('render')]);
const c = new Core(sr); c.load(fs.readFileSync(process.argv[2]));
const P = c.params, e = c.e, x = new Float32Array(2 * n), k = new Float32Array(n * P.length);
let s = 1; const rnd = () => (s = s * 16807 % 2147483647) / 2147483647;
for (let i = 0; i < 2 * n; i++) x[i] = rnd() - .5;
for (let b = 0; b < n; b += 12800) { const v = P.map(p => p.value(rnd())); for (let i = b; i < Math.min(n, b + 12800); i++) k.set(v, i * P.length) }
const out = (name, a) => fs.writeFileSync(f(name), Buffer.from(a.buffer));
out('i', x); out('k', k); execFileSync(f('render'), [f('i'), f('o'), f('k'), String(sr), '128']);
const raw = fs.readFileSync(f('o')), want = new Float32Array(raw.buffer, raw.byteOffset, raw.length / 4);
// The native run starts with its controls already in place, so skip the first half second.
let worst = 0;
for (let p = 0; p < n; p += 128) {
  const m = Math.min(128, n - p), L = new Float32Array(e.memory.buffer, e.leftPtr(), m), R = new Float32Array(e.memory.buffer, e.rightPtr(), m);
  for (let i = 0; i < m; i++) { L[i] = x[2 * (p + i)]; R[i] = x[2 * (p + i) + 1] }
  P.forEach((_, i) => e.set(i, k[p * P.length + i])); e.setTransport(120, p / sr * 2, 1); e.process(m);
  if (p > sr / 2) for (let i = 0; i < m; i++) worst = Math.max(worst, Math.abs(L[i] - want[2 * (p + i)]), Math.abs(R[i] - want[2 * (p + i) + 1]));
}
fs.rmSync(dir, { recursive: true });
console.log(`${worst < 1e-3 ? 'PASS' : 'FAIL'} draft page matches the plugin, largest difference ${worst.toExponential(1)}`);
process.exit(worst < 1e-3 ? 0 : 1);
