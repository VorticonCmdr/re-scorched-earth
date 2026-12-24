#!/usr/bin/env python3
"""Byte extraction + 16-bit disassembly for the Scorched Earth reconstruction.

Ghidra addresses are seg:off with the load image based at segment 0x1000.
SCORCH.EXE header is 0x6A00 bytes, so:

    file_offset = (seg - 0x1000) * 16 + off + 0x6A00

Usage:
    exe.py bytes  SEG:OFF LEN          hex dump of original bytes
    exe.py dis    SEG:OFF LEN          16-bit disassembly of original bytes
    exe.py faddr  SEG:OFF              -> file offset
"""
import sys, os

EXE = os.path.join(os.path.dirname(__file__), "..", "game", "SCORCH.EXE")
HDR = 0x6A00
IMAGE_BASE_SEG = 0x1000


def parse_addr(s):
    seg, off = s.split(":")
    return int(seg, 16), int(off, 16)


def file_off(seg, off):
    return (seg - IMAGE_BASE_SEG) * 16 + off + HDR


def read(seg, off, length):
    with open(EXE, "rb") as f:
        f.seek(file_off(seg, off))
        return f.read(length)


def disasm(seg, off, length):
    from capstone import Cs, CS_ARCH_X86, CS_MODE_16
    md = Cs(CS_ARCH_X86, CS_MODE_16)
    code = read(seg, off, length)
    out = []
    for insn in md.disasm(code, off):
        b = insn.bytes.hex()
        out.append("%04x:%04x  %-14s %-8s %s" % (seg, insn.address, b, insn.mnemonic, insn.op_str))
    return "\n".join(out)


def main():
    cmd = sys.argv[1]
    if cmd == "faddr":
        seg, off = parse_addr(sys.argv[2])
        print("0x%x" % file_off(seg, off))
    elif cmd == "bytes":
        seg, off = parse_addr(sys.argv[2]); n = int(sys.argv[3], 0)
        data = read(seg, off, n)
        for i in range(0, len(data), 16):
            row = data[i:i+16]
            print("%04x:%04x  %-47s  %s" % (
                seg, off+i, " ".join("%02x" % x for x in row),
                "".join(chr(x) if 32 <= x < 127 else "." for x in row)))
    elif cmd == "dis":
        seg, off = parse_addr(sys.argv[2]); n = int(sys.argv[3], 0)
        print(disasm(seg, off, n))
    else:
        print(__doc__); sys.exit(1)


if __name__ == "__main__":
    main()
