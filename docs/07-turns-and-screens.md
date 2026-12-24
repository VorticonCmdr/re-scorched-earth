# Turns, keys, status bar, panels and shop

Read from the machine code. Points marked **[live]** were seen in the running game.

## From start to end

1. **Main menu**, then the player setup screen for each player (`3014:00d2`), then the team screen if teams are on.
2. **First shop**, only if `INITIAL_CASH` is above 3000 (`33a1:001d`).
3. **Rounds** (`33a1:05ee`), until `MAXROUNDS` have been played:
   - choose walls, wind and sky, set the play order, place the tanks
   - show the Auto Defense panel to human players who own that item and at least one shield (`33a1:0f25`)
   - play until one player or one team is left (`33a1:0ff5`)
   - pay the winner's bonus, show the rankings, open the shop
4. **Final ranking** instead of a shop after the last round. Then the program ends with "<<Press any key>>".

*Mass Kill* ends only the round. *New Game* and *Restore Game* set `5f38:50f6` to 1 or 2, which ends all loops at once.

### Player setup

- Tab or the slider changes between the computer page and the human page. Enter means Done.
- A human needs a name before Done is enabled. In simultaneous mode all six keys are needed too, and no key may be used twice.
- A computer without a name gets a random one. If two players have the same name, a computer gets a new one.
- The setup offers the next player the choices of the last player.
- *Unknown* picks a computer type at random and hides it.
- The last of the seven tank shapes is refused to humans while `5f38:5198` is 0.

## Turn order

Tanks stand from left to right in play order. The order is fixed for the whole round; turns go through the list and skip dead tanks (`33a1:0a43`, `33a1:06eb`).

| `PLAY_ORDER` | List | Who begins |
|---|---|---|
| Random | shuffled | random |
| Losers-First | worst rank first | the player in last place |
| Winners-First | best rank first | the leader |
| Round-Robin | shuffled | the player after the one who began the last round |

With Losers-First and Winners-First the list begins at a random place on the field and wraps around, so the first player is not always on the left. The manual says that Random chooses a new order each turn. The code does it once per round.

| `PLAY_MODE` | How a round runs |
|---|---|
| Sequential | aim, fire, watch the shot, next player |
| Synchronous (`4855:000e`) | everyone aims, then all shots start together. The player who aims first moves on by one each time |
| Simultaneous (`4249:000f`) | everyone acts at the same time |

`FAST_COMPUTERS` has an effect only when no living player is human.

## Keys while aiming (`38b5:0000`)

"Bar" means the key works only with `STATUS_BAR` on.

| Key | Action | Bar |
|---|---|---|
| Up / Down | power +1 / −1 | |
| PgUp / PgDn | power +15 / −15 | |
| Left / Right | barrel 1° counter-clockwise / clockwise | |
| **`,` / `.`** | barrel to the left / right side at the same angle. *Not in the manual* | |
| Tab / Shift-Tab | next / previous weapon you own | |
| Space, Enter | fire (synchronous: finish aiming) | |
| 1–9, 0 | information about the 1st to 10th living tank from the left | |
| T | Tank Control Panel | |
| I | Inventory | |
| F | move the tank, if it can move and has fuel. The manual lists it under the status bar keys | |
| U | status: rounds, walls, mountain file | |
| R | retreat, after a question | |
| K | "NO KIBITZING!!" | |
| B | use a battery | yes |
| P | parachutes deployed / passive | yes |
| S | choose the next shield type | yes |
| E | engage the chosen shield. Uses up another one even if it is full [live], see [Bugs](15-bugs.md) | yes |
| G | choose the next guidance system | yes |
| `-` | contact triggers on / off | yes |
| **F10** | save the screen as `scorch.pcx`. *Not in the manual* | |
| F1, Alt-S | System Menu, almost everywhere (`33a1:1241`) | |
| **Ctrl-C, Ctrl-Q** | also open the System Menu. *Not in the manual* | |

Alt-S is ignored while the Tank Control Panel is open, because Alt with a letter steps backwards there.

The number pad gives the same key codes as the arrow keys.

**Repeat speed.** A held key repeats every 15 timer ticks (about 4 ms), with Shift every 30 (about 8 ms). The timer makes about 3,650 ticks per second [live]. With Alt it acts once and waits until you let go.

**Mouse** (areas at `5f38:56ae`):

| Click on | Left button | Right button |
|---|---|---|
| Power | less | more |
| Angle | counter-clockwise | clockwise |
| Player name | Tank Control Panel | Inventory |
| Weapon | previous | next |
| An item in the second line | same as its key | same |
| Playing field | information about the tank there | same |
| Both buttons together | fire | fire |

### Simultaneous mode

Each human has six keys, stored at `5f38:e2c8`, 12 bytes per player. A held key acts every 20 timer ticks, about 5.5 ms.

| Field | Action | Flash |
|---|---|---|
| 1 | barrel counter-clockwise | |
| 2 | barrel clockwise | |
| 3 | power +2 | white |
| 4 | power −2 | black |
| 5 | fire, if none of your shots is in the air | |
| 6 | next weapon | inverted colour |

The manual names the first two in the opposite order.

## Status lines

**First line:** power, angle (0–90), player name, weapon icon with count and name. Baby Missile has no count.

**Second line** (`STATUS_BAR` on):

| Field | Shows | Icon is black when |
|---|---|---|
| Max | highest power possible, health × 10 | |
| Battery | count | you own one |
| Parachute | count | deployed |
| Shield | count of the chosen type, and % | the % is black if the chosen type is the active one |
| Guidance | count of the chosen system | |
| Trigger | count | switched on |
| Fuel | units left; missing on screens 320 wide | the tank can move and has fuel |

The manual says that the trigger is missing in 320×200. In the code it is only the fuel field.

**Simultaneous mode:** small bars, one per player, 0–10 high. Power is always shown. Health and shield are added with `STATUS_BAR` on.

## Tank Control Panel (`27a8:0930`)

| Key | Part | Notes |
|---|---|---|
| | Remaining Power | health, 0–100 |
| B | Batteries | +10 health each; refused at 100 |
| P | Parachutes | deployed / passive |
| V | Safety threshold | only while parachutes are deployed. Accepts any number of up to 3 digits, not only 1–100 |
| E | Energy Left | engages the chosen shield. Refused if the same shield is full. The bar shows the active one |
| S | Shield slider | stops only at types you own |
| T | Triggers | |
| G | Guidance slider | returns to None after each shot |
| F | Fuel Remaining | closes the panel and starts moving |

In the **Auto Defense** version only parachutes, threshold and shields can be changed. The title shows the player's name.

## Inventory (`4755:0395`)

Lists every item you own, in 4 to 7 columns. During a turn it opens with the current weapon marked.

| Input | Action |
|---|---|
| Arrow keys | move the marker, with wrap-around |
| Home / End | first / last column |
| PgUp / PgDn | first / last row |
| Space, Enter, left click | use the item, or sell it if opened from the shop |
| Right click | information about the item |
| Escape | close |

The manual says there is no keyboard way to choose an item. There is.

Using an item: a weapon is selected, a battery used, parachutes and triggers switched, a guidance system selected, a shield chosen and engaged at once, and fuel starts moving.

## Shop

- Players come one after the other: by player number before the first round, later by rank with the leader first. Players without cash are skipped. Computers shop unseen.
- There are two groups, Weapons and Miscellaneous. An item is listed only if you can pay for one bundle.
- Auto Defense is hidden if you own one. Fuel Tanks are hidden if your tank type cannot move.
- The first parachutes a human buys are deployed at once.

| Key | Action |
|---|---|
| Up / Down | move the marker, with wrap-around |
| Home / End | top / bottom of the page |
| PgUp / PgDn | other page; beep if there is only one |
| Tab | other group |
| Space, or click on the item | buy one bundle |
| U | rounds fought and interest earned |
| I | Inventory, to sell |
| D | Done |

**Selling** (`40f5:0350`): choose the quantity, then accept or reject. The offer is 80% of the price, or 65% with `FREE_MARKET` on. Baby Missiles cannot be sold.
