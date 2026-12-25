/* cash.cpp -- cash and interest of players and teams (Ghidra segment 2089).
 *
 *     BCC -c -ml -N -v -vi cash.cpp
 */
#include "bigint.h"

struct player {                         /* stride 0xca */
    char _p00[0x30];
    int  team;                          /* +0x30 */
    char _p32[0x8c];
    BigInt cash;                        /* +0xbe */
    BigInt interest;                    /* +0xc2 */
    char _pc6[4];
};
struct team {                           /* stride 0x16 */
    int  _p00;
    int  sharing;                       /* +0x02: 2 = the team shares its cash */
    char _p04[0x0a];
    BigInt cash;                        /* +0x0e */
    BigInt interest;                    /* +0x12 */
};

extern player g_players[];              /* 0xd568 */
extern team g_teams[];                  /* 0xe1ec */
extern int  cfg_team_mode;              /* 0x50ea */
extern int  cfg_maxplayers;             /* 0x50d4 */
extern double cfg_interest_rate;        /* 0x5190 */

BigInt team_get_cash(team *t);
void team_add_cash(team *t, long amount);
void player_add_interest(player *p);
void team_add_interest(team *t);

/* player_get_cash (2089:0038) */
BigInt player_get_cash(player *p)
{
    if (cfg_team_mode != 0 && g_teams[p->team].sharing == 2)
        return team_get_cash(&g_teams[p->team]);
    return p->cash;
}

/* player_get_interest (2089:00de) */
BigInt player_get_interest(player *p)
{
    return p->interest;
}

/* player_add_cash (2089:0166): never below 0 */
void player_add_cash(player *p, long amount)
{
    if (cfg_team_mode != 0 && g_teams[p->team].sharing == 2)
        team_add_cash(&g_teams[p->team], amount);
    else {
        p->cash += amount;
        if (p->cash < BigInt(0))
            p->cash = 0;
    }
}

/* team_get_cash (2089:028c) */
BigInt team_get_cash(team *t)
{
    return t->cash;
}

/* team_get_interest (2089:02f4) */
BigInt team_get_interest(team *t)
{
    return t->interest;
}

/* team_add_cash (2089:037c): never below 0 */
void team_add_cash(team *t, long amount)
{
    t->cash += amount;
    if (t->cash < BigInt(0))
        t->cash = 0;
}

/* pay_interest (2089:044d) */
void pay_interest()
{
    int i;

    if (cfg_team_mode != 0)
        for (i = 0; i < cfg_maxplayers; i++)
            team_add_interest(&g_teams[i]);
    for (i = 0; i < cfg_maxplayers; i++)
        player_add_interest(&g_players[i]);
    return;
}

/* player_add_interest (2089:052c) */
void player_add_interest(player *p)
{
    BigInt sum;

    sum = p->cash;
    sum *= (long)(cfg_interest_rate * 10000.0);
    sum /= 10000;
    p->interest += sum;
    p->cash += sum;
}

/* team_add_interest (2089:0714) */
void team_add_interest(team *t)
{
    BigInt sum;

    sum = t->cash;
    sum *= (long)(cfg_interest_rate * 10000.0);
    sum /= 10000;
    t->interest += sum;
    t->cash += sum;
}
