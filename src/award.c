/* award.c -- player payouts (Ghidra segment 4098).
 *
 *     BCC -c -ml -N -v award.c        (-N on)
 *
 * award_survivors (4098:0001, len 0xf2, myoff 0): the Mass Kill payout.  Builds
 * a prize pool as a double, then splits it equally among the living tanks by
 * calling award_money (a forward intra-module call -> 1 far-call-opt byte).
 *
 *   SCORING != 0 (Standard/Greedy): 5000 + 500*living
 *                                   + 30*health + 2*shield for each living tank
 *   SCORING == 0 (Basic):           1000*maxplayers + 4000*living
 *
 * Uses the FP emulator (ild/fadd/fdivr/fstp, and __ftol via 0:14df, __lmul via
 * 0:17a6) -- all encoded as INT 0x37-0x3d in the EXE and masked by cmpfn.
 *
 * verify:
 *   python3 tools/cmpfn.py toolchain/dos/WORK/AWARD.OBJ AWARD_TEXT 4098:0001 0xf2 0x0
 */

struct player {
    char _pad00[0x18];
    int  alive;                 /* +0x18 */
    char _pad1a[0x96 - 0x1a];
    int  shield_energy;         /* +0x96 */
    char _pad98[0xa2 - 0x98];
    long health;                /* +0xa2 (long: cf. g_start_health) */
    char _pada6[0xca - 0xa6];
};

extern struct player g_players[10];     /* 0xd568, stride 0xca */
extern int  cfg_scoring;                /* 0x5148 (SCORING 0=Basic) */
extern int  cfg_maxplayers;             /* 0x50d4 */
extern int  g_living_players;           /* 0xe340 */

extern void award_money();              /* 4098:0459 (struct player *, long) */

award_survivors()
{
    double total;
    int    i;

    if (cfg_scoring != 0) {
        total = g_living_players * 500 + 5000;
        for (i = 0; i < cfg_maxplayers; i++) {
            if (g_players[i].alive) {
                total += 30L * g_players[i].health;
                total += g_players[i].shield_energy * 2;
            }
        }
    } else {
        total = cfg_maxplayers * 1000 + g_living_players * 4000;
    }
    for (i = 0; i < cfg_maxplayers; i++) {
        if (g_players[i].alive)
            award_money(&g_players[i], (long)(total / g_living_players));
    }
}
