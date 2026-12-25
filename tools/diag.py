#!/usr/bin/env python3
"""diag.py MODULE FUNCTION [N]: first N places where a function from the last
rebuild differs from the original at its symbol's address (see rebuild.py).
Resynchronises after an inserted or missing piece, so one fault is one line."""
import sys, os
import rebuild as R, omf
syms = R.symbols(); byname = {}
for a, (s, n) in syms.items(): byname.setdefault(n, a)
order = sorted(syms)


def norm_mine(o, si, a, b):
    s = o.segs[si]; d = s["data"]; out = []; i = a
    while i < b:
        if d[i] == 0x9A and (si, i + 1) in o.farptrs:
            k, t, _ = o.farptrs[(si, i + 1)]; out += ["CALL"] + ["ca"] * 4; i += 5; continue
        if i in s["fpfix"]:
            k = s["fpfix"][i]
            out += ["cd", "3d" if k == "FIWRQQ" else "%02x" % (0x34 + d[i + 1] - 0xD8) if k == "FIDRQQ" else "3c"]; i += 2; continue
        out.append("**" if i in s["fixups"] else "%02x" % d[i]); i += 1
    return out


def diag(mod, fn, addr=None, limit=12, quiet=False):
    m = next(m for m, p in R.modules() if os.path.splitext(os.path.basename(p))[0] == mod)
    o = omf.Obj(open(os.path.join(R.RB, m + ".OBJ"), "rb").read())
    n, a, b, si = next(f for f in R.functions(o) if f[0] == fn)
    x = addr if addr is not None else byname.get(fn)
    if x is None: return None
    nx = [q for q in order if q > x][0]
    mine = norm_mine(o, si, a, b); L = max(b - a, min(nx - x, b - a + 64)); raw = R.IMG[x:x + L]
    org = ["%02x" % c for c in raw]; res = []
    # align greedily with wildcards
    i = j = 0
    while i < len(mine) and j < len(org):
        if mine[i] == "CALL" and (org[j] == "9a" or org[j:j + 3] == ["90", "0e", "e8"]): i += 5; j += 5; continue
        if mine[i] == "**" or mine[i] == org[j]: i += 1; j += 1; continue
        best = None
        for di in range(0, 40):
            for dj in range(0, 40):
                if di + dj == 0: continue
                A = mine[i + di:i + di + 10]; B = org[j + dj:j + dj + 10]
                if len(A) == len(B) == 10 and all(p == "**" or p == q for p, q in zip(A, B)) and (best is None or di + dj < sum(best)): best = (di, dj)
            if best and di > sum(best): break
        if best is None: res.append((i, j, mine[i:i + 24], org[j:j + 24], "lost")); break
        res.append((i, j, mine[i:i + best[0]], org[j:j + best[1]], "")); i += best[0]; j += best[1]
    print("%s %s @%s mine=%d orig=%d: %d differences" % (mod, fn, syms[x][0], b - a, nx - x, len(res)))
    off0 = int(syms[x][0].split(":")[1], 16)
    if not quiet:
        for i, j, p, q, t in res[:limit]:
            print("   mine+%03x orig %04x  [%s] -> [%s] %s" % (i, off0 + j, " ".join(p), " ".join(q), t))
    return len(res)


if __name__ == "__main__":
    if len(sys.argv) > 2: diag(sys.argv[1], sys.argv[2], limit=int(sys.argv[3]) if len(sys.argv) > 3 else 40)
