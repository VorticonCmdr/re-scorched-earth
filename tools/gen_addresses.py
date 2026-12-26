#!/usr/bin/env python3
"""Writes web/crates/scorch-core/src/exe/addresses.rs: where the built-in data lies in SCORCH.EXE.

    gen_addresses.py            writes the file
    gen_addresses.py --check    fails if the file is not up to date
    gen_addresses.py --show M   prints the data of module M with its values (to find the name of a text)

Names and places come from the OBJ files and datamap.txt, which `rebuild.py check` proves against SCORCH.EXE; types
come from the definitions in src/. The file has no values: the port reads them from the player's SCORCH.EXE.
Texts and numbers that have no name in C get one: LIT_ and NUM_ with their number in the module."""
import bisect, math, os, re, struct, sys
import layout, omf, rebuild
DG = layout.DG; IMG = rebuild.IMG
OUT = os.path.join(rebuild.ROOT, "web", "crates", "scorch-core", "src", "exe", "addresses.rs")
SIZE = {"i16": 2, "u16": 2, "i32": 4, "u32": 4, "f32": 4, "f64": 8, "FarPtr": 4, "NearPtr": 2}
C = {"int": "i16", "unsigned int": "u16", "unsigned": "u16", "long": "i32", "unsigned long": "u32", "double": "f64", "float": "f32",
     "char": "Text", "signed char": "Text", "unsigned char": "Bytes"}


def source_types(path):
    """name -> Rust type, from the definitions in a module's source"""
    s = open(path, encoding="latin1").read()
    s = re.sub(r"/\*.*?\*/|//[^\n]*", lambda m: re.sub(r"[^\n]", " ", m.group()), s, flags=re.S)
    s = re.sub(r"\bunsigned (?!int|long|char)", "unsigned int ", s)
    res = {}
    if path.endswith(".asm"):
        for m in re.finditer(r"^(\w+)\s+LABEL\s+WORD", s, re.M):
            res[m[1]] = "i16"
        for m in re.finditer(r"^(\w+)\s+(D[BWDQ])\b", s, re.M | re.I):
            res[m[1]] = {"DB": "Bytes", "DW": "i16", "DD": "FarPtr", "DQ": "f64"}[m[2].upper()]
        return res
    for m in re.finditer(r"^(?!typedef|return)(?:extern\s+)?((?:static\s+|const\s+|struct\s+|unsigned\s+|signed\s+)*\w+)\s+([^;={}]*?)(=|;)", s, re.M):
        base = re.sub(r"\b(static|const|struct)\s+", "", m[1]).strip()
        for part in re.split(r",(?![^(]*\))", m[2]):
            n = re.search(r"\(\s*(?:far\s*)?\*\s*(\w+)\s*(?:\[[^\]]*\])*\s*\)\s*\(", part)
            if n:
                res[n[1]] = "FarPtr"; continue
            n = re.match(r"\s*([\*\s]|far\b)*(\w+)\s*((?:\[[^\]]*\])*)\s*$", part)
            if n:
                res[n[2]] = "FarPtr" if "*" in part else C.get(base, "Bytes")
        # `int a = 1, b = 2;` in one line
        line = s[m.start():s.index("\n", m.start())] if "\n" in s[m.start():] else s[m.start():]
        if m[3] == "=" and "{" not in line and '"' not in line:
            for n in re.finditer(r",\s*(\**)\s*(\w+)\s*=", line):
                res[n[2]] = "FarPtr" if n[1] else C.get(base, "Bytes")
    return res


def is_text(a):
    e = IMG.index(b"\0", DG + a)
    return all(c >= 0x20 or c in (7, 8, 9, 10, 13) for c in IMG[DG + a:e]), e - DG - a


def collect():
    """[(module, [(name, offset, type, count)])] in the order of the program"""
    lay = layout.Layout(IMG, None); res = []; missing = []
    for m, path in rebuild.modules():
        name = os.path.splitext(os.path.basename(path))[0]
        o = omf.Obj(open(os.path.join(rebuild.RB, m + ".OBJ"), "rb").read())
        lay.module(name, o); place = lay.place[name][0]
        if not place:
            continue
        seg = [i for i, s in enumerate(o.segs) if s["name"] == "_DATA"]
        pubs = sorted((off, n[1:] if n.startswith("_") else n) for n, si, off in o.pubs if si in seg)
        types = source_types(path); items = {}
        starts = [p for p, n in pubs]
        for k, (p, n) in enumerate(pubs):
            full = n if n in types else next((x for x in types if len(n) > 30 and x.startswith(n)), n)
            twin = any(x != full and x.upper() == full.upper() for x in types)     # glyph_A and glyph_a
            items[p] = [full.upper() + ("_SMALL" if twin and full[-1].islower() else ""), types.get(full)]          # names in OBJ files have 32 characters
        # places without a name that code or data refers to
        private = {}
        for r in o.refs:
            if r["kind"] == 2 or r["target"] not in seg or r["loc"] not in (1, 3, 5) or r["target"] is None:
                continue
            d = o.segs[r["seg"]]["data"]; at = r["at"]
            private.setdefault((struct.unpack_from("<H", d, at)[0] + r["disp"]) & 0xFFFF, []).append((r, d, at))
        end = place[1] - place[0]
        inside = lambda p: (k := bisect.bisect(starts, p)) and p < extent(pubs, k - 1, private, end, types)
        lit = num = 0
        for p in sorted(private):
            if p in items or p >= end or inside(p):
                continue
            text, n = is_text(place[0] + p)
            pushed = any(o.segs[r["seg"]]["name"].endswith("_TEXT") and d[at - 1] in (0x68, 0xB8, 0xBA, 0xBE, 0xBF) or r["loc"] == 3
                         for r, d, at in private[p])
            if text and pushed:
                items[p] = ["LIT_%02d" % lit, "Text"]; lit += 1
            else:
                items[p] = ["NUM_%02d" % num, "Bytes"]; num += 1
        order = sorted(items); rows = []
        for p, q in zip(order, order[1:] + [end]):
            n, t = items[p]
            if t is None:
                missing.append("%s: %s" % (name, n)); t = "Bytes"
            size = q - p if n not in LENGTH or t not in SIZE else LENGTH[n] * SIZE[t]
            if n.startswith("LIT_"):
                size = min(size, is_text(place[0] + p)[1] + 1)
            rows.append((n, place[0] + p, t, size // SIZE.get(t, 1)))
        res.append((name, rows))
    if missing:
        raise SystemExit("no definition found: " + ", ".join(missing))
    if lay.bad:
        raise SystemExit("not proven: %r" % lay.bad[:3])
    return res


def extent(pubs, k, private, end, types):
    """end of a named item: records and arrays are referred to in their middle, single numbers are not"""
    p, n = pubs[k]; nxt = pubs[k + 1][0] if k + 1 < len(pubs) else end
    t = types.get(n)
    if n in LENGTH and t in SIZE:
        return p + LENGTH[n] * SIZE[t]
    if ARRAY.get(n) or t in ("Text", "Bytes", None):
        return nxt if k + 1 < len(pubs) else ARRAY_END.get(n, nxt)
    return p + SIZE[t]


ARRAY = {}; ARRAY_END = {}; LENGTH = {}


def arrays():
    """names defined with [...], whose length is up to the next name"""
    for m, path in rebuild.modules():
        s = open(path, encoding="latin1").read()
        for x in re.finditer(r"\b(\w+)\s*\)?\s*\[", s):
            ARRAY[x[1]] = True
        # with all lengths in the source: texts may follow without a name of their own
        for x in re.finditer(r"^(?:unsigned |static )*\w+\s+(\w+)((?:\s*\[\d+\])+)\s*=", s, re.M):
            LENGTH[x[1].upper()] = LENGTH[x[1]] = math.prod(map(int, re.findall(r"\d+", x[2])))


def text(rows):
    s = ["// Generated by tools/gen_addresses.py. Do not edit.", "",
         "//! Places of the built-in data in DGROUP, one module for each C module, without values.", ""]
    for name, items in rows:
        used = sorted({t for n, a, t, c in items if t[0].isupper()})
        s.append("pub mod %s {" % name)
        s.append("    use crate::exe::{%s};" % ", ".join(["At"] + used) if used else "    use crate::exe::At;")
        s.append("")
        for n, a, t, c in items:
            s.append("    pub const %s: At<%s> = At::new(0x%04x, %d);" % (n, t, a, c))
        s += ["}", ""]
    return "\n".join(s[:-1]) + "\n"


def value(a, t, c):
    if t == "Text":
        return repr(bytes(IMG[DG + a:DG + a + min(c, 90)]).split(b"\0")[0].decode("cp437"))
    f = {"i16": "h", "u16": "H", "i32": "i", "u32": "I", "f32": "f", "f64": "d", "FarPtr": "I", "NearPtr": "H"}.get(t)
    if f:
        return " ".join(("%08x" if t == "FarPtr" else "%s") % v for v in struct.unpack_from("<%d%s" % (min(c, 8), f), IMG, DG + a))
    return IMG[DG + a:DG + a + min(c, 24)].hex()


if __name__ == "__main__":
    arrays(); rows = collect()
    if sys.argv[1:2] == ["--show"]:
        for name, items in rows:
            if name == sys.argv[2]:
                for n, a, t, c in items:
                    print("%04x %-28s %-7s %4d  %s" % (a, n, t, c, value(a, t, c)))
    else:
        new = text(rows)
        if sys.argv[1:2] == ["--check"]:
            old = open(OUT).read()
            sys.exit(0 if old == new else "addresses.rs is not up to date")
        os.makedirs(os.path.dirname(OUT), exist_ok=True); open(OUT, "w").write(new)
        print("%d modules, %d names" % (len(rows), sum(len(r) for n, r in rows)))
