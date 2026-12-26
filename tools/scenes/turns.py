"""Tanks, shields, status bar, panels, talking tanks and the course of a round."""
import itertools
import random
import struct

from oracle_scenes import DATA, DG, FN, P, S, at, far_ptr, game, scene

TYPES = [1, 7, 3, 0, 5, 2]
OFFSETS = dict(tank_type=0, half_width=8, height=0xA, parachute_open=0xC, x=0xE, y=0x10, barrel_x=0x12, barrel_y=0x14,
               weapon=0x16, alive=0x18, color=0x1A, computer_type=0x22, parachute_ready=0x28, trigger_on=0x2A,
               parachute_threshold=0x2C, team=0x30, angle=0x92, facing=0x94, shield_energy=0x96, mag_charge=0x98,
               guidance=0x9A, max_power=0x9C, power=0x9E)


def ready(until="sequential_round_loop", types=TYPES, tanks=(0, 1, 2, 3, 4, 5), **settings):
    """a landscape with six tanks at the start of round 1; `until` runs from now on"""
    def start():
        m = game(types, until=until, tanks=tanks, **settings)()
        seg, off = FN[until]; m.hooks[seg * 16 + off].pop()
        return m
    return start


def change(s, **v):
    """compares everything before Python changes the memory: the load after it would hide a difference"""
    if not s.stale:
        s.compare()
    s.set(**v)


def player(s, i, **v):
    """fields of a player"""
    change(s)
    for n, x in v.items():
        o = DATA["g_players"] + 0xCA * i
        if n == "health":
            s.m.wr(DG + o + 0xA2, struct.pack("<i", x))
        elif n == "shield":
            s.m.wr(DG + o + 0xC6, struct.pack("<I", far_ptr(DATA["g_shield_types"] + 16 * x)))
        else:
            s.m.wr(DG + o + OFFSETS[n], struct.pack("<h", x))


def stock(s, i, **items):
    """the inventory of a player: g_item_... without the first part, or w5 for weapon 5"""
    change(s)
    o, g = struct.unpack("<HH", s.m.rd(DG + DATA["g_players"] + 0xCA * i + 0xB2, 4))
    for n, x in items.items():
        item = int(n[1:]) if n[1:].isdigit() else s.m.g(at("g_item_" + n))
        s.m.wr(g * 16 + o + 2 * item, struct.pack("<h", x))


def current(s, i):
    """whose turn it is"""
    change(s); s.m.wr(DG + DATA["g_current_player"], struct.pack("<I", far_ptr(DATA["g_players"] + 0xCA * i)))


def current_shield(s, k):
    change(s); s.m.wr(DG + at("g_current_shield"), struct.pack("<I", far_ptr(DATA["g_shield_types"] + 16 * k)))


def tap(s, ms, *codes, hold=60):
    """presses and releases keys, some ms from now; whole milliseconds, as the port looks only once in each"""
    t = s.m.now() // 1000000 + ms
    for c in codes:
        for up in (0, 0x80):
            s.m.key(t, c | up); s.lines.append("key %d %d" % (t * 1000000, c | up)); t += hold
    return t - s.m.now() // 1000000


def mouse(s, ms, buttons, dx=0, dy=0):
    """buttons and movement of the mouse, some ms from now"""
    t = (s.m.now() // 1000000 + ms) * 1000000
    s.m.events.append((t, "mouse", (buttons, dx, dy))); s.m.events.sort(key=lambda e: e[0])
    s.lines.append("mouse_at %d %d %d %d" % (t, buttons, dx, dy))


@scene(start=ready())
def tanks(s):
    s.call("draw_all_tanks")
    for i in range(6):
        s.call("erase_tank", P(i)); s.call("draw_tank", P(i), 0, 0); s.call("draw_tank", P(i), 1, 0); s.call("draw_tank", P(i), 1, 1)
        for facing, angle in ((1, 0), (-1, 0), (1, 90), (-1, 37), (1, 64)):
            player(s, i, facing=facing, angle=angle); s.call("update_barrel", P(i)); s.call("update_barrel", P(i))
            s.call("draw_tank", P(i), 1, 0); s.call("draw_tank_body", P(i), 1); s.call("draw_tank_body", P(i), 0)
        current(s, i); s.call("current_aim_angle")
    left, right, top, bottom = (s.m.g("g_field_" + n) for n in ("left", "right", "top", "bottom"))
    for i, (x, y) in zip(range(6), ((left, 200), (right - 2, 200), (left + 3, bottom), (100, top), (right, bottom), (150, top + 4))):
        for wrap in (0, 1):
            change(s, g_walls_wrap=wrap); player(s, i, x=x, y=y, barrel_x=0, barrel_y=0, parachute_open=wrap)
            s.call("update_barrel", P(i)); s.call("draw_tank", P(i), 1, 0); s.call("draw_tank", P(i), 1, 1)
            s.call("draw_tank", P(i), 1, 0); s.call("erase_tank", P(i))
    s.call("draw_parachute", 180, 100, 9, 0x78); s.call("draw_parachute", 183, 102, 0x78, 9); s.call("draw_parachute", 4, 20, 9, 0x78)
    s.call("draw_barrel_line", 100, 100, 160, 130, 0, 7); s.call("draw_barrel_line", 100, 100, 160, 130, 7, 0x78)
    s.call("draw_barrel_line", -5, 100, 20, 130, 0, 7)
    for i, x, y, facing, angle in ((0, 100, 200, 1, 45), (4, 300, 220, -1, 0), (5, 20, 60, -1, 90)):
        s.call("draw_tank_at", P(i), x, y, facing, angle)
    for x, y in ((left - 1, 200), (right + 1, 200), (5, bottom + 1), (100, top - 1), (100, 100), (-700, 5)):
        for wrap in (0, 1):
            change(s, g_walls_wrap=wrap); s.call("put_pixel_wrap", x, y, 11); s.call("draw_sky_pixel_wrap", x, y)


@scene(start=ready(cfg_status_bar=1))
def shields(s):
    change(s, cfg_play_mode=0, cfg_status_bar=1); current(s, 0)
    for k in range(6):
        i = k % 6
        stock(s, i, mag_deflector=1, shield=1, force_shield=1, heavy_shield=1, super_mag=1); current(s, i); current_shield(s, k)
        s.call("status_draw_shield", P(i)); s.call("shield_activate", P(i), S(k), 0, 0)
        s.call("has_magnetic_shield", P(i)); s.call("draw_shield", P(i), 1); s.call("draw_shield", P(i), 0)
        s.call("shield_recharge", P(i), 0); s.call("shield_prepare_dirt_fall", P(i)); s.call("draw_shield", P(i), 1)
        s.call("draw_shield", P(i), 0); s.call("shield_absorb", P(i), 0); s.call("shield_absorb", P(i), 30); s.call("status_draw_shield", P(i))
        s.call("shield_recharge", P(i), 10); s.call("shield_recharge", P(i), 1000); s.call("draw_tank", P(i), 1, 0)
    # another one while the first is still there; none in the inventory
    current(s, 1); s.call("shield_activate", P(1), S(3), 0, 0); s.call("shield_activate", P(1), S(3), 0, 0)
    current(s, 2); s.call("hit_tank", P(3), 20, 1); s.call("hit_tank", P(3), 500, 0); s.call("hit_tank", P(3), 20, 0)
    s.call("shield_absorb", P(4), 60); s.call("shield_absorb", P(4), 90)
    change(s, cfg_play_mode=1); s.call("shield_absorb", P(5), 60); s.call("shield_recharge", P(5), 5); s.call("shield_absorb", P(5), 600)
    for i in range(48):
        s.call("is_shield_item", i)


SIX = dict(cfg_status_bar=1)


@scene(start=ready(**SIX))
def status_bar(s):
    for i in range(6):
        kind = i % 6
        player(s, i, shield=kind, shield_energy=i * 20, power=i * 199, trigger_on=i & 1, parachute_ready=i % 3)
        stock(s, i, fuel_tank=i, battery=i * 7, parachute=i, contact_trigger=1, heat_guidance=2, w1=3, w5=120, w20=2)
        current_shield(s, kind); s.call("draw_player_status", P(i))
        for f in ("status_draw_shield", "status_draw_guidance", "status_draw_trigger", "status_draw_parachute", "status_draw_battery",
                  "status_draw_power_bar", "status_draw_shield_bar", "status_draw_health_bar"):
            s.call(f, P(i))
        s.call("status_draw_fuel", P(i), 0); s.call("status_draw_fuel", P(i), 1); s.call("status_draw_weapon")
        for step in (1, 1, 1, 1, -1, -1, -1, -1):
            s.call("cycle_weapon", step)
        for item in (5, 0, 20):
            s.call("select_weapon", item)
        for n in range(4):
            s.call("cycle_guidance")
        stock(s, i, mag_deflector=1, force_shield=i & 1, super_mag=2)
        for n in range(4):
            s.call("cycle_shield")
        player(s, i, health=(100, 57, 0, -5, 1, 99)[i]); s.call("status_draw_health_bar", P(i))
    for mode, bar in ((1, 1), (1, 0), (0, 0)):
        change(s, cfg_play_mode=mode, cfg_status_bar=bar)
        if mode:
            s.call("layout_status_simultaneous"); s.call("draw_status_simultaneous")
            s.call("status_draw_power_bar", P(2)); s.call("status_draw_battery", P(2)); s.call("cycle_weapon", 1); s.call("select_weapon", 1)
        else:
            s.call("layout_status_bar"); s.call("draw_player_status", P(2)); s.call("cycle_weapon", 1); s.call("cycle_shield"); s.call("cycle_guidance")


@scene(start=ready())
def distances(s):
    r = random.Random(1)
    for a in ((0, 0, 0, 0), (0, 0, 3, 4), (-5, 7, 300, 400), (0, 0, 1, 1)):
        s.call("int_distance", *a)
    for n in range(40):
        s.call("int_distance", *(r.randrange(-50, 500) for _ in range(4)))
        s.line("nearest %d %d %d = %s" % nearest(s, r.randrange(360), r.randrange(480), (5, 60, 999)[n % 3]))
    for n in range(-1, 8):
        s.line("nth %d = %s" % (n, pointer(s, s.m.call("target_nth_tank", "h", n)))) if n > 0 else None


def pointer(s, r):
    return "nobody" if r[1] == 0 and r[0] == 0 else "p%d" % ((r[0] - DATA["g_players"]) // 0xCA)


def nearest(s, x, y, most):
    return x, y, most, pointer(s, s.m.call("nearest_tank", "3h", x, y, most))


@scene(start=ready())
def placing(s):
    """the start of a round, with each sky and each order"""
    for order, sky in itertools.product(range(4), (0, 5, 6)):
        for last in (-1, 5, 2) if order == 3 else (-1,):
            change(s, cfg_play_order=order, cfg_sky=sky, g_last_first_player=last, g_sky_was_random=0)
            s.call("setup_round_environment"); s.call("place_tanks")
    for i in range(6):
        s.call("round_is_over"); player(s, i, alive=0); change(s, g_living_players=5 - i); s.call("human_is_alive")
    for i in range(3):
        for mode in range(4):
            change(s, cfg_team_mode=mode); player(s, i, alive=1, team=i // 2); s.call("round_is_over")
    for scale, icon, low in itertools.product(range(3), range(3), (0, 1)):
        change(s, cfg_explosion_scale=scale, cfg_bomb_icon=icon, cfg_lowmem=low); s.call("prepare_weapon_settings")


@scene(start=ready())
def mass_kill(s):
    player(s, 1, shield=4, shield_energy=100); s.call("mass_kill_everyone")
