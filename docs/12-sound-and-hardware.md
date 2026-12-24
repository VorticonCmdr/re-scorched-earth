# Sound, hardware access and libraries

Read from the machine code. Points marked **[live]** were seen in the running game.

This part covers sound, memory, the timer and the other hardware the game touches. It also explains the last code segments of the program. None of the 82 functions there were written for the game. They are libraries.

## The library segments

| Segments | What it is | How it was identified |
|---|---|---|
| `565f`, `5660`, `57ad` to `5b70` | **Fastgraph 4.02**, a commercial graphics library | The text "Fastgraph V4.02" at `5f38:99b8` |
| `5ba0`, `5bfc` | Borland's floating-point emulator (`EMU.LIB`) | Long identical stretches of code |
| `5e73` | Borland's C++ `string` class (`CL.LIB`) | Same functions in the same order, and identical data |

The names of the Fastgraph functions were given by what they do. The library itself was not available for comparison.

### Fastgraph

Fastgraph handles the standard and Super VGA modes. The game has its own code for 360x480 (`4d6e:000c`).

| Address | Function | Use in the game |
|---|---|---|
| `5a21:0003` | `fg_svgainit` | Finds the graphics chip. Called only for 640x400 and higher |
| `5b70:000a` | `fg_testmode` | Checks if the mode works, then counts the extra pages (up to 15) |
| `59bb:0009` | `fg_setcolor` | Sets the drawing colour |
| `58d8:000d` | `fg_point` | Draws one pixel |
| `58fb:0001` | `fg_putimage` | Draws a stored picture |
| `5847:0002` | `fg_makepcx` | Saves the screen as a PCX file |
| `5834:0007`, `5838:000e` | joystick x and y | See "Joystick" |
| `583d:0005` | joystick start-up | See "Joystick" |

**Super VGA chips.** `fg_svgainit` tests for the known chips one after another and tries VESA last. Each chip has its own code for switching memory banks. A small function per chip reads the amount of video memory (`5a21:09ae` to `5a21:0b84`).

| Number | Chip | Number | Chip |
|---|---|---|---|
| 2, 3 | Ahead, two versions | 21 | S3 |
| 4, 5, 6 | ATI, three versions | 12, 13, 14 | Paradise / Western Digital |
| 7, 8, 9 | Chips and Technologies | 20 | Cirrus Logic 54xx |
| 10 | Genoa | 26 | probably Cirrus Logic 64xx |
| 15, 16 | Trident, old and new | 11, 23, 24 | Oak, three versions |
| 17, 18 | Tseng ET3000, ET4000 | 27 | probably Avance Logic |
| 19 | Video 7 | 22 | probably NCR |
| | | 1 | VESA |

The chip names are inferred from the ports and signatures each test uses. If nothing is found, the game prints "Unable to initialize svga graphics mode" and ends.

### Floating point

The compiler wrote each floating-point instruction as a software interrupt, 34h to 3Dh.

- **With a coprocessor:** the first time an instruction runs, `5ba0:04e0` replaces the interrupt in the program with the real instruction. From then on it runs at full speed.
- **Without one:** the code in `5bfc` does the calculation in software.

`SCORCH.DOC` says that `set 87=N` in DOS forces the slow way.

### The string class

Only Borland's own error handling uses it, for the text of memory errors. The game never calls it directly.

## Sound

The game uses only the PC speaker. There is no code for a sound card, and no music or recorded sound.

| Address | What it does |
|---|---|
| `5571:0007` `beep` | Tone, wait, speaker off. Does nothing if `SOUND` is off |
| Borland `_sound` | Starts a tone and returns at once. Ignores 18 Hz and below |
| `5571:0111` | The game's own version of `_sound`. Used only by one of the tank death effects, `352c:00c9` |
| `5571:0168` `speaker_off` | Silence |

A tone plays by itself until the game changes it or turns it off. Effects are made by changing the pitch while something is drawn, so a slow computer plays them more slowly.

### Settings

| Key | Address | Values |
|---|---|---|
| `SOUND` | `5f38:ef46` | 1 on, 0 off |
| `FLY_SOUND` | `5f38:5146` | 0 off, 1 by speed (`VEL`), 2 by height (`POS`) |

The flight sound does not check `SOUND` itself. Instead, leaving the main menu (`44ed:1870`) or the System Menu (`4891:01e8`) with sound off also turns the flight sound off. The flight setting is therefore lost.

### What you hear

| Event | Sound in Hz | Address |
|---|---|---|
| Not possible, wrong key | 200 | many places |
| Shot fired | 1000 to 10,000 in steps of 1500 | `2a4a:02f2` |
| Flight, by height | 1000 + 8 per pixel above the launch height, at least 50 | `2a4a:1349` |
| Flight, by speed | 1000 + 1.5 x the speed | `2a4a:0b1f` |
| Shot bounces | 1000 | `2a4a:0b1f` |
| Explosion | 100 and 200 in turn | `4d1e:015a`, `4d1e:03e3` |
| Plasma blast | 100 and 200 in turn | `3770:041d` |
| MIRV splits | 100 | `35d5:041b` |
| Riot weapons | 1000 x the radius in pixels, so soon too high to hear | `3f76:000d`, `3f76:03bd` |
| Earth Disrupter | random, 1000 to 10,900 | `262c:013e` |
| Flames | random, below 50 | `2d4f:014e` |
| Digger or Sandhog | 100 | `251b:000a` |
| Tank falls | 200 | `2975:048c` |
| Parachute opens | 2000 | `2975:048c` |
| Angle or power changes | 20 | `3a16:135d`, `3a16:0abe` |

## The timer

At the start, `4b59:0063` speeds up the PC's timer 200 times, from 18.2 to about 3,650 ticks per second (3,646 measured [live]). Its interrupt handler (`4b59:0000`) counts in `5f38:ee78` and passes every 201st tick to the old handler, so the DOS clock stays almost right. The normal rate is restored at exit.

| Used for | Ticks | Time |
|---|---|---|
| Measuring the machine speed (`2a4a:00c3`) | 20 | about 5 ms |
| Ignoring repeated input in the aiming screen (`38b5:0000`) | 15 or 30 | about 4 or 8 ms |

## Memory

- The game uses only normal DOS memory (the first 640 KB). It has no EMS or XMS calls.
- All large blocks come from Borland's `new`. The stack is 10 KB (`5f38:519a`).
- **If memory runs out** the program stops at once (`4ed0:0454` calls `abort`). For some extras this is switched off first, and the game carries on without them. One example is the sky: if its buffer does not fit, the plain sky is used (`42c2:00ff`).
- **Small Memory** (`LOWMEM`, `5f38:510a`) gives up one block, the texture for large nuclear blasts (`33a1:1061`). The texture is also not made in modes with fewer than 256 colours.

## Other hardware

| Device | How the game uses it |
|---|---|
| Keyboard | Own handler for interrupt 9 (`31e6:012e`) reads port 60h. With `BIOS_KEYBOARD` on, Borland's `kbhit` and `getch` are used |
| Mouse | Driver calls through interrupt 33h (`54e7`) |
| Joystick | Port 201h, first joystick only |
| Palette | BIOS (`556b:0005`) or ports 3C7h to 3C9h (`4d9b`) |

**Mouse and joystick choice.** Both are looked for at the start (`54e7:074d`). If the chosen one is missing but the other is there, the game switches to the other.

With a certain mouse type (driver function 24h returns 4) the game turns `BIOS_KEYBOARD` on by itself. By the usual numbering that is a PS/2 mouse.

**Joystick.** The position at the start counts as the centre. Only the direction matters: a move of more than 32 counts from the centre moves the pointer at a fixed speed (`31dd:0005`). 32 is the starting value of "Joystick Threshold".

## Waiting times

Borland's `delay` is far too short in this game: `delay(15)` lasted 0.3 to 0.5 ms [live], see [Bugs](15-bugs.md). All pauses written as milliseconds in the code are therefore much shorter than they look.

## Screenshots

F10 saves a screenshot while aiming (`38b5:058f`). The file is always `scorch.pcx`, and each new one replaces the last. `SCORCH.DOC` does not mention it. In 360x480 it should do nothing, because Fastgraph does not know that mode (inferred).
