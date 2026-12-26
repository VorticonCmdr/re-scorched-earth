#!/usr/bin/env python3
"""Runs the original SCORCH.EXE, whole or function by function, as the reference for the port in web/.

Needs unicorn, mpmath and numpy (web/README.md says how to install them).

The CPU is Unicorn. The parts below the game are replaced by the platform model that the port uses too:
  * video: the drawing functions work on four planes of 64 KB at A000, B000, C000 and D000
  * time:  a virtual clock. Every call of a platform function costs a fixed time (COST), so a run
           is repeatable. The tick counter and the BIOS clock are calculated from it.
  * sin, cos, tan, atan, atan2, log: calculated with mpmath and rounded to 64 bits, because Unicorn
           calculates them with 53 bits only
  * DOS files: a directory in memory, filled from game/
"""
import os, struct, subprocess, sys, tempfile, zlib
from unicorn import *
from unicorn.x86_const import *
import mpmath

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
GAME = os.path.join(ROOT, "game")
LOAD = 0x1000                   # so that all addresses are those of docs/ and Ghidra
DS = LOAD + 0x4F38
DG = DS * 16
PSP = LOAD - 0x10
STUB = 0xE000
BIOS = 0xF000
mpmath.mp.prec = 200

# Cost of the platform functions in nanoseconds, for a 486DX2-66 as DOSBox emulates it (26,800 cycles). Fitted to
# measured rounds, see oracle_clock.py. The same table is in web/crates/scorch-core/src/platform/clock.rs
COST = dict(put=1480, get=2190, hline=1200, hline_px=410, vline=1100, vline_px=112, fill=1300, fill_px=150,
            image=1400, image_px=112, key=9000, pointer=9000, tick=1500, dac=4000, fp50=30170,
            # calculations without a platform function, besides the pixels: update_projectiles, flight_check_pixel,
            # draw_sky_pixel, draw_dirt_pixel
            step=13280, path=14580, sky=2650, land=2200,
            read=7250,          # a call of fread; a scanned mountain has one for two pixels
            text=11660, glyph=58040,        # a call of draw_text, and each character in it
            disc=2950)          # a call of disc_offset_to_screen with its share of the other disc functions (79 instructions)
NAMES = list(COST)
HALF = 163500                   # one pass of timer channel 0 (divisor 327, mode 3) in 1/1000 input clocks
CLOCK = 1193182                 # input clocks per second

STUBS = r"""
.code16
# x360_put_pixel(x, y, colour), x360_get_pixel(x, y): off = y*90 + x/4, plane = x & 3
put:    push %bp ; mov %sp,%bp ; push %bx ; push %es
        incl %cs:0
        mov 8(%bp),%ax ; mov $90,%bx ; mul %bx ; mov 6(%bp),%bx ; shr $2,%bx ; add %ax,%bx
        mov 6(%bp),%ax ; and $3,%ax ; ror $4,%ax ; add $0xa000,%ax ; mov %ax,%es
        mov 10(%bp),%al ; mov %al,%es:(%bx)
        pop %es ; pop %bx ; pop %bp ; lret
        .org 0x40
get:    push %bp ; mov %sp,%bp ; push %bx ; push %es
        incl %cs:4
        mov 8(%bp),%ax ; mov $90,%bx ; mul %bx ; mov 6(%bp),%bx ; shr $2,%bx ; add %ax,%bx
        mov 6(%bp),%ax ; and $3,%ax ; ror $4,%ax ; add $0xa000,%ax ; mov %ax,%es
        mov %es:(%bx),%al ; xor %ah,%ah
        pop %es ; pop %bx ; pop %bp ; lret
        .org 0x80
fret:   fldt %cs:0x20 ; lret
        .org 0x90
drop8:  add $8,%sp ; lret
"""


def assemble(text):
    with tempfile.TemporaryDirectory() as t:
        s, o = os.path.join(t, "a.s"), os.path.join(t, "a.o")
        open(s, "w").write(text)
        subprocess.run(["clang", "-c", "-target", "i386-pc-linux-gnu", s, "-o", o], check=True)
        d = open(o, "rb").read()
    sh, n, names = struct.unpack_from("<I", d, 32)[0], *struct.unpack_from("<HH", d, 48)
    sec = [struct.unpack_from("<10I", d, sh + 40 * i) for i in range(n)]
    for q in sec:
        if d[sec[names][4] + q[0]:].startswith(b".text\0"):
            return d[q[4]:q[4] + q[5]]


def symbols():
    fn, data = {}, {}
    for ln in open(os.path.join(ROOT, "ghidra", "game_symbols.txt"), encoding="latin1"):
        q = ln.rstrip("\n").split("|")
        if q[0] == "F":
            s, o = q[1].split(":")
            fn[q[2]] = (int(s, 16), int(o, 16))
        elif q[0] == "G":
            data[q[3]] = int(q[1], 16)
    return fn, data


FN, DATA = symbols()


def to80(v):
    """mpmath number -> 10 bytes, rounded to nearest even"""
    if v == 0:
        return bytes(10)
    s = 0x8000 if v < 0 else 0
    m, e = mpmath.frexp(abs(v))
    q = int(mpmath.nint(mpmath.ldexp(m, 64)))
    if q >> 64:
        q >>= 1; e += 1
    return struct.pack("<QH", q, s | (e - 1 + 16383))


class Stop(Exception):
    pass


class Machine:
    def __init__(self, args="", env=(), seed=None, files=None, date=(1995, 6, 4, 12, 0, 0), real_vga=False):
        self.real_vga = real_vga                        # run the game's own drawing code on emulated VGA ports
        self.u = u = Uc(UC_ARCH_X86, UC_MODE_16)
        u.mem_map(0, 0x110000)
        exe = open(os.path.join(GAME, "SCORCH.EXE"), "rb").read()
        h = struct.unpack("<14H", exe[:28])
        img = bytearray(exe[h[4] * 16:])
        for i in range(h[3]):
            o, g = struct.unpack_from("<HH", exe, h[12] + 4 * i)
            a = g * 16 + o
            struct.pack_into("<H", img, a, (struct.unpack_from("<H", img, a)[0] + LOAD) & 0xFFFF)
        self.image = bytes(img)
        u.mem_write(LOAD * 16, self.image)
        self.entry = (h[11] + LOAD, h[10]); self.stack = (h[7] + LOAD, h[8])
        self.stub = assemble(STUBS)
        u.mem_write(STUB * 16 + 0x100, self.stub)       # counters lie below 0x100
        u.mem_write(BIOS * 16, b"\xcf" * 256)           # iret for each vector
        u.mem_write(BIOS * 16 + 0xFFE0, b"\xf4\xf4")
        for i in range(256):
            u.mem_write(i * 4, struct.pack("<HH", i, BIOS))
        # program segment prefix and environment
        envseg = PSP - 0x40
        e = b"".join(x.encode() + b"\0" for x in ("PATH=C:\\",) + tuple(env)) + b"\0\x01\0C:\\SCORCH.EXE\0"
        u.mem_write(envseg * 16, e)
        tail = (" " + args if args else "").encode()
        u.mem_write(PSP * 16, struct.pack("<HH", 0x20CD, 0xA000))
        u.mem_write(PSP * 16 + 0x2C, struct.pack("<H", envseg))
        u.mem_write(PSP * 16 + 0x80, bytes([len(tail)]) + tail + b"\r")
        self.files = {}
        for n in sorted(os.listdir(GAME)):
            if n.isascii() and not n.startswith("."):
                self.files[n.upper()] = bytearray(open(os.path.join(GAME, n), "rb").read())
        for n, d in (files or {}).items():
            self.files[n.upper()] = bytearray(d)
        self.handles = {}; self.dta = PSP * 16 + 0x80; self.date = date
        self.text = bytearray(); self.dac = bytearray(768); self.overscan = 0; self.mode = 3
        self.extra = 0                                  # ns that are not from counters
        self.count = [0] * len(NAMES)
        self.seed = seed; self.events = []; self.bios_keys = []; self.port60 = 0; self.shift = 0
        self.mouse = [0, 0, 0]                          # buttons, motion x, motion y
        self.speaker = []; self.log = None; self.hooks = {}; self.err = None; self.exited = None
        self.frame_ns = 1_000_000_000 * 896 * 527 // 28322000
        u.hook_add(UC_HOOK_INTR, self._intr)
        u.hook_add(UC_HOOK_INSN, self._in, None, 1, 0, UC_X86_INS_IN)
        u.hook_add(UC_HOOK_INSN, self._out, None, 1, 0, UC_X86_INS_OUT)
        u.hook_add(UC_HOOK_MEM_READ, self._tick, None, DG + 0xEE78, DG + 0xEE79)
        if real_vga:
            self.planes = [bytearray(0x10000) for _ in range(4)]; self.seq = [0] * 256; self.gc = [0] * 256
            self.ports = {}; self.dac_at = 0; self.polls = 0
            u.hook_add(UC_HOOK_MEM_WRITE, self._vga_write, None, 0xA0000, 0xAFFFF)
            u.hook_add(UC_HOOK_MEM_READ, self._vga_read, None, 0xA0000, 0xAFFFF)
        self._platform()

    # --- registers and memory
    def reg(self, r): return self.u.reg_read(r)
    def rd(self, a, n): return bytes(self.u.mem_read(a, n))
    def wr(self, a, b): self.u.mem_write(a, bytes(b))
    def g(self, off, f="<h"):
        off = DATA[off] if isinstance(off, str) else off
        v = struct.unpack(f, self.rd(DG + off, struct.calcsize(f)))
        return v[0] if len(v) == 1 else v
    def set(self, off, *v, f="<h"):
        off = DATA[off] if isinstance(off, str) else off
        self.wr(DG + off, struct.pack(f, *v))
    def args(self, f, sp=None):
        """arguments of the far function that was just entered"""
        a = self.reg(UC_X86_REG_SS) * 16 + (self.reg(UC_X86_REG_SP) if sp is None else sp) + 4
        return struct.unpack("<" + f, self.rd(a, struct.calcsize("<" + f)))
    def far(self, p): return (p >> 16) * 16 + (p & 0xFFFF)
    def cstr(self, a):
        s = b""
        while True:
            b = self.rd(a, 64)
            if 0 in b:
                return s + b[:b.index(0)]
            s += b; a += 64

    def ret(self, ax=None, dx=None):
        """leave the far function that was just entered"""
        ss = self.reg(UC_X86_REG_SS) * 16; sp = self.reg(UC_X86_REG_SP)
        ip, cs = struct.unpack("<HH", self.rd(ss + sp, 4))
        self.u.reg_write(UC_X86_REG_SP, (sp + 4) & 0xFFFF)
        if ax is not None:
            self.u.reg_write(UC_X86_REG_AX, ax & 0xFFFF)
        if dx is not None:
            self.u.reg_write(UC_X86_REG_DX, dx & 0xFFFF)
        self.jump(cs, ip)

    def jump(self, cs, ip):
        self.u.reg_write(UC_X86_REG_CS, cs); self.u.reg_write(UC_X86_REG_IP, ip)

    # --- time
    def charge(self, what, n=1):
        i = NAMES.index(what)
        if i < 2:                                       # put and get: the stubs count them in memory
            a = STUB * 16 + 4 * i; self.wr(a, struct.pack("<I", struct.unpack("<I", self.rd(a, 4))[0] + n))
        self.count[i] += n
    def now(self):
        a, b = struct.unpack("<II", self.rd(STUB * 16, 8))
        self.count[0] = a; self.count[1] = b
        return self.extra + sum(n * COST[k] for n, k in zip(self.count, NAMES))
    def wait_until(self, t):
        n = self.now()
        if t > n:
            self.extra += t - n
    def passes(self, ns):
        """passes of the fast timer counter: two for each tick"""
        return ns * CLOCK // (HALF * 1_000_000)
    def ticks(self): return self.passes(self.now()) // 2
    def bios_ticks(self): return self.ticks() // 201
    def delay(self, ms):
        """Borland's delay() with the fast timer, see clock.rs"""
        c = self.now() * CLOCK // 1_000_000             # 1/1000 input clocks
        n, r = divmod(c, HALF)
        start = 0xFFFF - 327 + 2 * (r // 1000)
        target = start + ms * 2386
        hi, lo = target >> 16, target & 0xFFFF
        end = (n + hi) * HALF if hi else c
        first = 0xFFFF - 327 + (2 * (r // 1000) if not hi else 0)
        if lo > first:
            end = max(end, (n + hi) * HALF + min(HALF, (lo - (0xFFFF - 327)) // 2 * 1000))
        self.wait_until(-(-end * 1_000_000 // CLOCK))
    def retrace(self):
        n = self.now()
        self.extra += self.frame_ns - n % self.frame_ns

    def _tick(self, u, access, addr, size, value, _):
        self.charge("tick")
        self.wr(DG + 0xEE78, struct.pack("<H", self.ticks() & 0xFFFF))

    # --- hooks on functions
    def hook(self, name, fn):
        """fn(machine) runs at the entry of a function (name or (segment, offset))"""
        s, o = FN[name] if isinstance(name, str) else name
        a = s * 16 + o
        if a not in self.hooks:
            self.hooks[a] = []
            self.u.hook_add(UC_HOOK_CODE, self._code, a, a, a)
            self.u.ctl_flush_tb()                       # code that already ran would not see the hook
        self.hooks[a].append(fn)

    def _code(self, u, addr, size, key):
        try:
            for f in self.hooks[key]:
                if f(self) is False:
                    break
        except Exception as e:                          # exceptions do not pass through Unicorn
            self.err = e; u.emu_stop()

    def _platform(self):
        H = self.hook
        code = STUB * 16 + 0x100
        def video(name, f):
            if not self.real_vga:
                H(name, f)
        def patch(name, off):
            if self.real_vga:
                return
            s, o = FN[name]
            self.wr(s * 16 + o, b"\xea" + struct.pack("<HH", 0x100 + off, STUB))
        patch("x360_put_pixel", 0); patch("x360_get_pixel", 0x40)
        video("x360_set_mode", lambda m: m.set_mode(0x13))
        video("x360_hline", lambda m: m.hline(*m.args("4H")))
        video("x360_vline", lambda m: m.vline(*m.args("4H")))
        video("x360_fill_box", lambda m: m.fill(*m.args("5H")))
        video("x360_get_image", lambda m: m.get_image(*m.args("4HI")))
        video("x360_put_image", lambda m: m.put_image(*m.args("2HI")))
        video("palette_write", lambda m: m.pal_write(*m.args("2H")))
        video("palette_read", lambda m: m.pal_read(*m.args("2H")))
        video("palette_rotate", lambda m: m.pal_rotate(*m.args("2H")))
        # the other modes: a model of what Fastgraph draws in them, in `fb` with one byte for each pixel
        video("fg_driver_init", lambda m: m.fg_init())
        video("fg_driver_put_pixel", lambda m: m.fg_fill("put", 0, *m.args("2H") * 2, m.args("3H")[2]))
        video("fg_getpixel", lambda m: m.fg_get(*m.args("2h")))
        video("fg_driver_hline", lambda m: (lambda x1, x2, y, c: m.fg_fill("hline", abs(x2 - x1) + 1, x1, y, x2, y, c))(*m.args("4h")))
        video("fg_driver_vline", lambda m: (lambda x, y1, y2, c: m.fg_fill("vline", abs(y2 - y1) + 1, x, y1, x, y2, c))(*m.args("4h")))
        video("fg_driver_fill_box", lambda m: (lambda x1, y1, x2, y2, c: m.fg_fill("fill", (abs(x2 - x1) + 1) * (abs(y2 - y1) + 1), x1, y1, x2, y2, c))(*m.args("5h")))
        video("fg_driver_get_image", lambda m: m.fg_get_image(*m.args("4hI")))
        video("fg_driver_put_image", lambda m: m.fg_put_image(*m.args("2hI")))
        for n in ("kb_poll_scan", "kb_poll_key"):
            H(n, lambda m: m.poll_keys())
        L = lambda off: (LOAD, off)
        H(L(0x9AF6), lambda m: (m.delay(m.args("H")[0]), m.ret()))
        H(L(0xA281), lambda m: (m.sound(m.args("H")[0]), m.ret()))
        H(L(0xA2B1), lambda m: (m.tone(0), m.ret()))
        H(L(0x9C93), lambda m: m.kbhit())
        H(L(0x9B57), lambda m: m.getch())
        H("speaker_tone_on", lambda m: (m.sound(max(19, m.args("H")[0]), 1193180), m.ret()))
        H("speaker_off", lambda m: (m.tone(0), m.ret(0)))
        H("timer_set_rate", lambda m: m.ret(0))
        H("fg_initjoy", lambda m: m.ret(0xFFFF))
        if self.seed is not None:
            def seeded(m):
                a = m.reg(UC_X86_REG_SS) * 16 + m.reg(UC_X86_REG_SP) + 4
                m.wr(a, struct.pack("<H", m.seed & 0xFFFF))
            H("random_init", seeded)
        M = mpmath
        for off, f in ((0x1204, M.sin), (0x13D1, M.cos), (0x1254, M.tan), (0x04DC, M.atan), (0x12A7, M.log)):
            H(L(off), lambda m, f=f: m.fret(f(M.mpf(m.args("d")[0]))))
        H(L(0x1421), lambda m: m.fret(M.atan2(*map(M.mpf, m.args("2d")))))
        # measure_mips: the floating point loop calls no platform function, so each round of it is charged
        H("update_projectiles", lambda m: m.charge("step"))
        H("flight_check_pixel", lambda m: m.charge("path"))
        H("_fread", lambda m: m.charge("read"))
        H("disc_offset_to_screen", lambda m: m.charge("disc"))
        H("draw_text", lambda m: m.charge("text"))
        H((0x5589, 0x715), lambda m: m.charge("glyph")); H((0x5589, 0x7CA), lambda m: m.charge("glyph"))
        H("draw_dirt_pixel", lambda m: m.charge("land"))
        H("draw_sky_pixel", lambda m: m.charge("sky"))
        # at its end: the first instruction is an INT 35h that turns into an FPU instruction and runs again
        H((0x2A4A, 0x174), lambda m: m.charge("fp50"))

    def fret(self, v):
        self.wr(STUB * 16 + 0x20, to80(v)); self.jump(STUB, 0x180)

    # --- sound
    def tone(self, div):
        if not self.speaker or self.speaker[-1][1] != div:
            self.speaker.append((self.now(), div))
    def sound(self, freq, base=0x1234DD):
        if freq > 18:
            self.tone(base // freq)

    # --- video
    def set_mode(self, mode):
        self.mode = mode
        self.wr(0xA0000, bytes(0x40000))
        self.ret()
    # Fastgraph: everything outside of the screen is left out. (Of the original, rectangles and images wrap in memory there;
    # `outside` counts such calls.)
    fb = None; outside = 0
    def fg_init(self):
        i = self.g("g_graphics_mode"); a = DG + DATA["g_video_modes"] + 0x44 * i
        name = self.cstr(self.far(struct.unpack("<I", self.rd(a, 4))[0])).decode()
        self.w, self.h = map(int, name.split("x")); self.fb = bytearray(self.w * self.h)
        self.wr(a + 4, struct.pack("<HH", self.w, self.h))
        self.frame_ns = 1_000_000_000 * 800 * (449 if self.h in (200, 400) else 525) // 25175000
        self.ret()
    def fg_fill(self, what, n, x1, y1, x2, y2, c):
        self.charge(what)
        if n:
            self.charge(what + "_px", n)
        x1, x2 = sorted(map(signed, (x1 & 0xFFFF, x2 & 0xFFFF))); y1, y2 = sorted(map(signed, (y1 & 0xFFFF, y2 & 0xFFFF)))
        if what == "fill" and (x1 < 0 or y1 < 0 or x2 >= self.w or y2 >= self.h):
            self.outside += 1
        x1 = max(x1, 0); x2 = min(x2, self.w - 1)
        if x1 <= x2:
            for y in range(max(y1, 0), min(y2, self.h - 1) + 1):
                self.fb[y * self.w + x1:y * self.w + x2 + 1] = bytes([c & 0xFF]) * (x2 - x1 + 1)
        self.ret()
    def fg_get(self, x, y):
        self.charge("get"); inside = 0 <= x < self.w and 0 <= y < self.h
        self.outside += not inside
        self.ret(self.fb[y * self.w + x] if inside else 0)
    def fg_get_image(self, x1, y1, x2, y2, buf):
        x1, x2 = sorted((x1, x2)); y1, y2 = sorted((y1, y2)); w, h = x2 - x1 + 1, y2 - y1 + 1
        self.charge("image"); self.charge("image_px", w * h)
        if x1 < 0 or y1 < 0 or x2 >= self.w or y2 >= self.h:
            self.outside += 1
        rows = [bytes(self.fb[y * self.w + x] if 0 <= x < self.w and 0 <= y < self.h else 0 for x in range(x1, x2 + 1)) for y in range(y1, y2 + 1)]
        self.wr(self.far(buf), struct.pack("<HH", w, h) + b"".join(rows)); self.ret()
    def fg_put_image(self, x0, y0, buf):
        a = self.far(buf); w, h = struct.unpack("<HH", self.rd(a, 4)); d = self.rd(a + 4, w * h)
        self.charge("image"); self.charge("image_px", w * h)
        if x0 < 0 or y0 < 0 or x0 + w > self.w or y0 + h > self.h:
            self.outside += 1
        for j in range(max(0, -y0), min(h, self.h - y0)):
            i, k = max(0, -x0), min(w, self.w - x0)
            if i < k:
                self.fb[(y0 + j) * self.w + x0 + i:(y0 + j) * self.w + x0 + k] = d[j * w + i:j * w + k]
        self.ret()
    def plane(self, p): return 0xA0000 + (p & 3) * 0x10000
    def hline(self, x1, x2, y, c):
        d = (x2 - x1) & 0xFFFF
        if x2 >= x1:
            at, n = x1, d + 1
        else:                                           # the driver mixes up the two here
            at, n = (-d) & 0xFFFF, x1 + 1
        off = ((at >> 2) + y * 90) & 0xFFFF; p = x1 & 3
        self.charge("hline"); self.charge("hline_px", n)
        self.run(p, off, n, c)
        self.ret()
    def run(self, p, off, n, c):
        """n pixels to the right"""
        b = bytes([c & 0xFF])
        for k in range(min(4, n)):
            q = p + k; o = (off + (q >> 2)) & 0xFFFF; cnt = (n - k + 3) // 4; a = self.plane(q)
            first = min(cnt, 0x10000 - o)
            self.wr(a + o, b * first)
            if cnt > first:
                self.wr(a, b * (cnt - first))
    def vline(self, x, y1, y2, c):
        n = abs(y1 - y2) + 1; off = (x // 4 + y1 * 90) & 0xFFFF; a = self.plane(x); b = bytes([c & 0xFF])
        self.charge("vline"); self.charge("vline_px", n)
        for i in range(n):
            self.wr(a + ((off + 90 * i) & 0xFFFF), b)
        self.ret()
    def fill(self, x1, y1, x2, y2, c):
        w, h = abs(x2 - x1) + 1, abs(y1 - y2) + 1
        self.charge("fill"); self.charge("fill_px", w * h)
        for i in range(h):
            self.run(x1 & 3, (x1 // 4 + (y1 + i) * 90) & 0xFFFF, w, c)
        self.ret()
    def column(self, x, off, h):
        a = self.plane(x)
        return [a + ((off + 90 * i) & 0xFFFF) for i in range(h)]
    def get_image(self, x1, y1, x2, y2, buf):
        w, h = abs(x2 - x1) + 1, abs(y1 - y2) + 1
        self.charge("image"); self.charge("image_px", w * h)
        pl = [self.rd(0xA0000 + p * 0x10000, 0x10000) for p in range(4)]
        out = bytearray(struct.pack("<HH", w, h)); y0 = y1 * 90
        for i in range(w):
            x = (x1 & 3) + i; o = (x1 >> 2) + (x >> 2) + y0; p = pl[x & 3]
            out += bytes(p[(o + 90 * j) & 0xFFFF] for j in range(h))
        self.wr(self.far(buf), out); self.ret()
    def put_image(self, x0, y, buf):
        a = self.far(buf); w, h = struct.unpack("<HH", self.rd(a, 4)); d = self.rd(a + 4, w * h)
        self.charge("image"); self.charge("image_px", w * h)
        pl = [bytearray(self.rd(0xA0000 + p * 0x10000, 0x10000)) for p in range(4)]
        for i in range(w):
            x = (x0 & 3) + i; o = (x0 >> 2) + (x >> 2) + y * 90; p = pl[x & 3]
            for j in range(h):
                p[(o + 90 * j) & 0xFFFF] = d[i * h + j]
        for p in range(4):
            self.wr(0xA0000 + p * 0x10000, pl[p])
        self.ret()
    def pal_write(self, first, n, buf=None):
        first &= 0xFF; n = (n & 0xFF) or 256
        self.retrace(); self.charge("dac", n)
        b = self.rd(DG + 0x6862, n * 3)
        for i in range(n * 3):
            self.dac[(first * 3 + i) % 768] = b[i] & 63
        self.ret()
    def pal_read(self, first, n):
        first &= 0xFF; n = (n & 0xFF) or 256
        self.retrace(); self.charge("dac", n)
        self.wr(DG + 0x6862, bytes(self.dac[(first * 3 + i) % 768] for i in range(n * 3))); self.ret()
    def pal_rotate(self, first, n):
        k = n & 0xFF
        b = self.rd(DG + 0x6862, k * 3)
        self.wr(DG + 0x6862, b[3:] + b[:3])
        self.pal_write(first, n)
    def screen(self, w=360, h=480):
        import numpy as np
        out = np.zeros((h, w), np.uint8)
        for p in range(4):
            a = np.frombuffer(self.rd(self.plane(p), 0x10000), np.uint8)
            out[:, p::4] = a[:h * 90].reshape(h, 90)[:, :(w + 3 - p) // 4]
        return out
    def png(self, path, w=360, h=480):
        import numpy as np
        pal = (np.frombuffer(bytes(self.dac), np.uint8).reshape(256, 3).astype(np.uint16) * 255 // 63).astype(np.uint8)
        rgb = pal[self.screen(w, h)]
        raw = b"".join(b"\0" + r.tobytes() for r in rgb)
        ch = lambda t, d: struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d))
        open(path, "wb").write(b"\x89PNG\r\n\x1a\n" + ch(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
                               + ch(b"IDAT", zlib.compress(raw)) + ch(b"IEND", b""))

    # --- keyboard and mouse: events are (time in ns, kind, values), sorted by time
    def key(self, ms, *codes):
        """scan codes from the keyboard at a time"""
        for c in codes:
            self.events.append((int(ms * 1e6), "key", c))
        self.events.sort(key=lambda e: e[0])
    def due(self):
        n = self.now()
        while self.events and self.events[0][0] <= n:
            _, kind, v = self.events.pop(0)
            if kind == "key":
                return v
            self.mouse[0] = v[0]; self.mouse[1] += v[1]; self.mouse[2] += v[2]
    def modifiers(self, c):
        bit = {0x2A: 2, 0x36: 1, 0x1D: 4, 0x38: 8}.get(c & 0x7F)
        if bit:
            self.shift = self.shift & ~bit if c & 0x80 else self.shift | bit
            self.wr(0x417, [self.shift])
    def poll_keys(self):
        """runs the game's interrupt handler for each key that is due, then the function itself"""
        c = self.due()
        if c is None:
            self.charge("key"); return
        self.modifiers(c)
        vec = struct.unpack("<HH", self.rd(9 * 4, 4))
        if vec[1] == BIOS:                              # BIOS keyboard: only kbhit and getch see it
            self.bios_keys.append(c)
            return self.poll_keys()
        self.port60 = c
        ss = self.reg(UC_X86_REG_SS) * 16; sp = (self.reg(UC_X86_REG_SP) - 6) & 0xFFFF
        self.wr(ss + sp, struct.pack("<HHH", self.reg(UC_X86_REG_IP), self.reg(UC_X86_REG_CS), 0x202))
        self.u.reg_write(UC_X86_REG_SP, sp)
        self.jump(vec[1], vec[0])
        return False
    def kbhit(self):
        self.charge("key")
        while (c := self.due()) is not None:
            self.modifiers(c); self.bios_keys.append(c)
        self.bios_keys = [c for c in self.bios_keys if c < 0x80]
        self.ret(1 if self.bios_keys else 0)
    def getch(self):
        if not self.bios_keys:
            if not self.events:
                raise Stop("getch without a key")
            self.wait_until(self.events[0][0])
            while (c := self.due()) is not None:
                self.modifiers(c); self.bios_keys.append(c)
        c = [c for c in self.bios_keys if c < 0x80] or [0x1C]
        self.bios_keys = c[1:]
        self.ret({0x1C: 13, 1: 27, 0x39: 32}.get(c[0], 32))

    # --- ports
    def _vga_write(self, u, access, addr, size, value, _):
        for i in range(size):                           # write mode 0, no rotation, all bits
            for p in range(4):
                if self.seq[2] >> p & 1:
                    self.planes[p][(addr + i) & 0xFFFF] = value >> 8 * i & 255
    def _vga_read(self, u, access, addr, size, value, _):
        p = self.planes[self.gc[4] & 3]
        self.wr(addr, bytes(p[(addr + i) & 0xFFFF] for i in range(size)))
    def _in(self, u, port, size, _):
        if self.real_vga and port == 0x3DA:
            self.polls += 1
            return 8 if self.polls & 4 else 0
        if self.real_vga and port == 0x3C9:
            self.dac_at += 1
            return self.dac[(self.dac_at - 1) % 768]
        if port == 0x60:
            return self.port60
        if port == 0x3DA:
            return 8 if self.now() % self.frame_ns < 60000 else 0
        return 0
    def _out(self, u, port, size, value, _):
        if not self.real_vga:
            return
        if size == 2:
            self._out(u, port, 1, value & 255, _); return self._out(u, port + 1, 1, value >> 8, _)
        if port in (0x3C4, 0x3CE):
            self.ports[port] = value
        elif port == 0x3C5:
            self.seq[self.ports[0x3C4]] = value
        elif port == 0x3CF:
            self.gc[self.ports[0x3CE]] = value
        elif port in (0x3C7, 0x3C8):
            self.dac_at = value * 3
        elif port == 0x3C9:
            self.dac[self.dac_at % 768] = value & 63; self.dac_at += 1

    # --- interrupts
    def _intr(self, u, no, _):
        try:
            v = struct.unpack("<HH", self.rd(no * 4, 4))
            if v[1] != BIOS:                            # the program's own handler
                ss = self.reg(UC_X86_REG_SS) * 16; sp = (self.reg(UC_X86_REG_SP) - 6) & 0xFFFF
                self.wr(ss + sp, struct.pack("<HHH", self.reg(UC_X86_REG_IP), self.reg(UC_X86_REG_CS),
                                             self.reg(UC_X86_REG_EFLAGS) & 0xFFFF))
                u.reg_write(UC_X86_REG_SP, sp)
                return self.jump(v[1], v[0])
            f = getattr(self, "int%02x" % no, None)
            if not f:
                raise Stop("interrupt %02x at %04x:%04x" % (no, self.reg(UC_X86_REG_CS), self.reg(UC_X86_REG_IP)))
            f()
        except Exception as e:
            self.err = e; u.emu_stop()

    def carry(self, on):
        f = self.reg(UC_X86_REG_EFLAGS)
        self.u.reg_write(UC_X86_REG_EFLAGS, f | 1 if on else f & ~1)
    def ax(self, v): self.u.reg_write(UC_X86_REG_AX, v & 0xFFFF)

    def int10(self):
        ax = self.reg(UC_X86_REG_AX); ah, al = ax >> 8, ax & 255
        bx, cx, dx = (self.reg(r) for r in (UC_X86_REG_BX, UC_X86_REG_CX, UC_X86_REG_DX))
        if ah == 0:
            self.mode = al
        elif ah == 0x0F:
            self.ax(80 << 8 | self.mode); self.u.reg_write(UC_X86_REG_BX, bx & 255)
        elif ax == 0x1010:
            self.charge("dac")
            self.dac[(bx & 255) * 3:(bx & 255) * 3 + 3] = bytes([dx >> 8 & 63, cx >> 8 & 63, cx & 63])
        elif ax == 0x1001:
            self.overscan = bx >> 8
        elif ah == 0x12:
            self.u.reg_write(UC_X86_REG_BX, 3)
        elif ah == 3:
            self.u.reg_write(UC_X86_REG_DX, 0)
        elif ah in (2, 6, 8, 9, 0x11, 0x1A):
            pass
        else:
            raise Stop("int 10h ax=%04x" % ax)
    def int11(self): self.ax(0x0023)                    # bit 1: there is an FPU
    def int15(self): self.carry(True)
    def int16(self): raise Stop("int 16h")
    def int1a(self):
        t = self.bios_ticks() + 0xA0000
        self.charge("tick")
        self.u.reg_write(UC_X86_REG_CX, t >> 16); self.u.reg_write(UC_X86_REG_DX, t & 0xFFFF); self.ax(0)
    def int33(self):
        ax = self.reg(UC_X86_REG_AX)
        self.charge("pointer")
        k = self.due_mouse()
        if ax == 0:
            self.ax(0xFFFF if self.has_mouse else 0); self.u.reg_write(UC_X86_REG_BX, 2)
        elif ax == 3:
            self.u.reg_write(UC_X86_REG_BX, self.mouse[0])
        elif ax == 0x0B:
            self.u.reg_write(UC_X86_REG_CX, self.mouse[1] & 0xFFFF); self.u.reg_write(UC_X86_REG_DX, self.mouse[2] & 0xFFFF)
            self.mouse[1] = self.mouse[2] = 0
        elif ax == 0x24:
            self.u.reg_write(UC_X86_REG_CX, 0x0200)     # serial mouse, not PS/2
    has_mouse = True
    def due_mouse(self):
        n = self.now()
        while self.events and self.events[0][0] <= n and self.events[0][1] == "mouse":
            _, _, v = self.events.pop(0)
            self.mouse[0] = v[0]; self.mouse[1] += v[1]; self.mouse[2] += v[2]

    def int21(self):
        u = self.u; ax = self.reg(UC_X86_REG_AX); ah, al = ax >> 8, ax & 255
        bx, cx, dx = (self.reg(r) for r in (UC_X86_REG_BX, UC_X86_REG_CX, UC_X86_REG_DX))
        ds = self.reg(UC_X86_REG_DS) * 16; self.carry(False)
        name = lambda: self.cstr(ds + dx).decode("latin1").upper().split("\\")[-1]
        def fail(code): self.ax(code); self.carry(True)
        if ah == 0x30:
            self.ax(0x1606); u.reg_write(UC_X86_REG_BX, 0); u.reg_write(UC_X86_REG_CX, 0)
        elif ah == 0x25:
            self.wr(al * 4, struct.pack("<HH", dx, ds >> 4))
        elif ah == 0x35:
            o, s = struct.unpack("<HH", self.rd(al * 4, 4))
            u.reg_write(UC_X86_REG_BX, o); u.reg_write(UC_X86_REG_ES, s)
        elif ah in (0x4A, 0x33, 0x0D):
            pass
        elif ah == 0x2A:
            y, mo, d = self.date[:3]; u.reg_write(UC_X86_REG_CX, y); u.reg_write(UC_X86_REG_DX, mo << 8 | d); self.ax(0)
        elif ah == 0x2C:
            h, mi, s = self.date[3:]; s = h * 3600 + mi * 60 + s + self.now() // 10**9
            u.reg_write(UC_X86_REG_CX, (s // 3600 % 24) << 8 | s // 60 % 60); u.reg_write(UC_X86_REG_DX, (s % 60) << 8)
            self.charge("tick")
        elif ah == 0x44:
            if al == 0:
                u.reg_write(UC_X86_REG_DX, 0x80D3 if bx < 5 else 0)
            else:
                fail(1)
        elif ah == 0x1A:
            self.dta = ds + dx
        elif ah == 0x2F:
            u.reg_write(UC_X86_REG_ES, self.dta >> 4); u.reg_write(UC_X86_REG_BX, self.dta & 15)
        elif ah in (0x3C, 0x3D, 0x5B):
            n = name()
            if ah == 0x3D and n not in self.files:
                return fail(2)
            if ah == 0x3C:
                self.files[n] = bytearray()
            h = next(i for i in range(5, 99) if i not in self.handles)
            self.handles[h] = [n, 0]; self.ax(h)
        elif ah == 0x3E:
            self.handles.pop(bx, None)
        elif ah == 0x3F:
            if bx not in self.handles:
                return self.ax(0)
            n, p = self.handles[bx]; d = self.files[n][p:p + cx]
            self.wr(ds + dx, d); self.handles[bx][1] += len(d); self.ax(len(d))
        elif ah == 0x40:
            d = self.rd(ds + dx, cx)
            if bx in self.handles:
                n, p = self.handles[bx]; self.files[n][p:p + cx] = d; self.handles[bx][1] += cx
            else:
                self.text += d
            self.ax(cx)
        elif ah == 0x42:
            n, p = self.handles[bx]; o = (cx << 16 | dx); o -= (o >> 31) << 32
            p = o + (0, p, len(self.files[n]))[al]; self.handles[bx][1] = p
            self.ax(p); u.reg_write(UC_X86_REG_DX, p >> 16)
        elif ah == 0x41:
            if self.files.pop(name(), None) is None:
                fail(2)
        elif ah == 0x43:
            if name() in self.files:
                u.reg_write(UC_X86_REG_CX, 0x20)
            else:
                fail(2)
        elif ah == 0x56:
            n = name()
            new = self.cstr(self.reg(UC_X86_REG_ES) * 16 + self.reg(UC_X86_REG_DI)).decode("latin1").upper().split("\\")[-1]
            if n not in self.files or new in self.files:
                return fail(2)
            self.files[new] = self.files.pop(n)
        elif ah in (0x4E, 0x4F):
            if ah == 0x4E:
                ext = name().split(".")[-1]; self.found = [n for n in sorted(self.files) if n.endswith("." + ext)]
            if not self.found:
                return fail(18)
            n = self.found.pop(0)
            self.wr(self.dta + 21, struct.pack("<BHHI", 0x20, 0x6000, 0x1EC4, len(self.files[n])) + n.encode() + b"\0")
        elif ah == 0x4C:
            self.exited = al; self.jump(BIOS, 0xFFE0)
        elif ah == 0x02:
            self.text.append(dx & 255)
        else:
            raise Stop("int 21h ax=%04x at %04x:%04x" % (ax, self.reg(UC_X86_REG_CS), self.reg(UC_X86_REG_IP)))

    # --- running
    def start(self):
        u = self.u
        u.reg_write(UC_X86_REG_DS, PSP); u.reg_write(UC_X86_REG_ES, PSP)
        u.reg_write(UC_X86_REG_SS, self.stack[0]); u.reg_write(UC_X86_REG_SP, self.stack[1])
        self.go(*self.entry)

    def go(self, cs, ip):
        """run until the program ends, Stop is raised or resume() is needed"""
        self.err = None
        self.jump(cs, ip)
        try:
            self.u.emu_start(cs * 16 + ip, BIOS * 16 + 0xFFE0)
        except UcError as e:
            raise RuntimeError("%s at %04x:%04x" % (e, self.reg(UC_X86_REG_CS), self.reg(UC_X86_REG_IP)))
        if self.err:
            raise self.err

    def resume(self): self.go(self.reg(UC_X86_REG_CS), self.reg(UC_X86_REG_IP))

    def call(self, name, f="", *a):
        """call one far function; returns ax, dx. Only after the program has started (boot())."""
        s, o = FN[name] if isinstance(name, str) else name
        u = self.u; sp0 = self.reg(UC_X86_REG_SP); ss = self.reg(UC_X86_REG_SS) * 16
        b = struct.pack("<" + f, *a); b += b"\0" * (len(b) & 1)
        sp = sp0 - len(b); self.wr(ss + sp, b); sp -= 4
        self.wr(ss + sp, struct.pack("<HH", 0xFFE0, BIOS)); u.reg_write(UC_X86_REG_SP, sp)
        self.go(s, o)
        u.reg_write(UC_X86_REG_SP, sp0)
        return self.reg(UC_X86_REG_AX), self.reg(UC_X86_REG_DX)

    def boot(self, until="run_main_menu"):
        """start the program and stop at the entry of a function; then call() works"""
        class Reached(Exception): pass
        on = [True]
        def here(m):
            if on[0]:
                raise Reached()
        self.hook(until, here)
        try:
            self.start()
        except Reached:
            on[0] = False; self.u.reg_write(UC_X86_REG_DS, DS); return self
        raise RuntimeError("ended before %s: %s" % (until, self.text.decode("cp437")))


def far_ptr(a):
    """DGROUP offset -> far pointer as a long"""
    return DS << 16 | a


class RoundOver(Exception):
    pass


def play_round(m, types, tanks=None, settings=None, until="show_rankings"):
    """Boot, skip the menus and play until a function is reached.
    types: computer type of each player (1 Moron ... 7 Cyborg), settings: {name of a global: value}"""
    PL = {n: o for n, o in (("tank_type", 0), ("computer_type", 0x22), ("index", 0xA0))}
    def menu(m):
        m.set("cfg_maxplayers", len(types))
        for k, v in (settings or {}).items():
            m.set(k, v)
        m.ret()
    def setup(m):
        off, seg = m.g("g_current_player", "<HH"); a = seg * 16 + off
        i = struct.unpack("<h", m.rd(a + PL["index"], 2))[0]
        m.wr(a + PL["computer_type"], struct.pack("<h", types[i]))
        m.wr(a + PL["tank_type"], struct.pack("<h", tanks[i] if tanks else i % 6))
        # leave through player_set_name(p, "Player n")
        m.wr(STUB * 16 + 0x40, b"Player %d\0" % (i + 1))
        ss = m.reg(UC_X86_REG_SS) * 16; sp = m.reg(UC_X86_REG_SP) - 12
        m.wr(ss + sp, struct.pack("<HHHHHH", 0x190, STUB, off, seg, 0x40, STUB))
        m.u.reg_write(UC_X86_REG_SP, sp); m.jump(*FN["player_set_name"])
    def over(m):
        raise RoundOver()
    m.hook("run_main_menu", menu); m.hook("player_setup_run", setup); m.hook(until, over)
    try:
        m.start()
    except RoundOver:
        return m
    raise RuntimeError("the program ended: " + m.text.decode("cp437"))


def signed(x): return x - 0x10000 if x & 0x8000 else x


if __name__ == "__main__":
    import time
    t = time.time(); m = Machine(seed=1234).boot()
    print(m.text.decode("cp437")); print("booted: %.1f s real, %.3f s virtual, fpu %d" % (time.time() - t, m.now() / 1e9, m.g(0xBE30)))
    print("random:", [m.call("random_below", "h", 100)[0] for _ in range(10)])
