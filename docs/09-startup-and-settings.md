# Start-up, settings and main menu

Read from the machine code. Points marked **[live]** were seen in the running game.

## Start-up sequence

`game_main` (`33a1:001d`) does this in order:

1. Reads the environment variable `ASGARD` (debug output, see below).
2. Speeds up the timer 200 times and prints name, version and copyright.
3. Reads the command line.
4. Looks for a joystick, then for a mouse (`54e7:074d`).
5. Reads the settings file (`22a5:0005`).
6. Seeds the random numbers with the time. Ctrl-Break now quits the game.
7. Counts the usable mountain files.
8. Switches to the graphics mode (`4ea1:0003`) and sets the fixed colours.
9. Asks the mouse driver for the mouse type. **A PS/2 mouse switches Bios Keyboard on**, whatever the settings say.
10. Installs its own keyboard interrupt, unless Bios Keyboard is on.
11. Opens the main menu (`44ed:1870`).

After Start the game shows "Initializing code... one moment.", prepares the weapons (`33a1:1061`) and asks for the players. A shop comes before round 1 only if Cash at Start is **above 3000**. The menu moves in steps of 5000, so this matters only for a hand-edited file. The manual says "non-zero".

`33a1:05ee` then plays the rounds. "New Game" leads back to the main menu, and a restored game skips the menu. After the last round the program ends.

On exit (`33a1:054a`) the game restores the timer, keyboard and screen, writes `SCORCH.MKT` if Free Market is on, prints a closing text and waits for a key.

## Command line

`SCORCH [mode] [mayhem] [nofloat] [settings file]`, in any order. Upper or lower case does not matter.

| Word | Effect | In the manual |
|---|---|---|
| `320x200` … `1024x768` | Uses this graphics mode instead of the one in the settings file | no |
| `mayhem` | Every player starts with 99 of every item that is available (`3a16:0320`) [live] | no |
| `nofloat` | Skips the floating-point half of the speed test (`2a4a:00c3`) and counts the pixel half twice | no |
| anything else | Name of the settings file, instead of `scorch.cfg` | yes |

- If there are several unknown words, the last one is the file name. A misspelt option is therefore taken as a file name, without a message.
- A mode from the command line also becomes the selected mode in the Hardware menu. Save Changes then writes it to the file.
- `mayhem` skips items that Arms Level or Useless Items have removed.

### Debug output

| `ASGARD` | Effect |
|---|---|
| not set, or any other text | none |
| `frondheim` | Messages go to a second, monochrome screen (memory at B000:0000) |
| `ragnarok` | Messages go to the file `scorch.dbg` |

The messages include the speed test and the physics step sizes. The names of the variable and its values are at `5f38:51aa`.

## Main menu

Built in `44ed:1870`. The letter in brackets is the hotkey. The right side shows a sample landscape: a scanned mountain if there are mountain files, otherwise a random one.

| Entry | Setting | Range | Step |
|---|---|---|---|
| (S)tart | | | |
| (P)layers | `MAXPLAYERS` | 2–10 | 1 |
| (R)ounds | `MAXROUNDS` | **5**–1000 | 5 |
| S(o)und... | submenu 0 | | |
| (H)ardware... | submenu 1 | | |
| (E)conomics... | submenu 2 | | |
| Ph(y)sics... | submenu 3 | | |
| (L)andscape... | submenu 4 | | |
| Play Op(t)ions... | submenu 5 | | |
| (W)eapons... | submenu 6 | | |
| Save (C)hanges | writes the file; only active after a change | | |

A number that passes its maximum continues at its minimum, and the other way round. All submenus are one function, `44ed:01af`. Changes count at once, but reach the file only through Save Changes.

The manual gives 1–1000 for Rounds. The menu cannot go below 5, but `MAXROUNDS=1` in the file works (*inferred*: the value is not checked on reading).

### Sound

| Entry | Setting | Values |
|---|---|---|
| (S)ound | `SOUND` | Off, On |
| (F)light Sounds | `FLY_SOUND` | Off, Vel, Pos |

With Sound off, leaving the main menu also turns Flight Sounds off.

### Hardware

| Entry | Setting | Values | Step |
|---|---|---|---|
| (G)raphics Mode | `GRAPHICS_MODE` | the 9 modes; used at the next start | |
| (B)ios Keyboard | `BIOS_KEYBOARD` | on/off | |
| (S)mall Memory | `LOWMEM` | on/off | |
| (P)ointer | `POINTER` | None, Mouse, Joystick; only devices found at start | |
| (M)ouse Rate | `MOUSE_RATE` | 0.1–5.0 | 0.5 |
| (F)iring Delay | `FIRE_DELAY` | 0–500 | 5 |
| Falling (D)elay | `FALLING_DELAY` | 0–1000 | 5 |

If the device in the file is missing, the game takes the other one if there is one.

### Economics

| Entry | Setting | Values | Step |
|---|---|---|---|
| (I)nterest Rate | `INTEREST_RATE` | 0–0.30 | 0.01 |
| (C)ash at Start | `INITIAL_CASH` | 0–1,000,000 | 5000 |
| Computers (B)uy | `COMPUTERS_BUY` | on/off | |
| (F)ree Market | `FREE_MARKET` | on/off | |
| (S)coring Mode | `SCORING` | Basic, Standard, Greedy | |

### Physics

| Entry | Setting | Values | Step |
|---|---|---|---|
| (A)ir Viscosity | `AIR_VISCOSITY` | 0–20 | 1 |
| (G)ravity | `GRAVITY` | 0.05–10 | 0.1 |
| (S)uspend Dirt | `SUSPEND_DIRT` | 0–100 | 5 |
| Tanks (F)all | `FALLING_TANKS` | on/off | |
| (B)orders Extend | `EDGES_EXTEND` | 0–10000 | 5 |
| (E)ffect of Walls | `ELASTIC` | None, Wrap-around, Padded, Rubber, Spring, Concrete, Random, Erratic | |

### Landscape

| Entry | Setting | Values | Step |
|---|---|---|---|
| (S)ky | `SKY` | Plain, Shaded, Stars, Storm, Sunset, Cavern, Black, Random | |
| (M)ax. Wind | `MAX_WIND` | 0–500 | 5 |
| (C)hanging Wind | `CHANGING_WIND` | on/off | |
| (H)ostile Environment | `HOSTILE_ENVIRONMENT` | on/off | |
| (B)umpiness | `LAND1`, **no effect** [live] | 0–100 | 2 |
| S(l)ope | `LAND2`, **no effect** [live] | 0–100 | 2 |
| (F)latten Peaks | `FLATLAND`, **no effect** [live] | on/off | |
| (R)andom Land | `RANDOM_LAND`, no effect | on/off | |
| (P)ercent Scanned Mountains | `MTN_PERCENT` | 0–100 | 2 |

### Play Options

| Entry | Setting | Values | Step |
|---|---|---|---|
| (M)ode | `PLAY_MODE` | Sequential, Simultaneous, Synchronous | |
| (T)eams | `TEAM_MODE` | None, Standard, Corporate, Vicious | |
| Status (B)ar | `STATUS_BAR` | on/off | |
| Play (O)rder | `PLAY_ORDER` | Random, Losers-First, Winners-First, Round-Robin | |
| (F)ast Computers | `FAST_COMPUTERS` | on/off | |
| Ta(l)king Tanks | `TALKING_TANKS` | Off, Computers, All | |
| Talk (P)robability | `TALK_PROBABILITY` | 0–100 | 5 |
| (A)ttack File | `ATTACK_COMMENTS` | file name | |
| (D)ie File | `DIE_COMMENTS` | file name | |

The two file names accept only letters, digits and dots (`44ed:0066`). A path, `-` or `_` needs an edit of the settings file.

### Weapons

| Entry | Setting | Values | Step |
|---|---|---|---|
| (A)rms Level | `ARMS` | 0–4 | 1 |
| (B)omb Icon | `BOMB_ICON` | Small, Big, Invisible | |
| (T)unneling | `TUNNELLING` | on/off | |
| (S)cale | `EXPLOSION_SCALE` | Normal, Medium, Large | |
| Trace (P)aths | `TRACE` | on/off | |
| (E)xtra Dirt | `EXTRA_DIRT` | on/off | |
| (U)seless Items | `USELESS_ITEMS` | on/off | |

### Only in the file

| Setting | Meaning |
|---|---|
| `DAMAGE_TANKS_ON_IMPACT` | The manual lists it as "Impact Damage" under "Archaic Options" |
| `TALK_DELAY` | How long a comment stays, in clock ticks (18.2 per second). Not in the manual |

## Turn order and tank positions

`33a1:0a43` builds the player order once per round, not once per turn as the manual says of Random. The same order gives the positions from left to right, evenly spaced. The first turn starts at a random place in it, except with Round-Robin, where the next player number starts. With Losers-First and Winners-First the ranking is laid out from that random place, so the right player still begins.

## Talking tanks

The files are read at the first comment. Lines beyond 78 characters are cut and continue as another comment. A tank speaks when it fires and when it dies.

In the shareware version a computer player aiming at a human has a 1 in 100 chance per shot of showing one of ten lines such as "Register Scorch!" (`2144:0361`). This works even with Talking Tanks off, but Talk Probability and Fast Computers still apply.

## Keys that open the system menu

F1 and Alt-S, and also **Ctrl-C and Ctrl-Q**, which the manual does not mention (`33a1:1241`). Alt-S is ignored while the tank control panel is open.

The graphics modes are listed in [Graphics](11-graphics.md).
