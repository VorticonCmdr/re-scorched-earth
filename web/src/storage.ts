import type { GameFile } from './messages';

/** Files that the game has written: settings, prices, saved games, screenshots. They stay in this browser. */
const NAME = 'scorch', FILES = 'files';

const result = <T>(r: IDBRequest<T>) => new Promise<T>((done, failed) => {
  r.onsuccess = () => { done(r.result); };
  r.onerror = () => { failed(r.error ?? new Error('IndexedDB')); };
});

let database: Promise<IDBDatabase> | undefined;
const open = () => database ??= (() => {
  const r = indexedDB.open(NAME, 1);
  r.onupgradeneeded = () => { r.result.createObjectStore(FILES, { keyPath: 'name' }); };
  return result(r);
})();

const files = async (mode: IDBTransactionMode) => (await open()).transaction(FILES, mode).objectStore(FILES);

export const savedFiles = async (): Promise<GameFile[]> => result((await files('readonly')).getAll() as IDBRequest<GameFile[]>);
export const saveFile = async (file: GameFile) => { await result((await files('readwrite')).put(file)); };
export const deleteFile = async (name: string) => { await result((await files('readwrite')).delete(name)); };
/** Back to the state of the original files. */
export const deleteAll = async () => { await result((await files('readwrite')).clear()); };
