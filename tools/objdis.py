#!/usr/bin/env python3
"""objdis.py FILE.OBJ: disassemble the code segments of an OBJ (relocations as 0)."""
import sys, re, capstone, omf
o = omf.Obj(open(sys.argv[1], "rb").read())
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_16)
for i, s in enumerate(o.segs):
    if not s["name"].endswith("_TEXT") or not s["length"]:
        continue
    b = bytes(s["data"]); at = {off: n for n, k, off in o.pubs if k == i}; p = 0
    while p < len(b):
        if p in at: print("==", at[p])
        q = p + 1 if b[p] == 0x9b else p          # fwait + ESC
        ins = next(md.disasm(b[q:q + 16], q), None)
        n = ins.size if ins else 1
        print("%04x %s" % (p, "%-8s %s" % (ins.mnemonic, ins.op_str.replace("word ptr", "w").replace("byte ptr", "b")) if ins else "db %02x" % b[q]))
        p = q + n
