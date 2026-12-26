/* meteor.cpp -- the Stars weapon's between-turns meteor (Ghidra segment 3581).
 *
 *     BCC -c -ml -N -v -vi meteor.cpp        (-N on)
 *
 * meteor_strike (3581:000f, len 0xc5, myoff 0):
 *   Picks random entry/exit points across the play field, flashes a bright
 *   white palette entry, clears the trail buffer, then runs the animation.
 *   All integer (no FP).
 *
 * BYTE-EXACT 1/197 (-N) -- the 1 diff is the expected TLINK far-call-opt byte
 * (forward intra-module call to meteor_fly).  Decisive shapes:
 *  - registers: mark ONLY midy `register` (-> si); x1 then auto-allocates to di.
 *    Marking both put x1 in si (first-used wins si), swapping them vs the build.
 *  - midpoints use `>> 1`, NOT `/ 2`: `/2` on a signed int emits the cwd/sub
 *    round-to-zero divide; the build uses a plain `sar ax,1` (shift).
 *  - `midy -= 10;` is a SEPARATE statement after `midy = (y1+y2)>>1;`: that gives
 *    `mov si,ax; sub si,0xa` (register-op), where `((..)>>1) - 10` does the sub
 *    in ax first then moves.  See [[global-compound-assign]].
 *  - each random coord is `random_below(span) + lo` (+ offsets added to the call
 *    result, in source order), e.g. y2 = random_below(..)+ymin+20 (two adds).
 */

extern int g_field_left;        /* 0xef42 */
extern int g_field_right;        /* 0xef3c */
extern int g_field_top;        /* 0xef40 */
extern int g_field_bottom;        /* 0xef38 */

struct tail { int x, y; };

extern "C" int  random_below(...);     /* 0x2bf9:048b */
extern void (*g_palette_set_entry)(...);     /* 0xef08 */
extern void (*g_palette_upload)(...);  /* 0xeefc */
extern "C" void memset(...);           /* 0:4d51 */
void meteor_fly(int x1, int y1, int x2, int y2, int mx, int my);              /* 3581:00d4 */

struct tail g_meteor_tail[15];          /* 0xe522: 15 positions */
int g_meteor_phase;                     /* 0xe55e */
int g_meteor_color;                     /* 0xe560 */
int *g_meteor_pixels;                   /* 0xe562: dx, dy, colour */
int g_meteor_pixel_count;               /* 0xe566 */
int g_meteor_cx;                        /* 0xe568 */
int g_meteor_cy;                        /* 0xe56a */

meteor_strike()
{
    register int midy;          /* -> si */
    int x1;                     /* -> di */
    int y1, x2, y2, midx;

    x1 = random_below(g_field_right - g_field_left) + g_field_left;
    y1 = g_field_top + 1;
    x2 = random_below(g_field_right - g_field_left) + g_field_left;
    y2 = random_below(g_field_bottom - g_field_top - 20) + g_field_top + 20;
    midx = (x1 + x2) >> 1;
    midy = (y1 + y2) >> 1;
    midy -= 10;
    g_meteor_color = 0xdc;
    (*g_palette_set_entry)(0, 0x3f, 0x3f, 0x3f);
    (*g_palette_upload)(g_meteor_color, 1);
    memset(g_meteor_tail, 0, 0x3c);
    g_meteor_phase = 0;
    meteor_fly(x1, y1, x2, y2, midx, midy);
}

union fixed {                       /* 16.16 */
    long l;
    struct { unsigned lo; int hi; } p;
};

extern int  cfg_sound;              /* 0xef46 */
extern int  g_current_weapon;       /* 0xe344 */
extern struct player { char _p[0xca]; } g_players[];    /* 0xd568 */
extern struct player *g_hit_player; /* 0xe1e4 */
extern int  g_hit_was_shield;       /* 0xe1e8 */
extern unsigned (*g_get_pixel)(...);   /* 0xeef8 */
extern int  (*g_put_pixel)(...);       /* 0xeef4 */
extern "C" long labs(...);                 /* 0:19ea */
extern "C" void sound(...);                /* 0:a281 */
extern "C" void nosound(...);              /* 0:a2b1 */
extern "C" void delay(...);                /* 0:9af6 */
extern "C" void draw_sky_pixel(...);       /* 0x32c2:1519 */
extern "C" void mark_dirt_radius(...);     /* 0x162c:0078 */
extern "C" void missile_hit(...);          /* 0x3d1e:0021 */
extern "C" void settle_after_shot(...);    /* 0x1a4a:23f8 */
extern void set_new_handler(void (*fn)());      /* 0:1c2c */
extern void out_of_memory();        /* 0x3f15:0004 */
extern "C" void walk_disc(...);            /* 0x3c70:09ca */
extern "C" void scatter_pixels(...);       /* 0x27d2:0392 */
void meteor_hit(int x, int y);
void meteor_erase_tail();

/* meteor_fly (3581:00d4): a curved path (circle arithmetic in fixed point)
 * with a 15 pixel tail and a rising tone, until it hits something. */
void meteor_fly(int x1, int y1, int x2, int y2, int mx, int my)
{
    int steps, px, py, dx, dy, len, limit, shift;
    union fixed vx, vy, wx, wy, cx, cy;
    int tone;
    register int x, y;

    px = -1;
    py = -1;
    limit = 804;
    shift = 10;
    tone = 1000;
    vx.p.hi = mx - x2;
    vx.p.lo = 0;
    vy.p.hi = my - y2;
    vy.p.lo = 0;
    wx.p.hi = mx - x1;
    wx.p.lo = 0;
    wy.p.hi = my - y1;
    wy.p.lo = 0;
    cx.l = ((long)x1 << 16) - vx.l;
    cy.l = ((long)y1 << 16) - vy.l;
    dx = (labs(vx.l) + labs(wx.l)) >> 16;
    dy = (labs(vy.l) + labs(wy.l)) >> 16;
    len = dx + dy;
    while (limit > len) {
        limit /= 2;
        shift--;
    }
    for (steps = (102944L << shift) >> 16; steps >= 0; steps--) {
        if (cfg_sound != 0) {
            sound(tone);
            tone += 150;
            if (tone > 20000)
                tone = 20000;
        }
        delay(1);
        x = (cx.l + vx.l) >> 16;
        y = (cy.l + vy.l) >> 16;
        if (x != px || y != py) {
            if ((*g_get_pixel)(x, y) < 0x69 || y <= g_field_top || y > g_field_bottom
                || x <= g_field_left || x >= g_field_right) {
                if (cfg_sound != 0)
                    nosound();
                meteor_erase_tail();
                if ((*g_get_pixel)(x, y) < 0x69)
                    meteor_hit(x, y);
                return;
            }
            (*g_put_pixel)(x, y, g_meteor_color);
            if (g_meteor_tail[g_meteor_phase].x != 0)
                draw_sky_pixel(g_meteor_tail[g_meteor_phase].x,
                               g_meteor_tail[g_meteor_phase].y);
            g_meteor_tail[g_meteor_phase].x = x;
            g_meteor_tail[g_meteor_phase].y = y;
            if (++g_meteor_phase >= 15)
                g_meteor_phase = 0;
        }
        px = x;
        py = y;
        wx.l -= vx.l >> shift;
        wy.l -= vy.l >> shift;
        vx.l += wx.l >> shift;
        vy.l += wy.l >> shift;
    }
    if (cfg_sound != 0)
        nosound();
    meteor_erase_tail();
    return;
}

/* meteor_crater_pixel (3581:0359): walk_disc callback; collects dirt pixels. */
void meteor_crater_pixel(register int x, register int y)
{
    if ((*g_get_pixel)(x, y) == 0x50) {
        if (g_meteor_pixels == 0)
            draw_sky_pixel(x, y);
        else if (g_meteor_pixel_count < 400) {
            g_meteor_pixels[g_meteor_pixel_count * 3] = x - g_meteor_cx;
            g_meteor_pixels[g_meteor_pixel_count * 3 + 1] = y - g_meteor_cy;
            g_meteor_pixels[g_meteor_pixel_count * 3 + 2] = 0x50;
            g_meteor_pixel_count++;
        } else
            draw_sky_pixel(x, y);
    }
}

/* meteor_hit (3581:03f1): like a Baby Nuke on a tank, else a small crater. */
void meteor_hit(register int x, register int y)
{
    int c;

    mark_dirt_radius(x, 10);
    c = (*g_get_pixel)(x, y);
    if (c < 0x50) {
        g_hit_player = &g_players[c / 8];
        if (c % 8 == 5)
            g_hit_was_shield = 1;
        g_current_weapon = 2;
        missile_hit(x, y);
        settle_after_shot();
        return;
    }
    set_new_handler(0);
    g_meteor_pixels = new int[1200];
    set_new_handler(out_of_memory);
    g_meteor_cx = x;
    g_meteor_cy = y;
    g_meteor_pixel_count = 0;
    walk_disc(x, y, 10, meteor_crater_pixel);
    if (g_meteor_pixels != 0) {
        scatter_pixels(x, y, g_meteor_pixels, g_meteor_pixel_count, 1);
        delete[] g_meteor_pixels;
    }
    settle_after_shot();
}

/* meteor_erase_tail (3581:04ec) */
void meteor_erase_tail()
{
    int first;

    first = g_meteor_phase;
    do {
        if (g_meteor_tail[g_meteor_phase].x != 0)
            draw_sky_pixel(g_meteor_tail[g_meteor_phase].x,
                           g_meteor_tail[g_meteor_phase].y);
        if (++g_meteor_phase >= 15)
            g_meteor_phase = 0;
    } while (g_meteor_phase != first);
}
