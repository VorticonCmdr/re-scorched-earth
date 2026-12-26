import { chosenFiles, problem, servedFiles } from './files';
import { sendKeys, sendTouchKeys } from './keyboard';
import type { GameFile, StartMessage, WorkerMessage } from './messages';
import { sendGamepad, sendPointer } from './pointer';
import { createBuffer, PageSide } from './shared';
import { startSound } from './sound';
import { deleteFile, savedFiles, saveFile } from './storage';
import { showPictures } from './video';
import workerUrl from './worker.ts?worker&url';

function element<T extends HTMLElement>(id: string, type: new () => T): T {
  const e = document.getElementById(id);
  if (!(e instanceof type)) throw new Error(`#${id} is missing`);
  return e;
}
const start = element('start', HTMLElement), status = element('status', HTMLElement), choose = element('choose', HTMLElement);
const ready = element('ready', HTMLFormElement), copy = element('copy', HTMLButtonElement), saved = element('saved', HTMLUListElement);
const mode = element('mode', HTMLSelectElement), letters = element('letters', HTMLInputElement), capture = element('capture', HTMLInputElement);
const game = element('game', HTMLElement), screen = element('screen', HTMLCanvasElement), again = element('again', HTMLButtonElement);
const volume = element('volume', HTMLInputElement), full = element('full', HTMLButtonElement);
let original: GameFile[] = [];
/** Changes of saved files, one after the other. */
let changes: Promise<unknown> = Promise.resolve();
const change = (work: () => Promise<void>) => { changes = changes.then(work).catch((e: unknown) => { console.error('The file was not saved:', e); }); };

/** What the page remembers of its own options. */
const remembered = { volume, letters, capture, mode };
for (const [name, field] of Object.entries(remembered)) {
  const value = localStorage.getItem(`scorch.${name}`), box = field instanceof HTMLInputElement && field.type === 'checkbox' ? field : null;
  if (name === 'volume') field.value = value ?? '0.2';
  else if (box) box.checked = value === 'true';
  else if (value) field.value = value;
  field.addEventListener('change', () => { localStorage.setItem(`scorch.${name}`, box ? String(box.checked) : field.value); });
}

function showStart() { start.hidden = false; game.hidden = true; }

function fail(text: string, details?: string) {
  status.textContent = text;
  copy.hidden = details === undefined;
  copy.onclick = () => { void navigator.clipboard.writeText(`${details ?? ''}\n${location.href}\n${navigator.userAgent}`); };
  if (document.fullscreenElement) void document.exitFullscreen();
  showStart();
}

async function offer(found: GameFile[]) {
  const wrong = await problem(found);
  if (wrong) { choose.hidden = false; ready.hidden = true; fail(wrong); return; }
  original = found;
  status.textContent = 'Ready.';
  choose.hidden = true; ready.hidden = false;
  const papers = found.filter((f) => ['README', 'SCORCH.DOC', 'ORDER.FRM'].includes(f.name.toUpperCase()));
  element('papers', HTMLElement).replaceChildren(...papers.flatMap((f) => [download(f, 'text/plain'), ' ']));
  await listSaved();
  element('play', HTMLButtonElement).focus();
}

function download(f: GameFile, type = 'application/octet-stream') {
  const a = document.createElement('a');
  a.textContent = f.name; a.download = f.name; a.href = URL.createObjectURL(new Blob([f.data], { type }));
  return a;
}

async function listSaved() {
  const files = await savedFiles().catch(() => []);
  saved.replaceChildren(...files.map((f) => {
    const li = document.createElement('li'), remove = document.createElement('button');
    remove.type = 'button'; remove.textContent = 'Delete'; remove.setAttribute('aria-label', `Delete ${f.name}`);
    remove.addEventListener('click', () => { change(() => deleteFile(f.name)); void changes.then(listSaved); });
    li.append(download(f), ` ${f.data.length} bytes `, remove);
    return li;
  }));
}

element('import', HTMLInputElement).addEventListener('change', (e) => {
  const input = e.target as HTMLInputElement;
  void chosenFiles(input.files ?? []).then((files) => {
    for (const f of files) change(() => saveFile({ ...f, name: f.name.toUpperCase() }));
    input.value = '';
    return changes.then(listSaved);
  });
});

/** From the address: ?args=mayhem+320x200, ?seed=5, and the variables that the game reads from the environment. */
function options(): Pick<StartMessage, 'args' | 'environment' | 'seed'> {
  const q = new URLSearchParams(location.search), seed = q.get('seed');
  const environment = ['ASGARD', 'FIREWALL_FATAL'].flatMap((n) => q.has(n) ? [`${n}=${q.get(n) ?? ''}`] : []);
  const args = [...(mode.value ? [mode.value] : []), ...q.get('args')?.split(' ').filter(Boolean) ?? []];
  return { args, environment, ...(seed && { seed: Number(seed) & 0xffff }) };
}

/** What the player has saved goes over the original files. */
async function withSaved(found: GameFile[]): Promise<GameFile[]> {
  await changes;
  const files = await savedFiles().catch(() => []);
  const names = new Set(files.map((f) => f.name));
  return [...found.filter((f) => !names.has(f.name.toUpperCase())), ...files];
}

function play() {
  const buffer = createBuffer(), side = new PageSide(buffer), over = new AbortController(), { signal } = over;
  // A new address each time: Safari takes the headers of a script from the server's answer "not modified", which often has none, and
  // then does not start the worker.
  const worker = new Worker(`${workerUrl}${workerUrl.includes('?') ? '&' : '?'}start=${Date.now()}`, { type: 'module' });
  // both must be asked for in the click itself
  const sound = startSound(buffer, Number(volume.value)).catch((e: unknown) => { console.warn('no sound:', e); return null; });
  volume.addEventListener('input', () => { void sound.then((s) => s?.setVolume(Number(volume.value))); }, { signal });
  const visible = () => { side.pause(document.hidden); void sound.then((s) => s?.pause(document.hidden)); };
  document.addEventListener('visibilitychange', visible, { signal });
  const end = () => { worker.terminate(); void sound.then((s) => s?.stop()); };
  worker.onmessage = (e: MessageEvent<WorkerMessage>) => {
    const m = e.data;
    switch (m.kind) {
      case 'store': change(() => saveFile(m.file)); break;
      case 'delete': change(() => deleteFile(m.name)); break;
      case 'exit':                                                 // its last words stay on the screen
        end();
        again.hidden = false; again.focus();
        again.onclick = () => { over.abort(); void listSaved(); showStart(); };
        break;
      case 'error': end(); over.abort(); fail(`The game has stopped: ${m.text}`, m.text); break;
    }
  };
  worker.onerror = (e) => { end(); over.abort(); fail(`The game could not start: ${e.message}`, e.message); };
  void withSaved(original).then((files) => { worker.postMessage({ buffer, files, ...options() } satisfies StartMessage); });
  start.hidden = true; game.hidden = false; again.hidden = true; copy.hidden = true; status.textContent = 'Ready.';
  delete screen.dataset.frames;
  delete screen.dataset.time;
  screen.focus();
  sendKeys(screen, side, letters.checked, signal);
  sendTouchKeys(document.querySelectorAll<HTMLElement>('[data-key]'), element('typing', HTMLInputElement), side, signal);
  sendPointer(screen, side, { capture: capture.checked, right: element('right', HTMLButtonElement) }, signal);
  sendGamepad(side, signal);
  showPictures(screen, side, element('words', HTMLElement), signal);
}
ready.addEventListener('submit', (e) => { e.preventDefault(); play(); });

full.hidden = !document.fullscreenEnabled;
full.addEventListener('click', () => {
  void (document.fullscreenElement ? document.exitFullscreen() : game.requestFullscreen()).then(() => {
    // so that Escape reaches the game, where the browser allows it
    const keyboard = (navigator as { keyboard?: { lock?: (keys: string[]) => Promise<void> } }).keyboard;
    if (document.fullscreenElement) void keyboard?.lock?.(['Escape', 'Tab']).catch(() => undefined);
  }).catch((e: unknown) => { console.warn('no fullscreen:', e); });
  screen.focus();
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
