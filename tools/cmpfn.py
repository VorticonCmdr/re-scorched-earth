#!/usr/bin/env python3
"""Compare a compiled function's code bytes against the original EXE segment,
masking relocation sites found in the compiled .OBJ.

Inline FP opcodes are relocation sites too (TLINK rewrites `9b <ESC>` to
`cd <int>`), but they are checked, not masked: the ESC byte selects float,
double or int operands, so a wrong operand type must show up as a diff.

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

def fp_expected(off):
    """{position: (value, mask)} the EXE must hold for the FP fixup at `off`."""
    d = seg["data"]
    kind = seg["fpfix"][off]
    if kind == "FIWRQQ":                        # 90 9b -> cd 3d (lone FWAIT)
        return {off: (0xCD, 0xFF), off + 1: (0x3D, 0xFF)}
    if kind == "FIDRQQ":                        # 9b ESC -> cd 34+n
        return {off: (0xCD, 0xFF), off + 1: (0x34 + d[off + 1] - 0xD8, 0xFF)}
    # segment override: 9b <seg> ESC -> cd 3c ESC (top two bits hold the segment)
    return {off: (0xCD, 0xFF), off + 1: (0x3C, 0xFF), off + 2: (d[off + 2], 0x3F)}


fp = {}
for o in seg["fpfix"]:
    fp.update(fp_expected(o))

ndiff = 0
lines = []
for i in range(length):
    masked = (myoff + i) in seg["fixups"]
    a = mine[i] if i < len(mine) else None
    b = orig[i]
    if (myoff + i) in fp:
        want, bits = fp[myoff + i]
        a = want
        if (want ^ b) & bits:
            tag = ">>>>"; ndiff += 1
        else:
            tag = "  fp"
    elif masked:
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
