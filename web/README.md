# Scorched Earth in the browser

Scorched Earth 1.5 (Wendell Hicken, 1995), ported function by function from the DOS program to Rust and WebAssembly. The page reads the
original files as they are; nothing from the game is stored in this folder. Online: https://vorticoncmdr.github.io/re-scorched-earth/
Plan and results: `../port-plan.md`. Rules for the code and what is proven: `PORTING.md`.

## Tools

```
npm install                                  # Vite, TypeScript, Playwright
npx playwright install chromium firefox webkit
python3 -m venv target/venv
target/venv/bin/pip install unicorn mpmath numpy
cargo install --root target/tools wasm-bindgen-cli@0.2.131 --locked
```

`clang` is needed too (part of Xcode's command line tools). Python and Playwright are only for the tests.

## Use

```
npm run dev          # http://localhost:5173, builds the WASM again when a Rust file changes
npm run build        # to dist/, with the files of ../game; SCORCH_BUNDLE_GAME=0 leaves them out
npm run preview      # serves dist/
npm run lan          # serves dist/ to the local network on https://<address>:8443; each device warns once about the certificate
npm run deploy       # builds dist/ and puts it on the branch gh-pages, from which GitHub Pages serves it
```

The game's files are read from `../game` and never changed. Without them the page asks for them.
They are not in the repository, so the page is built on your computer and not by GitHub. GitHub Pages cannot send the headers that shared
memory needs; `public/sw.js` adds them, after one reload.

- **F1** opens the System Menu (also Alt-S, where the browser allows it). **A right click** in the game explains things.
- Settings, prices, saved games and screenshots stay in the browser. "Saved files" on the first page gives them out, takes files from DOS and
  deletes them. They have the same form as in DOS.
- **Options in the address:** `?args=mayhem+320x200` (words after `SCORCH` in DOS), `?seed=5` (the same random numbers each time),
  `?ASGARD=ragnarok` and `?FIREWALL_FATAL=1` (debugging, as `SET` in DOS).

## Differences from DOS

Everything else is meant to be the same, faults included (`../docs/15-bugs.md`).

**On purpose**
- The speed is that of a 486DX2-66 on every computer. There is no choice of other machines.
- The arrow follows the pointer of the system. "Give the mouse to the game" brings back the movement of DOS; then Escape goes to the browser first.
- A hidden page stops the game.
- On a screen with about 60 pictures in a second the game's clock moves by up to 1% so that no picture is skipped.
- Touch: a tap is a left click, and there are buttons for the most important keys and a field to type in.
- The text screens use a font of your system, since the font of the graphics card is not among the game's files.
- The mouse is never reported as PS/2; the game would switch to its slow way of reading the keyboard (bug 16).
- "Out of memory" cannot happen.
- Scanned mountains are listed by name. In DOS the order on the disk decided which number belongs to which mountain.

**Where the original reads memory that has nothing to do with the matter**
- Shooter, and the types that use it, may choose another enemy than in DOS (bug 39). If it would think forever (bug 40), it shoots.
- With wrap-around walls a few pixels at the left edge can have another colour, when a tank burns at the right edge or a blast crosses it.
- Without computer players left, Simultaneous mode simply goes on (bug 41).
- Chooser does nothing after a shot where the original can crash (bug 42).
- A `%` in a name shows as `%`. DOS takes it for a format.

**Keys that browsers keep**
- Ctrl-W, Ctrl-T, Ctrl-N and keys with Cmd stay with the browser. Everything they do in the game is in a menu too.
- Escape leaves fullscreen in Firefox and Safari.
- Keys count by their place, as on a US keyboard. "Letters as on my keyboard" changes that for letters.

## Tests

| | |
|---|---|
| `npm test` | Rust tests, and "no game data": needs `../game` and `npm run build` |
| `npm run test:e2e` | The page in Chromium, Firefox and WebKit. If Firefox does not start: `FFHOME=<an empty folder>` |
| `npm run test:oracle` | The port against the original program. `node scripts/oracle.mjs --new` lets the original calculate again |

More tools, all run from this folder:

| | |
|---|---|
| A whole round against the original, with any settings and graphics mode | `target/venv/bin/python ../tools/oracle_replay.py 1 1735 0 640x480 SKY=Storm` |
| The program without a browser, with a script of keys and pictures | `cargo run --release -p scorch-cli -- play ../game <folder> 5 '4000 key 1f; +2000 shot name; +1 end'` |
| The oracle's video model against the game's own drawing code | `target/venv/bin/python ../tools/oracle_video.py` |
| The clock against DOSBox | `../tools/oracle_clock.py dosbox a.json 5`, then `oracle b.json 5`, with DOSBox at 26,800 cycles and the game on drive E: |
| The worker blocks, keys and files still work | `SECONDS=180 npm run test:spike` |
