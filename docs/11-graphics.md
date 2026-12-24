# Graphics, sky, text and pointer

Read from the machine code. Points marked **[live]** were seen in the running game.

All drawing goes through a small table of driver functions, so the game code is the same in every video mode. All modes have 256 colours. The game reads the screen back all the time: the colour number of a pixel tells it whether it is a tank, dirt or air.

## Video modes

The table is at `5f38:6b66`, 9 records of 0x44 bytes. `init_graphics` (`4ea1:0003`) copies the functions of the chosen record to `5f38:eef4`–`ef1e` and switches the mode.

| No. | Name | Pixel aspect | Fastgraph mode |
|---|---|---|---|
| 0, 1 | 320x200, 320x240 | 1.0 | 19, 22 |
| 2, 3 | 320x400, 320x480 | 0.5 | 21, 23 |
| 4 | 360x480 (default) | 0.55 | none, own driver |
| 5, 6 | 640x400, 640x480 | 1.0 | 24, 25 (SVGA) |
| 7, 8 | 800x600, 1024x768 | 1.0 | 26, 27 (SVGA) |

- "Fastgraph V4.02" is a text in the program. Fastgraph is a graphics library that was sold separately. Which mode number stands for which resolution is inferred from the names in the table.
- A mode name on the command line (`scorch 320x200`) overrides `GRAPHICS_MODE`.
- Mode numbers of 24 and above need SVGA setup first. If that fails, the program prints an error and ends.
- Fastgraph modes have width and height 0 in the table. They are filled in after the mode switch.
- `exit_graphics` (`4ea1:0198`) returns to text mode 3.

### Pixel layout in 360x480

The own driver is in segment `4d6e`. It sets BIOS mode 13h, turns off chained memory and writes 17 display timing values from `5f38:6840`.

| | |
|---|---|
| Address of a pixel | `A000:(y * 90 + x / 4)` |
| Plane | `x & 3`, chosen through port 3C4h for writing and 3CEh for reading |
| Buffer of a saved rectangle | width, height (words), then the pixels column by column |

### Pixel shape

The pixel aspect is height divided by width. `set_pixel_aspect` (`4dcc:0019`) turns it into a 16-bit factor. Below 1 it shrinks circles sideways (`ef34`), above 1 it shrinks them downwards (`ef36`). Barrels, blasts, shields, distances and the pointer use it.

The game treats 320x200 and 640x400 as square, although real monitors show their pixels about 1.2 times as high as wide. Circles look slightly tall there.

## Driver function table

| Address | Function | Arguments |
|---|---|---|
| `eef4` | put pixel | x, y, colour |
| `eef8` | get pixel | x, y |
| `eefc` | write palette buffer to the screen | first colour, count |
| `ef00` | read palette into the buffer | first colour, count |
| `ef04` | rotate the buffer by one colour and write it | first colour, count |
| `ef08` | set one buffer entry | index, red, green, blue |
| `ef0c` | horizontal line | x1, x2, y, colour |
| `ef10` | vertical line | x, y1, y2, colour |
| `ef14` | filled rectangle | x1, y1, x2, y2, colour |
| `ef18` | save rectangle | x1, y1, x2, y2, buffer |
| `ef1c` | restore rectangle | x, y, buffer |

- The palette buffer is at `5f38:6862`. Entry 0 belongs to the *first colour* of the call, not to colour 0.
- Colour values run from 0 to 63.
- The three palette functions that touch the screen wait for the vertical retrace. The fire and shop animations use `ef04`.
- `set_vga_color` (`556b:0005`) changes a single colour through the BIOS instead.

Windows and message boxes save the screen behind them with `save_screen_area` (`4ed0:000d`). If the area is over 64 KB or memory is short, it goes to a temporary file.

## Palette

| Colours | Hex | Use |
|---|---|---|
| 0–79 | 00–4F | 10 players, 8 colours each (see below) |
| 80 | 50 | flat dirt |
| 81–85 | 51–55 | burnt dirt, darker shades of the dirt colour |
| 87 | 57 | wind display where it covers dirt |
| 88–103 | 58–67 | dirt of scanned mountains, 16 colours from the `.mtn` file |
| 110–119 | 6E–77 | shot traces, one per player |
| 120–149 | 78–95 | sky; 120 is also plain "air" |
| 150 | 96 | outer frame line |
| 151 | 97 | panel background, grey 45 |
| 152 | 98 | text, black |
| 153 | 99 | disabled text, grey 30 |
| 154 | 9A | wind display on the sky |
| 155, 156 | 9B, 9C | left edge (white) and bottom edge (grey 15) of raised boxes |
| 157 | 9D | inner frame line; its colour shows the wall type |
| 158, 159 | 9E, 9F | right edge (grey 5) and top edge (grey 55) of raised boxes |
| 161 | A1 | hotkey letters, cyan |
| 162 | A2 | text cursor in input fields |
| 163, 164 | A3, A4 | current player's colour in the status line and player menus |
| 170–199 | AA–C7 | flames, shop animation and other temporary effects |
| 200–239 | C8–EF | explosions |
| 220 | DC | also the meteor |
| 254, 255 | FE, FF | short effects: lightning, tank outline |

The code compares colour numbers directly:

| Test | Meaning |
|---|---|
| below 80 | tank; player = colour / 8 |
| 80 to 104 | dirt |
| 105 and above | air |
| 170 and above | leftovers of an effect, to be replaced by sky |

### The 8 colours of a player

| Offset | Use |
|---|---|
| 0–3 | body; 0 always keeps the full colour, 1–3 darken with damage |
| 4 | barrel |
| 5, 6 | shield (its brightness shows the energy), parachute |
| 7 | treads, grey 30 |

## Tanks

`g_tank_shapes` (`5f38:673e`) has 6 records of 0x12 bytes: pointer to the pixels, pointer to a name, barrel length, turret position (x, y), half width, height. The pixels are triples of signed bytes: x, y, colour offset. The byte 63h (`c`) ends the list.

| Tank type | 0 | 1 | 2 | 3 | 4 | 5 |
|---|---|---|---|---|---|---|
| Pixels | 35 | 24 | 31 | 34 | 36 | 17 |
| Barrel length | 7 | 8 | 8 | 5 | 6 | 6 |
| Treads (colour 7) | no | no | yes | yes | yes | yes |

Types 0 and 1 are the ones that cannot drive. Shapes are mirrored when the tank faces left. Tanks have the same size in pixels in every mode.

The body is drawn over everything. A barrel is drawn over air and dirt, but not over tanks. Parachutes and shields are drawn over air only. Barrels, parachutes and shields erase only pixels that still have their own colour. An erased barrel leaves sky, so it cuts through dirt.

Mag Deflector is drawn as two short arcs above the tank, Heavy Shield and Super Mag as two rings, the others as one.

## Sky

`setup_sky` (`42c2:00ff`) runs at the start of each round. It sets colours 120–149, a colour for each row, and for some skies one bit per pixel (`g_sky_bitmap`). After that `draw_sky_pixel` (`42c2:1519`) can restore the sky at any point. So the game never needs a copy of the background.

| Value | Name | Look |
|---|---|---|
| 0 | Plain | one dark blue |
| 1 | Shaded | light blue at the bottom to deep blue at the top |
| 2 | Stars | one pixel in 30 may be a star; dimmer and fewer towards the ground |
| 3 | Storm | overlapping cloud discs along the top edge, radius 30 to 49 |
| 4 | Sunset | yellow, red and blue bands; a sun disc one third of the screen width in radius |
| 5 | Cavern | the dirt colour, darkest halfway up; dirt also hangs from above |
| 6 | Black | everything is black except during explosions |
| 7 | Random | one of 0 to 5, chosen each round |

- Random never picks Black. With a scanned mountain it does not pick Cavern either.
- If you choose Cavern yourself, the land is always random, never a scanned mountain.
- If memory for the sky runs out, Storm and Sunset fall back to Plain.

### Black sky

While it is dark, colours 0–104 and 110–149 are set to black. The real colours are kept in a second palette at `5f38:dd5e`. `black_sky_show(1)` brings them back when a shot goes off, `black_sky_show(0)` darkens the scene again. The flash shows a red sky, and scanned mountains at half brightness.

### Hostile skies

`hostile_sky_event` (`42c2:1789`) runs after each turn, or after each round of shots in synchronous mode.

| Sky | Chance | Event |
|---|---|---|
| Stars | 1/4 | a meteor on a curved path. A tank it hits gets the direct hit of a Baby Nuke; flat dirt is thrown up within 10 pixels |
| Storm | 1/4 | lightning |
| Storm | 3/8 | thunder: the clouds flicker 2 to 5 times, no damage |

Lightning (`480f:0390`) is made of random straight pieces that can branch. Each piece that hits a tank does 10 damage. Where it hits dirt, it leaves a burnt pixel. `HOSTILE_ENVIRONMENT` off removes the damage of lightning, but not of meteors, see [Bugs](15-bugs.md).

## Text

- The font is built in: 161 characters in the old DOS character set, including accented letters. Each is 12 pixels high and usually 5 wide, with one pixel between letters.
- A glyph is a width byte followed by width × 12 bytes. The pointers are at `5f38:f35a`.
- `draw_text` (`5589:0684`) works like `printf`. It stops 10 pixels before the right edge.
- `draw_big_text` doubles the size and rounds off diagonals. `draw_title_text` draws it 5 times, shifted by one pixel each time, from black to white.

| Character | Effect |
|---|---|
| `~` | the next letter is the hotkey, shown in cyan (only in black text while hotkeys are on) |
| `@` | the next character is drawn as a small key |

## Pointer

The arrow has 28 pixels in 6 greys. The game draws it itself, and keeps the 28 pixels under it. `pointer_show` and `pointer_hide` count up and down, so nested calls work.

| Device | How it works |
|---|---|
| Mouse | asks the driver for the movement since the last call (int 33h, function 0Bh), times `MOUSE_RATE`. Sideways movement is also multiplied by the pixel aspect |
| Joystick | compared with the rest position at program start. More than 8 units away moves the pointer 5 steps per update, whatever the distance |

If `POINTER` is `mouse` and the driver reports a PS/2 mouse, the program turns `BIOS_KEYBOARD` on by itself (`33a1:03aa`). The manual does not mention this.

## Keyboard reading

The game has its own keyboard interrupt handler (`31e6:012e`), unless `BIOS_KEYBOARD` is on. It has three modes (`5f38:5030`):

0 keeps only the last key, 1 is a queue of 128 keys for menus and typing, 2 is a table of all held keys for simultaneous play, where each key belongs to one player.

Every key first passes a filter that opens the system menu (`33a1:1241`).
