/* plasmafx.c -- the plasma weapon blast animation + damage (Ghidra segment 3770).
 *
 *     BCC -c -ml -N -v plasmafx.c       (-N on; DOS name PLASMAFX.C)
 *
 * NOTE: segment 3770 is a SEPARATE module from src/plasma.c (segment 3869,
 * make_plasma_disc). Module functions (seg 3770, in order): plasma_fire (0009),
 * plasma_draw_pixel (02fd), plasma_flat_pixel (0385), plasma_erase_pixel (03eb),
 * plasma_explode (041d). Reconstructed: all but plasma_fire (0009).
 *
 * verify:
 *   python3 tools/cmpfn.py toolchain/dos/WORK/PLASMAFX.OBJ PLASMAFX_TEXT 3770:02fd 0x88 0x0
 *   python3 tools/cmpfn.py toolchain/dos/WORK/PLASMAFX.OBJ PLASMAFX_TEXT 3770:0385 0x66 0x88
 *   python3 tools/cmpfn.py toolchain/dos/WORK/PLASMAFX.OBJ PLASMAFX_TEXT 3770:03eb 0x32 0xee
 *   python3 tools/cmpfn.py toolchain/dos/WORK/PLASMAFX.OBJ PLASMAFX_TEXT 3770:041d 0x20e 0x120
 *
 * *** FP FUNCTION *** the damage loop uses doubles (distance_squared, sqrt,
 * __ftol) -- the int-3Dh emulator encoding; cmpfn masks the FP opcodes.
 */

struct player {
    char _a[0x0e];
    int x;                  /* +0x0e */
    int y;                  /* +0x10 */
    char _b[0xb8];          /* 0x12 .. 0xc9 : pad to the 0xca record size */
};

extern struct player g_players[];   /* 0xd568, records of 0xca bytes */
extern int   cfg_sound;             /* 0xef46 */
extern unsigned char *g_plasma_texture;  /* 0x5104 : far ptr to the blast texture bitmap (NULL -> flat) */
extern float g_plasma_damage;       /* 0x5692 : 100.0 */
extern struct player *g_current_player;  /* far ptr at 0x5182 (seg 0x5184) -- the shooter */
extern int   g_plasma_radius_max;   /* 0x12aa : radius clamp */
extern int   g_plasma_box_x0;       /* 0xe9bc */
extern int   g_plasma_box_y0;       /* 0xe9be */
extern int   g_plasma_stride;       /* 0xe51e : texture row stride */

extern unsigned (*g_get_pixel)();   /* 0xeef8 : (x, y) -> colour */
extern void  (*g_put_pixel)();      /* 0xeef4 : (x, y, colour) */
extern void  restore_sky_pixel();   /* 32c2:1519 : (x, y) -> colour back to sky */
extern void  (*g_palette_rotate)(); /* 0xef04 : (first, count) */

extern void  plasma_begin();        /* 3d1e:00ae () */
extern void  compute_arc();         /* 3dcc:00a1 (x,y,dx,dy,&outx,&outy) */
extern void  draw_disc_cb();        /* 3c70:07f6 (x,y,r,c1,c2, cb) */
extern void  erase_disc_cb();       /* 3c70:09ca (x,y,r, cb) */
extern double distance_squared();   /* 3c70:002b (x1,y1,x2,y2) -> double */
extern void  plasma_service();      /* 21e6:0220 () */
extern int   next_living_player();  /* 2a16:1648 (int *pos, struct player **out) -> int */
extern void  player_damage();       /* 3912:04b2 (struct player *p, int amount, int flag) */
extern void  palette_set();         /* 456b:0005 (index, r, g, b) */

/* RTL (Borland): called as far thunks in the EXE */
extern void  sound();               /* 0:a281 (unsigned freq) */
extern void  nosound();             /* 4571:0168 () */
extern void  delay();               /* 0:9af6 (unsigned ms) */
extern double sqrt();               /* 0:0fc8 */

/* plasma callbacks (earlier in this module), passed by address */
extern void  plasma_draw_pixel();   /* 3770:02fd */
extern void  plasma_flat_pixel();   /* 3770:0385 */
extern void  plasma_erase_pixel();  /* 3770:03eb */

/* plasma_draw_pixel (3770:02fd): draw-disc callback -- a textured blast pixel
 * (texture byte + colour base 200), skipping the shooter's own tank and any
 * dirt-coloured pixel (0x50..0x68). */
void plasma_draw_pixel(x, y)
int x, y;
{
    int color;

    color = (*g_get_pixel)(x, y);
    if (&g_players[color / 8] == g_current_player ||
        (color >= 0x50 && color <= 0x68) != 0)
        return;
    (*g_put_pixel)(x, y,
        *(g_plasma_texture + (x - g_plasma_box_x0) +
          (y - g_plasma_box_y0) * g_plasma_stride) + 0xc8);
}

/* plasma_flat_pixel (3770:0385): the same, in plain colour 200, without texture. */
void plasma_flat_pixel(x, y)
int x, y;
{
    int color;

    color = (*g_get_pixel)(x, y);
    if (&g_players[color / 8] == g_current_player ||
        (color >= 0x50 && color <= 0x68) != 0)
        return;
    (*g_put_pixel)(x, y, 0xc8);
}

/* plasma_erase_pixel (3770:03eb): erase-disc callback -- turn a plasma pixel
 * (colour 200 and up) back into sky. */
void plasma_erase_pixel(x, y)
int x, y;
{
    if ((*g_get_pixel)(x, y) >= 0xc8)
        restore_sky_pixel(x, y);
}

/* plasma_explode (3770:041d): grow a plasma ball out to `radius`, play the sound
 * and palette-fade animation, erase it, then damage every living tank in range
 * (80 + up to 100 scaled by distance, capped at 110), sparing the shooter. */
void plasma_explode(x, y, radius)
int x, y;
register int radius;        /* di = clamped radius (register param, cached at entry) */
{
    struct player *p;       /* [bp-4]/[bp-2] */
    int pos;                /* [bp-6] */
    double dist;            /* [bp-0e] */
    register int si;        /* loop */

    pos = 0;
    if (radius > g_plasma_radius_max)
        radius = g_plasma_radius_max;
    plasma_begin();
    compute_arc(x, y, -radius, -radius, &g_plasma_box_x0, &g_plasma_box_y0);

    /* phase 1: grow the disc ring by ring */
    for (si = 1; si <= radius; si++) {
        if (cfg_sound) {
            if (si % 2)
                sound(0x64);
            else
                sound(0xc8);
        }
        if (g_plasma_texture)
            draw_disc_cb(x, y, si, 0xc8, 0xef, plasma_draw_pixel);
        else
            draw_disc_cb(x, y, si, 0xc8, 0xef, plasma_flat_pixel);
        (*g_palette_rotate)(0xc8, 0x28);
        plasma_service();
    }

    /* phase 2: hold and crackle */
    for (si = 1; si < 0x82; si++) {
        if (cfg_sound) {
            if (si % 10 == 5)
                sound(0x64);
            if (si % 10 == 0)
                sound(0xc8);
        }
        (*g_palette_rotate)(0xc8, 0x28);
        delay(5);
        plasma_service();
    }

    /* phase 3: fade the palette to blue */
    if (cfg_sound)
        nosound();
    for (si = 0xc8; si < 0xf2; si++) {
        palette_set(si, 9, 9, 0x1f);
        delay(0xa);
    }

    /* phase 4: erase the ball */
    erase_disc_cb(x, y, radius, plasma_erase_pixel);

    /* phase 5: damage every living tank within the radius, except the shooter */
    while (next_living_player(&pos, &p)) {
        if (p == g_current_player)
            continue;
        dist = sqrt(distance_squared(x, y, p->x, p->y));
        if ((double)radius > dist) {
            int damage;         /* [bp-0x12] : below the fn-level FP conv scratch */
            damage = (int)((radius - dist) * g_plasma_damage / radius);
            damage += 80;
            if (damage > 100)
                damage = 110;
            player_damage(p, damage, 1);
        }
    }
    return;
}
