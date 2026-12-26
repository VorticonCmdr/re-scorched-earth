import init, { GameFiles, run } from '../target/pkg/scorch_web.js';
import wasmUrl from '../target/pkg/scorch_web_bg.wasm?url';
import type { StartMessage, WorkerMessage } from './messages';
import { WorkerSide } from './shared';

const report = (error: string) => { postMessage({ error } satisfies WorkerMessage); };
let panic = '';
Object.assign(globalThis, { scorchPanic: (text: string) => { panic = text; } });

/** `Host` in scorch-core. */
class WorkerHost {
  constructor(private readonly side: WorkerSide) {}
  waitUs(us: number) { this.side.wait(us / 1000); }
  present(width: number, height: number, pixels: Uint8Array, palette: Uint8Array) { this.side.present(width, height, pixels, palette); }
  pollInput() { return this.side.poll(); }
}

onmessage = async (e: MessageEvent<StartMessage>) => {
  try {
    await init({ module_or_path: wasmUrl });
    const files = new GameFiles();
    for (const f of e.data.files) files.add(f.name, f.data);
    report(run(files, new WorkerHost(new WorkerSide(e.data.buffer))));    // returns only if there is an error
  } catch (x) {
    report(panic || String(x));
  }
};
