# Assembly to C patterns

Read this before drafting a function. It says which C shape Borland C++ 4.0
(`BCC -c -ml -a [-N] -v`) turns into which code, so that a first draft can match.

**Where this comes from.** The `.OBJ` files built with `-v` hold line numbers.
Pairing those with the original's bytes gave source-to-code listings for 118
functions that match apart from the known linker differences. Another 61 matched
functions were checked without line numbers. The git history and the session
notes supplied the shapes that took several attempts. Nothing was compiled for
this file.

Each pattern has a status:

- **Confirmed**: seen in a matched function, which is named.
- **History**: a git commit or session note records that the other shape failed.
  It was not re-tested here.
- **Inferred**: follows from confirmed patterns, but has not been compiled.

Snippets are the original's own bytes, disassembled. `word ptr` is left out.

## Checklist for a draft

0. **Is it C++?** If the prologue, right after the stack-check, does
   `mov ax,<seg>; mov bx,<off>; lcall 0, 0x2d25` (registering a cs:offset cleanup
   handler) and the body saves/restores `ss:[0x14]`, it is a **C++ function with
   local class objects** (arbint/Player etc., freed via a destructor call with a
   flags arg like `bigint_free(&o, 2)`). Write it as a `.cpp` file with the real
   class ([19](#19-c-modules)). The bytes just before the function are its
   exception table.
1. **Get the true length** with `python3 tools/fnlen.py SEG:OFF`. For the last
   function in a segment, disassemble to the next prologue.
2. **Disassemble the original** with `tools/exe.py disfp`. Work from this, not
   from Ghidra's C, which hides block order, slots and registers.
3. **Read the prologue** ([1](#1-prologue-flags-frame-and-parameters)): `-N` or
   not, frame size, and whether `si`/`di` are saved.
4. **Read the last bytes** ([2](#2-the-last-bytes-say-whether-the-source-ends-in-return)):
   they tell you whether the source ends in `return`.
5. **List the slots** `[bp-2]`, `[bp-4]`... downwards. That is the declaration
   order. Mark the slots used by `fnstsw`/`fild`: those are hidden temporaries,
   not variables.
6. **Mark every conditional jump that only hops over a `jmp`**
   ([3](#3-a-conditional-jump-over-a-jmp-is-an-if-with-a-jump-statement)). Each
   one is `if (...) return/break/continue;`. Two tests before the `jmp` mean `||`.
7. **Write statements in address order.** The code that falls through is the
   `then` arm. Do not tidy up or reorder.
8. **For each statement, check** whether a value is reloaded from memory or used
   while still in `ax` ([7](#7-reload-or-reuse-was-the-assignment-inside-the-condition)),
   and which operand is loaded first ([9](#9-operand-order-is-source-order)).
9. **Check the types**: `jl/jg` or `jb/ja`, `cwde`, `dword` or `qword`
   ([10](#10-types-seen-in-the-code), [11](#11-floating-point)).
10. **Look for a matched sibling** in `src/` and copy its shapes and externs.
11. **Compare over the full length.** Then check the
    [differences that are not source errors](#differences-that-are-not-source-errors)
    before changing anything.

If the draft misses, fix the **first** differing instruction only. One wrong
length shifts everything after it, so later differences may mean nothing.

## Patterns, most frequent first

### 1. Prologue: flags, frame and parameters

**Confirmed**, every matched function.

| Code at the start | Meaning |
|---|---|
| `cmp [0x519a], sp; ja; lcall 0, 0xa2ce` | The module is built with `-N`. If it is missing, build without `-N`. |
| `push bp; mov bp, sp` | No stack locals and no hidden temporaries. |
| `enter N, 0` | N bytes of locals plus hidden temporaries. |
| `mov si, [bp+6]` **before** the stack check | A parameter lives in a register. This happens with or without `register`. |
| `mov si, [bp+6]` **after** the stack check | A body statement copies the parameter into a local: `threshold = maxdist;` (`nearest_tank`, `2fa0:0091`). |
| `les bx, [bp+6]` anywhere | `[bp+6]` and `[bp+8]` are **one** far pointer parameter (`death_melt`, `352c:0089`). |

Functions are K&R style. An omitted return type means `int`, and `void` or `int`
makes no difference to the exit code by itself.

### 2. The last bytes say whether the source ends in `return`

**Confirmed.** All 118 line-paired functions follow this table; 88 of them end in
a `return`.

| Last bytes | Source |
|---|---|
| One plain exit, nothing extra | No final `return`; the code falls off the end |
| `si`/`di` saved: `jmp` to the next instruction (`eb 00`), then the exit | Ends in `return;` or `return X;` |
| No `si`/`di`: the exit appears **twice** (`5d cb 5d cb` or `c9 cb c9 cb`) | Ends in `return;` or `return X;` |

`eb 00` and the doubled exit are the same thing. The `return` makes one exit and
the closing brace makes another. BC4 copies the exit inline when it is two bytes
(`pop bp` or `leave`, then `retf`), and jumps to it when `si`/`di` must be popped.

```c
        restore_sky_pixel(x, y);
    return;
}
```

```asm
0535  9a1915c232    lcall 0x32c2, 0x1519
053a  83c404        add sp, 4
053d  eb00          jmp 0x53f
053f  5f            pop di
0540  5e            pop si
0541  5d            pop bp
0542  cb            retf
```

Example: `static_ball_erase_pixel` (`271b:050e`). Without `si`/`di`, from
`chooser_aim` (`2132:000f`):

```asm
00e5  26ff5f08      lcall es:[bx + 8]
00e9  83c404        add sp, 4
00ec  5d            pop bp
00ed  cb            retf
00ee  5d            pop bp
00ef  cb            retf
```

- **`return call();` and `call(); return;` give the same code with `-v`.** Compare
  `spoiler_aim` (`44b2:0163`, `return ai_finish_aim(p);`) with
  `static_ball_erase_pixel`. Older notes that require `return call();` were
  measured without `-v`.
- A `return` in the middle follows the same rule: an inline exit without
  `si`/`di`, a `jmp` to the exit with them.
- If a jump table follows the function, the table sits after the last `retf`.
- A function that is short by exactly two bytes usually lacks the final `return;`.

### 3. A conditional jump over a `jmp` is an `if` with a jump statement

**Confirmed.** In the 118 listings, every conditional jump that hops over a
**short** `jmp` is an `if` around `return`, `break` or `continue`. The only
exception is the default jump of a `switch`.

```c
if (target < x && g_walls_wrap == 0)
    return 0;
```

```asm
0122  8b4608        mov ax, [bp + 8]
0125  3b4606        cmp ax, [bp + 6]
0128  7d09          jge 0x133
012a  833e0e5100    cmp [0x510e], 0
012f  7502          jne 0x133
0131  eb71          jmp 0x1a4
```

Example: `is_path_clear` (`4bac:010c`). An `if (...) { block }` instead jumps
straight past the block, with no `jmp`:

```c
if (y < g_field_top || y > g_field_bottom)
    return 0;                                   /* hop, then jmp */
if (x < g_field_left || x > g_field_right) {    /* jumps straight past the block */
```

```asm
00ee  3b3e40ef      cmp di, [0xef40]
00f2  7c06          jl 0xfa
00f4  3b3e38ef      cmp di, [0xef38]
00f8  7e02          jle 0xfc
00fa  eb3a          jmp 0x136
00fc  3b3642ef      cmp si, [0xef42]
0100  7c06          jl 0x108
0102  3b363cef      cmp si, [0xef3c]
0106  7e33          jle 0x13b
```

Example: `laser_erase_pixel` (`3319:00d8`).

- **`||`** is the shape "first test jumps **to** the `jmp` or the block, last test
  is inverted and jumps past it", as in the snippet above.
- **`&&`** is the shape "every test jumps **past** it".
- Consecutive `if (a) return; if (b) return;` give one hop each. A single
  `if (a || b) return;` gives one shared `jmp` or one shared inline exit, as in
  `config_open_file` (`246a:0055`).
- Do not rewrite `if (a || b) continue;` as `if (!a && !b) { ... }`. The logic is
  equal and the code is not.
- **Exception, range:** when the target is more than 127 bytes away, BC4 also hops
  over a **near** `jmp` (`e9`, three bytes). That says nothing about the source.
  There were 51 of these. Judge by where the `jmp` goes: the exit, the end of the
  loop, or simply past a long block.

### 4. Loops

**Confirmed.**

| Source | Code |
|---|---|
| `for (i = 0; i < n; i++) body` | init; `jmp test`; body; `inc`; test; `jl body` |
| `while (c) body` | `jmp test`; body; test; jump back |
| `while (f() != 0x80) ;` | `jmp` to the next instruction (`eb 00`); test; jump back to the test |
| `do body while (c);` | body; test; jump back; no entry `jmp` |
| `for (;;) body` | body; `jmp body`, no test |

```c
for (j = 0, flag = 0; j < 10; j++) {
```

```asm
0276  33ff          xor di, di
0278  c746fa0000    mov [bp - 6], 0
027d  eb2d          jmp 0x2ac
```

```asm
02ab  47            inc di
02ac  83ff0a        cmp di, 0xa
02af  7cce          jl 0x27f
```

Example: `spoiler_aim` (`44b2:0163`).

- The order of the initial stores is source order. If the counter is cleared
  before another variable, use the comma form above.
- **Success code after the loop's back jump:** the source uses `break;` and puts
  that code after the loop, not a `return` inside it. Example: `scatter_next`
  (`2676:015c`).
- **First call peeled off above the loop:** the increment is inside the call.
  Example: `find_hanging_dirt` (`2a1e:0007`).

```c
c = (*g_get_pixel)(x, y);
while (c < 0x69)
    c = (*g_get_pixel)(x, ++y);
```

```asm
0022  56            push si
0023  eb04          jmp 0x29
0025  46            inc si
0026  8bc6          mov ax, si
0028  50            push ax
0029  ff7606        push [bp + 6]
002c  ff1ef8ee      lcall [0xeef8]
0030  83c404        add sp, 4
0033  8bf8          mov di, ax
0035  83ff69        cmp di, 0x69
0038  72eb          jb 0x25
```

### 5. Local slots and registers

**Confirmed**: stack slots go downwards in declaration order. All 22 functions
where the order could be checked automatically agree: the first local declared is
nearest `bp`.

- A local kept in a register has no slot, so skip it when you count.
- Hidden temporaries (integer to floating point, `fnstsw`, a `switch` value) come
  after the function-level locals. Locals declared in an inner block come after
  temporaries already used by earlier code. If a temporary sits **between** two
  variables, the lower one is declared in an inner block. Example:
  `mirv_apply_damage` (`35d5:0009`).
- Locals in separate inner blocks can share one slot. If the original uses two slots,
  declare two variables with different names at function level (History, from
  `simultaneous_player_action`, `4249:02fe`).

**Registers are a tendency, not a rule.** Of 70 matched functions that save both,
`si` is mentioned more often than `di` in 44, equally often in 21, and less often
in 5.

- Expect the busier variable in `si`. When two parameters tie, the first goes to
  `si`.
- Plain locals are placed in registers without the keyword. Start without
  `register`, and add it only if the wrong variable was chosen.
- The order of `register` declarations does not decide it. In `ai_solve_shot`
  (`44b2:000a`) the first is in `di`; in `spoiler_aim` the first is in `si`.
- `dx`, `cx` or `bx` can hold a variable that is not live across a call:
  `panel_guidance_enabled` (`27a8:000d`) keeps its loop counter in `dx`.
- A register that looks impossible to get often means that the draft has a variable
  the source did not have, or a ternary written as `if`/`else`.

### 6. Shared code at the end of two branches

**Confirmed.** `-v` stops merging across statements, but BC4 still merges the
equal ends of **one** statement. The last copy in the function stays, and earlier
copies become a `jmp` into it.

```c
if (cond)
    snd_tone(0x64);
else
    snd_tone(0xc8);
```

```asm
01c9  6a64          push 0x64
01cb  eb03          jmp 0x1d0
01cd  68c800        push 0xc8
01d0  9a81a20000    lcall 0, 0xa281
01d5  59            pop cx
```

Example: `explode` (`4d1e:015a`). So write **both complete statements**. This also
covers repeated `return 0;`: write it at each place, never `goto fail`. In
`lightning_step` (`480f:000c`) three branches end in the same statements, and
only the `return 0;` is shared.

Tell it apart from a ternary:

| Code | Source |
|---|---|
| `push K1; jmp; push K2;` then the shared rest | `if (c) f(K1); else f(K2);` |
| `mov ax, K1; jmp; mov ax, K2;` then one store, or a second `jmp` | `x = c ? K1 : K2;` or `return c ? K1 : K2;` |

A ternary example is `color = (k < nsel) ? g_color_disabled : g_color_panel;` in `plasma_fire`:

```asm
028a  3bfe          cmp di, si
028c  7d05          jge 0x293
028e  a124ef        mov ax, [0xef24]
0291  eb03          jmp 0x296
0293  a128ef        mov ax, [0xef28]
0296  8946ec        mov [bp - 0x14], ax
```

A second `jmp` in a row after a merged `return` can appear by itself, as at
`480f:0110`. Do not add code for it.

### 7. Reload or reuse: was the assignment inside the condition?

**Confirmed.** Without optimization a new statement reloads from memory. Reuse of
`ax` means that it was one expression.

| Code after storing the result | Source |
|---|---|
| `mov [x], ax; or ax, ax` | `if ((x = f()) != 0)` |
| `mov [p], dx; mov [p-2], ax; or ax, dx` | `if ((p = f()) != 0)`, far pointer |
| `mov [x], ax; cmp [x], K` | `x = f(); if (x < K)` |
| the same reload, but in the middle of an `&&` chain or a loop test | `(x = f(), x) < K` |
| `inc [g]; mov ax, [g]; cmp ax, K` | `if (++g >= K)` |
| `inc [g]; cmp [g], K` | `g++; if (g >= K)` (History) |
| `dec [n]; mov ax, [n]; cmp ax, 0xffff` | `if (--n == -1)` |

```c
if (++g_wave_idx >= 0xf)
```

```asm
01e3  ff0644d5      inc [0xd544]
01e7  a144d5        mov ax, [0xd544]
01ea  3d0f00        cmp ax, 0xf
01ed  7c06          jl 0x1f5
```

Examples: `config_get_value` (`246a:00d4`) for the far pointer, `old_shot_step`
(`1d84:02a4`) for the comma form, `target_nth_tank` (`1a69:02b1`) for `--n`. The
choice differs from line to line in the same function, so read each one.

### 8. Compound assignment

**Confirmed**, and the same for every kind of variable:

| Code | Source |
|---|---|
| One instruction on memory: `sub es:[bx+0x32], 2` | `p->angle -= 2;` |
| Load, change, load the pointer **again**, store | `*px = *px - g_rest;` |
| `inc` or `dec` on memory | `x++;` or `x--;` |
| Integer division: the divisor is loaded before the dividend | `v /= 100;` rather than `v = v / 100;` (History, from `status_draw_power_bar`, `4249:0662`) |
| Floating point: `fld B; fdivr A; fstp A` | `A /= B;` |
| Floating point: `fld A; fdiv B; fstp A` | `A = A / B;` |

```asm
00e6  c45e06        les bx, ptr [bp + 6]
00e9  26836f3202    sub es:[bx + 0x32], 2
```

Examples: `ai_solve_shot` for the pointer, `drop_dirt` (`2a1e:0107`) for a global,
`joystick_to_step` (`31dd:0005`) for the explicit form.

The same reversal shows `A -= B` (`fld B; fsubr A`) in `roller_step`
(`3fbd:027b`), and `A /= B` in `auto_defense_price` (`1dbc:0105`):

```asm
0170  cd39069051    fld qword ptr [0x5190]
0175  cd387ef8      fdivr qword ptr [bp - 8]
0179  cd395ef8      fstp qword ptr [bp - 8]
```

### 9. Operand order is source order

**Confirmed.**

- `a + b` loads `a` first. `win->y + item->y` and `item->y + win->y` differ.
  Example: `toggle_parachute` (`27a8:11d5`), where X puts the item first and Y puts
  the window first.
- `x + x` is `mov ax, [x]; add ax, [x]`. `2 * x` is `add ax, ax` (History, from
  `walk_line`, `271b:0733`). An array index times two is always `add ax, ax`.
- `g_field_left <= x` compares `[left]` with `x`. `x >= g_field_left` compares `x`
  with `[left]`. Both orders occur in `old_shot_step`:

```asm
0336  393642ef      cmp [0xef42], si
033a  7f35          jg 0x371
033c  3b363cef      cmp si, [0xef3c]
0340  7f2f          jg 0x371
```

  That is `g_field_left <= x && x <= g_field_right`.
- If one side is a longer expression and the other is a register, BC4 may swap them
  (`panel_guidance_enabled`).
- `*(base + dx + dy * stride)` adds step by step. `base[dx + dy * stride]` computes
  the whole index first (History, from `plasma_draw_pixel`, `3770:02fd`).
- Arguments are pushed from last to first. Count the pushes and `add sp, N`. A
  caller may pass an argument that the callee ignores. One word is removed with
  `pop cx`.

**Call arguments are pushed last to first.** The first value pushed is the last
argument. If two arguments seem to be evaluated "in the wrong order", they are
swapped in the draft. Confirmed in `poolshark_aim` (`415d:000c`):
`atan2(dy, aimx)`, not `atan2(aimx, dy)`, 108 -> 0 diffs.

### 10. Types seen in the code

**Confirmed.**

| Code | Type or source |
|---|---|
| `jl jle jg jge` | signed |
| `jb jbe ja jae` | unsigned, for example a result of `g_get_pixel` where it is declared `unsigned`. Some modules declare it `int`. Check each function. |
| `cdq; sub ax, dx; sar ax, 1` | signed `/ 2` |
| `sar ax, 1` alone | `>> 1` |
| `mov bx, 8; cdq; idiv bx` | signed `/ 8` |
| `add ax, 0xff9c` | `- 100` inside an expression |
| `mov al, [p]; cwde; cmp ax, K` | a signed `char` promoted to `int`. If the draft compares the byte directly, write `(int)*p`. |
| `cmp byte ptr [p], 0` | `*p == 0` without a cast |
| `cdq; xor ax, dx; sub ax, dx` | `abs(x)` |
| `imul bx, bx, 0x34` | the size of the struct |
| `push ds; push offset` | a near array: `char g_x[]` |
| `push [hi]; push [lo]` | a far pointer variable: `char far *g_x` |
| `lcall [g]` | a call through a function pointer: `(*g)(...)` |
| Compare `dx` with the high word, then `ax` with the low word | two far pointers with `==` or `!=` |
| `xor ax, ax` with two stores | `a = b = 0;`, where `b` is stored first |
| Two stores of an immediate `0` | `a = 0; b = 0;`, or one far pointer set to 0 (high word first) |

### 11. Floating point

**Confirmed** unless marked.

- **Literal or global?** Dump the data at the constant's address. Constants packed
  together in first-use order, with a repeated value stored once, are the module's
  literal pool, so write literals. An `extern float` also gives a `dword`, but BC4
  loads it first and reverses the compare and divide. Confirmed in
  `old_simulate_shot` (`1d84:0007`): 154 -> 7 diffs from literals plus pattern 13,
  then 0 with a final `return;`.
- **Literals:** a positive constant that fits a `float` exactly is stored as
  `dword`, although the source literal is a `double`. `g_step_time * 50.0` gives
  `fmul dword`. Other values are `qword`: `0.1`, `0.001`, and also `-2.0` in
  `random_gauss` (`3bf9:0275`). So `dword` alone does **not** prove a `float`
  variable. Read the value in segment `5f38`.
- `0.0` is `fldz` and `1.0` is `fld1`.
- **Compare:** `A > B` loads `A`, then compares with `B`, then skips with `jbe`.
  With `0.0` or `1.0` the constant is loaded second and `fcompp` turns the jump
  around: `x > 1.0` skips with `jae`, `x < 0.0` skips with `jbe`.

```c
if ((double)size > dist) {
```

```asm
0317  cd3d          int 0x3d
0319  897efa        mov [bp - 6], di
031c  cd3b46fa      fild [bp - 6]
0320  cd385ef2      fcomp qword ptr [bp - 0xe]
0324  cd397efa      fnstsw [bp - 6]
0328  cd3d          int 0x3d
032a  8b46fa        mov ax, [bp - 6]
032d  9e            sahf
032e  764f          jbe 0x37f
```

- `1.0 - K` that is computed at run time means that `K` is a variable. BC4 folds two
  literals (History, from `update_market`, `34e0:035e`).
- `lcall 0, 0x14df` converts to an integer: `(int)` or `(long)`, or a plain
  assignment.
- `int 0x3d` is a wait instruction. The line numbers often place it at the start of
  the next statement. `int 0x3c` marks a floating point operand with a segment
  prefix.
- `sub sp, 8; fstp [..]` passes a `double` argument.

### 12. A condition turned into 0 or 1

**Confirmed.** `mov ax, 1; jmp; xor ax, ax` followed by a store or by the exit is a
stored or returned condition: `x = (a && b);` or `return a == 0;`.

If `or ax, ax; je` follows instead, the source tests a value it has just built. Write
`(a && b) != 0`:

```c
if (&g_players[color / 8] == g_current_player || (color >= 0x50 && color <= 0x68) != 0)
```

```asm
033e  837efe50      cmp [bp - 2], 0x50
0342  7c0b          jl 0x34f
0344  837efe68      cmp [bp - 2], 0x68
0348  7f05          jg 0x34f
034a  b80100        mov ax, 1
034d  eb02          jmp 0x351
034f  33c0          xor ax, ax
0351  0bc0          or ax, ax
0353  7402          je 0x357
0355  eb2a          jmp 0x381
```

Examples: `plasma_draw_pixel`, `draw_wind_pixel` (`323a:0004`), `line_of_fire_step`
(`420d:0004`). A plain `if (a && b)` jumps directly, so use `!= 0` only where the
code shows it.

### 13. `if`/`else` chains and returning branches

**Confirmed.**

- The `then` arm falls through and the `else` arm is jumped to. If your arms are
  swapped, invert the condition and swap them.
- After a branch that ends in `return`, an extra `jmp` past the following code means
  that the following code is in an `else`. No extra `jmp` means that it is not.

```c
    return 0;
} else {
```

```asm
0398  e94c01        jmp 0x4e7
039b  e98f00        jmp 0x42d
```

Example: `roller_step` (`3fbd:027b`) needs the `else`. `lightning_step` must not have
it. That
one word accounted for most of 355 differing bytes in the first and about 95 in the
second (History).

### 14. `switch`

**Confirmed.**

| Code | Source |
|---|---|
| Value in `ax`, a few `cmp ax, K; je`, then `jmp` default | `switch` with few cases |
| `cmp bx, N; ja; add bx, bx; jmp cs:[bx+T]` | `switch` with values close together |
| `mov cx, N; mov bx, T;` and a `loop` over a value table | `switch` with values far apart |

- **Case bodies are in source order. Compares and tables are sorted by value.** Order
  the cases by body address. Example: `plasma_fire` (`3770:0009`).
- Without `break` on the last case there is no `eb 00` after the bodies. Example:
  `flash_player_colour` (`4249:0255`).

### 15. A pointer copied to a second slot before use

**Confirmed** for a call argument, in `choose_target_dialog` (`1a69:0002`):

```c
scr = win;
tk_fill(scr, 0, 0, g_screen_right, g_screen_bottom);
```

```asm
007f  8b56fe        mov dx, [bp - 2]
0082  8b46fc        mov ax, [bp - 4]
0085  8956f0        mov [bp - 0x10], dx
0088  8946ee        mov [bp - 0x12], ax
```

A far pointer that is loaded and stored again unchanged is a second pointer variable.
The compiler did not invent it.

### 16. A far address pushed as two immediates is a name, not a value

When a call pushes a fixed `seg:off` pair as two immediates, e.g.

```asm
0a23  68193f        push 0x3f19       ; segment
0a26  68d017        push 0x17d0       ; offset   -> the far ADDRESS 3f19:17d0
```

the argument is the **address** of a function or object (a toolkit default,
sentinel, or callback), so declare it `extern void name();` and pass it by name
(`tk_add_label(win, x, y, str, tk_default)`). Both words are fixups, so `cmpfn`
masks them; you only have to produce the two-word push.

Declaring it `extern int name;` instead makes the compiler push the *value*
`push word[name]` -- one word, not two. That is 2 bytes short at every use and
cascades through the rest of the function. Confirmed in `tank_control_panel`
(`27a8:0930`): `tk_default` (`3f19:17d0`), used in several `tk_add_*` calls, took
the whole body from 724 diffs to 2 once it was a function, not an int.

### 17. Two branches that merge into common code

A `jcc` to an `else` whose true-arm `jmp` lands *inside* the else block means the
two arms **merge**: only the differing head of each arm is in the `if`/`else`,
and the shared tail runs for both paths. Do not duplicate the tail into both arms.

```asm
0a21  je   0xa72          ; else
...   (true arm: name + status labels)
0a6f  e9 af00  jmp 0xb21  ; jumps INTO the else block, not past it
0a72: (else arm: first widgets, falls through to 0xb21)
0b21: (common tail: both panels run this)
```

```c
if (g_panel_mode != 0) {        /* true-arm head only */
    label1 = tk_add_label(...);
    label2 = tk_add_label(...);
} else {                        /* else-arm head only  */
    g_wid_x40 = tk_add_label(...);
    ...battery widgets...
}
/* common tail, unindented -- both panels */
sprintf(...); tk_add_button(...parachute...); ...
```

Confirmed in `tank_control_panel`. The tell is the true-arm `jmp` target being an
address *below* the end of the else block.

### 18. `je body; jmp skip; body:` around `assert_failed` is `assert()`

The macro has an empty true arm. Write `if (x) ; else assert_failed(file, 360L);`.
`if (x == 0) assert_failed(..)` gives a single `jne` and is 2 bytes short.
Confirmed in `control_panel_draw_shields` (`27a8:0eb7`), 473 -> 11 diffs.

### 19. C++ modules

Confirmed in `choose_target`, `moron_buy`, `update_window_draw`,
`dirt_charge_hit`, `shooter_aim`. Build with `-vi` (inline functions are
expanded although `-v` is on), ANSI parameter lists, file name `.cpp`.

- **Class objects**: `src/bigint.h` declares `arbint`. Temporaries, destructor
  calls and the exception table then come out by themselves.
  `player_get_cash(p) > g_weapons[i].price` converts the `long` implicitly;
  writing `arbint(price)` gives other code.
- **Member or friend**: `push ss` for an argument *before* the argument is
  computed means a function taking `const arbint &`. A member call pushes
  `this` afterwards.
- **Inline functions leave a parameter slot.** `abs(x)` in C++ is an inline
  function in stdlib.h: the value is stored in a slot and read back before
  `cdq; xor; sub`. In C it is a macro without a slot. The 0/1 value of
  [12](#12-a-condition-turned-into-0-or-1) is often an inline predicate:
  `inline int is_dirt(int c) { return c >= 0x50 && c <= 0x68; }`.
- **A variable declared inside the block** (`int d = abs(...);`) may get `cx` or
  `si`, while the same variable at the top of the function gets a stack slot.
  All slots of the function level, including hidden temporaries and inline
  parameters, come before the slots of inner blocks.
- **Consecutive floating-point statements** have no `fwait` between them, so
  `fstp a; fld a; fstp b; fwait` is `a = x; b = a;`. The chained form
  `b = a = x` gives `fst a; fstp b`.
- **Inline function called with a plain variable**: `c = get(x, y); if (is_dirt(c))`
  tests `c` itself (a register is possible); `is_dirt(get(x, y))` makes a
  parameter slot on the stack. Example: `tunnel_pick_dir` (251b:03f1).
- **Hidden FP temporary before `double dist`**: declare `dist` in the inner
  block; function-level locals would come first. Examples: `sandhog_explode`,
  `funky_side_blast`.
- **FP load order**: `double_var * 10.0` loads the variable and then multiplies
  by the float constant; `double_var * float_var` loads the float first. An
  "extern float" with one use is usually a literal. Example: `tunnel_step`.
- **Inline functions that need a temporary object** are compiled out of line.
  Each module that uses one gets the exception table at the end of its own code,
  while the linker keeps one copy of the body elsewhere. Example: the table after
  `team_add_score` belongs to `operator+=` at 2089:090a (`src/bigint.h`).
- With `-a`, structs of odd size are padded. Records with an odd stride are
  `char` arrays (`draw_item_icon`, 125 bytes).

### 20. Shapes found in the module rebuilds of December 2026

- **`push ds` or `push ss` before the address is computed**: the parameter of the
  callee has another pointer type than the argument, usually `const T *` or
  `const char *`. Without `const` the segment is pushed after the computation.
  A ternary of two literals then loads only the offsets. Examples:
  `sort_players_by_rank` (`player_compare_rank(const Player *, const Player *)`),
  `show_rankings` (`dialog_add_label(.., const char *text, ..)`).
- **`jmp $+2` at each nesting level** after the innermost `if`: `else ;` arms, or
  plain `if`s in an inline function. Examples: `napalm_hit`, `draw_parachute`.
- **Two jumps to the same exit in a row** after `if (..) {.. return x;}`: two
  `return` statements, not `else`. Examples: `lazy_boy_step`, `reassign_player_button`.
- **`if (..) {..; return;}`** and then the code, instead of `if`/`else`, when both
  parts jump to the exit separately. Examples: `LandGenerator::paint`, `player_damage`.
- **Several tests that each jump to the end** with their own `jmp`: separate
  `if (..) break;` statements; one shared `jmp`: `if (a || b || c)`.
  Examples: `final_draw_background`, `teams_grid_click`.
- **Loop test that loads a pointer first**: `while ((p = list[i], p->alive) == 0)`.
  Only this form tests the field directly and goes back with one jump.
  Example: `sequential_round_loop`.
- **Repeated blocks** (`landed = 1; done++; continue;`) are written out each time;
  BC4 merges them, and the extra uses decide which variable gets the register.
  Example: `fall_step`.
- **Declaration order decides between registers** when two variables have about the
  same number of uses. Moving `int i, widest;` in front of the other locals puts
  the second one into `di`. Examples: `player_setup_run`, `player_setup_after_action`,
  `place_tanks`, `speaker_buzz`.
- **One register, two uses with separate lifetimes**: one variable used twice.
  Examples: `change_wind`, `show_rankings` (`n` is the winner, the rank and then the
  number of a button).
- **Condition with temporaries**: `return a() < b ? x : y;` selects before the
  destructors run. If the 0/1 value is pushed over them, write
  `if (a() < b) return x; return y;`. Example: `player_type_name`.
- **Class compared with a number**: write `t->cash < 0`, not `t->cash < arbint(0)`;
  the conversion pushes other registers. Example: `team_compare_rank`.
- **`fwait` between `fstp x` and `fld x`**: the statement before was an `if`/`else`
  that assigns in both arms, not a ternary. Example: `solve_power`.
- **FP branches that are not merged** in an `if`/`else`: a `goto` over the end of the
  other arm (`pointer_track`); a plain `if`/`else` merges them (`pointer_update`).
- **`x *= 2` and `x <<= 1`** differ: the first loads and multiplies (`imul`), the
  second gives `shl` or `add reg,reg`. Examples: `setup_round_environment`,
  `set_dirt_color_mask`.
- **Array filled from global variables, or global class objects** in C++: a static
  constructor (and destructor) at the end of the module. Examples:
  `init_pointer_colors`, `init_setup_type_names`, `construct_globals`.
- **A real far call (`9a`) to a function that lies in the same Ghidra segment**: the
  segment holds two modules. Example: `popcorn_hit` behind player.cpp.

- **Comparing a char with a number in C++:** `*p != 99` widens a plain `char` to `int`
  (`mov al,[bx]; cbw; cmp ax,63`), even with a cast or a `const char`. The byte compare
  `cmp byte [bx],63` needs `signed char *p` (or unsigned). C does it for all three.
  Example: `tank_pixel_list`.
- **`new`/`delete` in a module that looks like C** means that it was C++: the call goes to
  0:1e97 (`new[]`), 0:1c5a (`new`), 0:164f (`delete[]`) or 0:1639 (`delete`), not to
  `malloc` 0:3340 or `free` 0:3236. The bytes are the same, only the address check shows it.
  Examples: `flame.cpp`, `strutil.cpp`, `crumble_pixels` (`delete[]`).
- **A table that seems to start one record early** is `t[n - 1]`: the compiler folds the
  constant into the address. Examples: `g_ai_types[type - 1]`, `g_shield_widoff[count + i + 1]`.

## Differences that are not source errors

| What you see | Reason |
|---|---|
| `9a` in the OBJ, `90` in the EXE | Call to a function later in the same module. The linker rewrites it. One byte per call. |
| Two bytes after `0e e8` | Call to an **earlier** function in the module, when the functions between them are missing. Correct once the module is complete. |
| One extra `00` before a jump table | The module was compiled without `-a` (word alignment). The original used it; it is not a linker effect. |
| Data between two functions, starting `b6 04 a8 0a` | The C++ exception table of the **following** function, which loads its address (`mov bx, table; call 1000:2d25`). |
| Everything after some point differs | One earlier instruction has another length. Fix only that. |

`cmpfn.py` ignores addresses. A match therefore does not prove that a global's name
or address is right, and choosing the wrong function in a masked call is not detected.
`tools/rebuild.py check` does detect both (`ADR` lines).

## Parked functions worth another try

None at the moment: `tosser_after_shot`, `old_simulate_shot` and `poolshark_aim`
were the last entries, and all three were source errors. Add a row with columns
"Function", "What the code shows" and "Try" when a function is parked. Do not write
"disproven" or "not source-reachable" for a shape that was not compiled.

## Older notes that this file corrects

- "Through a pointer, `*p -= x` reloads" (in the note on global compound assignment):
  the reverse is true. See pattern 8.
- "`return call();` is needed for one exit jump": only without `-v`. See pattern 2.
- "`-v` stops tail merging": only across statements. See pattern 6.
- "A `dword` constant is a `float` global": it can be a plain literal. See pattern 11.
- "`register` declaration order sets `si` and `di`": two matched functions disagree. See
  pattern 5.

- **A nested inline call loads its argument in words.** `b[x][y >> 3] & bit(y & 7)`, with
  `inline int bit(int n) { return 1 << n; }`, gives `mov cx,[y]; mov dx,7; and cl,dl`. The direct
  `1 << (y & 7)` gives `mov cl,[y]; and cl,7`. The nested call also gives the outer inline
  function its parameter slots, and `or ax,ax` instead of `test`. Example: `draw_sky_pixel`.
- **`if (e == 2) ; else switch ...`** (or `goto` to the end) gives `jmp end` where a `return` in
  the last block gives `pop bp; retf`. Example: `hostile_sky_event`.
- **`again: ...; if (a != 0 && b == 5) goto again;`** gives `je out; jne out; jmp again`;
  a `do ... while` gives `je out; je again`. Example: `setup_sky`.
- **An array of 3-byte colours is `unsigned char t[][3]`.** With `-a` a struct of three chars is
  4 bytes. Example: `set_shadow_color`.
- **`a[n-1][1] + ...` as `mov ax,a; add ax,2; add bx,ax; mov ax,[bx]`** is a two-dimensional
  `int a[][2]`, not an array of structs `{x, y}` (always `mov ax,[bx+disp]`). A 2D array can give
  both forms in one function. Example: `shop_create_dialog`.
- **Order of the temporaries' destructors:** `f(p) * 10 / m` and `(f(p) * 10) / m` destroy them in
  a different order. Try parentheses when only the slots of the destructor calls differ.
  Example: `shop_draw_interest_bar`.
- **`default: break;` as the last case** gives `jmp end` at the default, while the breaks of the
  other cases go past it. Example: `widget_draw`.
- **Where a block variable is declared decides its place.** Declared for the whole loop body and
  live across a call it stays on the stack; declared inside the inner `if` it goes to `dx`, and in
  a function that uses `si` as scratch (`les si`) it can still get `si`. Declare it in the smallest
  block that needs it. Examples: `slider_drag`, `computer_turn` (`d`), `ScannedMountain::draw` (`j`),
  `bigint_divmod` (`int i` per loop leaves `di` to `ny`).
- **Two equally used locals:** the one declared first gets the register. Examples: `dialog_run`
  (`int code, more;`), `tank_say` (`int x, width, y;`), `save_config` (`int width, x;`).
- **`if (button == i)`** gives `cmp [mem],si`; `if (i == button)` gives `cmp si,[mem]`.
  Example: `dialog_dim_others`.
- **`if (++n > limit)`** loads `n` through `ax`; `n++; if (n > limit)` gives `cmp di,[mem]`.
  Examples: `cycle_shield`, `cycle_guidance`.
- **Unpadded jump tables:** the module was compiled without `-a` (write `-a-` in the build line).
  Example: `dialog.cpp`.
- **Calling a function pointer in a table with a constant in the index:** `t[n - 1].fn(p)` folds
  the constant (`call far [bx+disp]`); `(*t[n - 1].fn)(p)` computes the address in `ax` first.
  Without the constant both are the same. Example: `computer_turn`.
- **Inline functions with value parameters explain rows of repeated code.** `load_config` is
  `config_int(name, default)` plus `limit(value, low, high)` per setting: literal arguments take no
  slot, variables do. `limit` changes only its own parameter, which is an original bug.
- **`(sum >> 16) ? 1 : 0`** gives `mov dx,[hi]; or dx,0`; masking with `0xffff0000L` also tests the
  low word. Example: `operator+`.
- **`x *= 0x10000L`** calls the long multiply; `x = x * 0x10000L` becomes a move of words.
  Example: `bigint_divmod`.
- **Operand order of a long multiply:** `(unsigned long)a * b` loads `a` into `bx`. When only
  the two loads are swapped, swap the factors. Example: `bigint_divmod`.
- **`X x(f());`** keeps the temporary until the end of the function and copies it with the copy
  constructor; `X x = f();` builds `x` directly. Example: `operator*`.
- **`mov al,1; jmp; mov al,0; or al,al`** is an inline function that returns `char`, written
  `cond ? '\1' : '\0'`; with `return cond != 0;` the value goes through `ax`. Example: `is_negative`.
- **Two functions with exception tables that differ in one length byte:** look at the type
  information behind the module. It holds the original class name (`arbint`, `CommentGenerator`).
- **Order of the data in one file:** initialised variables come first, in the order of
  definition; then all string and floating-point literals, in the order of the functions. A
  variable behind literals belongs to another file. Example: `g_wave_count` (`sineland.cpp`).
- **`for (t = f(a); t; t = f(b))`** puts the literals of the third part before those of the loop
  body; with `while` and the call at the end of the body they come after them. The code is the same.
  Example: `debug_parse_categories`.
- **A constant has several spellings:** the last bytes of a `double` show how many digits the
  source had. Examples: `45 * 0.017453293` (`tankicon.cpp`), `57.29577951` (`lineoff.cpp`).
