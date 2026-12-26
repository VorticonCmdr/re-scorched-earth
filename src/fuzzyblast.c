/* fuzzyblast.c -- draw a fuzzy (dithered grey) explosion disc (segment 4451).
 *
 *     BCC -c -ml -N -v fuzzyblast.c    (-N ON)
 *
 * fuzzy_blast_disc (4451:000f): optional sound, then draw concentric rings
 * colouring 0xdc down toward 0xc9 as the radius grows, update the blast
 * bounding box, and settle the dirt columns.
 */

extern void draw_disc_ring();            /* 0x3c70:0590 (x,y,r,c_in,0xf0,c_out) */
extern int  random_below();         /* 0x2bf9:048b */
extern void sound();           /* 0:a281 */
extern void offset_to_screen();          /* 0x3dcc:00a1 */
extern void mark_dirt_radius();  /* 0x162c:0078 */

extern void draw_sky_pixel();       /* 0x32c2:1519 (x,y) */
extern void (*g_palette_set_entry)();  /* 0xef08 (index,r,g,b) far fn ptr */
extern void (*g_palette_upload)();     /* 0xeefc (first,count) far fn ptr */
extern void nosound();            /* 0:a2b1 */
extern void dissolve_all();       /* 0x165a:0027 (w,h,far fn) */
/* offset_to_screen declared above */
extern double cos();                /* 0:13d1 */
extern double sin();                /* 0:1204 */
extern double g_fuzzy_deg2rad;            /* 0x6274 */
extern int g_field_top;             /* 0xef40 */
extern int g_field_bottom;          /* 0xef38 */
extern int cfg_sound;               /* 0xef46 */
extern void fuzzy_blast_erase();

struct player {
    char _pad0[0x0e];
    int  x;                         /* +0x0e */
    int  y;                         /* +0x10 */
    char _pad12[0x18 - 0x12];
    int  alive;                     /* +0x18 */
    char _pad1a[0xca - 0x1a];
};
extern struct player g_players[];   /* 0xd568 : records of 0xca bytes */
extern int cfg_maxplayers;          /* 0x50d4 */
extern int g_current_weapon;        /* 0xe344 */
extern float g_falloff;             /* 0x627c (dword) */
extern double distance_squared();      /* 0x3c70:002b (x,y,px,py)->double */
extern double sqrt();               /* 0:0fc8 */
extern void hit_tank();        /* 0x3912:04b2 (far *p, dmg, flag) */

extern int cfg_sound;      /* 0xef46 */
extern int g_blast_xmin;    /* 0xecc0 */
extern int g_blast_ymin;    /* 0xecc2 */
extern int g_blast_xmax;    /* 0xecc4 */
extern int g_blast_ymax;    /* 0xecc6 */
extern int g_field_left;    /* 0xef42 */
extern int g_field_right;   /* 0xef3c */
extern int g_walls_wrap;     /* 0x510e */
extern int (*g_get_pixel)();/* 0xeef8 (x,y)->colour */

fuzzy_blast_disc(x, y, r)
int x, y, r;
{
    int color;              /* [bp-2] */
    int bx;                 /* [bp-4] */
    int by;                 /* [bp-6] */
    int i;                  /* di */

    if (cfg_sound)
        sound(random_below(0x32));
    for (i = 1; i <= r; i++) {
        color = 0xdc - i * 0x14 / r;
        draw_disc_ring(x, y, i, color + 1, 0xf0, color);
    }
    offset_to_screen(x, y, r, r, &bx, &by);
    if (bx > g_blast_xmax)
        g_blast_xmax = bx;
    if (by > g_blast_ymax)
        g_blast_ymax = by;
    offset_to_screen(x, y, -r, -r, &bx, &by);
    if (bx < g_blast_xmin)
        g_blast_xmin = bx;
    if (by < g_blast_ymin)
        g_blast_ymin = by;
    mark_dirt_radius(x, r);
}

/* fuzzy_blast_erase (4451:00f5): erase one fuzzy pixel at (blast origin + x, y),
 * wrapping the x coordinate across the field edges when wrap mode is on. */
void fuzzy_blast_erase(x, y)
int x, y;
{
    int c;                  /* [bp-2] */
    int sx;                 /* si */
    int sy;                 /* di */

    sx = g_blast_xmin + x;
    sy = g_blast_ymin + y;
    if (sx < g_field_left || sx > g_field_right) {
        if (g_walls_wrap == 0)
            return;
        if (sx < g_field_left)
            sx = g_field_right - (g_field_left - sx - 1);
        else
            sx = sx - g_field_right + g_field_left - 1;
    }
    c = (*g_get_pixel)(sx, sy);
    if (c >= 0xaa)
        draw_sky_pixel(sx, sy);
}

/* fuzzy_blast_death (4451:016f): the big death cloud.  Set the grey ramp
 * palette, draw the core disc, then scatter smaller discs around it at random
 * polar offsets, expand and clamp the blast box, and sweep it erasing. */
void fuzzy_blast_death(x, y)
int x, y;
{
    int j;              /* [bp-2] */
    int ex;             /* [bp-4] */
    int ey;             /* [bp-6] */
    int dx;             /* [bp-8] */
    int dy;             /* [bp-0xa] */
    double radius;      /* [bp-0x12] */
    double angle;       /* [bp-0x1a] */
    int i;              /* si */

    g_blast_xmin = g_blast_xmax = x;
    g_blast_ymin = g_blast_ymax = y;
    for (i = 0; i < 0x14; i++)
        (*g_palette_set_entry)(i, i * 0x3f / 0x13, i * 0x3f / 0x13, i * 0x3f / 0x13);
    for (i = 0; i < 0x14; i++)
        (*g_palette_set_entry)(i + 0x14, (0x13 - i) * 0x3f / 0x13,
                            (0x13 - i) * 0x3f / 0x13, (0x13 - i) * 0x3f / 0x13);
    (*g_palette_upload)(0xc8, 0x28);
    fuzzy_blast_disc(x, y, 0x1e);
    for (i = 0x14; i > 5; i--) {
        for (j = 0; j < 4; j++) {
            radius = (double)random_below(0x14 - i + 0x14);
            angle = (double)random_below(0x168) * g_fuzzy_deg2rad;
            dx = (int)(cos(angle) * radius);
            dy = (int)(sin(angle) * radius);
            offset_to_screen(x, y, dx, dy, &ex, &ey);
            fuzzy_blast_disc(ex, ey, i);
        }
    }
    if (cfg_sound != 0)
        nosound();
    g_blast_xmin--;
    g_blast_xmax++;
    g_blast_ymin--;
    g_blast_ymax++;
    if (g_blast_ymin < g_field_top)
        g_blast_ymin = g_field_top;
    if (g_blast_ymax > g_field_bottom)
        g_blast_ymax = g_field_bottom;
    if (g_blast_ymax < g_field_top)
        g_blast_ymax = g_field_top;
    if (g_blast_ymin > g_field_bottom)
        g_blast_ymin = g_field_bottom;
    dissolve_all(g_blast_xmax - g_blast_xmin + 1, g_blast_ymax - g_blast_ymin + 1,
                   fuzzy_blast_erase);
}

/* fuzzy_blast_damage (4451:0365): like fuzzy_blast_death but sized by r and it
 * also damages every living tank within r of the centre (linear falloff). */
void fuzzy_blast_damage(x, y, r)
int x, y, r;
{
    int j;              /* [bp-2] */
    int ex;             /* [bp-4] */
    int ey;             /* [bp-6] */
    int dx;             /* [bp-8] */
    int dy;             /* [bp-0xa] */
    double radius;      /* [bp-0x12] */
    double angle;       /* [bp-0x1a] */
    int i;              /* si */

    g_blast_xmin = g_blast_xmax = x;
    g_blast_ymin = g_blast_ymax = y;
    for (i = 0; i < 0x14; i++)
        (*g_palette_set_entry)(i, i * 0x3f / 0x13, i * 0x3f / 0x13, i * 0x3f / 0x13);
    for (i = 0; i < 0x14; i++)
        (*g_palette_set_entry)(i + 0x14, (0x13 - i) * 0x3f / 0x13,
                            (0x13 - i) * 0x3f / 0x13, (0x13 - i) * 0x3f / 0x13);
    (*g_palette_upload)(0xc8, 0x28);
    fuzzy_blast_disc(x, y, r);
    for (i = r; i > 3; i--) {
        for (j = 0; j < 4; j++) {
            radius = (double)random_below(2 * r - i);
            angle = (double)random_below(0x168) * g_fuzzy_deg2rad;
            dx = (int)(cos(angle) * radius);
            dy = (int)(sin(angle) * radius);
            offset_to_screen(x, y, dx, dy, &ex, &ey);
            fuzzy_blast_disc(ex, ey, i);
        }
    }
    for (i = 0; i < cfg_maxplayers; i++) {
        if (g_players[i].alive != 0) {
            double dist;
            int dmg;
            dist = sqrt(distance_squared(x, y, g_players[i].x, g_players[i].y));
            if ((double)r > dist) {
                dmg = (int)((r - dist) * g_falloff / r);
                dmg = (g_current_weapon + 1) * dmg;
                if (dmg > 0x64)
                    dmg = 0x6e;
                hit_tank(&g_players[i], dmg, 1);
            }
        }
    }
    if (cfg_sound != 0)
        nosound();
    g_blast_xmin--;
    g_blast_xmax++;
    g_blast_ymin--;
    g_blast_ymax++;
    if (g_blast_ymin < g_field_top)
        g_blast_ymin = g_field_top;
    if (g_blast_ymax > g_field_bottom)
        g_blast_ymax = g_field_bottom;
    if (g_blast_ymax < g_field_top)
        g_blast_ymax = g_field_top;
    if (g_blast_ymin > g_field_bottom)
        g_blast_ymin = g_field_bottom;
    dissolve_all(g_blast_xmax - g_blast_xmin + 1, g_blast_ymax - g_blast_ymin + 1,
                   fuzzy_blast_erase);
}
