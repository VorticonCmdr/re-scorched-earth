#!/usr/bin/env python3
"""Minimal 16-bit OMF object-file reader for the reconstruction harness.

Extracts, per LNAMES/SEGDEF segment, the emitted code/data bytes (from LEDATA,
LIDATA expanded) and the byte offsets covered by FIXUPP records (relocation
sites, which we mask when byte-comparing against the linked original).

Enough of OMF for Borland C++ 4.0 .OBJ output; not a general parser.
"""
import sys, struct


# Borland FP-emulator fixups: TLINK uses them to turn `9b <ESC>` into `cd <int>`.
FP_FIXUPS = ("FIDRQQ", "FIERQQ", "FICRQQ", "FISRQQ", "FIARQQ", "FIWRQQ")
# second fixup of an FP instruction with a segment override: a constant, not an address
FP_SECOND = ("FJCRQQ", "FJSRQQ", "FJARQQ")


def records(data):
    i = 0
    while i < len(data):
        rectype = data[i]
        length = struct.unpack_from("<H", data, i + 1)[0]
        body = data[i + 3:i + 3 + length - 1]  # last byte is checksum
        yield rectype, body
        i += 3 + length


def read_index(body, p):
    """OMF index: 1 byte if <0x80, else 2 bytes."""
    b = body[p]
    if b & 0x80:
        return ((b & 0x7F) << 8) | body[p + 1], p + 2
    return b, p + 1


class Obj:
    def __init__(self, data):
        self.lnames = [""]          # 1-based
        self.segs = []              # list of dict(name, length, data=bytearray, fixups=set, fpfix=dict)
        self.exts = [""]            # 1-based external names
        self.pubs = []              # (name, segment index from 0, offset)
        self.farptrs = {}           # (segment index, offset) -> (kind, target, displacement)
        self.refs = []              # every fixup: dict(seg, at, loc, rel, kind, target, disp)
        self.virt = []              # indexes in segs of the virtual segments
        self._parse(data)

    def _parse(self, data):
        cur = None
        for rt, body in records(data):
            if rt in (0x96,):  # LNAMES
                p = 0
                while p < len(body):
                    n = body[p]; name = body[p + 1:p + 1 + n].decode("latin1")
                    self.lnames.append(name); p += 1 + n
            elif rt in (0x8C, 0xB4):  # EXTDEF / LEXTDEF
                p = 0
                while p < len(body):
                    n = body[p]
                    self.exts.append(body[p + 1:p + 1 + n].decode("latin1"))
                    _, p = read_index(body, p + 1 + n)      # type index
            elif rt in (0xB0, 0xB8):  # COMDEF / LCOMDEF also take external indexes
                p = 0
                while p < len(body):
                    n = body[p]
                    self.exts.append(body[p + 1:p + 1 + n].decode("latin1"))
                    _, p = read_index(body, p + 1 + n)
                    dt = body[p]; p += 1
                    for _ in range(2 if dt == 0x61 else 1):
                        lead = body[p]
                        size = {0x81: 3, 0x84: 4, 0x88: 5}.get(lead, 1)
                        val = int.from_bytes(body[p + 1:p + size], "little") if size > 1 else lead
                        p += size
                    if dt < 0x60:         # Borland virtual segment dt-1, `val` bytes long
                        name = self.exts[-1]
                        code = "$q" in name and not name.startswith("@$x")
                        self.virt.append(len(self.segs))
                        if code:
                            self.pubs.append((name, len(self.segs), 0))
                        self.segs.append(dict(name=name + ("_TEXT" if code else ""), length=val,
                                              data=bytearray(val), fixups=set(), fpfix={}))
            elif rt == 0x90:            # PUBDEF
                _, p = read_index(body, 0)
                segidx, p = read_index(body, p)
                if segidx == 0:
                    p += 2
                while p < len(body):
                    n = body[p]; name = body[p + 1:p + 1 + n].decode("latin1"); p += 1 + n
                    off = struct.unpack_from("<H", body, p)[0]; p += 2
                    _, p = read_index(body, p)
                    self.pubs.append((name, segidx - 1, off))
            elif rt in (0x98, 0x99):  # SEGDEF (16/32)
                attr = body[0]; p = 1
                if (attr >> 5) & 7 == 0:   # frame/offset present if ACBP A field==0
                    p += 3
                if rt == 0x98:
                    length = struct.unpack_from("<H", body, p)[0]; p += 2
                else:
                    length = struct.unpack_from("<I", body, p)[0]; p += 4
                segname_i, p = read_index(body, p)
                name = self.lnames[segname_i] if segname_i < len(self.lnames) else "?%d" % segname_i
                self.segs.append(dict(name=name, length=length,
                                      data=bytearray(length), fixups=set(), fpfix={}))
            elif rt in (0xA0, 0xA1):  # LEDATA (16/32)
                segidx, p = read_index(body, 0)
                if rt == 0xA0:
                    off = struct.unpack_from("<H", body, p)[0]; p += 2
                else:
                    off = struct.unpack_from("<I", body, p)[0]; p += 4
                if segidx >= 0x4000:      # Borland virtual segment (C++ inline code, type info)
                    segidx = self.virt[segidx - 0x4001] + 1
                chunk = body[p:]
                seg = self.segs[segidx - 1]
                seg["data"][off:off + len(chunk)] = chunk
                cur = (segidx - 1, off, len(chunk))
            elif rt in (0x9C, 0x9D):  # FIXUPP
                self._fixupp(body, cur)

    def _fixupp(self, body, cur):
        if cur is None:
            return
        segi, ledata_off, ledata_len = cur
        p = 0
        while p < len(body):
            b = body[p]
            if b & 0x80 == 0:
                # THREAD subrecord: bit6=D(frame/target), bits4-2=method
                method = (b >> 2) & 7
                p += 1
                if method <= 2:          # F0/F1/F2 or T0/T1/T2 carry an index
                    _, p = read_index(body, p)
                continue
            locat = struct.unpack_from(">H", body, p)[0]; p += 2  # big-endian in OMF
            loc = (locat >> 10) & 0xF
            rel = not locat & 0x4000            # M = 0: relative to the next instruction
            data_off = locat & 0x3FF
            fixdat = body[p]; p += 1
            F = (fixdat >> 7) & 1
            frame = (fixdat >> 4) & 7
            T = (fixdat >> 3) & 1
            P = (fixdat >> 2) & 1
            targt = fixdat & 3
            if F == 0 and frame <= 2:         # F0/F1/F2 carry a datum; F4/F5 do not
                _, p = read_index(body, p)   # frame datum
            ext = datum = None
            if T == 0:
                datum, p = read_index(body, p)   # target datum (T0/T1/T2)
                if targt == 0 and datum >= 0x4000:
                    datum = self.virt[datum - 0x4001] + 1
                    targt, ext = 2, self.segs[datum - 1]["name"].replace("_TEXT", "")
                elif targt == 2 and datum < len(self.exts):
                    ext = self.exts[datum]
            disp = 0
            if P == 0:
                disp = struct.unpack_from("<H", body, p)[0]
                p += 2                        # target displacement (16-bit)
            # record masked byte range in the segment
            size = {0: 1, 1: 2, 2: 2, 3: 4, 4: 1, 5: 2, 9: 4, 11: 4}.get(loc, 2)
            base = ledata_off + data_off
            if ext in FP_FIXUPS:
                self.segs[segi]["fpfix"][base] = ext
            else:
                # target: 2 = external name, 0 = segment index from 0, 1 = group
                self.refs.append(dict(seg=segi, at=base, loc=loc, rel=rel, kind=targt, disp=disp,
                                      target=ext if targt == 2 else datum - 1 if T == 0 else None))
            if loc == 3 and T == 0:           # far pointer: segment (0) or external (2)
                self.farptrs[(segi, base)] = (targt, ext if targt == 2 else datum - 1, disp)
            for q in range(base, base + size):
                self.segs[segi]["fixups"].add(q)


def main():
    o = Obj(open(sys.argv[1], "rb").read())
    for s in o.segs:
        print("SEG %-12s len=%d fixups=%d" % (s["name"], s["length"], len(s["fixups"])))
        if len(sys.argv) > 2 and sys.argv[2] == s["name"]:
            d = s["data"]
            for i in range(0, len(d), 16):
                print("%04x %s" % (i, " ".join("%02x" % x for x in d[i:i+16])))


if __name__ == "__main__":
    main()
