"""Data check for rebuild.py: is every module's _DATA and _BSS the one of SCORCH.EXE?

datamap.txt says where each module's data lies. For each module
  * _DATA and _BSS must have exactly the length of their place, and follow the module
    before without a gap (as TLINK lays them out: in link order, aligned as the OBJ says)
  * every byte of _DATA that the linker does not fill in must be equal; the filled-in
    ones are checked by addresses.py like those in the code
  * public and private data must be referenced where it lies (uninitialized data has no
    bytes, so its place and size are what can be checked)
  * every data name of the game must be defined in exactly one module
"""
import os, re
import omf
DG = 0x4F380
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")


def span(t):
    return None if t == "-" else tuple(int(x, 16) for x in t.split("-"))


def table():
    """[(module, _DATA place, _BSS place)] in link order"""
    res = []
    for ln in open(os.path.join(ROOT, "tools", "datamap.txt")):
        if ln.strip() and ln[0] != "#":
            m, d, b = ln.split()[:3]
            res.append((m, span(d), span(b)))
    return res


def is_vtable(name):
    return re.fullmatch(r"@\w+@3", name) is not None


class Layout:
    def __init__(self, img, book):
        self.img, self.book = img, book
        self.map = table(); self.place = {m: (d, b) for m, d, b in self.map}
        self.bad = []           # (module, what)
        self.defs = {}          # name -> [(module, address)]
        self.objs = {}
        self.bytes = self.fixed = self.differ = 0

    def sections(self, name, o):
        """[(segment index, length, image address)] of _DATA, for addresses.py."""
        d, b = self.place.get(name, (None, None))
        return [(i, s["length"], DG + d[0]) for i, s in enumerate(o.segs) if s["name"] == "_DATA" and d]

    def module(self, name, o):
        self.objs[name] = o
        if name not in self.place:
            self.bad.append((name, "is not in datamap.txt")); return
        d, b = self.place[name]
        vt = sum(len(o.segs[i]["data"]) for i in o.virt if is_vtable(o.segs[i]["name"])) if name == "environment" else 0
        base = {}
        for i, s in enumerate(o.segs):
            if s["name"] not in ("_DATA", "_BSS"):
                continue
            at = d if s["name"] == "_DATA" else b
            n = s["length"]
            if not at:
                if n:
                    self.bad.append((name, "%s: %x bytes, but datamap.txt has none" % (s["name"], n)))
                continue
            base[i] = at[0]
            have = n + (vt if s["name"] == "_DATA" else 0)
            if at[1] - at[0] not in (have, have + (have & 1)):
                self.bad.append((name, "%s has %x bytes, the original %x" % (s["name"], have, at[1] - at[0])))
            if s["name"] == "_DATA":
                want = self.img[DG + at[0]:DG + at[0] + n]
                diff = [k for k in range(n) if k not in s["fixups"] and s["data"][k] != want[k]]
                self.bytes += n; self.fixed += len(s["fixups"]); self.differ += len(diff)
                if diff:
                    k = diff[0]
                    self.bad.append((name, "_DATA: %d bytes differ, first at %04x (+%x): %s, original %s" %
                                     (len(diff), at[0] + k, k, bytes(s["data"][k:k + 12]).hex(), want[k:k + 12].hex())))
        for n, si, off in o.pubs:
            if si in base:
                self.defs.setdefault(n, []).append((name, base[si] + off))

    def vtables(self):
        """C++ keeps one copy of a class's table: it follows the _DATA of its module."""
        for n, at in sorted(self.book.refs.items()):
            if not is_vtable(n[0]):
                continue
            for name, o in self.objs.items():
                for i in o.virt:
                    s = o.segs[i]
                    if s["name"] == n[0] and s["length"]:
                        for a in at:
                            want = self.img[a:a + s["length"]]
                            if any(s["data"][k] != want[k] for k in range(s["length"]) if k not in s["fixups"]):
                                self.bad.append((name, "table %s differs" % n[0]))
                        self.defs[n[0]] = [("environment", min(at) - DG)]

    def finish(self, whole):
        book = self.book
        self.vtables()
        # private data: the place that the code refers to
        for (m, sec), at in sorted(book.own.items()):
            if sec not in ("_DATA", "_BSS") or m not in self.place:
                continue
            want = self.place[m][sec == "_BSS"]
            wrong = sorted(x - DG for x in at if not want or x - DG != want[0])
            if wrong:
                self.bad.append((m, "%s is referenced as if it began at %s, not %s" %
                                 (sec, ", ".join("%04x" % x for x in wrong), "%04x" % want[0] if want else "-")))
        if not whole:
            return self.bad
        # the module's place follows from the lengths of those before it
        for k, sec in enumerate(("_DATA", "_BSS")):
            pos = None
            for row in self.map:
                m, at = row[0], row[1 + k]
                if m not in self.objs:
                    self.bad.append((m, "no such module")) if k == 0 else None
                    continue
                if not at:
                    continue
                if pos is not None and pos != at[0]:
                    self.bad.append((m, "%s begins at %04x, but the one before ends at %04x" % (sec, at[0], pos)))
                pos = at[1]
        lib = {n for names in book.rtl.values() for n in names}
        self.names = 0
        for (n, kind), at in sorted(book.refs.items()):
            a = min(at) - DG
            if kind != "data" or not at or n in lib or n in RUNTIME:
                continue
            self.names += 1
            d = self.defs.get(n, [])
            if len(d) != 1:
                users = sorted({s[0] for v in at.values() for s in v})
                self.bad.append((self.owner(a), "%s (%04x) is defined in %d modules (used by %s)" % (n, a, len(d), ", ".join(users))))
            elif d[0][1] != a:
                self.bad.append((d[0][0], "%s lies at %04x, the original has it at %04x" % (n, d[0][1], a)))
        for n, d in sorted(self.defs.items()):
            if len(d) > 1:
                self.bad.append((d[0][0], "%s is defined in %s" % (n, ", ".join(x[0] for x in d))))
        return self.bad

    def owner(self, a):
        for m, *ps in self.map:
            if any(p and p[0] <= a < p[1] for p in ps):
                return m
        return "?"


# data of the Borland library that the game's code refers to
RUNTIME = {"__stklen", "__streams", "__ctype"}
