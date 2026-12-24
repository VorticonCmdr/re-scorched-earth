# File formats

All numbers are little-endian. "Word" means 16 bits.

## Mountains: `*.MTN` [data]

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

## Settings: `SCORCH.CFG`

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
| `FIRE_DELAY` | 100 | Also sets the physics step, see [Physics](03-physics.md) |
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
| `ELASTIC` | | Wall type, see [Physics](03-physics.md) |
| `SKY` | Random | |
| `MAX_WIND`, `CHANGING_WIND` | 200, off | |
| `HOSTILE_ENVIRONMENT` | on | |
| `LAND1`, `LAND2` | 20, 20 | Bumpiness and slope. **No effect** [live], see [Bugs](15-bugs.md) |
| `FLATLAND`, `RANDOM_LAND` | off | No effect either |
| `MTN_PERCENT` | 20 | Chance of a scanned mountain |
| `FAST_COMPUTERS` | off | |
| `TALKING_TANKS` | off | off, `computers`, `all` |
| `TALK_PROBABILITY`, `TALK_DELAY` | 100, 18 | |
| `ATTACK_COMMENTS`, `DIE_COMMENTS` | `talk1.cfg`, `talk2.cfg` | |
| `PLAY_MODE` | first entry | See [Play modes](08-modes-teams-rankings.md) |
| `STATUS_BAR` | off | |
| `PLAY_ORDER`, `TEAM_MODE` | first entry | |
| `ARMS` | 4 | Highest arms level on sale |
| `BOMB_ICON` | Big | |
| `TUNNELLING` | on | |
| `EXPLOSION_SCALE` | Normal | Three sizes |
| `TRACE`, `EXTRA_DIRT`, `USELESS_ITEMS` | off | |
| `DAMAGE_TANKS_ON_IMPACT` | on | |

## Prices: `SCORCH.MKT` [live]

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

## Saved games [live]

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

## Comments: `TALK1.CFG`, `TALK2.CFG`

Plain text, one comment per line, up to 78 characters. `TALK1` is for attacking, `TALK2` for dying. A blank line is a possible choice and means silence. Repeating a line makes it more likely.
