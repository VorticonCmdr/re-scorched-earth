// Puts dist/ on the branch gh-pages of origin, from which GitHub Pages serves it. The game's files are not in the repository, so the
// page is built here and not by GitHub. The working folder and the current branch stay as they are.
import { execFileSync } from 'node:child_process';
import { existsSync, mkdtempSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { fileURLToPath } from 'node:url';

const dist = fileURLToPath(new URL('../dist', import.meta.url)), repo = fileURLToPath(new URL('../..', import.meta.url));
if (!existsSync(join(dist, 'index.html'))) throw new Error('dist/ is missing: npm run build');
if (!existsSync(join(dist, 'game/SCORCH.EXE'))) console.warn('Without the game\'s files: the page will ask for them.');
writeFileSync(join(dist, '.nojekyll'), '');                      // serve the files as they are

const folder = mkdtempSync(join(tmpdir(), 'scorch-deploy-'));
const env = { ...process.env, GIT_INDEX_FILE: join(folder, 'index') };
const git = (...args) => execFileSync('git', args, { cwd: repo, env, encoding: 'utf8' }).trim();
try {
  git(`--work-tree=${dist}`, 'add', '--all', '--force', '.');
  const tree = git('write-tree'), source = git('rev-parse', '--short', 'HEAD');
  const before = git('ls-remote', 'origin', 'refs/heads/gh-pages').split('\t')[0];
  if (before) git('fetch', '--quiet', 'origin', 'gh-pages');
  if (before && git('rev-parse', `${before}^{tree}`) === tree) console.log('Nothing has changed.');
  else {
    const commit = git('commit-tree', tree, ...(before ? ['-p', before] : []), '-m', `The page, built from ${source}`);
    git('push', '--quiet', 'origin', `${commit}:refs/heads/gh-pages`);
    console.log(`gh-pages is now ${commit.slice(0, 7)}, built from ${source}.`);
  }
} finally { rmSync(folder, { recursive: true }); }
