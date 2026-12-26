"""Sky, land, dirt, discs, meteors, lightning, screen wipes."""
import struct

from oracle_scenes import DS, FN, SCENES, STUB, D, P, at, far_ptr, fnv, game, scene, signed

RANDOM_LAND, SCANNED_LAND, PLAYERS = 0xD4BE, 0xD4CE, 0xD568
SKIES = range(8)
# just before the land of the first round: field and players are there
def before(name, types, **settings):
    """a game up to a function that runs when a scene calls it"""
    def start():
        m = game(types, until=name, **settings)()
        seg, off = FN[name]; m.hooks[seg * 16 + off].pop()
        return m
    return start


before_land = before("setup_round_environment", [1, 7])


def first_turn(**settings):
    """five tanks stand on the land"""
    return before("computer_turn", [1, 7, 3, 5, 2], **settings)


def tanks(s):
    """place of each living tank"""
    return [(i, *struct.unpack("<2h", s.m.rd(DS * 16 + PLAYERS + i * 0xCA + 0xE, 4))) for i in range(5) if s.m.g(PLAYERS + i * 0xCA + 0x18)]


def dig(s, x, y, r):
    s.call("walk_disc", x, y, r, *fn("draw_sky_pixel")); s.call("mark_dirt_radius", x, r)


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
    s.set(g_quiet_sky=0, cfg_sky=1, cfg_mtn_percent=100.0, g_mountains_available=0); s.call("setup_round_environment")
    for bar in (0, 1):
        s.set(cfg_status_bar=bar, g_field_left=0, g_field_right=359, g_field_bottom=479); s.call("setup_play_field"); s.call("draw_field_frame")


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


@scene
def plasma(s):
    m = s.m; s.load()
    for a in ((2, 2, 20), (3, 5, 30), (64, 64, 30), (1, 1, 5), (100, 37, 58), (361, 101, 100), (255, 257, 20), (400, 200, 9), (150, 1, 12)):
        ax, dx = m.call("make_plasma_texture", "3h", *a)
        texture = m.rd(dx * 16, 0x10000) * 2             # offsets wrap: nearly 64K go around the end of the segment
        s.line("plasma %d %d %d = %08x" % (*a, fnv(texture[ax:ax + a[0] * a[1]]) if ax | dx else 0x811C9DC5))


@scene(start=first_turn())
def dirt_falls(s):
    for sky in (0, 1, 5, 2):
        for chance in (100, 0, 50):
            s.set(cfg_sky=sky, g_sky_was_random=0, cfg_suspend_dirt_inv=chance, g_dirt_settling=0); s.call("setup_round_environment")
            s.set(cfg_sound=sky & 1)
            for x, y, r in ((60, 380, 30), (65, 430, 12), (180, 440, 25), (355, 400, 40), (8, 420, 30), (300, 200, 9)):
                dig(s, x, y, r); s.call("settle_dirt")
            s.call("earth_disrupter_hit", 100, 200)
    s.set(g_wall_type=1, g_walls_wrap=1); dig(s, 5, 400, 40); s.call("drop_dirt")
    s.call("mark_dirt_columns", 400, 500); s.call("mark_dirt_columns", -5, 2); s.call("mark_dirt_columns", 3, 2)


@scene(start=first_turn(cfg_suspend_dirt_inv=100))
def dirt_weapons(s):
    for weapon in range(48):
        if s.m.rd(DS * 16 + 0x11F6 + weapon * 0x34 + 0xA, 4) == struct.pack("<HH", *reversed(FN["dirt_ball_hit"])):
            s.set(g_current_weapon=weapon); s.call("dirt_ball_hit", 60 * (weapon % 6) + 20, 200)
    for wall, sound, extra in ((0, 0, 0), (1, 1, 0), (5, 0, 0), (5, 1, 1), (3, 0, 1)):
        s.set(g_wall_type=wall, g_walls_wrap=wall == 1, cfg_sound=sound, cfg_extra_dirt=extra)
        for x, y in ((180, 300), (4, 200), (355, 260), (100, 29), (2, 150), (357, 220), (90, 460)):
            s.call("setup_round_environment") if x == 180 else None
            s.call("dirt_charge_hit", x, y)
    s.call("setup_round_environment")
    for i, x, y in tanks(s):
        s.m.wr(DS * 16 + at("g_dying_tank"), struct.pack("<HH", PLAYERS + i * 0xCA, DS)); s.stale = True
        s.call("dirt_charge_hit", x, y)
    s.m.wr(DS * 16 + at("g_dying_tank"), bytes(4)); s.stale = True; s.call("dirt_charge_hit", 180, 300)


@scene(start=first_turn(cfg_suspend_dirt_inv=100))
def tanks_fall(s):
    m = s.m
    for impact, wind, wall, delay in ((1, 0, 0, 0), (0, 150, 1, 5), (0, -90, 0, 0), (1, -200, 2, 20)):
        for ready, threshold, stock in ((0, 0, 3), (1, 0, 3), (1, 8, 2), (1, 0, 0)):
            for i, x, y in tanks(s):
                a = DS * 16 + PLAYERS + i * 0xCA
                m.wr(a + 0x28, struct.pack("<h", ready)); m.wr(a + 0x2C, struct.pack("<h", threshold)); m.wr(a + 0xA2, struct.pack("<l", 10000))
                off, seg = struct.unpack("<HH", m.rd(a + 0xB2, 4)); m.wr(seg * 16 + off + 2 * m.g("g_item_parachute"), struct.pack("<h", stock))
            s.set(cfg_damage_tanks_on_impact=impact, g_wind=wind, g_wall_type=wall, g_walls_wrap=wall == 1, cfg_falling_delay=delay)
            for i, x, y in tanks(s):
                s.call("predict_fall_damage", P(i)); dig(s, x + 3 * i - 6, y + 14, 12)
                s.call("predict_fall_damage", P(i)); s.call("find_unsupported_tanks")
                if ready:
                    s.call("fall_step"); s.call("fall_step")
                s.call("drop_tanks")
    # one tank onto another
    a, b = tanks(s)[:2]; m.wr(DS * 16 + PLAYERS + b[0] * 0xCA + 0xE, struct.pack("<2h", a[1] + 4, a[2] - 40)); s.stale = True
    s.call("drop_tanks")


@scene(start=first_turn())
def free_ways(s):
    m = s.m; s.load()
    for i, x, y in tanks(s):
        for which in ("tanks", "enemies"):
            left, right = 0xF000, 0xF002
            r = m.call("count_%s_by_side" % which, "3I", far_ptr(PLAYERS + i * 0xCA), far_ptr(left), far_ptr(right))[0]
            s.line("sides %s %d = %d %d %d" % (which, i, m.g(left), m.g(right), signed(r)))
        for angle, power in ((45, 200), (0, 500), (86, 500), (20, 100), (60, 1000), (5, 400)):
            a = DS * 16 + PLAYERS + i * 0xCA; m.wr(a + 0x92, struct.pack("<h", angle)); m.wr(a + 0x9E, struct.pack("<h", power)); s.stale = True
            s.call("barrel_clear_distance", P(i))
            r = m.call("barrel_is_clear", "2I", far_ptr(PLAYERS + i * 0xCA), far_ptr(0xF000))[0]
            s.line("barrel %d = %s" % (i, m.g(0xF000) if r else "no"))
        for to in ((3, 30), (400, 100), (180, 476), (x, 0), (x, y)):
            s.call("clear_path_length", x, y - 12, *to)


@scene(start=first_turn(cfg_sky=3, cfg_suspend_dirt_inv=100))
def storm(s):
    for hostile, sound, wall in ((0, 0, 0), (0, 1, 1), (1, 1, 0), (1, 0, 1)):
        s.set(cfg_hostile_environment=hostile, cfg_sound=sound, g_wall_type=wall, g_walls_wrap=wall)
        for i in range(12):
            s.call("lightning_strike")
        for i in range(12):
            s.call("hostile_sky_event", 1 if i else 2)
        for i in range(4):
            s.call("thunder")
    s.set(cfg_sky=0); s.call("thunder"); s.call("lightning_strike"); s.call("hostile_sky_event", 1)


@scene(start=first_turn(cfg_sky=2, cfg_suspend_dirt_inv=100))
def meteors(s):
    for sound in (0, 1):
        s.set(cfg_sound=sound)
        for i in range(12):
            s.call("meteor_strike")
        for i in range(10):
            s.call("hostile_sky_event", 1)
        for i, x, y in tanks(s):
            s.call("meteor_hit", x, y - 2)
        s.call("meteor_hit", 100, 470); s.call("meteor_fly", 10, 31, 350, 60, 180, 35); s.call("meteor_fly", 100, 40, 110, 44, 103, 41)


@scene(start=first_turn(cfg_suspend_dirt_inv=100))
def static_ball(s):
    for wall, sound in ((0, 0), (1, 1)):
        s.set(g_wall_type=wall, g_walls_wrap=wall, cfg_sound=sound)
        for i, x, y in tanks(s)[::2]:
            s.call("death_static_ball", x, y)
        s.call("death_static_ball", 5, 100)


def deaths(name, simultaneous=False, **settings):
    """four of five tanks die, then they come back to life, again and again"""
    @scene(start=first_turn(cfg_suspend_dirt_inv=100, **settings))
    def f(s):
        places = tanks(s); living = s.m.g("g_living_players")
        if simultaneous:
            s.set(cfg_play_mode=1, cfg_status_bar=1, cfg_sound=1); s.m.call("layout_status_simultaneous")
        for again in range(12):
            for i, x, y in places:
                a = DS * 16 + PLAYERS + i * 0xCA
                s.m.wr(a + 0xE, struct.pack("<2h", x, y)); s.m.wr(a + 0x18, b"\1\0"); s.m.wr(a + 0xA2, struct.pack("<l", 100))
            s.set(g_living_players=living, g_sky_was_random=0); s.call("setup_round_environment")
            for i, x, y in places[again % 2:][:4]:
                s.call("tank_dies", P(i))
    f.__name__ = name
    SCENES[name] = (f, *SCENES.pop("f")[1:])


deaths("deaths")
deaths("deaths_simultaneous", simultaneous=True)
deaths("deaths_in_cavern", cfg_sky=5, cfg_talking_tanks=2)


@scene(start=first_turn(cfg_suspend_dirt_inv=100))
def flying_apart(s):
    for i, x, y in tanks(s):
        s.set(g_walls_wrap=i & 1); s.call("tank_fly_apart", P(i))
