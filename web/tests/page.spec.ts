import { expect, test, type Page } from '@playwright/test';
import { execFileSync } from 'node:child_process';
import { readdirSync, readFileSync } from 'node:fs';
import { join } from 'node:path';

const web = join(import.meta.dirname, '..'), game = join(web, '../game');

const canvas = (page: Page) => page.evaluate(() => {
  const c = document.querySelector('canvas')!;
  const d = c.getContext('2d')!.getImageData(0, 0, c.width, c.height);
  return { width: d.width, height: d.height, rgba: Array.from(d.data) };
});
const frames = (page: Page) => page.locator('canvas').getAttribute('data-frames').then(Number);

/** The picture of the same Rust code without a browser. */
function native() {
  const out = test.info().outputPath('gallery.raw');
  execFileSync('cargo', ['run', '-q', '--release', '-p', 'scorch-cli', '--', 'gallery', game, out], { cwd: web });
  const b = readFileSync(out), rgba: number[] = [];
  for (let i = 4; i < b.length; i += 3) for (let k = 0; k < 4; k++) { const v = b[i + k]!; rgba.push(k === 3 ? 255 : v << 2 | v >> 4); }
  return { width: b.readUInt16LE(0), height: b.readUInt16LE(2), rgba };
}

test('shows font, icons and a mountain from the original files', async ({ page }) => {
  const errors: string[] = [];
  page.on('pageerror', (e) => errors.push(String(e)));
  await page.goto('/');
  await page.getByRole('button', { name: 'Start' }).click();
  await expect.poll(() => frames(page)).toBeGreaterThan(0);
  const first = await canvas(page), want = native();
  expect([first.width, first.height]).toEqual([want.width, want.height]);
  expect(first.rgba.findIndex((v, i) => v !== want.rgba[i])).toBe(-1);
  await page.keyboard.press('ArrowDown');                         // the next mountain
  await expect.poll(() => frames(page)).toBeGreaterThan(1);
  expect((await canvas(page)).rgba.some((v, i) => v !== want.rgba[i])).toBe(true);
  expect(errors).toEqual([]);
});

test('without game files: the player chooses them', async ({ page }) => {
  await page.route('**/game/**', (r) => r.fulfill({ status: 404 }));
  await page.goto('/');
  const input = page.locator('#files');
  await input.setInputFiles(join(game, 'README'));
  await expect(page.getByRole('status')).toContainText('SCORCH.EXE is not among these files');
  await input.setInputFiles({ name: 'scorch.exe', mimeType: '', buffer: Buffer.from('MZ') });
  await expect(page.getByRole('status')).toContainText('another version');
  await input.setInputFiles(readdirSync(game).filter((n) => !n.startsWith('.')).map((n) => join(game, n)));
  await page.getByRole('button', { name: 'Start' }).click();
  await expect.poll(() => frames(page)).toBeGreaterThan(0);
});
