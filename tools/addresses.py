"""Address check for rebuild.py: does every address that the linker fills in lead
to the thing that the source names?

rebuild.py masks these words when it compares the code. Here each of them is taken
from the OBJ (name + displacement) and from SCORCH.EXE (the address), and

  * a name must lead to one place, and a place must have one name
  * a function's name must be the public name that src/ gives the function there
  * a runtime function must be one that Borland's library has there (rtl.txt)
  * a name must agree with ghidra/game_symbols.txt; a C++ member or operator has
    another name there, and cxxnames.txt pairs the two
  * the segment word must be the segment of that place
  * code addresses inside the module (jump tables, exception tables) must lie where
    the module's own code lies

Module-private data (string literals, static variables) has no name in the OBJ. If a
module's section does not lie in one piece, private_gaps() lists the pieces: that is
an error in the module's data (layout.py), not in a name.
"""
import os, re, struct
import omf
DG = 0x4F380                    # DGROUP is segment 4f38 of the image (5f38 in Ghidra)
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")


def tables():
    rtl = {}
    for ln in open(os.path.join(ROOT, "tools", "rtl.txt")):
        a, n = ln.split("|")[:2]
        rtl.setdefault(int(a, 16), set()).add(n)
    cxx = {}
    for ln in open(os.path.join(ROOT, "tools", "cxxnames.txt")):
        if ln.strip() and ln[0] != "#":
            at, listed, public = ln.split()[:3]
            s, o = at.split(":")
            cxx[(int(s, 16) - 0x1000) * 16 + int(o, 16)] = (listed, public)
    data = {}
    for ln in open(os.path.join(ROOT, "ghidra", "game_symbols.txt")):
        if ln.startswith("G|"):
            q = ln.rstrip("\n").split("|")
            data[DG + int(q[1], 16)] = q[3]
    return rtl, cxx, data


class Addresses:
    def __init__(self, img, syms, plain):
        self.img, self.syms, self.plain = img, syms, plain
        self.rtl, self.cxx, self.data = tables()
        self.defs = {}          # address -> full public name of the function in src/
        self.refs = {}          # (name, "code" | "data") -> {address: [(module, function, offset)]}
        self.segs = []          # segment words: (name, value, site)
        self.offs = []          # offset words of names that may be functions
        self.own = {}           # (module, section) -> {base: [site]}
        self.bad = []
        self.copies = {}        # inline function -> {module: [failures]}
        self.linkage = set()    # C name against C++ name of the same function
        self.count = 0

    def word(self, x):
        return struct.unpack_from("<H", self.img, x)[0]

    def module(self, name, o, placed, data=()):
        """data: (segment, length, image address) of the module's _DATA.
        placed: (segment, start, end, image address, function, full public name, inline).

        An inline virtual function is in the OBJ of every module that uses its class, and
        the linker keeps one copy: only that copy's own code addresses can be right."""
        pubs = {}
        for n, si, off in o.pubs:
            pubs.setdefault(si, []).append((off, n))
        for si, a, b, x, fn, full, inline in placed:
            self.defs[x] = full
            if inline:
                self.copies.setdefault(x, {}).setdefault(name, [])
        placed = placed + [(si, 0, n, x, "_DATA", None, False) for si, n, x in data]
        code = [t for t in placed if t[5]]
        for r in o.refs:
            if r["target"] in omf.FP_SECOND:
                continue
            for si, a, b, x, fn, full, inline in placed:
                if si == r["seg"] and a <= r["at"] < b:
                    break
            else:
                continue
            self.count += 1
            bad = self.copies[x][name] if inline else self.bad
            i = r["at"]; e = x + i - a; d = o.segs[si]["data"]; site = (name, fn, i - a)
            add = (struct.unpack_from("<H", d, i)[0] + r["disp"]) & 0xFFFF
            loc = r["loc"]
            if loc == 3:                                # far pointer
                if fn != "_DATA" and d[i - 1] == 0x9A and self.img[e - 1] != 0x9A:    # call made near by TLINK
                    got = e + 4 + struct.unpack_from("<h", self.img, e + 2)[0]
                else:
                    got = self.word(e + 2) * 16 + self.word(e)
                    self.segs.append((r, self.word(e + 2), site))
            elif loc in (1, 5):                         # offset
                got = self.word(e)
                if r["rel"]:
                    got = (got + e + 2) & 0xFFFF
            elif loc == 2:                              # segment
                self.segs.append((r, self.word(e), site))
                t = r["target"]
                if r["kind"] != 2:
                    text = t is not None and o.segs[t]["name"].endswith("_TEXT")
                    want = {self.para(y) for s, p, q, y, f, u, v in code if s == t} if text else {0x4F38}
                    if self.word(e) not in want:
                        bad.append("segment %04x in %s:%s+%x is not that of its own %s" %
                                        ((self.word(e),) + site + ("code" if text else "data",)))
                continue
            else:
                self.bad.append("unknown fixup type %d in %s:%s+%x" % ((loc,) + site)); continue
            if r["kind"] == 2:
                if loc == 3:
                    self.refs.setdefault((r["target"], "code"), {}).setdefault(got - add, []).append(site)
                else:
                    self.offs.append((r["target"], (got - add) & 0xFFFF, site))
                continue
            t = r["target"]
            sec = o.segs[t]["name"] if t is not None else "DGROUP"
            if sec.endswith("_TEXT"):                   # code address in the module itself
                near = {(y - p - 16 * self.para(y)) & 0xFFFF for s, p, q, y, f, u, v in code if s == t}
                far = {y - p for s, p, q, y, f, u, v in code if s == t}
                if (got - add not in far) if loc == 3 else ((got - add) & 0xFFFF not in near):
                    bad.append("code address %x (%s+%x) in %s:%s+%x is not in its own module" %
                                    ((got, sec, add) + site))
                continue
            named = [(p, n) for p, n in pubs.get(t, []) if p == add]    # else perhaps a static one
            base = got - add if loc == 3 else DG + ((got - add) & 0xFFFF)
            self.own.setdefault((name, sec), {}).setdefault(base, []).append(site + (add,))
            if named:                                   # public data of the module itself
                p, n = max(named)
                self.refs.setdefault((n, "data"), {}).setdefault(base + p, []).append(site)

    def para(self, x):
        """Segment (of the image) of the listed function at x."""
        return int(self.syms[x][0][:4], 16) - 0x1000

    def finish(self):
        """Returns the list of failures."""
        out = self.bad
        for x, mods in self.copies.items():
            if all(mods.values()):
                out += min(mods.values(), key=len)
        fn = {}                                         # public name -> address of a function
        for x, n in self.defs.items():
            fn.setdefault(n, x); fn.setdefault("_" + self.plain(n), x)
        for x, names in self.rtl.items():
            for n in names:
                fn.setdefault(n, x)
        seg_of = {x: int(at[:4], 16) - 0x1000 for x, (at, n) in self.syms.items()}
        called = {n for n, kind in self.refs if kind == "code"}
        far = {}                                        # names of code that is not called here
        for r, val, site in self.segs:
            if r["kind"] == 2 and val != 0x4F38 and r["loc"] == 2:
                far.setdefault(r["target"], set()).add(val)
        for name, off, site in self.offs:
            if name in far and name not in called and name not in fn and "_" + self.plain(name) not in fn:
                for v in far[name]:
                    self.refs.setdefault((name, "code"), {}).setdefault(v * 16 + off, []).append(site)
        for name, off, site in self.offs:
            far = self.refs.get((name, "code"), {})
            x = next(iter(far), None) or fn.get(name) or fn.get("_" + self.plain(name))
            if name.startswith("@$xt$"):                # type information, in a code segment
                segs = {v for r, v, t in self.segs if r["target"] == name}
                if x is None or off not in {x - 16 * v for v in segs}:
                    out.append("%s: offset %04x in %s:%s+%x is not that type's" % ((name, off) + site))
            elif x is not None:                         # the offset of a function
                if off != (x - 16 * seg_of.get(x, 0)) & 0xFFFF:
                    out.append("%s: offset %04x in %s:%s+%x is not that function's" % ((name, off) + site))
            else:
                self.refs.setdefault((name, "data"), {}).setdefault(DG + off, []).append(site)
        for r, val, site in self.segs:
            name = r["target"]
            if r["kind"] != 2:
                continue
            x = next(iter(self.refs.get((name, "code"), {})), None) or fn.get(name) or fn.get("_" + self.plain(name))
            if name.startswith("@$xt$"):
                continue                                # its offset was checked with it
            want = {0x4F38} if x is None else {seg_of[x]} if x in seg_of else {0} if x < 0xAF70 else {val}
            if val not in want:
                out.append("%s: segment %04x in %s:%s+%x is not its segment" % ((name, val) + site))
        place = {}
        self.two = 0
        for (name, kind), at in sorted(self.refs.items()):
            if len(at) > 1:
                self.two += 1
                out.append("TWO PLACES %s: %s" % (name, "; ".join(
                    "%s x%d (%s)" % (self.show(a), len(s), ", ".join(sorted({"%s:%s" % t[:2] for t in s})[:3]))
                    for a, s in sorted(at.items(), key=lambda z: -len(z[1])))))
            for a in at:
                place.setdefault(a, set()).add(name)
        for a, names in sorted(place.items()):
            self.judge(a, names, out)
        for x, full in sorted(self.defs.items()):       # the functions of src/ against the list
            listed = self.syms[x][1]
            if x in self.cxx:
                if self.cxx[x] != (listed, full):
                    out.append("LIST %s: %s is %s, but cxxnames.txt pairs %s with %s" % ((self.syms[x][0], listed, full) + self.cxx[x]))
            elif self.plain(full) != listed:
                out.append("LIST %s: %s is %s in src/" % (self.syms[x][0], listed, full))
        for x in self.cxx:
            if x not in self.defs:
                out.append("cxxnames.txt: no function at %x" % x)
        self.names = sum(t.startswith(("LIST", "NAME", "TWO NAMES")) for t in out)
        return out

    def judge(self, a, names, out):
        full = self.defs.get(a)
        users = lambda n: ", ".join(sorted({s[0] for k in ("code", "data") for s in self.refs.get((n, k), {}).get(a, [])}))
        if full:                                        # a function of the game
            member = a in self.cxx
            for n in names:
                if n != full and (member or self.plain(n) != self.plain(full)):
                    out.append("NAME %s is %s (in %s)" % (n, full, users(n)))
                elif n != full:
                    self.linkage.add((n, full))
            return
        if a in self.rtl:                               # the Borland runtime
            for n in names:
                if n not in self.rtl[a]:
                    if "_" + self.plain(n) in self.rtl[a]:
                        self.linkage.add((n, "_" + self.plain(n)))
                    else:
                        out.append("NAME %s is %s (in %s)" % (n, "/".join(sorted(self.rtl[a])), users(n)))
            return
        if a in self.syms:                              # Fastgraph
            listed = re.sub("^lib_", "", self.syms[a][1])
            for n in names:
                if self.plain(n) != listed:
                    out.append("NAME %s is %s (in %s)" % (n, listed, users(n)))
                elif not n.startswith("_"):
                    self.linkage.add((n, "_" + listed))
            return
        if a < DG and not all(n.startswith("@$xt$") for n in names):
            out.append("NAME %s: no known function at %x" % ("/".join(sorted(names)), a))
            return
        if len({self.plain(n) for n in names}) > 1:
            out.append("TWO NAMES at %s: %s" % (self.show(a), "; ".join("%s (%s)" % (n, users(n)) for n in sorted(names))))
        if a in self.data:
            for n in names:
                if self.plain(n) != re.sub("^lib_", "", self.data[a]):
                    out.append("LIST %s: %s in src/ (%s)" % (self.show(a), n, users(n)))

    def show(self, a):
        if a >= DG:
            return "5f38:%04x%s" % (a - DG, " " + self.data[a] if a in self.data else "")
        return "%s %s" % self.syms[a] if a in self.syms else "%05x" % a

    def private_gaps(self):
        """[(module, section, [(base, number of references, lowest, highest offset)])]"""
        res = []
        for (m, sec), at in sorted(self.own.items()):
            if len(at) > 1:
                res.append((m, sec, [(b - DG, len(s), min(t[3] for t in s), max(t[3] for t in s))
                                     for b, s in sorted(at.items())]))
        return res
