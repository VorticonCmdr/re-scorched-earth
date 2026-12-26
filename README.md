# Scorched Earth, rebuilt

**Play it: https://vorticoncmdr.github.io/re-scorched-earth/**

Scorched Earth 1.5 ("The Mother of All Games", Wendell Hicken, 1995), the DOS artillery game, taken apart and put together again:

- **The source code.** C, C++ and assembler that Borland C++ 4.0 and Turbo Assembler turn into the same machine code as in `SCORCH.EXE`:
  862 functions, 244,881 bytes, 0 differences. The data matches too. Linking a complete EXE from it is not done; the original Fastgraph
  library would be needed for that.
- **The port.** The whole game in Rust and WebAssembly, function by function, for the browser. It reads the original files as they are,
  runs at the speed of a 486DX2-66, and keeps the original's faults. It is compared with the original program, picture by picture.
- **The notes.** How the game works inside: physics, weapons, computer players, file formats, hidden features and 43 bugs.

## Folders

| | |
|---|---|
| [`web/`](web/README.md) | The port: how to run, build, test and deploy it, and where it differs from DOS |
| [`src/`](src) | The reconstructed source code |
| [`docs/`](docs/README.md) | How the game works inside |
| [`tools/`](tools) | Checks of the source against the EXE, and the "oracle" that runs the original code to test the port |
| [`RECONSTRUCTION.md`](RECONSTRUCTION.md) | How the source was reconstructed, with the state of each module |
| [`port-plan.md`](port-plan.md) | Plan and results of the port |

The game's files, the compilers and the Ghidra project are not in this repository.

## Run it yourself

Put the files of the shareware version 1.5 into `game/` (`SCORCH.EXE` has 415,456 bytes, June 1995). You need Node.js, Rust and `clang`;
[`web/README.md`](web/README.md) lists the tools.

```
cd web
npm install
npm run dev          # http://localhost:5173
```

Without the files in `game/` the page asks for them.

## Rights

Scorched Earth is copyright (c) 1991-1995 Wendell Hicken. This is an unofficial project, not connected with the author. The page comes with
the complete, unchanged shareware package, which its manual invites people to share; the shareware reminders are still there. The
reconstructed source and the port are derived from the game, and this repository grants no licence for them.
