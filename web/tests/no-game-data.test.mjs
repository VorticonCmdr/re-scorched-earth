// port-plan.md 11.5: nothing of the game may be in the repository or in the built page, except dist/game itself.
// Needs ../game and a build (npm run build).
import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import { createHash } from 'node:crypto';
import { existsSync, readdirSync, readFileSync } from 'node:fs';
import { join } from 'node:path';
import { fileURLToPath } from 'node:url';
import test from 'node:test';

const web = fileURLToPath(new URL('..', import.meta.url)), game = join(web, '../game');
const RUN = 16;
const DGROUP = 0x6a00 + 0x4f380;

/** The numbers 1.0 and 2.0 next to each other: the compiler makes that too. */
const ONE_TWO = Buffer.from(new Float64Array([1, 2]).buffer).toString('latin1');
/** Every run of 16 bytes in the game's data, without trivial ones: fewer than 4 different bytes. */
function runs() {
  const set = new Set();
  const add = (b) => { for (let i = 0; i + RUN <= b.length; i++) { const s = b.subarray(i, i + RUN); if (new Set(s).size >= 4) set.add(s.toString('latin1')); } };
  for (const n of readdirSync(game)) {
    if (n === 'SCORCH.EXE') add(readFileSync(join(game, n)).subarray(DGROUP));
    else if (/\.mtn$|^talk.*\.cfg$/i.test(n)) add(readFileSync(join(game, n)));
  }
  return set;
}
/** Words that both have without copying: the title, a technical term, and names of C variables (cfg_talk_probability). */
const names = (file, s) => file.endsWith('exe/addresses.rs') ? s.replace(/pub const \w+/g, '#') : s.replace(/Scorched Earth|floating point|\bCFG_\w+|\b[A-Z]+_[A-Z_]+(?=[ :,.])/g, '#');
function found(set, file) {
  const s = names(file, readFileSync(file).toString('latin1')).replaceAll(ONE_TWO, '#');
  const hits = [];
  for (let i = 0; i + RUN <= s.length; i++) if (set.has(s.slice(i, i + RUN))) { hits.push(`${file} at ${i}: ${JSON.stringify(s.slice(i, i + RUN))}`); i += RUN; }
  return hits;
}
const files = (dir) => readdirSync(dir, { recursive: true, withFileTypes: true }).filter((e) => e.isFile()).map((e) => join(e.parentPath, e.name));

test('no game data in the repository and the build', () => {
  const set = runs();
  assert.ok(set.size > 100000);
  assert.ok(found(set, join(game, 'TALK1.CFG')).length > 0, 'the search itself must find something');
  const repo = execFileSync('git', ['ls-files', '-co', '--exclude-standard', '.'], { cwd: web, encoding: 'utf8' }).trim().split('\n').map((f) => join(web, f)).filter(existsSync);
  const built = files(join(web, 'dist')).filter((f) => !f.startsWith(join(web, 'dist/game/')));
  assert.ok(built.some((f) => f.endsWith('.wasm')));
  assert.deepEqual([...repo, ...built].flatMap((f) => found(set, f)), []);
});

test('dist/game has the original files, byte for byte', () => {
  const hash = (f) => createHash('sha256').update(readFileSync(f)).digest('hex');
  const names = readdirSync(game).filter((n) => !n.startsWith('.'));
  for (const n of names) assert.equal(hash(join(web, 'dist/game', n)), hash(join(game, n)), n);
  assert.deepEqual(readdirSync(join(web, 'dist/game')).filter((n) => n !== 'index.json').sort(), names.sort());
});
