/* walkline.cpp -- Bresenham line walker (Ghidra segment 271b).
 *
 *     BCC -c -ml -N -v -vi walkline.cpp      (-N on; DOS name WALKLINE.C)
 *
 * Segment 271b is the tank-death effects module, reconstructed COMPLETE in
 * segment order: tank_dies (0005), death_siren (03b5), static_ball_pixel (0427),
 * static_ball_mirror (04a3), static_ball_erase_pixel (050e), death_static_ball
 * (0543), walk_line (0733), tank_fly_apart (081b), tank_crumble (0884).
 *
 * tank_dies has a switch jump table at its tail.  TLINK word-aligns the table
 * when it places the module (linked at 271b:0005), inserting ONE pad byte before
 * it; the OBJ does not carry that byte, so tank_dies shows it as 1 expected diff
 * and every later function sits 1 lower in the OBJ than its (EXE - 5) address.
 *
 * verify:
 *   python3 tools/cmpfn.py toolchain/dos/WORK/WALKLINE.OBJ WALKLINE_TEXT 271b:0005 0x3b0 0x0
 *   python3 tools/cmpfn.py toolchain/dos/WORK/WALKLINE.OBJ WALKLINE_TEXT 271b:03b5 0x72 0x3af
 *   python3 tools/cmpfn.py toolchain/dos/WORK/WALKLINE.OBJ WALKLINE_TEXT 271b:0427 0x7c 0x421
 *   python3 tools/cmpfn.py toolchain/dos/WORK/WALKLINE.OBJ WALKLINE_TEXT 271b:04a3 0x6b 0x49d
 *   python3 tools/cmpfn.py toolchain/dos/WORK/WALKLINE.OBJ WALKLINE_TEXT 271b:050e 0x35 0x508
 *   python3 tools/cmpfn.py toolchain/dos/WORK/WALKLINE.OBJ WALKLINE_TEXT 271b:0543 0x1f0 0x53d
 *   python3 tools/cmpfn.py toolchain/dos/WORK/WALKLINE.OBJ WALKLINE_TEXT 271b:0733 0xe8 0x72d
 *   python3 tools/cmpfn.py toolchain/dos/WORK/WALKLINE.OBJ WALKLINE_TEXT 271b:081b 0x69 0x815
 *   python3 tools/cmpfn.py toolchain/dos/WORK/WALKLINE.OBJ WALKLINE_TEXT 271b:0884 0x59 0x87e
 */

extern int   cfg_sound;             /* 0xef46 */
extern int   (*g_palette_read)(...);  /* 0xef00 : (first, count) */
extern "C" void  sound(...);               /* 0:a281 */
extern "C" void  delay(...);               /* 0:9af6 */
extern "C" void  speaker_off(...);             /* 4571:0168 */
extern int   g_field_left;          /* 0xef42 */
extern int   g_field_right;         /* 0xef3c */
extern int   g_field_top;           /* 0xef40 */
extern int   g_field_bottom;        /* 0xef38 */
extern int   g_walls_wrap;          /* 0x510e : 1 for Wrap-around walls */
extern int   g_ball_cx;             /* 0xce34 : static-ball centre x */
extern int   g_ball_cy;             /* 0xce36 : static-ball centre y */
extern int   g_ball_color;          /* 0xce38 : the ball's pixel colour */
extern "C" int   random_below(...);        /* 2bf9:048b */
extern int   (*g_get_pixel)(...);      /* 0xeef8 */
extern void  (*g_put_pixel)(...);      /* 0xeef4 */
extern "C" void  draw_sky_pixel(...);   /* 32c2:1519 */
extern int   (*g_palette_rotate)(...);  /* 0xef04 : (first, count) */
extern "C" void  set_player_palette(...);   /* 3014:19e5 */
extern "C" unsigned char *tank_pixel_list(...);  /* 39d4:0177 : (p, &count) -> far buf */
extern "C" void  scatter_pixels(...);  /* 27d2:0392 : (x, y, buf, count, 0) */
extern "C" void  crumble_pixels(...);       /* 27d2:004a : (x, y, buf, count) */
extern "C" void  set_draw_color(...);       /* 3ea1:028f */
extern "C" void  set_vga_color(...);   /* 456b:0005 : (color, 63, 45, 20) */
extern "C" void  offset_to_screen(...);     /* 3dcc:00a1 : (cx, cy, dx, dy, &sx, &sy) */
extern "C" void  kb_poll_scan(...);         /* 21e6:0220 */
extern "C" int   next_living_player(...);   /* 2a16:1648 : (&pos, &p) */
extern "C" double distance_squared(...);    /* 3c70:002b : (x0, y0, x1, y1) */
extern "C" void  hit_tank(...);             /* 3912:04b2 : (p, damage, hurt) */
extern "C" void  walk_disc(...);            /* 3c70:09ca : (x, y, radius, fn) */
extern "C" void  mark_dirt_radius(...);     /* 162c:0078 : (x, radius) */
extern "C" double cos(...), sin(...), sqrt(...);  /* Borland RTL */

/* tank_dies callees (all library/other-segment; relocations masked) */
extern "C" void  draw_text(...);            /* 4589:0684 */
extern "C" void  award_kill(...);           /* 3098:0263 */
extern "C" void  say_die_comment(...);      /* 1144:0315 */
extern "C" void  draw_tank(...);            /* 3912:0007 */
extern "C" void  player_damage(...);        /* 2a16:0fe8 */
extern "C" void  erase_tank(...);           /* 3912:015d */
extern "C" void  beep(...);                 /* 4571:0007 */
extern "C" void  explode(...);              /* 3d1e:015a */
extern "C" void  funky_explode(...);        /* 1dce:01b4 */
extern "C" void  dirt_charge_hit(...);      /* 15a0:0081 */
extern "C" void  death_flames(...);         /* 1d4f:0258 */
extern "C" void  death_melt(...);           /* 252c:00c9 */
extern "C" void  fuzzy_blast_death(...);    /* 3451:016f */
extern "C" int   player_shield_percent(...);/* 2a16:121f */
extern "C" void  draw_shield(...);          /* 3912:091b */
extern "C" void  death_star_burst(...);     /* 3be7:000f */
extern "C" void  settle_dirt(...);          /* 162c:0238 */
extern "C" void  erase_player_bar(...);     /* 2ef5:0742 */
extern void  (*g_fill_rect)(...);      /* 0xef14 : (col, row, ?, ?, ?) */
extern int   cfg_play_mode;          /* 0x5188 */
extern int   g_status_y;            /* 0x518e */
extern int   g_status_name_right;               /* 0xe9de */
extern int   g_status_name_x;               /* 0xe9dc */
extern int   g_color_panel;            /* 0xef28 */
extern struct player *g_current_player; /* 0x5182 */
extern int   cfg_talking_tanks;          /* 0x5118 */
extern int   g_is_cavern;      /* 0x50d8 */
struct weapon { char _p00[0x18]; int radius; char _p1a[0x1a]; };
extern struct weapon g_weapons[];       /* 0x11f6 */
extern struct player *g_dying_tank;  /* 0xdd58 (far) */
extern int   cfg_status_bar;           /* 0x5142 */
extern int   g_status_power_x;            /* 0xe9d6 */
extern int   g_status_angle_x;            /* 0xe9da */
extern int   g_status_max_power_x;            /* 0xe9ea */
extern int   g_status_battery_x;            /* 0xe9ee */

void death_siren(int color);                  /* defined below */
void death_static_ball(int x, int y);            /* defined below */
void walk_line(int x0, int y0, int x1, int y1, int (*fn)(int x, int y));                    /* defined below */
void tank_fly_apart(struct player *p);               /* defined below */

struct player {
    char _a[0x0e];
    int  x;             /* +0x0e */
    int  y;             /* +0x10 */
    char _b[0x06];
    int  field_18;      /* +0x18 */
    int  color;         /* +0x1a */
    char _d[0x06];
    int  field_22;      /* +0x22 */
    char _e[0x7c];
    int  field_a0;      /* +0xa0 */
    char _f[0x14];
    char *name;         /* +0xb6 (far: off +0xb6, seg +0xb8) */
};

/* tank_dies (271b:0005): run the death sequence for a destroyed tank -- draw its
 * name label and award the kill, then pick one of a dozen random death effects,
 * and finally redraw the scoreboard bars. */
void tank_dies(struct player *p)
{
    int tx, ty;
    int death_type;
    struct player *q;
    int pi;

    if (cfg_play_mode == 0 || cfg_play_mode == 2) {
        (*g_fill_rect)(g_status_name_x, g_status_y, g_status_name_right - 1,
                        g_status_y + 0xb, g_color_panel);
        set_draw_color(p->color);
        draw_text(g_status_name_x, g_status_y, p->name);
    }
    award_kill(g_current_player, p);
    if (cfg_talking_tanks > 1 || p->field_22 != 0)
        say_die_comment(p);
    tx = p->x;
    ty = p->y;
    p->field_18 = 0;
    q = p;
    draw_tank(q, 1, 0);
    player_damage(p, 0, 1);
    mark_dirt_radius(tx, 0x10);
    do {
        death_type = random_below(0xb);
    } while (g_is_cavern != 0 && death_type == 8);
    switch (death_type) {
    case 0:
        death_siren(p->color);
        erase_tank(p);
        beep(0x64, 0xa);
        break;
    case 1:
        death_siren(p->color);
        explode(tx, ty, g_weapons[1].radius, 1);
        erase_tank(p);
        break;
    case 2:
        death_siren(p->color);
        explode(tx, ty, g_weapons[1].radius, 0);
        delay(0x64);
        explode(tx, ty, g_weapons[2].radius, 1);
        erase_tank(p);
        break;
    case 3:
        death_siren(p->color);
        explode(tx, ty, g_weapons[1].radius, 0);
        delay(0x64);
        explode(tx, ty, g_weapons[2].radius, 0);
        delay(0x64);
        explode(tx, ty, g_weapons[3].radius, 1);
        erase_tank(p);
        break;
    case 4:
        death_siren(p->color);
        funky_explode(tx, ty, -1);
        erase_tank(p);
        break;
    case 5:
        death_siren(p->color);
        death_static_ball(tx, ty);
        erase_tank(p);
        break;
    case 6:
        g_dying_tank = p;
        dirt_charge_hit(tx, ty);
        g_dying_tank = 0;
        break;
    case 7:
        erase_tank(p);
        death_flames(p->x, p->y);
        break;
    case 8:
        death_melt(p);
        break;
    case 9:
        fuzzy_blast_death(tx, ty);
        erase_tank(p);
        break;
    case 10:
        if (player_shield_percent(p))
            draw_shield(p, 1);
        tank_fly_apart(p);
        break;
    case 11:
        death_star_burst(tx, ty);
        erase_tank(p);
        break;
    }
    settle_dirt();
    if (cfg_play_mode == 1) {
        pi = p->field_a0;
        erase_player_bar(pi * 6 + g_status_power_x, g_status_y + 1,
                         pi * 6 + g_status_power_x + 5, g_status_y + 0xa, pi);
        (*g_fill_rect)(pi * 0xb + g_status_angle_x, g_status_y,
                        (pi + 1) * 0xb + g_status_angle_x - 1, g_status_y + 0xb,
                        g_color_panel);
        if (cfg_status_bar != 0) {
            erase_player_bar(pi * 6 + g_status_max_power_x, g_status_y + 0xd,
                             pi * 6 + g_status_max_power_x + 5, g_status_y + 0x16, pi);
            erase_player_bar(pi * 6 + g_status_battery_x, g_status_y + 0xd,
                             pi * 6 + g_status_battery_x + 5, g_status_y + 0x16, pi);
        }
    }
    return;
}

/* death_siren (271b:03b5): cycle the dying tank's eight colours 40 times with a
 * rising 1000..4000 Hz tone (or a short delay when sound is off). */
void death_siren(int color)
{
    int c;
    int freq;
    int i;

    freq = 1000;
    for (i = 0; i < 40; i++) {
        freq += 200;
        if (freq > 4000)
            freq = 1000;
        c = color;
        (*g_palette_read)(c, 8);
        (*g_palette_rotate)(c, 8);
        if (cfg_sound)
            sound(freq);
        else
            delay(5);
    }
    if (cfg_sound)
        speaker_off();
    return;
}

/* static_ball_pixel (271b:0427): plot one crackle pixel (1 time in 4), following
 * wrap-around walls, clipped to the playing field. */
void static_ball_pixel(int x, int y)
{
    if (y < g_field_top || y > g_field_bottom)
        return;
    if (x < g_field_left || x > g_field_right) {
        if (g_walls_wrap == 0)
            return;
        if (x < g_field_left)
            x = g_field_right - (g_field_left - x - 1);
        else
            x = x - g_field_right + g_field_left - 1;
    }
    if (random_below(4) == 2)
        (*g_put_pixel)(x, y, g_ball_color);
    return;
}

/* static_ball_mirror (271b:04a3): walk_line callback -- plot the point in all four
 * quadrants around the ball centre. */
int static_ball_mirror(int x, int y)
{
    static_ball_pixel(g_ball_cx + x, g_ball_cy + y);
    static_ball_pixel(g_ball_cx + x, g_ball_cy - y);
    static_ball_pixel(g_ball_cx - x, g_ball_cy + y);
    static_ball_pixel(g_ball_cx - x, g_ball_cy - y);
    return 1;
}

/* static_ball_erase_pixel (271b:050e): walk-disc callback -- turn the ball's
 * colour back into sky. */
void static_ball_erase_pixel(int x, int y)
{
    if ((*g_get_pixel)(x, y) == g_ball_color)
        draw_sky_pixel(x, y);
    return;
}

/* death_static_ball (271b:0543): a crackling ball of radius 45..104 grows from
 * the dead tank in colour-250, drawing rings with static_ball_mirror, then does
 * 20 damage to every living tank inside it, and finally erases itself. */
void death_static_ball(int x, int y)
{
    int pos;
    struct player *p;
    int step;
    int radius;
    int max_radius;
    int deg;

    pos = 0;
    max_radius = random_below(60) + 45;
    deg = 0;
    g_ball_color = 250;
    set_draw_color(g_ball_color);
    set_vga_color(g_ball_color, 0x3f, 0x2d, 0x14);
    g_ball_cx = x;
    g_ball_cy = y;
    for (radius = 5; radius < max_radius; radius += 2) {
        int sx, sy;
        double angle;

        for (step = 0; step < 4; step++) {
            angle = (double)deg * 0.017453293;
            offset_to_screen(0, 0, (int)(radius * cos(angle)),
                             (int)(radius * sin(angle)), &sx, &sy);
            deg += random_below(30);
            if (deg > 90)
                deg -= 90;
            if (cfg_sound)
                sound(10000);
            walk_line(0, 0, sx, sy, static_ball_mirror);
            if (cfg_sound)
                speaker_off();
        }
        kb_poll_scan();
    }
    while (next_living_player(&pos, &p)) {
        if (p->x != x || p->y != y) {
            if (sqrt(distance_squared(x, y, p->x, p->y)) < max_radius)
                hit_tank(p, 0x14, 1);
        }
    }
    walk_disc(x, y, max_radius, static_ball_erase_pixel);
    mark_dirt_radius(x, max_radius);
    return;
}

/* walk_line(x0, y0, x1, y1, fn): step a Bresenham line from (x0,y0) to (x1,y1),
 * calling fn(x, y) at each point; stop early as soon as fn returns 0. */
void walk_line(int x0, int y0, int x1, int y1, int (*fn)(int x, int y))
{
    int x, y;               /* [bp-2], [bp-4] : current point */
    int sx, sy;             /* [bp-6], [bp-8] : diagonal step sign */
    int ax, ay;             /* [bp-0xa], [bp-0xc] : major-axis step */
    int ddiag, dstraight;   /* [bp-0xe], [bp-0x10] : error increments */
    int d;                  /* [bp-0x12] : decision variable */
    int i;                  /* [bp-0x14] : step counter */
    register int dy, dx;    /* si, di : |delta|, major in dx after the swap */

    x = x0;
    y = y0;
    dx = x1 - x0;
    dy = y1 - y0;
    if (dx < 0) {
        dx = -dx;
        sx = -1;
    } else
        sx = 1;
    if (dy < 0) {
        dy = -dy;
        sy = -1;
    } else
        sy = 1;
    if (dx < dy) {
        int t;              /* [bp-0x16] : block-scope swap temp */
        t = dx;
        dx = dy;
        dy = t;
        ax = 0;
        ay = sy;
    } else {
        ax = sx;
        ay = 0;
    }
    d = dy + dy - dx;
    dstraight = dy + dy;
    ddiag = dy + dy - dx - dx;
    for (i = 0; i <= dx; i++) {
        if ((*fn)(x, y) == 0)
            return;
        if (d < 0) {
            x += ax;
            y += ay;
            d += dstraight;
        } else {
            x += sx;
            y += sy;
            d += ddiag;
        }
    }
    return;
}

/* tank_fly_apart (271b:081b): death effect / Mass Kill -- grab the tank's pixels
 * and scatter them off the field, then free the buffer. */
void tank_fly_apart(struct player *p)
{
    int count;
    unsigned char *pixels;

    set_player_palette(p);
    pixels = tank_pixel_list(p, &count);
    scatter_pixels(p->x, p->y, pixels, count, 0);
    delete[] pixels;
    return;
}

/* tank_crumble (271b:0884): like tank_fly_apart, but the pixels trickle down into
 * a heap (unused in the shipped game). */
void tank_crumble(struct player *p)
{
    int count;
    unsigned char *pixels;

    pixels = tank_pixel_list(p, &count);
    crumble_pixels(p->x, p->y, pixels, count);
    delete[] pixels;
    return;
}
