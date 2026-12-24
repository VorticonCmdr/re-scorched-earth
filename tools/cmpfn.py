#!/usr/bin/env python3
"""Compare a compiled function's code bytes against the original EXE segment,
masking relocation sites found in the compiled .OBJ.

Usage: cmpfn.py OBJ TEXTSEG  ORIG_SEG:OFF  LEN  [MYOFF]
  OBJ        path to the compiled object
  TEXTSEG    name of the code segment in the OBJ (e.g. RANDOM_TEXT)
  ORIG       Ghidra seg:off of the function in SCORCH.EXE
  LEN        bytes to compare
  MYOFF      offset of the function within TEXTSEG (default 0)
"""
import sys, os
sys.path.insert(0, os.path.dirname(__file__))
import exe, omf

obj = omf.Obj(open(sys.argv[1], "rb").read())
segname = sys.argv[2]
seg = next(s for s in obj.segs if s["name"] == segname)
oseg, ooff = exe.parse_addr(sys.argv[3])
length = int(sys.argv[4], 0)
myoff = int(sys.argv[5], 0) if len(sys.argv) > 5 else 0

mine = bytes(seg["data"][myoff:myoff + length])
orig = exe.read(oseg, ooff, length)

ndiff = 0
lines = []
for i in range(length):
    masked = (myoff + i) in seg["fixups"]
    a = mine[i] if i < len(mine) else None
    b = orig[i]
    if masked:
        tag = "mask"
    elif a == b:
        tag = "   ."
    else:
        tag = ">>>>"; ndiff += 1
    lines.append("%04x %s  mine=%s orig=%02x" % (
        ooff + i, tag, ("%02x" % a) if a is not None else "--", b))

print("\n".join(lines))
print("---- %d unmasked diffs out of %d bytes (%d masked) ----" %
      (ndiff, length, len([i for i in range(length) if (myoff+i) in seg["fixups"]])))
sys.exit(1 if ndiff else 0)
