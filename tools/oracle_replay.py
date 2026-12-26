#!/usr/bin/env python3
"""Plays a round between computer players in the original and in the port, from the start of the program, and compares
the memory, the screen and the time at each shot and at the end of the round.

    oracle_replay.py <seed> <types> [mode [word ...]]        e.g. oracle_replay.py 1 1735 0 640x480 SKY=Storm "ELASTIC=Wrap-around"
types: one digit for each player, 1 Moron ... 7 Cyborg; mode: 0 sequential, 1 simultaneous, 2 synchronous
word: a line of SCORCH.CFG if it has "=", or else a word of the command line, such as a graphics mode
Some rounds never end, because nobody hits: the comparison stops after LIMIT shots.
"""
import os, re, shutil, struct, subprocess, sys
from oracle import *

HERE = os.path.dirname(os.path.abspath(__file__)); WEB = os.path.join(HERE, "..", "web")

seed, types, mode = int(sys.argv[1]), sys.argv[2], int(sys.argv[3]) if len(sys.argv) > 3 else 0
words = sys.argv[4:]; lines = [w for w in words if "=" in w]; args = [w for w in words if "=" not in w]
folder = os.path.join(WEB, "target", "rounds", re.sub(r"[^\w=,.-]", "", "_".join(map(str, [seed, types, mode] + words)))[:200])
shutil.rmtree(folder, ignore_errors=True); os.makedirs(folder)


def dump(m, name):
    """the form of `Scene.dump` in oracle_scenes.py"""
    with open(os.path.join(folder, name), "wb") as f:
        f.write(struct.pack("<Q", m.now()) + m.rd(0, 0xE0000) + bytes(m.dac) + bytes(m.fb or b""))


LIMIT = 300
config = "".join(w + "\r\n" for w in lines).encode()
if lines:
    open(os.path.join(folder, "SCORCH.CFG"), "wb").write(config)
cut = False
m = Machine(" ".join(args), seed=seed, files={"SCORCH.CFG": config} if lines else None); shots = []
def shot(m):
    global cut
    if len(shots) == LIMIT:
        cut = True
        raise RoundOver()
    dump(m, "shot_%d.bin" % len(shots)); shots.append(m.now())
m.hook("fire_weapon", shot)

# The window for the teams waits for its button "Ok": press O again and again until it must be gone. With four players in
# 360x480, players 3 and 4 join players 1 and 2 before, with the mouse.
if any(w.startswith("TEAM_MODE=") and not w.endswith("=None") for w in lines):
    m.int16 = lambda: m.ax(0x200 | m.shift)             # the state of the shift keys, which a dialog wants
    events = []                                         # time in ms, scan code; or time, buttons, dx, dy
    if len(types) == 4 and args in ([], ["360x480"]):
        for t, x, y in ((8000, 172, 251), (9000, 193, 266)):
            events += [(t, 0, -900, -900), (t + 50, 0, round(x / 0.55), y), (t + 100, 1, 0, 0), (t + 200, 0, 0, 0)]
    for i in range(4):                                  # all before the first shot
        events += [(10000 + 250 * i, 0x18), (10100 + 250 * i, 0x98)]
    for t, *e in events:
        if len(e) == 1:                                 # the oracle looks for a key before it charges the poll, the port afterwards
            m.key(t - COST["key"] / 1e6, *e)
        else:
            m.events.append((t * 1_000_000, "mouse", tuple(e)))
    m.events.sort(key=lambda e: e[0])
    open(os.path.join(folder, "input.txt"), "w").write("\n".join(" ".join(map(str, e)) for e in events))

# shooter_aim reads places of its list `clear` (bp-0x3a) that it has not set, see UNSET in lineoff.rs. The port takes them as
# "clear"; here they get that value too, so that the rest of the round can be compared. `unset` counts how often it mattered.
ALIVE, Y, NOT_TARGET = 0x18, 0x10, 0x7A
unset = [0, 0]
def fill_unset(m):
    base = m.reg(UC_X86_REG_SS) * 16 + m.reg(UC_X86_REG_SP) - 60
    old = struct.unpack("<10h", m.rd(base, 20)); off, seg = m.args("2H"); me = seg * 16 + off
    word = lambda a: struct.unpack("<h", m.rd(a, 2))[0]
    one = lambda i: DG + DATA["g_players"] + 0xCA * i
    enemy = [bool(word(one(i) + ALIVE)) and word(one(i) + Y) <= word(me + Y) and not word(me + NOT_TARGET + 2 * i)
             for i in range(m.g("cfg_maxplayers"))]
    read = [i for i in range(sum(enemy)) if not enemy[i]]
    unset[0] += len(read); unset[1] += sum(old[i] == 0 for i in read)
    m.wr(base, struct.pack("<10h", *[1] * 10))
m.hook("shooter_aim", fill_unset)

# chooser_after_shot calls through a null pointer if poolshark_aim left the work to shooter_aim (bug 42), and the program goes
# astray. The port does nothing then, and so does this.
no_method = [0]
def skip_null(m):
    off, seg = m.args("2H")
    if m.rd(seg * 16 + off + 0x8E, 4) == bytes(4):
        no_method[0] += 1; m.ret()
m.hook("chooser_after_shot", skip_null)
play_round(m, [int(c) for c in types], settings=dict(cfg_fast_computers=1, cfg_play_mode=mode))
if not cut:
    dump(m, "over.bin")
print("original: %d shots, %d ns%s" % (len(shots), m.now(), ", %d calls outside of the screen" % m.outside if m.outside else ""), flush=True)
if unset[0]:
    print("shooter_aim: %d unset places read, %d of them were 0" % tuple(unset), flush=True)
if no_method[0]:
    print("chooser_after_shot: %d calls through a null pointer left out" % no_method[0], flush=True)
code = subprocess.call([os.path.join(WEB, "target", "release", "scorch-cli"), "round", os.path.join(HERE, "..", "game"),
                        str(seed), types, str(mode), folder] + args)
if code == 0:                                           # 2 MB for each shot
    shutil.rmtree(folder)
sys.exit(code)
