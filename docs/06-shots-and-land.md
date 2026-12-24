# Shots, guidance, weapon effects and land

Read from the machine code. Points marked **[live]** were seen in the running game.

How a shot lives from the muzzle to the crater, and how the land it hits is made.

The game has no separate map. **The screen is the map.** The colour of a pixel says what is there:

| Colour | Meaning |
|---|---|
| 00h–4Fh | Tank. Colour / 8 is the player, colour mod 8 is the part; part 5 is the shield |
| 50h–68h | Dirt (50h random land, 51h–55h scorched, 58h–67h scanned mountains) |
| 69h and up | Sky, traces, shots, flames |

## Life of a shot

1. **Firing** (`38b5:1102`). The weapon, the contact trigger and the guidance item are taken from the inventory.
2. **Launch** (`2a4a:02f2`). Riot Charge, Riot Blast, Plasma Blast and Laser act at once and never become a shot. All others get a projectile record. LeapFrog also stores its speed and angle for the next hops.
3. **Triple turret** (tank type 6). Baby Missile and Missile get two more shots with 1.02 and 0.98 times the power. These two always explode on contact.
4. **Flight** (`2a4a:0b1f`). One step for every live shot, repeated until none is left. In turn-based play nothing else runs meanwhile.
5. **End.** The shot explodes (`2a4a:2228`) or leaves the field (`2a4a:2337`). Its record is freed.
6. **Settling** (`2a4a:23f8`). Dirt falls, tanks fall, dead tanks get their death effect. This repeats until nothing changes. With MIRV it waits for the last warhead.

### One step

1. Run the **pre-step function** of the record. This is the guidance. If it returns 0, the rest of the step is skipped.
2. Limit the speed to 1000. Set the flight sound.
3. Move the position. Then apply drag, gravity and wind, unless the shot is inside dirt.
4. Walk the line from the old to the new position, pixel by pixel, and test each one with `2a4a:1349`.
5. If the shot met a wall or a shield, change its speed. If it exploded, free it.
6. Run the **step hooks**, a linked list at `5f38:1c80`. Its only use is the Mag Deflector and Super Mag: one entry for each living player with such a shield.
7. Run the **post-step test** of the weapon. If it returns 1, call the weapon's split function. Only MIRV and Death's Head have one. Their test is "falling" (`4bac:0000`).

### What a pixel test does

The tests run in this order (`2a4a:1349`):

| Place | Result |
|---|---|
| Left or right of the field | By wall type. With no walls the shot flies on for `EDGES_EXTEND` pixels. Outside, it explodes when it sinks below the ground height of the edge column |
| Above the field | None, Wrap-around: flies on. Padded, Rubber, Spring: bounces. Concrete: explodes |
| Bottom row | Rubber, Spring: bounces, but explodes if the vertical speed is below 50. All others: explodes |
| Another player's Mag Deflector outline | Passes |
| Another player's Force Shield | Bounces |
| Your own shield | Passes |
| Any other tank or shield pixel | Explodes |
| Dirt | Explodes or tunnels, see below |
| Sky | Guidance may start here |

**Force Shield** (`2a4a:2487`): the velocity is mirrored at the line from the tank to the point of contact and multiplied by 0.7. A shot that is already moving away passes.

**Magnetic shields** (`2a4a:28b4`): the push is 50 / `FIRE_DELAY` upwards per step. It works up to a quarter of the screen height above the tank.

### Tunnelling

A shot tunnels if `TUNNELLING` is on and it has no contact trigger. Inside dirt it flies straight on. Each pixel multiplies its speed by 0.75. It explodes when the speed falls below about 45, which is at most 11 pixels deep at full speed. If it reaches sky first, it flies on slowly.

These always explode on contact:

- Rollers, tracers and Dirt Charge
- Any shot with a guidance item, except Ballistic, which is used up before the launch
- The two extra shots of the triple turret
- MIRV and Death's Head warheads, and the second and third hop of LeapFrog (see [Bugs](15-bugs.md))

## The projectile record

Up to 100 records of 6Ch bytes, pointer at `5f38:ceb8`. Names in quotes are still generic in the Ghidra project.

| Offset | Meaning |
|---|---|
| 00, 02 | Position in whole pixels |
| 04, 0C | Speed right and up (double) |
| 14, 1C | Exact position (double) |
| 24 "field_24" | Guidance item that waits for its moment; 0 = none or already started |
| 26 | Weapon |
| 28 | Trace colour; 78h = no trace |
| 2A | Player who fired |
| 2E "field_2e" | 1 = explode on contact |
| 30, 32 | Number of bounces, extra loss from the 7th bounce on |
| 3A | Bit 0: one of several warheads whose damage is added up at the end |
| 3C | Record in use |
| 3E, 44, 46 | Target player, target x, target y |
| 48 "field_48" | 1 = drawn on the screen (small icon only) |
| 4A "field_4a" | Tunnelling: 0 = never, −1 = in the air, 1 = inside dirt |
| 4C, 50 | Pre-step function, post-step test |
| 54, 56, 5E | LeapFrog: hops left, speed, angle |
| 66, 68 "field_68" | Guidance: side from which the target is approached, in x and y |
| 6A "field_6a" | Guidance: 1 = explode after passing the target, 2 = stop steering |

The place where each shot is drawn is kept apart, in `5f38:e34a` (x) and `5f38:e412` (y). Small marks on the field border follow the shot.

## Guidance

| Item | Starts | Then |
|---|---|---|
| Heat | Within 40 pixels of a living tank other than your own | Accelerates to it. Steering stops once the tank is passed |
| Ballistic | Before the launch | Only sets the power. The shot itself is unguided |
| Horz | At the height of the target (but see [Bugs](15-bugs.md)) | Accelerates to it. Explodes after passing |
| Vert | At the column of the target | Accelerates to it. Explodes after passing |
| Lazy Boy | At launch | Flies straight to the target, no physics |

- **Acceleration** (`2e50:099c`, `2e50:0c30`): 10000 × time step × distance / √distance, so it is weaker near the target. Horz uses 15000. Gravity, wind and drag continue.
- **Heat** takes the first tank in player order that is in range, not the nearest. Team mates count too.
- **Lazy Boy** (`2e50:00cf`) moves 500 × time step pixels per step. If dirt is in the way sideways, it climbs. If it cannot, it digs through. It explodes at the target point or on any tank or shield in between, except its owner's shield.

## How effects are carried out

| Effect | Method |
|---|---|
| Disc of dirt or sky, meteor crater, flames | `4c70:09ca` calls a small function for every pixel of a disc |
| Nuke blast | Discs filled from a plasma texture. The texture is made once per radius (`3869:0081`): four random corners, then each middle is the average plus a random amount. Not used with `LOWMEM` |
| Funky Bomb | The curved paths are drawn, then followed a second time to erase them (`2dce:05df`) |
| Flames | Three discs inside each other, colours AAh–C7h. The flicker is only a rotating palette. Dirt they touch gets scorched colours |
| Laser | Beam plus two side waves of 3 pixels. After a pause the same path is walked again to erase it (`3319:00d8`) |
| Falling dirt | For each marked column the game finds a run of dirt above sky and moves it down one pixel per round (`2a1e:0107`) |
| Shield | One palette colour per player. Weaker shields only get a darker colour. Before dirt falls, the lower half of the outline gets a different colour (`4191:06ca`) |
| Super Mag hit by a laser | Gains the energy, up to its maximum (`4191:0262`) |

Some of the 12 death effects:

- **Flames** (`2d4f:0258`): six flames on the tank.
- **Melting** (`352c:00c9`): the tank sinks into glowing ground, then a beam of light rises to the sky.
- **Scattering** (`37d2:0392`): the pixels of the tank fly apart under gravity.

**Meteor** (`3581:000f`): with the Stars sky there is a 1 in 4 chance between turns that a meteor crosses the sky on a curve. It clears a disc of radius 10 in dirt. On a tank it works like a direct hit by a Baby Nuke.

## Land

`323a:04de` prepares each round. With a chance of `MTN_PERCENT` it uses a scanned mountain, otherwise random land. Cavern never uses mountains. Both kinds are objects with the same functions, and `5f38:d4dc` points to the one in use.

### Random land (`323a:0a68`)

It is a walk from one side of the field to the other. The direction changes every time.

1. Start at a random height between 40 pixels below the top and 20 above the bottom. The slope is 0.
2. For each column, with a chance of **bumpiness** %: pick −1, 0 or +1. With a chance of **slope** % double it. Add it to the slope.
3. **Flatten Peaks:** if the slope is steeper than 3 pixels per column, set it to 0.
4. Add the slope to the height. The land stays at least 40 pixels below the top.

For a cavern the walk is done twice, once for the ground and once for the ceiling, each in its half of the field.

There are six dirt colours for random land, and one is picked per round.

**Bumpiness, slope and Flatten Peaks are always 20, 20 and off** [live]. The settings of the same name have no effect, see [Bugs](15-bugs.md).

### Scanned mountains (`3c44:0004`)

- Wider than the field: cropped at a random place. Narrower: mirrored back and forth.
- Taller than 4/5 of the field: the lowest rows are left out, but not more than the shortest column has. If it is then still taller than 95% of the field, more is left out.
- If the file cannot be opened, random land is drawn instead.

## Fuel, selling, saved games

- **Moving** (`3667:0443`): 1 fuel per pixel. A tank climbs up to 3 pixels per step, and that costs as much fuel as the height. After a drop of more than 3 pixels it falls, and the panel closes. Keys: Left, Right, and Esc or D to stop.
- **Selling** (`40f5:0005`): price × quantity × 0.8 / bundle size. With `FREE_MARKET` on it is 0.65. The price per item is therefore the same for every quantity, although the manual says it may vary.
- **Saved games** (`400b:0686`) are refused if the signature, the version number or the size of a player record differs.

## Debug code

Failed internal checks are called "firewalls". They are counted and reported at exit (`2d0b:005f`). Two environment variables belong to them:

| Variable | Effect |
|---|---|
| `FIREWALL_FATAL` | The first failed check aborts the program |
| `DEBUG_OPT` | Would choose the debug categories for `scorch.dbg`, but nothing prints to them any more |
