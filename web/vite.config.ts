import type { ServerResponse } from 'node:http';
import { fileURLToPath } from 'node:url';
import { defineConfig, type Plugin } from 'vite';
import { buildWasm } from './scripts/wasm.mjs';
import { gameFiles } from './vite-plugin-game-files.ts';

const root = fileURLToPath(new URL('.', import.meta.url));
/** The two headers that SharedArrayBuffer needs, also on the answer "not modified", where the settings of Vite leave them out. */
function isolation(): Plugin {
  const headers = (_: unknown, r: ServerResponse, next: () => void) => {
    r.setHeader('Cross-Origin-Opener-Policy', 'same-origin');
    r.setHeader('Cross-Origin-Embedder-Policy', 'require-corp');
    next();
  };
  return {
    name: 'scorch-isolation',
    configureServer(s) { s.middlewares.use(headers); },
    configurePreviewServer(s) { s.middlewares.use(headers); },
  };
}

/** Builds the WASM before the page needs it, and again when a Rust file changes. */
function wasm(): Plugin {
  return {
    name: 'scorch-wasm',
    buildStart() { if (this.meta.watchMode) return; buildWasm(); },
    configureServer(s) {
      buildWasm({ debug: false });
      s.watcher.add(`${root}crates`);
      s.watcher.on('change', (file) => {
        if (!file.startsWith(`${root}crates`) || !file.endsWith('.rs')) return;
        try { buildWasm(); s.ws.send({ type: 'full-reload' }); } catch (e) { s.config.logger.error(String(e)); }
      });
    },
  };
}

export default defineConfig({
  root,
  base: './',
  plugins: [isolation(), wasm(), gameFiles(fileURLToPath(new URL('../game', import.meta.url)), process.env.SCORCH_BUNDLE_GAME !== '0')],
  server: { fs: { allow: [root] } },
  worker: { format: 'es' },
  build: { target: 'esnext', outDir: `${root}dist`, emptyOutDir: true },
});
