#!/usr/bin/env python3
"""fdis.py SEG:OFF...: disassemble whole functions, naming calls and globals."""
import sys, re, struct
import rebuild as R, exe
syms = R.symbols(); order = sorted(syms); G = {}
for l in open(R.ROOT + "/ghidra/game_symbols.txt"):
    if l.startswith("G|"):
        f = l.split("|"); G[int(f[1], 16)] = f[3]
for arg in sys.argv[1:]:
    seg, off = exe.parse_addr(arg); x = (seg - 0x1000) * 16 + off
    n = next(q for q in order if q > x) - x
    print("\n== %s %s, %d bytes" % (arg, syms.get(x, ("", "?"))[1], n))
    for l in exe.disasm_fp(seg, off, n).split("\n"):
        l = re.sub(r"^\w+:", "", l).replace("word ptr ", "w ").replace("byte ptr ", "b ").replace("   ; emu", "")
        l = re.sub(r"^(\w+)\s+\S+\s+", r"\1 ", l)
        m = re.search(r"lcall\s+(\w+), (\w+)$", l); c = ""
        if m: c = syms.get(int(m[1], 0) * 16 + int(m[2], 0), ("", ""))[1]
        m = re.search(r" call\s+0x(\w+)$", l) or re.match(r"\w+ call\s+0x(\w+)$", l)
        if m: c = syms.get((seg - 0x1000) * 16 + int(m[1], 16), ("", ""))[1]
        for h in re.findall(r"\[(0x\w+)\]", l): c += " " + G.get(int(h, 16), "")
        if "0xa2ce" in l or "0x519a" in l: continue
        print(l + (" ; " + c.strip() if c.strip() else ""))
