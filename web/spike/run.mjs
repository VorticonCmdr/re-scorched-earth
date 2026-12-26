// Runs the spike in three browsers and three ways of serving. SECONDS=n: how long the worker blocks.
import { build, createServer, preview } from 'vite';
import { chromium, firefox, webkit } from '@playwright/test';
import http from 'node:http'; import fs from 'node:fs'; import path from 'node:path';
const root = new URL('.', import.meta.url).pathname, secs = +(process.env.SECONDS ?? 8);
const headers = { 'Cross-Origin-Opener-Policy': 'same-origin', 'Cross-Origin-Embedder-Policy': 'require-corp' };
const cfg = { root, base: './', configFile: false, logLevel: 'error', server: { headers, port: 5310 }, preview: { headers, port: 5311 },
  build: { outDir: root + '/../target/spike', emptyOutDir: true, target: 'esnext' } };
const dev = await (await createServer(cfg)).listen(); await build(cfg); const pre = await preview(cfg);
const type = { '.html': 'text/html', '.js': 'text/javascript' };
const plain = http.createServer((q, r) => {
  const f = path.join(root, '../target/spike', new URL(q.url, 'http://x').pathname.replace(/\/$/, '/index.html'));
  if (!fs.existsSync(f)) { r.writeHead(404); return r.end(); }
  r.writeHead(200, { 'Content-Type': type[path.extname(f)] ?? 'application/octet-stream' }); r.end(fs.readFileSync(f));
}).listen(5312);
const urls = { dev: 'http://localhost:5310/', preview: 'http://localhost:5311/', 'static+sw': 'http://localhost:5312/?sw' };
let bad = 0;
const only = process.env.BROWSERS?.split(',');
for (const [bn, b] of Object.entries({ chromium, firefox, webkit })) {
  if (only && !only.includes(bn)) continue;
  let br;
  try { br = await b.launch(bn === 'firefox' && process.env.FFHOME ? { env: { ...process.env, HOME: process.env.FFHOME, CFFIXED_USER_HOME: process.env.FFHOME } } : {}); } catch (e) { console.log(bn.padEnd(9), 'DID NOT START', String(e).split('\n').find((l) => l.includes('[err]')) ?? ''); bad++; continue; }
  for (const [un, u] of Object.entries(urls)) {
    if (process.env.SERVE && process.env.SERVE !== un) continue;
    const p = await (await br.newContext()).newPage(); p.on('pageerror', (e) => console.log(bn, un, String(e)));
    await p.goto(u); let s = null;
    try {
      await p.waitForFunction(() => window.result?.ready, null, { timeout: 15000 });
      const n = Math.max(4, secs * 2);
      for (let i = 0; i < n; i++) { await p.keyboard.press('a'); await p.waitForTimeout(secs * 1000 / n); }
      s = await p.evaluate(() => window.stats());
      s.ok = s.isolated && s.keysSeen === n && s.frames > secs * 50 && s.stored >= Math.floor(secs) - 1 && Math.abs(((s.shared - s.pixel) & 255)) < 6;
    } catch (e) { s = { ok: false, error: String(e).split('\n')[0], isolated: await p.evaluate(() => crossOriginIsolated) }; }
    console.log(bn.padEnd(9), un.padEnd(10), br.version().padEnd(16), JSON.stringify(s)); bad += !s.ok; await p.close();
  }
  await br.close();
}
await dev.close(); await pre.close(); plain.close(); process.exit(bad ? 1 : 0);
