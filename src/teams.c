/* teams.c -- team-setup validation (Ghidra segment 4a4c).
 *
 *     BCC -c -ml -N teams.c         (-N on)
 *
 * teams_valid (4a4c:0008, len 0xcf, myoff 0):
 *   Enable callback for the setup "Ok" button.  Tallies how many players are on
 *   each team, reports any out-of-range team index, then requires either two or
 *   more teams in play, or a single team whose kind is 3 (free-for-all style).
 *
 * UNCERTAINTIES for the parent:
 *  - register allocation: i -> si, nteams -> di (declared in that intent; may
 *    need `register`).
 *  - stack layout: enter 0x16 == teamcount[10] (bp-0x16..bp-4) + last (bp-2);
 *    if BC4 lays them out the other way, swap the two declarations.
 *  - the `team < 0 || team >= 0xa` test is a plain short-circuit || (body is a
 *    call, not a value), so NO != 0 wrapper; flag if it diverges.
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
        if (g_players[i].team < 0 || g_players[i].team >= 0xa)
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
    if (nteams <= 1)
        return 0;
    return 1;
}
