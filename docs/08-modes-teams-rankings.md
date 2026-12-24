# Play modes, teams, rankings and the end of the game

Read from the machine code. Points marked **[live]** were seen in the running game.

Addresses are Ghidra addresses (`segment:offset`). Data addresses are offsets in segment `5f38`.

| Segment | Content |
|---|---|
| `1dbc` | the shop between the rounds |
| `3cc4` | ranking screen and final screen |
| `3e76` | Reassign Players dialog |
| `3ef5` | retreat |
| `4a4c` | teams (`team.cpp`) and unfinished teleport code |
| `33a1:06eb` | Sequential loop (outside this package) |
| `4855` | Synchronous loop (outside this package) |
| `4249` | Simultaneous loop (outside this package) |

## One round

`33a1:05ee` runs the rounds until `g_round` reaches `MAXROUNDS`.

1. Draw the status area: `38b5:096e`, or `38b5:067b` in Simultaneous.
2. Make the sky, land and wind (`setup_round_environment`).
3. Choose the play order and place the tanks (`33a1:0a43`).
4. Show the Auto Defense panel to humans who own Auto Defense and a shield (`33a1:0f25`).
5. Run the loop of the play mode.
6. Pay the win bonus (`award_round_win`, `4098:00f3`) and add 1 to `g_round`.
7. Show the rankings, then the shop (`3cc4:0983`). After the last round: the final screen.

The round is over (`33a1:0ff5`) when:

| Team mode | Condition |
|---|---|
| None, Vicious | fewer than 2 tanks live |
| Standard, Corporate | only one team is left |

Two flags end every loop early: `e1e2` (Mass Kill) and `50f6` (New Game or restored game).

### Play order

The order is made once per round. The manual says that RANDOM changes it every turn; the code does not.

| `PLAY_ORDER` | Value | Order |
|---|---|---|
| Random | 0 | shuffled |
| Losers-First | 1 | last in the ranking starts |
| Winners-First | 2 | first in the ranking starts |
| Round-Robin | 3 | shuffled, but the start moves on by one player each round (`51a4`; first round random) |

The tanks stand from left to right in this order. The start slot (`e4f4`) is random except in
Round-Robin, so the first player can stand anywhere.

## Play modes

`PLAY_MODE` is stored in `5188`.

| Name | Value | Idea |
|---|---|---|
| Sequential | 0 | one player aims and fires, then the next |
| Simultaneous | 1 | all players aim and fire at any time |
| Synchronous | 2 | all players aim in turn, then all shots fly together |

### Sequential (`33a1:06eb`)

The next living player in the order gets a turn. The shot runs until no projectile is left. After
each turn the wind may change (`323a:017d`, with `CHANGING_WIND`) and the storm sky may strike
(`42c2:1789`). With `FAST_COMPUTERS` the delays go away as soon as no human lives (`50f0`).

### Synchronous (`4855:000e`)

1. Each living player aims in turn. "Fire" only ends the turn. A human's guidance system is applied now.
2. A tank that is ready gets a white outline (`4855:0373`), except with sky type 6.
3. All living tanks fire in the same order. The projectiles fly together.
4. Weapons without flight act at once, in order. A tank killed before its slot does not fire.
5. Each living computer looks at the result of its shot.
6. Wind and sky change once per volley. The start moves on by one slot.

### Simultaneous (`4249:000f`)

There are no turns. The loop reads the keyboard, moves the projectiles and lets the computers act
until the round is over. Shots that still fly are then finished.

Each human has six keys, chosen in the player set-up. They are scan codes in `e2c8`
(12 bytes per player, 6 used; also in saved games).

| Slot | Action | Repeats while held |
|---|---|---|
| 0 | barrel +1 degree | yes |
| 1 | barrel -1 degree | yes |
| 2 | power +2 | yes |
| 3 | power -2 | yes |
| 4 | fire, only if no own shot is in the air | no |
| 5 | next weapon | no |

- The keyboard code maps each key to a player (`d0ba`). It keeps one held key per player (`eca2`).
  A player can therefore not turn and change power at the same time.
- Keys that belong to nobody go to slot 10. F1 opens the System Menu.
- Held keys act every 20 timer ticks. The timer divisor is 65536/200, so this is about 5.5 ms
  (calculated from the code).
- The tank flashes white when power rises and black when it falls (`4249:0255`). On a weapon change it
  flashes in the inverted tank colour. The manual says red.

The top line shows one bar (power / 100) and one weapon icon for each player. With the status bar on,
two more groups show maximum health and shields (`4249:0662`, `4249:070f`, `4249:06b4`).
`3ef5:0742` removes the bar of a dead player.

Computers share one time slot. One computer acts after more than 40/n passes of the loop, where n is the
number of living computers. In fast mode one acts in every pass. One action is a power step of 15, one
degree, or the shot (`4249:03d6`). The normal computer turn (`21b5:0003`) is not used. Its shield and
battery steps are therefore missing.

Other differences:

- Batteries work alone: damage uses them while health is below the maximum minus 10.
- Guidance systems get no target.
- The wind stays the same for the whole round.

## Teams

| `TEAM_MODE` | Value | Rule |
|---|---|---|
| None | 0 | everybody against everybody |
| Standard | 1 | teams, each player has their own cash |
| Corporate | 2 | teams with one shared cash account |
| Vicious | 3 | like Standard, but the last team must fight among itself |

There are 10 teams of `0x16` bytes at `e1ec`.

| Offset | Content |
|---|---|
| `+0` | number of members |
| `+2` | team mode |
| `+4` | rounds won |
| `+6` | name (far pointer) |
| `+0xa` | score (BigInt) |
| `+0xe` | cash (BigInt), starts with `INITIAL_CASH` in Corporate, else 0 |
| `+0x12` | earned interest (BigInt) |

A new game first puts each player in their own team (`4a4c:0152`). The Configure Teams dialog
(`4a4c:0646`) then opens. The System Menu opens it again as Reassign Teams. Click the grid to move a player,
or press 1-9 and 0 to move that player to the next team. "Ok" works only with two or more teams. In Vicious one team is
enough (`4a4c:0008`).

### Who is an enemy (`3a16:198d`)

- None: all others.
- Standard and Corporate: members of other teams.
- Vicious: members of other teams. When only one team lives, everybody.

### Points

| Event | Basic | Standard / Greedy |
|---|---|---|
| kill an enemy | +4000 | +500 |
| kill a team member | -2000 | -2000 |
| kill yourself | -1500 | -1500 |
| win bonus | 1000 x players | 5000 |

In Standard and Greedy each damage point pays 30. Damage to a team member costs half of that.
Damage to yourself costs nothing, and Basic does not count damage. `award_money` adds each amount to the player
score, to the team score and to the cash. In Corporate the cash goes to the team.

The win bonus (`4098:00f3`):

- No teams: each living player gets one round and the bonus.
- Teams: the team gets one round and bonus/10. Each living member gets one round and bonus/members. Each
  dead member gets half of that and no round. The member amounts also count for the team score.
- Nobody lives: no bonus.

Mass Kill in the System Menu ends the round without a winner. The living players then share a
survivor bonus (`33a1:0e84`). In Basic it starts from 1000 x players + 4000 x living.
In the other modes it starts from 5000 + 500 x living, and health and shields add to it.

## Rankings

`3cc4:0184` sorts the players. `3cc4:02f2` sorts the teams; teams without members come last.

| Scoring | Players (`3a16`, `player_compare_rank`) | Teams (`4a4c:0de6`) |
|---|---|---|
| Basic, Standard | rounds won, then score | rounds won, then score |
| Greedy | cash plus the reduced market value of the items | team score only |

The ranking screen (`3cc4:0983`) shows "#n", name, team, rounds won and score, and the number of rounds
that remain. The status line shows the survivor or the team, "No Winner" or "Mass Kill", but not in
Simultaneous.

| Key | Action |
|---|---|
| `G`, Space, Enter | continue |
| `T` / `P`, Tab | team table / player table |

If all players are computers, the screen closes after a little more than 2 seconds (`3cc4:04d3`).

## The shop

The best ranked player shops first (`1dbc:01ca`). Before round 1 there is a shop only if `INITIAL_CASH`
is above 3000 (`1dbc:0306`), in the order of the player numbers.

| Key | Action |
|---|---|
| Space | buy one bundle |
| Tab | Weapons / Miscellaneous |
| Up, Down, Home, End, PgUp, PgDn | move |
| `U`, `I`, `D` | Update, Inventory, Done |

After the shopping the game adds interest to the cash that is left, for teams (if any) and for players
(`2089:044d`). Then the free market sets new prices (`34e0:035e`).
The price of Auto Defense depends on `INTEREST_RATE` and the rounds left (`1dbc:0105`).

## End of the game

After the last round `3cc4:18ef` shows "Final Scoring" on rainbow frames in the colour of the winner.

| Button | Effect |
|---|---|
| `~Quit` | leaves the program (`50f6` = 0) |
| `New ~Game` | back to the main menu (`50f6` = 1) |
| `T~ype` / `~Name` | shows computer types instead of names |
| `~Teams` / `~Players` | other table |

`50f6` = 2 means that a saved game was loaded. The save file has no team records. Team names,
team scores and team cash are not in it (`400b:04ab`).

## Retreat

The key `R` asks "You seriously want to disgrace and humiliate yourself by retreating?" (`3ef5:0031`).
On Yes the barrel turns up, a small figure flies off the screen, and the tank explodes (`3ef5:029a`). The tank
counts as dead. No player gets kill points in this code. The only computer type that retreats is the Spoiler, when it can
reach no target (`44b2:0163`).
