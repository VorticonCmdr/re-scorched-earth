// Lets the original calculate (if that has not been done), then compares. Needs ../game and the Python packages of README.md.
import { execFileSync } from 'node:child_process';
import { existsSync } from 'node:fs';
const run = (cmd, ...args) => execFileSync(cmd, args, { stdio: 'inherit', cwd: new URL('..', import.meta.url) });
if (process.argv.includes('--new') || !existsSync(new URL('../target/vectors/flights.txt', import.meta.url))) {
  run('target/venv/bin/python', '../tools/oracle_vectors.py', 'target/vectors');
  run('target/venv/bin/python', '../tools/oracle_scenes.py', 'target/vectors');
}
const cli = (...args) => run('cargo', 'run', '-q', '--release', '-p', 'scorch-cli', '--', ...args);
cli('vectors', 'target/vectors');
cli('pictures', 'target/vectors', '../game');
cli('scenes', 'target/vectors', '../game');
