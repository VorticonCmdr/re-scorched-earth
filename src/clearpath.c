/* clearpath.c -- the "line of fire" walk_line callback (Ghidra segment 2276).
 *
 *     BCC -c -ml -N -v clearpath.c     (-N on)
 *
 * clear_path_pixel (2276:000d): walk_line callback used to test whether the
 * path to a target is clear.  For each pixel inside the play field it reads
 * the colour: a non-sky colour (>= 0x69) is counted and reported as a hit
 * (return 1); a sky pixel marks the path as blocked and continues (return 0).
 */

extern unsigned (*g_get_pixel)();       /* 0xeef8 (unsigned: jae) */
extern int g_field_left;                /* 0xef42 */
extern int g_field_right;                /* 0xef3c */
extern int g_field_top;                /* 0xef40 */

int g_path_blocked;                     /* 0xcc9a */
int g_path_count;                       /* 0xcc9c */

clear_path_pixel(x, y)
int x, y;
{
    if (x < g_field_left || x > g_field_right)
        return 0;
    if (y < g_field_top)
        return 0;
    if ((*g_get_pixel)(x, y) < 0x69) {
        g_path_blocked = 1;
        return 0;
    }
    g_path_count++;
    return 1;
}

struct player {                     /* stride 0xca */
    char _p0[0xe];
    int  xcenter;                   /* +0x0e */
    int  _p1;
    int  x;                         /* +0x12 */
    int  y;                         /* +0x14 */
    char _p2[2];
    int  alive;                     /* +0x18 */
    char _p3[0x60];
    int  allied[12];                /* +0x7a */
    int  angle;                     /* +0x92 */
    char _p4[10];
    int  power;                     /* +0x9e */
    int  index;                     /* +0xa0 */
    char _p5[0x28];
};

extern struct player g_players[];   /* 0xd568 */
extern int  cfg_maxplayers;         /* 0x50d4 */
extern void walk_line();            /* 0x171b:0733 */
extern int  current_aim_angle();    /* 0x3912:0ad4 */
extern int  random_below();         /* 0x2bf9:048b */
extern double cos();                /* 0:1204 or 0:13d1 */
extern double sin();

/* clear_path_length (2276:005e): open pixels before an obstacle, -1 if none. */
clear_path_length(x1, y1, x2, y2)
int x1, y1, x2, y2;
{
    g_path_blocked = -1;
    g_path_count = 0;
    walk_line(x1, y1, x2, y2, clear_path_pixel);
    return (g_path_blocked == -1) ? -1 : g_path_count;
}

/* barrel_clear_distance (2276:00a5): the same for 1000 pixels from the barrel.
 * Original bug: the sine is added to y, so it looks down. */
barrel_clear_distance(p)
struct player far *p;
{
    double rad;

    {
        double deg = current_aim_angle();   /* or an inlined deg2rad() */
        rad = deg * 0.017453293;
    }
    return clear_path_length(p->x, p->y, (int)(cos(rad) * 1000.0 + p->x),
                             (int)(sin(rad) * 1000.0 + p->y));
}

/* count_tanks_by_side (2276:014e): living tanks left and right of p. */
count_tanks_by_side(p, left, right)
struct player far *p;
int far *left;
int far *right;
{
    register int i;

    *left = 0;
    *right = 0;
    for (i = 0; i < cfg_maxplayers; i++) {
        if (p->index != i && g_players[i].alive != 0) {
            if (g_players[i].xcenter < p->xcenter)
                (*left)++;
            else
                (*right)++;
        }
    }
    if (*left > *right)
        return -1;
    if (*right > *left)
        return 1;
    if (random_below(2) == 1)
        return 1;
    return -1;
}

/* count_enemies_by_side (2276:01e7): the same without allied tanks. */
count_enemies_by_side(p, left, right)
struct player far *p;
int far *left;
int far *right;
{
    register int i;

    *left = 0;
    *right = 0;
    for (i = 0; i < cfg_maxplayers; i++) {
        if (g_players[i].alive != 0 && p->allied[i] == 0) {
            if (g_players[i].xcenter < p->xcenter)
                (*left)++;
            else
                (*right)++;
        }
    }
    if (*left > *right)
        return -1;
    if (*right > *left)
        return 1;
    if (random_below(2) == 1)
        return 1;
    return -1;
}

/* barrel_is_clear (2276:0286): 0 if the angle is above 85, the power below 150
 * or something stands within 30 pixels; *dist gets the free distance. */
barrel_is_clear(p, dist)
struct player far *p;
int far *dist;
{
    register int ok, d;

    ok = 1;
    if (p->angle > 85 || p->power < 150)
        ok = 0;
    if (ok) {
        d = barrel_clear_distance(p);
        if (d >= 0 && d < 30)
            ok = 0;
        if (dist != 0) {
            if (d != -1)
                *dist = d;
            else
                *dist = 100;
        }
    }
    return ok;
}
