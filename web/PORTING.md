# Porting C to Rust: the rules, each with an example

The reasons are in `../port-plan.md`, section 5. The examples are real code from `crates/scorch-core`.
The state of each module is at the end.

## 1. One module, one file, same names, same order

`src/random.c` becomes `src/random.rs`. Each function starts with its name and address, so that both can be read side by side:

```rust
/// `random_below` (3bf9:048b): 0 to n-1, and 0 for n = 0 without using up a random number.
```

The order of effects stays as in C: random numbers, pixel reads and writes, sounds, waits. If C evaluates `a() + b()` and both
draw random numbers, look at the machine code for the order.

## 2. Numbers

`int` is `i16`, `unsigned` is `u16`, `long` is `i32`. `as` is forbidden outside of `platform/num.rs`; use its named functions.

```rust
low_word(v)              // C: (int)v, drops the upper bits
unsigned(n), signed(r)   // same bits
```

Overflow stops the program. Where the original really wraps, write `wrapping_add` and say why:

```rust
/// 16-bit integers wrap in the original, and shots do fly that far, so they wrap here too.
let mut dx = x1.wrapping_sub(x0);
```

## 3. Floating point

An expression is calculated in `X87` (80 bits). `f64::from(...)` stands exactly where C stores a `double`, nowhere else.

```c
c = c * c;                                                      /* double c */
d = 2.0 * c * (tan(angle) * dx - dy);                           /* double d */
```
```rust
let c = f64::from(x87(c) * x87(c));
let d = f64::from((X87::tan(angle) * x87(dx) - x87(dy)) * (X87::from(2.0_f32) * x87(c)));
```

- Arguments of `sin`, `sqrt` and so on are `double` in the C library, so they are rounded; the result has 80 bits.
- A function that returns `double` returns `X87`: the value is still in the FPU.
- `(int)x` is `x.trunc_to_i16()`. It wraps. Rust's `as` would limit the number.
- `65535.0f` is an `f32`.
- `x *= -1.0` is `-x`.

## 4. Types that say what they mean

Pointers that may be null are `Option`. Numbers with a fixed meaning are enums with a full `match`, never `_ =>`.
Return codes become a type:

```c
return -2;                      /* never with this angle */
```
```rust
return Err(NoPower::WrongAngle);
```

A callback that returns 0 or 1 gets a name for each:

```rust
walk_line(x0, y0, x1, y1, |x, y| if blocked(x, y) { Walk::Stop } else { Walk::On });
```

A setting that has a value without a meaning (`PLAY_MODE=None`) gets its own case. It is neither rejected nor corrected.

## 5. The state: `Game`

`state.rs` has `struct Game` with the EXE, the machine (clock, screen, files, keys, speaker), the random numbers, and one field for
each module. A global variable `g_x` of `src/m.c` is `g.m.x` (`cfg_` stays in the name: `g.game.cfg_team_mode`). Its first value
comes from the EXE, in `State::new`. Functions are free functions that take `g: &mut Game` first, or `&Game` if they change nothing.
Pure calculations take plain values.

```rust
pub fn ui_draw_ring(g: &mut Game, cx: i16, cy: i16, radius: i16, color: i16) {
    ui_walk_ring(g, cx, cy, radius, |g, x, y| g.put_pixel(x, y, color));
}
```

- Pointers to players, teams, dialogs and widgets are numbers: `g[p].cash`, `g[team]`, `g[w].x1`, `g.widget(w, i)`.
- Callbacks get `g`: `fn(&mut Game, ...)` if they are stored, `impl FnMut(&mut Game, ...)` if not. Copy small values out before the call.
- C arrays are `Table<T>`, with an `i16` index as in C. An index outside stops the program.
- Settings with fixed values are the enums in `choices.rs`. What a dialog callback returns is `Outcome`.
- Output pointers become results: `fn f(..) -> (i16, i16)`, or `Option` if the C function returns 0 for "nothing".
- The graphics driver is part of `Game` (`gfxvars.rs`): `g.put_pixel`, `g.get_pixel`, `g.hline`, `g.vline`, `g.fill_rect`,
  `g.save_rect`, `g.restore_rect`; the palette is in `palette.rs`. Every such call costs time on the virtual clock.
  `g.delay(ms)`, `timer_ticks(g)` and `g.machine.sound(hz)` replace the C library.
- `printf` with formats from the EXE: `format(g.exe.text(&at::LIT_03), &[name.into(), n.into()])`. `draw_text` takes the finished text.
- C++ objects (`BigInt`, generators of the sky) are Rust types with methods. Memory that C frees is dropped.
- Functions without any caller are not ported. A `//` comment in their place names them with their address.

## 6. Built-in data

Never copy a text, table or picture into the source. `exe/addresses.rs` has a name for each; it is generated:

```
python3 tools/gen_addresses.py --show shop      # which LIT_ is which text
```

Numbers inside expressions (`* 400.0`, `>= 0x50`) are program logic and stay in the code.

## 7. Faults of the original

They stay. Where the original reads memory that it does not own, the case is listed in `port-plan.md` 5.4 with the result that DOS gives.
Say it in the comment, as for `pick_weighted`, whose result is one too high.

## 8. Proof

A module is done when its functions give the same results as the original:

```
web/target/venv/bin/python tools/oracle_vectors.py web/target/vectors    # the original calculates
cd web && cargo run --release -p scorch-cli -- vectors target/vectors    # the port must agree
```

Functions that draw or change the state get a **scene**, in both languages:

- `tools/scenes/<area>.py`: calls in the original. The text at the top of `tools/oracle_scenes.py` shows how; a scene can start at the
  main menu or after a round between computer players.
- `crates/scorch-cli/src/scenes/<area>.rs`: the same functions in the port (macro `calls!`), and one entry in `AREAS` of `scenes/mod.rs`.

```
target/venv/bin/python ../tools/oracle_scenes.py target/scenes <scene or area>     # the original calculates
cargo run --release -p scorch-cli -- scenes target/scenes ../game [scene]          # the port must agree
```

The port gets the memory of the original first (`snapshot.rs`). After each call result, time on the virtual clock, screen and
number of random numbers must be equal, and at the end all variables, players, teams, items and pixels.

`tools/oracle.py` can call any function (`Machine.call`),
stop anywhere (`Machine.hook`) and play whole rounds (`tools/oracle_round.py`).

**Traps of the oracle**
- Unicorn keeps translated code. `hook()` clears it; code that Python writes over old code needs its own address.
- Call functions only after `boot()`: the start routine sets up the stack limit and rewrites FPU instructions.
- `random_init` does not clear the second value that `random_gauss` keeps.
- The program needs `TALK*.CFG` and `*.MTN` in its folder. Without them other random numbers are drawn.

Before a commit: `cargo fmt`, `cargo clippy --all-targets`, `cargo test`, `python3 tools/gen_addresses.py --check`.

## State of the modules

A module with `not ported yet` at its top is a skeleton: signatures and state, no code.

| Module | Functions done |
|---|---|
| random | all 8, equal to the original (`normalize_weights`, `pick_weighted`, `random_direction` not compared yet) |
| bigint | all, equal to the original in 6,000 pairs of numbers, faults included; `bigint_debug_print` is not needed |
| bigintio | all; `bigint_to_string` compared, `bigint_write` and `bigint_read` follow the source |
| projectiles, guidance, shotfall, tracer, mirvdmg, roller, riotfire, digger, laser, leapfrog, funky, flame, liquid, plasmafx, dirttower, fuzzyblast, deathmelt, deathstar | all, equal in the 51 scenes of `weapons` (every weapon, wall, guidance, shield and way to die; four human tanks) and in the vectors `solve_power`, `step_rates`, `shot_step`, `flights`; they need the tanks and players of other branches and were equal in a trial merge. Not reproduced: two reads of foreign memory in the original with wrapping walls, behind the blast texture (see `texture_color`) and, for `death_flames` at the right edge, behind the bitmap of the sky |
| oldshot, popcorn | nothing calls them, not ported |
| font | all, equal in scene `drawing`; all 255 characters compared one by one |
| drawicon | all, equal to the original |
| sky, environment, ranges, sineland, disc, screenwipe, plasma | all with a caller (and the sine land, the seven wipes), equal in scenes `land_skies`, `land_settings`, `land_mountains`, `land_sines`, `land_pixels`, `discs`, `distances`, `wipes`, `plasma`. Only in 360x480: in the high modes `height * 95` of the mountains wraps, that follows the source |
| walkline, clearpath, dirt, dirtcolumns, hangdirt, droptanks, pixellist, lightning, meteor | all with a caller, equal in scenes `dirt_falls`, `dirt_weapons`, `tanks_fall`, `free_ways`, `storm`, `meteors`, `static_ball`, `deaths`, `deaths_simultaneous`, `deaths_in_cavern`, `flying_apart`. These scenes need drawtank, shield, player, award, comments, playersetup, tracer, flame and projectiles; they were equal in a trial merge with the work on those modules |
| dialog, updatewin, itemdesc, filedlg, sysmenu, mainmenu, settings | all with a caller, equal in the scenes `dialog_*` and `menu_*`. `menu_config`, `menu_save_load`, `menu_update_shop` and `menu_main` need config, player and cash; they were equal in a trial merge with the work on those modules. Not compared: keys through the BIOS (`menu_get_key_dos`), a joystick, `menu_fatal_error`. A `%` in a text that a player has typed: the original takes it as a format of `printf`, the port draws it |
| draw3d, uidisc, initgfx, vgacolor | all, equal in scene `drawing` |
| pointer, joystick | all, equal in scene `pointer`; joystick follows the source |
| digits, keytables | all, equal in scene `numbers` |
| scatter, dissolve, quote, exitquote | all, equal in scenes `scattering`, `dissolving`, `last_words` |
| keyboard | all; own tests |
| computer, aiplayer, aisolve, chooser, lineoff, moronai, poolaim, tanksbtw, tosser | all, equal in the scenes `aim_*`, `corrections`, `targets`, `lines`, `computers_buy`, `turns_*`, `round_walls_*`, `fault_*`, but only together with the modules of the other areas. `shooter_aim` reads unset places of the stack: the port takes them as "clear", as in all 3456 cases measured in 12 games; the scenes `aim_*` set them |
| savearea, speaker, palette | all, equal in scenes `saved_areas`, `speaker`, `palette` |
| dbgprintf, firewall, gfxvars, videomodes | all; follow the source |
| player, teams, cash, award, items, market, config | all with a caller, equal in scenes `players`, `friends`, `money`, `goods`, `prices`, `settings_file`, `saved_players`, `status_line`; files byte for byte. `damage` (needs drawtank, statshld, tankicon) and `teams_dialog` (dialog, drawtank, tankicon) were equal in a trial merge. `load_config` and `save_config` have no scene of their own |
| shop, sell, inventory, rankings, playersetup, reassign | all with a caller. The parts without a dialog are equal in scenes `buying`, `shop_parts`, `ranks`, `setup_parts`, `palettes`. The screens need dialog, drawicon, tankicon, drawtank and others; `shop_screen`, `shop_clicks`, `selling`, `inventory_window`, `inventory_clicks`, `rankings_screen`, `final_screen`, `player_setup`, `player_setup_keys`, `reassign` were equal in a trial merge with the branches that have them. Never run in the port: `inventory_descriptions` (needs itemdesc) |
| drawtank, tankicon, statshld, shield, intdist, play, controlpanel, tankpanel, choosetarget, retreat, comments, game, syncround, simround | all with a caller, equal in the scenes `tanks`, `tank_shields`, `status_bar`, `tank_distances`, `placing`, `mass_kill`, `identify`, `target_choice`, `giving_up`, `driving`, `control_panel`, `human`, @TALK@ and in whole rounds `round_*` (sequential, simultaneous, synchronous). `tools/oracle_replay.py <seed> <types> [mode]` compares a round from the start of the program at each shot. Until `load_config` is ported it stops there; with the settings taken from the original it was equal in @N@ rounds. In the same way: command line, exit code and last text of `quit_program`. Not compared: humans in simultaneous rounds, the keys of the System Menu (`system_menu_key_hook`), other graphics modes than 360x480 |
| fgdriver, x360mode, gfxpos, timer, strutil, messages | replaced by `platform/` and the methods of `Game`; strutil has `print` and `print_dollars`, which leave the text in `g_text_buffer` as the original does |

`gallery.rs` is not part of the game. It goes away when the game itself starts.
