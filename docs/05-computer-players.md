# Computer players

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

## Shopping [live]

- **Moron:** up to 10 random items it does not own yet, repeats possible. Because of bug 7, the most likely are Baby Nuke, then Nuke, Funky Bomb, Baby Sandhog and Dirt Clod.
- **All others buy the same things:**
  1. Heavy Shield, then Force Shield, with more than 50,000 cash
  2. Shield and Parachute if they have none
  3. Baby Nuke, then Missile, while they have fewer than 5
  4. Batteries while they have fewer than 8
- An item is bought only if they have more cash than it costs, not exactly as much.
- They use batteries before a turn while health is below 85.
