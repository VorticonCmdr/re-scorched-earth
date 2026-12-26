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

/** Puts a settings file among the saved files and starts. */
async function startWith(page: Page, settings: string) {
  await page.goto('/?seed=5');
  await page.getByText('Saved files').click();
  await page.locator('#import').setInputFiles({ name: 'SCORCH.CFG', mimeType: '', buffer: Buffer.from(settings.replaceAll('\n', '\r\n')) });
  await expect(page.locator('#saved')).toContainText('SCORCH.CFG');
  await page.getByRole('button', { name: 'Start' }).click();
  await shows(page, native('9000 shot menu; +1 end')('menu'));
}

test('a gamepad moves the arrow and clicks', async ({ page }) => {
  await page.addInitScript(() => {
    const pad = { axes: [0, 0], buttons: Array.from({ length: 16 }, () => ({ pressed: false })) };
    Object.assign(window, { pad });
    Object.defineProperty(navigator, 'getGamepads', { value: () => [pad] });
  });
  await startWith(page, 'POINTER=Joystick\n');
  const pad = (x: number, y: number, pressed: boolean) => page.evaluate(([x, y, pressed]) => {
    const { pad } = window as unknown as { pad: { axes: number[]; buttons: { pressed: boolean }[] } };
    pad.axes = [x, y]; pad.buttons[0]!.pressed = pressed;
  }, [x, y, pressed] as const);
  const before = (await canvas(page)).rgba, changed = async () => { const now = (await canvas(page)).rgba; return now.reduce((n, v, i) => n + Number(v !== before[i]), 0); };
  await pad(-1, 0, false);
  await expect.poll(changed).toBeGreaterThan(20);
  await page.waitForTimeout(1500);                                 // to the left edge
  await pad(0, 0, false);
  await expect.poll(changed).toBeLessThan(2000);
});

test('sound comes out', async ({ page, browserName }) => {
  test.skip(browserName === 'webkit', 'WebKit without a window plays no sound');
  await page.addInitScript(() => {
    const connect = AudioNode.prototype.connect as (this: AudioNode, to: AudioNode) => AudioNode;
    AudioNode.prototype.connect = function (this: AudioNode, to: AudioNode) {
      if (to instanceof AudioDestinationNode) {
        const a = new AnalyserNode(this.context, { fftSize: 2048 });
        connect.call(this, a); Object.assign(window, { loudest: 0 });
        setInterval(() => {
          const d = new Float32Array(2048); a.getFloatTimeDomainData(d);
          const w = window as unknown as { loudest: number }; w.loudest = Math.max(w.loudest, ...d);
        }, 20);
      }
      return connect.call(this, to);
    } as typeof AudioNode.prototype.connect;
  });
  await start(page);
  await shows(page, native('9000 shot menu; +1 end')('menu'));
  await page.keyboard.press('s', { delay: 60 });
  await page.waitForTimeout(1500);
  for (const key of ['a', 'Enter', 'd', 'b', 'Enter', 'd']) { await page.keyboard.press(key, { delay: 60 }); await page.waitForTimeout(900); }
  await page.waitForTimeout(5000);
  await page.keyboard.press('Space', { delay: 60 });               // the shot explodes
  await expect.poll(() => page.evaluate(() => (window as unknown as { loudest: number }).loudest), { timeout: 15_000 }).toBeGreaterThan(0.01);
});

test('the speaker has the right pitch', async ({ page }) => {      // calculated without a sound device, so WebKit can do it too
  await page.addInitScript(() => {
    const add = AudioWorklet.prototype.addModule as (this: AudioWorklet, url: string) => Promise<void>;
    AudioWorklet.prototype.addModule = function (this: AudioWorklet, url: string | URL) { Object.assign(window, { speaker: String(url) }); return add.call(this, String(url)); };
  });
  await start(page);
  await expect.poll(() => page.evaluate(() => 'speaker' in window)).toBe(true);
  const heard = await page.evaluate(async () => {
    const rate = 44100, results: { pitch: number; loud: number }[] = [];
    for (const divisor of [1193, 2712, 0]) {                         // 1000 Hz, 440 Hz, silence
      const ctx = new OfflineAudioContext(1, rate / 2, rate), buffer = new SharedArrayBuffer(4 * (64 + 256 + 4096)), head = new Int32Array(buffer);
      await ctx.audioWorklet.addModule((window as unknown as { speaker: string }).speaker);
      head[5] = 1_000_000;                                          // the time of the game, see shared.ts
      new AudioWorkletNode(ctx, 'speaker', { numberOfInputs: 0, outputChannelCount: [1], processorOptions: buffer }).connect(ctx.destination);
      await new Promise((r) => setTimeout(r, 300));
      head[64 + 256] = 960_000; head[64 + 257] = divisor; Atomics.store(head, 6, 1);
      const d = (await ctx.startRendering()).getChannelData(0).subarray(rate / 10);
      let up = 0;
      for (let i = 1; i < d.length; i++) if (d[i - 1]! < 0 && d[i]! >= 0) up++;
      results.push({ pitch: up / d.length * rate, loud: d.reduce((m, v) => Math.max(m, Math.abs(v)), 0) });
    }
    return results;
  });
  expect(Math.abs(heard[0]!.pitch - 1000)).toBeLessThan(5); expect(Math.abs(heard[1]!.pitch - 440)).toBeLessThan(5);
  expect(heard[0]!.loud).toBeGreaterThan(0.5); expect(heard[2]!.loud).toBeLessThan(0.001);
});

test('no key stays down among ten players', async ({ page }) => {
  await startWith(page, 'MAXPLAYERS=10\nPLAY_MODE=Simultaneous\nMAXROUNDS=1\n');
  const press = async (key: string, wait = 400) => { await page.keyboard.press(key, { delay: 60 }); await page.waitForTimeout(wait); };
  const box = (await page.locator('canvas').boundingBox())!;
  const click = async (x: number, y: number) => { await page.mouse.click(box.x + x / 360 * box.width, box.y + y / 480 * box.height, { delay: 60 }); await page.waitForTimeout(700); };
  await press('s', 2500);
  await click(108, 228);                                           // the keys of the first player
  for (const key of ['a', 'd', 'w', 's', 'q', 'e', 'n', 'a', 'Enter']) await press(key);
  await press('d', 1200);
  await click(128, 285); await press('m');                         // the others are Morons, who hardly shoot in this mode
  for (let i = 0; i < 9; i++) await press('d', 850);
  await page.waitForTimeout(4000);
  /** size of the first player's bar of power; it grows upwards */
  const state = async () => { const { rgba, width } = await canvas(page); let bar = 0; for (let y = 6; y < 16; y++) for (let x = 42; x < 48; x++) { const i = (y * width + x) * 4; if (rgba[i]! > 100 && rgba[i + 1]! < 80) bar++; } return bar; };
  const rests = async () => { await page.waitForTimeout(200); const one = await state(); await page.waitForTimeout(1200); expect(await state()).toBe(one); return one; };
  await page.keyboard.down('s'); await page.waitForTimeout(3000); await page.keyboard.up('s');
  const empty = await rests();
  await page.keyboard.down('w'); await page.waitForTimeout(500); await page.keyboard.up('w');
  const released = await rests();
  expect(released).toBeGreaterThan(empty);
  await page.keyboard.down('w'); await page.waitForTimeout(500);
  await page.evaluate(() => { (document.activeElement as HTMLElement).blur(); });                // the key goes up where the page cannot see it
  const blurred = await rests();
  expect(blurred).toBeGreaterThan(released);
  await page.keyboard.up('w'); await page.locator('canvas').focus();
  await page.keyboard.down('w'); await page.keyboard.down('a'); await page.waitForTimeout(300); await page.keyboard.up('w'); await page.keyboard.up('a');
  await rests();
});

test('60 pictures in a second @alone', async ({ page }) => {
  await start(page);
  await shows(page, native('9000 shot menu; +1 end')('menu'));
  await page.keyboard.press('s', { delay: 60 });                   // behind this window the colours move all the time
  await page.waitForTimeout(2000);
  const rate = await page.evaluate(() => new Promise<{ game: number; browser: number }>((done) => {
    const c = document.querySelector('canvas')!, count = () => Number(c.dataset.frames), from = performance.now(), first = count();
    let n = 0;
    const step = () => { n++; if (performance.now() - from < 3000) requestAnimationFrame(step); else done({ game: (count() - first) / 3, browser: n / 3 }); };
    requestAnimationFrame(step);
  }));
  test.info().annotations.push({ type: 'pictures in a second', description: JSON.stringify(rate) });
  expect(rate.game).toBeGreaterThan(Math.min(60, rate.browser) * 0.9);
});

test('ten players at the same time keep the pace @alone', async ({ page }) => {
  await startWith(page, 'MAXPLAYERS=10\nPLAY_MODE=Simultaneous\nMAXROUNDS=1\n');
  await page.keyboard.press('s', { delay: 60 });
  await page.waitForTimeout(2500);
  const box = (await page.locator('canvas').boundingBox())!;
  await page.mouse.click(box.x + 128 / 360 * box.width, box.y + 285 / 480 * box.height, { delay: 60 });   // computer players
  await page.waitForTimeout(700);
  for (let i = 0; i < 10; i++) { await page.keyboard.press('d', { delay: 60 }); await page.waitForTimeout(850); }
  await page.waitForTimeout(2000);
  const pace = await page.evaluate(() => new Promise<{ game: number; browser: number; pictures: number; longest: number }>((done) => {
    const c = document.querySelector('canvas')!, time = () => Number(c.dataset.time), from = performance.now(), game = time(), first = Number(c.dataset.frames);
    let n = 0, last = from, longest = 0;
    const step = () => {
      const now = performance.now(), passed = now - from; n++; longest = Math.max(longest, now - last); last = now;
      if (passed < 8000) requestAnimationFrame(step);
      else done({ game: ((time() - game) | 0) / 1000 / passed, browser: n / passed * 1000, pictures: (Number(c.dataset.frames) - first) / passed * 1000, longest });
    };
    requestAnimationFrame(step);
  }));
  test.info().annotations.push({ type: 'pace', description: JSON.stringify(pace) });
  expect(pace.game).toBeGreaterThan(0.98); expect(pace.game).toBeLessThan(1.02);
  expect(pace.browser).toBeGreaterThan(54);
});

test.describe('touch', () => {
  test.use({ hasTouch: true, viewport: { width: 900, height: 420 } });
  test('taps and the text field', async ({ page }) => {
    await start(page);
    await shows(page, native('9000 shot menu; +1 end')('menu'));
    const box = (await page.locator('canvas').boundingBox())!;
    await page.touchscreen.tap(box.x + 45 / 360 * box.width, box.y + 21 / 480 * box.height);       // Start
    await page.waitForTimeout(2000);
    const empty = (await canvas(page)).rgba;
    const field = (p: number[]) => Array.from({ length: 10 }, (_, y) => p.slice(((188 + y) * 360 + 132) * 4, ((188 + y) * 360 + 180) * 4)).flat();
    await page.locator('#touch').evaluate((e) => { e.style.display = 'inline'; });                 // no browser here says that it has a touch screen
    await page.locator('#typing').focus();
    await page.keyboard.type('Ab', { delay: 300 });
    await expect.poll(async () => { const now = field((await canvas(page)).rgba), old = field(empty); return now.filter((v, i) => v !== old[i]).length; }).toBeGreaterThan(20);
  });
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
