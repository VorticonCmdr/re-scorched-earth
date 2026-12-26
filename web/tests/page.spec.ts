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

/** Pictures of the same Rust code without a browser; `script`: see `play.rs`. */
function native(script: string, args: string[] = []) {
  const out = test.info().outputPath('native');
  execFileSync('cargo', ['run', '-q', '--release', '-p', 'scorch-cli', '--', 'play', game, out, '5', script, ...args], { cwd: web });
  return (name: string) => {
    const b = readFileSync(join(out, `${name}.ppm`)), at = b.indexOf(10) + 1, rgba: number[] = [];
    const [, width, height] = b.subarray(0, at).toString().split(' ').map(Number);
    for (let i = at; i < b.length; i += 3) for (let k = 0; k < 4; k++) { const v = b[i + k]!; rgba.push(k === 3 ? 255 : v << 2 | v >> 4); }
    return { width, height, rgba };
  };
}
const start = async (page: Page, address = '/?seed=5') => {
  await page.goto(address);
  await page.getByRole('button', { name: 'Start' }).click();
  await expect.poll(() => frames(page)).toBeGreaterThan(0);
};
/** Number of pixels that differ, or -1 for another size. */
const differ = (a: ReturnType<ReturnType<typeof native>>, b: Awaited<ReturnType<typeof canvas>>) =>
  a.width !== b.width || a.height !== b.height ? -1
    : a.rgba.reduce((n, _, i) => n + Number(i % 4 === 0 && [0, 1, 2].some((k) => a.rgba[i + k] !== b.rgba[i + k])), 0);
/** The arrow is not at the same place: at most two times its pixels may differ. */
const ARROW = 200;
test.setTimeout(90_000);
const shows = (page: Page, picture: ReturnType<ReturnType<typeof native>>) =>
  expect.poll(async () => { const n = differ(picture, await canvas(page)); return n >= 0 && n <= ARROW; }, { timeout: 30_000 }).toBe(true);
const saved = (page: Page) => page.evaluate(() => new Promise<string[]>((done) => {
  const r = indexedDB.open('scorch', 1);
  r.onsuccess = () => { const q = r.result.transaction('files').objectStore('files').getAllKeys(); q.onsuccess = () => { r.result.close(); done(q.result as string[]); }; };
}));

test('the main menu is the same as without a browser', async ({ page }) => {
  const errors: string[] = [];
  page.on('pageerror', (e) => errors.push(String(e)));
  await start(page);
  await shows(page, native('9000 shot menu; +1 end')('menu'));
  expect(errors).toEqual([]);
});

test('another graphics mode, from the address and from the form', async ({ page }) => {
  await start(page, '/?seed=5&args=640x480');
  await shows(page, native('9000 shot menu; +1 end', ['640x480'])('menu'));
  await page.goto('/?seed=5');
  await page.getByLabel('Graphics').selectOption('320x200');
  await page.getByRole('button', { name: 'Start' }).click();
  await expect.poll(async () => (await canvas(page)).height, { timeout: 20_000 }).toBe(200);
});

test('two people play a turn with the keyboard', async ({ page }) => {
  const picture = native('5000 key 1f; +2000 key 1e; +200 key 1c; +200 key 20; +1000 key 30; +200 key 1c; +200 key 20; +6000 shot turn; +1 end');
  await start(page);
  await shows(page, native('9000 shot menu; +1 end')('menu'));
  const press = async (key: string) => { await page.keyboard.press(key, { delay: 60 }); await page.waitForTimeout(400); };
  await press('s');
  await page.waitForTimeout(1500);
  for (const key of ['a', 'Enter', 'd']) await press(key);
  await page.waitForTimeout(1000);
  for (const key of ['b', 'Enter', 'd']) await press(key);
  // the seed is the same, but the time of the keys is not: compare only the size, and that a field with a status bar is there
  await page.waitForTimeout(6000);
  const field = await canvas(page), other = picture('turn');
  expect([field.width, field.height]).toEqual([other.width, other.height]);
  const bar = (p: { width?: number; rgba: number[] }) => p.rgba.slice(4 * 360 * 3 + 40, 4 * 360 * 3 + 400);
  expect(bar(field)).toEqual(bar(other));
  const before = field.rgba;
  await press('Space');                                           // fire
  await expect.poll(async () => (await canvas(page)).rgba.some((v, i) => v !== before[i])).toBe(true);
});

test('mouse: a click opens a window, and settings survive a reload', async ({ page }) => {
  await start(page);
  await shows(page, native('9000 shot menu; +1 end')('menu'));
  const box = (await page.locator('canvas').boundingBox())!;
  const click = async (x: number, y: number) => {
    await page.mouse.move(box.x + x / 360 * box.width, box.y + y / 480 * box.height, { steps: 4 });
    await page.mouse.down(); await page.waitForTimeout(150); await page.mouse.up(); await page.waitForTimeout(700);
  };
  const before = (await canvas(page)).rgba;
  await click(18, 69);                                            // the arrow for more rounds
  await click(50, 271);                                           // Save Changes
  expect((await canvas(page)).rgba.some((v, i) => v !== before[i])).toBe(true);
  await expect.poll(() => saved(page)).toContain('SCORCH.CFG');
  await page.reload();
  await page.getByText('Saved files').click();
  await expect(page.locator('#saved')).toContainText('SCORCH.CFG');
  const text = await page.locator('#saved a').first().evaluate(async (a) => (await fetch((a as HTMLAnchorElement).href)).text());
  expect(text).toContain('MAXROUNDS=');
  expect(text).not.toContain('MAXROUNDS=10\r');
  await page.getByRole('button', { name: 'Delete SCORCH.CFG' }).click();
  await expect(page.locator('#saved li')).toHaveCount(0);
  await page.locator('#import').setInputFiles({ name: 'scorch.cfg', mimeType: '', buffer: Buffer.from(text) });
  await expect(page.locator('#saved')).toContainText('SCORCH.CFG');
  await page.getByRole('button', { name: 'Start' }).click();       // also after a reload, with files from the cache
  await expect.poll(() => frames(page)).toBeGreaterThan(0);
});

test('F1, Quit: the last words, and play again', async ({ page }) => {
  await start(page);
  await shows(page, native('9000 shot menu; +1 end')('menu'));
  await page.keyboard.press('F1', { delay: 60 });
  await page.waitForTimeout(1000);
  await page.keyboard.press('q', { delay: 60 });
  await page.waitForTimeout(1000);
  await page.keyboard.press('y', { delay: 60 });
  await expect(page.locator('#words')).not.toBeEmpty({ timeout: 10_000 });
  for (let i = 0; i < 20 && !await page.locator('#again').isVisible(); i++) { await page.keyboard.press('Enter', { delay: 60 }); await page.waitForTimeout(500); }
  await page.getByRole('button', { name: 'Play again' }).click();
  await page.getByRole('button', { name: 'Start' }).click();
  await shows(page, native('9000 shot menu; +1 end')('menu'));
});

test('a hidden page stops the game', async ({ page }) => {
  await start(page);
  const hide = (hidden: boolean) => page.evaluate((h) => {
    Object.defineProperty(document, 'hidden', { configurable: true, value: h });
    document.dispatchEvent(new Event('visibilitychange'));
  }, hidden);
  await hide(true);
  await page.waitForTimeout(500);
  const n = await frames(page);
  await page.waitForTimeout(1500);
  expect(await frames(page)).toBe(n);
  await hide(false);
  await expect.poll(() => frames(page)).toBeGreaterThan(n);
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
