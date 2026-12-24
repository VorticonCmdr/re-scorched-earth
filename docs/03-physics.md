# Physics

Distances are pixels, angles 0–180° with 90° straight up. Power is the starting speed.

## Flight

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

## Wind

- Start of a round: random within ±`MAX_WIND`/4. One time in five it is doubled, and 40% of those are doubled again.
- With `CHANGING_WIND`: a random change of −5 to +5, never beyond `MAX_WIND`.

## Walls

| Type | Effect on the speed across the wall |
|---|---|
| None | The shot leaves; it is followed for `EDGES_EXTEND` pixels |
| Wrap-around | Continues at the other side |
| Padded | × −0.5 |
| Rubber | × −1 |
| Spring | × −2 |
| Concrete | The shot explodes |

The table holds for the sides. At the floor only Rubber and Spring bounce; elsewhere the shot explodes. None and Wrap-around have no ceiling.

From the 7th bounce on, each bounce also loses a further 20%, so shots lose speed even off Rubber walls. Random picks one of the six types per round. Erratic picks again after every shot.

## Health, shields and falling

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

## Money and score [live, except the team rows and the Basic win bonus]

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
