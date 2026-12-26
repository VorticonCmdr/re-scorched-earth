import { chosenFiles, problem, servedFiles } from './files';
import { sendKeys } from './keyboard';
import type { GameFile, StartMessage, WorkerMessage } from './messages';
import { sendGamepad, sendPointer } from './pointer';
import { createBuffer, PageSide } from './shared';
import { startSound } from './sound';
import { deleteFile, savedFiles, saveFile } from './storage';
import { showPictures } from './video';

function element<T extends HTMLElement>(id: string, type: new () => T): T {
  const e = document.getElementById(id);
  if (!(e instanceof type)) throw new Error(`#${id} is missing`);
  return e;
}
const start = element('start', HTMLElement), status = element('status', HTMLElement), choose = element('choose', HTMLElement);
const play = element('play', HTMLButtonElement), screen = element('screen', HTMLCanvasElement);
let files: GameFile[] = [];

function fail(text: string) {
  status.textContent = text;
  start.hidden = false; screen.hidden = true; play.hidden = true;
}

async function offer(found: GameFile[]) {
  const wrong = await problem(found);
  if (wrong) { choose.hidden = false; fail(wrong); return; }
  files = await withSaved(found);
  status.textContent = 'Ready.';
  choose.hidden = true; play.hidden = false; play.focus();
}

/** From the address: ?args=mayhem+320x200, ?seed=5, and the variables that the game reads from the environment. */
function options(): Pick<StartMessage, 'args' | 'environment' | 'seed'> {
  const q = new URLSearchParams(location.search), seed = q.get('seed');
  const environment = ['ASGARD', 'FIREWALL_FATAL'].flatMap((n) => q.has(n) ? [`${n}=${q.get(n) ?? ''}`] : []);
  return { args: q.get('args')?.split(' ').filter(Boolean) ?? [], environment, ...(seed && { seed: Number(seed) & 0xffff }) };
}

/** What the player has saved goes over the original files. */
async function withSaved(found: GameFile[]): Promise<GameFile[]> {
  const saved = await savedFiles().catch(() => []);
  const names = new Set(saved.map((f) => f.name));
  return [...found.filter((f) => !names.has(f.name.toUpperCase())), ...saved];
}

play.addEventListener('click', () => {
  const buffer = createBuffer(), side = new PageSide(buffer);
  const worker = new Worker(new URL('./worker.ts', import.meta.url), { type: 'module' });
  const sound = startSound(buffer, 0.2).catch((e: unknown) => { console.warn('no sound:', e); return null; });
  const visible = () => { side.pause(document.hidden); void sound.then((s) => s?.pause(document.hidden)); };
  document.addEventListener('visibilitychange', visible);
  const end = () => { worker.terminate(); void sound.then((s) => s?.stop()); };
  let last: Promise<unknown> = Promise.resolve();
  const change = (work: () => Promise<void>) => { last = last.then(work).catch((e: unknown) => { console.error('The file was not saved:', e); }); };
  worker.onmessage = (e: MessageEvent<WorkerMessage>) => {
    const m = e.data;
    switch (m.kind) {
      case 'store': change(() => saveFile(m.file)); break;
      case 'delete': change(() => deleteFile(m.name)); break;
      case 'exit': end(); break;                                   // its last words stay on the screen
      case 'error': end(); fail(`The game has stopped: ${m.text}`); break;
    }
  };
  worker.onerror = (e) => { end(); fail(`The game could not start: ${e.message}`); };
  worker.postMessage({ buffer, files, ...options() } satisfies StartMessage);
  start.hidden = true; screen.hidden = false; screen.focus();
  sendKeys(screen, side);
  sendPointer(screen, side);
  sendGamepad(side);
  showPictures(screen, side);
});

for (const id of ['files', 'folder']) {
  const input = element(id, HTMLInputElement);
  input.addEventListener('change', () => { void chosenFiles(input.files ?? []).then(offer); });
}
addEventListener('dragover', (e) => { e.preventDefault(); });
addEventListener('drop', (e) => { e.preventDefault(); if (e.dataTransfer?.files.length) void chosenFiles(e.dataTransfer.files).then(offer); });

/** Hosts that cannot send the two headers get them from a service worker, after one reload. */
async function isolate(): Promise<boolean> {
  if (crossOriginIsolated) return true;
  if (!('serviceWorker' in navigator) || sessionStorage.getItem('isolating')) return false;
  await navigator.serviceWorker.register('./sw.js');
  await navigator.serviceWorker.ready;
  sessionStorage.setItem('isolating', '1');
  location.reload();
  return new Promise(() => { /* the page goes away */ });
}

try {
  if (await isolate()) {
    const served = await servedFiles();
    if (served) await offer(served);
    else { status.textContent = ''; choose.hidden = false; }
  } else fail('This browser or host does not allow shared memory (cross-origin isolation), which the game needs.');
} catch (e) { fail(String(e)); }
