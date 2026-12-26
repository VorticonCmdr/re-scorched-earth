# Byte-exact source reconstruction

Goal: reconstruct C/C++/asm source that Borland C++ 4.0 recompiles into
`game/SCORCH.EXE` (415,456 bytes) byte-for-byte. This file describes the
toolchain, the verification harness and the per-module progress. The
reverse-engineering notes are in [`docs/`](docs/README.md).

## Toolchain

Borland C++ 4.00 (1993), **large model, 16-bit real mode**, from
`private/BORLANDC40.ISO`. Its tools (`BCC`, `TLINK`, `CPP`) are DPMI
protected-mode programs, so **emu2 cannot run them**; they run through the
**DOSBox MCP bridge** instead. Everything compiler-related lives under
`toolchain/` (gitignored):

- `toolchain/dos/` is the DOS `C:` drive: `BC4/BIN`, `BC4/INCLUDE`, `BC4/LIB`
  (from `BORLANDC40.ISO`), `BC45/BIN|INCLUDE|LIB` (from `BORLANDC_45.ISO`,
  BC++ 4.5, Nov 1994) and `WORK/` (build scratch). `WORK/RUN.BAT` builds with
  4.00, `WORK/RUN45.BAT` with 4.5. So far they produce byte-identical output.
- Mount it once per bridge session (`drive_mount C -> .../toolchain/dos`).
  Because `C:` is a host directory, write sources from the host and read
  `.obj`/logs back from the host; only execution goes through DOSBox.

**DOSBox caches the mounted directory.** After writing/changing files on the
host, re-issue `drive_mount C` to refresh the view (this resets the DOS cwd to
`C:\`, so `cd \WORK` again before compiling).

### Full rebuild and check

```
python3 tools/rebuild.py stage      # copies src/ to toolchain/dos/RB, writes ALL.BAT
# in DOSBox, after a remount:  cd \RB   ALL.BAT      (until DONE.TXT appears)
python3 tools/rebuild.py check [-v] [-p] [module...]
python3 tools/diag.py MODULE FUNCTION   # where a function differs, resynchronised
```

`check` is the authority for the count. It finds each function in the EXE by its
bytes, requires it to end where the next one starts, and verifies the target of
every near call instead of excusing it. State on 2026-12-26: **862 functions,
244,881 bytes, 0 differences**. That is 859 functions
of `ghidra/game_symbols.txt`, the interrupt handlers `timer_isr` and `kb_isr` (861),
and `dialog_ok`, 10 bytes behind the jump table of `dialog_run` that the list does
not have. The 16 other game entries of the list are marked there as not a function. `palette.asm` and `x360mode.asm` need TASM 3.1 in
`toolchain/dos/TASM` (from the BC++ 3.1 floppies).

### Address check

`check` also compares every address that the linker fills in (`tools/addresses.py`).
For each one it takes the name from the OBJ and the place from the EXE. A wrong
address counts as a failure (`ADR` lines, exit status 1), like different code. State on
2026-12-26: **19,024 addresses, 0 names that lead to more than one place, 0
differences from the symbol list or the library's public names**. `tools/adr.py`, an
independent first version, also finds 0 names with more than one place. Swapping
sin/cos, field_left/right, two icon functions, two messages or strcmp/stricmp in an OBJ
makes the check fail.

What the names are checked against:

- functions of the game: the public name of the function that `src/` has at that place,
  which must agree with `ghidra/game_symbols.txt`. For C++ members and operators
  `tools/cxxnames.txt` pairs the two names.
- runtime functions: `tools/rtl.txt`, the public names of Borland's libraries at the
  places where their code lies in the EXE (made by `tools/rtlnames.py`).
- data: `ghidra/game_symbols.txt`. **814 data names are at addresses that the list does
  not have.** For these the check proves only one name per place and one place per name,
  not that the word is well chosen. The messages among them were compared with their text.

Corrections to `ghidra/game_symbols.txt` (not in git, so repeat them if it is made anew):

| Was | Is | Evidence in the EXE |
|---|---|---|
| `4ed0:0454 out_of_memory` | `4f15:0004` | all pushed addresses are `3f15:0004` (image) |
| `57ad:05d4 fg_getmaxx`, `57ad:05d9 fg_getmaxy` | `580a:0004`, `580a:0009` | segment word `480a` (image) in `fg_driver_init` and `human_turn` |
| `d546 g_item_d546` | `g_item_smoke_tracer` | `setup_items` stores the index of "Smoke Tracer" there |
| `ec38 g_rankings_player_dialog`, `ec3c g_rankings_team_dialog` | `g_rankings_dialogs[2]` at `ec38` | the code indexes it with `g_rankings_show_teams` |

Mistakes in the source that the masked comparison had hidden: sin and cos swapped
(`death_star_burst`, `death_static_ball`, `leapfrog`), the field edges in
`mark_dirt_radius`, `save_game`/`load_game` used `g_teams` for `g_player_keys`,
`setup_items` looked up wrong item names, `award_kill` in walkline got a wrong player,
arrays with a base one record off (`g_ai_types`, `g_shield_ptrs`, `g_weapons`).

### Data check

`check` also compares the data (`tools/layout.py`). State on 2026-12-26: **39,131 bytes of
initialised data, 0 differences; 0 private sections in more than one piece; 1,044 data names,
each defined in exactly one module; 0 failures**. Uninitialised data has no bytes in the EXE, so
its size, order and place are checked. The addresses inside the data are checked like those in
the code.

`tools/datamap.txt` says where the data of each module lies. The borders are proven by these
rules:

- **Link order.** TLINK places `_DATA` and `_BSS` of the modules in the order of their code
  segments. Each module must start where the one before ends, so one wrong length shows up.
- **Private data.** String literals, constants and static variables can only be used by their
  own module. Their users prove which module a place belongs to.
- **Variables before literals.** In one file, the compiler puts all initialised variables first,
  in the order of definition, and then the literals in the order of the functions. Tested with
  six small files (variables between functions, static members, static locals, C and C++).

What follows from them:

| Place | Module | Evidence |
|---|---|---|
| 1f84-31f3 | `messages.c` (new, no code) | A table of 289 pointers and their texts. No module uses the texts directly, and it lies between funky and guidance. |
| 6b66-6e15 | `videomodes.c` (new, no code) | Nine records and their names, between uidisc and digits |
| 6e26-6e61, eef4-ef47 | `gfxvars.c` (new, no code) | Only variables, used by many modules, between digits and dbgprintf |
| 322c-3249, cf90-d07f | `sineland.cpp` (split from guidance) | `g_wave_count` lies behind the constants of guidance, so it is from another file. Its code (2e50:0ee9) follows directly after that of guidance. |
| 1c6e | projectiles | A `double` 1.0 that nothing refers to. It lies behind the constant 200.0 of droptanks, so it is the first variable of the next module. |
| 0b20 | dirt | An `int` 0 without a reference. It lies behind the last literal of digger. |
| cece-cf5d | firewall | `g_debug_categories[c - 'a']`: the code holds cd4a, which is cece minus 4 * 97 (the letter a). |

The file names of the new modules are ours. Unused variables are called `g_unused_ADDRESS`.
Unused messages are named after their text.

**The outer borders.** Library data lies before and after that of the game:

- 0090: Borland's startup data ends before it. The strings of bigintio start there.
- 99b8: the text `Fastgraph V4.02` starts there. The last game table, `g_scan_to_char`, has 84
  words before it, which is the limit that `scancode_to_char` checks (0a8h bytes).
- ca82: Borland's startup code clears the uninitialised data from there.
- f75a: `lib_exit_common` uses this variable, directly behind the last one of font.

**Library data, so not defined in `src/`:** `g_gfx_x` and `g_gfx_y` (99fe, 9a00) are Fastgraph's
own graphics position, not globals of the game:

- They lie inside Fastgraph's data, 70 bytes behind its version text.
- `fg_setmode`, `fg_draw`, `fg_getimage` and `fg_putimage` use them.
- No game module can own them. `gfxpos`, whose `gfx_set_position` stores into them, has no
  initialised data at all: that of tankpanel ends at 53ae and that of aiplayer starts at 53ae.
  All other game modules lie between 0090 and 99b8 without a gap.

`_streams` and `_ctype` belong to Borland's library. For these four names `check` tests that they
lie outside all game modules and that library code uses them; otherwise it reports a failure.

The symbol list `ghidra/game_symbols.txt` is not in git. Correction found here: the tank table
is `g_tank_types` at 6730 with 7 records; `g_tank_shapes` (673e) was its pixel pointer.

### Open for the link stage

- 273 references use the C name of a function that is defined with a C++ name, or the
  reverse (`check -p` lists them). They lead to the right function, but would not link.
- The runtime library is between BC++ 4.00 and 4.5: `new.cpp`, `fread.c`, `vnewf.cpp` and
  `xxa.cpp` match only 4.5's CL.LIB, `reada.cas` only 4.00's; `open.cas` and
  `errormsg.c` differ from 4.00.

### Compiler flags

Baseline, confirmed byte-exact on the random module (`random_init`, `random_raw`):

```
BCC -c -ml -a -N -v <file>.c
```

- `-ml` large model, `-N` stack-overflow checking (`cmp [5f38:519a],sp; ja +5;
  lcall far F_OVERFLOW@` right after the prologue). **`-N` is per-module, not
  universal**: random/timer/quote have the check, but the `vgacolor` module
  (`556b`) has none, so it was built *without* `-N`. Detect it per module by
  whether the original's functions carry the stack-check prologue; compile that
  module to match.
- **`-v` (debug info) is required.** Without it BC4 merges identical call tails
  and `add sp,N` cleanups across statements and adds or moves dead epilogue
  jumps, which the shipped code does not have. `-y` (line numbers) produces
  identical code in all 92 files, so the original could have used either; `-v`
  is our standard. `-Od` is wrong (it breaks `digger_hit` and `random`). Every
  function that matched without `-v` still matches with it. Older notes that
  blame a "compiler patch level" or "tail-merge residual" predate this.
- `-Oe` (global register allocation) is **wrong**: it rewrites `random_raw`
  into 60 byte-diffs. `-O2` left the sample functions unchanged. The exact
  optimization set is still being pinned down as more functions are matched.
- Default FP is the emulator (`int 34h`-`3Dh`), matching the shipped EXE.

## Address mapping

Ghidra addresses are `seg:off` with the load image based at segment `0x1000`.
The MZ header is `0x6A00` bytes, so:

```
file_offset = (seg - 0x1000) * 16 + off + 0x6A00
```

## Verification harness (`tools/`)

- `exe.py` -- extract original bytes / 16-bit disassembly for any `seg:off`.
  `exe.py dis 3bf9:0099 0x5e`, `exe.py bytes ...`, `exe.py faddr ...`.
- `omf.py` -- parse a BC4 `.OBJ`: per-segment emitted bytes + the byte offsets
  covered by FIXUPP relocations (which must be masked when comparing).
- `cmpfn.py OBJ TEXTSEG ORIG_SEG:OFF LEN [MYOFF]` -- byte-compare a compiled
  function against the original, masking relocation sites. Prints every byte
  and an unmasked-diff count; exits non-zero if any unmasked diff remains.

Relocation sites differ between an isolated compile and the linked original
(globals sit at different offsets, far-call targets differ), so they are
masked by `cmpfn.py`; **every non-relocation byte must match exactly.** `rebuild.py check`
then checks the masked addresses too (see "Address check").

### Workflow for one function

1. Read its disassembly: `python3 tools/exe.py dis <seg:off> <len>`.
2. Write C in `toolchain/dos/WORK/<F>.C` (globals from `ghidra/game_symbols.txt`).
3. `drive_mount C` (refresh), `cd \WORK`, compile via a batch, wait for `CCDONE`.
4. `python3 tools/cmpfn.py WORK/<F>.OBJ <F>_TEXT <seg:off> <len>`.
5. Iterate on the C until 0 unmasked diffs; keep functions in source in the
   original segment order so a whole-module compile lines up too.

**Never overwrite an existing module file.** If `src/<module>.c` already exists,
ADD the new function to it (in original segment order) and keep every function
already there -- never replace the file with a single-function reconstruction.
A whole module shares one `.c`; replacing it silently drops already-verified
functions (this is how `quote_author`, `config_open_file` and `config_close`
were lost and had to be restored from git history). Before writing, check for the
file; if present, edit it. Also verify the compile actually ran -- a remount
resets cwd to `C:\`, so always `cd \WORK` and confirm the OBJ md5 CHANGED, never
trust a stale `CCDONE` on screen (see memory `dosbox-cwd-stale-compile`).

### Compile workflow safety (learned the hard way)

A DOSBox `drive_mount C` refreshes host->DOSBox reads AND resets the working
directory to `C:\`. A batch invoked as a bare name from `C:\` fails with
"Unerlaubter Befehl" while a previous run's `CCDONE` still matches `wait_for`,
freezing the OBJ so every edit looks like a no-op. Always type `C:` + `cd \WORK`
+ the batch, record the OBJ md5 before building, and poll until it changes before
running cmpfn. (Cost ~8 wrong conclusions on death_star_burst before caught.)

## Progress

| Module (seg) | Functions | Status |
|---|---|---|
| quote (`3bf3`) | 2/2 **MODULE COMPLETE** | **2/2 byte-exact** (`-N -v`): `random_quote` (000b, `n=random_below(15); if(out!=0)*out=n; return g_quotes[n].text;` 0/57) + `quote_author` (0044, `return g_quotes[n].author;` 0/32). Sits immediately before random; `quote_author`'s trailing epilogue occupies `3bf9:0000..0003`. Table `g_quotes[15]` (`struct quoterec {char far *text, *author;}`, 8-byte stride) at DGROUP `0x5864`. Both live in one `src/quote.c` in segment order. |
| random (`3bf9`) | 8/8 COMPLETE | **8/8 byte-exact — COMPLETE** (`-N -v`, 0/1200 over the whole module). `random_below` is one conditional expression, `return (n == 0) ? n : random_raw() % n;`. |
| draw3d (`4dab`) | 3/3 COMPLETE | **3/3 byte-exact** (no `-N`): `draw_raised_box` (bevelled filled box, `g_box_edge_rows==3` adds an extra highlight/shadow row), `draw_sunken_frame` (recessed 1px frame), `draw_groove` (vertical light+dark double line). All drawing via the driver function pointers `g_hline`/`g_vline`/`g_fill_rect` (far ptrs at ef0c/ef10/ef14), edge colours ef26/ef2e/ef30/ef32. **Key idiom:** the straight-line functions end with `return (*g_hline)(...)` — a value-return (the driver fns are K&R implicit `int`) emits one exit jump; a bare call + `return;` emits a dead `eb 02` too. Module `4dab:000b..0213`. |
| vgacolor (`556b`) | 2/2 COMPLETE | **2/2 byte-exact** (compiled **without `-N`**): `set_vga_color` (INT 10h AX=1010h, DAC register), `set_overscan_color` (AX=1001h). Thin `int86(0x10, &r, &r)` wrappers using a `union REGS` local. Module is `556b:0005..0066`; `0000-0004` is the previous module's tail. |
| dirt (`25a0`) | 2/2 COMPLETE | `src/dirt.cpp`. `dirt_charge_hit` 0/2123: C++, `is_dirt()` is an inline function. |
| roller (`3fbd`) | 2/2 COMPLETE | **MODULE COMPLETE.** `roller_hit` (0003) 0/632 and `roller_step` (027b) 0/628. roller_step is the per-step physics: accumulate sub-steps (`while (g_step_accum > 1.0)`), fall into air below else move horizontally by `dir`; off the field edge, branch on g_wall_type (0=vanish, 5=explode at concrete, 1=wrap to the far edge, else bounce) then explode on hitting land; finally write the new float position back. Model: x->si, y->di (register working position), ox/oy=[bp-4]/[bp-6] saved for g_impact. Decisive shapes: the wall==5 return-block carries the wall==1/bounce handling in its **else** (emits BC4's dead skip-past-else jmp); `while (g_step_accum > 1.0)` (not >=) matches the reversed fcompp's jae; wrap branch `if (x<left) x=right; else x=left;`. |
| items (`26b3`) | 4/4 COMPLETE | **4/4 byte-exact — COMPLETE** (`-N`): `disable_item`, `find_item`, `setup_items` (the ~800-byte one-time init, 0/817 diffs), `set_item_names` (48 unrolled far-ptr copies `g_weapons[k].name = g_item_names[k]`, 0/687 diffs).  The 48 shop items are `g_weapons[]` (DGROUP `0x11f6`, stride 0x34): far `char *name` at +0, `available` int at +0x20; count `g_item_count` (`0x1bb6`). Names matched by the far string compare at `0:581d` (0 == match). `find_item` reports a fatal error (`0:1d0b:0108`, args `msg, 0x37, 0, detail`) and returns -1 when absent — its two returns load different values so they don't cross-jump-merge. Module starts `26b3:0002`, spans `0002..0684` (`_TEXT` 0x683). **setup_items**: the `[0x1bb8]` guard wraps only the special-item block (`if (g_items_dirty) {...}`), then the price→availability loop and config-gated `disable_item` calls run unconditionally; a trailing explicit `return;` supplies the shared `eb 00` exit. All DGROUP offsets (name table `g_item_names[]`, cache `g_special[]`, config ints, the far fn-ptr constants `0x3bac:0`/`0x25d5:041b`, weapon fields) are relocations → masked, so only the `0x34` stride, far-ptr-vs-int access shapes, and literal test values (`0x64`,`1`,`2`) had to match. Availability: `price > cfg_arms ? 0 : 1`. |
| market (`34e0`) | 4/4 COMPLETE | **MODULE COMPLETE.** `reset_market` (000a) 0/105, `load_market` (0073) 0/479, `save_market` (0252) 0/268, `update_market` (035e) 0/357 (all `-N -v`). The market state lives in extra g_weapons[] fields (stride 0x34): base_qty +4, long demand +0x1a, field_1e +0x1e, available +0x20, field_22 +0x22, double price_term +0x24, double price +0x2c. load/save read/write a 2-byte version(=2) + item count then per item {demand(4), field_22(2), price_term(8), price(8)}; save does unlink()+fopen("ab"). update_market recomputes price/price_term/demand per on-sale item via exponential smoothing. **Key idioms**: (1) the version check is the `if (ver!=2 || cnt!=count){fclose;reset;return;}` early-guard so the fail block precedes the loop and the loop is the je-target; (2) the FP tunables 0.7 ([5260] double) and 10.0 ([5298] float) are GLOBAL variables, not literals -- writing them as literals folds `1.0-0.7` and picks the wrong divide width; extern double/float of the right type (offset masked) fixes it; 0.05 is cfg_interest_rate. FP ops masked. |
| config (`246a`) | 9/9 COMPLETE | **9/9 byte-exact** (`-N -v`); the first three in one `src/config.cpp` in segment order: `config_open` (000b, K&R int, `free(g_config_name); g_config_name=string_new_copy(name); return (g_config_exists=file_exists(g_config_name));` -- the value-return is REQUIRED, a plain assign is 2 bytes short; 1 expected far-call-opt byte on the forward intra-module call to `file_exists` 0470), `config_open_file` (0055, `void`, 0/74: two early returns then `fopen`), `config_close` (009f, `void`, 0/51). scorch.cfg state in DGROUP: `g_config_name` far char* `0xaa0`, `g_config_file` FILE* `0xaa4`, `g_config_exists` int `0xaa8`. Lib calls (masked): free `0:164f`, string_new_copy `3f15:0e`, fopen `0:45a2`, fclose `0:40d0`. **Convergence idiom**: two consecutive early returns must be written as one `if (a || b) return;` (they share one epilogue) -- three separate `if(x) return;` inline each one and don't match. `config_get_value` (00d4) **byte-exact** 0/212 (`-N -v`): scan KEY=value lines (`while(fgets(g_line,0x80,g_config_file))`, skip `;` comments) and return the text after `=`. Cracked with: (1) body wrapped in inverted `if`s `if((int)g_line[0]!=';'){ if((eq=strchr(..))!=0){...} }` NOT `if(cond) continue;` (continue doubles the jump); (2) `eq` as assignment-in-condition `if((eq=strchr())!=0)` so BC4 checks the live dx:ax (no reload), while `nl` stays separate statements (reloaded); (3) `(int)g_line[0]` forces the cbw promotion for the `!=';'` compare. g_line is the 0x80 line buffer at cc9e. **MODULE COMPLETE 9/9**: `config_set_value` (01a8, 0/647, the buggy .bak rewrite -- 3 fopens: the append one is separate statements but the two rewrite opens AND the loop's `strchr` are assignment-in-condition `if((fp=fopen())==0)` to reuse the live dx:ax); `config_set_valuef` (042f, 0/65, `<stdarg.h>` varargs front end, `va_list ap;` declared before `char buf[80];`); `file_exists` (0470, 0/45, `return access(name,0)==0;` -- single return converges the bool, not `if/return 1;return 0;`); `config_create` (049d, 0/279, rename-to-.bak + fopen "w", error box via pointer_show + show_error_message); `config_free` (05b4, **0/54**: config_close(), free(g_config_name), then clear BOTH g_config_name=0 AND **g_config_exists=0** -- the trailing g_config_exists=0 was missed in an earlier 42-byte check). All nine re-verified over their FULL lengths (config_open 1/74 = the expected far-call-opt byte, the other eight 0). |
| dirtcolumns (`262c`) | 6/6 COMPLETE | **All 6 functions byte-exact** (`-N`; the module ends at `02e5`, where `dissolve` starts: the `bit_width` once listed here was `dissolve_bit_width`, 265a:0005): `alloc_dirt_columns` (0x0c, mallocs the 3-ptr container + three `g_screen_width*2` int arrays into `g_dirt_columns` 0xce18; 0/108), `mark_dirt_radius` (0x78, `compute_arc` 3dcc:00a1 into `&locals`, mark span, wrap when `g_wall_type==1`; 2 far-call-opt artifacts), `mark_dirt_columns` (0x104, clamp+widen dirty range 0x5174/0x5176; 0/58 — has a **dead trailing epilogue** needing explicit `return;`), `earth_disrupter_hit` (0x13e, 100-step palette cross-fade on DAC 0x50 between landscape colour 0xdd4c/4e/50 and a tint; **register int i,v** → di/si, tail `return recolor_landscape();`; 1 far-call-opt artifact), `settle_dirt` (0x238, maybe start a settle round: always at 100%, else `rand(100)<cfg` when not already settling; 1 far-call-opt artifact), `redraw_shields` (0x29f, `while (iter_shields(&state,&obj)) if (obj->active) redraw_one_shield(obj)`; 0/70). All reliable-class; `g_falling_dirt_cfg` 0x5158, `g_dirt_settling` 0x50ec, shield `active` at +0x18. |
| aiplayer (`36e4`) | 1/1 COMPLETE | `random_name` (0004, segment-leading) **byte-exact** (`-N`): `return g_names[random_below(0x43)];` — far char* name table at DGROUP 0x53ae (67 entries, stride 4). 0/39, dead epilogue included. Segment continues with the CPU-player AI (linked-list) functions, not yet reconstructed. |
| joystick (`31dd`) | 1/1 COMPLETE | `joystick_to_step` (0005, segment-leading) **byte-exact** (**no `-N`**): subtract calibrated rest (0x6e56/0x6e58) and quantise each axis to -5/0/+5 by threshold 0x6e44. 0/145. **Key idiom:** written `*px = *px - rest` (explicit load/op/reload-ptr/store), NOT `*px -= rest` (which BC4 emits as a memory `sub`). See [pointer-compound-assign]. |
| strutil (`4f15`) | 2/2 COMPLETE | `out_of_memory` (0004) comes first: the EXE pushes its address as `3f15:0004`, so it belongs to this segment, not to savearea. `string_new_copy` (000e, segment-leading) **byte-exact** (no `-N`): `p = malloc(strlen(s)+1); strcpy(p,s); return p;` (strlen 0:5902, malloc 0:1e97, strcpy 0:584d). 0/60 first compile, dead epilogue included. |
| sysmenu (`4891`) | 17/17 COMPLETE | System Menu and the Yes/No box |
| laser (`3319`) | **6/6 COMPLETE** (`-N -v`; OBJ TEXT 0x692 == sum of true lengths) | `laser_fire` (0516, last) **0/384**: `void laser_fire(int x,int y,int power,double angle)` -- energy=power*10; endpoint `dx=(int)(cos(angle)*g_laser_range+x); dy=(int)(y-sin(angle)*g_laser_range)` (cos first then +x via fild/faddp; dy via fild y/fsubrp = y-product); sin/cos LEFT IMPLICIT (no prototype, like make_side_wave -- FP emulator returns via st0, masked); `switch(g_weapons[g_current_weapon].kind)` case 0 laser (make_side_wave + 3 laser_sound + walk_line(laser_step) + delay(0x64) + walk_line(laser_erase_pixel)), case 1 plasma (plasma_laser_setup + walk_line(plasma_laser_step)) -- the two trailing walk_line calls TAIL-MERGE (shared push dy,dx,y,x,call); step fns passed as far fn-ptrs (seg reloc masked); wraps the beam in tank_reflects_laser->tank_set_reflecting(1)/(0); trailing `return;` for the eb00. walk_line=171b:733, plasma_laser_setup=3d1e:ae, tank_set_reflecting=3912:91b, delay=0:9af6, g_laser_range=float@50c6. `laser_step` (01fe) **0/544**: per-pixel beam advance; the hit-test compare `p->f_target==g_aim` is a 32-bit **long ==** (one les, both halves dx/ax, cmp hi/lo) NOT two int compares (declare `long`); `t /= 0x14` (compound divide loads divisor first); end `if(energy<=0)return 0; if(hit)return 1; return 0;` all CONSTANT returns so BC4 shares ret-0/ret-1. `plasma_laser_step` (041e) **0/248**: 3-pixel texture column; `if(++g_plasma_anim>3)` (pre-inc reloads to ax); texel `*(g_plasma_tex+tx+ty*w)+0xc8` pointer-arith; tail inverted `if(hit==0){ if(y>top); return 0; } return 1;` -- the `if(y>top);` has an EMPTY body (no-op compare, jle+0 falling into shared ret-0) and the `if(hit==0){}return 1` puts return-1 as the jumped-to shared block. `laser_stub` (0004) **0/18** (`-N`): empty fire routine (`{ return; }`). `laser_make_side_wave` (0016) **0/194** (`-N -v`): precomputes the 15-point beam ripple -- `angle = g_phase + angle; sx = sin(angle)*amp; cx = cos(angle)*amp; for(i=0;i<0xf;i++){ t = i*freq/div; t = sin(t); wave_a[i]=(int)(t*cx); wave_b[i]=(int)(t*sx); }`. KEY: the sine arg is a SEPARATE statement `t = i*freq/div; t = sin(t);` (store+reload t), NOT one expression `t=sin(...)`; sin=0:1204, cos=0:13d1; freq/phase are qword globals, amp/div dword; block-scoped `t` in the loop; trailing `return;` for the eb00. `laser_erase_pixel` (00d8) **0/294**: erases the 3 beam strands (centre px==0xe6, +wave px==0xe7, -wave px==0xe8 each -> draw_sky_pixel) then cycles g_wave_idx (0..0xe). KEY: the x-wrap adjust is written `if(wrap==1){adjust}else return 0;` (adjust as the then-block, fall-through) so BC4 jne-s to the SHARED return-0 placed after the adjust -- the `if(wrap!=1)return 0;` form puts return-0 before the adjust (branch-placement). Remaining: laser_step (01fe, 544B), plasma_laser_step (041e), laser_fire (0516, last). |
| dirttower (`4baa`) | 1/1 COMPLETE | `unused_direct_fire_stub` (000e, segment-leading) **byte-exact** (`-N`): empty `{ return; }` fire routine (Dirt Tower?) started without a projectile. 0/18. |
| reassign (`3e76`) | 7/7 COMPLETE | Reassign Players dialog |
| dissolve (`265a`) | **3/3 COMPLETE** (`-N`): `dissolve_bit_width` (0005), `dissolve_all` (0027), `dissolve_some` (00fb). Galois 32-bit LFSR screen dissolve: walk a maximal-length LFSR (`unsigned long lfsr`, taps from `g_lfsr_taps[xbits+ybits]` dword table at 0xb28) over the WxH grid, `plot(x,y)` each in-range cell (x=high bits=`lfsr>>ybits` via the long-shift helper 0:1905, y=`(int)lfsr & ((1<<ybits)-1)`). `_all` ends with `plot(0,0)`; `_some` stops after `count` cells (count in si, no final plot). Locals declared in [bp] order; LFSR step `if(lfsr&1) lfsr=(lfsr>>1)^taps; else lfsr>>=1`. 0/34+0/212+0/197. |
| scatter (`2676`) | **5/5 COMPLETE** | `scatter_bit_width` (0003, 0/34, signed sar loop), `scatter_begin` (0025, 0/244, interleave setup -- reads the stored GLOBAL `scatter_bit_width(g_scat_xmax)` not the param), `scatter_set_range` (0119, 0/42), `scatter_get_position` (0143, 0/25) all **byte-exact** (`-N`). `scatter_next` (015c) **byte-exact** 0/169: the guards end in `break;` (not inline `return 0;`) with the `*px=../ *py=../ return 0;` output block placed AFTER the `for(;;)` -- that puts the output out of line and emits the break-trampoline + loop back-edge in the shipped order. The 'basic-block-ordering wall' was this source shape all along. |
| tracer (`4d1e`) | **7/7 COMPLETE** | `-N -v`. OBJ 0x50a == sum of 7 TRUE lengths (0x1f+0x8d+0x6a+0x42+0x245+0x44+0x129). `tracer_hit` 0/31; `missile_hit` (0021) 1/141 (far-call-opt on forward explode); `set_explosion_palette` (00ae) 0/106 (red->black ramp, ends `return (*g_palette_upload)(...)`); `blast_erase_pixel` (0118) 0/66; `explode` (015a) 1/581 (far-call-opt on forward draw_nuke_blast); `blast_texture_pixel` (039f) 0/68; `draw_nuke_blast` (03e3, last) 0/297. KEY idioms: sound colour arg is if/else TAIL-MERGE (push 0x64/push 0xc8 sharing one call), NOT a ternary (ax-materialize); `step` set via if/else with direct mem stores (`mov [bp-4],1`), not ternary; missile_hit mirrors funky_bomb_hit and ends `return explode(x,y,spread,0)` for the dead tail; explode+nuke need a trailing `return;` for the eb00 exit-jump; explode damage loop = fuzzyblast pattern (dist/dmg block-scoped, g_blast_damage float); blast_texture_pixel pointer-arith texture `*(g_blast_texture + (x-ox) + (y-oy)*stride)` + 0xc8 (unsigned char); fill_blast/draw_ring_tex take a far fn-ptr callback (draw_sky_pixel / blast_erase_pixel / blast_texture_pixel). |
| shield (`4191`) | 9/9 COMPLETE | Shields: absorb, recharge, activate, walk callbacks. C++ (inline is_dirt). |
| projectiles (`2a4a`) | **23/23 COMPLETE** | Shots in flight. C++, `-N -v -vi`. |
| game (`33a1`) | 17/17 COMPLETE | `src/game.cpp`. Main program and round loops; global Player and Team arrays. |
| disc (`4c70`) | 17/17 COMPLETE | circles and discs with wrap-around |
| uidisc (`4dcc`) | 19/19 COMPLETE | menu discs; no `-N` |
| deathmelt (`352c`) | **3/3 MODULE COMPLETE** | `melt_pixel` (0003) 0/68 (`c=(*g_get_pixel)(x,y); if(c>0x69) return; (*g_put_pixel)(x,y,random_below(5)+0xaa);` -- signed int `c`), `melt_remove_dirt` (0047) 0/130 (`n=random_below(9)-4;` horizontal `for(xx=x;xx<=x+n;xx++)`/`xx>=x-n` scan clearing land where `(unsigned)get_pixel(xx,y)<0x69`; n<0 branch never iterates -- shipped bug), and `death_melt` (00c9) **byte-exact 0/1174**: the sink-into-glowing-ground effect. **KEY: the only param is `struct player far *p`** -- [bp+6]=offset, [bp+8]=segment; a wrong `(p,a)` split added a phantom arg word to every draw call (576 diffs -> 6). Builds a 5- then 10-entry ember palette ramp from g_dirt_red/green/blue (dd4c/4e/50) via g_palette_set_entry (ef08) + g_palette_upload (eefc); drops a light beam (3912:08d5); sinks the tank a row at a time (`draw_dying_tank` 3912:7 with the far-ptr p, `melt_remove_dirt`, ember `melt_pixel` scatter) keyed on `random_below(0x13)` and a flag; fills the glow (nested si/di loops), redraws (3912:15d), then showers 0xc8 falling sparks with a rising tone (g_palette_read/rotate ef00/ef04, random_below) and restores the sky, ending `return restore_strip(p->x-15, p->x+15);` (void `return fn()` emits the final `eb00`). OBJ seg len 0x55c == 0x44+0x82+0x496 (full coverage). |
| speaker (`5571`) | 6 of 7 in this segment, COMPLETE | K&R C; no `-N` |
| mainmenu (`44ed`) | **15/15 COMPLETE** | Main menu and the seven settings menus. C++, `-N -v -vi`. |
| keyboard (`31e6`) | 14/14 COMPLETE | Keyboard hook, queue, polling and the interrupt 9 handler kb_isr (012e, not in the symbol list). |
| playersetup (`3014`) | 19/19 COMPLETE | `src/playersetup.cpp`. The setup screen of each player. |
| retreat (`3ef5`) | 8/8 COMPLETE | Retreat |
| controlpanel (`27a8`) | 18/18 COMPLETE | `panel_guidance_enabled` (000d) 0/66, `panel_battery_enabled` (00bc) 0/54, `panel_fuel_enabled` (00f2) 0/72, `panel_parachute_enabled` (013a) 0/47, `panel_trigger_enabled` (0169) 0/54, `key_is_digit` (019f) 0/38, `panel_threshold_enabled` (01c5) 0/36, `panel_update_guidance_stops` (01e9) 0/85 -- all byte-exact (`-N -v`). KEY idiom: guarded 0/1 predicates are ONE `if(A && B) return 1; return 0;` (shared return-0, return-1 first); range test = single `return(expr)`; the void loop fn needs a trailing `return;` for the dead epilogue. Uses g_current_player(5182)->inv(+0xb2 far ptr), item ids d554/d556/d566/d548, g_guidance_stops(1be8). `panel_shield_can_engage` (004f) **0/109 byte-exact** (`-N -v`, obj_off 0x42): the guards return 1 and the shared `return 0` is LAST (the earlier WIP had them inverted) -- `if(g_current_shield->fe<0){ if(player->f96!=0) return 1; } else { p=player->fc6; if(p!=g_current_shield || player->f96!=p->f2) return 1; } return 0;`. fc6 (shield far* @0xc6) used as a far pointer here (same 4-byte field laser_step compared as long). [[returning-if-else-nest-dead-jump]], PATTERNS pattern 3/13. `toggle_contact_trigger` (0e45) **0/114 byte-exact** (`-N -v`, first compile): `if(inv[contact_trigger]<=0){play_tone(0xc8,0x28);return;} play_tone(0x14,5); player->f2a^=1; if(g_panel_mode==0 && cfg_status_bar(5142)!=0){status_bar_save(44e7:1c5); status_draw_trigger(3713:229, player); status_bar_restore(44e7:147);}` -- no `enter` (no locals), player->f2a@0x2a added to the struct (verified no regression on the other 8). All calls external (far/masked), so position-independent. `control_panel_after_action` (067f) **1/239** (the 1 = far-call-opt on the forward intra-module call to toggle_contact_trigger at 0x6ad): three independent "widget changed?" blocks -- `if(dlg->items[g_wid_trigger(ce42)]->value != player->f2a) toggle_contact_trigger(1);` (NOTE the arg 1 -- toggle ignores it but the caller pushes it + pop cx; omitting it shifted 144 bytes), `if(items[g_wid_guidance(ce3c)]->value != player->f9a - g_item_no_guidance) set_guidance(player, value+no_guidance)` (2a16:14e9; es preserved across the player deref), `if(items[g_wid_shield(ce3e)]->value != g_current_shield->id){ g_current_shield = &g_shields[value] (0x616c stride 0x10, shl 4; store ds then off); if(panel_mode==0 && cfg_status_bar) status_draw_shield(player)(3713:0); tk_refresh(dlg)(3f19:37bc); } return 0;` -- the shield block holds the tk_refresh so an unchanged shield skips it. cp_item.value@0xe, cp_win.items[]@0x20; player.f9a@0x9a and shield.id@0 added (no regression). `control_panel_draw_shield_bar` (1131) **0/164**: the charging-animation strength bar; `if(g_shield_anim(1c18)!=0){ if(h==0) fill clear-box else {top=geom->f4+h-0x6a; if(f4-0x6a==top)top=f4-0x69; fill bar} }` then trailing `return;`. Two tail-merged `(*g_fill_rect)(ef14)(f4-0x69,f2+0x31,C,f2+0x3a,E)` calls (C,E differ per branch). KEY: `h` is a **register param in di** and `top` a **register local in si** -- BOTH must be `register` (top gets si first, pushing h to di); and the body must be wrapped in a POSITIVE `if(anim!=0){...}` guard (not an early `return`) so the skip and the fall-through converge on the same dead-epilogue jmp. geom{f0,f2,f4}@ce4c, player.f1a@0x1a added (no regression). `control_panel_action` (076e) **source-exact, 5 link-layout bytes** (`-N -v`): the widget action callback -- a switch on `dlg->items[which]->value` (1 use battery, 2 toggle parachute, 3 move tank = close panel & `return 2`, 4 engage shield). 0 genuine diffs; residual = 3 forward far-call-opt (use_battery/toggle_parachute/control_panel_draw_shields) + 2 bytes from the BACKWARD near call to panel_shield_can_engage, whose e8 rel16 displacement only matches once the whole 27a8 module is laid out ([[backward-near-call-position-dependent]]). Cases ordered by BODY address (1,2,4,3); case 4 body wrapped in `if(panel_shield_can_engage()!=0){..}` + one shared `break;`. New cp_item.f1e (far int* at 0x1e). Verify at the 2nd prologue occurrence (after_action shares the opening bytes). `control_panel_draw` (023e, 1089B=0x441) **source-exact, 2/1089** (`-N -v`, obj_off 0x231, first compile): the panel on_draw callback -- 3 separator lines via `(*g_draw_hline)(ef0c)(panel->x+4, panel->x2-4, panel->y+{0x20,0x57,0x7c}, player->f1a)`, then `if(g_panel_mode!=0)` centred-name box (two g_fill_rect + two draw_bevel(3dab:180), `c = win->x2-win->x-8-text_width(player->name); c>>=1;` with win->y held in a register local `dy`), `else` health/battery rows; the two arms MERGE (pattern 17) into common fuel/guidance/parachute drawing. draw_text(4589:684) is varargs: `draw_text(x, y, fmt, arg)`. Guidance colour line is a far-ptr truthiness test `if(panel_guidance_enabled) text; else dim;` (BC4: `mov ax,off; or ax,seg; je` -- the far ADDRESS of the fn tested for null). Guidance loop: `for(i=1;i<=g_guidance_base;i++){ if(g_guidance_stops[g_guidance_base+i]==0) continue; sprintf(...); draw_text(g_widoff_a[i]+panel->x-0x11, panel->y+0x67, buf); draw_small_icon(g_widoff_a[i]+panel->x-5, panel->y+0x67, no_guidance+i, g_color_text); }`. Tail `toggle_parachute(0); control_panel_draw_shields();`. The 2 diffs are forward far-call-opt (toggle_parachute, draw_shields). New struct fields cp_item f2@0x2/f48@0x48(have)/f4c@0x4c; player fa2@0xa2(far*). `tank_control_panel` (0930, 1301B=0x515) **BYTE-EXACT 0/1301** (`-N -v`, obj_off 0x923): the main panel dialog builder. Adding control_panel_draw completed the inner layout and resolved the former 2-byte backward-call residual to panel_update_guidance_stops (0x1e9) -- now 0 diffs. KEY shapes: (1) pattern 15 -- `w_a=win; w_a->on_draw=control_panel_draw;` a separate far-ptr var per field store (on_draw@0x14, on_change@0x18, f0c@0xc). (2) `tk_default` (3f19:17d0) is a far ptr passed BY ADDRESS -- declare `extern void tk_default();` (an `int` var pushes the value: -2 bytes/use, cascades). (3) The two panels MERGE: the defense branch (name+status labels) and the `else` normal-panel battery widgets both fall into COMMON code (parachute/trigger/edit/sliders/buttons) from 0xb21 -- only the first label + battery widgets are inside `if(g_panel_mode!=0){..}else{..}`; everything after is unindented. (4) widget-index globals per callback: battery=ce4a, parachute=ce46, trigger=ce42, threshold-edit=ce44, guidance=ce3c, shield=ce3e, shield-btn=ce3a, fuel=ce48. New fields: cp_item f0c@0xc/f16@0x16(far*)/f4c@0x4c, cp_win f0c@0xc/on_draw@0x14/on_change@0x18, player name@0xb6(far*)/f2c@0x2c (all verified no regression on the other 13). `control_panel_draw_shields` (0eb7) **0/634**: `assert()` with an empty true arm (pattern 18); text colours are `if/else` calls, the icon colour a ternary. `use_battery` (13dd) **0/798** on first compile. TEXT 0x16ee = 0x16fb - 0xd; the code at 16fb is `screen_wipe` (2917:000b). `control_panel_action` is now 3/450, forward calls only. Build with `-w-pro` (100-warning limit). |

`toggle_parachute` (11d5) **0/520** (`-N -v`): arm/disarm the parachute (flip player->f28 if owned, normalise to 0 if not), and while the panel is open redraw the widget box (only when toggling)/label/icon then tk_refresh, always updating the status bar in the normal panel. KEY idioms (all in [[coord-operand-order]]): draw-call X coords are `items[w]->fXX + win->x` but Y coords `win->y + items[w]->fYY` (+ operand order = BC4 eval order; swapping Y cut 257->190); the two colour choices are `if(c) set_text_color(X); else set(Y);` if/else (tail-merged call), NOT a ternary (which materialises to ax); the sprintf format is a NEAR array `char g_pchute_fmt[]` passed as ds:off (NOT `char far *`, 158->6); trailing `return;` for the -v dead epilogue. `register int toggle` (si). cp_win unified (x@0/y@2/x2@4/items@0x20) with cp_item geom f48/f4a/f4e/f50; player.f1a@0x1a. No regression on the other 11. Remaining module fns: control_panel_draw/action, tank_control_panel (dialog builder -> far-ptr-store wall), draw_shields, use_battery.
| pixellist (`37d2`) | 3/3 COMPLETE | C++ (new/delete) |
| itemdesc (`2ff4`) | **3/3 MODULE COMPLETE** | `item_description_draw` (0008) 0/144 -- two separator `(*g_hline)` lines; the LAST call must be `return (*g_hline)(...)` (g_hline retyped to int) for the exit-jump eb00 -- it had been under-measured by 2 bytes before (cf. verify-full-function-length). `item_description_done` (0098) 0/21: `return 1;` (Done button). `show_item_description` (00ad) **byte-exact** 0/353: the "Description" window -- `tk_open` handle, `win2->draw = item_description_draw` (far fn-ptr field at +0x14, offset literal + masked seg), a label (tk_2577) whose id -> g_item_sel, the item name `g_weapons[item].name` (far ptr, stride 0x34 @ 0x11f6), two **variadic** `tk_button` (3f19:2862) calls passing `&item_description_done` as the far callback, tk_setfont/tk_fill/three tk_show_ctrl/tk_run/tk_close. Needs three separate far-ptr window copies (win/win2/win3) + `register done_ctrl`(si). Param is `(far ctx unused, int item)`. OBJ seg 0x206 == 0x90+0x15+0x161. *(was 1+)* |
| sell (`40f5`) | **7/7 COMPLETE** | `sell_offer` (0005) 0/107 (FP+long-mul price). `sell_draw_offer` (0070) 0/160: two sprintf calls (offer -> buffers) + text_width + centred draw_text; KEY slot order -- the `long offer` is the LAST-declared local (lowest addr), `x`/`width` first. `sell_dialog_draw` (0110) 0/303: two raised-edge hlines + two draw_item_value (items[g_ctrl]->f48/f4c) + set_text_color + `sell_draw_offer(dlg)` (itemdesc-style, items[] far-ptr array at dlg+0x20, ybase +0x4e). `sell_quantity_changed` (023f) 0/125: `if((int)items[idx]->value != g_sell_quantity){ erase; set qty; redraw; }` (double field +0x26, masked ftol). `sell_accept` (02bc) 0/71: `g_sell_player->inv[item]-=qty` (memory-op), credit_player, g_sell_done=1. `sell_dialog_key` (0303) 0/77: a 2-case **switch** on items[key]->key_code (0xffb8/0xffb0) -> adjust_quantity with +1/-1 (tail-merged); cases ordered 0xffb8-first so BODY order matches (value table sorted ascending). All `-N -v`. `sell_item_dialog` (0350, 828B) **0/828**: the far-ptr-field-store "wall" was PATTERNS pattern 15 -- a SEPARATE pointer per callback store (w1=win; w1->on_f1c=cb; x3, temps bp-0xc/-0x10/-0x14) + a 4th pointer for tk_set_bounds declared in an INNER BLOCK (lands bp-0x1a, below the hidden FP temp at bp-0x18) -> enter 0x1c. Plus the parachute check sits INSIDE the if(g_sell_done) block, and a trailing return; for the dead eb00. DEBUNKS the wall; unblocks identify_tank + tank_control_panel. [[far-ptr-field-store-spill]] corrected. |
| digits (`4e50`) | **3/3 MODULE COMPLETE** | `write_digits_commas` (000c) 0/155, `write_long_commas` (00a7) 0/73, `long_to_string_commas` (00f0) 0/29 -- all byte-exact (no `-N`, `-v`). Recursive thousands-separator formatter: `g_digit_depth` (eef2) depth counter, digits via `g_digit_chars` far ptr (6e16), comma every 3rd from the right, NUL at depth 0. write_long_commas adds a leading '-' (`*buf++='-'` = inc offset only) and negates. long_to_string_commas formats into near array `g_number_buf` (eea2) and returns it as a far ptr. Backward self/intra-module calls are near in the OBJ. OBJ seg 0x101 == 0x9b+0x49+0x1d. Consolidated from the stale numfmt.c (removed).
| intdist (`2fa0`) | 4/4 COMPLETE | Distances and the Identify Tank panel; C++ (arbint temporary in identify_tank_draw). |
| sky (`42c2`) | **24/24 COMPLETE** | The sky (was star.c). C++, `-N -v -vi`; the seven sky classes are unused in the game. |
| shotfall (`4bac`) | **5/5 COMPLETE** (`-N -v`; OBJ 0x3bf == sum of true lengths) | `is_shot_falling` (0000) 0/61: `return g_projectiles[i].vy < 0.0;`. `is_shot_near_tank` (003d) **0/207**: `for(j..) { if(g_players[j].alive==0 || g_projectiles[i].owner==&g_players[j]) continue; d=(int)(px-x); if(d<-15||d>15) continue; d=(int)(py-y); if(d<-15||d>15) continue; return 1; } return 0;` -- the `||`+`continue` form (NOT the de-Morgan `&&{}`), confirming PATTERNS pattern 3 (was wrongly parked as a trampoline wall). `is_path_clear` (010c) 0/171. `choose_horz_direction` (01b7) **0/117**: nested ternaries `d = d<0 ? ((right-b)+(a-left) < -d ? -1 : 1) : ((right-a)+(b-left) < d ? 1 : -1); return d;` and `return a<b ? -1 : 1;` -- BC4 jumps (jcc) to the ternary ELSE arm, so write the condition in `<` form (PATTERNS pattern 13); `d` stays in a register. `horz_guidance_start` (022c, 403B, last) **0/403**: shared `return dir` via positive `if(is_path_clear(..)) return dir;`, the wrap flips `dir = dir<0 ? 1 : -1;` (reversing bug), non-wrap sign `dir<0 ? -1 : 1`; the vy>=0 non-wrap case is NOT in an `else` (the wrap body ends in return 0, so no skip-jmp -- PATTERNS pattern 13). Backward calls to choose_horz_direction/is_path_clear verify once the module is laid out. All three "walls" here were source-shape, cracked straight from PATTERNS.md hypotheses. |
| lineoff (`420d`) | 4/4 COMPLETE | `src/lineoff.cpp`. `shooter_aim` 0/770: C++, `abs()` from stdlib.h is inline and leaves a parameter slot. |
| flame (`2d4f`) | 8/8 COMPLETE | Death flames and the fractal mountains. |
| filedlg (`400b`) | 8/8 COMPLETE | file name box, error box, save and restore |
| pointer (`54e7`) | 19/19 COMPLETE | C++ (static constructor for the arrow colours); no `-N` |
| plasma (`3869`) | 6/6 COMPLETE | Plasma textures; C++ (inline abs). |
| firewall (`2d0b`) | 9/9 COMPLETE | Failed-check counter and the scorch.dbg log. `debug_print_category` prints the format instead of the text (original bug). |
| fuzzyblast (`4451`) | **4/4 COMPLETE** | `-N -v`. OBJ 0x60b == sum of 4 TRUE lengths (0xe6+0x7a+0x1f6+0x2b5). `fuzzy_blast_disc` (000f) 0/230; `fuzzy_blast_erase` (00f5) 0/122 (`||` out-of-bounds guard + field-edge x-wrap, then get_pixel + draw_sky_pixel where colour>=0xaa); `fuzzy_blast_death` (016f, incl the death_part label) 0/502; `fuzzy_blast_damage` (0365, last) 0/693. KEY idioms: bbox init is CHAINED `g_blast_xmin=g_blast_xmax=x;` (copy to ax, store both, no reload); g_palette_set_entry(ef08)/g_palette_upload(eefc) are far fn POINTERS -> `(*ptr)()` indirect (ff1e); death radius arg literal is `0x14-i+0x14` (mov 0x14;sub si;add 0x14), damage radius is `2*r-i` (mov di;add ax,ax;sub si -- the 2*x mul form, NOT r+r which reloads); damage `dist`/`dmg` block-scoped inside the alive-check so they take the -0x24/-0x26 slots BELOW the fn-level FP-cast temp (-0x1c); damage FP: dist=sqrt(blast_dist_sq(x,y,px,py)), if((double)r>dist) dmg=(int)((r-dist)*g_falloff[627c float]/r); dmg=(g_current_weapon+1)*dmg; clamp>0x64->0x6e; player_damage(&g_players[i],dmg,1). g_players stride 0xca. |
| liquid (`36e6`) | 7/7 COMPLETE | Napalm and Liquid Dirt |
| award (`4098`) | 6/6 COMPLETE | `src/award.cpp` (score.cpp in the original). Payouts; `score += amount` uses the inline arbint operator. |
| rankings (`3cc4`) | 16/16 COMPLETE | `src/rankings.cpp`. Rankings between rounds and the final screen. |
| screenwipe (`2917`) | 10/10 COMPLETE | Seven screen wipes; only wipe_blocks_random is used. |
| tankicon (`49d4`) | 10/10 COMPLETE | Tank icons, shapes, pixel lists and outlines. |
| tankpanel (`3667`) | 4 of 5 in this segment, COMPLETE | Move panel, tank steps. gfx_set_position (07c1) is the separate gfxpos.asm. |
| riotfire (`3f76`) | 4/4 COMPLETE | Riot weapons: `riot_arc` walks an arc in steps of 0.3 rad. |
| clearpath (`2276`) | 6/6 COMPLETE | Line-of-fire tests. `barrel_clear_distance` looks down because it adds the sine (original bug). |
| dbgprintf (`4e60`) | 4/4 COMPLETE | Developer output. No `-N`. |
| drawicon (`2f71`) | 6/6 COMPLETE | icons.cpp in the original. Icons are `char [125]`; a struct would be padded to 126 by `-a`. |
| sineland (`2e50:0ee9`) | 2/2 COMPLETE | `src/sineland.cpp`. Land from sine waves; unused. Own file, see "Data check". |
| messages, videomodes, gfxvars | no code, data COMPLETE | See "Data check". |
| guidance (`2e50`) | 6/6 COMPLETE | `src/guidance.cpp`. Heat, horizontal, vertical and Lazy Boy guidance. |
| teams (`4a4c`) | 20/20 COMPLETE | `src/teams.cpp`. The Team class and the teams dialog. |
| meteor (`3581`) | 5/5 COMPLETE | Stars sky meteor: circle arithmetic in 16.16 fixed point (union of long and two words). |
| droptanks (`2975`) | 4/4 COMPLETE | `src/droptanks.cpp`. Falling tanks and parachutes. |
| tanksbtw (`24c8`) | 4/4 COMPLETE | `src/tanksbtw.cpp`. `choose_target` 0/601 was the first function with C++ class objects to match. |
| statshld (`4713`) | 6/6 COMPLETE | Status bar cells. |
| exitquote (`269a`) | 1/1 **MODULE COMPLETE** | `print_exit_quote` (0001, only fn) **byte-exact** (`-N`): pick a random quotation, split into up to 3 lines at '\n' via far strchr, draw centred in a box with the author. 0/401. The fork draft was exact but for the tail: `return draw_text(d11a7)` (declared int) for the single eb00. *fork-drafted; exit-jump only.* |
| mirvdmg (`35d5`) | 3/3 COMPLETE | MIRV and Death's Head. |
| drawtank (`4912`) | 15/15 COMPLETE | tanks, barrel, shield rings, parachute; C++ (inline function) |
| environment (`323a`) | 24/24 COMPLETE | `src/environment.cpp`, `src/land.h`. Sky, wind, walls and the landscape classes; static constructors at the end. |
| hangdirt (`2a1e`) | 3/3 **MODULE COMPLETE** | `find_hanging_dirt` (0007) + `find_dirt_gap` (0059) + `drop_dirt` (0107, 0/454: `g-=5` memory-op, `(c=gp(),c)>=K1&&c<=K2` scan loop, `(int)` cast for signed jg) **byte-exact** (find_hanging_dirt's 1 byte is the expected far-call-opt) |
| leapfrog (`3382`) | 1/1 **MODULE COMPLETE** | `leapfrog_hit` (0006) **byte-exact** (`-N -v`). 0/494. Projectile field 0x2a is a far pointer; the speed divisor at 0x50d0 is a `float`. |
| lightning (`480f`) | 4/4 COMPLETE | Storm. |
| keytables (`565a`) | 2/2 **MODULE COMPLETE** | The game's own keyboard helpers (user-flagged: not in the Fastgraph driver). Built `-ml -v` (NO -N, plain push-bp prologue). `key_to_scancode` (0003) 0/16: `return g_getch_to_scan[code]` (word table 0x9510) -- the dead second `pop bp;retf` epilogue reproduces naturally under -v for this shape. `scancode_to_char` (0013) 0/62: `if(scancode>=0xa8) return 0; c=g_scan_to_char[scancode]` (word table 0x9910); `if(c<0x80 && (g_ctype[c]&8) && (shift&3)) return toupper(c)` (ctype table 0xc2eb byte-indexed, bit 8=letter; toupper 0:21e2); `return c`. |
| plasmafx (`3770`) | **5/5 MODULE COMPLETE** | `plasma_fire` (0009) **byte-exact 2/756** (the 2 = far-call-opt nops on the forward plasma_explode calls; 0 real diffs; function is 0x2f4=756 bytes). The battery-count dialog: toolkit event loop (3ed0/3dab/3ea1/4589 + ef0c/ef10/ef14 far-ptr draws, all masked). count==0 -> fire a min-radius blast and return; else draw `count` battery boxes, run a `for(;;)` event loop. Mouse click maps to `ev=(v6-0x69)/0xa+2` (battery row) or `ev=0x1c` (Fire button); a **12-case switch** (`case 0x1c: case 0x39:` confirm, then `case 2..11:` hover-highlight) dispatches. **KEY: BC4 sorts the switch value table ASCENDING (2..0xb,0x1c,0x39) but emits handler BODIES in SOURCE order** -- so the confirm case must be written FIRST to land its body at 0x219 before the hover body at 0x26d (130->2). Confirm fires `plasma_explode(cur->x, cur->y, (radius_max-radius_min)*nsel/0xa + radius_min)` and consumes nsel batteries (`inv[g_item_battery]-=nsel`). Other idioms: one far-ptr `win` local; `if((ev==0x80)){ if(mouse_poll(&v6,&v8)!=0){...} }` (result tested live, no buttons var); hover color `int color` **block-scoped in the case** so it lands at bp-0x14 below the switch temp bp-0x12; register nsel(si)/k(di). Switch tables at the fn tail added NO pad diff (0x30-byte table keeps draw_pixel word-aligned). OBJ seg 0x622 == 0x2f4+0x88+0x66+0x32+0x20e (full coverage). Also: `plasma_explode` (041d) **byte-exact** 0/526 (`-N -v`, FP, 144 masked; fork-drafted + fixed): grow a plasma ball ring-by-ring (textured/flat per g_plasma_texture, odd/even sound), 0x81-frame crackle, palette-fade to blue, erase, then damage every living tank in range `(int)((radius-dist)*g_plasma_damage/radius)+80`, capped 110, sparing the shooter. Fixes over the draft: `radius` is a **register param** (di, cached before the stack probe) not a separate local; trailing `return;` for the eb00; `damage` **block-scoped** inside the hit `if` so it lands BELOW the fn-level FP-conversion scratch (bp-0x12 vs bp-0x10). NOTE seg 3770 != src/plasma.c (seg 3869). Also byte-exact: `plasma_draw_pixel` (02fd) 0/136, `plasma_flat_pixel` (0385) 0/102, `plasma_erase_pixel` (03eb) 0/50. draw/flat skip the shooter's own tank and dirt pixels (0x50..0x68) via `if(&g_players[c/8]==g_current_player || (c>=0x50&&c<=0x68)!=0) return;` (|| guard, materialized &&); draw's texture uses **pointer arithmetic** `*(g_plasma_texture + (x-box_x0) + (y-box_y0)*stride)` (folds x into the ptr first, left-to-right) not `arr[idx]`; erase compares `(unsigned)get_pixel()>=0xc8` (jb). g_get_pixel/g_put_pixel far-ptr calls at eef8/eef4. Remaining: plasma_fire (0009). |
| choosetarget (`1a69`) | **2/2 MODULE COMPLETE** | `target_nth_tank` (02b1) 0/328 (Player stride 0xca; inner guard one `if(marks[j]==0 && g_players[j].x<minx)`), and `choose_target_dialog` (0002) **byte-exact 1/687** (1 = the far-call-opt byte at 0x131 on the forward call to target_nth_tank; 0 real diffs). The "Choose Target" box: a toolkit event loop over the unnamed 3f19 window library + 44e7 mouse layer (all masked external calls). Keys cracking it (576→1): (1) **one far-ptr param**, `void choose_target_dialog()` has NO args but the window handle `win` is a `far*` local at [bp-4]/[bp-2]; the toolkit far-ptr fields +2/+6 are accessed via repeated `les bx`. (2) register order: declare `flag` before `ev` so flag→di, ev→si (BC4 gives first reg-var di here, cf. target_nth_tank i/j). (3) `while(get_event()!=0x80);` empty-body while gives the entry `eb00`; dispatch is `if(ev!=0x80){keyboard}else{mouse}` (je to the else/mouse block). (4) the digit test must be `if(target_nth_tank(k)==0) beep; else flag=1;` (branch-placement: di=1 is the jumped-to arm). (5) the mouse bounds test is assign-in-condition `if((buttons=mouse_poll(&mx,&my))!=0 && g_field_left<=mx && mx<=g_field_right && ...)` -- keeps `or ax,ax` live (plain stmt reloads [bp-0xe]) AND writes each bound `LIMIT<=var`/`var<=LIMIT` in the order the operands load. (6) trailing `return;` forces the 3-way convergence `eb00 jmp epilogue`. Sentinel: when no tank is hit and the pixel at the click is sky (`<0x50`), target = `(struct player*)&g_dirt_red` (ds:0xdd4c). OBJ seg 0x3f7 == 0x2af+0x148. |
| walkline (`271b`) | 9/9 COMPLETE | `walk_line` (0733) **byte-exact** 0/232 (`-N -v`): generalized Bresenham that calls a far function-pointer `(*fn)(x,y)` per point and stops when it returns 0. 11 locals mapped incl. a block-scope swap temp (lowest slot). Idioms: `register int dy,dx` DECL ORDER sets si/di (dx->di); doublings written `x+x` not `2*x` (orig uses `add ax,reg`, not `add ax,ax`); branch-placement inverted to `if(d<0){major}else{diag}` (d<0 arm fall-through); in-loop exit is `return;` (jumps past the loop-exit eb00 straight to the epilogue) NOT `break;` (which merges with it). Also byte-exact (added in segment order, verified at shifted objoffs): `static_ball_pixel` (0427) 0/124 -- 1-in-4 crackle pixel with wrap-around walls (`||` field-bound guards, wrap math, trailing `return;` for the eb00); `static_ball_mirror` (04a3) 0/107 -- walk_line callback plotting 4 quadrants (backward intra-module near calls to static_ball_pixel match since the relative distance is preserved), `return 1`; `static_ball_erase_pixel` (050e) 0/53 -- ball colour->sky, trailing `return;`. death_static_ball (0543) sits between erase and walk_line in the EXE (walk_line now compared at objoff 0x11c). `death_siren` (03b5) 0/114 -- cycle the dying tank's 8 colours 40 times with a rising 1000..4000 Hz tone (`freq+=200; if(freq>4000) freq=1000`), palette calls `(*g_palette_set_block)(c,8)`/`(*g_palette_rotate)(c,8)` with `c=color` copied each iteration, `sound(freq)` else `delay(5)`, `nosound()` at the end. `tank_fly_apart` (081b) 0/105 and `tank_crumble` (0884) 0/89 -- grab the tank's pixels (`grab_tank_pixels(p,&count)`), scatter/slide them, `free()`; both straight-line void fns that need a trailing `return;` to emit the dead second `leave;retf` epilogue the shipped build has (bare-call + explicit return). `death_static_ball` (0543) **byte-exact** 1/496 (the 1 is the expected walk_line far-call-opt byte; 146 FP masked): a crackling colour-250 ball grows radius 5->random(60)+45 in steps of 2, 4 angular sub-steps each; per step `angle=(double)deg*(pi/180)`, `offset_to_screen(0,0,(int)(radius*sin(angle)),(int)(radius*cos(angle)),&sx,&sy)`, `deg+=random_below(30); if(deg>90) deg-=90`, optional `sound(10000)`, `walk_line(0,0,sx,sy,static_ball_mirror)`, `nosound()`; then `kb_poll_scan()` per radius; then damages every living tank with `sqrt(distance_squared(x,y,p->x,p->y))<max_radius` via `hit_tank(p,20,1)`, skipping the dying tank; finally `walk_disc(x,y,max_radius,static_ball_erase_pixel)` + `mark_dirt_radius(x,max_radius)`. **Key idioms**: (1) FP ops are MASKED by cmpfn and the RTL sin/cos/sqrt/ftol calls are external relocations (seg+off masked) -- so only the integer structure, stack/arg layout and loop shape must match; (2) the int->double conversion temp lands at bp-0xe (above sx/sy) only when `sx,sy,angle` are declared in a NESTED BLOCK (fn-level FP temp allocates higher; block locals below); (3) the self-tank skip is written `if(p->x!=x || p->y!=y){ body }` (|| wrapping the body -> `jne body`+`je continue`), NOT `if(==&&==) continue;` (which adds an extra jmp). x is cached in di (heavily-used param). Remaining 271b: tank_dies (0005). |
| moronai (`362c`) | 3/3 COMPLETE | `src/moronai.cpp`. `moron_buy` 0/499 uses arbint. |
| deathstar (`4be7`) | 1/1 **MODULE COMPLETE** | `death_star_burst` (000f, only fn) **byte-exact** (`-N -v`). 0/1146 (1146 bytes, 146 masked). Death's-Head effect: a 10-slot round-robin scheduler spawns 60 growing `+` crosses at random angle(`random_below(360)*g_deg2rad`)/distance(`random_below(10)`) around the tank via sin/cos, grows/erases/redraws each, tracks the y-extent (ymin/ybound), then erases the leftovers and restores the touched strips. Idioms, all needed together: (1) **FP locals `rad,dist,dy,dx,angle` declared in the spawn `if`-BLOCK** (not fn top) so the random int-scratch lands at [bp-6] above them and `angle` (declared LAST) at [bp-0x22] -- block-scope slot lever; (2) the `(double)random` round-trip needs a **named `double angle` intermediate** (`angle = random_below(360); rad = angle * g_deg2rad;`) -- inline `(double)random_below()*k` folds to `fild;fmul` and drops the [bp-0x22] temp (frame 0x6a vs 0x72); (3) **ymin declared before ybound** so BC4 gives ymin the di register and ybound memory [bp-4] (min-tracker=register, matching the orig; `register` kw is ignored under `-v`); (4) tail `return restore_strip(ymin,ybound);` for the single `eb00`. g_deg2rad dbl 0x6814, g_510e flag, field bounds ef42/ef3c; place_offset 3dcc:00a1, erase/draw_point 39d4:0463/037b, restore_strip 162c:0104. |
| chooser (`2132`) | **2/2 MODULE COMPLETE** | `chooser_aim` (000f) **0/225** (`-N -v`): final `return;` needed. `chooser_after_shot` (00f0) **0/55**: `if (p->ai_method->after_shot != 0) (*p->ai_method->after_shot)(p); return;` (aitype->after_shot far fn ptr at +0xc; null-check `or lo,hi; je`; call reloads p->ai_method). |
| poolaim (`415d`) | 2/2 COMPLETE | `poolshark_after_shot` (0241) **0/259** (FULL true length 0x103; the final `p->angle--;` needs a trailing `return;` for the dead `leave;retf` second epilogue -- an earlier 0/255 compare was 4 bytes short of the next symbol) (`-N -v`): bounce-aim tracker, runs only for wall type 3/4 — guard `if (g_wall_type==0 \|\| (g_wall_type!=4 && g_wall_type!=3)) return;` (three cmp&je sharing one early return). Uses `abs()` intrinsic (cwd;xor;sub) with each arg stored to a named local first (`d1=p->x-p->x; dxabs=abs(d1);` — note the `p->x - p->x` self-subtraction is a real game bug; BC4 at -N doesn't fold it), locals declared results-then-temps `dxabs,dximp,d1,d2` so slots are dxabs@-2 dximp@-4 d1@-6 d2@-8 (enter 8,0). Inner `if(angle==0x5a){ai_target=0; return;} return;` needs BOTH returns explicit for the two separate -v epilogues. `poolshark_aim` (000c) **0/565**: the draft had the `atan2` arguments swapped (`atan2(dy, aimx)`; the last argument is pushed first). `count>0` check is `assert()` (line 32 of `shark.cpp`). Final `return ai_finish_aim(p);`. |
| digger (`251b`) | 9/9 COMPLETE | Diggers, Sandhogs, tunnels; C++ (inline is_dirt). |
| funky (`2dce`) | 4/4 COMPLETE | Funky Bomb: side blasts and trails. |
| aisolve (`44b2`) | **3/3 COMPLETE** | `ai_solve_shot` (000a) 0/345; `spoiler_aim` (0163) 0/400; `spoiler_after_shot` (02f3) 0/189. `-N -v`. seg0 len 0x3a6 = sum, whole module covered. spoiler_aim: `&&` blocks (not `continue` guards) for both tank scans; for-init comma `(j=0, flag=0; ...)` to emit j=0 first; `if(flag==0){...;return;} spoiler_aim(p); return;` (separate per-branch returns, recurse as jumped-to block); final `return ai_finish_aim(p);`. spoiler_after_shot: three `&&` candidate blocks, final `return ai_correct_aim(p);` for the trailing dead epilogue. |
| tosser (`4b6b`) | 3/3 COMPLETE | `tosser_aim` (0007) 0/247; `ai_correct_aim` (033c) **0/194** (full length; a trailing `return;` after the final `p->power+=10;` emits the dead `leave;retf` second epilogue; abs-result temps declared before raw-diff temps -2/-4/-6/-8; `(top+bottom)/2` signed-div; `g_is_cavern==0 \|\| mid<impact_y` short-circuit); `tosser_after_shot` (00fe) **1/574 source-exact** (1 = forward far-call-opt on ai_correct_aim). `-N -v`. Coverage: 0xf7+0x23e+0xc2 = 0x3f7 = TEXT len. **tosser_after_shot debunked the "shared-trampoline threading residual" WALL**: it was source shape -- the nearest-tank scan guards must be TWO `\|\| ... continue` early-exits (`if(p->unreachable[si]!=0 \|\| g_players[si].alive==0) continue; if(XSIDE(..)!=XSIDE(..)) continue;`), which makes BC4 thread both skips onto the loop's single `jmp continue` trampoline (the 1995 layout). The previous WIP used a positive nested `&&` block (separate `je proceed; jmp continue`). Went 370 -> 1. See [[shared-trampoline-threading-residual]] (now DEBUNKED). |
| syncround (`4855`) | **4/4 COMPLETE** | Synchronous play mode (4 fns). `-N -v`. OBJ TEXT len 0x3b3 == sum of 4 TRUE fn lengths (next-symbol - this; 0x2cf+0x4c+0x4a+0x4e=0x3b3), whole module covered exactly. `tank_outline` (0373) is **0x4e=78 bytes** (NOT 0x4b -- it has a dead trailing `pop bp;retf` second epilogue); a plain if/else-tail-merge of the two `walk_tank_outline` calls needs an explicit trailing `return;` AFTER the if/else to emit that dead epilogue (a `return walk(...)` in each branch instead adds a spurious dead `jmp`). 0/78. `play_round_synchronous` (000e, leading) **3/719** (3 expected far-call-opt `9a`->`90` on the 3 forward `tank_outline` calls) -- the big round driver. Idioms that cracked it: (1) `idx = 0;` at the function top before the main `while` (redundant-but-present init of the enum counter [bp-6], 511->317); (2) ALL three loop advances are pre-increment-in-condition `if(++i==cfg_maxplayers)i=0;` / `if(++start>=cfg_maxplayers)start=0;` -- materializes the var to ax (`mov ax,si;cmp ax,[max]`) where `i++;if(i==max)` would `cmp si,[max]` directly (317->191); (3) after `g_current_player=cur`, the fire/post-fire bodies read `g_current_player->weapon`/`->control` (RELOAD the global via `les bx,[0x5182]`) and pass `g_current_player` (not the local `cur`) to the control-handler vtable calls (191->13); (4) trailing `return;` after `g_current_player=0;` for the tail `eb00` (13->3). Structure: `while(round_over()==0){ fg_poll; fast-mode setup; aim phase (circular si from start, di=0..maxplayers, per-player player_aim_begin + computer_aim/human-input, tank_outline(cur,0)); mass-kill-in-aim handler (for k<=di erase-outline, handle_mass_kill, return); leave-game check; fire phase (status clear, anim_begin, fire loop si/di calling fire_weapon, while(projectiles)anim_step, post-fire enum_tanks loop calling g_control_handlers[control].after_fire/.step, round_cleanup, commit_frame(1), start wrap); } g_current_player=0;`. The tank-outline overlay sub-unit (all 3 verify position-independently -- the callbacks are passed to the walker as masked far-ptrs, no backward near calls). `tank_outline_draw_pixel` (02dd) **0/76** + `tank_outline_erase_pixel` (0329) **0/74**: pixel callbacks, a POSITIVE `&&` guard chain `if(g_field_left<=x && x<=g_field_right && g_field_top<=y && y<=g_field_bottom && (*g_get_pixel)(x,y) > 0x69) (*g_put_pixel)(x,y,0xff);` (draw) / `== 0xff) draw_sky_pixel(x,y);` (erase) -- the `&&`-guard-a-statement form short-circuits each term DIRECTLY to the epilogue (`jg/jbe END`), matching; the `||`-return form instead trampolines (guards jump to a shared `jmp END`, +inverted). g_get_pixel must be `unsigned (far*)()` for the `jbe` on 0x69. Field bounds: g_field_left 0xef42, g_field_right 0xef3c, g_field_top 0xef40, g_field_bottom 0xef38; g_get_pixel 0xeef8, g_put_pixel 0xeef4 (far fn-ptrs). `tank_outline` (0373) **0/75**: `if(cfg_sky==6)return; if(mode==0){set_palette(0xff,0x3f,0x3f,0x3f); walk_tank_outline(tank,tank_outline_draw_pixel);} else {walk_tank_outline(tank,tank_outline_erase_pixel);}` -- the two walk calls tail-merge (only the callback far-ptr differs; `push tank; call walk` shared); tank is `char far *` (one param, 2 stack words). walk_tank_outline 49d4:636, draw_sky_pixel 42c2:1519, set_palette 456b:5. TODO: `play_round_synchronous` (000e, leading, 719 bytes) -- the big round driver, still to reconstruct; will be prepended in segment order. |
| simround (`4249`) | **9/9 COMPLETE** | Simultaneous play mode. `-N -v`. seg0 len 0x788 = sum of all 9 fn lengths, whole module covered (all residual diffs are expected far-call-opt / jump-table-pad). The 4 status-bar fns: `draw_small_bar` (05f2) **0/112** a 6-wide bar 0..10 tall drawn via a far fn-ptr `(*g_fill_rect)(x1,y1,x2,y2,col)` (0xef14): clamp value `if(v>10)v=10; else if(v<0)v=0;`, bg part `if(v!=10)` in g_color_black(0xef2c), used part `if(v>0)`, trailing `return;` for the tail eb00. `status_draw_power_bar` (0662) **0/82**: `v=p->want_power; if(v<=0)v=0; else v/=100;` -- the INVERTED test (v<=0 first, zero as fall-through) puts the divide block jumped-to AND `v/=100` (compound) loads divisor-before-dividend to match (plain `v=v/100` loads dividend first = 5 diffs); `return draw_small_bar(p->slot*6+g_bar_x_power, g_bar_y+1, v, p->color_index)`. `status_draw_shield_bar` (06b4) **0/91**: guard `if(g_status_bars==0)return;` then `v=shield_percent(p)/10` (stack local, enter 2). `status_draw_health_bar` (070f) **0/136**: long health, `if(p->health<=0)v=0; else v=p->health*10/p->full_health;` (inverted again; long*10/long via masked RTL helpers; the `>0`-style long compare three-way comes out of the <=0 source). Player fields: health(0xa2 long), full_health(0xa6 long). `simultaneous_computer_step` (03d6) **2/540** (both diffs are the low byte of the two backward `call flash_player_colour` displacements, each off by 1: these backward near calls SPAN player_action's jump-table pad, so TLINK's inserted pad byte makes the EXE displacement 1 larger than the un-padded OBJ -- expected, same family as far-call-opt). Advances one living computer each frame: round-robin `g_simul_index`(0x6218) over g_simul_computers, compacting dead entries (`do{inc;wrap;if(dead){count--;sc[idx]=sc[count];}}while(dead)`); set g_current_player; if shot_in_air return; if `target(0xae/0xb0 far ptr)==0 || target->alive==0` re-aim via `(*g_control_handlers[control].step)(cp)` + clamp aim_angle(0x32) to 0..0xb4, aim_power(0x34)>=0, reset weapon_sel(0x36) if `inventory(0xb2 far ptr)[weapon_sel]==0`; then power phase then aim phase. KEYS: want/diff must be BLOCK-SCOPED `register int want,diff;` inside the power `if` (fn-level spills want to stack -> wrong enter 2; block-scope lets BC4 reuse the dead si weapon_sel-scratch -> both in si/di, enter 0); aim phase is `while(barrel_angle()!=aim_angle){ if(>)turn(-1) else turn(1); return; }` (body-before-test entry-jump) then select_weapon/flash/`return fire_weapon()` for the tail eb00; the +/-15 power step is the historical bug (`if(diff<-15)diff=-15; else diff=15;`). `simultaneous_player_action` (02fe) **1/216** (the 1 diff is the expected switch-jump-table pad byte at tail 0x3d5; **later fns verify at obj_off-1** past the table). Jump-table switch(key) 6 cases 0-5: 0/1 `turn_barrel(cp,±1)` (tail-merged), 2/3 `adjust_power(cp,±2)`+`flash_player_colour(player,1/0)`, 4 clear held key + fire if no shot, 5 clear held key + `cycle_weapon(1)`+flash(player,2); cases 2/3/5 tail-merge the flash call (mode pushed per-case). KEY: cases 4&5 index `g_held_keys[player]` via a spilled temp -> needs TWO DISTINCT function-level locals `int n,m` (n for case4@[bp-2], m for case5@[bp-4]); same-named block-locals COALESCE to one slot (enter 2, wrong) -- distinct names give enter 4. g_current_player=&g_players[player]; g_current_weapon(0xe344)=cp->weapon(+0x16); cp->shot_in_air@0x2e. backward near call to flash_player_colour (0x255, in-module) verifies. `simultaneous_poll_players` (01ee) **1/103** (far-call-opt on forward player_action call): positive `if(g_held_keys[i]!=0 && alive!=0){ for(j<6) if(g_player_keys[i][j]==g_held_keys[i]){flag=0; action(i,j);} }` + trailing `return;`. `flash_player_colour` (0255) **0/169**: 0 black/1 white/else inverted palette flash; the 3-way dispatch is a `switch(mode)` with the DEFAULT (last) case's `break` DROPPED so its tail-merged `set_palette(ci,...)` call flows into the restore `set_palette(ci,r,g,b)` -- switch keeps mode transient in ax (if/else-if enregistered it to di, 128 diffs); `int i` auto->si. Player color fields: color_index@0x1a r@0x1c g@0x1e b@0x20. set_palette 456b:0005, cfg_sky 0x5110 (==6 skips). `play_round_simultaneous` (000f, leading) **2/479** (the 2 diffs are expected far-call-opt bytes on the forward calls to simultaneous_poll_players 01ee and simultaneous_computer_step 03d6). 479-byte main loop. KEY idioms: player loops are POSITIVE `if(control==0 && alive!=0){...}` / `if(control>0){...}` BLOCKS (short-circuit `&&` -> two direct `jne/je skip`), NOT `continue` guards (which invert to jcc+jmp); the computer-step is a SHARED block reached by both the fast path and the non-fast timeout: `if(g_fast_mode!=0 \|\| 40/count < ++counter){counter=0; flag=0; step();}` (`\|\|` short-circuit so `++counter` only runs when not fast, matching `jne STEP` then `jge SKIP`); the frame-timer compare is SIGNED (`int saved_ticks`, `int g_timer_ticks` here -> `jg`, not `ja`); `register int i,j` (si outer, di inner key loop); main loop is `while(round_over()==0){...}` (loops while 0 -> `jne EXIT; jmp BODY`); `return fg_active_page(saved)` for the trailing `eb00`. Globals: g_players[] 0xd568 stride 0xca (alive@0x18, control@0x22: 0=human >0=computer type), handler table DGROUP 0x026a stride 0x10 (far fn@+0), g_player_keys 0xe2c8 char[12]/player, g_simul_computers 0xec8c, g_held_keys 0xeca2 int[11] (slot10@0xecb6), g_current_player 0x5182, g_timer_ticks 0xee78, cfg_maxplayers 0x50d4, g_simul_computer_count 0xeca0, g_mass_kill 0xe1e2, g_leave_game 0x50f6, g_living_players 0xe340, cfg_fast_computers 0x50ee, g_fast_mode 0x50f0, g_projectiles_active 0x1c78. |
| shop (`1dbc`) | **34/34 COMPLETE** | The shop between the rounds. C++, `-N -v -vi`. |
| timer (`4b59`) | 3/3 COMPLETE | **3/3 byte-exact** (source level): `timer_isr` (`void interrupt`), `timer_restore` (`int`), `timer_set_rate` (`int`). Fast 8253 PIT / IRQ0 driver. The one OBJ byte that differs in `timer_restore` is TLINK's far-call optimization (see below), not a source diff. Key: `timer_restore`/`timer_set_rate` are **K&R implicit `int`** (value-returning); `n` is **unsigned** (`ja`/`jbe`, zero-extend for `0x10000L/n`); `timer_restore` is literally `return timer_set_rate(0);`. Globals (DGROUP): `g_timer_old` far-ptr `ee70`, `g_timer_count` `ee74`, `g_timer_reload` `ee76`, `g_timer_ticks` `ee78`. Lib calls: `_dos_getvect`/`_dos_setvect`(8), `_chain_intr`, `atexit`, `LDIV@`. |
| palette (`4d9b`) | 4/4 COMPLETE | A separate assembler source, `src/palette.asm` (TASM 3.1): `palette_read` 0/53, `palette_rotate` 0/109, `palette_buffer_set` 0/51, `palette_write` 0/48. |
| x360mode (`4d6e`) | 9/9 COMPLETE | A separate assembler source, `src/x360mode.asm` (TASM 3.1); all driver functions of the 360x480 mode. |
| savearea (`4ed0`) | 5/5 COMPLETE | Built without `-N`. `set_new_handler(out_of_memory)` around the big `new`. |
| initgfx (`4ea1`) | 7/7 COMPLETE | Built without `-N`. |
| updatewin (`4c2f`) | 4/4 COMPLETE | `src/updatewin.cpp`. arbint temporary and a virtual call on `g_terrain`. |
| gfxpos (`3667`) | 1 of 5 in this segment, COMPLETE | One function without stack check between two C modules; assembler source is an assumption. |
| font (`5589`) | 9/9 COMPLETE | Built-in font and all text functions. No `-N`. |
| inventory (`4755`) | 6/6 COMPLETE | Inventory window; C++ (inline function) |
| cash (`2089`) | 12/12 COMPLETE | `src/cash.cpp`. Money of players and teams; the module also holds the linker's copy of the arbint inline operators. |
| player (`3a16`) | 35 of 37 in this segment, COMPLETE | `src/player.cpp` (original name). The Player class; 1c1f and 1cc8 are the module popcorn. |
| dialog (`4f19`) | 60/60 COMPLETE | Dialogs and widgets. C++, built with `-a-` and without `-N`: its jump tables are not padded. |
| play (`38b5`) | 12/12 COMPLETE | play.cpp in the original. The turn of a human player and the status bar. C++. |
| comments (`2144`) | 12/12 COMPLETE | comments.cpp in the original. What the tanks say; class `CommentGenerator`. |
| computer (`21b5`) | 6/6 COMPLETE | The turn of a computer player and what it buys. C++. |
| settings (`22a5`) | 2/2 COMPLETE | Reads and writes the settings in scorch.cfg. `load_config` 0/5141 is built from small inline functions. |
| ranges (`3c44`) | 6/6 COMPLETE | ranges.cpp in the original. Mountains from .MTN files; class `ScannedMountain`. |
| bigint (`1af7`) | 21/21 COMPLETE | Class `arbint` (original name): numbers of any size, division by Knuth's algorithm D. |
| bigintio (`1aa8`) | 3/3 COMPLETE | `arbint` as text and in saved games. |
| fgdriver (`4e7e`) | 7/7 COMPLETE | Drawing through Fastgraph. No `-N`. |

Codegen rules learned: a trailing explicit `return;` emits a dead second
epilogue (`leave; retf`); value-returning functions get it anyway. **Exit-jump
idiom:** any `return;` placed right after a call emits an extra dead jump; write
`return <call>(...)` instead (the callee is K&R implicit `int`), which emits a
single exit jump — this fixed draw3d's straight-line functions, `dirt_ball_hit`,
and roller_hit's early returns. FP is the
Borland emulator (INT 34h-3Dh = ESC D8-DF); `tools/exe.py disfp` translates it
back. **Inline FP is a link-time transform** (like the far-call opt below): the
OBJ holds the real 8087 form `9b <ESC> ...` and TLINK rewrites each to `cd <int>`
in the EXE, length-preserved, `int = 0x34 + (ESC - 0xD8)` (standalone FWAIT is
`90 9b` in the OBJ -> `cd 3d`). cmpfn.py translates these opcodes and
**checks** them, so a float/double/int operand mix-up shows as a diff (tag `fp` =
checked and equal). random matched only because its FP is all library
*calls*, not inline ops. Float/double constants seen so far: `rand()/32767.0f` (RAND_MAX),
`word/65535.0f`; `random_gauss` uses `*2.0`, `-2.0`, `/8.0`, `+0.5` (positive
double literals narrow to `m32real` loads, negated `-2.0` stays `m64real`);
`random_direction` rejects when `len2 < 0.001` (a `double`, not float-exact).
Local-variable stack slots follow **declaration order** (first declared gets the
`[bp-8]` slot): `random_gauss` needs `double s, v1, v2, result;` in that order.

### Link-time far-call optimization (TLINK)

A call to another function **in the same module** that is a **backward**
reference (callee defined earlier in the file) is emitted by BCC directly as
the same-segment far-call form `push cs; call near rel16` (e.g.
`random_below -> random_raw`), so it already matches the EXE in the OBJ. A
**forward** reference (callee defined later, e.g. `timer_restore ->
timer_set_rate`) is emitted as a real far `CALL` (`9a off seg`, with a segment
fixup) in the OBJ; **TLINK rewrites it** to `nop; push cs; call near rel16`
(the leading `nop` pads it back to 5 bytes so no fixup shifts) when it finds
the target in the same segment. So for a forward intra-module call the OBJ byte
at the opcode differs from the EXE by exactly one byte (`9a` vs `90`) plus the
masked fixup bytes — this is expected and resolves at link time; it is **not** a
source difference.

### Dead-epilogue count -- resolved: functions are K&R implicit `int`

The original is **K&R-era C**: most functions are declared with **implicit
`int`** return (no `void`), even when they return nothing useful. The return
type changes the epilogue codegen, and matching it is what fixes the
"dead-epilogue" mismatches. Confirmed on the timer module:

- A **value-returning** function whose final `return` carries a value already
  in `ax` (e.g. `return timer_set_rate(0);`, the callee's result) emits the
  **2-pair** straight-line epilogue with **no `mov ax`** before it — exactly the
  shape seen in the EXE. A `void` version cannot produce this.
- `n` parameters that drive `cmp ...; ja/jbe` (unsigned) and zero-extended long
  division are **`unsigned`**, not `int` (which would give `jg/jle` + `cdq`).
- An explicit trailing `return;` is still needed to emit the convergent `eb 00`
  merge jump before the shared epilogue (both timer_isr and timer_set_rate).

The three-pair result for a `void` function ending in a bare `return;`
(`random_direction`) was not a compiler difference: it came from building without
`-v` (see "Compiler flags" above). With `-v` that form gives the original's two
pairs, so `random_direction` matches as `void ... return;`.

Verify as a **whole translation unit**, not isolated functions: BC4's register
allocation depends on TU context (`random_init` compiled alone was 143 bytes;
in the module, with `random_raw` present, it is the exact 149).

All game functions are done. What a byte-exact `SCORCH.EXE` still needs is the
link: the check masks relocated addresses, so the order and the contents of the
data are not verified, and Fastgraph 4.02 is only available as stubs. The data
segment (`5f38`, DGROUP) is one shared layout: to reproduce relocations in a
fully linked EXE, every global across all modules must land at its original
offset, so global declarations and their order are part of the task, not just
code.

### oldshot (`1d84`) — 3/3 COMPLETE

An unused, self-contained test-shot simulator (dead code, still linked). `old_shot_stop` (0280) **0/36** and `old_shot_step` (02a4) **0/222** byte-exact (`-N -v`). old_shot_step is a walk_line callback (register x=si, y=di, local c): off the side -> stop or bounce flag 1 (oob `wall==0` branch else-nests its sibling for the dead skip-jmp); off the top with a wall -> stop or bounce flag 2; at/below the floor -> stop; else a pixel test stops only on a solid pixel that is not the firing tank colour. KEY shapes: the floor/pixel returning-ifs are FLAT (no else) so each return-0 epilogue jump doubles as the skip (an explicit else adds a redundant skip-jmp); the pixel reload uses the comma operand `(c=(*g_get_pixel)(x,y),c) < 0x69` (plain `(c=..)<K` compares ax, 1 byte short). old_shot_step->old_shot_stop is a layout-invariant backward call, so both verify without the driver.

`old_simulate_shot` (0007) **0/633**. Its FP constants are plain literals: the original pool at 0x00b6-0x00e1 has the same 0x2c bytes as our `_DATA`. `if (stopped) return; else {..}`, compound assignments, a ternary for the bounce and a final `return;`. `t8` is declared at function level and the rest in a nested block. Module TEXT 0x37b = 0x279+0x24+0xde.
