#!/usr/bin/env python3
"""Lets the original program calculate results for random inputs, for `scorch-cli vectors`.

    oracle_vectors.py folder [count]

One file for each function, one line for each call: inputs, then results. Numbers with a point are written as the
hex bits of the double, 80-bit ones as mantissa and exponent. The files are not committed: they come from SCORCH.EXE."""
import os, random, struct, sys
import mpmath
from oracle import *

out = sys.argv[1]; N = int(sys.argv[2]) if len(sys.argv) > 2 else 10000
os.makedirs(out, exist_ok=True)
rnd = random.Random(1995); M = mpmath
bits = lambda v: "%016x" % struct.unpack("<Q", struct.pack("<d", v))[0]
def ext(b):
    a, e = struct.unpack("<QH", b); return "%016x:%04x" % (a, e)
def val(b):
    a, e = struct.unpack("<QH", b); v = M.ldexp(M.mpf(a), (e & 0x7FFF) - 16383 - 63); return -v if e >> 15 else v
def write(name, lines):
    open(os.path.join(out, name + ".txt"), "w").write("".join(l + "\n" for l in lines)); print(name, len(lines))
def number():
    k = rnd.random()
    if k < .2: return float(rnd.randint(-1000, 1000))
    if k < .3: return rnd.choice([1.0, -1.0, 0.5, 2.0, 0.1, 1e-5, 3.0, 90.0])
    return rnd.choice([-1, 1]) * rnd.random() * 2.0 ** rnd.randint(-20, 20)

# --- arithmetic with values that stay in 80 bits: (a / b) op c, and the square root; checked with mpmath
L = []
for i in range(N):
    a, b, c = number(), number() or 1.0, number()
    q = val(to80(M.mpf(a) / M.mpf(b))); r = [to80(q + M.mpf(c)), to80(q - M.mpf(c)), to80(q * M.mpf(c)), to80(M.mpf(c) / q) if q else to80(M.mpf(0)), to80(M.sqrt(abs(q)))]
    L.append(" ".join([bits(a), bits(b), bits(c)] + [ext(x) for x in r] + [bits(float(val(x))) for x in r[:3]]))
write("arith", L)

L = []
for i in range(N):
    a = rnd.uniform(-7, 7) if i % 3 else rnd.randint(-180, 360) * 0.017453293
    if i % 50 == 0: a = rnd.choice([M.pi / 2, M.pi, 1e-9, 1e-30, 200.5, 12345.678]); a = float(a)
    b = number() or 1.0; p = abs(b); m = M.mpf(a)
    r = [M.sin(m), M.cos(m), M.tan(m), M.atan(M.mpf(b)), M.atan2(M.mpf(b), m), M.log(M.mpf(p))]
    L.append(" ".join([bits(a), bits(b)] + [ext(to80(x)) for x in r]))
write("functions", L)

# --- font and icons: 24x24 pixels, drawn by the original at (8, 8) on colour 1
def pictures():
    m = Machine(seed=1).boot(); L = []
    m.wr(0x9FFF0, b"%c\0"); fmt = 0x9FFF0000
    def one(name, number, color, fn, f, *a):
        m.call("x360_fill_box", "5h", 0, 0, 31, 31, 1); m.call(fn, f, *a)
        L.append("%s %d %d %s" % (name, number, color, m.screen()[4:28, 4:28].tobytes().hex()))
    for c in range(1, 256):
        if c not in b"~@":                              # draw_text has another meaning for them
            m.set("g_draw_color", 7); one("glyph", c, 7, "draw_text", "2hIh", 8, 8, fmt, c)
    m.set("g_color_panel", 9)
    for i in range(48):
        one("item", i, 5, "draw_item_icon", "4h", 8, 8, i, 5); one("shaded", i, 0, "draw_item_icon_shaded", "3h", 8, 8, i)
        one("erase", i, 9, "erase_item_icon", "3h", 8, 8, i)
    for i in range(12):
        one("small", i, 5, "draw_small_icon", "4h", 8, 8, i, 5)
    write("pictures", L)
pictures()

# --- big numbers: words in hex, highest first
def bigint():
    m = Machine(seed=1).boot(); L = []; SEG = 0x9E00
    def make(k, w):                                     # an arbint at SEG:k*64 -> BigDigits -> words
        o = k * 64; m.wr(SEG * 16 + o, struct.pack("<HHHHHH", o + 4, SEG, o + 16, SEG, len(w), 1))
        m.wr(SEG * 16 + o + 16, struct.pack("<%dH" % len(w), *w)); return SEG << 16 | o
    def read(p):
        o, s = struct.unpack("<HH", m.rd((p >> 16) * 16 + (p & 0xFFFF), 4)); o, s, n = struct.unpack("<HHh", m.rd(s * 16 + o, 6))
        return struct.unpack("<%dH" % n, m.rd(s * 16 + o, 2 * n))
    text = lambda w: "".join("%04x" % x for x in w)
    def rand():
        n = rnd.choice([1, 1, 2, 2, 3, 4]); w = [rnd.choice([0, 1, 5, 0x7FFF, 0x8000, 0xFFFF, rnd.randrange(65536), rnd.randrange(65536)]) for i in range(n)]
        while len(w) > 1 and ((w[0] == 0 and not w[1] & 0x8000) or (w[0] == 0xFFFF and w[1] & 0x8000)): w = w[1:]
        return w
    def strip(w):
        v = 0
        for x in w: v = v << 16 | x
        if w[0] & 0x8000: v = (1 << 16 * len(w)) - v
        return max(1, (v.bit_length() + 15) // 16), v
    def undefined(a, b):                                # a crash of the original, or a result that depends on foreign memory
        (nx, x), (ny, y) = strip(a), strip(b)
        if y < 0x8000 or x <= y or y >> 16 * (ny - 1) < 0x8000: return False
        return y >> 16 * (ny - 1) == 0xFFFF or ny == 1 or (nx - ny) * ny < nx
    skipped = 0
    for i in range(N):
        a, b = rand(), rand(); r = [text(a), text(b)]; ret = SEG << 16 | 0x200
        for f in ("bigint_add", "bigint_sub", "bigint_mul", "bigint_div", "bigint_mod"):
            if f in ("bigint_div", "bigint_mod") and undefined(a, b): r.append("-"); skipped += 1; continue
            m.call(f, "III", ret, make(0, a), make(1, b)); r.append(text(read(ret)))
            m.call("bigint_free", "IH", ret, 0)
        m.call("bigint_negate", "II", ret, make(0, a)); r.append(text(read(ret))); m.call("bigint_free", "IH", ret, 0)
        r += [str(m.call(f, "II", make(0, a), make(1, b))[0]) for f in ("bigint_less", "bigint_greater")]
        r.append(str(signed(m.call("bigint_to_int", "I", make(0, a))[0]))); lo, hi = m.call("bigint_to_long", "I", make(0, a))
        r.append(str(struct.unpack("<i", struct.pack("<HH", lo, hi))[0]))
        lo, hi = m.call("bigint_to_string", "I", make(0, a)); r.append(m.cstr(hi * 16 + lo).decode("latin1"))
        L.append(" ".join(r))
    print("bigint: %d of %d divisions left out: undefined in the original" % (skipped, 2 * N))
    write("bigint", L)
bigint()

m = Machine(seed=1).boot()
heap = 0x9000                   # free memory for records

# --- random.c
L = []
for i in range(100):
    seed = rnd.randint(0, 0xFFFF); m.seed = seed; m.call("random_init", "H", seed)
    m.wr(DG + 0x5EDE, b"\0\0")                          # random_init keeps a second gaussian of the last sequence
    row = ["%d" % seed]
    for k in range(N // 100):
        t = k % 4
        if t < 2:
            n = rnd.randint(1, 1000) if rnd.random() < .9 else rnd.choice([0, -5, 32767])
            row.append("b%d=%d" % (n, signed(m.call("random_below", "h", n)[0])))
        else:
            # leave the 80-bit result in memory through a stub: call far; fstpt cs:20h
            s, o = FN["random_unit" if t == 2 else "random_gauss"]
            at = 0x200 + 0x20 * t                       # own places: changed code would not be seen
            m.wr(STUB * 16 + at, b"\x9a" + struct.pack("<HH", o, s) + b"\x2e\xdb\x3e\x20\x00\x9b\xcb")
            m.call((STUB, at)); row.append(("u" if t == 2 else "g") + ext(m.rd(STUB * 16 + 0x20, 10)))
    L.append(" ".join(row))
write("random", L)

# --- walk_line, with a function that stops after some points
state = [0, 0, 0]
def point(m):
    x, y = m.args("2h"); state[0] += 1; state[1] = (state[1] * 31 + (x & 0xFFFF)) & 0xFFFFFFFF; state[1] = (state[1] * 31 + (y & 0xFFFF)) & 0xFFFFFFFF
    m.ret(0 if state[0] == state[2] else 1)
m.hook((STUB, 0x400), point); L = []
for i in range(N):
    c = [rnd.randint(-60, 420) for _ in range(4)] if i % 200 else [rnd.randint(-32768, 32767) for _ in range(4)]
    if i % 3 == 0: c[2] = c[0] + rnd.randint(-5, 5); c[3] = c[1] + rnd.randint(-5, 5)
    c = [max(-32768, min(32767, v)) for v in c]
    state[:] = [0, 0, rnd.choice([5, 100, 1000])]
    m.call("walk_line", "4hI", *c, STUB << 16 | 0x400); L.append(" ".join(map(str, c + [state[2], state[0], state[1]])))
write("walk_line", L)

# --- solve_power
L = []; aspect = m.g("g_pixel_aspect", "<d")
for i in range(N):
    keep = int(rnd.random() < .7); wind = rnd.choice([0, rnd.randint(-200, 200), rnd.randint(-2000, 2000)])
    grav = rnd.choice([0.2, 0.05, 1.0, rnd.uniform(.05, 10)]); asp = rnd.choice([aspect, 1.0, 1.3333])
    ln, tx, ty = rnd.randint(4, 14), rnd.randint(-6, 6), rnd.randint(-12, 0)
    x, y, ang, fac = rnd.randint(3, 356), rnd.randint(30, 470), rnd.randint(0, 180), rnd.choice([-1, 1])
    if rnd.random() < .1: ang = rnd.choice([0, 89, 90, 91, 180])
    hp = rnd.randint(1, 100); gx, gy = rnd.randint(3, 356), rnd.randint(24, 476)
    p = bytearray(0xCA); q = lambda o, f, *v: struct.pack_into(f, p, o, *v)
    q(2, "<3h", ln, tx, ty); q(14, "<2h", x, y); q(0x32, "<h", ang); q(0x94, "<h", fac); q(0xA2, "<l", hp)
    m.wr(heap * 16, p); m.set("g_wind", wind); m.set("cfg_gravity", grav, f="<d"); m.set("g_pixel_aspect", asp, f="<d")
    r = signed(m.call("solve_power", "I3h", heap << 16, gx, gy, keep)[0])
    after = struct.unpack("<h", m.rd(heap * 16 + 0x32, 2))[0]
    L.append(" ".join(map(str, [ln, tx, ty, x, y, ang, fac, hp, gx, gy, keep, wind, bits(grav), bits(asp), r, after])))
write("solve_power", L)

# --- compute_step_rates and one step of update_projectiles, from random values
L = []; F = []
where = []
def moved(m):
    where.append(m.rd(rec + 4, 32)); m.ret(0)
o, s = m.g("g_projectiles", "<HH"); rec = s * 16 + o
m.hook("walk_line", moved)
for i in range(N):
    v = [rnd.randint(1, 400), rnd.randint(1, 3000), rnd.randint(1, 30), rnd.randint(-300, 300), int(rnd.random() < .2)]
    grav = rnd.choice([0.2, rnd.uniform(.05, 10)])
    for n, k in zip(("cfg_fire_delay", "g_machine_speed", "g_projectiles_active", "g_wind", "g_fast_mode"), v): m.set(n, k)
    m.set("cfg_gravity", grav, f="<d"); m.call("compute_step_rates")
    rates = [m.g(n, "<d") for n in ("g_step_gravity", "g_step_wind", "g_step_time")]
    L.append(" ".join(map(str, v)) + " " + " ".join(map(bits, [grav] + rates)))
    drag = rnd.choice([1.0, 1.0, 1 - rnd.random() / 50]); m.set("g_air_drag", drag, f="<d")
    top = rnd.choice([50, 1000, 3000]); st = [rnd.uniform(-top, top), rnd.uniform(-top, top), rnd.uniform(-100, 460), rnd.uniform(-900, 476)]
    dirt = rnd.choice([0, -1, -1, 1])
    b = bytearray(0x6C); struct.pack_into("<4d", b, 4, *st); struct.pack_into("<h", b, 0x3C, 1); struct.pack_into("<h", b, 0x4A, dirt)
    struct.pack_into("<HH", b, 0x2A, 0, heap); m.wr(rec, b)
    m.set("g_projectile_slots", 1); m.set("g_projectiles_active", 1); where.clear()
    m.call("update_projectiles")
    F.append(" ".join(map(bits, st + rates + [drag])) + " %d " % (dirt != 1) + " ".join(map(bits, struct.unpack("<4d", where[0]))))
write("step_rates", L); write("shot_step", F)

# --- flights of real rounds: start, number of steps, end
L = []
for seed in range(1, 7):
    m = Machine(seed=seed); last = {}; run = {}
    def before(m):
        o, s = m.g("g_projectiles", "<HH")
        m.slots = {}
        for i in range(m.g("g_projectile_slots")):
            r = m.rd(s * 16 + o + i * 0x6C, 0x6C)
            if struct.unpack_from("<h", r, 0x3C)[0]:
                m.slots[i] = r
    def after(m):
        if m.reg(UC_X86_REG_SS) * 16 and struct.unpack("<H", m.rd(m.reg(UC_X86_REG_SS) * 16 + m.reg(UC_X86_REG_SP) + 2, 2))[0] != 0x2A4A:
            return                                      # called from somewhere else
        i = m.g("g_projectile_index"); r = m.slots.get(i)
        if r is None: return
        o, s = m.g("g_projectiles", "<HH"); now = m.rd(s * 16 + o + i * 0x6C + 4, 32)
        env = (m.rd(DG + DATA["g_step_gravity"], 8), m.rd(DG + DATA["g_step_wind"], 8), m.rd(DG + DATA["g_step_time"], 8),
               m.rd(DG + DATA["g_air_drag"], 8), struct.unpack_from("<h", r, 0x4A)[0] != 1)
        f = run.get(i)
        if not f or f["end"] != r[4:36] or f["env"] != env:
            if f: done(f)
            f = run[i] = dict(start=r[4:36], env=env, n=0)
        f["end"] = now; f["n"] += 1
    def done(f):
        h = lambda b: " ".join(map(bits, struct.unpack("<%dd" % (len(b) // 8), b)))
        L.append("%s %s %d %d %s" % (h(f["start"]), h(b"".join(f["env"][:4])), f["env"][4], f["n"], h(f["end"])))
    m.hook("update_projectiles", before); m.hook("walk_line", after)
    play_round(m, [1, 1, 1, 1], settings=dict(cfg_fast_computers=seed & 1))
    for f in run.values(): done(f)
write("flights", L)

# --- the picture file of F10, by Fastgraph's own code: size, pixels, colours, file
class RealVga(Machine):
    """with a graphics card that Fastgraph finds; in 320x200 its memory is a plain array"""
    next_block = 0x9000
    def _vga_write(self, *a):
        if self.mode != 0x13: super()._vga_write(*a)
    def _vga_read(self, *a):
        if self.mode != 0x13: super()._vga_read(*a)
    def int10(self):
        ax = self.reg(UC_X86_REG_AX)
        if ax == 0x1A00: self.ax(0x1A1A); self.u.reg_write(UC_X86_REG_BX, 8)
        elif ax >> 8 == 0x4F: self.ax(0)                # no VESA
        else: super().int10()
    def int21(self):
        ah = self.reg(UC_X86_REG_AX) >> 8
        if ah == 0x48: self.ax(self.next_block)         # Fastgraph asks how much there is
        elif ah != 0x49: return super().int21()
        self.carry(False)
for name in ("320x200", "320x240", "320x400", "320x480"):
    m = RealVga(name, seed=1, real_vga=True).boot(); w, h = map(int, name.split("x")); px = bytearray()
    while len(px) < w * h:
        px += bytes([rnd.choice([rnd.randrange(256), rnd.randrange(190, 256), 0])]) * rnd.choice([1, 1, 2, 3, 62, 63, 64, 65, 130, 700])
    px = bytes(px[:w * h]); m.dac[:] = bytes(rnd.randrange(64) for _ in range(768))
    if m.mode == 0x13 and name == "320x200":
        m.wr(0xA0000, px)
    else:
        m.mode = 0
        for i in range(4): m.planes[i][:w * h // 4] = px[i::4]
    m.wr(0x9F800, b"T.PCX\0"); m.call("lib_fg_makepcx", "4hI", 0, w - 1, 0, h - 1, 0x9F800000)
    f = bytes(m.files["T.PCX"]); print("pcx", name, len(f))
    open(os.path.join(out, "pcx_" + name + ".bin"), "wb").write(px + bytes(m.dac) + f)
