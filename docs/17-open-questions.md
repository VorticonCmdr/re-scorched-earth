# Not known or not tested

Every function has a name and a one-line explanation in `ghidra/game_symbols.txt`. Notes there end in "(likely)" (44 functions) or "(guess)" (3) where the code did not settle it.

- **Most of parts 6 to 14 was only read, not tried.** Tried live there: the land settings, `mayhem`, the timer rate, `delay`, Ballistic Guidance, the E key and computers in Simultaneous mode.
- **Not tried from the earlier parts:** team scoring, Greedy ranking, Chooser, and Cyborg's choice between several enemies.
- **Worth a live test:** Bios Keyboard switched off in the menu, invisible shots after New Game, `PLAY_MODE=None`, computers in teams in Simultaneous mode, tanks in the light of explosions if the sky is Black from the start.
- The origin of bytes 4–5 and 20–23 of mountain files is a guess. The game never reads them.
- The names of the Fastgraph functions come from what they do. I had no copy of the library to compare.
- After a click on a tank, `1a69:029b` stores a target one place after the last player. It may be a deliberate dummy or a bug.
- The game was linked with a slightly newer library than the one on the Borland CD. The exact version is unknown.
