# Scorched Earth 1.5: how it works inside

Notes from reverse-engineering `game/SCORCH.EXE` (415,456 bytes, June 1995).

**How sure is each statement?**

- **[live]**: seen in the running game in DOSBox, with memory inspected.
- **[data]**: read from the EXE's tables, or checked by decoding the shipped files.
- Everything else is read from the machine code and was not tested separately.

Addresses are Ghidra addresses, `segment:offset`. The main data segment is `5f38`.

## 1. The program

| | |
|---|---|
| Language | C++ and C, with some assembler |
| Tools | Borland C++ 4.0, Turbo Assembler 3.0 |
| Memory model | Large, 16-bit real mode |
| Floating point | Borland's emulator, so an FPU is used only if present |

`ghidra/scorched.gpr` is the named project. `ghidra/game_symbols.txt` lists every game name with the reason for it.

The names can be rebuilt with the scripts in `ghidra/`. Order: `FixBorlandFp`, `ApplyBc4Symbols`, `ApplyBc4Signatures`, `ApplyGameSymbols`.

**Live address in DOSBox:** Ghidra segment − 0x1000 + load segment. In my sessions the load segment was 0x1f5, which puts the data segment at 0x512d. It depends on what else is loaded.

## 2. File formats

All numbers are little-endian. "Word" means 16 bits.

### Mountains: `*.MTN` [data]

A picture stored as columns, 4 bits per pixel. All ten shipped files decode to exactly their last byte with this layout.

| Offset | Size | Meaning |
|---|---|---|
| 0 | 4 | `4D 54 BE EF` ("MT", BE, EF) |
| 4 | 2 | 0x0100 in all files, probably format version 1.0; never read by the game |
| 6 | 2 | Width in columns |
| 8 | 2 | Height of the shortest column |
| 10 | 2 | Height of the tallest column |
| 12 | 2 | Number of colours, always 16 |
| 14 | 2 | File size − 24, low 16 bits only; never read by the game |
| 16 | 2 | Index of the colour also used as the general dirt colour, always 0 |
| 18 | 2 | Bit mask of the colours used for loose dirt; 0 means the general dirt colour |
| 20 | 4 | Never read by the game. Probably a leftover memory pointer, see below |
| 24 | 48 | Palette: 16 × red, green, blue, 0–255 (the game divides by 4 for VGA) |
| 72 | … | Columns, left to right |

Each column is a word `n`, then `(n+1)/2` bytes holding `n` pixels **from the bottom up**, low nibble first. Everything above the column is sky.

**Bytes 20–23** look like a DOS far pointer (offset, segment) that the author's conversion program wrote out by accident with the rest of its header. This is a guess from the values: nine of the ten files have the same offset with one of two segments, as if made in batches.

| Files | Segment:offset |
|---|---|
| ICE001, ICE002, ROCK001, ROCK002 | 38fb:29fc |
| ICE003, ROCK003, ROCK004, ROCK005, SNOW001 | 1f31:29fc |
| ROCK006 | 4799:0c90 |

- A picture wider than the field is cropped at a random position. A narrower one is mirrored back and forth to fill it.
- **Only the ten shipped files load.** `3c44:0676` compares name and exact size with a built-in list at `5f38:5f04`, so custom mountains need a patched EXE.

### Settings: `SCORCH.CFG`

Text, `KEY=value`, written by the game. It is not in `game/` until the settings are saved. Lines starting with `;` are comments. Keys must match exactly: upper case, no space before `=`.

**Order matters** [live]. The reader only searches forward from the last key it found. A key placed too early is skipped and its default used, without a warning. Keep the order below. A missing key does no harm.

| Key | If missing | Notes |
|---|---|---|
| `MAXPLAYERS` | 2 | |
| `MAXROUNDS` | 10 | |
| `SOUND`, `FLY_SOUND` | on, off | |
| `GRAPHICS_MODE` | | Name of the mode |
| `BIOS_KEYBOARD`, `LOWMEM` | off | |
| `POINTER` | `mouse` | `mouse`, `joystick`, `none` |
| `MOUSE_RATE` | 0.5 | |
| `FIRE_DELAY` | 100 | Also sets the physics step, see section 3 |
| `FALLING_DELAY` | 10 | |
| `INTEREST_RATE` | 0.05 | Also the speed of the free market |
| `INITIAL_CASH` | 0 | |
| `COMPUTERS_BUY`, `FREE_MARKET` | on, off | |
| `SCORING` | Standard | Basic, Standard, Greedy |
| `AIR_VISCOSITY` | unchanged | 0–20 |
| `GRAVITY` | 0.2 | 0.05–10 |
| `SUSPEND_DIRT` | 0 | Percent |
| `FALLING_TANKS` | on | |
| `EDGES_EXTEND` | 75 | |
| `ELASTIC` | | Wall type, see section 3 |
| `SKY` | Random | |
| `MAX_WIND`, `CHANGING_WIND` | 200, off | |
| `HOSTILE_ENVIRONMENT` | on | |
| `LAND1`, `LAND2` | 20, 20 | Bumpiness and slope |
| `FLATLAND`, `RANDOM_LAND` | off | |
| `MTN_PERCENT` | 20 | Chance of a scanned mountain |
| `FAST_COMPUTERS` | off | |
| `TALKING_TANKS` | off | off, `computers`, `all` |
| `TALK_PROBABILITY`, `TALK_DELAY` | 100, 18 | |
| `ATTACK_COMMENTS`, `DIE_COMMENTS` | `talk1.cfg`, `talk2.cfg` | |
| `PLAY_MODE` | first entry | |
| `STATUS_BAR` | off | |
| `PLAY_ORDER`, `TEAM_MODE` | first entry | |
| `ARMS` | 4 | Highest arms level on sale |
| `BOMB_ICON` | Big | |
| `TUNNELLING` | on | |
| `EXPLOSION_SCALE` | Normal | Three sizes |
| `TRACE`, `EXTRA_DIRT`, `USELESS_ITEMS` | off | |
| `DAMAGE_TANKS_ON_IMPACT` | on | |

### Prices: `SCORCH.MKT` [live]

Written when you quit the game normally.

Used only with `FREE_MARKET` on. Layout: word 2 (version), word 48 (number of items), then 48 records of 22 bytes, 1060 bytes in all. If either word differs, the prices are reset.

| Offset | Type | Meaning |
|---|---|---|
| 0 | 32-bit integer | Current price of a bundle |
| 4 | word | Rounds in a row without a sale |
| 6 | double | Price term, starts at 0.1 |
| 14 | double | Demand, starts at 0.1 |

After each shopping phase, for every item on sale (`34e0:035e`) [live, all 47 items on sale matched]:

```
demand     = 0.7*demand     + 0.3*bundles_sold/players
price_term = 0.7*price_term + 0.3*(price/base_price)^2 / 10
price      = price * (1 + INTEREST_RATE*(demand - price_term))
```

Auto Defense is the exception. Before each shopping phase its price is set to `1500 * ((1+r) - 1/(1+r)^n) / r`, with `r` = `INTEREST_RATE` and `n` = rounds left after the coming one. With 9 rounds that is 11,194 in the first. [live]

On loading, a price below 0.1 × or above 100 × the base price goes back to the base price.

### Saved games [live]

A real save decoded to its last byte, and the game loaded one I had edited by hand.

| Size | Content |
|---|---|
| 6 | `scorch` |
| 2 | 0x18 |
| 2 | 0x96 (150, the game version) |
| 2 | 0xCA (size of a player record in memory) |
| 2 | Number of players |
| 12 × players | Keys for simultaneous play: the first 6 bytes are the player's six key codes; I found no use of the other 6 |
| varies | One block per player |
| 2, 2 | Current round, number of rounds |

One player's block:

1. The first 0xB2 bytes of the player record, copied raw. This includes memory pointers, which mean nothing in the file.
2. Word: length of the name including the final zero, then the name.
3. 48 words: how many of each item the player owns.
4. Score, cash and interest. Each is a word `n` and then `n` words, **highest first**. Cash of 107,706 is stored as 2, 1, 42170.

### Comments: `TALK1.CFG`, `TALK2.CFG`

Plain text, one comment per line, up to 78 characters. `TALK1` is for attacking, `TALK2` for dying. A blank line is a possible choice and means silence. Repeating a line makes it more likely.

## 3. Physics

Distances are pixels, angles 0–180° with 90° straight up. Power is the starting speed.

### Flight

Without drag, a shot follows an ordinary parabola. With `g` = `GRAVITY`, `W` = wind, `v` = power and `t` in seconds of game time:

```
x(t) = x0 + s*v*cos(a)*t + 0.625*W*t^2      (sideways acceleration 1.25*W)
height(t) =  v*sin(a)*t - 1250*g*t^2        (downward acceleration 2500*g)
highest point = (v*sin(a))^2 / (5000*g)
range on level ground, no wind = s * v^2*sin(2a) / (2500*g)
```

`s` allows for screen modes whose pixels are not square [data]:

| Screen mode | s |
|---|---|
| 360×480 (used when nothing is configured) | 0.55 |
| 320×400, 320×480 | 0.5 |
| All others | 1 |

With the default gravity of 0.2, full power at 45° flies 2000 pixels where `s` is 1, and 1100 in 360×480.

The game moves in small steps and is always slightly longer than this formula. In my calculation the difference was 1–3% with very coarse steps and below 0.2% with fine ones.

In 360×480, 13 real shots with different power, wind, viscosity and step size all landed within 3 pixels of the step-by-step calculation below. [live]

Each step (`2a4a:0b1f`), with `f` as the fineness:

1. Limit the speed to 1000.
2. Position += velocity / (50·f).
3. Velocity × (1 − `AIR_VISCOSITY`/10000).
4. Vertical speed −= 50·g/f, horizontal speed += W/(40·f).

`f` = measured machine speed × `FIRE_DELAY` / (100 × shots in the air). In fast mode, or if that is 0, `f` is 1.

**Drag depends on the computer** [live]. It is applied per step without regard to `f`. So with viscosity on, the same shot falls shorter on a faster machine or with a longer firing delay, and warheads should go further when many are in the air (that last part is from the code only).

The same shot, angle 75° and power 450, at viscosity 20:

| Fineness `f` | Lands at x |
|---|---|
| 3.3 | 159 |
| 9.9 | 136 |
| 33 | 108 |
| 99 | 96 |

Tripling the firing delay and tripling the measured machine speed gave exactly the same result. Without viscosity all shots landed at x = 178.

### Wind

- Start of a round: random within ±`MAX_WIND`/4. One time in five it is doubled, and 40% of those are doubled again.
- With `CHANGING_WIND`: a random change of −5 to +5, never beyond `MAX_WIND`.

### Walls

| Type | Effect on the speed across the wall |
|---|---|
| None | The shot leaves; it is followed for `EDGES_EXTEND` pixels |
| Wrap-around | Continues at the other side |
| Padded | × −0.5 |
| Rubber | × −1 |
| Spring | × −2 |
| Concrete | The shot explodes |

From the 7th bounce on, each bounce also loses a further 20%, so shots lose speed even off Rubber walls. Random picks one of the six types per round. Erratic picks again after every shot.

### Health, shields and falling

- Health starts at 100. Maximum power is 1000 × health / 100, so a damaged tank shoots less far. Each round starts at power 200.
- A battery restores 10 health.
- Falling costs 2 health per pixel without a parachute. With `DAMAGE_TANKS_ON_IMPACT` it is taken on landing, otherwise during the fall.
- A shield takes damage until its energy is used up. The rest reaches the tank.

| Number (`kind`) | Shield | Energy | Radius | `flags` |
|---|---|---|---|---|
| 0 | None |  |  | 0 |
| 1 | Mag Deflector | 55 | 16 | 2 |
| 2 | Shield | 100 | 15 | 0 |
| 3 | Force Shield | 100 | 15 | 1 |
| 4 | Heavy Shield | 150 | 16 | 0 |
| 5 | Super Mag | 200 | 16 | 4 |

`kind` is only the shield's own number, used by the menus. `flags` decides what happens to an enemy shot:

| Flag | Effect | Used by |
|---|---|---|
| none | The shot explodes on the shield, which loses 10 [live] | Shield, Heavy Shield |
| 1 | The shot bounces off with 70% of its speed. The shield loses speed / 100 [live] | Force Shield |
| 2, 4 | Magnetic, see below. The game always tests both together | Mag Deflector (2), Super Mag (4) |
| 8 | **Teleport:** the shot reappears at a random place with random speed and direction. The shield loses 10 [live, after setting the flag by hand] | None |

Flag 8 is a finished shield effect that no item uses, so it never appears in the game. It was probably meant for the "Teleport Shield" in the list below.

The program still holds the names of nine items that the item setup code never loads, so they can't be bought: Teleporter, Jump Jets, Popcorn Bomb, Dirt Tower, Plasma Laser, Warp Shield, Teleport Shield, Flicker Shield and Patriot Missiles.

A shot that reaches the Mag Deflector's outline passes through it. Your own shield does not stop your own shots.

The Mag Deflector and Super Mag push shots upward if they pass above the tank within 15 columns either side.

### Money and score [live, except the team rows and the Basic win bonus]

| Event | Basic | Standard, Greedy |
|---|---|---|
| Damage to an enemy | 0 | 30 per health point, 2 per shield point |
| Damage to a team mate | 0 | minus half of that |
| Killing an enemy | 4000 | 500 |
| Killing a team mate | −2000 | −2000 |
| Killing yourself | −1500 | −1500 |
| Winning the round | 1000 × players | 5000 |

All of it counts as both score and cash.

**Mass Kill** in the system menu ends the round without a winner. The players still alive share a sum equally. Standard and Greedy [live]: 5000 + 500 × players alive + 30 per health point and 2 per shield point they have left. Basic (not tested): 1000 × players + 4000 × players alive.

**Interest** [live]: after shopping, everyone gets `INTEREST_RATE` × their remaining cash. It is not part of the score.

Greedy ranks players by net worth.

## 4. Weapons

### Shop table [data]

| Index | Weapon | Price | Bundle | Arms level | Radius |
|---|---|---|---|---|---|
| 0 | Baby Missile | 400 | 10 | 0 | 10 |
| 1 | Missile | 1,875 | 5 | 0 | 20 |
| 2 | Baby Nuke | 10,000 | 3 | 0 | 40 |
| 3 | Nuke | 12,000 | 1 | 1 | 75 |
| 4 | LeapFrog | 10,000 | 2 | 3 | 30, 25, 20 |
| 5 | Funky Bomb | 7,000 | 2 | 4 | 80 |
| 6 | MIRV | 10,000 | 3 | 2 | 20 each |
| 7 | Death's Head | 20,000 | 1 | 4 | 35 each |
| 8 | Napalm | 10,000 | 10 | 2 |  |
| 9 | Hot Napalm | 20,000 | 2 | 4 |  |
| 10 | Tracer | 10 | 20 | 0 |  |
| 11 | Smoke Tracer | 500 | 10 | 0 |  |
| 12 | Baby Roller | 5,000 | 10 | 2 | 10 |
| 13 | Roller | 6,000 | 5 | 2 | 20 |
| 14 | Heavy Roller | 6,750 | 2 | 3 | 45 |
| 15 | Riot Charge | 2,000 | 10 | 2 |  |
| 16 | Riot Blast | 5,000 | 5 | 3 |  |
| 17 | Riot Bomb | 5,000 | 5 | 3 | 30 |
| 18 | Heavy Riot Bomb | 4,750 | 2 | 3 | 45 |
| 19 | Baby Digger | 3,000 | 10 | 0 |  |
| 20 | Digger | 2,500 | 5 | 0 |  |
| 21 | Heavy Digger | 6,750 | 2 | 1 |  |
| 22 | Baby Sandhog | 10,000 | 10 | 0 |  |
| 23 | Sandhog | 16,750 | 5 | 0 |  |
| 24 | Heavy Sandhog | 25,000 | 2 | 1 |  |
| 25 | Dirt Clod | 5,000 | 10 | 0 | 20 |
| 26 | Dirt Ball | 5,000 | 5 | 0 | 35 |
| 27 | Ton of Dirt | 6,750 | 2 | 1 | 70 |
| 28 | Liquid Dirt | 5,000 | 5 | 2 |  |
| 29 | Dirt Charge | 5,000 | 10 | 1 |  |
| 30 | Earth Disrupter | 5,000 | 10 | 0 |  |
| 31 | Plasma Blast | 9,000 | 5 | 3 |  |
| 32 | Laser | 5,000 | 5 | 2 |  |

| Index | Accessory | Price | Bundle | Arms level |
|---|---|---|---|---|
| 33 | Heat Guidance | 10,000 | 6 | 2 |
| 34 | Ballistic Guidance | 10,000 | 2 | 2 |
| 35 | Horz Guidance | 15,000 | 5 | 1 |
| 36 | Vert Guidance | 20,000 | 5 | 1 |
| 37 | Lazy Boy | 20,000 | 2 | 3 |
| 38 | Parachute | 10,000 | 8 | 2 |
| 39 | Battery | 5,000 | 10 | 2 |
| 40 | Mag Deflector | 10,000 | 2 | 2 |
| 41 | Shield | 20,000 | 3 | 3 |
| 42 | Force Shield | 25,000 | 3 | 3 |
| 43 | Heavy Shield | 30,000 | 2 | 4 |
| 44 | Super Mag | 40,000 | 2 | 4 |
| 45 | Auto Defense | 1,500 | 1 | 3 |
| 46 | Fuel Tank | 10,000 | 10 | 3 |
| 47 | Contact Trigger | 1,000 | 25 | 3 |

The radius is before scaling. For weapons without a number, see the descriptions below.

Prices agree with `SCORCH.DOC`. The manual is wrong in three other places: it swaps the bundle sizes of Liquid Dirt and Dirt Charge (the game sells 5 and 10), and it lists Smoke Tracer as arms level 1 (the game has 0).

### Blast damage [live]

```
damage = trunc((radius - distance) * 100 / radius) * (weapon index + 1)
```

Anything above 100 becomes 110, enough to destroy a healthy tank. So a Baby Missile does up to 100, and all stronger weapons are deadly over a growing part of their radius. With wrap-around walls the shorter way round counts. All 48 blast cases I tested matched.

- A direct hit destroys an unshielded tank. A shield loses 10 instead, but see the shield flags in section 3.
- Radii are multiplied by the explosion scale: 0.5, 0.75 or 1 at 320 pixels wide, and 1, 2 or 3 at higher resolutions. Dirt weapons are not scaled.

### Weapon by weapon

| Weapon | Behaviour |
|---|---|
| LeapFrog | Three blasts, radius 30, 25, 20. Speed is divided by 1.5 at each hop |
| Funky Bomb [live] | 5–10 side blasts of radius 15–24, up to 100 damage each, then a Baby Nuke-sized blast |
| MIRV [live] | Splits at the highest point into 5 warheads of radius 20. Does nothing if it lands before that |
| Death's Head [live, the split] | The same with 9 warheads of radius 35 |
| Napalm, Hot Napalm | Burning pools. Each does 30 − distance within 25 pixels, or 50 − distance within 40 |
| Rollers | Roll downhill, then explode like a missile |
| Riot Charge, Riot Blast | Clear a wedge of dirt, 36 pixels ±45° or 60 pixels ±60° |
| Riot Bombs | Clear a round area of dirt |
| Diggers | Tunnel with 20, 40 or 70 heads. 10 damage to a tank they meet |
| Sandhogs [live] | 10, 20 or 35 heads, at most 20 at once. Charges of radius 10 use the blast formula **without the 110 limit** |
| Dirt Clod, Dirt Ball, Ton of Dirt | Add a disc of dirt |
| Liquid Dirt | Flows and fills hollows |
| Dirt Charge | 45° wedge of dirt |
| Earth Disrupter | Drops all hanging dirt |
| Plasma Blast [live] | Radius from Missile to Nuke size depending on batteries used (0–10). 80 + up to 100, limited to 110. Spares the shooter |
| Laser [live] | Energy = power × 10, minus 40 per pixel, or 80 in dirt. Damage about energy / 25, at most 400. Super Mag absorbs it |

- **Batteries do nothing for the Laser**, although the manual says they do. Shots with 0 and 10 batteries were identical. [live]
- A dying tank gets one of 12 random effects. Explosions among them use the multiplier of the weapon that was fired, so a tank killed by a high-numbered weapon explodes harder.

## 5. Computer players

Each type has a buying, an aiming and an after-shot function in the table at `5f38:0272`.

| Type | How it aims |
|---|---|
| Moron [live] | Random power from 10 to 1000 and random angle, toward a side with enemies |
| Shooter | Nearest enemy at its own height or above, preferably with a clear line, at the lowest power that reaches. Otherwise acts as Tosser |
| Poolshark [live] | Shooter, unless walls are Rubber or Spring. Then bounces a full-power shot off the ceiling |
| Tosser [live] | Random angle of 10–79° toward the side with more enemies, then corrects |
| Chooser | Shooter with a clear line, Poolshark with bouncy walls, otherwise Spoiler |
| Spoiler [live] | Random enemy, starts at 65° or 115°, calculates the exact power |
| Cyborg [live] | Shooter with a clear line. Otherwise picks its target by grudge, score lead, shields and tanks in the way |
| Unknown | One of the above, hidden |

- **Correction after a miss** [live]: power ±10. If the shot hit a hill, usually also 2° steeper.
- **Wind:** the power calculation allows for gravity and wind (but see bug 6), and not for viscosity. Only Cyborg compensates for that, roughly: its angle starts at 85° or 95° and is flattened by 30% of the wind plus half the viscosity.
- **Weapon:** all except Moron use a Nuke, Baby Nuke or Missile whose blast fits the clear distance, otherwise the current weapon. If the barrel seems blocked, a Baby Missile. Blocked means above 85°, below power 150, or an obstacle within 30 pixels.
- **Moron's weapon:** a random one it owns, and a Baby Missile one time in five.

### Shopping [live]

- **Moron:** up to 10 random items it does not own yet, repeats possible. Because of bug 7, the most likely are Baby Nuke, then Nuke, Funky Bomb, Baby Sandhog and Dirt Clod.
- **All others buy the same things:**
  1. Heavy Shield, then Force Shield, with more than 50,000 cash
  2. Shield and Parachute if they have none
  3. Baby Nuke, then Missile, while they have fewer than 5
  4. Batteries while they have fewer than 8
- An item is bought only if they have more cash than it costs, not exactly as much.
- They use batteries before a turn while health is below 85.

## 6. Bugs in the original game

All seven are visible in the machine code.

1. **Poolshark never learns** (`415d:010a`) [live]. Its "has the target moved?" check compares the target's old position with *its own* position. It therefore starts afresh every turn. In a test match it fired 12 shots at the same angles, 71° and 108°.
2. **Poolshark corrects one way only** (`415d:0241`) [live, function called on its own]. It compares its own x position with itself, so the correction is always +1°. Bug 1 then discards even that.
3. **Obstacle check looks the wrong way** (`2276:0286`) [live]. Computer players choose the weapon before turning the barrel, so the check uses the angle and power of the *previous* shot.
4. **Cyborg can ignore the wind** (`24c8:046a`) [live]. If its first attempt as Shooter chose the same target, the wind calculation is skipped, even with a hill in the way. It then fired at 161° and power 1000 whatever the wind.
5. **MIRV and Death's Head split unevenly.** Warheads are numbered from −3 instead of −2 (MIRV) and −5 instead of −4 (Death's Head). MIRV sends 3 left, 1 straight on and 1 right [live]. Death's Head sends 5 left, 1 straight on and 3 right [live].
6. **Wind is misjudged when pixels are not square** (`2e50:05e9`) [live]. The routine that calculates the exact power multiplies the wind by `s`, but real shots feel the full wind. In 360×480 it therefore allows for only 55% of the wind. Without wind its shots were exact to about 2 pixels. With wind 150 at 75° they passed 8 and 13 pixels from the target. Every computer type that uses this calculation is affected, in 360×480, 320×400 and 320×480.
7. **Moron buys the wrong things** (`3bf9:0165`) [live]. The function that picks a random item by weight returns the *next* item in the list. So every weight applies to the item after the intended one. A Moron never buys Missiles, its most likely purchase on paper, and buys Baby Nukes instead. 1,920 purchases with random seeds fitted the shifted weights closely and the intended ones not at all.

## 7. Not known or not tested

- Most functions have not been studied. Without the 214 identified Borland library functions, about 1,120 remain. Of these, 187 have names, about a fifth of the decompiled code. Largest areas without names: menus and windows, start-up and settings, graphics and mouse, ranking and status screens, teams, sound.
- The origin of bytes 4–5 and 20–23 of mountain files is a guess. The game never reads them.
- Only read, not tried: team scoring, Greedy ranking, Chooser, and Cyborg's choice between several enemies.
- Simultaneous and synchronous play, team rules beyond scoring, sound and the menus were not studied.
