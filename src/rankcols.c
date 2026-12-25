/* rankcols.c -- ranking screen column-width measurement (Ghidra segment 3cc4).
 *
 *     BCC -c -ml -N -v rankcols.c      (-N ON: stack-check prologue present)
 *
 * ranking_column_widths (3cc4:000f, len 0x119, myoff 0):
 *   Measure, in pixels, the widest player name (into *namew) and the widest
 *   team name (into *teamw).  On the final round the per-player computer type
 *   name is also measured into the name column.  In team mode a fixed header
 *   string bumps the name column and the team names are measured; otherwise
 *   the team column is zero.
 *
 * Verify:
 *   python3 tools/cmpfn.py toolchain/dos/WORK/RANKCOLS.OBJ RANKCOLS_TEXT 3cc4:000f 0x119 0x0
 */

struct player {
    char  _pad0[0x30];
    int   team;         /* +0x30 */
    char  _pad1[0x84];  /* +0x32 .. +0xb5 */
    char *name;         /* +0xb6 : far char* */
    char  _pad2[0x10];  /* +0xba .. +0xc9 -> stride 0xca */
};

struct team {
    char  _pad0[6];
    char *name;         /* +0x06 : far char* */
    char  _pad1[0x0c];  /* +0x0a .. +0x15 -> stride 0x16 */
};

extern struct player g_players[];   /* 0xd568 */
extern struct team   g_teams[];     /* 0xe1ec */

extern int cfg_maxplayers;          /* 0x50d4 */
extern int cfg_maxrounds;           /* 0x5160 */
extern int cfg_team_mode;           /* 0x50ea */
extern int g_round;                 /* 0xe342 */

extern int   text_width();          /* 5589:0b87 (far, masked) */
extern char *player_type_name();    /* 3a16:1715 (far, masked) */

ranking_column_widths(namew, teamw)
int *namew;
int *teamw;
{
    register int i;
    register int w;

    *namew = text_width(g_players[0].name);
    for (i = 1; i < cfg_maxplayers; i++) {
        w = text_width(g_players[i].name);
        if (*namew < w)
            *namew = w;
        if (g_round == cfg_maxrounds) {
            w = text_width(player_type_name(&g_players[i], 1));
            if (*namew < w)
                *namew = w;
        }
    }
    if (cfg_team_mode) {
        w = text_width("Computer");     /* string@DGROUP 0x6024; content is
                                           data, not code -- offset is masked */
        if (*namew < w)
            *namew = w;
        *teamw = text_width(g_teams[g_players[0].team].name);
        for (i = 1; i < cfg_maxplayers; i++) {
            w = text_width(g_teams[g_players[i].team].name);
            if (*teamw < w)
                *teamw = w;
        }
    } else {
        *teamw = 0;
    }
    return;
}
