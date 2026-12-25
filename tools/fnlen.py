#!/usr/bin/env python3
# fnlen.py SEG:OFF  -> prints true EXE function length = (next symbol in same seg) - off,
# or if last in seg, distance to the next function anywhere (segment end heuristic).
import sys,re
seg,off=sys.argv[1].split(':'); off=int(off,16); seg=seg.lower()
syms=[]
for ln in open('ghidra/game_symbols.txt'):
    m=re.match(r'F\|([0-9a-f]+):([0-9a-f]+)\|',ln)
    if m: syms.append((m.group(1).lower(),int(m.group(2),16)))
same=sorted(o for s,o in syms if s==seg)
nxt=[o for o in same if o>off]
if nxt:
    print("0x%x"%(nxt[0]-off)); 
else:
    print("LAST-IN-SEG (determine seg end from EXE); nearest-next none")
