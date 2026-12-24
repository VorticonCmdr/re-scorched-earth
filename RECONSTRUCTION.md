# Byte-exact source reconstruction

Goal: reconstruct C/C++/asm source that Borland C++ 4.0 recompiles into
`game/SCORCH.EXE` (415,456 bytes) byte-for-byte. This file describes the
toolchain, the verification harness and the per-module progress. The
reverse-engineering notes are in [`docs/`](docs/README.md).

## Toolchain

Borland C++ 4.00 (1993), **large model, 16-bit real mode**, from
`private/BORLANDC40.ISO`. Its tools (`BCC`, `TLINK`, `CPP`) are DPMI
protected-mode programs, so **emu2 cannot run them**; they run through the
**DOSBox MCP bridge** instead. Everything compiler-related lives under
`toolchain/` (gitignored):

- `toolchain/dos/` is the DOS `C:` drive: `BC4/BIN`, `BC4/INCLUDE`, `BC4/LIB`
  (copied from the ISO) and `WORK/` (build scratch).
- Mount it once per bridge session (`drive_mount C -> .../toolchain/dos`).
  Because `C:` is a host directory, write sources from the host and read
  `.obj`/logs back from the host; only execution goes through DOSBox.

**DOSBox caches the mounted directory.** After writing/changing files on the
host, re-issue `drive_mount C` to refresh the view (this resets the DOS cwd to
`C:\`, so `cd \WORK` again before compiling).

### Compiler flags

Baseline, confirmed byte-exact on the random module (`random_init`, `random_raw`):

```
BCC -c -ml -N <file>.c
```

- `-ml` large model, `-N` stack-overflow checking (the original has the check
  in every function: `cmp [5f38:519a],sp; ja +5; lcall far __stkcheck`).
- `-Oe` (global register allocation) is **wrong**: it rewrites `random_raw`
  into 60 byte-diffs. `-O2` left the sample functions unchanged. The exact
  optimization set is still being pinned down as more functions are matched.
- Default FP is the emulator (`int 34h`-`3Dh`), matching the shipped EXE.

## Address mapping

Ghidra addresses are `seg:off` with the load image based at segment `0x1000`.
The MZ header is `0x6A00` bytes, so:

```
file_offset = (seg - 0x1000) * 16 + off + 0x6A00
```

## Verification harness (`tools/`)

- `exe.py` -- extract original bytes / 16-bit disassembly for any `seg:off`.
  `exe.py dis 3bf9:0099 0x5e`, `exe.py bytes ...`, `exe.py faddr ...`.
- `omf.py` -- parse a BC4 `.OBJ`: per-segment emitted bytes + the byte offsets
  covered by FIXUPP relocations (which must be masked when comparing).
- `cmpfn.py OBJ TEXTSEG ORIG_SEG:OFF LEN [MYOFF]` -- byte-compare a compiled
  function against the original, masking relocation sites. Prints every byte
  and an unmasked-diff count; exits non-zero if any unmasked diff remains.

Relocation sites differ between an isolated compile and the linked original
(globals sit at different offsets, far-call targets differ), so they are
masked; **every non-relocation byte must match exactly.**

### Workflow for one function

1. Read its disassembly: `python3 tools/exe.py dis <seg:off> <len>`.
2. Write C in `toolchain/dos/WORK/<F>.C` (globals from `ghidra/game_symbols.txt`).
3. `drive_mount C` (refresh), `cd \WORK`, compile via a batch, wait for `CCDONE`.
4. `python3 tools/cmpfn.py WORK/<F>.OBJ <F>_TEXT <seg:off> <len>`.
5. Iterate on the C until 0 unmasked diffs; keep functions in source in the
   original segment order so a whole-module compile lines up too.

## Progress

| Module (seg) | Functions | Status |
|---|---|---|
| random (`3bf9`) | 8 | 5/8 byte-exact: `random_init`, `random_raw`, `random_unit`, `pick_weighted`, `normalize_weights`. TODO: `random_gauss`, `random_direction`, `random_below` |

Codegen rules learned: a trailing explicit `return;` in a void function emits a
dead second epilogue (`leave; retf`); value-returning functions get it anyway.
FP is the Borland emulator (INT 34h-3Dh = ESC D8-DF); `tools/exe.py disfp`
translates it back. Float constants: `rand()` is divided by `32767.0f`
(RAND_MAX), the R250 word by `65535.0f`.

Verify as a **whole translation unit**, not isolated functions: BC4's register
allocation depends on TU context (`random_init` compiled alone was 143 bytes;
in the module, with `random_raw` present, it is the exact 149).

Everything else: not started. ~90 game/library modules remain. The data
segment (`5f38`, DGROUP) is one shared layout: to reproduce relocations in a
fully linked EXE, every global across all modules must land at its original
offset, so global declarations and their order are part of the task, not just
code. Per-function/-module byte matching (masking relocations) is the unit of
progress until enough modules exist to attempt a full link.
