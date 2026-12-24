# Weapons

## Shop table [data]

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

## Blast damage [live]

```
damage = trunc((radius - distance) * 100 / radius) * (weapon index + 1)
```

Anything above 100 becomes 110, enough to destroy a healthy tank. So a Baby Missile does up to 100, and all stronger weapons are deadly over a growing part of their radius. With wrap-around walls the shorter way round counts. All 48 blast cases I tested matched.

- A direct hit destroys an unshielded tank. A shield loses 10 instead, but see the shield flags in [Physics](03-physics.md).
- Radii are multiplied by the explosion scale: 0.5, 0.75 or 1 at 320 pixels wide, and 1, 2 or 3 at higher resolutions. Dirt weapons are not scaled.

## Weapon by weapon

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
