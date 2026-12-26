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

## Tests of phase 0

| | |
|---|---|
| Browser: the worker blocks, keys and files still work | `SECONDS=180 npm run test:spike`. If Firefox does not start: `FFHOME=<an empty folder>` |
| Original program without DOSBox | `target/venv/bin/python ../tools/oracle_round.py 1 1111 round.png` |
| The oracle's video model equals the game's own drawing code | `target/venv/bin/python ../tools/oracle_video.py` |
| Port equals the original | see `PORTING.md`, section 8 |
| Clock against DOSBox | `../tools/oracle_clock.py dosbox a.json 5`, then `oracle b.json 5`, with DOSBox at 26,800 cycles and the game on drive E: |
