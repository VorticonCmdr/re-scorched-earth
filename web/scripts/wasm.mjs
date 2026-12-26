// Builds the WASM: cargo, then wasm-bindgen. `node scripts/wasm.mjs [--debug]`
import { execFileSync } from 'node:child_process';
import { existsSync, readFileSync } from 'node:fs';
import { homedir } from 'node:os';
import { fileURLToPath } from 'node:url';

const root = fileURLToPath(new URL('..', import.meta.url));
/** Messages of the libraries name their source files; the home folder does not belong on a public page. */
const env = { ...process.env, RUSTFLAGS: `${process.env.RUSTFLAGS ?? ''} --remap-path-prefix=${homedir()}=~`.trim() };
const run = (cmd, args) => execFileSync(cmd, args, { cwd: root, stdio: 'inherit', env });

export function buildWasm({ debug = false } = {}) {
  const local = `${root}target/tools/bin/wasm-bindgen`;
  const tool = existsSync(local) ? local : 'wasm-bindgen';
  const want = /name = "wasm-bindgen"\nversion = "([^"]+)"/.exec(readFileSync(`${root}Cargo.lock`, 'utf8'))?.[1];
  let have = 'nothing';
  try { have = execFileSync(tool, ['--version'], { encoding: 'utf8' }).trim().split(' ').pop(); } catch { /* not installed */ }
  if (have !== want) {
    throw new Error(`wasm-bindgen ${want} is needed, found ${have}: cargo install --root target/tools wasm-bindgen-cli@${want} --locked`);
  }
  run('cargo', ['build', '-q', '-p', 'scorch-web', '--target', 'wasm32-unknown-unknown', ...(debug ? [] : ['--release'])]);
  run(tool, ['--target', 'web', '--out-dir', 'target/pkg', ...(debug ? ['--keep-debug'] : ['--remove-name-section', '--remove-producers-section']),
    `target/wasm32-unknown-unknown/${debug ? 'debug' : 'release'}/scorch_web.wasm`]);
}

if (process.argv[1] === fileURLToPath(import.meta.url)) buildWasm({ debug: process.argv.includes('--debug') });
