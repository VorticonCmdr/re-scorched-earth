/* lightning.c -- storm lightning: the bolt line-callback, the thunder flash,
 * the strike sequence and the recursive bolt generator (Ghidra segment 480f).
 *
 * Reconstruction of Scorched Earth 1.5.  Compiled with Borland C++ 4.0:
 *
 *     BCC -c -ml -N -v lightning.c     (this module HAS the stack check -> -N on)
 *
 * Verify:
 *   python3 tools/cmpfn.py toolchain/dos/WORK/LIGHTNIN.OBJ LIGHTNIN_TEXT 480f:000c 0x138 0x0
 *
 * Functions reconstructed so far: lightning_step (leading).
 * Module function list (seg 480f):
 *   480f:000c lightning_step   (len 0x13c to next)
 *   480f:0148 thunder
 *   480f:0219 lightning_strike
 *   480f:0390 lightning_bolt
 */

extern int  g_field_left;              /* 0xef42: first field column   */
extern int  g_field_right;             /* 0xef3c: last field column    */
extern int  g_walls_wrap;              /* 0x510e: 1 when walls are Wrap */
extern int  cfg_hostile_environment;   /* 0x513c: HOSTILE_ENVIRONMENT  */
extern int  (*g_get_pixel)(int x, int y);           /* 0xeef8 */
extern int  (*g_put_pixel)(int x, int y, int color);/* 0xeef4 */

/* lightning-bolt running state (unnamed in symbols; consecutive DGROUP ints) */

struct player { char _pad[0xca]; };    /* 0xca-byte records */
extern struct player g_players[];      /* 0xd568 */

extern void hit_tank();                /* 4912:04b2 (inter-seg far call) */
extern int  random_below();            /* 3bf9:048b (inter-seg far call) */

int g_bolt_x;                           /* 0xee34 */
int g_bolt_y;                           /* 0xee36 */
int g_bolt_flag38;                      /* 0xee38 : set 1 ("reached ground"/done) */
int g_bolt_flag3a;                      /* 0xee3a : set 1 ("stop stepping")       */
int g_bolt_minx;                        /* 0xee3c */
int g_bolt_maxx;                        /* 0xee3e */
int g_bolt_maxy;                        /* 0xee40 */
int g_bolt_count;                       /* 0xee42 */
int g_bolt_tank_hit;                    /* 0xee44 : set 1 when a tank was struck  */

/* lightning_step (480f:000c): the per-pixel callback walked along the bolt.
 *   - off the sides: stop (or wrap the x coordinate to the far edge);
 *   - over a tank colour (<0x50): if HOSTILE_ENVIRONMENT, deal 10 damage, then
 *     record the end point and stop;
 *   - over dirt (>=0x69): grow the damage box, burn the pixel white, and with a
 *     1-in-10 chance record the end point and stop; otherwise keep going;
 *   - over sky (0x50..0x68): paint a flicker colour and stop.
 * Returns 1 to continue the line, 0 to end it. */
lightning_step(x, y)
int x, y;
{
    int c;

    if (x < g_field_left || x > g_field_right) {
        if (g_walls_wrap == 0) {
            g_bolt_x = x;
            g_bolt_y = y;
            g_bolt_flag38 = 1;
            g_bolt_flag3a = 1;
            return 0;
        }
        if (x < g_field_left)
            x = g_field_right - (g_field_left - x - 1);
        else
            x = x - g_field_right + g_field_left - 1;
    }
    c = (*g_get_pixel)(x, y);
    if (c < 0x50) {
        if (cfg_hostile_environment != 0) {
            hit_tank(&g_players[c / 8], 0xa, 1);
            g_bolt_tank_hit = 1;
        }
        g_bolt_x = x;
        g_bolt_y = y;
        g_bolt_flag38 = 1;
        g_bolt_flag3a = 1;
        return 0;
    }
    if (c >= 0x69) {
        if (x < g_bolt_minx)
            g_bolt_minx = x;
        if (x > g_bolt_maxx)
            g_bolt_maxx = x;
        if (y > g_bolt_maxy)
            g_bolt_maxy = y;
        (*g_put_pixel)(x, y, 0xff);
        if (random_below(0xa) == 2) {
            g_bolt_x = x;
            g_bolt_y = y;
            g_bolt_flag3a = 1;
            return 0;
        }
        return 1;
    }
    g_bolt_x = x;
    g_bolt_y = y;
    (*g_put_pixel)(x, y, random_below(5) + 0x51);
    g_bolt_flag38 = 1;
    g_bolt_flag3a = 1;
    return 0;
}

/* lightning_step is BYTE-EXACT (0/312, -N -v).  The "wall" was a source-shape
 * bug, NOT a compiler residual: the sky case (c in 0x50..0x68) must be written
 * as FALL-THROUGH after the `if (c >= 0x69) { ...; return 1; }` block, not as an
 * `else`.  Because the dirt if-block ends in returns, an explicit `else` makes
 * BC4 emit a dead skip-jump before the else body; that extra 2-byte jump also
 * pushed the shared return out of short-jump range, forcing a near jmp earlier
 * and cascading into ~95 misaligned bytes.  Removing the `else` -> 0 diffs. */

extern int  cfg_sky;                   /* 0x5110: 3 = storm */
extern int  cfg_sound;                 /* 0xef46 */
extern int  g_field_top;               /* 0xef40 */
extern int  g_field_bottom;            /* 0xef38 */

extern int  (*g_palette_set_entry)();  /* 0xef08: index, r, g, b */
extern int  (*g_palette_upload)();     /* 0xeefc: first, count */
extern void beep();                    /* 0x4571:0007 */
extern void delay();                   /* 0:9af6 */
extern void sound();                   /* 0:a281 */
extern void speaker_off();             /* 0x4571:0168 */
extern void set_scorched_dirt_palette(); /* 0x1d4f:0073 */
extern void set_vga_color();           /* 0x456b:0005 */
extern void draw_sky_pixel();          /* 0x32c2:1519 */
extern void settle_after_shot();       /* 0x1a4a:23f8 */
extern void walk_line();               /* 0x171b:0733 */
void lightning_bolt();

/* thunder (480f:0148): 2 to 5 short brightenings of the clouds with a click. */
void thunder()
{
    int n;
    register int i, j;

    if (cfg_sky != 3)
        return;
    n = random_below(4) + 2;
    for (i = 0; i < n; i++) {
        beep(random_below(100), 1);
        for (j = 10; j < 30; j++)
            (*g_palette_set_entry)(j - 10, (j - 10) * 2 + 20,
                                   (j - 10) * 2 + 20, (j - 10) * 2 + 20);
        (*g_palette_upload)(130, 20);
        for (j = 10; j < 30; j++)
            (*g_palette_set_entry)(j - 10, (j - 10) * 2, (j - 10) * 2, (j - 10) * 2);
        (*g_palette_upload)(130, 20);
        delay(random_below(200));
    }
    return;
}

/* lightning_strike (480f:0219): draw the bolt, brighten the sky, remove it. */
void lightning_strike()
{
    register int x, y;

    if (cfg_sky != 3)
        return;
    set_scorched_dirt_palette();
    g_bolt_tank_hit = 0;
    g_bolt_minx = 1000;
    g_bolt_maxx = 0;
    g_bolt_maxy = 0;
    g_bolt_count = 0;
    set_vga_color(255, 63, 63, 10);
    if (cfg_sound != 0)
        sound(2000);
    lightning_bolt(random_below(g_field_right - g_field_left - 50) + 25, g_field_top);
    for (x = 0; x < 10; x++)
        (*g_palette_set_entry)(x, x * 3, x * 3, x * 3 + 30);
    for (x = 10; x < 30; x++)
        (*g_palette_set_entry)(x, (x - 10) * 2 + 20, (x - 10) * 2 + 20,
                               (x - 10) * 2 + 20);
    (*g_palette_upload)(120, 30);
    for (y = g_field_top; y <= g_bolt_maxy; y++)
        for (x = g_bolt_minx; x <= g_bolt_maxx; x++)
            if ((*g_get_pixel)(x, y) == 255)
                draw_sky_pixel(x, y);
    for (x = 0; x < 10; x++)
        (*g_palette_set_entry)(x, x, x, x + 30);
    for (x = 10; x < 30; x++)
        (*g_palette_set_entry)(x, (x - 10) * 2, (x - 10) * 2, (x - 10) * 2);
    (*g_palette_upload)(120, 30);
    if (cfg_sound != 0)
        speaker_off();
    if (g_bolt_tank_hit != 0)
        settle_after_shot();
    return;
}

/* lightning_bolt (480f:0390): a random piece towards the ground; calls itself
 * at the end point, with up to about 12 extra branches. */
void lightning_bolt(x, y)
int x;
register int y;
{
    int ny, d;
    register int nx;

    beep(random_below(50), 0);
    if (y == g_field_bottom)
        return;
    d = g_field_bottom - y;
    nx = random_below(d + 1) + x - (d >> 1);
    g_bolt_flag38 = 0;
    g_bolt_flag3a = 0;
    walk_line(x, y, nx, g_field_bottom, lightning_step);
    if (g_bolt_flag38 == 1 || g_bolt_flag3a == 0)
        return;
    nx = g_bolt_x;
    ny = g_bolt_y;
    lightning_bolt(nx, ny);
    if (g_bolt_count > 12)
        return;
    if (random_below(10) > 7) {
        lightning_bolt(nx, ny);
        g_bolt_count++;
        if (random_below(10) > 7) {
            lightning_bolt(nx, ny);
            g_bolt_count++;
        }
    }
    return;
}
