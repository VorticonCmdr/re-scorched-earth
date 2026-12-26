"""Computer players: aim, target, weapon, correction, shopping, whole turns.

Two kinds of line of their own (checked in scenes/computers.rs): `change 3 x=100 health=20 ...` changes player 3 or, with a
"-", the game, in both programs, without a new picture of the memory; `aims = ...` compares what the players want to do.
"""
import random
import struct

from oracle_scenes import DATA, DG, FN, P, at, far_ptr, game, scene

PLAYERS = DATA["g_players"]
FIELDS = dict(barrel_length=2, turret_dx=4, turret_dy=6, x=0xE, y=0x10, barrel_x=0x12, barrel_y=0x14, weapon=0x16, alive=0x18,
              computer_type=0x22, team=0x30, aim_angle=0x32, aim_power=0x34, aim_weapon=0x36, shots_at_target=0x38, target_x=0x3A,
              target_y=0x3C, angle=0x92, facing=0x94, shield_energy=0x96, max_power=0x9C, power=0x9E, health=0xA2, max_health=0xA6)
LISTS = dict(grudge_game=0x52, grudge_round=0x66, not_a_target=0x7A)
BIG = dict(score=0xBA, cash=0xBE)
AIM = {1: "moron", 2: "shooter", 3: "poolshark", 4: "tosser", 5: "chooser", 6: "spoiler", 7: "cyborg"}


def address(i):
    return DG + PLAYERS + 0xCA * i


def pointer(i):
    return 0 if i is None or i < 0 else far_ptr(PLAYERS + 0xCA * i)


def put(s, who, **v):
    """who: a player or None for the game; a list has 10 numbers; -1 is a null pointer"""
    m = s.m; words = []
    for n, x in v.items():
        if who is None:
            if n in ("hit_player", "deflecting_player"):
                m.set(at("g_" + n), pointer(x), f="<I")
            else:
                m.set(at(n if n.startswith("cfg_") else "g_" + n), x, f="<d" if isinstance(x, float) else "<h")
        elif n in LISTS:
            m.wr(address(who) + LISTS[n], struct.pack("<10h", *x))
        elif n in BIG:
            m.call("bigint_set_long", "Ii", far_ptr(PLAYERS + 0xCA * who + BIG[n]), x)
        elif n == "target":
            m.wr(address(who) + 0xAE, struct.pack("<I", pointer(x)))
        elif n == "ai_method":
            m.wr(address(who) + 0x8E, struct.pack("<I", 0 if x < 0 else far_ptr(DATA["g_ai_types"] + 16 * x)))
        elif n == "shield":
            m.wr(address(who) + 0xC6, struct.pack("<I", far_ptr(DATA["g_shield_types"] + 16 * x)))
        elif n.startswith("item"):
            o, g = struct.unpack("<HH", m.rd(address(who) + 0xB2, 4))
            m.wr(g * 16 + o + 2 * int(n[4:]), struct.pack("<h", x))
        else:
            m.wr(address(who) + FIELDS[n], struct.pack("<i" if n in ("health", "max_health") else "<h", x))
        x = x.hex() if isinstance(x, float) else ",".join(map(str, x)) if isinstance(x, (list, tuple)) else x
        if isinstance(v[n], float):
            x = "d" + struct.pack(">d", v[n]).hex()
        words.append("%s=%s" % (n, x))
    s.line(" ".join(["change", "-" if who is None else str(who)] + words).replace("=", ":"))


def aims(s):
    m = s.m; out = []
    for i in range(10):
        a = address(i); v = lambda o, n=1: struct.unpack("<%dh" % n, m.rd(a + o, 2 * n))
        p = lambda o, base, size: (lambda f: -1 if f == 0 else ((f >> 16) * 16 + (f & 0xFFFF) - DG - base) // size)(
            struct.unpack("<I", m.rd(a + o, 4))[0])
        out.append(",".join(map(str, v(0x32, 6) + v(0x7A, 10) + (p(0xAE, PLAYERS, 0xCA), p(0x8E, DATA["g_ai_types"], 16)))))
    s.line("aims = " + " ".join(out))


class Skip(Exception):
    pass


def attempt(s, f, *not_these):
    """Runs f. If the original calls one of the functions, or solve_power never ends, everything is as before,
    also the clock (two of its counters are at E000:0000)."""
    m = s.m; state = m.rd(0, 0xE0008), m.reg(47), m.extra, len(s.lines), len(m.speaker), list(m.count); m.guard = 0
    if not hasattr(s, "watched"):
        s.watched = set()

        def turns(m):
            m.guard += 1
            if m.guard > 3000:
                raise Skip("endless")
        m.hook("solve_power", turns)
    for n in not_these:
        if n not in s.watched:
            s.watched.add(n)

            def stop(m, n=n):
                if n in m.forbidden:
                    raise Skip(n)
            m.hook(n, stop)
    m.forbidden = not_these; sp = m.u.reg_read(SP)
    try:
        f(); return True
    except Skip as e:
        m.wr(0, state[0]); m.u.reg_write(SP, sp); m.extra = state[2]; del s.lines[state[3]:]; del m.speaker[state[4]:]; m.count[:] = state[5]
        s.skipped = getattr(s, "skipped", []) + [str(e)]
        return False
    finally:
        m.forbidden = ()


from unicorn.x86_const import UC_X86_REG_SP as SP, UC_X86_REG_SS as SS  # noqa: E402

GRAVITY = (0.05, 0.1, 0.2, 0.2, 0.25, 0.5, 1.0, 2.5, 10.0)
WALLS = (0, 1, 2, 3, 3, 4, 4, 5)


def world(s, r, walls=WALLS):
    put(s, None, wall_type=r.choice(walls), wind=r.choice((0, 0, r.randint(-30, 30), r.randint(-200, 200), r.randint(-500, 500))),
        cfg_air_viscosity=r.choice((0, 0, 1, 10, r.randint(0, 20), 200)), cfg_gravity=r.choice(GRAVITY + (r.uniform(0.05, 10),)))


def tanks(s, r, n, own=True):
    """all n players anywhere"""
    level = r.random() < 0.3
    for i in range(n):
        x = r.randint(8, 350); y = r.randint(60, 470) if not level else 400
        none = [int(r.random() < 0.15) for _ in range(10)]
        if own or r.random() < 0.7:
            none[i] = 1
        health = r.choice((100, 100, 85, r.randint(1, 100)))
        put(s, i, x=x, y=y, barrel_x=x + r.randint(-8, 8), barrel_y=y - r.randint(3, 12), alive=int(r.random() < 0.85), health=health,
            max_power=health * 10, power=r.choice((200, health * 10, r.randint(0, health * 10))), angle=r.randint(0, 90),
            facing=r.choice((1, -1)), aim_angle=r.randint(0, 180), aim_power=r.randint(0, 1000), weapon=r.choice((0, 0, 1, 2, 3, 12)),
            target=r.choice((-1, -1, -1, i, r.randrange(n))), ai_method=r.choice((-1, 1)), not_a_target=none,
            shots_at_target=r.randint(0, 4), item1=r.choice((0, 3)), item2=r.choice((0, 3)), item3=r.choice((0, 1)),
            item12=r.choice((0, 9)), item7=r.choice((0, 0, 99)), shield=r.randint(0, 5), shield_energy=r.choice((0, 0, r.randint(1, 200))),
            target_x=x if r.random() < 0.1 else 0, target_y=y if r.random() < 0.5 else 0)


def fill_unset(m):
    """shooter_aim reads places of its list `clear` (bp-0x3a) that it has not set. In real games they were never 0 (see UNSET in
    lineoff.rs), but after the calls of these scenes they can be. The scenes with whole turns do without this."""
    m.wr(m.reg(SS) * 16 + m.reg(SP) - 60, struct.pack("<10h", *[1] * 10))


def aiming(kind, seed):
    n = (2, 5, 7, 10)[seed % 4]

    def run(s):
        r = random.Random(100 * kind + seed); s.m.hook("shooter_aim", fill_unset)
        for _ in range(60):
            world(s, r); tanks(s, r, n, own=r.random() < 0.9)
            put(s, None, living_players=r.randint(1, n))
            for i in range(n):
                p = r.choice((None, True))
                if kind == 5:                           # with a target there is always a method
                    put(s, i, ai_method=r.choice((1, 2, 5)))

                def one():
                    if p:                               # weapon of the next shot
                        put(s, i, aim_weapon=9)
                    s.call(AIM[kind] + "_aim", P(i)); aims(s)
                attempt(s, one, "player_retreat")
        print("   not used:", {x: s.skipped.count(x) for x in getattr(s, "skipped", ())})
    run.__name__ = "aim_%s_%d" % (AIM[kind], seed)
    types = [1 + (kind + i) % 7 for i in range(n)]
    scene(run, game(types, seed=10 * kind + seed, until="computer_turn", **[dict(), dict(cfg_sky=5), dict(cfg_flatland=1), dict(cfg_graphics_mode=0)][0 if seed < 4 else seed % 3]))


for _k in AIM:
    for _s in range(6 if _k != 1 else 2):
        aiming(_k, _s)


@scene(start=game([2, 3, 4, 5, 6, 7], seed=5, until="computer_turn"))
def corrections(s):
    r = random.Random(1)
    for _ in range(250):
        world(s, r); tanks(s, r, 6)
        put(s, None, impact_x=r.randint(0, 359), impact_y=r.randint(20, 470), hit_player=r.choice((-1, -1, r.randrange(6))),
            shot_deflected=r.randint(0, 1), deflecting_player=r.randrange(6), is_cavern=r.randint(0, 1), cfg_team_mode=r.choice((0, 0, 1, 2, 3)))
        for i in range(6):
            put(s, i, target=r.randrange(6), ai_method=r.choice((1, 2, 3, 5)), team=r.randrange(3))
            for f in r.sample(("shooter", "poolshark", "tosser", "chooser", "spoiler", "cyborg"), 3):
                put(s, i, target=r.randrange(6))
                s.call(f + "_after_shot", P(i)); aims(s)
            put(s, i, target=r.randrange(6)); s.call("ai_correct_aim", P(i)); aims(s)


@scene(start=game([7] * 10, seed=6, until="computer_turn"))
def targets(s):
    r = random.Random(2)
    for _ in range(150):
        tanks(s, r, 10); put(s, None, round=r.randint(0, 9), cfg_scoring=r.choice((0, 0, 1, 2)))
        for i in range(10):
            put(s, i, grudge_game=[r.choice((0, 0, r.randint(0, 40))) for _ in range(10)], grudge_round=[r.choice((0, 0, r.randint(0, 9))) for _ in range(10)],
                score=r.choice((0, 0, r.randint(-90000, 90000), r.randint(-90000000, 90000000))), cash=r.choice((0, r.randint(0, 200000))))
        for i in range(10):
            s.call("choose_target", P(i)); s.call("tanks_between", P(i), P(r.randrange(10)), 0, 0)


@scene(start=game([7] * 4, seed=8, until="computer_turn"))
def lines(s):
    r = random.Random(3)
    for _ in range(600):
        s.call("line_of_fire_clear", r.randint(5, 350), r.randint(30, 470), r.randint(5, 350), r.randint(30, 470))
    for _ in range(100):
        s.line("name = $" + (lambda q: s.m.cstr(q[1] * 16 + q[0]))(s.m.call("random_name")).hex())


@scene(start=game([1, 2, 3, 4, 5, 6, 7], seed=9, until="computer_turn"))
def computers_buy(s):
    r = random.Random(4); m = s.m
    price = [struct.unpack("<i", m.rd(DG + 0x11F6 + 0x34 * i + 0x1A, 4))[0] for i in range(48)]
    for k in range(400):
        i = r.randrange(7)
        put(s, None, cfg_computers_buy=int(r.random() < 0.95), cfg_team_mode=0)
        put(s, i, cash=r.choice((0, r.randint(0, 5000), r.randint(0, 60000), r.randint(40000, 400000), 50000, 50001, r.choice(price), r.choice(price) + 1)),
            computer_type=r.choice((1, 1, 2, 3, 4, 5, 6, 7)), **{"item%d" % j: r.choice((0, 0, 0, 1, 5, 99)) for j in range(1, 48)})
        s.call("computer_buy", P(i))
        if k % 40 == 39:
            s.load()                                    # nothing may be different here
    s.set(cfg_sound=1); put(s, 0, computer_type=1, cash=9000000, **{"item%d" % j: 0 for j in range(1, 48)})
    for _ in range(12):
        s.call("computer_buy", P(0))


def turns(name, mode, types, seed, count, fast, retreat=False, **settings):
    """computer_turn of one player after the other, up to the shot (modes 1 and 2) or with it"""
    def run(s):
        r = random.Random(seed); m = s.m; n = len(types)
        seg, off = FN["computer_turn"]; m.hooks[seg * 16 + off].clear()    # it has stopped the round here
        s.set(cfg_play_mode=mode, g_fast_mode=int(fast))
        for k in range(count):
            i = k % n
            if m.rd(address(i) + 0x18, 1) == b"\0" or (mode == 0 and sum(m.rd(address(j) + 0x18, 1)[0] for j in range(n)) < 2):
                continue
            if mode:
                world(s, r)
                health = r.choice((100, 100, 80, r.randint(1, 100)))
                put(s, i, health=health, max_power=health * 10, item35=r.choice((0, 2)), shield_energy=r.choice((0, 0, 5)))
                if r.random() < 0.3:
                    put(s, i, **{"item%d" % m.g(at("g_item_" + q)): r.randint(0, 1) for q in ("mag_deflector", "shield", "force_shield", "heavy_shield", "super_mag", "parachute", "battery")})

            def one():
                s.m.set("g_current_player", pointer(i), f="<I"); s.stale = True
                s.call("computer_turn"); aims(s)
            attempt(s, one, *([] if retreat else ["player_retreat"]))
    run.__name__ = name
    scene(run, game(types, seed=seed, until="computer_turn", **settings))


turns("turns_fast", 1, [1, 2, 3, 4, 5, 6, 7], 21, 60, True)
turns("turns_slow", 1, [7, 6, 5, 4, 3, 2, 1], 22, 30, False)
turns("turns_give_up", 1, [6, 6, 5, 6], 23, 40, True, retreat=True, cfg_elastic=2)
for _i, _w in enumerate((0, 1, 2, 3, 4, 5)):
    turns("round_walls_%d" % _w, 0, [1 + (_i + j) % 7 for j in range(5)], 30 + _i, 25, True, cfg_elastic=_w)


@scene(start=game([3, 3], seed=71, until="computer_turn", cfg_elastic=3))
def fault_poolshark(s):
    """It never learns: always the same angles, whatever it corrects."""
    angles = [[], []]
    put(s, None, wall_type=3)
    for k in range(12):
        i = k % 2; put(s, i, not_a_target=[int(j == i) for j in range(10)])
        s.call("poolshark_aim", P(i)); angles[i].append(s.m.rd(address(i) + 0x32, 2)); aims(s)
        put(s, None, impact_x=50 + 20 * k, impact_y=300); s.call("poolshark_after_shot", P(i)); aims(s)
        assert k >= 8 or s.m.rd(address(i) + 0x32, 2) != angles[i][-1]     # the fifth time it gives the target up
    assert all(len(set(a[:4])) == 1 for a in angles), angles


@scene(start=game([7, 1], seed=72, until="computer_turn"))
def fault_cyborg(s):
    """With a hill in the way it should take 85 degrees less an angle for the wind (85, 70 or 25 here). It does not if the Shooter
    in it has chosen the same target, and shoots flat into the hill. (solve_power of the Shooter still moves the angle by 1.)"""
    put(s, 0, x=60, y=400, not_a_target=[1] + [0] * 9, target=-1); put(s, 1, x=300, y=400)
    s.call("x360_fill_box", 150, 200, 200, 470, 0x55)
    for wind in (0, 50, -50, 200, -200):
        put(s, None, wind=wind); s.call("cyborg_aim", P(0)); aims(s)
        angle, power = struct.unpack("<2h", s.m.rd(address(0) + 0x32, 4))
        assert angle in (6, 7) and power == 1000, (wind, angle, power)


@scene(start=game([1, 1], seed=73, until="computer_turn"))
def fault_moron(s):
    """It buys the item after the one that it wants: never a Missile."""
    for _ in range(100):
        put(s, 0, cash=1000000, **{"item%d" % j: 0 for j in range(1, 48)}); s.call("moron_buy", P(0))
        o, g = struct.unpack("<HH", s.m.rd(address(0) + 0xB2, 4))
        assert s.m.rd(g * 16 + o + 2, 2) == b"\0\0"


@scene(start=game([2, 4, 5, 6, 7, 3], seed=74, until="computer_turn"))
def fault_teams(s):
    """Only a normal turn says who is no target. In Simultaneous mode the aim alone runs, and tanks aim at their own team."""
    r = random.Random(74); m = s.m; own = 0
    seg, off = FN["computer_turn"]; m.hooks[seg * 16 + off].clear()        # it has stopped the round here
    s.set(cfg_play_mode=1, g_fast_mode=1); put(s, None, cfg_team_mode=1)
    for k in range(60):
        i = k % 6; world(s, r)
        for j in range(6):
            put(s, j, team=j % 2, target=-1, ai_method=-1, not_a_target=[0] * 10)
        kind = m.rd(address(i) + 0x22, 1)[0]

        def aim():
            s.call(AIM[kind] + "_aim", P(i)); aims(s)
        target = lambda: struct.unpack("<HH", m.rd(address(i) + 0xAE, 4))
        if attempt(s, aim, "player_retreat") and target() != (0, 0):
            t = (target()[1] * 16 + target()[0] - DG - PLAYERS) // 0xCA; own += t != i and t % 2 == i % 2

        def turn():
            m.set("g_current_player", pointer(i), f="<I"); s.stale = True
            s.call("computer_turn"); aims(s)
        put(s, i, target=-1)
        if attempt(s, turn, "player_retreat") and target() != (0, 0):
            t = (target()[1] * 16 + target()[0] - DG - PLAYERS) // 0xCA
            assert t % 2 != i % 2 or (t == i and kind == 4), (i, t)       # a Tosser takes itself as a mark
    print("   aims at the own team:", own)
    assert own > 0
