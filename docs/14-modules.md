# Program modules and small helpers

Read from the machine code. Points marked **[live]** were seen in the running game.

## How the program is divided

Each source file has its own code segment. The linker put them in alphabetical order of file name, so a segment's neighbours hint at its name. There are three groups:

| Segments | Group |
|---|---|
| `1a69`–`4d1e` | The game itself, alphabetical |
| `4d6e`–`5589` | The author's general library (graphics, windows, mouse, sound), alphabetical again |
| `565a`–`5a21`, `5b70` | Fastgraph 4.02, a bought graphics library, alphabetical again |

`1000` is the Borland run-time library. `5ba0` and `5bfc` hold its floating-point emulator, `5e73` its C++ string class.

Eleven file names are certain, because error checks in the code contain them: comments, equip, extras, icons, play, player, ranges, score, shark, shields and team. The other files are described by what they do.

## Map of all modules

Certain file names are **bold**.

### Game

| Segment | Contents |
|---|---|
| `1a69` | Choose Target: pick a target with mouse or number key |
| `1aa8`, `1af7` | Big numbers for money and score: text, saving; arithmetic |
| `1d84` | Follows a shot without drawing it. Nothing in the program calls it |
| `1dbc` | Shop |
| `2089` | Cash and interest of players and teams |
| `2132` | Chooser |
| `2144` | **comments.cpp**: talking tanks |
| `21b5` | A computer player's turn, shopping and choice of weapon |
| `2276` | Is the barrel clear? Which side has more tanks? |
| `22a5`, `246a` | Reads and writes `scorch.cfg`; file handling for it |
| `24c8` | Cyborg |
| `251b` | Diggers, Sandhogs, laser marks |
| `25a0` | Dirt balls and Dirt Charge |
| `262c` | Earth Disrupter, marking and settling of dirt |
| `265a`, `2676` | Two ways to visit all cells of a rectangle in a scattered order |
| `269a` | Quotation printed on exit |
| `26b3` | **equip.cpp**: item list |
| `271b` | Death of a tank, line walker |
| `27a8` | **extras.cpp**: Tank Control Panel |
| `2917` | Clears parts of the screen with the scattered orders |
| `2975`, `2a1e` | Falling tanks; falling dirt |
| `2a4a` | Firing and flight of shots |
| `2d0b` | "FIREWALL" error checks |
| `2d4f`, `2dce` | Flames; Funky Bomb |
| `2e50` | Guidance and exact power calculation; from `0ee9` on the unused sine land, which is a file of its own |
| `2f71` | **icons.cpp** |
| `2fa0` | Identify Tank |
| `2ff4` | Description of an item |
| `3014` | Player setup before the game, player colours |
| `31dd`, `31e6` | Joystick as pointer; keyboard |
| `323a` | Landscape, wind, start of a round |
| `3319`, `3382` | Laser; LeapFrog |
| `33a1` | Start of the program, rounds, end of the program |
| `34e0` | Free market |
| `352c` | Death effect: the tank sinks into the ground, then a column of light appears |
| `3581` | Something falling from the sky in a curve, explodes on a tank. Called by the sky module |
| `35d5`, `362c` | MIRV; Moron |
| `3667` | Moving with fuel |
| `36e4` | Names for computer players |
| `36e6`, `3770` | Napalm and other liquids; Plasma Blast |
| `37d2` | Pixels that fly apart or trickle down |
| `3869` | Random cloud texture for blasts |
| `38b5` | **play.cpp**: a human player's turn |
| `3a16` | **player.cpp** |
| `3bd7` | Unused weapon, see [Unused features](16-unused.md). Listed by Ghidra as the end of `3a16` |
| `3bf3`, `3bf9` | Quotations; random numbers |
| `3c44` | **ranges.cpp**: scanned mountains |
| `3cc4` | Rankings |
| `3e76` | Reassign Players |
| `3ef5` | Retreat |
| `3f76`, `3fbd` | Riot weapons; rollers |
| `400b` | Save and restore |
| `4098` | **score.cpp** |
| `40f5` | Selling equipment |
| `415d` | **shark.cpp**: Poolshark |
| `4191` | **shields.cpp** |
| `420d` | Shooter |
| `4249` | Simultaneous play |
| `42c2` | Sky |
| `4451` | Blast made of sparks |
| `44b2` | Spoiler |
| `44ed` | Main menu and settings menus |
| `4713` | Status bar |
| `4755` | Inventory window |
| `480f` | Lightning and storm |
| `4855` | Synchronous play |
| `4891` | System Menu |
| `4912`, `49d4` | Tanks: state on the screen; their pixels |
| `4a4c` | **team.cpp** |
| `4b59` | Timer |
| `4b6b` | Tosser |
| `4baa` | Empty weapon function, see [Unused features](16-unused.md) |
| `4bac` | Checks on flying shots: falling? near a tank? |
| `4be7` | Death effect: growing crosses |
| `4c2f` | Update and No Kibitzing windows |
| `4c70` | Discs and distances |
| `4d1e` | Missile explosions |

### Libraries

| Segment | Contents |
|---|---|
| `4d6e` | The 360×480 graphics driver |
| `4d9b` | Colour palette |
| `4dab` | Raised and sunken boxes |
| `4dcc` | Geometry with pixel shape |
| `4e50` | Numbers with commas |
| `4e60` | Developer output |
| `4e7e` | Driver for all other graphics modes, on top of the bought library |
| `4ea1`, `4ed0` | Graphics start and end; saving screen parts, memory shortage |
| `4f15`, `4f19` | String copy; windows and menus |
| `54e7` | Mouse and joystick pointer |
| `556b`, `5571`, `5589` | One VGA colour; speaker; text |
| `565a` | Key tables |
| `565f`, `5834`, `5838`, `583d` | Joystick |
| `5660`, `58d8`, `596d`, `59bb` | Line; point; rectangle; colour |
| `57ad`, `58fb` | Get and put image |
| `580a`, `59cc`, `5b70`, `5a21` | Which mode; set mode; test mode; SVGA start |
| `5815`, `5847` | Read a pixel; write a PCX file |

## Icons

48 item icons start at `5f38:3826`, 12 small ones at `5f38:324a`, both with 125 bytes per icon.

| Byte | Meaning |
|---|---|
| 0, 1 | Offset to the right and down |
| 2 | Width |
| 3… | One signed byte per pixel, row by row. 0 is empty, −99 ends the icon |

An icon is drawn in one colour (only pixels above 0), shaded (colour 169 + value without sign) or erased.

## Player names and colours

- Spaces around a name are cut off. An empty name becomes "Joe" (`3a16:09bf`).
- Computer players get one of 67 first names, "Bob" to "Angie" (`36e4:0004`). A name already in use is drawn again.
- If a tank is hard to see, its colour is changed at the start of the turn (`3a16:1ad8`): when 16 or more pixels touching the tank look similar, the tank is dimmed to 80%.

## Information windows

| Window | Opened by | Shows |
|---|---|---|
| Identify Tank | Keys 1–9 and 0, or a click within 10 pixels of a tank | Name, power, score, type, team. A hidden computer type stays hidden |
| Update | U during play | Round, walls, name of the scanned mountains |
| Update | "Update" in the shop | Round, earned interest |
| No Kibitzing | K | "NO KIBITZING!!" |
| Description | Inventory | Only the item's name |

"Power" in Identify Tank is the tank's health, not the power of its next shot.

## Interest

`pay_interest` (`2089:044d`) runs after shopping. With a team mode on, it first treats every team, then every player:

```
interest = cash * whole_number(INTEREST_RATE * 10000) / 10000
```

The result is added to the cash and to a running total, shown as "Earned interest".

## Winning a round

| | Without teams | With teams |
|---|---|---|
| Bonus | 5,000, or 1,000 × players with Basic scoring | The same amount |
| Living players | Full bonus each | Bonus / members of the team |
| Dead team members | – | Half of that |
| Team score | – | Bonus / 10, plus all the shares above |

Each living winner and the winning team also count one round won (`4098:00f3`). The team column is read from the code only.

## Death effects

A dying tank gets one of 12 effects at random (`271b:0005`). Number 8 is left out under a cavern sky.

| No. | Effect |
|---|---|
| 0 | Colours rotate with a rising tone, then the tank vanishes |
| 1–3 | The same, then a Missile blast; plus Baby Nuke; plus Nuke |
| 4 | Funky Bomb |
| 5 | Crackling ball, radius 45–104. 20 damage to each living tank in it |
| 6 | Dirt Charge |
| 7 | Fire |
| 8 | Sinks into the ground, then a column of light |
| 9 | Sparks |
| 10 | The pixels fly apart. Also used by Mass Kill |
| 11 | 60 growing crosses |

A tank that dies from a fall first turns pink, with three beeps, and loses its shield (`3a16:0f44`).

## Weapon helpers

- **Napalm, Hot Napalm, Liquid Dirt** (`36e6`): up to 100 drops in a list, lowest drop first. The lowest drop decides where the liquid flows next.
- **Digger tunnels** are widened at random: a head removes the dirt on both sides of itself one time in three (`251b:0307`).
- **Plasma Blast** skips dirt and the shooter's own tank when drawing (`3770:02fd`).

## Scattered drawing

- `265a` visits every cell once in a seemingly random order, using a shift register. The sky uses it to place stars, the spark blast to clean up.
- `2676` starts with a coarse grid and refines it. It is one of the effects for clearing the screen.

## Changing the config file

Saving renames the old `scorch.cfg` to `scorch.bak`, then writes a new file (`246a:049d`).

## On exit

The game prints one of 15 quotations about war in a box (`269a:0001`), from Sherman to Lincoln.
