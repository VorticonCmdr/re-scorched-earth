import type { GameFile } from './messages';

const EXE = 'SCORCH.EXE';
const EXE_SHA256 = '05e4a11643ec7055b1c811531a73c5b4f5c67c463612f3e4910e557301c3179f';

/** The files that lie beside the page, or null if it has none. */
export async function servedFiles(): Promise<GameFile[] | null> {
  const list = await fetch('./game/index.json').catch(() => null);
  if (!list?.ok || !list.headers.get('Content-Type')?.includes('json')) return null;
  const entries = await list.json() as { name: string }[];
  if (!entries.some((f) => f.name.toUpperCase() === EXE)) return null;
  return Promise.all(entries.map(async ({ name }) => {
    const r = await fetch(`./game/${encodeURIComponent(name)}`);
    if (!r.ok) throw new Error(`${name} could not be loaded (${r.status})`);
    return { name, data: new Uint8Array(await r.arrayBuffer()) };
  }));
}

export const chosenFiles = (files: Iterable<File>): Promise<GameFile[]> =>
  Promise.all([...files].map(async (f) => ({ name: f.name, data: new Uint8Array(await f.arrayBuffer()) })));

/** Why these files cannot be played, or null. */
export async function problem(files: GameFile[]): Promise<string | null> {
  const exe = files.find((f) => f.name.toUpperCase() === EXE);
  if (!exe) return `${EXE} is not among these files.`;
  const hash = new Uint8Array(await crypto.subtle.digest('SHA-256', exe.data));
  if ([...hash].map((b) => b.toString(16).padStart(2, '0')).join('') !== EXE_SHA256) {
    return `This ${EXE} is another version. Only the original file of version 1.5 (415,456 bytes, June 1995) works.`;
  }
  return null;
}
