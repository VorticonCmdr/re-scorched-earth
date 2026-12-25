/* oldshot.c -- an unused, self-contained test-shot simulator (Ghidra segment
 * 1d84).  old_simulate_shot flies a projectile with drag, wind and wall bounces
 * until it hits something, using walk_line with old_shot_step as its per-pixel
 * callback; old_shot_stop records the stopping point.  No live caller remains in
 * the shipped game, but the code is still linked in and must match byte-for-byte.
 *
 * Reconstruction of Scorched Earth 1.5.  Borland C++ 4.0: BCC -c -ml -N -v.
 */

extern int  g_field_left;          /* 0xef42 */
extern int  g_field_right;         /* 0xef3c */
extern int  g_field_top;           /* 0xef40 */
extern int  g_field_bottom;        /* 0xef38 */
extern int  g_wall_type;           /* 0x5154: 0 = none, 5 = wrap, else bounce */
extern int  g_shot_drawn_x;        /* 0xe34a */
extern int  g_shot_drawn_y;        /* 0xe412 */
extern int  g_old_shot_stopped;    /* 0xcaaa */
extern int  g_old_shot_bounce;     /* 0xcaac */
extern int  (*g_get_pixel)();      /* 0xeef8: (x, y) -> colour */

struct player { char _a[0x1a]; int f1a; };
extern struct player far *g_current_player;  /* 0x5182 */

/* old_shot_stop (1d84:0280): record the point the shot stopped at and raise the
 * stop flag. */
void old_shot_stop(x, y)
int x;
int y;
{
    g_shot_drawn_x = x;
    g_shot_drawn_y = y;
    g_old_shot_stopped = 1;
    return;
}

/* old_shot_step (1d84:02a4): walk_line callback.  Returns 1 while the pixel is
 * free to fly through; on leaving the field it either stops the shot (no wall or
 * wrap) or flags a bounce (side = 1, top = 2); inside the field it stops when the
 * pixel is solid and not the firing tank's own colour. */
int old_shot_step(x, y)
register int x;
register int y;
{
    int c;

    if (x < g_field_left || x > g_field_right) {
        if (g_wall_type == 0) {
            old_shot_stop(x, y);
            return 0;
        } else {
            if (g_wall_type == 5)
                old_shot_stop(x, y);
            else
                g_old_shot_bounce = 1;
            return 0;
        }
    }
    if (g_wall_type != 0 && y < g_field_top) {
        if (g_wall_type == 5)
            old_shot_stop(x, y);
        else
            g_old_shot_bounce = 2;
        return 0;
    }
    if (y >= g_field_bottom) {
        old_shot_stop(x, y);
        return 0;
    } else {
        if (y >= g_field_top && g_field_left <= x && x <= g_field_right &&
            (c = (*g_get_pixel)(x, y)) < 0x69 && g_current_player->f1a + 5 != c) {
            old_shot_stop(x, y);
            return 0;
        }
        g_shot_drawn_x = x;
        g_shot_drawn_y = y;
        return 1;
    }
}
