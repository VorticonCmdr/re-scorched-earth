"""Sky, land, dirt, discs, meteors, lightning, screen wipes."""
import struct

from oracle_scenes import DS, FN, STUB, D, at, game, scene, signed

RANDOM_LAND, SCANNED_LAND = 0xD4BE, 0xD4CE
SKIES = range(8)
# just before the land of the first round: field and players are there
def before_land():
    m = game([1, 7], until="setup_round_environment")()
    seg, off = FN["setup_round_environment"]; m.hooks[seg * 16 + off].pop()     # from now on it runs
    return m


def fn(name):
    """a function as an argument: offset and segment"""
    seg, off = FN[name]
    return signed(off), signed(seg)


def field(s):
    return [s.m.g("g_field_" + n) for n in ("left", "bottom", "right", "top")]


def paint(s, this, *a):
    s.call("landscape_draw", signed(this), signed(DS), *(a or field(s)))


def record(s, offset, *values):
    """write into a record of the data segment"""
    s.m.wr(DS * 16 + offset, struct.pack("<%dh" % len(values), *values)); s.stale = True


@scene(start=before_land)
def land_skies(s):
    for sky in SKIES:
        for percent in (0.0, 100.0):
            s.set(cfg_sky=sky, g_sky_was_random=0, cfg_mtn_percent=percent)
            for i in range(3):
                s.call("setup_round_environment")
    s.set(cfg_sky=7, g_sky_was_random=0, cfg_mtn_percent=40.0)
    for i in range(25):
        s.call("setup_round_environment")


@scene(start=before_land)
def land_settings(s):
    for wall in range(8):
        s.set(cfg_elastic=wall, cfg_random_land=wall & 1, cfg_max_wind=(0, 5, 100, 200)[wall & 3], cfg_mtn_percent=0.0, cfg_changing_wind=wall & 1)
        s.call("setup_round_environment")
        for i in range(4):
            s.call("draw_wind"); s.call("set_wall_color"); s.call("pick_dirt_color")
    for sky in (0, 5, 6):
        for shape in ((0, 0, 0), (100, 0, 0), (100, 100, 0), (100, 100, 1), (50, 20, 1), (5, 90, 1)):
            s.set(cfg_sky=sky, g_sky_was_random=0); record(s, RANDOM_LAND + 0xA, *shape)
            paint(s, RANDOM_LAND); paint(s, RANDOM_LAND)
    s.set(g_quiet_sky=1, cfg_sky=4); paint(s, RANDOM_LAND, 100, 300, 250, 100)


@scene(start=before_land)
def land_mountains(s):
    names = sorted(f for f in s.m.files if f.endswith(".MTN"))
    assert len(names) == 10
    for name in names:
        for sky in (0, 6, 2):
            s.set(cfg_sky=sky, g_sky_was_random=0)
            s.call("mountain_set_file", signed(SCANNED_LAND), signed(DS), name.encode())
            paint(s, SCANNED_LAND); paint(s, SCANNED_LAND, 60, 350, 260, 150); paint(s, SCANNED_LAND, 3, 476, 356, 440)
    s.set(cfg_sky=5); paint(s, SCANNED_LAND)
    s.set(cfg_sky=0); s.call("mountain_set_file", signed(SCANNED_LAND), signed(DS), b"NOTHERE.MTN"); paint(s, SCANNED_LAND)
    s.set(g_mountain_count=-1); s.call("mountain_count"); s.call("mountain_count")
    for i in range(12):
        s.call("mountain_choose_random", signed(SCANNED_LAND), signed(DS))


@scene(start=before_land)
def land_sines(s):
    s.set(cfg_sky=1); s.call("setup_sky")
    for i in range(12):
        s.call("sine_land_choose_waves", 354, 420 - 30 * i)
    for i in range(12):
        record(s, RANDOM_LAND + 2, i // 4 % 2, 476, 30, 1 if i % 2 else -1)
        s.call("land_draw_sines", signed(RANDOM_LAND), signed(DS), 3, 476, 356, 30)


@scene(start=before_land)
def land_pixels(s):
    for sky in SKIES:
        s.set(cfg_sky=sky, g_sky_was_random=0); s.call("setup_sky")
        for i in range(300):
            s.call("draw_sky_pixel", (i * 47) % 354 + 3, (i * 131) % 440 + 30)
        for show in (1, 0):
            s.call("black_sky_show", show)
    for mask in (0, 1, 0x6E, -1, -32768, 0x18):
        s.call("set_dirt_color_mask", mask)
        for i in range(12):
            s.call("draw_dirt_pixel", 20 + i, 100)
    s.call("free_sky")


@scene(start=before_land)
def discs(s):
    s.set(cfg_sky=3); s.call("setup_sky")
    sky, dirt = fn("draw_sky_pixel"), fn("draw_dirt_pixel")
    for wrap in (0, 1):
        for aspect in (0.0, 0.8, 1.0, 1.3):
            s.set(g_walls_wrap=wrap, g_wall_type=wrap)
            if aspect:
                s.call("set_pixel_aspect", D(aspect))
            for i, (x, y, r) in enumerate(((180, 240, 0), (100, 200, 1), (120, 300, 30), (5, 100, 40), (350, 400, 45), (180, 470, 60), (200, 32, 33), (2, 200, 9), (358, 150, 9), (180, 240, 300))):
                s.call("draw_ring_colored", x, y, r, i + 1); s.call("draw_disc_colored", x, y, r // 2, i + 20)
                s.call("draw_disc_ring", x, y, r, i + 20, i + 20, 0x50); s.call("draw_disc_ring", x, y, r, 0x50, 0x68, i + 40)
                if r < 100:
                    s.call("walk_ring", x, y, r, *sky); s.call("walk_disc_ring", x, y, r + 2, 0, 0x68, *dirt); s.call("walk_disc", x, y, r, *sky)


@scene(start=before_land)
def distances(s):
    points = [(0, 0), (3, 40), (356, 40), (180, 240), (355, 470), (-200, 7), (30000, -20000), (-30000, 100)]
    for wall in (0, 1):
        for aspect in (0.7, 1.0, 1.4):
            s.set(g_wall_type=wall, g_distance_wrapped=0); s.call("set_pixel_aspect", D(aspect))
            for a in points:
                for b in points:
                    # push words of cs:30h, call far, take them off, fstpt cs:20h, retf: the result is on the stack of the FPU
                    seg, off = FN["distance_squared"]
                    s.m.wr(STUB * 16 + 0x30, struct.pack("<4h", *a, *b))
                    push = b"".join(b"\x2e\xff\x36" + struct.pack("<H", v) for v in (0x36, 0x34, 0x32, 0x30))
                    s.m.wr(STUB * 16 + 0x310, push + struct.pack("<BHH", 0x9A, off, seg) + bytes.fromhex("83c4082edb3e2000cb"))
                    s.m.call((STUB, 0x310)); r = struct.unpack("<QH", s.m.rd(STUB * 16 + 0x20, 10))
                    s.line("distance %d %d %d %d = %016x %04x" % (*a, *b, *r))
                    s.m.set(at("g_distance_wrapped"), 0)     # the port does this too after each line


@scene
def wipes(s):
    for f in ("screen_wipe", "wipe_blocks_ordered", "wipe_blocks_random", "wipe_radial", "wipe_from_centre", "wipe_blinds", "wipe_columns", "wipe_shrinking_frames"):
        for a in ((10, 20, 300, 400), (5, 5, 17, 9), (0, 0, 359, 479), (100, 100, 100, 100), (50, 60, 203, 63)):
            s.call("x360_fill_box", 0, 0, 359, 479, 77); s.call(f, *a)
    s.call("screen_wipe", 300, 200, 20, 100)
