#!/usr/bin/env python3
"""Proves the video model of oracle.py: the game's own drawing code (x360mode.asm, palette.asm) runs on
emulated VGA ports, the model runs beside it, and planes, colours, results and image buffers must be equal."""
import random, sys
from oracle import *

BUF = 0x90000000                # far pointer 9000:0000
n = int(sys.argv[1]) if len(sys.argv) > 1 else 3000
model, real = Machine(seed=1).boot("init_graphics"), Machine(seed=1, real_vga=True).boot("init_graphics")
rnd = random.Random(1); seen = {}
for m in (model, real):
    m.call("x360_set_mode")


def state(m):
    pl = m.planes if m.real_vga else [m.rd(m.plane(p), 0x10000) for p in range(4)]
    return [bytes(p) for p in pl], bytes(m.dac), m.rd(0x90000, 4 + 80 * 80), m.rd(DG + 0x6862, 768)


def both(name, f, *a):
    r = [m.call(name, f, *a) for m in (model, real)]
    seen[name] = seen.get(name, 0) + 1
    if name == "x360_get_pixel" and r[0][0] != r[1][0]:
        sys.exit("%s%r: model %r, original %r" % (name, a, r[0], r[1]))
    x, y = state(model), state(real)
    for what, p, q in zip(("planes", "dac", "image buffer", "palette buffer"), x, y):
        if p != q:
            sys.exit("%s%r after %d calls: %s differ" % (name, a, sum(seen.values()), what))


both("x360_get_image", "4hI", 10, 10, 40, 50, BUF)     # so that put_image has a picture
for i in range(n):
    wild = rnd.random() < .3    # also outside of the screen: shots leave the field
    X = lambda: rnd.randint(-400, 800) if wild else rnd.randint(0, 359)
    Y = lambda: rnd.randint(-300, 900) if wild else rnd.randint(0, 479)
    x, y, c = X(), Y(), rnd.randint(0, 255)
    w, h = rnd.randint(0, 70), rnd.randint(0, 70)
    k = rnd.randrange(10)
    if k in (5, 6):             # across 0 the original runs over all 65536 rows, and get_image over all memory
        w = min(w, -x - 1) if x < 0 else w
        h = min(h, -y - 1) if y < 0 else h
    if k == 0: both("x360_put_pixel", "3h", x, y, c)
    elif k == 1: both("x360_get_pixel", "2h", x, y)
    elif k in (2, 3): both("x360_hline", "4h", x, X() if rnd.random() < .5 else x + w, y, c)
    elif k == 4: both("x360_vline", "4h", x, y, Y(), c)
    elif k == 5: both("x360_fill_box", "5h", x, y, x + w, y + h, c)
    elif k == 6: both("x360_get_image", "4hI", x, y, x + w, y + h, BUF)
    elif k == 7: both("x360_put_image", "2hI", x, y, BUF)
    elif k == 8:
        f = rnd.randint(0, 255); both("palette_write", "2h", f, rnd.randint(1, 256 - f))
    else:
        f = rnd.randint(0, 250); both(rnd.choice(["palette_read", "palette_rotate"]), "2h", f, rnd.randint(2, 256 - f))
print("equal:", ", ".join("%s %d" % t for t in sorted(seen.items())))
