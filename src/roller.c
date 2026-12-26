/* roller.c -- the Roller weapon (Ghidra segment 3fbd).
 *
 * Reconstruction of Scorched Earth 1.5.  Compiled with Borland C++ 4.0:
 *
 *     BCC -c -ml -N -v roller.c        (this module HAS the stack check)
 *
 * Two functions in segment order:
 *   roller_hit(x,y)  3fbd:0003  -- a roller round landed: if it hit a tank
 *                                   directly, just explode; otherwise probe the
 *                                   terrain at the impact point to pick the
 *                                   downhill direction and launch a rolling
 *                                   projectile whose per-step function is
 *                                   roller_step.
 *   roller_step()    3fbd:027b  -- advances the rolling projectile by however
 *                                   many sub-steps the step accumulator allows;
 *                                   falls into pits, rolls along the ground,
 *                                   handles the field edges by wall type, and
 *                                   explodes when it reaches a dip, a tank, or a
 *                                   solid cell.
 *
 * Pixel convention used throughout: a screen pixel value >= 0x69 is sky/air,
 * < 0x69 is land (dirt/tank/concrete).  g_get_pixel returns unsigned so all the
 * 0x69 comparisons use unsigned jae/jbe (as the shipped code does).
 *
 * Status: MODULE COMPLETE 2/2 -- roller_hit 0/632, roller_step 0/628.
 *
 * verify:
 *   python3 tools/cmpfn.py toolchain/dos/WORK/ROLLER.OBJ ROLLER_TEXT 3fbd:0003 0x278 0x0
 *   python3 tools/cmpfn.py toolchain/dos/WORK/ROLLER.OBJ ROLLER_TEXT 3fbd:027b 0x274 0x278
 */

/* ---- shared field / shot state (DGROUP) ---------------------------------- */
extern int    g_field_left;     /* ef42: first column of the playing field   */
extern int    g_field_right;    /* ef3c: last column                          */
extern int    g_field_bottom;   /* ef38: last row                             */
extern int    g_current_weapon; /* e344: current player's weapon index        */
extern int    g_impact_x;       /* e346: where the last shot ended            */
extern int    g_impact_y;       /* e348                                       */
extern double g_shot_vx;        /* e4dc: horizontal velocity of the shot      */
extern int    g_hit_was_shield; /* e1e8: 1 if the shot struck a shield        */
extern int    g_wall_type;      /* 5154: wall behaviour in effect             */
extern int    g_projectile_index; /* e4da: projectile being updated           */
extern double g_step_time;      /* ceac: velocity->position factor per step   */

double g_step_accum = 0.0;              /* 6110: sub-step accumulator (UNCERTAIN name) */

/* ---- the graphics driver function pointers (far) ------------------------- */
extern int (*g_put_pixel)(int x, int y, int color);  /* eef4 */
extern unsigned (*g_get_pixel)(int x, int y);        /* eef8 */

/* ---- the weapon table: stride 0x34, first word is the blast radius ------- */
struct weapon { char _p00[0x18]; int radius; char _p1a[0x1a]; };
extern struct weapon g_weapons[];        /* 11f6 */

/* ---- a tank ------------------------------------------------------------- */
struct Player {
    char _0[0xa2];
    int  roller_damage;   /* +0xa2: damage a direct roller hit deals (UNCERTAIN) */
};
extern struct Player *g_hit_player;    /* e1e4: tank struck by the shot, or 0  */
extern struct Player *g_current_player;/* 5182: whose turn it is               */

/* ---- a projectile record (0x6c bytes) ----------------------------------- */
struct Projectile {
    char   _0[0x14];
    double x;              /* +0x14 */
    double y;              /* +0x1c */
    char   _24[0x44 - 0x24];
    int    field_44;       /* +0x44 */
    int    field_46;       /* +0x46 */
    char   _48[0x4c - 0x48];
    int  (*step_fn)();      /* +0x4c offset, +0x4e segment (far fn ptr)        */
    char   _50[0x66 - 0x50];
    int    dir;            /* +0x66: roll direction, +1 or -1                 */
    char   _68[0x6c - 0x68];
};
extern struct Projectile *g_projectiles;   /* ceb8: 100 records               */

/* ---- helpers (far) ------------------------------------------------------- */
extern int  explode(int x, int y, int radius, int settle);      /* 4d1e:015a */
extern int  player_damage(struct Player *p, int amount, int add_grudge); /* 3a16:0fe8 */
extern int  spawn_projectile();                                 /* 2a4a:0763 */
extern void draw_sky_pixel(int x, int y);                       /* 42c2:1519 */
extern void free_projectile(int projectile);                    /* 2a4a:2827 */
extern void settle_after_shot(void);                            /* 2a4a:23f8 */
extern void beep(unsigned freq, unsigned ms);                   /* 5571:0007 */

int roller_step();   /* defined below; roller_hit stores it as the step fn */

roller_hit(int x, int y)   /* K&R implicit int */
{
    int dir;         /* bp-2  */
    int radius;      /* bp-4  */
    int start_dir;   /* bp-6  */
    int idx;         /* bp-8  */
    /* the FP-status temp from the compare below takes bp-0a */

    if (x < g_field_left || x > g_field_right)
        return;

    radius = g_weapons[g_current_weapon].radius;

    /* a direct, non-shield hit on a tank: blow up and damage it, done. */
    if (g_hit_player != 0 && g_hit_was_shield == 0) {
        explode(x, y, radius, 1);
        player_damage(g_hit_player, g_hit_player->roller_damage, 1);
        return;
    }

    /* otherwise start rolling from the shot's impact point. */
    x = g_impact_x;
    y = g_impact_y;
    if (x == 0 && y == 0) {
        explode(x, y, radius, 1);
        return;
    }

    (*g_put_pixel)(x, y, 0xff);

    /* initial lean comes from the shot's horizontal direction. */
    if (g_shot_vx > 0.0)
        dir = 1;
    else
        dir = -1;
    start_dir = dir;

    {
        int left_wall;   /* bp-0c */
        int right_wall;  /* bp-0e */
        int left_steps;  /* bp-10 */
        int right_steps; /* bp-12 */
        int yy;          /* bp-14 */

        left_wall = 0;
        right_wall = 0;
        left_steps = 0;
        right_steps = 0;

        /* drop to the ground directly under the impact point. */
        yy = y;
        while (yy < g_field_bottom && (*g_get_pixel)(x, yy + 1) >= 0x69)
            yy++;

        if (yy < g_field_bottom) {
            int d;

            /* probe right: how far can it roll before a wall, step down? */
            d = 1;
            while (x + d <= g_field_right) {
                if ((*g_get_pixel)(x + d, yy) < 0x69)
                    break;
                if ((*g_get_pixel)(x + d, yy + 1) > 0x69) {
                    right_wall = 1;
                    break;
                }
                d++;
                right_steps++;
            }

            /* probe left. */
            d = -1;
            while (x + d >= g_field_left) {
                if ((*g_get_pixel)(x + d, yy) < 0x69)
                    break;
                if ((*g_get_pixel)(x + d, yy + 1) > 0x69) {
                    left_wall = 1;
                    break;
                }
                d--;
                left_steps++;
            }

            if (left_wall == 1 && right_wall == 0)
                dir = -1;
            else if (left_wall == 0 && right_wall == 1)
                dir = 1;

            /* on broad, open ground fall back to the shot's direction. */
            if (left_steps + right_steps > 6 && left_steps > 2 && right_steps > 2)
                dir = start_dir;
        }
    }

    idx = spawn_projectile(g_current_player, g_current_weapon, 0, 0, 0,
                           x, y, (float)10.0, (float)10.0);
    if (idx >= 0) {
        g_projectiles[idx].step_fn = roller_step;
        g_projectiles[idx].field_44 = -100;
        g_projectiles[idx].field_46 = -100;
        g_projectiles[idx].dir = dir;
    }
    return;
}

int roller_step()
{
    int dir;          /* bp-2 */
    int ox;           /* bp-4: last confirmed x (-> g_impact_x) */
    int oy;           /* bp-6: last confirmed y */
    int radius;       /* bp-8 */
    register int x;   /* si: working column */
    register int y;   /* di: working row */

    radius = g_weapons[g_current_weapon].radius;
    oy = y = (int)g_projectiles[g_projectile_index].y;
    ox = x = (int)g_projectiles[g_projectile_index].x;
    dir = g_projectiles[g_projectile_index].dir;

    g_step_accum += g_step_time * 50.0;

    while (g_step_accum > 1.0) {
        /* fall if there is air directly below. */
        if (y < g_field_bottom && (*g_get_pixel)(x, y + 1) >= 0x69) {
            y++;
        } else {
            x += dir;
            if (x < g_field_left || x > g_field_right) {
                /* ran off the side of the field: behaviour depends on walls. */
                if (g_wall_type == 0) {
                    g_impact_x = ox;
                    g_impact_y = oy;
                    draw_sky_pixel(g_impact_x, g_impact_y);
                    free_projectile(g_projectile_index);
                    return 0;
                }
                if (g_wall_type == 5) {
                    g_impact_x = ox;
                    g_impact_y = oy;
                    draw_sky_pixel(g_impact_x, g_impact_y);
                    explode(x, y, radius, 1);
                    free_projectile(g_projectile_index);
                    settle_after_shot();
                    return 0;
                } else {
                    if (g_wall_type == 1) {
                        /* wrap to the opposite edge. */
                        if (x < g_field_left)
                            x = g_field_right;
                        else
                            x = g_field_left;
                        if ((*g_get_pixel)(x, y) < 0x69) {
                            g_impact_x = ox;
                            g_impact_y = oy;
                            draw_sky_pixel(g_impact_x, g_impact_y);
                            explode(x, y, radius, 1);
                            free_projectile(g_projectile_index);
                            settle_after_shot();
                            return 0;
                        }
                    } else {
                        /* bounce off the wall. */
                        dir = -dir;
                        x = ox;
                        g_projectiles[g_projectile_index].dir = dir;
                        beep(0x3e8, 0x14);
                    }
                }
            }
            /* hit something solid in the new cell: explode. */
            if ((*g_get_pixel)(x, y) < 0x69) {
                g_impact_x = ox;
                g_impact_y = oy;
                explode(x, y, radius, 1);
                free_projectile(g_projectile_index);
                settle_after_shot();
                return 0;
            }
        }

        (*g_put_pixel)(x, y, 0xff);
        draw_sky_pixel(ox, oy);
        ox = x;
        oy = y;
        g_step_accum -= 1.0;
    }

    g_projectiles[g_projectile_index].x = (double)x;
    g_projectiles[g_projectile_index].y = (double)y;
    return 0;
}
