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
| [The program](01-program.md) | Compiler, Ghidra project, addresses |
| [File formats](02-file-formats.md) | Mountains, settings, prices, saved games, comments |
| [Physics](03-physics.md) | Flight, wind, walls, damage, shields, falling, money and score |
| [Weapons](04-weapons.md) | Shop table, blast damage, what each weapon does |
| [Computer players](05-computer-players.md) | Aiming and shopping of the computer types |
| [Bugs in the original game](06-bugs.md) | Seven bugs in the original game |
| [Not known or not tested](07-open-questions.md) | What is not known or not tested |
