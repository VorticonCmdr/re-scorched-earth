/* funky.c -- the Funky Bomb (Ghidra segment 2dce).
 *
 *     BCC -c -ml -N -v funky.c         (-N on)
 *
 * Externs: g_weapons 0x11f6 (Weapon[48], stride 0x34; .spread int at +0x18);
 *          g_current_weapon 0xe344; g_hit_player 0xe1e4 (far Player*);
 *          g_hit_was_shield 0xe1e8; play_tone 4571:0007 (freq,dur);
 *          apply_shield_hit 3912:04b2 (Player*,int,int);
 *          apply_tank_hit   2a16:0fe8 (Player*,int,int);
 *          funky_explode 2dce:01b4 (same module, forward -> 1 far-call-opt byte).
 */

struct weapon {
    char fill_0[0x18];
    int spread;                 /* +0x18 */
    char fill_1a[0x34 - 0x1a];
};

struct player {
    char fill_0[0x0e];
    int x, y;                   /* +0x0e */
    char fill_12[6];
    int alive;                  /* +0x18 */
    char fill_1a[0x88];
    int field_a2;               /* +0xa2 */
    char fill_a4[2];
};

extern struct weapon g_weapons[];           /* 0x11f6 */
extern int g_current_weapon;                /* 0xe344 */
extern struct player far *g_hit_player;     /* 0xe1e4 */
extern int g_hit_was_shield;                /* 0xe1e8 */
extern int play_tone();                     /* 4571:0007 */
extern int apply_shield_hit();              /* 3912:04b2 */
extern int apply_tank_hit();                /* 2a16:0fe8 */
extern void funky_explode();                /* 2dce:01b4 */

/* funky_bomb_hit (2dce:0000): a direct hit; if a tank was struck, either a
 * shield-absorb effect (and stop) or a tank hit, then the funky explosion.
 *
 * BYTE-EXACT with -v (1 far-call-opt byte on funky_explode).  The shield branch
 * copies g_hit_player to the local `p` first (enter 6, pushes the copy).
 * Without -v BC4 puts a dead leave;retf after the mid-function return. */
void funky_bomb_hit(x, y)
int x, y;
{
    int spread;
    struct player far *p;

    spread = g_weapons[g_current_weapon].spread;
    if (g_hit_player != 0) {
        if (g_hit_was_shield) {
            play_tone(0x3e8, 0xa);
            p = g_hit_player;
            apply_shield_hit(p, 0xa, 0);
            return;
        }
        apply_tank_hit(g_hit_player, g_hit_player->field_a2, 1);
    }
    return funky_explode(x, y, spread);
}

struct vec { int x, y; };
struct rgb { int r, g, b; };
union fixed {                               /* 16.16 */
    long l;
    struct { unsigned lo; int hi; } p;
};

extern struct rgb g_funky_colors[5];        /* 0x1f62 */
extern struct vec g_funky_ends[];           /* 0xcf64: where each trail stopped */
extern int  g_funky_index;                  /* 0xcf8c */
extern int  g_funky_erasing;                /* 0xcf8e */
extern int  g_death_radius;                 /* 0x1276: a field of g_weapons */
extern int  g_field_left, g_field_right, g_field_top, g_field_bottom;
extern int  g_draw_color;                   /* 0x6e2a */
extern int  cfg_sound;                      /* 0xef46 */
extern double g_explosion_scale;            /* 0x50da */
extern unsigned (*g_get_pixel)();           /* 0xeef8 */
extern void (*g_put_pixel)();               /* 0xeef4 */
extern void (*g_palette_set_entry)();       /* 0xef08 */
extern void (*g_palette_rotate)();          /* 0xef04 */
extern double sqrt();                       /* 0:0fc8 */
extern long labs();                         /* 0:19ea */
extern double distance_squared();           /* 0x3c70:002b */
extern void draw_disc_ring();               /* 0x3c70:0590 */
extern void walk_disc();                    /* 0x3c70:09ca */
extern int  random_below();                 /* 0x2bf9:048b */
extern void mark_dirt_radius();             /* 0x162c:0078 */
extern int  next_player();                  /* 0x2a16:1606 */
extern void sound();                        /* 0:a281 */
extern void speaker_off();                  /* 0x4571:0168 */
extern void delay();                        /* 0:9af6 */
extern void set_vga_color();                /* 0x456b:0005 */
extern void set_draw_color();               /* 0x3ea1:028f */
extern void draw_sky_pixel();               /* 0x32c2:1519 */
extern void explode();                      /* 0x3d1e:015a */
void funky_bomb_trail();

/* funky_side_blast (2dce:008b): rings from the rim to the centre, then damage */
void funky_side_blast(x, y, color, r)
int x, y, color;
register int r;
{
    int c, pos;
    struct player *p;
    register int i;

    pos = 0;
    color += 6;
    for (i = 0; i < r; i++) {
        c = color - i * 6 / r;
        draw_disc_ring(x, y, i, c + 1, color + 2, c);
        if (cfg_sound != 0)
            sound(random_below(3000));
    }
    mark_dirt_radius(x, r);
    while (next_player(&pos, &p)) {
        if (p->alive != 0) {
            double dist;

            dist = sqrt(distance_squared(x, y, p->x, p->y));
            if (r > dist)
                apply_shield_hit(p, (int)((r - dist) * 100.0 / r), 1);
        }
    }
    if (cfg_sound != 0)
        speaker_off();
    return;
}

/* funky_explode (2dce:01b4): 5-10 side blasts on the ground, spread around the
 * impact (-1: anywhere) and joined to it by trails; then a Baby Nuke blast. */
void funky_explode(x, y, spread)
int x, y, spread;
{
    int n, count;
    struct vec target[10];
    int radius[10];
    register int i, j;

    count = random_below(6) + 5;
    set_vga_color(0xfe, 30, 30, 63);
    for (i = 0; i < count; i++) {
        if (spread == -1) {
            target[i].x = random_below(g_field_right - g_field_left) + g_field_left;
            target[i].y = g_field_bottom;
        } else {
            target[i].x = random_below(spread * 2) - spread + x;
            target[i].y = g_field_bottom;
            if (target[i].x < g_field_left)
                target[i].x = g_field_left;
            if (target[i].x > g_field_right)
                target[i].x = g_field_right;
            if (target[i].y < g_field_top)
                target[i].y = g_field_top;
            if (target[i].y > g_field_bottom)
                target[i].y = g_field_bottom;
        }
        g_funky_ends[i].x = g_funky_ends[i].y = 0;
    }
    g_funky_erasing = 0;
    n = 0;
    for (i = 0; i < 5; i++) {
        for (j = 0; j < 6; j++)
            (*g_palette_set_entry)(n++, g_funky_colors[i].r * j / 5,
                                   g_funky_colors[i].g * j / 5, g_funky_colors[i].b * j / 5);
        for (j = 0; j < 6; j++)
            (*g_palette_set_entry)(n++, g_funky_colors[i].r * (5 - j) / 5,
                                   g_funky_colors[i].g * (5 - j) / 5,
                                   g_funky_colors[i].b * (5 - j) / 5);
    }
    (*g_palette_rotate)(0xaa, 60);
    funky_side_blast(x, y, 0xaa, 20);
    for (i = 0; i < count; i++) {
        set_draw_color(0xfe);
        g_funky_index = i;
        funky_bomb_trail(x, y, target[i].x, target[i].y, (target[i].x + x) >> 1, g_field_top);
        radius[i] = (random_below(10) + 15) * g_explosion_scale;
        n = i % 5 * 12 + 0xaa;
        if (g_funky_ends[g_funky_index].y == 0)
            funky_side_blast(target[i].x, target[i].y, n, radius[i]);
        else
            funky_side_blast(g_funky_ends[i].x, g_funky_ends[i].y, n, radius[i]);
    }
    for (i = 0; i < 80; i++) {
        (*g_palette_rotate)(0xaa, 60);
        delay(8);
    }
    set_draw_color(0x78);
    g_funky_erasing = 1;
    for (i = 0; i < count; i++) {
        g_funky_index = i;
        funky_bomb_trail(x, y, target[i].x, target[i].y, (target[i].x + x) >> 1, g_field_top);
        (*g_palette_rotate)(0xaa, 60);
    }
    for (i = 0; i < count; i++) {
        if (g_funky_ends[i].y == 0)
            walk_disc(target[i].x, target[i].y, radius[i], draw_sky_pixel);
        else
            walk_disc(g_funky_ends[i].x, g_funky_ends[i].y, radius[i], draw_sky_pixel);
    }
    explode(x, y, g_death_radius, 1);
    return;
}

/* funky_bomb_trail (2dce:05df): the curve of meteor_fly, in the draw colour;
 * remembers where it hit something. */
void funky_bomb_trail(x1, y1, x2, y2, mx, my)
int x1, y1, x2, y2, mx, my;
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
        if (g_funky_erasing == 0 && cfg_sound != 0) {
            sound(tone);
            tone += 200;
        }
        x = (cx.l + vx.l) >> 16;
        y = (cy.l + vy.l) >> 16;
        if (x != px || y != py) {
            if ((*g_get_pixel)(x, y) < 0x69 || y <= g_field_top || y > g_field_bottom
                || x <= g_field_left || x >= g_field_right) {
                g_funky_ends[g_funky_index].x = x;
                g_funky_ends[g_funky_index].y = y;
                if (y > g_field_bottom)
                    g_funky_ends[g_funky_index].y = g_field_bottom;
                return;
            }
            if (g_funky_ends[g_funky_index].x == x && g_funky_ends[g_funky_index].y == y)
                return;
            if (g_draw_color == 0x78)
                draw_sky_pixel(x, y);
            else
                (*g_put_pixel)(x, y, g_draw_color);
        }
        px = x;
        py = y;
        wx.l -= vx.l >> shift;
        wy.l -= vy.l >> shift;
        vx.l += wx.l >> shift;
        vy.l += wy.l >> shift;
    }
}
