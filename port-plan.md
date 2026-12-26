# Port plan: Scorched Earth 1.5 in the browser (Rust/WASM, npm + Vite)

Status: plan only, nothing is ported yet. Written 2026-12-26.

## 1. Goal and rules

**Goal:** the complete DOS game runs in a browser and behaves like `game/SCORCH.EXE`. Rust holds all game
logic, compiled to WebAssembly. npm and Vite build and serve it.

| Rule | What it means here |
|---|---|
| Original files only | The page loads the unmodified `SCORCH.EXE`, `*.MTN` and `TALK*.CFG` at run time. Font, icons, tank shapes, item table, names and messages are read out of the EXE **in the browser, at every start**. |
| Nothing pre-extracted | No game data in the repo, in the WASM file or in the JS bundle. The repo may hold *addresses* ("the font starts at DGROUP:70e4"), never the *content*. A test enforces this (section 11). |
| Complete port | All 861 game functions, all 9 graphics modes, all play modes, menus, computer players, saved games, command-line words, PC speaker, mouse, joystick. |
| Strict Rust | Safe, strongly typed Rust that lets the compiler find mistakes, not C written in Rust syntax (section 5.1). Where style and faithful behaviour conflict, behaviour wins. |
| Faithful by default | The bugs in `docs/15-bugs.md` stay. Fixes or comfort features may come later as options that are off by default. |

**Not a goal:** emulating a PC. The game is translated to Rust; x86 code from the EXE is never executed in
the browser. (The test tools do execute it, see section 11.)

**Starting point:** `src/` is byte-exact C/C++/asm, and every game global has a proven address and owner.
So this is a translation job with a reliable reference, not a reverse-engineering job.

## 2. The decisions that shape everything

| # | Decision | Reason | Rejected |
|---|---|---|---|
| D1 | The game runs in a **Web Worker** and may block there. | The original waits inside nested calls: `kb_poll_scan` can open the System Menu in the middle of a flying shot. About 20 modules poll keys or pointer. Blocking keeps the code structure 1:1. | Rewriting everything as a state machine or `async`: changes nearly every function and its order of effects. JSPI: Safari support is unclear. |
| D2 | Worker and page share one **SharedArrayBuffer** for input, picture and sound. The WASM memory itself is not shared. | A blocked worker receives no messages, so input must come through shared memory. Unshared WASM memory works with stable Rust, without threads or nightly flags. | `postMessage` for input (never arrives). `OffscreenCanvas` in the worker (its frames may not appear until the worker yields). |
| D3 | A **virtual clock** drives all timing. | Many effects have no pause at all; their speed was the speed of a 1995 PC. The physics step size is also *measured* from that speed. | Real time directly: animations finish in an instant, and no run is repeatable. |
| D4 | Floating point is calculated in **80-bit x87 format in software**, stored as `f64` where the C code stores a `double`. | WASM has only `f64`. The original keeps 80 bits between operations. The last bit decides about a pixel, a pixel decides about a hit. | Plain `f64`: simpler, but shots and computer players drift away from the original. |
| D5 | Video memory is emulated **with its real addressing**, not as a neat 2D array. | The screen *is* the game map, and code reads and writes outside the visible area. | A clipped `Vec<u8>` of width × height. |
| D6 | One Rust file per original module, same function names, same order. | Progress and review can be checked against `src/` one by one. | Redesign during the port. |

D1 and D2 need the page to be *cross-origin isolated* (two HTTP headers, section 9).

## 3. Architecture

```
 Page (main thread)                               Worker
┌───────────────────────────────┐            ┌──────────────────────────────┐
│ start screen, file loading    │ files once │ worker.ts                    │
│ keyboard, mouse, gamepad ─────┼─► SAB ─────┼─► host imports               │
│ canvas, every animation frame◄┼── SAB ◄────┼── finished frames            │
│ IndexedDB (saves, config) ◄───┼─ message ◄─┼── changed files              │
└───────────────┬───────────────┘            │  ┌────────────────────────┐  │
                │                            │  │ scorch-core (Rust/WASM)│  │
        AudioWorklet ◄── SAB ◄── speaker ────┼──┤ game + platform layer  │  │
        (square wave)            events      │  └────────────────────────┘  │
                                             └──────────────────────────────┘
```

### Folders

```
web/
  package.json  vite.config.ts  index.html  tsconfig.json
  vite-plugin-game-files.ts      serves the original files, unmodified
  src/
    main.ts        start screen, wiring, errors
    worker.ts      loads the WASM, runs the game
    shared.ts      layout of the shared buffer (one definition for all sides)
    video.ts       palette + pixels → canvas
    audio.ts  speaker.worklet.ts
    keyboard.ts  mouse.ts  gamepad.ts
    files.ts       fetch, file picker, checksum
    storage.ts     IndexedDB
  crates/
    scorch-core/   game and platform layer; no browser code, runs natively for tests
      src/exe/     MZ loader, address table, typed readers
      src/x87/     80-bit floating point
      src/platform/ vga, fastgraph, clock, timer, speaker, keyboard, mouse, joystick, dos files, crt
      src/game/    one file per module of ../src
    scorch-web/    thin wasm-bindgen layer
    scorch-cli/    native runner for tests: scripts in, frame hashes and state out
tools/             (exists) plus oracle.py and gen_addresses.py
```

The core talks to the outside through one trait. There is one implementation for the web, one for tests:

```rust
pub trait Host {
    fn now_us(&mut self) -> u64;                       // real time
    fn wait_us(&mut self, us: u64);                    // Atomics.wait on the web
    fn present(&mut self, frame: &Frame);              // pixels, palette, size
    fn poll_input(&mut self) -> Option<InputEvent>;
    fn input_state(&mut self) -> InputState;           // mouse, joystick
    fn speaker(&mut self, at_us: u64, tone: Option<u16>);  // divisor, or off
    fn file_changed(&mut self, name: &str, data: Option<&[u8]>);
}
```

## 4. Original files

### 4.1 How they reach the page

1. **Served (default).** A small Vite plugin serves the folder `../game` as it is. It also answers one request
   for the directory listing (name, size, date), because the game searches for `*.mtn` and HTTP cannot list files.
   `vite build` copies the files byte for byte to `dist/game/`.
2. **Chosen by the player.** File picker, folder picker and drag & drop, for a page that is hosted without the
   game files. A build switch (`SCORCH_BUNDLE_GAME=0`) leaves them out.

`SCORCH.EXE` must have 415,456 bytes and SHA-256
`05e4a11643ec7055b1c811531a73c5b4f5c67c463612f3e4910e557301c3179f`. All addresses are valid only for this file,
so any other version gets a clear message instead of a broken game.

| File | Used for |
|---|---|
| `SCORCH.EXE` | All built-in data, required |
| `*.MTN` | Scanned mountains. If missing: random land, as in the original |
| `TALK1.CFG`, `TALK2.CFG` | Talking tanks. If missing: silence, as in the original |
| `SCORCH.DOC`, `README`, `ORDER.FRM` | Not read by the game; linked on the page |
| `SCORCH.CFG`, `SCORCH.MKT`, `SCORCH.PCX`, saved games (any name) | Written by the game, see 4.4 |

### 4.2 Reading the EXE

1. Check the MZ header (0x6A00 bytes) and copy the load image.
2. Apply the 6,136 relocations with segment base 0x1000, so that far pointers equal the addresses in `docs/`.
3. DGROUP starts at image offset 0x4f380. Read through typed functions: `i16`, `f64`, far pointer, C string, record array.

Typical content: glyphs (70e4–94e9), 48 + 12 icons, 7 tank types, shop table, 289 messages (1f84–31f3), quotations,
colours, wall/sky/mode names, video mode table, widget texts, mountain list with file sizes.

**The address table** is generated by a new script, `tools/gen_addresses.py`, from what `rebuild.py check` already proves:
name, address, type, length. It writes `addresses.rs` *without values*. Texts that are plain literals in the C code get a
generated name too (`shop.lit_03`), so `draw_text(..., "Done")` becomes `draw_text(..., exe.str(SHOP_LIT_03))`.

Start values of ordinary variables (such as `cfg_talk_delay = 30`) are read from the EXE as well. Numbers inside
expressions (`* 400.0`, `>= 0x50`) are program logic and stay in the Rust code.

**Function pointers** in tables (weapon → fire function, computer type → aim function, video mode → driver) are translated by address into
an enum: `match addr { 0x4d1e_0002 => Ok(WeaponEffect::Tracer), ..., other => Err(UnknownFunction(other)) }`. An error stops the start.

### 4.3 Text encoding

Game text is in the DOS character set. It stays `[u8]` everywhere; Rust `String` is not used in game code. The format
strings are in the EXE too, so `printf` formats must be interpreted at run time. Needed: `%s %d %u %c %ld %lf %f %*s
%2d %3d %4d %4ld %4.4u %.*lf %.2lf`, plus everything the dynamically loaded formats show.

### 4.4 Files that the game writes

The core has a small in-memory DOS directory: `fopen` (all modes used, including text mode with CR/LF and `^Z`), `fread`,
`fwrite`, `fgets`, `fputs`, `fprintf`, `fseek`, `ftell`, `access`, `unlink`, `rename`, `findfirst`, `findnext`, `tmpnam`.
Names are case-insensitive 8.3.

- At start the page loads saved files from IndexedDB and lays them over the original ones.
- When the game closes, renames or deletes a file, the worker posts it to the page, which stores it. Posting works
  although the worker never becomes idle; phase 0 proves this in all browsers.
- The page offers export and import of single files, so `SCORCH.CFG` and saved games can move to and from real DOS. An
  import goes through a mailbox in the shared buffer, since the running worker gets no messages.
- **Saved games must be byte-compatible.** Each player block starts with 0xB2 raw bytes of the player record,
  including two memory pointers (8e, ae). The writer creates that layout with plausible far pointers. The reader ignores
  `ai_method` like the original does, and maps `target` back to a `Target` only if the pointer fits.
- The order of `findfirst` decides which mountain a random number selects. We use the order of the listing (alphabetical)
  and state it, because DOS uses the order on the disk.

## 5. Rules for translating C to Rust

These rules go into `web/PORTING.md` in phase 0, with one example each. They matter more than any single module.

### 5.1 Strict Rust

**What stays as in C:** module and function names, and the order of effects (random numbers, pixel reads and writes, sounds, waits).
Both are needed to compare with the original. **Everything else uses Rust's types.**

| In C | In Rust |
|---|---|
| Pointer that may be null | `Option<...>`, or an enum if there are more cases |
| `Player *`, `Shield *`, `Projectile *` | Own index types: `PlayerId`, `ShieldKind`, `ShotId`. They cannot be mixed up |
| Target of a player | `enum Target { None, Player(PlayerId), Ground }`. "Ground" is the address of `g_dirt_red` in C, right behind the tenth player |
| `int` with fixed meanings (walls, sky, play mode, widget kind) | `enum`, always with a full `match` and no `_ =>` branch, so that the compiler reports a forgotten case |
| Pixel colour compared with numbers (`c < 0x50`) | `struct Color(u8)` with `is_tank()`, `player()`, `is_dirt()`, `is_sky()`. The borders differ between functions (68h or 69h); each variant gets its own method |
| Function pointers in weapon and computer tables | `enum WeaponEffect`, `enum AiKind` with a `match` |
| `union`, casts between record types | Separate types; bytes only when reading and writing files |
| Virtual classes for the land | `enum Land { Random, Scanned }` |
| `new` / `delete`, save and restore of screen parts | Ownership; no manual freeing |
| 0 / −1 as an error | `Result` with an error type in loader, files and settings |

**Settings files can hold values that no enum has** (bug 17: `PLAY_MODE=None` gives a mode without a round loop). Such values get their own
named case. They are not rejected and not corrected.

**Ownership**

- One `Game` struct owns all state, with one sub-struct per original module. No global variables, no `RefCell`, no `Rc`.
- A function gets only what it uses: calculations take plain values, module functions take their sub-structs. `&mut Game` is for functions that
  really can reach everything, such as those that poll keys (the System Menu can open there).
- Callbacks are `fn(&mut Game, ...)` or `match` on an enum. Never hold a borrow across one; copy small values out first.
- `g_step_hooks` (linked list) becomes a `Vec` in the same order.

**Compiler settings**

- `unsafe_code = "forbid"` in `scorch-core` and `scorch-cli`. `scorch-web` uses `deny`, with a written reason for each exception that wasm-bindgen may need.
- Warnings are errors, `clippy::all` is on, and so is `clippy::as_conversions`: number conversions go through named functions (`low_word`, `trunc_to_i16`),
  so that each lossy one is visible.
- `unwrap` is forbidden outside tests; `expect` needs a text that says why it cannot fail.
- `exit()` and `abort()` in the middle of the game become a host function that never returns (`-> !`).

### 5.2 Numbers

| C (16-bit Borland) | Rust | Trap |
|---|---|---|
| `int`, `unsigned` | `i16`, `u16` | `int * int` stays 16 bits even if the result goes into a `long` |
| `long` | `i32` | |
| `char` | `i8` | Signed. Icons use −99 as end marker |
| `int` compared with `unsigned` | cast both to `u16` | `melt_remove_dirt` depends on it |
| `x >> n` | same | x86 uses only the low 5 bits of n |
| `(int)double` | `x87.to_i64_trunc() as i16` | Borland converts to 64 bits, then takes the low word. Rust's `f64 as i16` clamps instead and is **wrong** |
| `/ 0`, `-32768 / -1` | panic → "Divide error" screen | The original ends the program too |

**Overflow checks are on in all builds, the release build too, through phase 5.** Each place where the original really wraps is written as
`wrapping_add` etc. with a comment; every other hit is a porting mistake. Phase 6 decides if the final build keeps the checks.

Array access is always checked. If the original reads outside an array, the case belongs in the list in 5.4.

### 5.3 Floating point (51 of 107 modules with code)

- `X87` type with 64-bit mantissa, round to nearest: `+ − × ÷`, square root, compare, conversion from/to `i16 i32 i64 f32 f64`.
- An expression stays in `X87` until the C code assigns it to a `double`; only there it is rounded to `f64`.
  Function results come back in 80 bits (`st(0)`) and are not rounded either. The order of operations is that of the C source.
- Constants keep their type: `65535.0f` is an `f32` constant, `57.29577951` a `double`.
- Functions needed: `sin cos tan atan atan2 log pow sqrt fabs`. The original uses the FPU instructions if there is a 387 or
  better. We calculate with more than 80 bits and round, and take argument limits from the library code in the EXE.
- Speed is not expected to be a problem: few operations per step, and the 1995 PC did them too. Phase 0 measures it. The
  plasma texture (once per radius) is the largest single batch.

### 5.4 Undefined behaviour

List every place where the original reads uninitialised or foreign memory, *before* porting the module. Tools: `clang` static
analysis over `src/`, plus reading. Known so far:

| Place | What happens |
|---|---|
| `game.cpp` start | `strcmp(s, "ragnarok")` with a null pointer if `ASGARD` is not set |
| `comments.cpp:171` | `p->target->computer_type` with a target that may be null or the ground marker |
| `deathmelt.c` | `freq` is not set if the sound is off (harmless) |
| `bigint.cpp` division | A divisor whose highest word is FFFFh (65535, for example) ends the original with "Divide error": `dy[0] + 1` wraps to 0. The port calculates the right result instead |
| `bigint.cpp` division | If the highest word of the divisor is 8000h or more, the original copies too few words and reads one behind the divisor. Those words are 0 here |
| `sky.cpp` | Stars without memory (bug 35): cannot happen here, memory is always enough |

Each case gets a defined result that equals the DOS result, and an entry in a list.

## 6. Platform layer

### 6.1 Video

| Part | Plan |
|---|---|
| 360×480 (default) | 4 planes × 64 KB, address = `(y*90 + (x>>2)) mod 65536`, plane = `x & 3`. Port all 9 functions of `x360mode.asm` including swapped coordinates and wrap-around |
| 320×200 | 64 KB linear |
| 320×240, 320×400, 320×480 | 4 planes, 80 bytes per row |
| 640×400 to 1024×768 | Linear, with the mode's memory size. No chip detection: `fg_svgainit` reports success |
| Fastgraph functions | Write from scratch, from behaviour: `fg_setmode`, `testmode`, `svgainit`, `setcolor`, `point`, `getpixel`, `draw`, `rect`, `getimage`, `putimage`, `getmaxx`, `getmaxy`, `makepcx`. `fg_point` and `fg_draw` clip to the screen; `rect`, `getpixel`, `getimage` and `putimage` do not, they wrap within 64 KB (measured in the oracle for the VGA modes; the SVGA modes are assumed to be alike) |
| Palette | 256 × 3 values of 6 bits, the 768-byte buffer of `palette.asm` with its odd rule (entry 0 = first colour of the call), overscan colour |
| Vertical retrace | `palette_write/read/rotate` wait for it. They advance the virtual clock to the next frame edge: about 70 Hz (200/400 lines) or 60 Hz (240/480 lines) |
| Text mode | 80 × 25 for the start and exit texts, drawn with a system monospace font and mapped DOS characters. The VGA text font is not among the original files, so it is not copied from elsewhere |

**Showing it.** At each virtual frame edge, and before each wait, the core hands the visible part and the palette to the host.
The worker copies them into one of three buffers in shared memory. The page draws the newest one per animation frame: palette lookup,
`putImageData`, CSS scaling to **4:3** with `image-rendering: pixelated`. (360×480 pixels are not square, so the canvas size alone would
look wrong.) Optional: whole-number scaling, fullscreen.

### 6.2 Time

The original speeds up the timer to about 3,646 ticks per second and has three kinds of waiting:

| Kind | Example | In the port |
|---|---|---|
| Tick counter | key repeat, `pixellist.cpp`, `measure_mips` | `g_timer_ticks` is calculated from the virtual clock; 16 bits, wraps every 18 s, compared signed or unsigned as in the source |
| `delay(n)` | explosions | Port Borland's routine against an emulated timer chip. It misbehaves at the higher rate (bug 30: `delay(15)` ≈ 0.3–0.5 ms), and that short time *is* the look of the game. Do not turn it into real milliseconds |
| Nothing | shots, laser, sky, screen wipes | Every platform call costs virtual time |

**Cost model.** Put pixel, get pixel, line (per pixel), fill, image copy, key poll, pointer poll, tick read, and a floating-point batch each
cost some nanoseconds. A call that a loop can poll must never cost zero, or the loop would hang. The clock compares virtual with
real time and sleeps when it is more than about 2 ms ahead. If the browser is too slow, virtual time falls behind; it never jumps.

**Machine profile.** The costs come from one reference PC. `measure_mips` is ported normally, runs on the virtual clock and so
gives the matching physics step by itself. To calibrate: run the original with `SET ASGARD=ragnarok`, which writes
`BogoMips: <floats> <loops>` to `scorch.dbg`, and film a few standard shots. The page may offer other profiles (386, 486, Pentium). With
air viscosity on, the profile changes where shots land, as it did on real PCs, so the setting must say so.

**Pause.** If the tab is hidden, the worker sleeps and the virtual clock stops.

The virtual clock also makes runs repeatable: same seed, same input times, same result. All replay tests depend on this.

### 6.3 Keyboard

The page sends PC scan codes with a time stamp; the core feeds them to a port of `kb_isr`.

- `KeyboardEvent.code` → scan code set 1, press and release, **including the E0 prefix** of the grey keys. It matters: the handler
  ignores a code equal to the last one, so a held letter counts once in queue mode, while a held arrow key alternates E0/48 and repeats.
- Repeat is generated by the core with DOS timing. The browser's own repeat events are ignored.
- Shift/Ctrl/Alt state as at BIOS 40:17.
- `BIOS_KEYBOARD=on`: emulate the BIOS buffer (`kbhit`, `getch`, extended codes).
- Keys go by position (US layout), as in the original. Names on a German keyboard therefore have Y and Z swapped unless a page option
  maps letters.
- Window loses focus: release all held keys.
- Browser keys: block the default action of F1, F10, Tab, Alt-S, Backspace, arrows, Space. Some, such as Ctrl-Q or Ctrl-W, cannot be
  blocked everywhere; F1 opens the same menu. In fullscreen, `navigator.keyboard.lock()` helps where it exists.

### 6.4 Mouse

The game draws its own pointer and asks the driver for *movement*, multiplied by `MOUSE_RATE` and the pixel shape.

- **Default: follow the system pointer.** The driver returns the movement that brings the game pointer to the real one. The system
  pointer is hidden over the canvas. No game code changes.
- **Option: Pointer Lock**, raw movement as on DOS. Escape ends the lock in browsers, and the game uses Escape too, so it is not the default.
- The mouse type is reported as *not PS/2*. Otherwise the game forces `BIOS_KEYBOARD` on and runs into bug 16.
- Suppress the context menu; the right button is used a lot. Touch: a tap is a left click, plus two buttons for right click and Escape.

### 6.5 Joystick

Gamepad API, first pad, stick and D-pad, two buttons, mapped to PC game port counts. The game uses only direction (more than 8 from the rest
position). Browsers reveal a pad only after a button press, and the game looks for it once at the start. So the start screen shows
"press a button on your gamepad".

### 6.6 Sound

- Port `sound`, `nosound`, `speaker_off` and `speaker_tone_on` as writes to an emulated timer channel 2 and port 61h. Keep Borland's rule that 18 Hz and below is ignored.
- Each change goes to a ring buffer with its virtual time. An AudioWorklet plays a square wave about 30–50 ms later, so
  clicks of 0.3 ms keep their spacing.
- Band-limited edges; silence above about 18 kHz (riot weapons reach that). Plus volume control and mute.
- The start button of the page is the click that browsers require before sound.

### 6.7 Program start and end

- Command-line words come from the page address: `?args=mayhem+320x200`, `?ASGARD=ragnarok`, `?FIREWALL_FATAL=1`. A start form offers the useful ones.
- `quit_program` shows the text screen with the quotation. After the key the page offers "Play again" (new worker).
- `exit(1)`, `abort`, divide error and Rust panics each show a readable message with a "copy details" button. Files are already stored by then.
- The random seed is the time, as in the original; `?seed=` fixes it for tests.

## 7. Modules and order

The 110 modules in `src/` (107 with code, 3 only data) fall into six waves. Later waves need earlier ones. The table counts the public functions in
the object files; the 861 in the tracker also include functions that the compiler makes itself (static constructors and
destructors). A few functions only touch hardware, such as the interrupt set-up in `timer` and `keyboard`; the platform layer replaces them.

One wave is finished when its check passes. Bytes are the original code size and a good measure for the work.

| Wave | Content | Modules (`src/`) | Functions | Bytes | Check |
|---|---|---|---|---|---|
| 1 | Base: numbers, text, drawing, input | random, digits, strutil, dbgprintf, firewall, timer, speaker, vgacolor, palette, x360mode, gfxpos, gfxvars, videomodes, fgdriver, initgfx, savearea, draw3d, font, uidisc, keytables, keyboard, joystick, pointer, messages, quote, exitquote, bigint, bigintio, scatter, dissolve | 172 | 30,017 | Function tests; text and boxes pixel-equal |
| 2 | Dialogs, menus, settings | dialog, config, settings, mainmenu, sysmenu, filedlg, itemdesc, updatewin, items, market | 127 | 50,099 | All menus usable; `SCORCH.CFG` and `SCORCH.MKT` equal |
| 3 | Land, sky, tanks, money | sky, environment, ranges, sineland, disc, intdist, plasma, walkline, clearpath, player, teams, cash, award, drawtank, tankicon, drawicon, statshld, shield, hangdirt, dirtcolumns, dirt, droptanks, pixellist, screenwipe, lightning, meteor | 257 | 58,535 | Same seed, same picture |
| 4 | Shots and weapons | projectiles, guidance, shotfall, tracer, mirvdmg, roller, riotfire, digger, laser, leapfrog, funky, flame, liquid, plasmafx, popcorn, dirttower, fuzzyblast, deathmelt, deathstar, oldshot | 104 | 38,723 | Same final screen for each weapon and death effect |
| 5 | Turns, panels, shop, computer players | play, controlpanel, tankpanel, inventory, playersetup, reassign, shop, sell, choosetarget, retreat, comments, computer, aiplayer, aisolve, chooser, lineoff, moronai, poolaim, tanksbtw, tosser | 152 | 53,072 | Scripted turns and shopping; same aim for each computer type |
| 6 | Flow of the game | game, syncround, simround, rankings | 44 | 14,805 | Complete games, replay tests |
| | **Total** | 110 | 856 | 245,251 | |

**What needs special care**

| Module | Reason |
|---|---|
| dialog | Largest module; callbacks change the running dialog, widgets are shared by two dialogs (`dialog_borrow_widget`). Use widget numbers in one arena |
| projectiles | `flight_check_pixel` runs inside `walk_line` inside `update_projectiles`, and works through "current" globals |
| sky | Second palette for the black sky, sky without stored background |
| funky, meteor | 32-bit fixed-point curves with shifts that depend on sign |
| bigint | Money and score: words highest first, two's complement, format is part of saved games |
| game | Start order, including 10 static constructors before `main` (table at c9ec) |
| random | `rand()` is Borland's generator (`×0x15A4E35 + 1`), separate from the game's own R250. Both are in use |

## 8. Phases

### Phase 0: prove the risky parts

Small throw-away tests first. **If one fails, change section 2 before anything else.**

| # | Test | Passes if |
|---|---|---|
| 0.1 | Worker blocks for minutes in `Atomics.wait`; keys arrive, pictures appear, posted files get stored | Works in Chrome, Firefox, Safari |
| 0.2 | The same page from `vite dev`, `vite preview` and a static host | `crossOriginIsolated` is true everywhere |
| 0.3 | `oracle.py`: run original functions in the Unicorn CPU emulator | Partly done, see 11.1. Missing: drawing functions, and one whole round between computer players |
| 0.4 | Port `random`, `walk_line`, `solve_power` and one flight with `X87` and again with `f64` | `X87` equals the oracle for 10,000 inputs. The `f64` result shows how much D4 is worth |
| 0.5 | Speed of `X87` in WASM | A round with 10 fast computers needs less than half of real time |
| 0.6 | Calibrate the clock against the original in DOSBox | Flight time and explosion of a Baby Missile within 10% |

Also here: the porting rules (`web/PORTING.md`), and `gen_addresses.py`.

**Results (2026-12-26): all six pass, section 2 stays as it is.** How to repeat them: `web/README.md`.

| # | Result |
|---|---|
| 0.1 | Worker blocked for 180 s in Chromium 161, Firefox 162 and WebKit 27.2: 360 of 360 keys, about 180 files stored, 60 pictures a second. WebKit is Playwright's, not the Safari app itself |
| 0.2 | `crossOriginIsolated` is true in all three browsers with `vite dev`, `vite preview`, and a static host with a service worker |
| 0.3 | The oracle plays whole rounds between computer players, always the same for the same seed. Its video model equals the game's own drawing code in 1,500 random calls |
| 0.4 | `X87` equals the original for 10,000 inputs of each function and for 768 flights with 830,068 steps. Plain `f64` differs in 1 of 10,000 `solve_power` calls, and in the last bits of 83 flights, never on another pixel. D4 stays because it makes the test "equal or not" |
| 0.5 | 10 fast Cyborgs need about 45 ms of floating point for a round of 25 s |
| 0.6 | Same round with the same seed, event by event. Machine speed measured by the game: 258, DOSBox 261. Baby Missiles in a round that was not used for the fit: flights 1.2% too short, explosions 9.4%. Whole rounds: within 2.5% |

Open points of 0.6:
- The drawing of a blast is 2% off, the rest of the 9.4% is the wait for the screen. It should take half a frame (8.3 ms) on
  average, in DOSBox it took 10.2 ms (standard error 0.6, 42 blasts). 0.25 ms of that is the measurement. The reason for the rest
  is not known.
- Drawing the land differs by up to 28%, because `draw_sky_pixel` has one cost for all kinds of sky.
- The reference is DOSBox with 26,800 cycles, not a real 486DX2-66.
- Only Baby Missiles, one Nuke and two death effects were timed. Other weapons have loops of their own; compare them in wave 4.

### Phase 1: page and files

npm project, Rust workspace with the settings of 5.1, Vite plugin, start screen, checksum, EXE loader, shared buffer, canvas, worker.
**Done when** the page shows a font table, all icons and a decoded mountain, all read live from the original files, and the
"no game data in the build" test passes.

**Result (2026-12-26): done.** The canvas in Chromium, Firefox and WebKit equals the picture of the native build in every pixel, with `vite dev`,
`vite preview` and a static host in a subfolder. Font and icons equal the original's own drawing functions (409 pictures), all ten mountains
decode to their last byte. Not used yet: `wasm-opt` (the WASM has 38 KB). Saving files (`storage.ts`) comes with phase 2.

### Phase 2: platform layer and wave 1

Section 6 complete, then the base modules.
**Done when** `init_graphics`, text, boxes, pointer and keyboard work in all 9 modes, and wave 1 passes its function tests.

**Result (2026-12-26): done, with two limits.** The drawing, text, pointer, number and random-order functions of wave 1 equal the original
in result, picture and virtual time, call by call (`tools/oracle_scenes.py`, mode 360x480). The keyboard module
has only tests of its own. A test draws in all 9 modes. State and signatures of all modules
exist and compile, so later waves can be done in parallel. The page has code for text screen, mouse, gamepad, sound, pause and
saved files, but browsers have only tested keys and pictures; the rest needs the running game.

### Phase 3: wave 2, menus

**Done when** the main menu and all submenus work with keys, mouse and joystick, and a `SCORCH.CFG` saved by the port equals one saved by
the original with the same settings.

### Phase 4: waves 3 and 4, land and weapons

A test page places tanks and fires any weapon.
**Done when** land and sky from the same seed equal the original picture, and each of the 33 weapons and 12 death effects gives the same final screen.

### Phase 5: waves 5 and 6, the whole game

**Done when** complete games run in all three play modes and four team modes, and the replay tests (11.3) pass.

**Result of phases 3 to 5 (2026-12-26): done.** All functions with a caller are ported. 213 scenes and 9 vector files equal the original, and so
do 40 whole rounds from the start of the program: all nine graphics modes, all play modes, team modes, skies and walls, two to ten computer
players. The comparison covers memory, screen, clock and random numbers at each shot, up to 300 shots. In three rounds with ten computer
players in simultaneous mode the emulated original was too slow to reach the end; the shots that it got to are equal (one had none).
The replays found one real difference (Shooter reads an unset list, bug 39) and a crash of the original (bug 42).

### Phase 6: finish

Browser tests, touch buttons, export/import, pause, error screens, accessibility of the page around the canvas, `web/README.md`, production build.
**Done when** every line of section 12 is checked.

**State (2026-12-26):** page, options, touch, gamepad, sound and 60 pictures in a second have browser tests in Chromium, Firefox and WebKit.
Still open: section 12.

## 9. npm and Vite

| Script | Does |
|---|---|
| `npm run dev` | Builds the WASM (debug, optimised dependencies), starts Vite, rebuilds on changes in `crates/` |
| `npm run build` | Release WASM (`opt-level=3`, LTO, `wasm-opt`), type check, `vite build` |
| `npm run preview` | Serves `dist/` with the same headers |
| `npm test` | Rust tests, TypeScript tests, "no game data" test |
| `npm run test:e2e` | Playwright in Chromium, Firefox, WebKit |
| `npm run test:oracle` | Comparison with the original (needs `game/` and Python) |

- **WASM build:** a short script calls `cargo build --target wasm32-unknown-unknown`, then `wasm-bindgen --target web`. No wasm-pack: the Rust
  project [closed the rustwasm organisation](https://blog.rust-lang.org/inside-rust/2025/07/21/sunsetting-the-rustwasm-github-org) and moved only
  wasm-bindgen to a new home. The versions of the `wasm-bindgen` crate and command-line tool must be equal; the script checks it.
- **Versions** found on 2026-12-26: Vite 8.4.6, TypeScript 7.1.2, wasm-bindgen 0.2.131, Rust 1.100. Pin them in the lock files.
- **Worker:** `new Worker(new URL('./worker.ts', import.meta.url), { type: 'module' })`; the WASM file through `?url`.
- **Headers**, for page, worker and WASM, in dev, preview and production:
  `Cross-Origin-Opener-Policy: same-origin` and `Cross-Origin-Embedder-Policy: require-corp`.
  Hosts that cannot set headers (GitHub Pages) need a small service worker that adds them. If isolation is missing, the page says so
  instead of hanging.
- No UI framework: the page is a start form, a canvas and a few buttons.

## 10. Working method

1. Take the next module of the current wave. Read `src/<module>`, the matching part of `docs/`, and its data in `tools/datamap.txt`.
2. Note undefined behaviour and the order of side effects (random numbers, pixel reads, sounds).
3. Translate function by function, in the original order and under the original name.
4. Write the oracle test per function, or per effect for drawing code.
5. A difference is a porting mistake until the oracle proves otherwise. Do not adjust constants until it "looks right".
6. Update the tracker table in `web/PORTING.md`, commit the module.

Modules of the same wave can be done in parallel once `Game` and the platform interfaces are fixed (end of phase 2). Before that, parallel work
would conflict on the shared state.

## 11. Checking against the original

### 11.1 Function tests (oracle)

`tools/oracle.py` loads `SCORCH.EXE` into Unicorn (an x86 emulator for Python), sets globals and arguments, calls one function by address
and records result, changed globals, drawing calls and random numbers used. Pixels are captured by replacing the 11 driver pointers at `eef4`.
The Rust test runs the same inputs natively through `scorch-cli`.

Tried on 2026-12-26 with a prototype:

- `random_init(1234)` and ten `random_below(100)` in the original gave exactly the values of an independent model.
- Basic arithmetic is true 80-bit: 1/3 gave the exact 80-bit pattern.
- **`sin` in Unicorn is only accurate to 53 bits.** It must not be the reference for `sin`, `cos`, `tan`, `atan2`, `log`. Use a
  high-precision library (mpmath, rounded to 64 bits) for these, and feed its results into the oracle by hooking the library functions.

### 11.2 Format tests

`SCORCH.CFG`, `SCORCH.MKT`, saved games and `scorch.pcx`: written by one side, read by the other, in both directions.

### 11.3 Replay tests

Same seed, same machine speed (`g_machine_speed` at 1c86), same settings. After every turn compare screen, palette, players and random state.

- **Computers only, sequential mode** needs no input, so it is the main long test. Run it over many seeds, all computer types, walls and skies.
- **With input:** recorded key scripts with virtual times, for menus, shop, panels, and synchronous and simultaneous mode.
- Reference: the oracle with whole rounds; if that is not feasible (0.3), DOSBox through the existing bridge. First check how
  precisely DOSBox calculates on this ARM Mac. It may use only `f64`, and then late differences can be DOSBox's own.

### 11.4 Matrix

Every value of every setting at least once. All pairs of: graphics mode × sky × walls, play mode × team mode, weapon × (dirt, shield types, tunnelling).
Every known bug has a test that shows it is still there (table in `web/PORTING.md`).

### 11.5 "No game data" test

Searches the repo files under `web/` and the built JS/WASM for any run of 16 or more bytes that also occurs in the data segment of `SCORCH.EXE`, the mountains
or the talk files. Trivial runs (one repeated byte) are ignored. It also compares `dist/game/` with the originals by checksum.

## 12. Finished means

- [x] No `unsafe` in the game code, no compiler or clippy warnings
- [x] The game starts from the unmodified original files, and nothing else holds game data (11.5)
- [x] All functions are ported, or `web/PORTING.md` says why not
- [x] All function, format and replay tests pass; no unexplained difference *(all pass; F10 not compared in the modes from 640x400 up, keys through the BIOS and a joystick in dialogs not compared)*
- [x] All 9 graphics modes, 3 play modes, 4 team modes, 8 computer types, 48 items, 7 skies plus Random, 8 wall settings work
- [x] Settings, prices and saved games survive a reload, and move to and from DOS
- [ ] Mouse, keyboard, gamepad and sound work in current Chrome, Firefox and Safari *(automatic tests pass in Chromium, Firefox and WebKit, with an imitated gamepad and the speaker's pitch measured; open: a person with a real gamepad, listening, and Safari itself)*
- [x] 60 frames per second and no stuck keys in a ten-player simultaneous game *(browser tests: pace with ten computer players; keys held, released and lost with the focus, with one person among ten)*
- [x] Each intended difference from DOS is listed in `web/README.md`

## 13. Risks

| Risk | Effect | Answer |
|---|---|---|
| Effect speed feels wrong | The most visible flaw, and no function test finds it | Calibrate early (0.6), compare video side by side, machine profiles |
| Tiny calculation differences | Shots diverge after some turns | D4, tests per function, replays report the *first* difference |
| No cross-origin isolation on the host | Game does not start | Headers, service worker, clear message |
| Rust borrowing vs. callbacks that change everything | Slow progress in dialog and projectiles | Rules in 5.1, tried in phase 0 with `walk_line` |
| Strict types hide a quirk of the original | A bug of the original disappears | Named cases for odd values; tests for all known bugs (11.4) |
| Original relies on foreign memory | Rare, strange differences | List from 5.4 before each module |
| Very short colour flashes (`flash_player_colour` sets and resets a colour at once) | Fall between two frames and vanish | Measure the original in DOSBox first. If visible there, keep a log of palette changes per frame and draw by screen line |
| Browser keeps a key for itself | A command is unreachable | Every such command also has a menu or F1 |

## 14. Decisions made (2026-12-26)

1. **Local use only for now.** Before the page goes public: `SCORCH.DOC` invites people to share the shareware version, but says nothing about a
   port derived from the program, so ask the author, Wendell Hicken, first.
   *Changed on 2026-12-26: the repository and the page (GitHub Pages) are public.*
2. **The port lives in `web/`** in this repo.
3. **A 486DX2-66 sets the pace** (default of the speed setting).
4. **The shareware reminders and the locked triple-turret tank stay.**
5. **Strict Rust** (5.1).
