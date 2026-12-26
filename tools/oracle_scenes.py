"""Scenes: a list of calls that the original makes; `scorch-cli scenes` makes the same calls in the port.

    web/target/venv/bin/python tools/oracle_scenes.py web/target/vectors [name ...]     # writes scenes_<name>.txt

After each call the file has the result, the time that the call took on the virtual clock, and a hash of the screen, the
palette and the position of the random numbers. The first difference therefore names the call that is wrong.
Lines: `set <variable> <number>`, `call <function> <arguments> = <ax> <nanoseconds> <hash>`; a text is `$` and its bytes in hex.
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from oracle import DATA, DG, STUB, Machine, far_ptr, signed  # noqa: E402,F401

SCENES = {}
TEXT = 0x9F800                  # free memory for texts


def scene(f):
    SCENES[f.__name__] = f
    return f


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


def at(name):
    """variables without a name in tools/datamap.txt"""
    return dict(g_mark_hotkeys=0x70E2, g_hotkey_color=0xF2D8, g_pointer_on=0x7030, g_pointer_show_count=0x7032, g_pointer_shape_id=0x7034).get(name, name)


class Scene:
    def __init__(self, m):
        self.m = m; self.lines = ["clock %d" % m.now(), "palette " + bytes(m.dac).hex()]
        self.note(*COLORS, "g_box_edge_rows", "g_mark_hotkeys", "g_hotkey_color", "g_screen_right", "g_screen_bottom",
                  "g_field_left", "g_field_top", "g_field_right", "g_field_bottom")
        self.lines += ["double %s %s" % (n, m.rd(DG + DATA[n], 8)[::-1].hex()) for n in ("cfg_mouse_rate", "g_mouse_scale_x")]
        self.lines.append("double pixel_aspect " + m.rd(DG + DATA["g_pixel_aspect"], 8)[::-1].hex())
        self.call("x360_set_mode")

    def note(self, *names):
        """tell the port the value of a variable"""
        for n in names:
            self.lines.append("set %s %d" % (n, self.m.g(at(n))))

    def set(self, **v):
        for n, x in v.items():
            self.m.set(at(n), x); self.lines.append("set %s %d" % (n, x))

    def call(self, name, *a, f=None):
        """integers and texts (bytes)"""
        m = self.m; at = TEXT; out = []; fmt = ""; val = []
        for x in a:
            if isinstance(x, bytes):
                m.wr(at, x + b"\0"); val.append((at >> 4) << 16 | (at & 15)); at += len(x) + 1; fmt += "I"; out.append("$" + x.hex())
            else:
                val.append(x); fmt += "h"; out.append(str(x))
        t = m.now(); r = m.call(name, f or fmt, *val)[0]
        self.lines.append("call %s = %d %d %08x" % (" ".join([name] + out), signed(r), m.now() - t, self.hash()))

    def hash(self):
        m = self.m
        return fnv(bytes(m.dac), fnv(m.rd(0xA0000, 0x40000)))


COLORS = ["g_color_" + c for c in "cursor text disabled white panel grey45 black light_edge dark_edge shadow_edge".split()]


@scene
def drawing(s):
    s.call("set_draw_color", 3)
    for a in ((10, 10, 100, 60), (300, 400, 20, 5), (50, 5, 50, 300), (5, 200, 340, 200), (100, 100, 100, 100), (200, 30, 180, 90)):
        s.call("draw_line", *a)
    s.call("draw_raised_box", 20, 20, 120, 40, 9); s.call("draw_raised_box", 200, 20, 14, 14, 5)
    s.set(g_box_edge_rows=3); s.call("draw_raised_box", 20, 120, 120, 40, 9); s.set(g_box_edge_rows=2)
    s.call("draw_sunken_frame", 30, 200, 200, 300); s.call("draw_groove", 210, 200, 300)
    for r in (0, 1, 2, 7, 30, 61):
        s.call("ui_draw_disc", 180, 240, r, r + 1); s.call("ui_draw_ring", 60 + r, 350, r, r + 20)
    s.call("ui_draw_disc", 5, 5, 20, 33); s.call("ui_draw_ring", 355, 470, 30, 34)
    for c, t in ((152, b"~Hot ~keys and @A keys @\x18"), (7, b"~no hot key"), (12, b"The quick brown fox jumps over the lazy dog, twice."), (12, bytes(range(128, 200)))):
        s.call("set_draw_color", c); s.call("draw_text", 4, 60 + c * 2, b"%s", t)
    s.call("set_hotkey_color", 200); s.call("set_draw_color", 152); s.call("draw_text", 40, 440, b"%s", b"~File ~Quit")
    for t in (b"Scorched", b"Wg@&%8"):
        s.call("draw_big_text", 10, 260, t); s.call("draw_title_text", 100, 300, t); s.call("text_width", t)
    for c in (0, 1, 65, 200, 255, 256):
        s.call("font_has_char", c)
    s.call("set_vga_color", 5, 63, 10, 200)


@scene
def pointer(s):
    m = s.m
    m.set(at("g_pointer_shape_id"), -1); m.set(at("g_pointer_show_count"), 0)
    s.set(g_use_mouse=1, g_pointer_on=1)
    s.call("x360_fill_box", 100, 100, 250, 380, 77)
    s.call("pointer_set_colors", 1, 2, 3, 4, 5, 6); s.call("pointer_set_shape", 0); s.call("pointer_set_pos", 120, 130); s.call("pointer_show")
    s.call("pointer_is_visible")
    for x, y in ((3, 4), (-300, 20), (30, -500), (500, 7), (1, 900), (-9, -13), (0, 0)):
        for f in ("pointer_update", "pointer_track"):
            m.mouse[1:] = [x, y]; s.lines.append("mouse %d %d" % (x, y)); s.call(f)
            if f == "pointer_track":
                s.call("pointer_hide"); s.call("pointer_show")
    s.call("pointer_hide"); s.call("pointer_set_pos", 700, -4); s.call("pointer_show"); s.call("pointer_reset_show")


@scene
def numbers(s):
    for v in (0, 7, 10, 999, 1000, 65535, 123456, 9999999, 2147483647, -1, -1000, -52915):
        m = s.m; r = m.call("long_to_string_commas", "i", v)
        s.lines.append("text long_to_string_commas %d = $%s" % (v, m.cstr(r[1] * 16 + r[0]).hex()))
    for i in range(300):
        s.call("key_to_scancode", i)
    for i in range(0x59):       # up to F12; above, the original reads variables that change
        for shift in (0, 1, 2, 4, 0x40):
            s.call("scancode_to_char", i, shift)


@scene
def scattering(s):
    m = s.m
    for a in ((0, 0, 40, 30), (5, 7, 30, 40), (1, 1, 32, 32), (0, 0, 360, 480), (3, 3, 1, 1)):
        s.call("scatter_begin", *a)
        L = []
        m.set("g_color_count", 0)
        for i in range(500):
            r = m.call("scatter_next", "2I", far_ptr(0xF000), far_ptr(0xF002))[0]
            L.append("end" if r else "%d,%d" % (m.g(0xF000), m.g(0xF002)))
            if r: break
        s.lines.append("points " + " ".join(L))


@scene
def dissolving(s):
    m = s.m; places = []
    m.wr(STUB * 16 + 0x300, b"\xcb")                    # the callback: a far return
    m.hook((STUB, 0x300), lambda m: places.append(m.args("2h")))
    for f, *a in (("dissolve_all", 9, 7), ("dissolve_all", 64, 33), ("dissolve_some", 360, 480, 300), ("dissolve_some", 200, 90, 1)):
        places.clear(); m.call(f, "%dhI" % len(a), *a, STUB << 16 | 0x300)
        s.lines.append(" ".join([f] + [str(x) for x in a]) + " = " + " ".join("%d,%d" % p for p in places))


@scene
def last_words(s):
    m = s.m; before = m.rd(DG, 0x10000)                  # the original cuts the quotation in place; it is called only once
    for seed in range(40):
        m.wr(DG, before); m.seed = seed; m.call("random_init", "H", seed); del m.text[:]
        m.call("print_exit_quote"); s.lines.append("exit_quote %d = $%s" % (seed, bytes(m.text).hex()))


if __name__ == "__main__":
    out = sys.argv[1]; names = sys.argv[2:] or list(SCENES)
    for n in names:
        s = Scene(Machine(seed=1).boot())
        SCENES[n](s)
        open(os.path.join(out, "scenes_%s.txt" % n), "w").write("\n".join(s.lines) + "\n")
        print("%s: %d lines" % (n, len(s.lines)))
