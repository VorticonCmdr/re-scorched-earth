/* award.cpp (score.cpp in the original) -- player payouts (Ghidra segment 4098).
 *
 *     BCC -c -ml -N -v -vi award.cpp      (-N on)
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

#include "bigint.h"

struct player {                 /* stride 0xca */
    char _pad00[0x18];
    int  alive;                 /* +0x18 */
    char _pad1a[0x16];
    int  team;                  /* +0x30 */
    char _pad32[0x20];
    int  grudge[10];            /* +0x52 */
    char _pad66[0x30];
    int  shield_energy;         /* +0x96 */
    char _pad98[8];
    int  index;                 /* +0xa0 */
    long health;                /* +0xa2 (long: cf. g_start_health) */
    char _pada6[6];
    int  rounds_won;            /* +0xac */
    char _padae[0x0c];
    BigInt score;               /* +0xba */
    char _padbe[0xca - 0xbe];
};
struct team {                   /* stride 0x16 */
    int  members;               /* +0x00 */
    int  _p1;
    int  rounds_won;            /* +0x04 */
    char _p2[4];
    BigInt score;               /* +0x0a */
    char _p3[8];
};

extern struct player g_players[];       /* 0xd568 */
extern struct team g_teams[];           /* 0xe1ec */
extern int  cfg_scoring;                /* 0x5148 (SCORING 0=Basic) */
extern int  cfg_team_mode;              /* 0x50ea */
extern int  cfg_maxplayers;             /* 0x50d4 */
extern int  g_living_players;           /* 0xe340 */

extern void assert_failed(char *file, long line);               /* 0x1d0b:00da */
extern int  is_enemy(struct player *a, struct player *b);       /* 0x2a16:198d */
extern void player_add_cash(struct player *p, long amount);     /* 0x1089:0166 */
void award_money(struct player *p, long amount);
void team_add_score(struct team *t, long amount);

void award_survivors()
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

/* award_round_win (4098:00f3) */
void award_round_win()
{
    long prize;
    register int team, i;

    if (g_living_players == 0)
        return;
    if (cfg_scoring != 0)
        prize = 5000;
    else
        prize = cfg_maxplayers * 1000;
    if (cfg_team_mode == 0) {
        for (i = 0; i < cfg_maxplayers; i++) {
            if (g_players[i].alive != 0) {
                g_players[i].rounds_won++;
                award_money(&g_players[i], prize);
            }
        }
    } else {
        team = -1;
        for (i = 0; i < cfg_maxplayers; i++) {
            if (g_players[i].alive != 0) {
                team = g_players[i].team;
                break;
            }
        }
        if (team == -1)
            return;
        if (team < 10)
            ;
        else
            assert_failed("score.cpp", 64L);
        g_teams[team].rounds_won++;
        team_add_score(&g_teams[team], prize / 10);
        prize = prize / g_teams[team].members;
        for (i = 0; i < cfg_maxplayers; i++) {
            if (g_players[i].team == team) {
                if (g_players[i].alive != 0) {
                    g_players[i].rounds_won++;
                    award_money(&g_players[i], prize);
                } else
                    award_money(&g_players[i], prize / 2);
            }
        }
    }
    return;
}

/* award_kill (4098:0263): pay or fine, and add to the victim's grudge. */
void award_kill(struct player *killer, struct player *victim)
{
    if (killer == 0)
        return;
    if (is_enemy(killer, victim)) {
        if (cfg_scoring != 0)
            award_money(killer, 500L);
        else
            award_money(killer, 4000L);
    } else {
        if (killer != victim)
            award_money(killer, -2000L);
        else
            award_money(killer, -1500L);
    }
    if (killer != victim)
        victim->grudge[killer->index] += 5;
    return;
}

/* award_damage (4098:0308): 30 per health point, 2 per shield point; half of
 * it is charged for hitting friends. */
void award_damage(struct player *shooter, struct player *target, long amount, int hit_shield)
{
    if (shooter == 0)
        return;
    switch (hit_shield) {
    case 0:
        if (cfg_scoring != 0) {
            if (is_enemy(shooter, target))
                award_money(shooter, amount * 30);
            else if (shooter != target)
                award_money(shooter, amount * -30 / 2);
            else
                ;
        }
        break;
    case 1:
        if (cfg_scoring != 0) {
            if (is_enemy(shooter, target))
                award_money(shooter, amount * 2);
            else if (shooter != target)
                award_money(shooter, amount * -2 / 2);
            else
                ;
        }
        break;
    }
    return;
}

/* award_money (4098:0459): score, cash and team. */
void award_money(struct player *p, long amount)
{
    if (cfg_team_mode != 0)
        team_add_score(&g_teams[p->team], amount);
    p->score += amount;
    player_add_cash(p, amount);
}

/* team_add_score (4098:052d) */
void team_add_score(struct team *t, long amount)
{
    t->score += amount;
}
