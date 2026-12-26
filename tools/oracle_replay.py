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
m = Machine(" ".join(args), seed=seed, files={"SCORCH.CFG": config} if lines else None); shots = []
def shot(m):
    if len(shots) == LIMIT:
        raise RoundOver()
    dump(m, "shot_%d.bin" % len(shots)); shots.append(m.now())
m.hook("fire_weapon", shot)
play_round(m, [int(c) for c in types], settings=dict(cfg_fast_computers=1, cfg_play_mode=mode))
if len(shots) < LIMIT:
    dump(m, "over.bin")
print("original: %d shots, %d ns%s" % (len(shots), m.now(), ", %d calls outside of the screen" % m.outside if m.outside else ""), flush=True)
code = subprocess.call([os.path.join(WEB, "target", "release", "scorch-cli"), "round", os.path.join(HERE, "..", "game"),
                        str(seed), types, str(mode), folder] + args)
if code == 0:                                           # 2 MB for each shot
    shutil.rmtree(folder)
sys.exit(code)
