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

## 5. Ownership

No global variables, no `RefCell`, no `Rc`. Calculations take plain values (`solve_power` gets a `Shooter` and a `Physics`).
Module functions take their own part of the state. `&mut Game` is only for functions that can reach everything, for example
because they poll the keyboard. Never hold a borrow across a callback; copy small values out first.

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

For functions that draw, compare the four planes and the palette. `tools/oracle.py` can call any function (`Machine.call`),
stop anywhere (`Machine.hook`) and play whole rounds (`tools/oracle_round.py`).

**Traps of the oracle**
- Unicorn keeps translated code. `hook()` clears it; code that Python writes over old code needs its own address.
- Call functions only after `boot()`: the start routine sets up the stack limit and rewrites FPU instructions.
- `random_init` does not clear the second value that `random_gauss` keeps.
- The program needs `TALK*.CFG` and `*.MTN` in its folder. Without them other random numbers are drawn.

Before a commit: `cargo fmt`, `cargo clippy --all-targets`, `cargo test`, `python3 tools/gen_addresses.py --check`.

## State of the modules

Phases 0 and 1 have ported single functions; their modules are not complete.

| Module | Functions done |
|---|---|
| random | all 8, equal to the original (`normalize_weights`, `pick_weighted`, `random_direction` not compared yet) |
| bigint | all, equal to the original in 6,000 pairs of numbers, faults included; `bigint_debug_print` is not needed |
| bigintio | all; `bigint_to_string` compared, `bigint_write` and `bigint_read` follow the source |
| walkline | `walk_line` |
| guidance | `solve_power` |
| projectiles | `compute_step_rates`; the first part of `update_projectiles` |
| font | `init_font`, the pixel loop of `draw_text` (all 255 characters equal to the original except `~` and `@`, which `draw_text` treats differently) |
| drawicon | all, equal to the original |
| ranges | decoding of the files, the file check of `mountain_find_file`; `mountain_draw` is missing |
| x360mode | `x360_put_pixel`, `x360_get_pixel` in `platform/vga.rs` |

`gallery.rs` is not part of the game. It goes away when the game itself starts.
