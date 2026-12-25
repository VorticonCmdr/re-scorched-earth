/* riotfire.c -- Riot Charge / Riot Blast fire routine (Ghidra segment 3f76).
 *
 *     BCC -c -ml -N -v riotfire.c      (-N ON: stack-check prologue present)
 *
 * riot_charge_fire (3f76:000d, len 0x104, myoff 0):
 *   Clears a wedge of dirt around the turret.  Looks up the weapon's riot kind
 *   (0 = Charge, 1 = Blast) to get the scaled ring count and the half-angle,
 *   flashes DAC entry 0xfe, then draws the wedge outward (ring by ring, rising
 *   beep) and clears it inward (falling beep), and finally marks the dirt
 *   columns that changed.
 *
 * Verify:
 *   python3 tools/cmpfn.py toolchain/dos/WORK/RIOTFIRE.OBJ RIOTFIRE_TEXT 3f76:000d 0x104 0x0
 */

struct weapon {
    char _pad0[0x18];
    int  blast_kind;        /* +0x18: 0 Riot Charge, 1 Riot Blast */
    char _pad1[0x1a];       /* -> stride 0x34 */
};
struct player { char _pad0[0xe]; int x; /* +0x0e */ };

extern struct weapon g_weapons[];           /* 0x11f6, stride 0x34 */
extern int           g_current_weapon;      /* 0xe344 */
extern int           g_riot_radius[2];      /* 0x60f8 */
extern int           g_riot_half_angle[2];  /* 0x60fc */
extern double        g_explosion_scale;     /* 0x50da */
extern int           g_riot_min_col;        /* 0xec50 */
extern int           g_riot_max_col;        /* 0xec52 */
extern struct player far *g_current_player;  /* 0x5182 */

extern int  current_aim_angle();    /* 0x3912:0ad4 */
extern void riot_arc();             /* 0x3f76:01c1 (forward intra-module) */
extern void set_vga_color();        /* 0x456b:0005 */
extern void beep();                 /* 0x4571:0007 */
extern void mark_dirt_radius();     /* 0x162c:0078 */
extern void mark_dirt_columns();    /* 0x162c:0104 */

riot_charge_fire(x, y)
int x, y;
{
    register int a2;        /* di: angle2 (barrel + half-angle) */
    register int i;         /* si: ring index */
    int angle1;             /* [bp-2]: barrel - half-angle */
    int nrings;             /* [bp-4]: scaled radius (ring count) */
    int halfang;            /* [bp-6] */
    /* [bp-8] is the compiler's fild temp for radius * g_explosion_scale */

    nrings = (int)(g_riot_radius[g_weapons[g_current_weapon].blast_kind]
                   * g_explosion_scale);
    halfang = g_riot_half_angle[g_weapons[g_current_weapon].blast_kind];

    g_riot_min_col = 0x3e8;
    g_riot_max_col = 0;

    a2 = current_aim_angle();
    angle1 = a2 - halfang;
    a2 += halfang;

    set_vga_color(0xfe, 0x28, 0xf, 0xf);

    for (i = 1; i < nrings; i++) {
        riot_arc(x, y, angle1, a2, i, 1);
        beep(i * 1000, 0xa);
    }
    for (i = 1; i < nrings; i++) {
        riot_arc(x, y, angle1, a2, i, 0);
        beep((0xa - i) * 1000, 0xa);
    }

    mark_dirt_radius(g_current_player->x, 0x10);
    mark_dirt_columns(g_riot_min_col, g_riot_max_col);
}

extern int  g_field_left;           /* 0xef42 */
extern int  g_field_right;          /* 0xef3c */
extern int  g_field_top;            /* 0xef40 */
extern int  g_field_bottom;         /* 0xef38 */
extern int  g_walls_wrap;           /* 0x510e */
extern int  g_riot_match;           /* 0xec4c: only pixels of this colour, -1 all */
extern int  g_riot_color;           /* 0xec4e: 0x78 restores the sky */
extern int  (*g_get_pixel)();       /* 0xeef8 */
extern int  (*g_put_pixel)();       /* 0xeef4 */
extern void draw_sky_pixel();       /* 0x32c2:1519 */
extern void offset_to_screen();     /* 0x3dcc:00a1 */
extern void walk_line();            /* 0x171b:0733 */
extern double cos();                /* 0:13d1 */
extern double sin();                /* 0:1204 */

/* riot_arc_pixel (3f76:0111): walk_line callback; draws or clears one pixel of
 * an arc and notes the range of changed columns. */
riot_arc_pixel(x, y)
register int x, y;
{
    if (y < g_field_top || y > g_field_bottom)
        return 1;
    if (x < g_field_left || x > g_field_right) {
        if (g_walls_wrap == 0)
            return 1;
        if (x < g_field_left)
            x = g_field_right - (g_field_left - x - 1);
        else
            x = x - g_field_right + g_field_left - 1;
    }
    if (g_riot_match == -1 || (*g_get_pixel)(x, y) == g_riot_match) {
        if (g_riot_color == 0x78)
            draw_sky_pixel(x, y);
        else
            (*g_put_pixel)(x, y, g_riot_color);
        if (x < g_riot_min_col)
            g_riot_min_col = x;
        if (x > g_riot_max_col)
            g_riot_max_col = x;
    }
    return 1;
}

/* riot_arc (3f76:01c1): one arc, as straight pieces. */
void riot_arc(x, y, angle1, angle2, radius, draw)
register int x;
int y, angle1, angle2;
register int radius;
int draw;
{
    double a, end;
    int px, py, qx, qy;

    a = angle1 * 0.017453293;
    end = angle2 * 0.017453293;
    offset_to_screen(x, y, (int)(cos(a) * radius), (int)(sin(a) * -radius),
                     (int far *)&px, (int far *)&py);
    if (draw != 0) {
        g_riot_match = -1;
        g_riot_color = 0xfe;
    } else {
        g_riot_match = 0xfe;
        g_riot_color = 0x78;
    }
    while (a < end) {
        offset_to_screen(x, y, (int)(cos(a) * radius), (int)(sin(a) * -radius),
                         (int far *)&qx, (int far *)&qy);
        walk_line(px, py, qx, qy, riot_arc_pixel);
        px = qx;
        py = qy;
        a += 0.3;
    }
    offset_to_screen(x, y, (int)(cos(end) * radius), (int)(sin(end) * -radius),
                     (int far *)&qx, (int far *)&qy);
    walk_line(px, py, qx, qy, riot_arc_pixel);
    return;
}

/* riot_bomb_hit (3f76:03bd): clears a disc of dirt, no damage. */
void riot_bomb_hit(x, y)
register int x;
int y;
{
    int radius;
    register int i;

    radius = g_weapons[g_current_weapon].blast_kind;
    g_riot_min_col = 1000;
    g_riot_max_col = 0;
    set_vga_color(0xfe, 0x28, 0xf, 0xf);
    for (i = 1; i < radius; i++) {
        riot_arc(x, y, 0, 360, i, 1);
        beep(i * 1000, 10);
    }
    for (i = 1; i < radius; i++) {
        riot_arc(x, y, 0, 360, i, 0);
        beep((10 - i) * 1000, 10);
    }
    mark_dirt_columns(g_riot_min_col, g_riot_max_col);
    return;
}
