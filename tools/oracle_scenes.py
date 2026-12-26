"""Scenes: calls that the original makes; `scorch-cli scenes` makes the same calls in the port.

    web/target/venv/bin/python tools/oracle_scenes.py web/target/scenes [scene or file ...]

The scenes are in tools/scenes/*.py. Each is a function with `@scene` that gets a `Scene`:

    @scene
    def boxes(s):                                       # starts at the main menu, screen empty (360x480), seed 1
        s.set(g_box_edge_rows=3)                        # any variable of ghidra/game_symbols.txt or src/, by its C name
        s.call("draw_raised_box", 20, 20, 120, 40, 9)   # integers, bytes (a text), P(3) = player 3, T(3) = team 3,
                                                        # L(70000) = a long, D(1.5) = a double
    @scene(start=game([1, 7]))                          # ... after a round of a Moron against a Cyborg

`s.m` is the Machine of oracle.py, to change records on the heap and so on. At the start and after each `set` the whole memory
is written to a file, and the port loads it (web/crates/scorch-cli/src/snapshot.rs lists what). After each call the list
has result, time and a hash of the screen, the palette and the position of the random numbers, so the first difference names the
call that is wrong. At the end all variables, players, teams and pixels are compared: a scene checks more than its results.
"""
import importlib
import os
import re
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [HERE, os.path.join(HERE, "scenes")]
sys.modules.setdefault("oracle_scenes", sys.modules[__name__])
from oracle import DATA, DG, DS, FN, STUB, Machine, far_ptr, play_round, signed  # noqa: E402,F401

SCENES = {}
TEXT = 0x9F800                  # free memory for texts and results


def scene(f=None, start=None):
    if f is None:
        return lambda f: scene(f, start)
    SCENES[f.__name__] = (f, start or menu, f.__module__)
    return f


def menu():
    """the main menu, with an empty screen"""
    m = Machine(seed=1).boot()
    m.call("x360_set_mode")
    return m


def game(types, seed=1, until="show_rankings", tanks=None, **settings):
    """a round between computer players up to the first call of a function; `cfg_...` are settings"""
    def start():
        m = Machine(seed=seed)
        play_round(m, types, tanks, dict(dict(cfg_fast_computers=1), **settings), until)
        m.u.reg_write(__import__("unicorn").x86_const.UC_X86_REG_DS, DS)
        m.hooks_off = True
        return m
    return start


class P(int):
    """a player"""


class D(float):
    """a double"""


class L(int):
    """a long"""


class T(int):
    """a team"""


def locals_of_modules():
    """name -> address of the variables that have their address only in a comment of the source"""
    out = {}
    for f in os.listdir(os.path.join(HERE, "../src")):
        for x in re.finditer(r"^[a-z][^\n;(]*?\b(\w+)\s*(?:\[[^\n]*?)?(?:=[^\n]*?)?;[^\n]*/\*\s*0x([0-9a-f]{4})\b",
                             open(os.path.join(HERE, "../src", f), encoding="latin1").read(), re.M):
            out[x[1]] = int(x[2], 16)
    return out


LOCALS = locals_of_modules()


def at(name):
    """offset of a variable in the data segment"""
    return DATA.get(name) or LOCALS[name]


def fnv(data, h=0x811C9DC5):
    import numpy as np
    # a polynomial over 32-bit numbers: the same as the loop h = h * 16777619 + byte
    a = np.frombuffer(bytes(data), np.uint8).astype(np.uint64)
    with np.errstate(over="ignore"):
        for i in range(0, len(a), 4096):
            b = a[i:i + 4096]
            p = np.cumprod(np.full(len(b), 16777619, np.uint64) & 0xFFFFFFFF, dtype=np.uint64)     # mod 2^64 holds mod 2^32
            h = (h * int(p[-1]) + int((b[:-1] * p[-2::-1]).sum()) + int(b[-1])) & 0xFFFFFFFF
    return h


class Scene:
    def __init__(self, name, folder, m):
        self.m = m; self.name = name; self.folder = folder; self.lines = []; self.count = 0
        self.stale = True

    def dump(self):
        m = self.m; n = "%s_%d.bin" % (self.name, self.count); self.count += 1
        with open(os.path.join(self.folder, n), "wb") as f:
            f.write(struct.pack("<Q", m.now()) + m.rd(0, 0xE0000) + bytes(m.dac))
        return n

    def load(self):
        """the port gets the memory as it is now; needed after changes through `s.m`"""
        self.lines.append("load " + self.dump()); self.stale = False

    def compare(self):
        self.lines.append("compare " + self.dump())

    def set(self, **v):
        for n, x in v.items():
            self.m.set(at(n), x, f="<d" if isinstance(x, float) else "<h")
        self.stale = True

    def key(self, ms, *codes):
        """scan codes from the keyboard, some ms from now; before the call that reads them"""
        t = self.m.now() / 1e6 + ms
        self.m.key(t, *codes); self.lines += ["key %d %d" % (int(t * 1e6), c) for c in codes]

    def line(self, text):
        """a line for a check of your own, see `play` in scenes/mod.rs"""
        if self.stale:
            self.load()
        self.lines.append(text)

    def call(self, name, *a, f=None):
        m = self.m; at = TEXT; out = []; fmt = ""; val = []
        for x in a:
            if isinstance(x, bytes):
                m.wr(at, x + b"\0"); val.append((at >> 4) << 16 | (at & 15)); at += len(x) + 1; fmt += "I"; out.append("$" + x.hex())
            elif isinstance(x, P):
                val.append(far_ptr(DATA["g_players"] + 0xCA * int(x))); fmt += "I"; out.append("p%d" % x)
            elif isinstance(x, T):
                val.append(far_ptr(DATA["g_teams"] + 0x16 * int(x))); fmt += "I"; out.append("m%d" % x)
            elif isinstance(x, L):
                val.append(int(x)); fmt += "i"; out.append("l%d" % x)
            elif isinstance(x, D):
                val.append(float(x)); fmt += "d"; out.append("d" + struct.pack(">d", x).hex())
            else:
                val.append(x); fmt += "h"; out.append(str(x))
        if self.stale:
            self.load()
        t = m.now(); r = m.call(name, f or fmt, *val)[0]
        self.lines.append("call %s = %d %d %08x" % (" ".join([name] + out), signed(r), m.now() - t, self.hash()))
        return signed(r)

    def hash(self):
        m = self.m
        return fnv(m.rd(DG + 0xEC06, 2), fnv(bytes(m.dac), fnv(m.rd(0xA0000, 0x40000))))


if __name__ == "__main__":
    out = sys.argv[1]; names = sys.argv[2:]
    os.makedirs(out, exist_ok=True)
    for n in sorted(os.listdir(os.path.join(HERE, "scenes"))):
        if n.endswith(".py"):
            importlib.import_module(n[:-3])
    for n, (f, start, module) in SCENES.items():
        if not names or n in names or module in names:
            s = Scene(n, out, start()); f(s); s.compare()
            open(os.path.join(out, n + ".txt"), "w").write("\n".join(s.lines) + "\n")
            print("%s: %d lines" % (n, len(s.lines)), flush=True)
