/* shotfall.c -- MIRV / Death's Head descent test (Ghidra segment 4bac).
 *
 *     BCC -c -ml -N -v shotfall.c      (-N on)
 *
 * Externs: g_projectiles 0xceb8 (far Projectile*, stride 0x6c, vy double at +0xc).
 */

struct player {
    char fill_0[0xe];
    int x;                  /* 0x0e */
    int y;                  /* 0x10 */
    char fill_12[0x18 - 0x12];
    int alive;              /* 0x18 */
    char fill_1a[0xca - 0x1a];
};

extern struct player g_players[];    /* 0xd568: records of 0xca bytes */

struct projectile {
    char fill_0[0xc];       /* 0x00 */
    double vy;              /* 0x0c */
    double px;              /* 0x14 */
    double py;              /* 0x1c */
    char fill_24[0x2a - 0x24];
    struct player far *owner;  /* 0x2a (offset) / 0x2c (segment) */
    char fill_2e[0x44 - 0x2e];
    int x;                  /* 0x44: current column */
    char fill_46[0x6c - 0x46];
};

extern struct projectile far *g_projectiles;    /* 0xceb8 */

extern int g_living_players;         /* 0xe340 */
extern int g_walls_wrap;             /* 0x510e: 1 for wrap-around walls */
extern int g_field_left;             /* 0xef42 */
extern int g_field_right;            /* 0xef3c */
extern int (*g_get_pixel)();         /* 0xeef8 */

/* is_shot_falling (4bac:0000): true once the shot's vertical velocity is
 * negative (now descending). */
is_shot_falling(i)
int i;
{
    return g_projectiles[i].vy < 0.0;
}

/* is_shot_near_tank (4bac:003d): true when shot i is within 15 pixels in both
 * x and y of some other living tank.  Unused. */
is_shot_near_tank(i)
int i;
{
    int j;
    int d;

    for (j = 0; j < g_living_players; j++) {
        if (g_players[j].alive != 0 &&
            g_projectiles[i].owner != &g_players[j]) {
            d = (int)(g_projectiles[i].px - g_players[j].x);
            if (d >= -15 && d <= 15) {
                d = (int)(g_projectiles[i].py - g_players[j].y);
                if (d >= -15 && d <= 15)
                    return 1;
            }
        }
    }
    return 0;
}

/* is_path_clear (4bac:010c): scan a row from x toward target in one direction;
 * dirt (0x50..0x68) blocks, a tank pixel (>=0x69) counts as clear and the scan
 * continues, sky (<0x50) is clear. */
is_path_clear(x, target, y, dir)
int x;
int target;
int y;
int dir;
{
    int s;
    int c;

    if (dir == 1) {
        if (target < x && g_walls_wrap == 0)
            return 0;
        for (s = x + 1; s != target; s++) {
            if (s > g_field_right)
                s = g_field_left;
            c = (*g_get_pixel)(s, y);
            if (c < 0x69) {
                if (c < 0x50)
                    return 1;
                return 0;
            }
        }
    } else {
        if (target > x && g_walls_wrap == 0)
            return 0;
        for (s = x - 1; s != target; s--) {
            if (s < g_field_left)
                s = g_field_right;
            c = (*g_get_pixel)(s, y);
            if (c < 0x69) {
                if (c < 0x50)
                    return 1;
                return 0;
            }
        }
    }
    return 1;
}

/* choose_horz_direction (4bac:01b7): which way (+1/-1) is shorter from a to b;
 * with wrap-around walls the sign is reversed (a known game bug). */
choose_horz_direction(a, b)
int a;
int b;
{
    int d;

    if (g_walls_wrap != 0) {
        d = a - b;
        if (d < 0) {
            if ((g_field_right - b) + (a - g_field_left) >= -d)
                return 1;
            return -1;
        } else {
            if ((g_field_right - a) + (b - g_field_left) >= d)
                return -1;
            return 1;
        }
    }
    if (a >= b)
        return 1;
    return -1;
}

/* horz_guidance_start (4bac:022c, last): decide which way a guided shot should
 * steer.  A descending shot aims toward its target column (reversing around
 * wrap walls when the direct path is blocked); otherwise it uses the sign of
 * its offset, giving up (0) when the path stays blocked. */
int horz_guidance_start(i, a, b)
int i;
int a;
int b;
{
    int dir;

    if (g_projectiles[i].vy < 0.0) {
        dir = choose_horz_direction(a, g_projectiles[i].x);
        if (g_walls_wrap != 0) {
            if (is_path_clear(a, g_projectiles[i].x, b, dir) == 0) {
                dir = (dir >= 0) ? -1 : 1;
                if (is_path_clear(a, g_projectiles[i].x, b, dir) == 0)
                    dir = (dir >= 0) ? -1 : 1;
            }
        }
        return dir;
    }
    dir = a - g_projectiles[i].x;
    if (dir == 0)
        return 1;
    if (g_walls_wrap != 0) {
        dir = choose_horz_direction(a, g_projectiles[i].x);
        if (is_path_clear(a, g_projectiles[i].x, b, dir) == 0) {
            dir = (dir >= 0) ? -1 : 1;
            if (is_path_clear(a, g_projectiles[i].x, b, dir) == 0)
                return 0;
        }
        return dir;
    } else {
        dir = (dir >= 0) ? 1 : -1;
        if (is_path_clear(a, g_projectiles[i].x, b, dir) == 0)
            return 0;
        return dir;
    }
}
