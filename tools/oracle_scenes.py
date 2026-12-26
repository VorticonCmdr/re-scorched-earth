"""Scenes: calls that the original makes; `scorch-cli scenes` makes the same calls in the port.

    web/target/venv/bin/python tools/oracle_scenes.py web/target/scenes [scene or file ...]

The scenes are in tools/scenes/*.py. Each is a function with `@scene` that gets a `Scene`:

    @scene
    def boxes(s):                                       # starts at the main menu, screen empty (360x480), seed 1
        s.set(g_box_edge_rows=3)                        # any variable of ghidra/game_symbols.txt or src/, by its C name
        s.call("draw_raised_box", 20, 20, 120, 40, 9)   # integers, bytes (a text), P(3) = player 3, T(3) = team 3,
                                                        # S(1) = a kind of shield, L(70000) = a long, D(1.5) = a double,
                                                        # W(0) = a dialog, F("dialog_ok"), Ints(...), Texts(...)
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
from oracle import COST, DATA, DG, DS, FN, STUB, Machine, Stop, far_ptr, play_round, signed  # noqa: E402,F401

SCENES = {}
TEXT = 0x9F800                  # free memory for texts and results


def scene(f=None, start=None):
    if f is None:
        return lambda f: scene(f, start)
    assert f.__name__ not in SCENES, "two scenes with the name " + f.__name__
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


class S(int):
    """a kind of shield"""


class D(float):
    """a double"""


class W(int):
    """the dialog that `dialog_create` has made as number n of this scene, from 0"""


class F(str):
    """a function as an argument: its name, or one that the scene has added with `s.function`"""


class Ints(tuple):
    """int *"""


class Texts(tuple):
    """char **"""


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


def functions_of_game():
    """the functions in the segments of src/ (the rest of FN is the C library and Fastgraph)"""
    text = "\n".join(open(os.path.join(HERE, "../src", f), encoding="latin1").read()
                     for f in os.listdir(os.path.join(HERE, "../src")) if f.endswith((".c", ".cpp", ".asm")))
    known = set(re.findall(r"^(?:[a-z][\w *]*?[ *])?(\w+)(?:\([^;\n]*$| PROC)", text, re.M))
    segments = {a[0] for n, a in FN.items() if n in known} - {0x1000}
    return {n: a for n, a in FN.items() if a[0] in segments}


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
        self.stale = True; self.dialogs = []; self.functions = {"dialog_ok": 0x4F1917D0}; self.free = 0xE1000; self.limit = 0
        self.patience = 3 * 10**9                       # ns that a call may look for input after the last event
        # INT 16h with AH = 2, which every key in a dialog needs, is missing in oracle.py; and there the state of the shift
        # keys changes before the handler of the game runs, while the BIOS changes it afterwards
        m.int16 = lambda: m.ax(0x200 | m.shift)
        late = []; modifiers, poll = m.modifiers, m.poll_keys
        def check():
            if m.now() > self.limit:
                raise Stop("waits for input that does not come")
        def poll_keys():
            check()
            while late:
                modifiers(late.pop(0))
            return poll()
        def int33():
            check(); mouse()
        mouse = m.int33; m.modifiers = late.append; m.poll_keys = poll_keys; m.int33 = int33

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

    def time(self, ms):
        """The port looks for input when a millisecond begins, so all input comes at such a time."""
        return -(-self.m.now() // 1_000_000) * 1_000_000 + ms * 1_000_000

    def key(self, ms, *codes):
        """scan codes from the keyboard, some ms from now; before the call that reads them. Input must be in order."""
        t = self.time(ms)
        # the oracle looks for a key before it charges the time of the poll, the port afterwards
        self.m.key((t - COST["key"]) / 1e6, *codes); self.lines += ["key %d %d" % (t, c) for c in codes]

    def press(self, ms, *codes):
        """keys go down and up again, each 20 ms after the one before; returns the time after the last"""
        for c in codes:
            self.key(ms, c); self.key(ms + 10, c | 0x80); ms += 20
        return ms

    def mouse(self, ms, buttons, dx=0, dy=0):
        """buttons (1 = left) and movement of the mouse, some ms from now"""
        t = self.time(ms); self.m.events.append((t, "mouse", (buttons, dx, dy)))
        self.lines.append("input %d %d %d %d" % (t, buttons, dx, dy))

    def keep(self, data):
        """far pointer to a copy of these bytes that stays"""
        a = self.free; self.free += len(data) + 15 & ~15
        assert self.free < 0xF0000
        self.m.wr(a, data); return (a >> 4) << 16

    def function(self, name, f):
        """a callback: f(machine) returns AX. The port has a function with this name in its list."""
        o = 0x400 + 4 * len(self.functions); self.functions[name] = STUB << 16 | o
        self.m.wr(STUB * 16 + o, b"\xcb"); self.m.hook((STUB, o), lambda m: m.ret(f(m)))

    def address(self, name):
        s, o = divmod(self.functions[name], 0x10000) if name in self.functions else FN[name]
        return s << 16 | o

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
            elif isinstance(x, S):
                val.append(far_ptr(DATA["g_shield_types"] + 16 * int(x))); fmt += "I"; out.append("s%d" % x)
            elif isinstance(x, T):
                val.append(far_ptr(DATA["g_teams"] + 0x16 * int(x))); fmt += "I"; out.append("m%d" % x)
            elif isinstance(x, L):
                val.append(int(x)); fmt += "i"; out.append("l%d" % x)
            elif isinstance(x, D):
                val.append(float(x)); fmt += "d"; out.append("d" + struct.pack(">d", x).hex())
            elif isinstance(x, W):
                val.append(self.dialogs[x]); fmt += "I"; out.append("w%d" % x)
            elif isinstance(x, F):
                val.append(self.address(x)); fmt += "I"; out.append("f" + x)
            elif isinstance(x, Ints):
                val.append(self.keep(struct.pack("<%dh" % len(x), *x))); fmt += "I"; out.append("i" + ",".join(map(str, x)))
            elif isinstance(x, Texts):
                val.append(self.keep(struct.pack("<%dI" % len(x), *(self.keep(t + b"\0") for t in x)))); fmt += "I"
                out.append("t" + ",".join(t.hex() for t in x))
            else:
                val.append(x); fmt += "h"; out.append(str(x))
        if self.stale:
            self.load()
        t = m.now(); self.limit = max(e[0] for e in m.events) + self.patience if m.events else t + 600 * 10**9    # a long shot polls too
        r, high = m.call(name, f or fmt, *val)
        if name == "dialog_create":
            self.dialogs.append(high << 16 | r)
        self.lines.append("call %s = %d %d %08x" % (" ".join([name] + out), signed(r), m.now() - t, self.hash()))
        return signed(r)

    def hash(self):
        m = self.m
        return fnv(m.rd(DG + 0xEC06, 2), fnv(bytes(m.dac), fnv(m.rd(0xA0000, 0x40000))))


def play(job):
    """one scene; returns the blocks of code that the original has entered, as offsets in its image"""
    n, out = job
    f, start, _ = SCENES[n]; s = Scene(n, out, start()); entered = set()
    s.m.u.ctl_flush_tb()                                # so that code from before the scene is reported too when it runs again
    s.m.u.hook_add(UC_HOOK_EDGE_GENERATED, lambda u, tb, before, x: entered.add(tb.pc))
    f(s); s.compare()
    open(os.path.join(out, n + ".txt"), "w").write("\n".join(s.lines) + "\n")
    return n, len(s.lines), entered


if __name__ == "__main__":
    import multiprocessing
    from unicorn import UC_HOOK_EDGE_GENERATED
    out = sys.argv[1]; names = sys.argv[2:]
    os.makedirs(out, exist_ok=True)
    for n in sorted(os.listdir(os.path.join(HERE, "scenes"))):
        if n.endswith(".py"):
            importlib.import_module(n[:-3])
    jobs = [(n, out) for n, (_, _, module) in SCENES.items() if not names or n in names or module in names]
    entered = set()
    with multiprocessing.get_context("fork").Pool(min(len(jobs), os.cpu_count() // 2)) as pool:
        for n, lines, e in pool.imap_unordered(play, jobs):
            entered |= e; print("%s: %d lines" % (n, lines), flush=True)
    if not names:                                       # what no scene has reached
        missing = sorted(n for n, (seg, o) in functions_of_game().items() if seg * 16 + o not in entered)
        open(os.path.join(out, "not_reached.lst"), "w").write("\n".join(missing) + "\n")
        print("%d of %d functions of the game are not reached: not_reached.lst" % (len(missing), len(functions_of_game())))
