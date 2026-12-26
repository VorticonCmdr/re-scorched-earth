import { expect, test } from '@playwright/test';
import { createServer } from 'node:http';
import { existsSync, readFileSync } from 'node:fs';
import type { AddressInfo } from 'node:net';
import { extname, join } from 'node:path';

const dist = join(import.meta.dirname, '../dist');
const types: Record<string, string> = { '.html': 'text/html', '.js': 'text/javascript', '.css': 'text/css', '.wasm': 'application/wasm', '.json': 'application/json' };

test('a host without special headers: the service worker adds them', async ({ page }, info) => {
  test.skip(!info.project.name.endsWith('preview'), 'has its own server');
  const server = createServer((q, r) => {
    const path = new URL(q.url ?? '/', 'http://x').pathname.replace(/^\/sub\//, '/').replace(/\/$/, '/index.html');
    const f = join(dist, path);
    if (!existsSync(f)) { r.writeHead(404); r.end(); return; }
    r.writeHead(200, { 'Content-Type': types[extname(f)] ?? 'application/octet-stream' }); r.end(readFileSync(f));
  }).listen(0);
  try {
    await page.goto(`http://localhost:${(server.address() as AddressInfo).port}/sub/`);     // not in the root, as on GitHub Pages
    await page.getByRole('button', { name: 'Start' }).click();
    await expect(page.locator('canvas')).toHaveAttribute('data-frames', /[1-9]/);
    expect(await page.evaluate(() => crossOriginIsolated)).toBe(true);
  } finally { server.closeAllConnections(); server.close(); }
});
