/* teams.c -- team-setup validation (Ghidra segment 4a4c).
 *
 *     BCC -c -ml -N -v teams.c         (-N on)
 *
 * teams_valid (4a4c:0008, len 0xcf, myoff 0):
 *   Enable callback for the setup "Ok" button.  Tallies how many players are on
 *   each team, reports any out-of-range team index, then requires either two or
 *   more teams in play, or a single team whose kind is 3 (free-for-all style).
 *
 * BYTE-EXACT 0/207 (-N).  Decisive shapes:
 *  - i -> si, nteams -> di (no `register` needed); teamcount[10]+last on the
 *    stack (enter 0x16: teamcount bp-0x16..bp-3, last bp-2).
 *  - the range check is an if/else with an EMPTY then-branch:
 *      `if (team >= 0 && team < 0xa) ; else report_error(...);`
 *    NOT `if (team < 0 || team >= 0xa) report_error();`.  The giveaway: orig
 *    out-of-lines the call (jl call; jge call; jmp skip; call; skip), i.e. the
 *    valid case jmps over the call -- that is the empty-then/else layout.
 *  - the tail is `if(kind==3) return 1; if(nteams > 1) return 1; return 0;`
 *    (NOT `if(nteams<=1) return 0; return 1;`): orig falls through to return 1
 *    and jumps to return 0, so return 1 must be the fall-through arm.  See
 *    [[branch-placement-idiom]].
 *  - g_players stride 0xca, team field at +0x30; g_teams stride 0x16, kind +0.
 */

struct player {
    char _pad0[0x30];
    int  team;                  /* +0x30 */
    char _pad32[0xca - 0x32];
};

struct team {
    int  kind;                  /* +0x00 */
    char _pad2[0x16 - 2];
};

extern struct player g_players[];       /* 0xd568 */
extern struct team   g_teams[];         /* 0xe1ee */
extern int           g_maxplayers;      /* 0x50d4 */
extern char          g_msg_badteam[];   /* 0x67d4 */
extern char          g_msg_noteam[];    /* 0x67dd */

extern void report_error();             /* 0x1d0b:00da */

teams_valid()
{
    int teamcount[10];
    int last;
    int nteams;
    int i;

    for (i = 0; i < g_maxplayers; i++)
        teamcount[i] = 0;
    for (i = 0; i < g_maxplayers; i++) {
        if (g_players[i].team >= 0 && g_players[i].team < 0xa)
            ;
        else
            report_error(g_msg_badteam, 0x1e, 0);
        teamcount[g_players[i].team]++;
    }
    nteams = 0;
    for (i = 0; i < g_maxplayers; i++)
        if (teamcount[i] != 0) {
            last = i;
            nteams++;
        }
    if (nteams < 1) {
        report_error(g_msg_noteam, 0x29, 0);
        return 0;
    }
    if (g_teams[last].kind == 3)
        return 1;
    if (nteams > 1)
        return 1;
    return 0;
}
