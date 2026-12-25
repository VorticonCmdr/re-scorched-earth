/* choosetarget.c -- the "Choose Target" dialog module (Ghidra segment 1a69).
 *
 *     BCC -c -ml -N -v choosetarget.c       (-N on; DOS name CHOOSETA.C)
 *
 * Module functions (seg 1a69, in order): choose_target_dialog (0002),
 * target_nth_tank (02b1).  Reconstructed so far: target_nth_tank.
 *
 * target_nth_tank is NOT the module's first function, so compiled alone it sits
 * at OBJ offset 0 and is compared against EXE 1a69:02b1 with objoff 0x0:
 *   python3 tools/cmpfn.py toolchain/dos/WORK/CHOOSETA.OBJ CHOOSETA_TEXT 1a69:02b1 0x148 0x0
 */

struct player {
    char _a[0x0e];
    int x;                  /* +0x0e : tank x (screen column) */
    int y;                  /* +0x10 : tank y */
    char _b[0x06];          /* 0x12 .. 0x17 */
    int alive;              /* +0x18 */
    char _c[0x20];          /* 0x1a .. 0x39 */
    int target_x;           /* +0x3a : copy of the chosen target's x */
    int target_y;           /* +0x3c : copy of the chosen target's y */
    char _d[0x62];          /* 0x3e .. 0x9f */
    int index;              /* +0xa0 : player number 0..9 */
    char _e[0x0c];          /* 0xa2 .. 0xad */
    struct player *target;  /* +0xae : far ptr to the chosen target (+0xae/+0xb0) */
    char _f[0x18];          /* 0xb2 .. 0xc9 : pad to the 0xca record size */
};

extern struct player g_players[10];     /* 0xd568, records of 0xca bytes */
extern struct player *g_current_player;  /* 0x5182 */
extern int cfg_maxplayers;               /* 0x50d4 */
extern int g_living_players;             /* 0xe340 */
extern int g_field_right;                /* 0xef3c */
extern int next_player();                /* 3a16:1606 (&pos, &out) */

/* target_nth_tank (1a69:02b1): the n-th living tank counting from the left of the
 * field becomes the current player's target.  Returns the tank, or null when that
 * tank is the current player (self) or there is none. */
struct player *target_nth_tank(n)
int n;
{
    struct player *p;       /* [bp-4] : iterator, then best-so-far */
    int iter;               /* [bp-6] */
    int minx;               /* [bp-8] */
    int marks[10];          /* [bp-0x1c] : 1 = skip this player number */
    int i;                  /* di : rank counter */
    int j;                  /* si : player scan */

    iter = 0;
    while (next_player(&iter, &p)) {
        if (p->alive == 0)
            marks[p->index] = 1;
        else
            marks[p->index] = 0;
    }
    for (i = 0; i < g_living_players; i++) {
        minx = g_field_right + 1;
        p = 0;
        for (j = 0; j < cfg_maxplayers; j++) {
            if (marks[j] == 0 && g_players[j].x < minx) {
                minx = g_players[j].x;
                p = &g_players[j];
            }
        }
        if (p == 0)
            return (struct player *) 0;
        marks[p->index] = 1;
        if (--n == -1) {
            if (p == g_current_player)
                return (struct player *) 0;
            g_current_player->target = p;
            g_current_player->target_x = p->x;
            g_current_player->target_y = p->y;
            return p;
        }
    }
    return (struct player *) 0;
}
