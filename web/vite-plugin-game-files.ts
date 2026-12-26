import { createReadStream, copyFileSync, existsSync, mkdirSync, readdirSync, statSync, writeFileSync } from 'node:fs';
import type { ServerResponse } from 'node:http';
import { join } from 'node:path';
import type { Plugin } from 'vite';

/** What `game/index.json` holds: HTTP cannot list a folder, and the game searches for `*.mtn`. */
export interface GameFileEntry { name: string; size: number; date: string }

/** Serves the folder with the original files as it is, and copies it byte for byte when building. */
export function gameFiles(folder: string, bundle: boolean): Plugin {
  const list = (): GameFileEntry[] => !existsSync(folder) ? [] : readdirSync(folder)
    .filter((n) => !n.startsWith('.') && statSync(join(folder, n)).isFile()).sort()
    .map((name) => { const s = statSync(join(folder, name)); return { name, size: s.size, date: s.mtime.toISOString() }; });
  let outDir = 'dist';
  const answer = (url: string | undefined, res: ServerResponse, next: () => void) => {
    const path = decodeURIComponent(new URL(url ?? '/', 'http://x').pathname);
    if (!path.startsWith('/game/')) return next();
    const name = path.slice('/game/'.length);
    if (name === 'index.json') {
      res.setHeader('Content-Type', 'application/json');
      res.end(JSON.stringify(list()));
    } else if (list().some((f) => f.name === name)) {       // only names from the folder, never a path
      res.setHeader('Content-Type', 'application/octet-stream');
      createReadStream(join(folder, name)).pipe(res);
    } else { res.statusCode = 404; res.end(); }
  };
  return {
    name: 'scorch-game-files',
    configResolved(c) { outDir = c.build.outDir; },
    configureServer(s) { s.middlewares.use((q, r, next) => { answer(q.url, r, next); }); },
    closeBundle() {
      if (!bundle) return;
      const out = join(outDir, 'game');
      mkdirSync(out, { recursive: true });
      for (const f of list()) copyFileSync(join(folder, f.name), join(out, f.name));
      writeFileSync(join(out, 'index.json'), JSON.stringify(list()));
    },
  };
}
