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

### Compiler flags

Baseline, confirmed byte-exact on the random module (`random_init`, `random_raw`):

```
BCC -c -ml -N -v <file>.c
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
masked; **every non-relocation byte must match exactly.**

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
| random (`3bf9`) | 8 | **8/8 byte-exact — COMPLETE** (`-N -v`, 0/1200 over the whole module). `random_below` is one conditional expression, `return (n == 0) ? n : random_raw() % n;`. |
| draw3d (`4dab`) | 3 | **3/3 byte-exact** (no `-N`): `draw_raised_box` (bevelled filled box, `g_box_edge_rows==3` adds an extra highlight/shadow row), `draw_sunken_frame` (recessed 1px frame), `draw_groove` (vertical light+dark double line). All drawing via the driver function pointers `g_hline`/`g_vline`/`g_fill_rect` (far ptrs at ef0c/ef10/ef14), edge colours ef26/ef2e/ef30/ef32. **Key idiom:** the straight-line functions end with `return (*g_hline)(...)` — a value-return (the driver fns are K&R implicit `int`) emits one exit jump; a bare call + `return;` emits a dead `eb 02` too. Module `4dab:000b..0213`. |
| numfmt (`4e50`) | 3 | **3/3 byte-exact** (no `-N`): `write_digits_commas` (recursive, shared depth counter `g_comma_depth` at eef2, digit via `g_digit_chars` ptr at 6e16, comma every 3rd), `write_long_commas` (sign then call), `long_to_string_commas` (into shared buffer `g_number_buf` at eea2, returns it). Unsigned-long `/` and `%` are `F_LUDIV@`/`LUMOD@`. Module `4e50:000c..010c`. |
| keymap (`565a`) | 2 | **2/2 byte-exact** (no `-N`): `key_to_scancode` (`return g_getch_to_scan[c];`), `scancode_to_char` (`g_scan_to_char[sc]`, uppercased via `islower`+`toupper` when Shift held). Word tables at DGROUP 0x9510/0x9910. Module `565a:0003..0050`. |
| vgacolor (`556b`) | 2 | **2/2 byte-exact** (compiled **without `-N`**): `set_vga_color` (INT 10h AX=1010h, DAC register), `set_overscan_color` (AX=1001h). Thin `int86(0x10, &r, &r)` wrappers using a `union REGS` local. Module is `556b:0005..0066`; `0000-0004` is the previous module's tail. |
| dirt (`25a0`) | 2 | **WIP**: `dirt_ball_hit` **byte-exact** (growing disc of dirt; K&R `int`, ends `return region_b();`; weapon table `0x120e` stride 0x34, dirt pixel range 0x50..0x68, `-N` on). `dirt_charge_hit` is ~2KB of inline-FP wedge geometry, currently a **scaffold only** (control flow + globals mapped by the fan-out fork; FP body not yet byte-targeted). Module `25a0:0009..08cb`. First module drafted via a parallel `fork` subagent. |
| roller (`3fbd`) | 2/2 | **MODULE COMPLETE.** `roller_hit` (0003) 0/632 and `roller_step` (027b) 0/628. roller_step is the per-step physics: accumulate sub-steps (`while (g_step_accum > 1.0)`), fall into air below else move horizontally by `dir`; off the field edge, branch on g_wall_type (0=vanish, 5=explode at concrete, 1=wrap to the far edge, else bounce) then explode on hitting land; finally write the new float position back. Model: x->si, y->di (register working position), ox/oy=[bp-4]/[bp-6] saved for g_impact. Decisive shapes: the wall==5 return-block carries the wall==1/bounce handling in its **else** (emits BC4's dead skip-past-else jmp); `while (g_step_accum > 1.0)` (not >=) matches the reversed fcompp's jae; wrap branch `if (x<left) x=right; else x=left;`. |
| items (`26b3`) | 4 | **4/4 byte-exact — COMPLETE** (`-N`): `disable_item`, `find_item`, `setup_items` (the ~800-byte one-time init, 0/817 diffs), `set_item_names` (48 unrolled far-ptr copies `g_weapons[k].name = g_item_names[k]`, 0/687 diffs).  The 48 shop items are `g_weapons[]` (DGROUP `0x11f6`, stride 0x34): far `char *name` at +0, `available` int at +0x20; count `g_item_count` (`0x1bb6`). Names matched by the far string compare at `0:581d` (0 == match). `find_item` reports a fatal error (`0:1d0b:0108`, args `msg, 0x37, 0, detail`) and returns -1 when absent — its two returns load different values so they don't cross-jump-merge. Module starts `26b3:0002`, spans `0002..0684` (`_TEXT` 0x683). **setup_items**: the `[0x1bb8]` guard wraps only the special-item block (`if (g_items_dirty) {...}`), then the price→availability loop and config-gated `disable_item` calls run unconditionally; a trailing explicit `return;` supplies the shared `eb 00` exit. All DGROUP offsets (name table `g_item_names[]`, cache `g_special[]`, config ints, the far fn-ptr constants `0x3bac:0`/`0x25d5:041b`, weapon fields) are relocations → masked, so only the `0x34` stride, far-ptr-vs-int access shapes, and literal test values (`0x64`,`1`,`2`) had to match. Availability: `price > cfg_arms ? 0 : 1`. |
| market (`34e0`) | 4/4 | **MODULE COMPLETE.** `reset_market` (000a) 0/105, `load_market` (0073) 0/479, `save_market` (0252) 0/268, `update_market` (035e) 0/357 (all `-N -v`). The market state lives in extra g_weapons[] fields (stride 0x34): base_qty +4, long demand +0x1a, field_1e +0x1e, available +0x20, field_22 +0x22, double price_term +0x24, double price +0x2c. load/save read/write a 2-byte version(=2) + item count then per item {demand(4), field_22(2), price_term(8), price(8)}; save does unlink()+fopen("ab"). update_market recomputes price/price_term/demand per on-sale item via exponential smoothing. **Key idioms**: (1) the version check is the `if (ver!=2 || cnt!=count){fclose;reset;return;}` early-guard so the fail block precedes the loop and the loop is the je-target; (2) the FP tunables 0.7 ([5260] double) and 10.0 ([5298] float) are GLOBAL variables, not literals -- writing them as literals folds `1.0-0.7` and picks the wrong divide width; extern double/float of the right type (offset masked) fixes it; 0.05 is cfg_interest_rate. FP ops masked. |
| config (`246a`) | 9/9 COMPLETE | **3/9 byte-exact** (`-N -v`), all three in one `src/config.c` in segment order: `config_open` (000b, K&R int, `free(g_config_name); g_config_name=string_new_copy(name); return (g_config_exists=file_exists(g_config_name));` -- the value-return is REQUIRED, a plain assign is 2 bytes short; 1 expected far-call-opt byte on the forward intra-module call to `file_exists` 0470), `config_open_file` (0055, `void`, 0/74: two early returns then `fopen`), `config_close` (009f, `void`, 0/51). scorch.cfg state in DGROUP: `g_config_name` far char* `0xaa0`, `g_config_file` FILE* `0xaa4`, `g_config_exists` int `0xaa8`. Lib calls (masked): free `0:164f`, string_new_copy `3f15:0e`, fopen `0:45a2`, fclose `0:40d0`. **Convergence idiom**: two consecutive early returns must be written as one `if (a || b) return;` (they share one epilogue) -- three separate `if(x) return;` inline each one and don't match. `config_get_value` (00d4) **byte-exact** 0/212 (`-N -v`): scan KEY=value lines (`while(fgets(g_line,0x80,g_config_file))`, skip `;` comments) and return the text after `=`. Cracked with: (1) body wrapped in inverted `if`s `if((int)g_line[0]!=';'){ if((eq=strchr(..))!=0){...} }` NOT `if(cond) continue;` (continue doubles the jump); (2) `eq` as assignment-in-condition `if((eq=strchr())!=0)` so BC4 checks the live dx:ax (no reload), while `nl` stays separate statements (reloaded); (3) `(int)g_line[0]` forces the cbw promotion for the `!=';'` compare. g_line is the 0x80 line buffer at cc9e. **MODULE COMPLETE 9/9**: `config_set_value` (01a8, 0/647, the buggy .bak rewrite -- 3 fopens: the append one is separate statements but the two rewrite opens AND the loop's `strchr` are assignment-in-condition `if((fp=fopen())==0)` to reuse the live dx:ax); `config_set_valuef` (042f, 0/65, `<stdarg.h>` varargs front end, `va_list ap;` declared before `char buf[80];`); `file_exists` (0470, 0/45, `return access(name,0)==0;` -- single return converges the bool, not `if/return 1;return 0;`); `config_create` (049d, 0/279, rename-to-.bak + fopen "w", error box via pointer_show + show_error_message); `config_free` (05b4, **0/54**: config_close(), free(g_config_name), then clear BOTH g_config_name=0 AND **g_config_exists=0** -- the trailing g_config_exists=0 was missed in an earlier 42-byte check). All nine re-verified over their FULL lengths (config_open 1/74 = the expected far-call-opt byte, the other eight 0). |
| dirtcolumns (`262c`) | 6+ | **6/6 named functions byte-exact** (`-N`; segment also holds further unnamed helpers past `029f`): `alloc_dirt_columns` (0x0c, mallocs the 3-ptr container + three `g_screen_width*2` int arrays into `g_dirt_columns` 0xce18; 0/108), `mark_dirt_radius` (0x78, `compute_arc` 3dcc:00a1 into `&locals`, mark span, wrap when `g_wall_type==1`; 2 far-call-opt artifacts), `mark_dirt_columns` (0x104, clamp+widen dirty range 0x5174/0x5176; 0/58 — has a **dead trailing epilogue** needing explicit `return;`), `earth_disrupter_hit` (0x13e, 100-step palette cross-fade on DAC 0x50 between landscape colour 0xdd4c/4e/50 and a tint; **register int i,v** → di/si, tail `return recolor_landscape();`; 1 far-call-opt artifact), `settle_dirt` (0x238, maybe start a settle round: always at 100%, else `rand(100)<cfg` when not already settling; 1 far-call-opt artifact), `redraw_shields` (0x29f, `while (iter_shields(&state,&obj)) if (obj->active) redraw_one_shield(obj)`; 0/70). All reliable-class; `g_falling_dirt_cfg` 0x5158, `g_dirt_settling` 0x50ec, shield `active` at +0x18. |
| aiplayer (`36e4`) | 1+ | `random_name` (0004, segment-leading) **byte-exact** (`-N`): `return g_names[random_below(0x43)];` — far char* name table at DGROUP 0x53ae (67 entries, stride 4). 0/39, dead epilogue included. Segment continues with the CPU-player AI (linked-list) functions, not yet reconstructed. |
| joystick (`31dd`) | 1+ | `joystick_to_step` (0005, segment-leading) **byte-exact** (**no `-N`**): subtract calibrated rest (0x6e56/0x6e58) and quantise each axis to -5/0/+5 by threshold 0x6e44. 0/145. **Key idiom:** written `*px = *px - rest` (explicit load/op/reload-ptr/store), NOT `*px -= rest` (which BC4 emits as a memory `sub`). See [pointer-compound-assign]. |
| strutil (`4f15`) | 1+ | `string_new_copy` (000e, segment-leading) **byte-exact** (no `-N`): `p = malloc(strlen(s)+1); strcpy(p,s); return p;` (strlen 0:5902, malloc 0:1e97, strcpy 0:584d). 0/60 first compile, dead epilogue included. |
| sysmenu (`4891`) | 1+ | `sysmenu_can_clear` (0001, segment-leading) **byte-exact** (`-N`): `return g_trace_count;` (0x50f8) -- Clear Screen enabled only while traces are on screen. 0/21. |
| laser (`3319`) | 1+ | `laser_stub` (0004, segment-leading) **byte-exact** (`-N`): empty fire routine (`{ return; }`) that fire_shot recognises by address. 0/18. Note: a sole `return;` in an otherwise-empty body gives **2** epilogue pairs (not the 3 of `return;` after statements). |
| dirttower (`4baa`) | 1 | `unused_direct_fire_stub` (000e, segment-leading) **byte-exact** (`-N`): empty `{ return; }` fire routine (Dirt Tower?) started without a projectile. 0/18. |
| mathutil (`3e76`) | 1+ | `max_int` (000c, leading) **byte-exact** (`-N`): `if(a>b) return a; return b;` -- two *different* return values take two inline epilogues (NOT a ternary, which shares one via jmp). 0/32. |
| dissolve (`265a`) | **3/3 COMPLETE** (`-N`): `dissolve_bit_width` (0005), `dissolve_all` (0027), `dissolve_some` (00fb). Galois 32-bit LFSR screen dissolve: walk a maximal-length LFSR (`unsigned long lfsr`, taps from `g_lfsr_taps[xbits+ybits]` dword table at 0xb28) over the WxH grid, `plot(x,y)` each in-range cell (x=high bits=`lfsr>>ybits` via the long-shift helper 0:1905, y=`(int)lfsr & ((1<<ybits)-1)`). `_all` ends with `plot(0,0)`; `_some` stops after `count` cells (count in si, no final plot). Locals declared in [bp] order; LFSR step `if(lfsr&1) lfsr=(lfsr>>1)^taps; else lfsr>>=1`. 0/34+0/212+0/197. |
| scatter (`2676`) | **5/5 COMPLETE** | `scatter_bit_width` (0003, 0/34, signed sar loop), `scatter_begin` (0025, 0/244, interleave setup -- reads the stored GLOBAL `scatter_bit_width(g_scat_xmax)` not the param), `scatter_set_range` (0119, 0/42), `scatter_get_position` (0143, 0/25) all **byte-exact** (`-N`). `scatter_next` (015c) **byte-exact** 0/169: the guards end in `break;` (not inline `return 0;`) with the `*px=../ *py=../ return 0;` output block placed AFTER the `for(;;)` -- that puts the output out of line and emits the break-trampoline + loop back-edge in the shipped order. The 'basic-block-ordering wall' was this source shape all along. |
| tracer (`4d1e`) | 1+ | `tracer_hit` (0002, leading) **byte-exact** (`-N`): the Tracer's hit is only a sound, `return play_tone(0xc8,0x1e);` (params x,y unused). Value-returning the call gives 2 epilogue pairs with no exit jump. 0/30. |
| shield (`4191`) | 1+ | `has_magnetic_shield` (0004, leading) **byte-exact** (`-N`): `if(p->shield_energy>0) return p->shield->flags & 6; return 0;` -- Player +0x96 energy, far shield ptr +0xc6, flags +0xc. 0/48. |
| projectiles (`2a4a`) | 1+ | `alloc_projectiles` (000d, leading) **byte-exact** (`-N`): `g_projectiles = malloc(0x2a30);` (0xceb8; 100 * 0x6c). 0/32. |
| game (`33a1`) | 1+ | `ctrl_break_handler` (0004, leading) **byte-exact** (`-N`): `quit_program(); return 0;` -- 1 expected far-call-opt byte on the forward intra-module call. The large central module; just this leading fn so far. |
| disc (`4c70`) | 1+ | `disc_put_pixel` (000a, leading) **byte-exact** (`-N`): pixel callback, `(*g_put_pixel)(x,y,g_disc_color);` (color 0xee8a). 0/33. *fork-drafted.* |
| uidisc (`4dcc`) | 1+ | `ui_disc_put_pixel` (0003, leading) **byte-exact** (no `-N`): same as disc_put_pixel, color 0xeea0. 0/22. *fork-drafted.* |
| deathmelt (`352c`) | **3/3 MODULE COMPLETE** | `melt_pixel` (0003) 0/68 (`c=(*g_get_pixel)(x,y); if(c>0x69) return; (*g_put_pixel)(x,y,random_below(5)+0xaa);` -- signed int `c`), `melt_remove_dirt` (0047) 0/130 (`n=random_below(9)-4;` horizontal `for(xx=x;xx<=x+n;xx++)`/`xx>=x-n` scan clearing land where `(unsigned)get_pixel(xx,y)<0x69`; n<0 branch never iterates -- shipped bug), and `death_melt` (00c9) **byte-exact 0/1174**: the sink-into-glowing-ground effect. **KEY: the only param is `struct player far *p`** -- [bp+6]=offset, [bp+8]=segment; a wrong `(p,a)` split added a phantom arg word to every draw call (576 diffs -> 6). Builds a 5- then 10-entry ember palette ramp from g_dirt_red/green/blue (dd4c/4e/50) via g_palette_set_entry (ef08) + g_palette_upload (eefc); drops a light beam (3912:08d5); sinks the tank a row at a time (`draw_dying_tank` 3912:7 with the far-ptr p, `melt_remove_dirt`, ember `melt_pixel` scatter) keyed on `random_below(0x13)` and a flag; fills the glow (nested si/di loops), redraws (3912:15d), then showers 0xc8 falling sparks with a rising tone (g_palette_read/rotate ef00/ef04, random_below) and restores the sky, ending `return restore_strip(p->x-15, p->x+15);` (void `return fn()` emits the final `eb00`). OBJ seg len 0x55c == 0x44+0x82+0x496 (full coverage). |
| speaker (`5571`) | 1+ | `beep` (0007, leading) **byte-exact** (no `-N`): `if(g_sound_level==0)return; if(g_sound_level==1){sound_tone(freq);delay_ticks(ms);speaker_off();}` -- 1 expected far-call-opt byte (forward call to speaker_off). *fork-drafted.* |
| mainmenu (`44ed`) | 1+ | `pointer_option_enabled` (0000, leading) **byte-exact** (`-N`): `return g_mouse_found!=0 || g_joystick_found!=0;` (6e3e/6e40). 0/39. *fork-drafted.* |
| keyboard (`31e6`) | 1+ | `kb_set_hook` (0006, leading) **byte-exact** (`-N`): far-fn-ptr get/set `old=g_kb_hook; g_kb_hook=new; return old;` (0xd0b4). 0/51. *fork-drafted.* |
| playersetup (`3014`) | 1+ | `key_has_glyph` (000e, leading) **byte-exact** (`-N`): `return font_has_glyph(c);` (4589:0a1f). 0/27. *fork-drafted.* |
| retreat (`3ef5`) | 1+ | `retreat_answer_button` (0006, leading) **byte-exact** (`-N`): `g_retreat_answer = dlg->items[which]->value; return 1;` (items[] +0x20, value +0xe; 0xec4a). 0/43. *fork-drafted.* |
| controlpanel (`27a8`) | 1+ | `panel_guidance_enabled` (000d, leading) **byte-exact** (`-N`): `if(g_panel_mode==1)return 0; for(i=base+2;i<(base+1)*2;i++) if(g_inventory[i])return 1; return 0;` (5108/1be4/1be6). 0/66. *fork-drafted.* |
| pixellist (`37d2`) | 1+ | `clear_pixel_list` (000b, leading) **byte-exact** (`-N`): `for(i=0;i<count;i++){put_sky_pixel(list->x+xoff,list->y+yoff);list++;}` (pix{int x,y,color} 6B; 32c2:1519). 0/63. *fork-drafted.* |
| itemdesc (`2ff4`) | 1+ | `item_description_draw` (0008, leading) **byte-exact** (`-N`): two separator hlines `(*g_hline)(dlg->x+5, dlg->x2-5, dlg->y+dlg->items[g_item_sel]->ybase+{2,3}, {light,dark}_edge)`. Reuses the dialog struct (items[] far-ptr array at +0x20, item field +0x4e; g_item_sel 0xd086, g_hline 0xef0c). 0/142. |
| vgacolor2 (`556b`) | 1+ | `set_vga_color` (0005, leading) **byte-exact** (no `-N`): `union REGS r; r.h.ah=0x10; r.h.al=0x10; r.x.bx=reg; r.h.dh=red; r.h.ch=green; r.h.cl=blue; int86(0x10,&r,&r);` -- BIOS 1010h set-DAC-register. First int86/<dos.h> fn. 0/58. |
| scancode (`565a`) | 1+ | `key_to_scancode` (0003, leading) **byte-exact** (no `-N`): `return g_scancode_table[code];` (near int[] at DGROUP 0x9510). 0/16. *fork-drafted.* |
| sell (`40f5`) | 1+ | `sell_offer` (0005, leading) **byte-exact** (`-N`): `long` price calc `(long)((double)((long)qty * weapon.price) * g_sell_factor / weapon.bundle_size)` with `if(cfg_free_market) g_sell_factor=0.65`. g_weapons 0x11f6 stride 0x34. FP+long-mul. 0/105. *fork-drafted.* |
| digits (`4e50`) | 1+ | `write_digits_commas` (000c, leading) **byte-exact** (no `-N`): recursive thousands-separator formatter into a `char far *`; backward self-call (near, no far-call-opt diff). 0/155. *fork-drafted.* |
| intdist (`2fa0`) | 1+ | `int_distance` (000f, leading) **byte-exact** (`-N`): `dx=x1-x2; dy=y1-y2; dx=dx*dx+dy*dy; if(dx==0.0)return 0; return sqrt(dx);` (dx reused as the FP sum). 0/130. *fork-drafted.* |
| star (`42c2`) | 1+ | `sky_mark_star` (0008, leading) **byte-exact** (`-N`): `g_sky_bitmap[col][row>>3] |= 1<<(row&7)` (far ptr to array of far byte-ptrs, stride 4; row in si via register). 0/101. *fork-drafted.* |
| shotfall (`4bac`) | 1+ | `is_shot_falling` (0000, leading) **byte-exact** (`-N`): `return g_projectiles[i].vy < 0.0;` (far stride 0x6c, double vy at +0xc; fldz/fcompp). 0/61. *fork-drafted.* |
| dirtball (`25a0`) | 1+ | `dirt_ball_hit` (0009, leading) **byte-exact** (`-N`): dirt-ball impact loop (play_tone/draw_dirt_disc/present per step) then settle/recolor/`return redraw_landscape();` (the tail value-return gives the orig's trailing eb00; callee declared implicit-int). g_weapons stride 0x34, ball_size at +0. 0/120. *fork-drafted.* |
| lineoff (`420d`) | 1+ | `line_of_fire_step` (0004, leading) **byte-exact** (`-N`): `c=(*g_get_pixel)(x,y); if((c>=0x50&&c<=0x68)!=0){g_line_is_clear=0;return 0;} return 1;` -- the `!=0` forces BC4 to materialize the && live (see memory). 0/69. *fork-drafted; idiom fix.* |
| flame (`2d4f`) | 1+ | `flame_pixel` (0005, leading) **byte-exact** (`-N`): `if(c>=0x69&&c<0xc8) put(flame); else if((c>=0x50&&c<=0x68)!=0) put(random_below(5)+0x51); return;` -- leading if short-circuits, else-if needs `!=0` to materialize; trailing `return;` gives the convergent eb00 tail. 0/110. *fork-drafted; idiom fix.* |
| filedlg (`400b`) | 1+ | `file_dialog_draw` (000f, leading) **byte-exact** (`-N`): title separator hlines, same shape as item_description_draw but `dlg->items[0]` (no sel index). Reuses the dialog struct. 0/124. *fork-drafted.* |
| pointerpal (`54e7`) | 1+ | `pointer_set_colors` (0009, leading) **byte-exact** (no `-N`): writes the 6 grey shades into the 28-entry mouse-arrow table (g_pointer_arrow 0x703e, stride 6); pure data-mover with specific param->register caching. 0/142. *fork-drafted.* |
| plasma (`3869`) | 1+ | `make_plasma_disc` (0008, leading) **byte-exact** (`-N`): two compute_arc calls for the bounding box, then `return plasma_alloc_buffer(w,h,which);` (forward intra-module -> 1 far-call-opt byte). 0/121+1. *fork-drafted.* |
| firewall (`2d0b`) | 1+ | `firewall_count` (0009, leading) **byte-exact** (`-N`): `g_firewall_fail_count++; if(g_firewall_flag){ if(getenv(var)==0) g_firewall_flag=0; else abort(); } return;` -- condition inverted so abort() is the jumped-to block (jne) and flag=0 falls through, matching the orig; trailing return; for the dead epilogue. 0/58. *fork-drafted; branch-order+epilogue fix.* |
| fuzzyblast (`4451`) | 1+ | `fuzzy_blast_disc` (000f, leading) **byte-exact** (`-N`): optional sound, `for(i=1;i<=r;i++){ color=0xdc - i*0x14/r; draw_ring(x,y,i,color+1,0xf0,color);}` then two compute_arc bounding-box updates + settle_dirt_columns. Key: plain `int i` (NOT register) so r->si/i->di matches; locals declared color,bx,by for [bp-2]/[bp-4]/[bp-6]. 0/230. *fork-drafted; register+slot order.* |
| liquid (`36e6`) | 1+ | `liquid_alloc_drop` (000b, leading) **byte-exact** (`-N`): free-drop pool allocator 1..100; pre-wrap bumps a cursor, post-wrap scans for a free slot. Key: `if(++g_drop_next >= 0x65)` (pre-inc in the condition) so BC4 reloads the incremented global for the compare (`inc [m]; mov ax,[m]; cmp`), not `x++; if(x>=..)` (mem compare). 0/111. *fork-drafted; pre-inc idiom.* |
| shopitem (`26b3`) | 1+ | `disable_item` (0002, leading) **byte-exact** (`-N`): `for(i=0;i<g_item_count;i++) if(strcmp(g_items[i].name,name)==0){ g_items[i].available=0; break; }` -- item stride 0x34 (name far* +0, available +0x20). Key: `break` not `return;` -- both reach the epilogue, but `return;` emits an extra dead jmp; the loop `break` gives a single jump. 0/73. *fork-drafted; break-vs-return fix.* |
| menuerr (`4f19`) | 1+ | `menu_fatal_error` (000c, leading) **byte-exact** (no `-N`): first varargs fn -- `char *fmt, ...` with `<stdarg.h>` (enter 4,0 = va_list); `vsprintf(buf,fmt,va); exit_graphics(); cputs(buf); exit(1);`. 0/64. *fork-drafted, first-compile.* |
| award (`4098`) | 1+ | `award_survivors` (0001, leading) **byte-exact** (`-N`, 1 far-call-opt): Mass-Kill bonus pool -- Standard/Greedy `5000 + 500*living + (long)30*health + 2*shield` or Basic `1000*players + 4000*living`, pool is a `double`, per-head `(long)(total/living)` via __ftol. Forward call to award_money -> 1 far-call-opt byte. 242 bytes (76 masked: FP+long-mul+reloc). *fork-drafted, first-compile.* |
| rankcols (`3cc4`) | 1+ | `ranking_column_widths` (000f, leading) **byte-exact** (`-N`): measure widest player-name (into *namew) and team-name (into *teamw) columns via text_width over g_players (stride 0xca, team +0x30, name +0xb6) and g_teams; final-round computer type names and the team-mode header included. Key: both `i` and `w` declared `register` (i first->di, w->si) and a trailing `return;` for the convergent eb00. 0/281. *fork-drafted; register-both + tail fix.* |
| screenwipe (`2917`) | 1+ | `screen_wipe` (000b, leading) **byte-exact** (`-N`, 7 far-call-opt): xor-swap normalize each axis then a 7-case `switch` jump table dispatching to the wipe routines (x1->si,y1->di). `switch(1)` did NOT const-fold -- the full table emitted. 0/183 (7 forward calls). *fork-drafted.* |
| tankicon (`49d4`) | 1+ | `draw_tank_icon` (0007, leading) **byte-exact** (`-N`): pixel-triple blit (sentinel 0x63, stride 3) then a 45-deg barrel line via sin/cos*len + __ftol; ends `return tank_icon_draw_line(...)` (exit-jump eb00, extern retyped int). 0/282. *fork-drafted; exit-jump fix.* |
| riotfire (`3f76`) | 1+ | `riot_charge_fire` (000d, leading) **byte-exact** (`-N`, 2 far-call-opt): riot-wall weapon -- `g_weapons[cur].kind` indexes radius/half-angle, `nrings=(int)(radius*scale)`, outward then inward wedge arcs with rising/falling beeps, mark_dirt. Two forward riot_arc calls -> 2 far-call-opt bytes. 0/260. *fork-drafted, first-compile.* |
| clearpath (`2276`) | 1+ | `clear_path_pixel` (000d, leading) **byte-exact** (`-N`): line-of-fire walk callback. Guards as early-exit ORs `if(x<xmin||x>xmax)return 0; if(y<ymin)return 0;` then `if(get_pixel<0x69){blocked=1;return 0;} count++; return 1;` -- BC4 merges the identical return 0s. **Debunks the "jump-inversion wall": it was a source-shape bug, not a compiler-build issue.** 0/81. |
| dbgprintf (`4e60`) | 1+ | `debug_printf` (000d, leading) **byte-exact** (no `-N`, 2 far-call-opt): varargs dev logger -- `if(!g_debug_mode)return;` first-call init (fopen scorch.dbg or mono_clear), vsprintf, then fprintf+fflush or mono_puts; trailing `return;` for the dead epilogue. 0/169. *fork-drafted; tail fix.* |
| invdraw (`4755`) | 1+ | `inventory_draw` (0001, leading) **byte-exact** (`-N`, 1 far-call-opt): grid of weapon counts+icons -- top rules, column/row separators, per-cell sprintf count + draw_icon; ends `return inventory_draw_cursor(...)` (exit-jump). 453 bytes. 0/453. *fork-drafted; exit-jump fix.* |
| drawicon (`2f71`) | 1+ | `draw_icon_pixels` (0000, leading) **byte-exact** (`-N`): run-coded icon blit, 3 modes (shaded/|cell|+color/erase), row-major, -99 terminator. 0/199. Idioms: px & py both `register` (px->si, py->di); `(int)*p` cast on the signed relational `>0` and `!= -99` (byte-compare otherwise; `==0` stays byte); trailing `return;` for the loop-tail eb00. *fork-drafted; (int)-cast + register + loop-return.* |
| heattarget (`2e50`) | 1+ | `heat_find_target` (0001, leading) **byte-exact** (`-N`): scan players for first living non-owner within heat radius; records target on the current shot, returns 1 (0 if none). 0/206. Idioms: the three per-player tests are ONE `&&` block (not separate `if(..)continue;` -- binary shows direct `jcc inc` per operand); struct proj stride 0x6c (2-byte pad after far `target` +0x3e before x +0x44); i->si. *fork-drafted; &&-block + struct stride.* |
| teams (`4a4c`) | 1+ | `teams_valid` (0008, leading) **byte-exact** (`-N`): three player loops (zero counts, tally per team + report bad index, count teams/find last), then `return (kind==3 || nteams>1)`. 0/207. Idioms: range check is `if(team>=0 && team<0xa) ; else report_error()` (empty-then if/else, out-of-lines the call) NOT `if(..||..) report()`; tail `if(nteams>1) return 1; return 0` (return 1 the fall-through arm); i->si, nteams->di; g_players stride 0xca team +0x30, g_teams stride 0x16. *fork-drafted; branch-placement.* |
| meteor (`3581`) | 1+ | `meteor_strike` (000f, leading) **byte-exact** (`-N`, 1 far-call-opt): random entry/exit coords across the field, flash white DAC, clear trail buf, run meteor_animate. 1/197. Idioms: mark ONLY midy `register` (->si), x1 auto->di (marking both swaps si/di); midpoints `>> 1` not `/2` (sar vs cwd-divide); `midy -= 10;` a separate stmt (register-op sub); `random_below(span)+lo` operand order. *fork-drafted; register + shift + compound-assign.* |
| droptanks (`2975`) | 1+ | `drop_tanks` (0008, leading) **byte-exact** (`-N`, 2 far-call-opt): gravity settle -- zero per-tank state, loop find_unsupported/fall_step until settled, then per-tank redraw (decrement round counter, reset trail, two draw_tank_state, fall sounds), then tail-recurse. 2/414 (largest yet). Idiom: paired zero-inits are CHAINED (`flags[i]=dist[i]=0`, `field_12=field_14=0`) so BC4 shares one `xor ax,ax`, but counts[r]/field_28 stay separate immediate stores -- a real per-statement distinction. *fork-drafted; shared-zero chaining.* |
| tanksbtw (`24c8`) | 1+ | `tanks_between` (000a, leading) **byte-exact** (`-N`): count living tanks with x strictly between a and b (skip a/b/dead), record nearest-to-a via `*nearest`; `if(dir!=0){..}else{..}` mirror body. 0/336 (len 0x150; 0x30 trailing bytes are data). Idiom: the dir test is `if(a->x < edge)` NOT `if(a->x < b->x)` -- edge==b->x lives in di, so reuse it (`cmp a->x,di`) instead of reloading; that one change was 319->0. edge->di, i->si. *fork-drafted; reuse-the-variable-that-holds-the-value.* |
| statshld (`4713`) | 1+ | `status_draw_shield` (0000, leading) **byte-exact** (`-N`): shield status cell -- clear, no-shield icon OR count+item-icon, then shield % colour. 0/356. Idioms: the "highlight?colour:plain" choices are if/else with two FULL calls (tail-merged, per-arm push) NOT ternary args (which materialise to ax); icon test `>0` (jle) vs percent test `!=0` (je); percent if/else INVERTED so `text` is the jumped-to else arm; tail `return draw_text(...)` (declared int) for a single eb00. *existing draft; ternary->if/else + branch-placement + exit-jump.* |
| exitquote (`269a`) | 1/1 **MODULE COMPLETE** | `print_exit_quote` (0001, only fn) **byte-exact** (`-N`): pick a random quotation, split into up to 3 lines at '\n' via far strchr, draw centred in a box with the author. 0/401. The fork draft was exact but for the tail: `return draw_text(d11a7)` (declared int) for the single eb00. *fork-drafted; exit-jump only.* |
| mirvdmg (`35d5`) | 1+ | `mirv_apply_damage` (0009, leading) **byte-exact** (`-N`): pooled MIRV warhead damage -- pick blast radius, white-flash palette animation, then for every warhead damage every living tank within radius (sqrt dist, capped), redraw blast, restore. 0/560 (FP-heavy). Idioms: dx/dy/dmg declared in the OUTER for-loop BLOCK (not fn top) so the fild scratch lands at [bp-6] above them; `dx=sqrt(..)` reuses dx (no separate dist); tail `return restore_after_flash()` (declared int) for the single eb00. *fork-drafted; block-scope + shared-slot + exit-jump.* |
| discpix (`4c70`) | 1+ | `disc_put_pixel` (000a, leading) **byte-exact** (`-N`): pixel callback for disc fill -- `(*g_put_pixel)(x, y, g_disc_color)`. 0/33, first compile. *hand; trivial callback.* |
| drawtank (`4912`) | 1+ | `draw_tank` (0007, leading) **byte-exact** (`-N`, 3 far-call-opt): draw body; if `with_barrel==1 && barrel_x` draw barrel; if `has_chute` draw parachute (erase swaps the two colour args, shared x/y tail) else if `shield>0` draw ring. `return;` INSIDE the else so the parachute arm jumps to the epilogue while the shield arm converges via eb00. 0/234. *fork-drafted; parachute arg-swap + else-return.* |
| environment (`323a`) | 1+ | `draw_wind_pixel` (0004, leading) **byte-exact** (`-N`): wind-indicator pixel -- `c=get_pixel(x,y); if((c>=0x50&&c<=0x68)!=0) put_pixel(x,y,0x57); else put_pixel(x,y,0x9a);`. The if/else with two full put_pixel calls tail-merges to a per-branch colour push + shared x,y,call -- NOT a ternary arg (which materialises via ax). 0/78. *was mis-parked as "wall".* |
| hangdirt (`2a1e`) | 3/3 **MODULE COMPLETE** | `find_hanging_dirt` (0007) + `find_dirt_gap` (0059) + `drop_dirt` (0107, 0/454: `g-=5` memory-op, `(c=gp(),c)>=K1&&c<=K2` scan loop, `(int)` cast for signed jg) **byte-exact** (find_hanging_dirt's 1 byte is the expected far-call-opt) |
| leapfrog (`3382`) | 1/1 **MODULE COMPLETE** | `leapfrog_hit` (0006) **byte-exact** (`-N -v`). 0/494. Projectile field 0x2a is a far pointer; the speed divisor at 0x50d0 is a `float`. |
| lightning (`480f`) | 1+ | `lightning_step` (000c, leading) **byte-exact** (`-N -v`): per-pixel bolt-walk callback -- off-sides stop-or-wrap, tank colour (<0x50) hostile-damage+stop, dirt (>=0x69) grow box+burn white+1-in-10 stop, sky paint+stop. 0/312. **Debunks another "wall"**: the sky case must be FALL-THROUGH after `if(c>=0x69){...;return 1;}`, NOT an `else` -- the else makes BC4 emit a dead skip-jump (the dirt block ends in returns) that also forces a near jmp earlier, cascading ~95 bytes. Removing `else` -> 0. |
| keytables (`565a`) | 2/2 **MODULE COMPLETE** | The game's own keyboard helpers (user-flagged: not in the Fastgraph driver). Built `-ml -v` (NO -N, plain push-bp prologue). `key_to_scancode` (0003) 0/16: `return g_getch_to_scan[code]` (word table 0x9510) -- the dead second `pop bp;retf` epilogue reproduces naturally under -v for this shape. `scancode_to_char` (0013) 0/62: `if(scancode>=0xa8) return 0; c=g_scan_to_char[scancode]` (word table 0x9910); `if(c<0x80 && (g_ctype[c]&8) && (shift&3)) return toupper(c)` (ctype table 0xc2eb byte-indexed, bit 8=letter; toupper 0:21e2); `return c`. |
| plasmafx (`3770`) | 4/5 | `plasma_explode` (041d) **byte-exact** 0/526 (`-N -v`, FP, 144 masked; fork-drafted + fixed): grow a plasma ball ring-by-ring (textured/flat per g_plasma_texture, odd/even sound), 0x81-frame crackle, palette-fade to blue, erase, then damage every living tank in range `(int)((radius-dist)*g_plasma_damage/radius)+80`, capped 110, sparing the shooter. Fixes over the draft: `radius` is a **register param** (di, cached before the stack probe) not a separate local; trailing `return;` for the eb00; `damage` **block-scoped** inside the hit `if` so it lands BELOW the fn-level FP-conversion scratch (bp-0x12 vs bp-0x10). NOTE seg 3770 != src/plasma.c (seg 3869). Also byte-exact: `plasma_draw_pixel` (02fd) 0/136, `plasma_flat_pixel` (0385) 0/102, `plasma_erase_pixel` (03eb) 0/50. draw/flat skip the shooter's own tank and dirt pixels (0x50..0x68) via `if(&g_players[c/8]==g_current_player || (c>=0x50&&c<=0x68)!=0) return;` (|| guard, materialized &&); draw's texture uses **pointer arithmetic** `*(g_plasma_texture + (x-box_x0) + (y-box_y0)*stride)` (folds x into the ptr first, left-to-right) not `arr[idx]`; erase compares `(unsigned)get_pixel()>=0xc8` (jb). g_get_pixel/g_put_pixel far-ptr calls at eef8/eef4. Remaining: plasma_fire (0009). |
| choosetarget (`1a69`) | **2/2 MODULE COMPLETE** | `target_nth_tank` (02b1) 0/328 (Player stride 0xca; inner guard one `if(marks[j]==0 && g_players[j].x<minx)`), and `choose_target_dialog` (0002) **byte-exact 1/687** (1 = the far-call-opt byte at 0x131 on the forward call to target_nth_tank; 0 real diffs). The "Choose Target" box: a toolkit event loop over the unnamed 3f19 window library + 44e7 mouse layer (all masked external calls). Keys cracking it (576→1): (1) **one far-ptr param**, `void choose_target_dialog()` has NO args but the window handle `win` is a `far*` local at [bp-4]/[bp-2]; the toolkit far-ptr fields +2/+6 are accessed via repeated `les bx`. (2) register order: declare `flag` before `ev` so flag→di, ev→si (BC4 gives first reg-var di here, cf. target_nth_tank i/j). (3) `while(get_event()!=0x80);` empty-body while gives the entry `eb00`; dispatch is `if(ev!=0x80){keyboard}else{mouse}` (je to the else/mouse block). (4) the digit test must be `if(target_nth_tank(k)==0) beep; else flag=1;` (branch-placement: di=1 is the jumped-to arm). (5) the mouse bounds test is assign-in-condition `if((buttons=mouse_poll(&mx,&my))!=0 && g_field_left<=mx && mx<=g_field_right && ...)` -- keeps `or ax,ax` live (plain stmt reloads [bp-0xe]) AND writes each bound `LIMIT<=var`/`var<=LIMIT` in the order the operands load. (6) trailing `return;` forces the 3-way convergence `eb00 jmp epilogue`. Sentinel: when no tank is hit and the pixel at the click is sky (`<0x50`), target = `(struct player*)&g_dirt_red` (ds:0xdd4c). OBJ seg 0x3f7 == 0x2af+0x148. |
| walkline (`271b`) | 9/9 COMPLETE | `walk_line` (0733) **byte-exact** 0/232 (`-N -v`): generalized Bresenham that calls a far function-pointer `(*fn)(x,y)` per point and stops when it returns 0. 11 locals mapped incl. a block-scope swap temp (lowest slot). Idioms: `register int dy,dx` DECL ORDER sets si/di (dx->di); doublings written `x+x` not `2*x` (orig uses `add ax,reg`, not `add ax,ax`); branch-placement inverted to `if(d<0){major}else{diag}` (d<0 arm fall-through); in-loop exit is `return;` (jumps past the loop-exit eb00 straight to the epilogue) NOT `break;` (which merges with it). Also byte-exact (added in segment order, verified at shifted objoffs): `static_ball_pixel` (0427) 0/124 -- 1-in-4 crackle pixel with wrap-around walls (`||` field-bound guards, wrap math, trailing `return;` for the eb00); `static_ball_mirror` (04a3) 0/107 -- walk_line callback plotting 4 quadrants (backward intra-module near calls to static_ball_pixel match since the relative distance is preserved), `return 1`; `static_ball_erase_pixel` (050e) 0/53 -- ball colour->sky, trailing `return;`. death_static_ball (0543) sits between erase and walk_line in the EXE (walk_line now compared at objoff 0x11c). `death_siren` (03b5) 0/114 -- cycle the dying tank's 8 colours 40 times with a rising 1000..4000 Hz tone (`freq+=200; if(freq>4000) freq=1000`), palette calls `(*g_palette_set_block)(c,8)`/`(*g_palette_rotate)(c,8)` with `c=color` copied each iteration, `sound(freq)` else `delay(5)`, `nosound()` at the end. `tank_fly_apart` (081b) 0/105 and `tank_crumble` (0884) 0/89 -- grab the tank's pixels (`grab_tank_pixels(p,&count)`), scatter/slide them, `free()`; both straight-line void fns that need a trailing `return;` to emit the dead second `leave;retf` epilogue the shipped build has (bare-call + explicit return). `death_static_ball` (0543) **byte-exact** 1/496 (the 1 is the expected walk_line far-call-opt byte; 146 FP masked): a crackling colour-250 ball grows radius 5->random(60)+45 in steps of 2, 4 angular sub-steps each; per step `angle=(double)deg*(pi/180)`, `offset_to_screen(0,0,(int)(radius*sin(angle)),(int)(radius*cos(angle)),&sx,&sy)`, `deg+=random_below(30); if(deg>90) deg-=90`, optional `sound(10000)`, `walk_line(0,0,sx,sy,static_ball_mirror)`, `nosound()`; then `kb_poll_scan()` per radius; then damages every living tank with `sqrt(distance_squared(x,y,p->x,p->y))<max_radius` via `hit_tank(p,20,1)`, skipping the dying tank; finally `walk_disc(x,y,max_radius,static_ball_erase_pixel)` + `mark_dirt_radius(x,max_radius)`. **Key idioms**: (1) FP ops are MASKED by cmpfn and the RTL sin/cos/sqrt/ftol calls are external relocations (seg+off masked) -- so only the integer structure, stack/arg layout and loop shape must match; (2) the int->double conversion temp lands at bp-0xe (above sx/sy) only when `sx,sy,angle` are declared in a NESTED BLOCK (fn-level FP temp allocates higher; block locals below); (3) the self-tank skip is written `if(p->x!=x || p->y!=y){ body }` (|| wrapping the body -> `jne body`+`je continue`), NOT `if(==&&==) continue;` (which adds an extra jmp). x is cached in di (heavily-used param). Remaining 271b: tank_dies (0005). |
| moronai (`362c`) | 2/3 | `moron_pick_weapon` (02d1) **byte-exact** (`-N -v`): the Moron AI's weapon choice -- count owned weapons (inventory far int[] at player+0xb2, loop to g_weapon_count e4f0), pick the Nth owned at random (`chosen=random_below(nowned)+1`, walk until `--chosen<=0`), validate `chosen` in range and still owned (`||` guard -> chosen=0), then set player+0x36 to 0 (Baby Missile) when a veto check fires or `random_below(5)==1`, else to chosen. 0/227. Trailing `return;` for the convergent eb00. `sum` of counts is computed-but-unused (faithful to the 1995 code). `moron_aim` (0241) **byte-exact** (1 expected far-call-opt byte): power=`(random_below(p->field_a2)+1)*10` (+0x34), query clear sides via 1276:01e7, then `do{bad=0; p->angle=random_below(0xb5); if(angle>90 && ok_a==0) bad=1; if(angle<90 && ok_b==0) bad=1;}while(bad)` (+0x32), then `return moron_pick_weapon(p)` (forward intra-module call -> the far-call-opt byte; `return void_fn()` for the convergent eb00). Remaining: **moron_buy (004e) -- C++ wall, DEFERRED**: opens with the C++ local-object registration (`lcall 0,0x2d25`, seg 0x262c/size 0x38), an FP accumulator (`fldz;fstp [bp-0x36]`) and a local BigInt temporary built with `bigint_from_long` (0xaf7:01bc) / `bigint_greater` (0xaf7:26d0) to compare each item's price to cash -- needs the real C++ class + -P pass. |
| deathstar (`4be7`) | 1/1 **MODULE COMPLETE** | `death_star_burst` (000f, only fn) **byte-exact** (`-N -v`). 0/1146 (1146 bytes, 146 masked). Death's-Head effect: a 10-slot round-robin scheduler spawns 60 growing `+` crosses at random angle(`random_below(360)*g_deg2rad`)/distance(`random_below(10)`) around the tank via sin/cos, grows/erases/redraws each, tracks the y-extent (ymin/ybound), then erases the leftovers and restores the touched strips. Idioms, all needed together: (1) **FP locals `rad,dist,dy,dx,angle` declared in the spawn `if`-BLOCK** (not fn top) so the random int-scratch lands at [bp-6] above them and `angle` (declared LAST) at [bp-0x22] -- block-scope slot lever; (2) the `(double)random` round-trip needs a **named `double angle` intermediate** (`angle = random_below(360); rad = angle * g_deg2rad;`) -- inline `(double)random_below()*k` folds to `fild;fmul` and drops the [bp-0x22] temp (frame 0x6a vs 0x72); (3) **ymin declared before ybound** so BC4 gives ymin the di register and ybound memory [bp-4] (min-tracker=register, matching the orig; `register` kw is ignored under `-v`); (4) tail `return restore_strip(ymin,ybound);` for the single `eb00`. g_deg2rad dbl 0x6814, g_510e flag, field bounds ef42/ef3c; place_offset 3dcc:00a1, erase/draw_point 39d4:0463/037b, restore_strip 162c:0104. |
| chooser (`2132`) | 1+ | `chooser_aim` (000f, leading) **byte-exact** (`-N -v`): final `return;` needed. 0/225. |
| digger (`251b`) | 1+ | `digger_hit` (000a, leading) **byte-exact** (`-N -v`, 1 far-call-opt). 278 bytes. |
| funky (`2dce`) | 1+ | `funky_bomb_hit` (0000, leading) **byte-exact** (`-N -v`, 1 far-call-opt). 137 bytes. |
| aisolve (`44b2`) | 1+ | `ai_solve_shot` (000a, leading) **byte-exact** (`-N -v`): final `return;` needed. 0/345. |
| tosser (`4b6b`) | 1+ | `tosser_aim` (0007, leading) **byte-exact** (`-N -v`): body inside `if (no live target) { ...; return; }` followed by a second `return;`. 0/247. |
| timer (`4b59`) | 3 | **3/3 byte-exact** (source level): `timer_isr` (`void interrupt`), `timer_restore` (`int`), `timer_set_rate` (`int`). Fast 8253 PIT / IRQ0 driver. The one OBJ byte that differs in `timer_restore` is TLINK's far-call optimization (see below), not a source diff. Key: `timer_restore`/`timer_set_rate` are **K&R implicit `int`** (value-returning); `n` is **unsigned** (`ja`/`jbe`, zero-extend for `0x10000L/n`); `timer_restore` is literally `return timer_set_rate(0);`. Globals (DGROUP): `g_timer_old` far-ptr `ee70`, `g_timer_count` `ee74`, `g_timer_reload` `ee76`, `g_timer_ticks` `ee78`. Lib calls: `_dos_getvect`/`_dos_setvect`(8), `_chain_intr`, `atexit`, `LDIV@`. |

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

Everything else: not started. ~90 game/library modules remain. The data
segment (`5f38`, DGROUP) is one shared layout: to reproduce relocations in a
fully linked EXE, every global across all modules must land at its original
offset, so global declarations and their order are part of the task, not just
code. Per-function/-module byte matching (masking relocations) is the unit of
progress until enough modules exist to attempt a full link.
