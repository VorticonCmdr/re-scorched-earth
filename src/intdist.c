/* intdist.c -- integer distance + the Identify Tank dialog (Ghidra segment 2fa0).
 *
 *     BCC -c -ml -N -v intdist.c        (-N ON)
 *
 * Module functions (seg 2fa0, in order): int_distance (000f), nearest_tank (0091),
 * identify_tank_draw (0123), identify_tank (041d).
 */

struct player {
    char _a[0x0e];
    int  x;                 /* +0x0e */
    int  y;                 /* +0x10 */
    char _b[0xb8];          /* pad to the 0xca record size */
};

extern double sqrt(double x);
extern int next_living_player(); /* 2a16:1648 (int *pos, struct player **out) */

/* int_distance (2fa0:000f): sqrt(dx*dx + dy*dy) rounded to a whole number;
 * 0 when the points coincide. */
int_distance(x1, y1, x2, y2)
int x1, y1, x2, y2;
{
    double dx, dy;

    dx = x1 - x2;
    dy = y1 - y2;
    dx = dx * dx + dy * dy;
    if (dx == 0.0)
        return 0;
    return sqrt(dx);
}

/* nearest_tank (2fa0:0091): the living player nearest to (x,y) but closer than
 * maxdist, or null. */
struct player *nearest_tank(x, y, maxdist)
int x, y, maxdist;
{
    int iter;               /* [bp-2] */
    struct player *best;     /* [bp-4]/[bp-6] */
    struct player *p;        /* [bp-8]/[bp-0xa] */
    register int threshold;  /* si */
    register int d;         /* di */

    iter = 0;
    threshold = maxdist;
    best = 0;
    while (next_living_player(&iter, &p)) {
        d = int_distance(x, y, p->x, p->y);
        if (d < threshold) {
            threshold = d;
            best = p;
        }
    }
    return best;
}

/* --- identify_tank (2fa0:041d) -------------------------------------------- *
 * NOTE: in segment order identify_tank_draw (0123) comes BEFORE this; add it
 * ahead of this function when reconstructed. */

struct win {
    int x;                  /* +0x00 */
    int y;                  /* +0x02 */
    char _pad[0x14 - 4];
    void (*on_draw)();      /* +0x14 far fn ptr */
};

extern void tk_default();               /* 3f19:17d0 : default handler far-ptr */
extern struct win far *tk_open();       /* 3f19:00e2 */
extern int  tk_add_label();             /* 3f19:2577 */
extern void tk_set_bounds();            /* 3f19:019c */
extern void tk_show();                  /* 3f19:2c62 */
extern void tk_run();                   /* 3f19:045d */
extern void tk_free();                  /* 3f19:024c */
extern void identify_tank_draw();       /* 2fa0:0123 : the draw callback */

extern struct player far *g_id_tank;    /* 0xd080 : tank the draw panel shows */
extern int  g_status_bar;               /* 0x50ea : status-bar-visible flag */
extern int  g_id_win_x;                 /* 0x4fc8 : saved dialog x (-1 = unset) */
extern int  g_id_win_y;                 /* 0xd084 : saved dialog y */
extern int  g_screen_right;             /* 0xef3e */
extern int  g_screen_bottom;            /* 0xef3a */
extern char far *g_id_title;            /* 0x232c : the dialog title string */

/* identify_tank (2fa0:041d): pop up the Identify Tank panel for the tank
 * nearest (x,y); remember where the player dragged it.  Uses PATTERNS pattern
 * 15 -- a separate pointer per far-ptr use (w1 for tk_set_bounds, w2 for the
 * on_draw store = identify_tank_draw 2fa0:0123).  SOURCE-EXACT (-N -v):
 * 2 diffs only, the backward near-call to nearest_tank (e8 rel16 at 0x437),
 * which resolves once identify_tank_draw (0123, 762B) is in place between them
 * [[backward-near-call-position-dependent]].  Confirms the far-ptr-field-store
 * "wall" was source shape (pattern 15), not a compiler patch level. */
void identify_tank(x, y)
int x, y;
{
    struct win far *win;    /* bp-2/-4  */
    int ctrl;               /* bp-6     */
    struct win far *w1;     /* bp-8/-0xa  */
    struct win far *w2;     /* bp-0xc/-0xe */
    register int h;         /* si       */

    g_id_tank = nearest_tank(x, y, 0xa);
    if (g_id_tank == 0)
        return;
    h = 0x4b;
    if (g_status_bar != 0)
        h += 0xf;
    if (g_id_win_x == -1) {
        win = tk_open(0, 0, 0x64, h);
        w1 = win;
        tk_set_bounds(w1, 0, 0, g_screen_right, g_screen_bottom);
    } else {
        win = tk_open(g_id_win_x, g_id_win_y, g_id_win_x + 0x64, g_id_win_y + h);
    }
    ctrl = tk_add_label(win, 0, 5, g_id_title, tk_default);
    tk_show(win, ctrl);
    w2 = win;
    w2->on_draw = identify_tank_draw;
    tk_run(win, 1);
    g_id_win_x = win->x;
    g_id_win_y = win->y;
    tk_free(win);
    return;
}
