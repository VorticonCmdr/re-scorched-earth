/* leapfrog.c -- the LeapFrog weapon (Ghidra segment 3382).
 *
 *     BCC -c -ml -N -v leapfrog.c      (-N on; DOS name LEAPFROG.C)
 *
 * leapfrog_hit (3382:0006, len 0x1ee, myoff 0):   void leapfrog_hit(int x, int y)
 *   BYTE-EXACT 0/494.  The current projectile has landed.  Record where it hit,
 *   flash/damage the struck tank, blast a crater whose radius shrinks with each
 *   hop, and -- while hops remain -- relaunch a fresh projectile at the same
 *   angle and 1/1.5 the speed, decrementing the hop count.
 *
 *   Needs -v: without it BC4 merges the shield branch's `add sp,8` into the
 *   explosion's.  Projectile field 0x2a is one far pointer (0x2a/0x2c are pushed
 *   from a single address), and the speed divisor at 0x50d0 is a float (1.5f).
 *
 * Sole function in segment 3382.
 *
 * verify:
 *   python3 tools/cmpfn.py toolchain/dos/WORK/LEAPFROG.OBJ LEAPFROG_TEXT 3382:0006 0x1ee 0x0
 */

struct proj {
    char   pad00[0x24];     /* 0x00 position / speeds / exact pos */
    int    field_24;        /* 0x24 guidance item */
    int    field_26;        /* 0x26 weapon */
    char   pad28[2];        /* 0x28 trace colour */
    char far *field_2a;     /* 0x2a player who fired */
    int    field_2e;        /* 0x2e explode-on-contact */
    char   pad30[0x24];     /* 0x30 */
    int    field_54;        /* 0x54 hops left */
    double field_56;        /* 0x56 speed */
    double field_5e;        /* 0x5e angle */
    char   pad66[6];        /* 0x66 */
};                          /* 0x6c */

struct player {
    char   pad[0xa2];
    int    field_a2;        /* 0xa2 worth (low word) */
};

extern struct proj   far *g_projectiles;      /* 0xceb8 */
extern int                g_projectile_index; /* 0xe4da */
extern int                g_leapfrog_radius[3];/* 0x50ca : 20,25,30 */
extern double             g_explosion_scale;  /* 0x50da */
extern float              g_leap_speed_divisor;/* 0x50d0 : 1.5 */
extern int                g_shot_drawn_x[100]; /* 0xe34a */
extern int                g_shot_drawn_y[100]; /* 0xe412 */
extern struct player far *g_hit_player;       /* 0xe1e4 */
extern int                g_hit_was_shield;   /* 0xe1e8 */

extern void   play_tone();        /* 4571:0007 */
extern void   draw_hit_flash();   /* 3912:04b2 */
extern void   apply_hit();        /* 2a16:0fe8 */
extern void   explode_at();       /* 3d1e:015a */
extern void   recolor_landscape();/* 3912:0465 */
extern int    launch_projectile();/* 1a4a:0763 */
extern double fp_cos();           /* 0000:1204 */
extern double fp_sin();           /* 0000:13d1 */

void leapfrog_hit(x, y)
int x;
int y;
{
    int hops;
    int new_idx;
    double newspeed, angle;
    int power;

    hops = g_projectiles[g_projectile_index].field_54;
    power = (int)(g_leapfrog_radius[hops] * g_explosion_scale);
    g_shot_drawn_x[g_projectile_index] = x;
    g_shot_drawn_y[g_projectile_index] = y;

    if (g_hit_player != 0) {
        if (g_hit_was_shield != 0) {
            struct player far *p;
            play_tone(0x3e8, 0xa);
            p = g_hit_player;
            draw_hit_flash(p, 0xa, 0);
            goto after_blast;
        }
        apply_hit(g_hit_player, g_hit_player->field_a2, 1);
    }
    explode_at(x, y, power, 0);
after_blast:

    if (hops == 0)
        return;

    recolor_landscape();
    newspeed = g_projectiles[g_projectile_index].field_56 / g_leap_speed_divisor;
    angle = g_projectiles[g_projectile_index].field_5e;
    new_idx = launch_projectile(
        g_projectiles[g_projectile_index].field_2a,
        g_projectiles[g_projectile_index].field_26,
        g_projectiles[g_projectile_index].field_2e,
        g_projectiles[g_projectile_index].field_24,
        0,
        g_shot_drawn_x[g_projectile_index],
        g_shot_drawn_y[g_projectile_index],
        fp_sin(angle) * newspeed,
        fp_cos(angle) * newspeed);
    if (new_idx >= 0) {
        g_projectiles[new_idx].field_54 = hops - 1;
        g_projectiles[new_idx].field_56 = newspeed;
        g_projectiles[new_idx].field_5e = angle;
    }
    return;
}
