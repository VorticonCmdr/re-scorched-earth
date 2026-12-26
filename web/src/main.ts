import { chosenFiles, problem, servedFiles } from './files';
import { sendKeys } from './keyboard';
import type { GameFile, StartMessage, WorkerMessage } from './messages';
import { createBuffer, PageSide } from './shared';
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
  files = found;
  status.textContent = 'Ready.';
  choose.hidden = true; play.hidden = false; play.focus();
}

play.addEventListener('click', () => {
  const buffer = createBuffer(), side = new PageSide(buffer);
  const worker = new Worker(new URL('./worker.ts', import.meta.url), { type: 'module' });
  worker.onmessage = (e: MessageEvent<WorkerMessage>) => { worker.terminate(); fail(`The game has stopped: ${e.data.error}`); };
  worker.onerror = (e) => { fail(`The game could not start: ${e.message}`); };
  worker.postMessage({ buffer, files } satisfies StartMessage);
  start.hidden = true; screen.hidden = false; screen.focus();
  sendKeys(screen, side);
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
