import { fileURLToPath } from 'node:url';
import { defineConfig, type Plugin } from 'vite';
import { buildWasm } from './scripts/wasm.mjs';
import { gameFiles } from './vite-plugin-game-files.ts';

const root = fileURLToPath(new URL('.', import.meta.url));
// SharedArrayBuffer needs both
const headers = { 'Cross-Origin-Opener-Policy': 'same-origin', 'Cross-Origin-Embedder-Policy': 'require-corp' };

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
  plugins: [wasm(), gameFiles(fileURLToPath(new URL('../game', import.meta.url)), process.env.SCORCH_BUNDLE_GAME !== '0')],
  server: { headers, fs: { allow: [root] } },
  preview: { headers },
  worker: { format: 'es' },
  build: { target: 'esnext', outDir: `${root}dist`, emptyOutDir: true },
});
