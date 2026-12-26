# Scorched Earth 1.5: how it works inside

Notes from reverse-engineering `game/SCORCH.EXE` (415,456 bytes, June 1995).

**How sure is each statement?**

- **[live]**: seen in the running game in DOSBox, with memory inspected.
- **[data]**: read from the EXE's tables, or checked by decoding the shipped files.
- Everything else is read from the machine code and was not tested separately.

Addresses are Ghidra addresses, `segment:offset`. The main data segment is `5f38`.

## Contents

| Part | About |
|---|---|
| [The program](01-program.md) | Compiler, Ghidra project, addresses, coverage |
| [File formats](02-file-formats.md) | Mountains, settings, prices, saved games, comments |
| [Physics](03-physics.md) | Flight, wind, walls, damage, shields, falling, money and score |
| [Weapons](04-weapons.md) | Shop table, blast damage, what each weapon does |
| [Computer players](05-computer-players.md) | Aiming and shopping of the computer types |
| [Shots, guidance, weapon effects and land](06-shots-and-land.md) | A shot step by step, guidance, effects, how land is made |
| [Turns, keys, status bar, panels and shop](07-turns-and-screens.md) | Flow of a game, all keys, status bar, control panel, inventory, shop |
| [Play modes, teams, rankings and the end of the game](08-modes-teams-rankings.md) | Sequential, Synchronous, Simultaneous; teams; rankings; end of game |
| [Start-up, settings and main menu](09-startup-and-settings.md) | Start-up, command line, all menus with ranges |
| [Menus and dialogs: the toolkit](10-menu-toolkit.md) | How dialogs and widgets work |
| [Graphics, sky, text and pointer](11-graphics.md) | Video modes, palette, tanks, skies, text, pointer |
| [Sound, hardware access and libraries](12-sound-and-hardware.md) | PC speaker, timer, memory, Fastgraph |
| [The Borland runtime](13-borland-runtime.md) | The Borland library parts in the EXE |
| [Program modules and small helpers](14-modules.md) | Map of all code segments, small helpers, death effects |
| [Bugs in the original game](15-bugs.md) | 43 bugs in the original game |
| [Unused and hidden features](16-unused.md) | Hidden options, cut items, unused code, errors in the manual |
| [Not known or not tested](17-open-questions.md) | What is not known or not tested |
