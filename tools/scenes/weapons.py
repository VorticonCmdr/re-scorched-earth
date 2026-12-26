"""Weapons, shots in flight, guidance and the ways to die, on the land of a real round with four tanks."""
import math
import struct
from oracle_scenes import D, DATA, DG, DS, FN, P, at, far_ptr, game, scene

NAMES = ("baby_missile missile baby_nuke nuke leapfrog funky mirv deaths_head napalm hot_napalm tracer smoke_tracer baby_roller roller "
         "heavy_roller riot_charge riot_blast riot_bomb heavy_riot_bomb baby_digger digger heavy_digger baby_sandhog sandhog heavy_sandhog "
         "dirt_clod dirt_ball ton_of_dirt liquid_dirt dirt_charge earth_disrupter plasma_blast laser").split()
OFFSETS = dict(tank_type=0, x=0xE, y=0x10, tip_x=0x12, tip_y=0x14, alive=0x18, computer_type=0x22, shots_in_flight=0x2E, target_x=0x3A,
               target_y=0x3C, angle=0x92, facing=0x94, shield_energy=0x96, mag_charge=0x98)
NONE, WRAP, PADDED, RUBBER, SPRING, CONCRETE = range(6)


def player(s, i, **v):
    a = DG + at("g_players") + 0xCA * i
    for n, x in v.items():
        s.m.wr(a + OFFSETS[n], struct.pack("<h", x))
    s.stale = True


def get(s, i, n):
    return struct.unpack("<h", s.m.rd(DG + at("g_players") + 0xCA * i + OFFSETS[n], 2))[0]


def shield(s, i, kind):
    s.m.wr(DG + at("g_players") + 0xCA * i + 0xC6, struct.pack("<I", far_ptr(0x616C + 16 * kind)))
    player(s, i, shield_energy=50 if kind else 0)


def item(s, i, n, count):
    m = s.m; o, seg = struct.unpack("<HH", m.rd(DG + at("g_players") + 0xCA * i + 0xB2, 4))
    m.wr(seg * 16 + o + 2 * n, struct.pack("<h", count)); s.stale = True


def heal(s):
    """all tanks live and have all their health; they are human, because the comments of a computer player are not in the snapshot"""
    n = s.m.g(at("cfg_maxplayers"))
    for i in range(n):
        s.m.wr(DG + at("g_players") + 0xCA * i + 0xA2, struct.pack("<i", 100)); player(s, i, alive=1, computer_type=0)
    s.set(g_living_players=n)


def aim(s, i, weapon):
    """player i is about to shoot"""
    heal(s)
    s.m.set(at("g_current_player"), far_ptr(at("g_players") + 0xCA * i), f="<I")
    s.set(g_current_weapon=weapon, g_guidance_in_use=s.m.g(at("g_item_no_guidance")), g_shot_has_trigger=0)


def walls(s, kind):
    s.set(g_wall_type=kind, cfg_elastic=kind, g_walls_wrap=int(kind == WRAP))


def fire(s, i, power, angle):
    a = math.radians(angle)
    x = get(s, i, "x") + round(10 * math.cos(a)); y = get(s, i, "y") - 4 - round(12 * math.sin(a))
    player(s, i, tip_x=x, tip_y=y, angle=angle if angle < 91 else 180 - angle, facing=1 if angle < 90 else -1)
    return s.call("fire_shot", x, y, power, angle)


def arena(types=(1, 4, 5, 7), **v):
    """up to the first shot; computer players only choose what to do, so they do not disturb"""
    v = dict(dict(cfg_elastic=0), **v)
    begin = game(list(types), until="fire_shot", **v)
    def start():
        m = begin()
        seg, off = FN["fire_shot"]; m.hooks[seg * 16 + off].clear()
        return m
    return start


def toward(s, i, j):
    """an angle and a power that go about from tank i to tank j"""
    d = get(s, j, "x") - get(s, i, "x")
    return (60 if d > 0 else 120), int(min(1000, 50 * math.sqrt(0.2 * abs(d) / math.sin(math.radians(120)))))


def one_weapon(w):
    def f(s):
        for i, j, wall in ((0, 1, NONE), (1, 0, WRAP), (2, 3, SPRING), (3, 2, NONE)):
            aim(s, i, w); walls(s, wall)
            angle, power = toward(s, i, j)
            fire(s, i, power, angle)
        # straight down on the own tank, far away to the side, and into the land beside it
        aim(s, 0, w); fire(s, 0, 120, 91)
        aim(s, 1, w); walls(s, CONCRETE); fire(s, 1, 1000, 45)
        aim(s, 2, w); s.set(cfg_tunnelling=1); fire(s, 2, 300, 10); s.set(cfg_tunnelling=0)
        aim(s, 3, w); s.set(cfg_sound=1); fire(s, 3, 400, 75); s.set(cfg_sound=0)
        aim(s, 0, w); s.set(cfg_play_mode=2); fire(s, 0, 500, 60)
        for _ in range(400):
            if s.m.g(at("g_projectiles_active")) == 0:
                break
            s.call("update_projectiles")
    f.__name__ = "weapon_%02d_%s" % (w, NAMES[w])
    f.__module__ = __name__
    scene(f, arena(seed=w + 1))


for w in range(33):
    one_weapon(w)


@scene(start=arena(seed=40))
def flight_walls(s):
    for wall in (NONE, WRAP, PADDED, RUBBER, SPRING, CONCRETE):
        for angle, power in ((30, 900), (150, 900), (89, 1000), (5, 700), (91, 400)):
            aim(s, 1, 10); walls(s, wall); s.set(g_wind=(angle - 80) // 4); fire(s, 1, power, angle)


@scene(start=arena(seed=41))
def flight_options(s):
    options = (dict(cfg_fly_sound=1), dict(cfg_fly_sound=2), dict(cfg_trace=1), dict(g_draw_shot_fn=0x1A3B), dict(g_invisible_shots=1),
               dict(g_air_drag=0.995), dict(cfg_edges_extend=0), dict(cfg_edges_extend=300), dict(cfg_fire_delay=0), dict(g_fast_mode=1),
               dict(cfg_tunnelling=1), dict(cfg_gravity=0.05), dict(cfg_gravity=1.0), dict(g_machine_speed=0), dict(g_is_cavern=1),
               dict(cfg_sound=1, cfg_fly_sound=2))
    for n, v in enumerate(options):
        old = {k: s.m.g(at(k), "<d" if isinstance(x, float) else "<h") for k, x in v.items()}
        aim(s, n % 4, n % 2); walls(s, (RUBBER, NONE, SPRING)[n % 3]); s.set(**v)
        fire(s, n % 4, 700, 20 + 9 * n); aim(s, n % 4, 11); fire(s, n % 4, 500, 170 - 9 * n)
        s.set(**old)
        s.call("projectile_apex_y", 200, 10 * n, 60 * n)


@scene(start=arena(seed=44))
def cavern_top(s):
    """above the top row a shot explodes at each pixel of a step (bug 22), but only without walls that stop it"""
    s.set(g_is_cavern=1)
    for wall in (NONE, WRAP, RUBBER, CONCRETE):
        for i, w, angle in ((0, 0, 88), (1, 1, 95), (2, 6, 80)):
            aim(s, i, w); walls(s, wall); fire(s, i, 1000, angle)


@scene(start=arena(seed=42))
def guidance(s):
    g = lambda n: s.m.g(at(n))
    for k, name in enumerate(("g_item_heat_guidance", "g_item_horz_guidance", "g_item_vert_guidance", "g_item_lazy_boy", "g_item_bal_guidance")):
        for i, j, wall in ((0, 1, NONE), (1, 0, WRAP), (2, 3, RUBBER), (3, 0, NONE), (0, 3, WRAP), (2, 1, SPRING)):
            aim(s, i, (0, 2, 6)[k % 3]); walls(s, wall)
            tx, ty = get(s, j, "x"), get(s, j, "y") - 3
            player(s, i, target_x=tx, target_y=ty)
            # to a tank, or to a place on the ground
            target = far_ptr(at("g_players") + 0xCA * j) if j else far_ptr(at("g_dirt_red"))
            s.m.wr(DG + at("g_players") + 0xCA * i + 0xAE, struct.pack("<I", target))
            s.set(g_guidance_in_use=g(name))
            angle, power = toward(s, i, j); fire(s, i, power + 40, angle)
            aim(s, i, 0); s.set(g_guidance_in_use=g(name)); fire(s, i, 600, 85 if angle < 90 else 95)
    for n in range(48):
        s.call("is_guidance_item", n)


@scene(start=arena(seed=43))
def shields(s):
    for kind in range(6):
        for w in (0, 3, 6, 12, 32):
            aim(s, 0, w); walls(s, NONE if w else RUBBER)
            shield(s, 1, kind); s.call("refresh_all_magnets")
            shield(s, 0, kind); angle, power = toward(s, 0, 1); fire(s, 0, power, angle)
        shield(s, 1, 0); shield(s, 0, 0); s.call("refresh_all_magnets")


@scene(start=arena(seed=56))
def drawn_shields(s):
    """shots that meet the pixels of a shield: they pass, bounce, or damage it"""
    for kind in range(1, 6):
        for n, w in enumerate((0, 3, 10, 0, 6, 12, 32, 1)):
            aim(s, 0, w); walls(s, (NONE, RUBBER)[n % 2]); s.set(cfg_sound=n & 1)
            shield(s, 1, kind); s.call("draw_shield", P(1), 1)
            angle, power = toward(s, 0, 1); fire(s, 0, power + 8 * n - 24, angle)
            # from above and from the side
            x, y = get(s, 1, "x"), get(s, 1, "y")
            for dx, dy, p, a in ((3, 60, 100, 270), (-40, 12, 400, 0), (40, 14, 300, 181), (-9, 50, 200, 290)):
                aim(s, 0, w); shield(s, 1, kind); s.call("draw_shield", P(1), 1); s.call("fire_shot", x + dx, y - dy, p, a)
            shield(s, 1, 0)
    s.call("refresh_all_magnets")


@scene(start=arena(seed=57))
def teleported_shots(s):
    """no kind of shield uses teleport_shot, so it is called alone"""
    s.set(cfg_play_mode=2, cfg_fire_delay=20)
    for n in range(12):
        aim(s, n % 4, (0, 10)[n % 2]); s.set(cfg_play_mode=2); fire(s, n % 4, 300 + 40 * n, 40 + 8 * n)
        s.call("update_projectiles"); shield(s, 1, 1 + n % 5); s.call("teleport_shot", P(1), 0)
        for _ in range(3):
            s.call("update_projectiles")


@scene(start=arena(seed=58))
def magnets(s):
    """shots of all modes above shields that push them away"""
    for n in range(18):
        mode, w = (0, 2, 1)[n % 3], (0, 10, 6, 11, 3, 0)[n % 6]
        aim(s, 0, w); walls(s, (NONE, WRAP, RUBBER)[n // 6]); s.set(cfg_play_mode=mode, cfg_fire_delay=20)
        for i, charge in ((1, 60 - n), (2, 20), (0, 15)):
            shield(s, i, 1 + (n + i) % 5); player(s, i, mag_charge=charge)
        s.call("refresh_all_magnets")
        for angle in (60, 85, 120):
            aim(s, 0, w); s.set(cfg_play_mode=mode); fire(s, 0, 500 + 20 * n, angle)
        x, y = get(s, 1, "x"), get(s, 1, "y")
        aim(s, 0, w); s.set(cfg_play_mode=mode); s.call("fire_shot", x - 15, y - 80, 100, 300)
        for _ in range(600):
            if s.m.g(at("g_projectiles_active")) == 0:
                break
            s.call("update_projectiles")
    s.set(cfg_play_mode=0)
    s.call("remove_all_projectiles")


@scene(start=arena(seed=44))
def triple_turret(s):
    for w in (0, 1, 2):
        for mode in (0, 2):
            for angle in (5, 45, 88, 100, 178):
                aim(s, 1, w); player(s, 1, tank_type=6); s.set(cfg_play_mode=mode); fire(s, 1, 450, angle)
                for _ in range(500):
                    if s.m.g(at("g_projectiles_active")) == 0:
                        break
                    s.call("update_projectiles")


@scene(start=arena(seed=45))
def many_shots(s):
    s.set(cfg_play_mode=2, cfg_fire_delay=20)
    for n in range(30):
        aim(s, n % 4, (0, 6, 10, 12, 7, 11)[n % 6]); s.set(cfg_play_mode=2, g_guidance_in_use=s.m.g(at("g_item_no_guidance")) + n % 5)
        fire(s, n % 4, 300 + 20 * n, 40 + 3 * n)
        for _ in range(4):
            s.call("update_projectiles")
    s.call("remove_all_projectiles")
    for n in range(105):
        aim(s, n % 4, 10); fire(s, n % 4, 900, 60 + n % 60)
    s.call("update_projectiles"); s.call("remove_all_projectiles"); s.call("compute_step_rates")


@scene(start=arena(seed=46))
def lasers(s):
    for n, (wall, power, angle) in enumerate(((NONE, 1000, 3), (WRAP, 1000, 177), (RUBBER, 300, 60), (NONE, 1000, -20), (WRAP, 800, 200), (NONE, 200, 270))):
        aim(s, n % 4, 32); walls(s, wall); shield(s, n % 4, n % 6)
        s.call("laser_fire", 100 + 30 * n, 200, power, D(math.radians(angle)))
        s.m.wr(DG + at("g_weapons") + 32 * 0x34 + 0x18, struct.pack("<h", 1))
        aim(s, n % 4, 32); s.call("laser_fire", 100 + 30 * n, 200, power, D(math.radians(angle)))
        s.m.wr(DG + at("g_weapons") + 32 * 0x34 + 0x18, struct.pack("<h", 0)); s.load()


@scene(start=arena(seed=47))
def plasma_dialog(s):
    battery = s.m.g(at("g_item_battery"))
    for n, codes in ((0, ()), (4, (0x05, 0x85, 0x1C, 0x9C)), (12, (0x0B, 0x8B, 0x03, 0x83, 0x39, 0xB9)), (3, (0x0A, 0x8A, 0x0A, 0x8A, 0x1C, 0x9C))):
        aim(s, 0, 31); item(s, 0, battery, n); s.load()
        for i, c in enumerate(codes):
            s.key(60 * (i + 1), c)
        s.call("plasma_fire", get(s, 0, "x"), get(s, 0, "y"))


@scene(start=arena(seed=48))
def blasts(s):
    for n, (x, y, size, settle) in enumerate(((100, 300, 10, 1), (3, 400, 45, 0), (358, 440, 31, 1), (200, 470, 80, 1), (180, 350, 0, 0), (250, 60, 39, 1))):
        for texture in (True, False):
            aim(s, 0, n)
            old = s.m.rd(DG + 0x5104, 4)
            if not texture:
                s.m.wr(DG + 0x5104, bytes(4)); s.stale = True
            s.call("explode", x, y, size, settle)
            s.m.wr(DG + 0x5104, old); s.stale = True
    # the plasma ball without a texture
    for n, wall in enumerate((NONE, WRAP)):
        aim(s, n, 31); walls(s, wall); s.m.wr(DG + 0x5104, bytes(4)); s.load()
        s.call("plasma_fire", get(s, n, "x"), get(s, n, "y"))
        s.m.wr(DG + 0x5104, old); s.stale = True


def death(name, call, seed):
    def f(s):
        for n, wall in enumerate((NONE, WRAP, RUBBER, NONE)):
            aim(s, n, n); walls(s, wall); s.set(cfg_sound=n & 1)
            call(s, n)
            s.call("settle_after_shot")
        # as near to the edges as a tank can be
        for x in (12, 347) * 4:
            aim(s, 2, 3); walls(s, WRAP); player(s, 2, x=x, tip_x=get(s, 2, "tip_x") - get(s, 2, "x") + x)
            # Beyond the right edge the original looks for the stars and clouds behind the end of its table. This sky has none.
            if x == 347:
                s.set(cfg_sky=1)
            call(s, 2)
    f.__name__ = name; f.__module__ = __name__
    scene(f, arena(seed=seed))


XY = lambda s, n: (get(s, n, "x"), get(s, n, "y"))
death("death_by_flames", lambda s, n: s.call("death_flames", *XY(s, n)), 50)
death("death_by_melting", lambda s, n: s.call("death_melt", P(n)), 51)
death("death_by_fuzzy_blast", lambda s, n: s.call("fuzzy_blast_death", *XY(s, n)), 52)
death("death_by_stars", lambda s, n: s.call("death_star_burst", *XY(s, n)), 53)
death("death_by_funky_bomb", lambda s, n: s.call("funky_explode", *XY(s, n), -1), 54)
death("death_by_weapon", lambda s, n: s.call("tank_dies", P(n)), 55)
