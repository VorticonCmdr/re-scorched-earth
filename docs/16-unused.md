# Unused and hidden features

"Unused" means: no call, no pointer and no table entry was found in the EXE.

## Hidden, but working

| Feature | How |
|---|---|
| 99 of every available item for everybody | `SCORCH mayhem` [live] |
| Graphics mode for one start | `SCORCH 320x200` and so on |
| Shorter speed test | `SCORCH nofloat` |
| Developer output on a second, monochrome screen | `SET ASGARD=frondheim` |
| Developer output in `scorch.dbg` | `SET ASGARD=ragnarok` |
| Stop at the first failed internal check | `SET FIREWALL_FATAL=...` |
| Screenshot `scorch.pcx` | F10 while aiming |
| Barrel to the left or right side | `,` and `.` while aiming |
| System Menu | Ctrl-C and Ctrl-Q, besides F1 and Alt-S |

## Items that were cut

The EXE still has the names of nine items that cannot be bought. Some of their code is still there. Which code belongs to which name is a guess.

| Name | Code that is left |
|---|---|
| Teleport Shield | Shield flag 8: `2a4a:273e` throws the shot to a random place. Works if the flag is set by hand [live] |
| Popcorn Bomb | Probably `3a16:1c1f` and `3a16:1cc8`: bursts into 10 shots in random directions. Perhaps with the proximity test `4bac:003d` |
| Plasma Laser | Probably `3319:041e`: a beam 3 pixels wide |
| Teleporter | Probably `4a4c:0f3f`: moves the tank to a random free column |
| Dirt Tower | Probably `4baa:000e`: an empty function that `fire_shot` still tests for |
| Jump Jets, Warp Shield, Flicker Shield, Patriot Missiles | Nothing found |

## Other unused code

| Address | What it is |
|---|---|
| `5f38:5198` | "Registered" flag. 0 in the file and never set. It would unlock the triple-turreted tank for humans and drop the shareware lines |
| `2d4f:043e`, `2e50:1037` | Two more land generators: fractal, and random sine waves |
| `2917:000b` | Six of seven screen wipes; the code always uses number 1 |
| `271b:0884`, `37d2:004a` | A death effect: the tank crumbles into a heap |
| `42c2:0b62`–`42c2:1788` | Another version of all seven skies |
| `1d84` | A whole module that follows a shot without drawing it |
| `44ed:1701`, `44ed:1789` | A window with a grid of picture buttons |
| `4a4c:0a6e`, `4a4c:0b2b` | Save and load a team. Saved games lack all team data |
| `5571:0033`, `5571:0067`, `5571:00c8` | Three speaker effects |
| `246a:01a8`, `246a:03ba`, `246a:042f` | Change one setting in the file. `246a:03ba` would lose the value |
| `3cc4:0128` | Shuffles players with a tie; never runs because of bug 24 |

Menu texts that no code uses: Language, Icon Bar, Hardware Delay, Mouse Enabled, Joystick Rate, Joystick Threshold, Calibrate Joystick, Impact Damage.

**Unfinished:** the Description window in the inventory (`2ff4:00ad`) shows only the item's name.

## Where the manual is wrong

| Manual | Game |
|---|---|
| Random play order changes every turn | Every round |
| Rounds 1–1000 in the menu | 5–1000 |
| First shop if starting cash is not zero | Only above 3000 |
| Left button counts up (one of two passages) | Left counts down, right counts up |
| No keyboard way to choose an item in the Inventory | Arrow keys and Enter |
