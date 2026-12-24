# The program

| | |
|---|---|
| Language | C++ and C, with some assembler |
| Tools | Borland C++ 4.0, Turbo Assembler 3.0 |
| Memory model | Large, 16-bit real mode |
| Floating point | Borland's emulator, so an FPU is used only if present |

`ghidra/scorched.gpr` is the named project. `ghidra/game_symbols.txt` lists every game name with the reason for it.

The names can be rebuilt with the scripts in `ghidra/`. Order: `FixBorlandFp`, `ApplyBc4Symbols`, `ApplyBc4Signatures`, `ApplyGameSymbols`.

**Live address in DOSBox:** Ghidra segment − 0x1000 + load segment. In my sessions the load segment was 0x1f5, which puts the data segment at 0x512d. It depends on what else is loaded.

## Coverage

| Functions | Count |
|---|---|
| Borland library, identified by exact matching | 214 |
| All others: game, author's library, Fastgraph, more Borland code | 1,119 |

All have a name and an explanation. About 20 entries in the Ghidra project are not real functions but pieces of a neighbour; their notes say so.
