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

int g_old_shot_stopped;                 /* 0xcaaa */
int g_old_shot_bounce;                  /* 0xcaac */
extern int  (*g_get_pixel)();      /* 0xeef8: (x, y) -> colour */
extern int  g_wind;                /* 0x515a */
extern double g_air_drag;          /* 0x5178: 1.0 - AIR_VISCOSITY/10000 */

extern double cos();               /* 0:13d1 */
extern double sin();               /* 0:1204 */
extern double sqrt();              /* 0:0fc8 */
extern void   walk_line();         /* 171b:0733: (x1, y1, x2, y2, step) */

struct player { char _a[0x1a]; int f1a; };
extern struct player far *g_current_player;  /* 0x5182 */

extern int old_shot_step();        /* 1d84:02a4 (defined below) */

/* old_simulate_shot (1d84:0007): fly a test shot from (x,y) at the given power
 * and angle, integrating drag, gravity and wind and walking each step with
 * walk_line/old_shot_step, bouncing off walls up to a few times, until the shot
 * stops.  Unused in the shipped game.
 *
 * The FP constants are plain literals: BC4 pools them in _DATA in first-use
 * order (0x00b6-0x00e1, 0x2c bytes), storing a positive one that fits a float
 * exactly as a dword.  As `extern float` they load in the wrong order. */
void old_simulate_shot(x, y, power, angle)
register int x;
register int y;
int power;
int angle;
{
    double t8;

    t8 = angle * 0.017453293;
    {
        double vx;
        double vy;
        double fx;
        double fy;
        int ix;
        int iy;
        int flag;
        int count;
        double speed;
        double bounce;

        count = 0;
        g_old_shot_stopped = 0;
        g_old_shot_bounce = 0;
        vx = cos(t8) * power;
        vy = sin(t8) * power;
        ix = x;
        iy = y;
        fx = x;
        fy = y;
        flag = 1;
        g_shot_drawn_x = x;
        g_shot_drawn_y = y;
        while (flag) {
            speed = vx * vx + vy * vy;
            if (speed > 1000000.0) {
                speed = sqrt(speed) / 1000.0;
                vx /= speed;
                vy /= speed;
                speed = 1000000.0;
            }
            fx += vx / 50.0;
            fy -= vy / 50.0;
            if (g_air_drag != 1.0) {
                vx *= g_air_drag;
                vy *= g_air_drag;
            }
            vy -= 10.0;
            vx += g_wind / 40.0;
            g_old_shot_bounce = 0;
            walk_line(ix, iy, (int)fx, (int)fy, old_shot_step);
            if (g_old_shot_stopped != 0)
                return;
            else {
                if (g_old_shot_bounce != 0) {
                    count++;
                    bounce = (g_wall_type == 3 || count < 6) ? -1.0 : -1.5;
                    fx = g_shot_drawn_x;
                    fy = g_shot_drawn_y;
                    if (g_old_shot_bounce == 1)
                        vx *= bounce;
                    else
                        vy *= bounce;
                    g_old_shot_bounce = 0;
                }
                ix = (int)fx;
                iy = (int)fy;
            }
        }
    }
    return;
}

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
    }
    if (y >= g_field_top && g_field_left <= x && x <= g_field_right &&
        (c = (*g_get_pixel)(x, y), c) < 0x69 && g_current_player->f1a + 5 != c) {
        old_shot_stop(x, y);
        return 0;
    }
    g_shot_drawn_x = x;
    g_shot_drawn_y = y;
    return 1;
}
