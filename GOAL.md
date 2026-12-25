# Goal

Paste this at the start of a session to continue the work without re-explaining.

---

Continue the byte-exact source reconstruction of Scorched Earth 1.5. The goal is
C/C++ source that Borland C++ 4.0 recompiles into game/SCORCH.EXE (415,456 bytes)
byte-for-byte, module by module.

Before doing anything: recall project memory, and read RECONSTRUCTION.md and
docs/README.md. They cover the toolchain, harness, flag findings, workflow, and
the progress tracker. Key points that are easy to get wrong:

- Compile via the DOSBox MCP bridge, NOT emu2 (BC4's tools are DPMI; emu2 can't
  run them). Start the bridge if needed, mount C: -> toolchain/dos, and remount
  to refresh after editing host files (remount resets cwd to C:\).
- Baseline flags: BCC -c -ml -a -N -v. Verify per whole translation unit (not isolated
  functions) — BC4 register allocation depends on TU context. Keep functions in
  original segment order.
- Harness in tools/: exe.py (original bytes/disasm), omf.py (.OBJ bytes+relocs),
  cmpfn.py (byte-compare masking relocations). Reconstructed source goes in src/.
- Disassemble with capstone; function list/semantics are in ghidra/game_symbols.txt
  and docs/. The scorched Ghidra project is not open — don't hijack the mm2 one.

Work loop: pick the next unfinished function/module from RECONSTRUCTION.md's tracker,
reconstruct it to 0 unmasked diffs with cmpfn.py, update src/ + the tracker, and
commit when a module (or a meaningful batch) is verified. Commit finished work
without asking. Flag genuine blockers or scope decisions; otherwise keep going.
