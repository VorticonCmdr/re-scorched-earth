#!/usr/bin/env python3
"""Fresh rebuild check of every module in src/.

    rebuild.py stage [module...]
                              copy src/* to toolchain/dos/RB, delete old OBJs,
                              write RB\\ALL.BAT (run it in DOSBox: cd \\RB, ALL.BAT)
    rebuild.py check [-v] [-p] [module...]
                              -p: also list the module-private data that is not in
                              place yet, and the names for the link stage

`check` takes function starts from the OBJ's public symbols, finds each function
in SCORCH.EXE by its bytes, and requires the match to start at a known function
and to end where the next one starts. Differences that TLINK makes are checked,
not ignored:
  * a far call to the same segment must be `90 0e e8 rel16` or `9a`->near form
    with the right target
  * `9b <ESC>` must be the matching `cd 34..3d`
Relocated words are masked there, and then checked by addresses.py: each name must
lead to the one place that carries it in SCORCH.EXE. A wrong name counts as a
failure (ADR), as does different code (BAD); the exit status is 1 for either. Every module is built with -a (word alignment),
which pads jump tables, unless its build line says -a-.
"""
import sys, os, re, struct, glob, shutil
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
sys.path.insert(0, os.path.join(ROOT, "tools"))
import omf, exe, addresses, layout
RB = os.path.join(ROOT, "toolchain", "dos", "RB")
SRC = sorted(glob.glob(os.path.join(ROOT, "src", "*.c")) +
             glob.glob(os.path.join(ROOT, "src", "*.cpp")) +
             glob.glob(os.path.join(ROOT, "src", "*.asm")))
IMG = open(exe.EXE, "rb").read()[exe.HDR:]


def modules():
    return [("M%03d" % i, p) for i, p in enumerate(SRC)]


def flags(path):
    m = re.search(r"BCC((?: -\S+)+)", open(path, encoding="latin1").read())
    f = m.group(1).split() if m else ["-c", "-ml", "-N", "-v"]
    f = [x.rstrip(".") for x in f if x != "-a"]
    if "-a-" not in f:
        f.append("-a")
    return [x for x in f if not x.startswith(("-I", "-w"))] + ["-w-"]


def stage(only=()):
    """All modules into a fresh directory, or only the named ones again."""
    if only:
        for f in ("DONE.TXT", "ALL.TXT"):
            if os.path.exists(os.path.join(RB, f)):
                os.remove(os.path.join(RB, f))
    else:
        shutil.rmtree(RB, ignore_errors=True)
        os.makedirs(RB)
    bat = ["@echo off", "set PATH=C:\\BC4\\BIN"]
    for h in glob.glob(os.path.join(ROOT, "src", "*.h")):
        shutil.copy(h, os.path.join(RB, os.path.basename(h).upper()))
    n = 0
    for m, p in modules():
        if only and os.path.splitext(os.path.basename(p))[0] not in only:
            continue
        n += 1
        if os.path.exists(os.path.join(RB, m + ".OBJ")):
            os.remove(os.path.join(RB, m + ".OBJ"))
        if p.endswith(".asm"):
            shutil.copy(p, os.path.join(RB, m + ".ASM"))
            bat.append("C:\\TASM\\TASM /mx %s.ASM >> ALL.TXT" % m)
            continue
        ext = ".CPP" if p.endswith(".cpp") else ".C"
        shutil.copy(p, os.path.join(RB, m + ext))
        bat.append("BCC %s -IC:\\BC4\\INCLUDE %s%s >> ALL.TXT" % (" ".join(flags(p)), m, ext))
    bat.append("echo RBDONE > DONE.TXT")
    open(os.path.join(RB, "ALL.BAT"), "wb").write(("\r\n".join(bat) + "\r\n").encode())
    print("staged", n, "modules")


UNLISTED = ("4f19:17d0",)        # dialog_ok: found later, not in the list of 861


def symbols():
    out = {}
    for ln in open(os.path.join(ROOT, "ghidra", "game_symbols.txt")):
        m = re.match(r"F\|([0-9a-f]+):([0-9a-f]+)\|([^|\n]*)", ln)
        if m and not re.search(r"not a (real )?function", ln):
            seg, off = int(m.group(1), 16), int(m.group(2), 16)
            out[(seg - 0x1000) * 16 + off] = ("%04x:%04x" % (seg, off), m.group(3))
    # code without an entry in the symbol file (reached only through a vector)
    out[(0x4b59 - 0x1000) * 16] = ("4b59:0000", "timer_isr")
    out[(0x31e6 - 0x1000) * 16 + 0x12e] = ("31e6:012e", "kb_isr")
    # code behind the jump table of dialog_run
    out[(0x4f19 - 0x1000) * 16 + 0x17d0] = ("4f19:17d0", "dialog_ok")
    return out


OPERATORS = {"rplu": "bigint_add_assign", "rmul": "bigint_mul_assign", "rdiv": "bigint_div_assign",
             "add": "bigint_add", "sub": "bigint_sub", "mul": "bigint_mul", "div": "bigint_div",
             "lss": "bigint_less", "gtr": "bigint_greater", "asg": "bigint_assign"}


def plain(n):
    """C name of a public symbol: _name, or the C++ form @name$q..."""
    m = re.match(r"@(?:\w+@)?\$b(\w+)\$q", n)
    if m and m.group(1) in ("ctr", "dtr"):
        return n                    # a constructor or destructor: the class matters
    if m and m.group(1) == "asg":       # the class and the argument type matter
        cls = n[1:n.index("@", 1)]
        return "bigint_set_long" if n.endswith("$ql") else "%s_assign" % cls.lower()
    if m:
        return OPERATORS.get(m.group(1), "operator_" + m.group(1))
    m = re.match(r"@(?:\w+@)?([^$@]+)\$", n)
    return m.group(1) if m else n.lstrip("_")


def functions(o, full=False):
    """(name, start, end, segment index) of each public function."""
    res = []
    for si, s in enumerate(o.segs):
        if not s["name"].endswith("_TEXT"):
            continue
        ps = sorted((off, n) for n, i, off in o.pubs if i == si)
        for k, (off, n) in enumerate(ps):
            res.append((n if full else plain(n), off, ps[k + 1][0] if k + 1 < len(ps) else s["length"], si))
    return res


def pattern(o, si, a, b):
    """Regex for bytes a..b, and the calls whose target must be checked:
    [(offset in segment, 'far-near' | 'far-ext' | 'near', public name)]."""
    s = o.segs[si]; d = s["data"]
    pub = {n: off for n, i, off in o.pubs if i == si}; at = {v: k for k, v in pub.items()}
    out = []; calls = []; i = a
    while i < b:
        if d[i] == 0x9A and (si, i + 1) in o.farptrs:
            kind, tgt, disp = o.farptrs[(si, i + 1)]
            if kind == 0 and tgt == si:
                tgt = at.get(disp + struct.unpack_from("<H", d, i + 1)[0], "?")
            if tgt in pub:
                out.append(b"\x90\x0e\xe8.."); calls.append((i, "far-near", tgt))
            else:       # the callee may be a function of this module that is not written yet
                out.append(b"(?:\x9a....|\x90\x0e\xe8..)"); calls.append((i, "far-ext", tgt))
            i += 5; continue
        if d[i:i + 2] == b"\x0e\xe8" and i + 4 <= b:
            t = (i + 4 + struct.unpack_from("<h", d, i + 2)[0]) & 0xFFFF
            if t in at:
                out.append(b"\x0e\xe8.."); calls.append((i, "near", at[t])); i += 4; continue
        if i in s["fpfix"]:
            k = s["fpfix"][i]
            if k == "FIWRQQ":
                out.append(b"\xcd\x3d"); i += 2
            elif k == "FIDRQQ":
                out.append(b"\xcd" + re.escape(bytes([0x34 + d[i + 1] - 0xD8]))); i += 2
            else:
                lo = d[i + 2] & 0x3F
                out.append(b"\xcd\x3c[" + b"".join(b"\\x%02x" % (lo | h) for h in (0, 0x40, 0x80, 0xC0)) + b"]"); i += 3
            continue
        out.append(b"." if i in s["fixups"] else re.escape(bytes([d[i]])))
        i += 1
    return b"".join(out), calls


def owns_table(end, nxt):
    """True if the bytes end..nxt are the exception table of the function at nxt."""
    m = re.search(rb"\xb8..\xbb(..)\x9a\x25\x2d", IMG[nxt:nxt + 48], re.S)
    if not m:
        return False
    t = struct.unpack("<H", m.group(1))[0]
    return any((nxt - k - t) % 16 == 0 for k in range(1, nxt - end + 1))


def type_info(o, x):
    """True if the type information of a class of this module lies at x."""
    for si, s in enumerate(o.segs):
        if s["name"].startswith("@$xt$") and s["length"]:
            pat = b"".join(b"." if i in s["fixups"] else re.escape(bytes([c])) for i, c in enumerate(s["data"]))
            if re.match(pat, IMG[x:x + s["length"]], re.S):
                return True
    return False


def check(only, verbose, private=False):
    syms = symbols(); addrs = sorted(syms)
    book = addresses.Addresses(IMG, syms, plain)
    data = layout.Layout(IMG, book)
    good = {}; bad = []; missing = []; dup = []
    for m, p in modules():
        name = os.path.splitext(os.path.basename(p))[0]
        if only and name not in only:
            continue
        op = os.path.join(RB, m + ".OBJ")
        if not os.path.exists(op):
            missing.append(name); continue
        o = omf.Obj(open(op, "rb").read())
        fs = functions(o); hits = []
        # two classes of one module may have a method with the same name
        short = [n for n, a, b, si in fs]
        fs = [(f[0] if short.count(n) > 1 else n, a, b, si) for (n, a, b, si), f in zip(fs, functions(o, full=True))]
        call_name = lambda t: t if short.count(plain(t)) > 1 else plain(t)
        for n, a, b, si in fs:
            pat, calls = pattern(o, si, a, b)
            hits.append(([h.start() for h in re.finditer(b"(?=" + pat + b")", IMG, re.S) if h.start() in syms], calls))
        # An inline virtual function lies in a segment of its own, and the linker
        # keeps the copy of only one module: take a place of the right length.
        virtual = lambda si: o.segs[si]["name"].startswith("@")
        # one module lies in one place: identical functions belong where the biggest
        # unique one puts them
        uniq = [(b - a, h[0] - a) for (n, a, b, si), (h, c) in zip(fs, hits) if len(h) == 1 and not virtual(si)]
        ref = max(uniq)[1] if uniq else None
        where = {}
        for (n, a, b, si), (h, c), (f, *_) in zip(fs, hits, functions(o, full=True)):
            if virtual(si):
                h = [x for x in h if next((q for q in addrs if q > x), 0) - x == b - a
                     or type_info(o, x + b - a)] or h
            # the pair in cxxnames.txt counts more than an equal name
            named = [x for x in h if x in book.cxx and book.cxx[x][1] == f] or [x for x in h if syms[x][1] == n]
            if named:
                where[n] = named[0]
            elif len(h) == 1:
                where[n] = h[0]
            elif h and ref is not None:
                where[n] = min(h, key=lambda x: abs(x - ref - a))
        placed = []
        for (n, a, b, si), (h, calls), full in zip(fs, hits, functions(o, full=True)):
            whole = b
            if n not in where:
                bad.append((name, n, "code differs")); continue
            x = where[n]; err = None; note = ""
            for site, kind, tgt in calls:
                off = x + site - a; tgt = call_name(tgt) if isinstance(tgt, str) else "?"
                if IMG[off] == 0x9A:
                    lo, sg = struct.unpack_from("<HH", IMG, off + 1); got = sg * 16 + lo
                else:
                    e = 5 if IMG[off] == 0x90 else 4
                    got = off + e + struct.unpack_from("<h", IMG, off + e - 2)[0]
                if tgt in where and where[tgt] != got:
                    err = "call at +%x goes to %s, not %s" % (site - a, syms.get(got, ("?", hex(got)))[1], tgt)
            nx = next((q for q in addrs if q > x), None)
            if nx is not None and nx - x != b - a:
                if b - a > nx - x and p.endswith(".cpp") and b == o.segs[si]["length"]:
                    # static constructors and destructors have no public name in the OBJ
                    end = x + b - a; inner = [q for q in addrs if x < q < end]
                    if end in syms or type_info(o, end) or owns_table(end, next(q for q in addrs if q > end)):
                        b = a + nx - x
                        for y, z in zip(inner, inner[1:] + [end]):
                            good[y] = (name, syms[y][1], z - y)
                            if verbose:
                                print("ok  %-13s %-32s %s %5d static constructor or destructor" % (name, syms[y][1], syms[y][0], z - y))
                    else:
                        err = "static constructor or excess code: %d bytes" % (b - a - nx + x)
                elif b - a > nx - x:
                    err = err or "%d bytes longer than original" % (b - a - nx + x)
                elif type_info(o, x + b - a):
                    note = "then type information"
                elif owns_table(x + b - a, nx):
                    note = "then exception table of %s" % syms[nx][1]
                elif p.endswith(".asm") and b == o.segs[si]["length"] and nx % 2 == 0 and IMG[x + b - a:nx] == b"\0":
                    note = "then word alignment of the next assembler segment"
                else:
                    gap = IMG[x + b - a:nx]
                    if virtual(si) and not err:     # type information of a class that only the
                        dup.append((x, name, n, len(gap), gap))  # module with the kept copy has
                        continue
                    err = err or "original goes on for %d bytes: %s" % (len(gap), gap[:12].hex())
            if err:
                bad.append((name, n, err)); continue
            if x in good and virtual(si):
                placed.append((si, a, whole, x, n, full[0], True))
                continue
            if x in good:
                bad.append((name, n, "same place as %s" % good[x][1])); continue
            good[x] = (name, n, b - a)
            placed.append((si, a, whole, x, n, full[0], virtual(si)))
            if verbose:
                print("ok  %-13s %-32s %s %5d %s" % (name, n, syms[x][0], b - a, note))
        book.module(name, o, placed, data.sections(name, o))
        data.module(name, o)
    for x, name, n, k, gap in dup:
        if x in good:
            continue                # the kept copy is checked in full in its own module
        if only:
            print("DUP %-13s %-32s not counted: %d more bytes in the original" % (name, n, k))
        else:
            bad.append((name, n, "original goes on for %d bytes: %s" % (k, gap[:12].hex())))
    for t in bad:
        print("BAD %-13s %-32s %s" % t)
    for n in missing:
        print("NO OBJ", n)
    wrong = book.finish()
    for t in wrong:
        print("ADR", t)
    wrong_data = data.finish(not only)
    for t in sorted(wrong_data):
        print("DATA %-13s %s" % t)
    print("%d functions byte-exact, %d bytes; %d not matching; %d modules without OBJ" %
          (len(good), sum(v[2] for v in good.values()), len(bad), len(missing)))
    print("%d addresses checked: %d names lead to more than one place, %d differences from the symbol "
          "list or the public names, %d other" % (book.count, book.two, book.names, len(wrong) - book.two - book.names))
    print("%d data bytes checked, %d of them addresses: %d differ; %d sections in more than one piece%s; %d failures" %
          (data.bytes, data.fixed, data.differ, len(book.private_gaps()),
           "" if only else "; %d data names, %d not defined in exactly one module" %
           (data.names, sum("defined in" in t[1] for t in wrong_data)), len(wrong_data)))
    if private:
        print("own data sections that do not lie in one piece (base in 5f38: references, offsets in our section):")
        for m, sec, parts in book.private_gaps():
            print("  %-12s %-6s %s" % (m, sec, "; ".join("%04x: %d, %x-%x" % p for p in parts)))
        print("%d of %d sections with references" % (len(book.private_gaps()), len(book.own)))
        print("%d function names whose C or C++ form differs from the definition (link stage):" % len(book.linkage))
        for t in sorted(book.linkage):
            print("  %s: %s" % t)
    if not only:
        # the game's functions: all below the Fastgraph segments, without the runtime (1000)
        game = {x for x, (at, n) in syms.items() if "1000" < at[:4] < "565b" and at not in UNLISTED}
        extra = [syms[x][1] for x in good if x not in game]
        print("%d of %d game functions byte-exact, %d bytes; besides them: %s" %
              (len(game & set(good)), len(game), sum(good[x][2] for x in game & set(good)), ", ".join(extra) or "none"))
    return not (bad or missing or wrong or wrong_data)


if __name__ == "__main__":
    if sys.argv[1:2] == ["stage"]:
        stage(sys.argv[2:])
    else:
        a = sys.argv[2:]
        done = check([x for x in a if x[0] != "-"], "-v" in a, "-p" in a)
        sys.exit(0 if done else 1)
