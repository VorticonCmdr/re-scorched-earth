# Scorched Earth in the browser

Work in progress: a port of the DOS program to Rust and WebAssembly. Plan: `../port-plan.md`. Rules: `PORTING.md`.

## Tools

```
npm install                                  # Vite, TypeScript, Playwright
npx playwright install chromium firefox webkit
python3 -m venv target/venv
target/venv/bin/pip install unicorn mpmath numpy
cargo install --root target/tools wasm-bindgen-cli@0.2.131 --locked
```

`clang` is needed too (part of Xcode's command line tools).

## Use

```
npm run dev          # http://localhost:5173, builds the WASM again when a Rust file changes
npm run build        # to dist/, with the files of ../game; SCORCH_BUNDLE_GAME=0 leaves them out
npm run preview      # serves dist/
```

The game's files are read from `../game` and never changed. Without them the page asks for them.
Options in the address: `?args=mayhem+320x200`, `?seed=5`, `?ASGARD=ragnarok`, `?FIREWALL_FATAL=1`.
Now the page shows a test picture: font, icons and mountains (arrow keys).

## Tests

| | |
|---|---|
| `npm test` | Rust tests, and "no game data": needs `../game` and `npm run build` |
| `npm run test:e2e` | The page in Chromium, Firefox and WebKit. If Firefox does not start: `FFHOME=<an empty folder>` |
| `npm run test:oracle` | The port against the original program. `node scripts/oracle.mjs --new` lets the original calculate again |

## Tests of phase 0

| | |
|---|---|
| Browser: the worker blocks, keys and files still work | `SECONDS=180 npm run test:spike`. If Firefox does not start: `FFHOME=<an empty folder>` |
| Original program without DOSBox | `target/venv/bin/python ../tools/oracle_round.py 1 1111 round.png` |
| The oracle's video model equals the game's own drawing code | `target/venv/bin/python ../tools/oracle_video.py` |
| Clock against DOSBox | `../tools/oracle_clock.py dosbox a.json 5`, then `oracle b.json 5`, with DOSBox at 26,800 cycles and the game on drive E: |
