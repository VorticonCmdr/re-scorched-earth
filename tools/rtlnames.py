#!/usr/bin/env python3
"""Find the Borland runtime's functions in SCORCH.EXE.

    rtlnames.py > tools/rtl.txt

Takes every object module of C0L.OBJ, CL.LIB, EMU.LIB and MATHL.LIB of Borland C++
4.00 and 4.5, and looks for its code in the runtime segment (1000), with the
relocated bytes masked. Prints `image offset|public name|module|versions` for every
public name of a module that lies in exactly one place. Several names may share one
place (_free and _farfree). The game was linked with a library between the two:
some modules match only one of them (new.cpp and fread.c only 4.5, reada.cas only
4.00).

The library's modules lie in alphabetical order of their files (ctrlbrk, del,
delarray, dosattr, dosvect ... getdate, getvect), which tells apart modules with the same code: ORDER.
"""
import sys, os, re, struct
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
sys.path.insert(0, os.path.join(ROOT, "tools"))
import omf, exe
IMG = open(exe.EXE, "rb").read()[exe.HDR:]
LIBS = [os.path.join(ROOT, "toolchain", "dos", d, "LIB") for d in ("BC4", "BC45")]
END = 0xAF70                    # the runtime segment ends before segment 1af7


def members(data):
    """(name, bytes) of each object module of an OMF library."""
    page = struct.unpack_from("<H", data, 1)[0] + 3
    end = struct.unpack_from("<I", data, 3)[0]
    p = page
    while p < end and data[p] in (0x80, 0x82):
        q = p
        while True:
            t = data[q]; q += 3 + struct.unpack_from("<H", data, q + 1)[0]
            if t in (0x8A, 0x8B):
                break
        yield data[p + 4:p + 4 + data[p + 3]].decode("latin1"), data[p:q]
        p = (q + page - 1) // page * page


# modules with the same code: which of the places is which
ORDER = {"del.cpp": 0, "delarray.cpp": 1, "dosvect.cas": 0, "getvect.cas": 1}


def main():
    out = {}
    for lib in LIBS:
        mods = [("C0L", open(os.path.join(lib, "C0L.OBJ"), "rb").read())]
        for l in ("CL.LIB", "EMU.LIB", "MATHL.LIB"):
            mods += members(open(os.path.join(lib, l), "rb").read())
        scan(mods, lib.split(os.sep)[-2], out)
    for (a, n, m), v in sorted(out.items()):
        print("%04x|%s|%s|%s" % (a, n, m, " ".join(v)))


def scan(mods, version, out):
    for name, data in mods:
        o = omf.Obj(data)
        if any(n.startswith(("__graph", "_registerbgi")) for n, i, f in o.pubs):
            continue
        for si, s in enumerate(o.segs):
            pubs = [(n, off) for n, i, off in o.pubs if i == si]
            if "TEXT" not in s["name"] or not pubs or not s["length"]:
                continue
            pat = b""; i = 0; d = s["data"]
            while i < len(d):
                k = s["fpfix"].get(i)
                if k:
                    n = 2 if k in ("FIDRQQ", "FIWRQQ") else 3
                    pat += b"." * n; i += n
                elif d[i] == 0x9A and i + 1 in s["fixups"]:     # TLINK may make it a near call
                    pat += b"(?:\x9a....|\x90\x0e\xe8..)"; i += 5
                else:
                    pat += b"." if i in s["fixups"] else re.escape(bytes([d[i]])); i += 1
            hit = [m.start() for m in re.finditer(b"(?=" + pat + b")", IMG[:END], re.S)]
            fixed = len(d) - len(s["fixups"])
            if name in ORDER and len(hit) > 1:
                hit = hit[ORDER[name]:][:1]
            if len(hit) == 1 and fixed >= 4:
                for n, off in pubs:
                    out.setdefault((hit[0] + off, n, name), []).append(version)
            elif hit:
                print("ambiguous", name, len(hit), [n for n, _ in pubs][:4], file=sys.stderr)


if __name__ == "__main__":
    main()
