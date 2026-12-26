import init, { GameFiles, run } from '../target/pkg/scorch_web.js';
import wasmUrl from '../target/pkg/scorch_web_bg.wasm?url';
import type { StartMessage, WorkerMessage } from './messages';
import { WorkerSide } from './shared';

const post = (m: WorkerMessage) => { postMessage(m); };
let panic = '';
Object.assign(globalThis, { scorchPanic: (text: string) => { panic = text; } });
class Ended extends Error {}

/** `Host` in scorch-core. Times are milliseconds. */
class WorkerHost {
  constructor(private readonly side: WorkerSide) {}
  sync(time: number) { this.side.sync(time); }
  present(width: number, height: number, pixels: Uint8Array, palette: Uint8Array) { this.side.present(width, height, pixels, palette); }
  presentText(cells: Uint8Array) { this.side.present(80, 25, cells, new Uint8Array(768)); }
  pollInput() { return this.side.poll(); }
  speaker(time: number, divisor: number) { this.side.tone(time, divisor); }
  store(name: string, data: Uint8Array) { post({ kind: 'store', file: { name, data: data.slice() } }); }
  remove(name: string) { post({ kind: 'delete', name }); }
  startTime() { return Math.floor(Date.now() / 1000) - new Date().getTimezoneOffset() * 60; }
  exit(code: number) { post({ kind: 'exit', code }); throw new Ended(); }
}

onmessage = async (e: MessageEvent<StartMessage>) => {
  try {
    await init({ module_or_path: wasmUrl });
    const files = new GameFiles();
    for (const f of e.data.files) files.add(f.name, f.data);
    // returns only if there is an error
    post({ kind: 'error', text: run(files, new WorkerHost(new WorkerSide(e.data.buffer)), e.data.args, e.data.environment, e.data.seed) });
  } catch (x) {
    if (!(x instanceof Ended)) post({ kind: 'error', text: panic || String(x) });
  }
};
