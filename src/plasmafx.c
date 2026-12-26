/* plasmafx.c -- the plasma weapon blast animation + damage (Ghidra segment 3770).
 *
 *     BCC -c -ml -N -v plasmafx.c       (-N on; DOS name PLASMAFX.C)
 *
 * NOTE: segment 3770 is a SEPARATE module from src/plasma.c (segment 3869,
 * make_plasma_disc). Module functions (seg 3770, in order): plasma_fire (0009),
 * plasma_draw_pixel (02fd), plasma_flat_pixel (0385), plasma_erase_pixel (03eb),
 * plasma_explode (041d). ALL reconstructed (module complete).
 *
 * verify (obj_off = EXE offset - 0x009; plasma_fire's 0x2f4 span includes its
 * trailing switch value+jump tables; its 2 diffs are the far-call-opt nops on the
 * two forward calls to plasma_explode):
 *   python3 tools/cmpfn.py toolchain/dos/WORK/PLASMAFX.OBJ PLASMAFX_TEXT 3770:0009 0x2f4 0x0
 *   python3 tools/cmpfn.py toolchain/dos/WORK/PLASMAFX.OBJ PLASMAFX_TEXT 3770:02fd 0x88 0x2f4
 *   python3 tools/cmpfn.py toolchain/dos/WORK/PLASMAFX.OBJ PLASMAFX_TEXT 3770:0385 0x66 0x37c
 *   python3 tools/cmpfn.py toolchain/dos/WORK/PLASMAFX.OBJ PLASMAFX_TEXT 3770:03eb 0x32 0x3e2
 *   python3 tools/cmpfn.py toolchain/dos/WORK/PLASMAFX.OBJ PLASMAFX_TEXT 3770:041d 0x20e 0x414
 *
 * *** FP FUNCTION *** the damage loop uses doubles (distance_squared, sqrt,
 * __ftol) -- the int-3Dh emulator encoding; cmpfn masks the FP opcodes.
 */

struct player {
    char _a[0x0e];
    int x;                  /* +0x0e */
    int y;                  /* +0x10 */
    char _b[0xb2 - 0x12];   /* 0x12 .. 0xb1 */
    int *inventory;         /* +0xb2 : far ptr to the owned-weapon count array */
    char _c[0xca - 0xb6];   /* 0xb6 .. 0xc9 : pad to the 0xca record size */
};

extern struct player g_players[];   /* 0xd568, records of 0xca bytes */
extern int   cfg_sound;             /* 0xef46 */
extern unsigned char *g_blast_texture;  /* 0x5104 : far ptr to the blast texture bitmap (NULL -> flat) */
extern float g_plasma_damage;       /* 0x5692 : 100.0 */
extern struct player *g_current_player;  /* far ptr at 0x5182 (seg 0x5184) -- the shooter */
struct weapon { char _p00[0x18]; int radius; char _p1a[0x1a]; };
extern struct weapon g_weapons[];       /* 0x11f6 */
extern int   g_plasma_box_x0;       /* 0xe9bc */
extern int   g_plasma_box_y0;       /* 0xe9be */
extern int   g_blast_texture_width;       /* 0xe51e : texture row stride */

extern unsigned (*g_get_pixel)();   /* 0xeef8 : (x, y) -> colour */
extern void  (*g_put_pixel)();      /* 0xeef4 : (x, y, colour) */
extern void  draw_sky_pixel();   /* 32c2:1519 : (x, y) -> colour back to sky */
extern void  (*g_palette_rotate)(); /* 0xef04 : (first, count) */

extern void  set_explosion_palette();        /* 3d1e:00ae () */
extern void  offset_to_screen();         /* 3dcc:00a1 (x,y,dx,dy,&outx,&outy) */
extern void  walk_disc_ring();        /* 3c70:07f6 (x,y,r,c1,c2, cb) */
extern void  walk_disc();       /* 3c70:09ca (x,y,r, cb) */
extern double distance_squared();   /* 3c70:002b (x1,y1,x2,y2) -> double */
extern int   next_living_player();  /* 2a16:1648 (int *pos, struct player **out) -> int */
extern void  hit_tank();       /* 3912:04b2 (struct player *p, int amount, int flag) */
extern void  set_vga_color();         /* 456b:0005 (index, r, g, b) */

/* RTL (Borland): called as far thunks in the EXE */
extern void  sound();               /* 0:a281 (unsigned freq) */
extern void  speaker_off();             /* 4571:0168 () */
extern void  delay();               /* 0:9af6 (unsigned ms) */
extern double sqrt();               /* 0:0fc8 */

/* plasma callbacks (earlier in this module), passed by address */
extern void  plasma_draw_pixel();   /* 3770:02fd */
extern void  plasma_flat_pixel();   /* 3770:0385 */
extern void  plasma_erase_pixel();  /* 3770:03eb */

void plasma_explode();              /* 3770:041d, defined below */

/* the battery-count dialog's toolkit + globals (all external = masked calls) */
extern void far *save_screen_area(int a, int b, int c, int d);   /* 3ed0:000d */
extern void  restore_screen_area(void far *w);                     /* 3ed0:01f4 */
extern void  draw_raised_box(int a, int b, int c, int d, int color); /* 3dab:000b */
extern void  set_draw_color(int color);                      /* 3ea1:028f */
extern void  draw_text(int x, int y, char far *s);           /* 4589:0684 */
extern void  (*g_hline)(int a, int b, int c, int color); /* 0xef0c */
extern void  (*g_vline)(int a, int b, int c, int color); /* 0xef10 */
extern void  (*g_fill_rect)(int a, int b, int c, int d, int color); /* 0xef14 */
extern int   kb_poll_scan();            /* 21e6:0220 -> event code */
extern int   pointer_get(int far *a, int far *b); /* 44e7:0533 */
extern void  pointer_update();          /* 44e7:0213 */
extern void  pointer_show();      /* 44e7:0147 */
extern void  pointer_hide();     /* 44e7:01c5 */

extern int   g_item_battery;         /* 0xd556 : plasma weapon's inventory index */
extern int   g_draw_color;           /* 0x6e2a */
extern int   g_color_panel;          /* 0xef28 : 0x97 */
extern int   g_color_disabled;       /* 0xef24 : 0x99 */
extern int   g_color_text;           /* 0xef22 : 0x98 */
extern char far *g_msg_batteries_to_discharge;         /* 0x236c/0x236e : "Plasma" title */
extern char far *g_msg_engage;         /* 0x2370/0x2372 : "Fire" label */

/* plasma_fire (3770:0009): ask how many batteries (0..10) to spend, then detonate.
 * With no batteries it just fires a minimum-radius blast.  The dialog is a toolkit
 * event loop; the selected count scales the radius from min to max. */
void plasma_fire(x, y)
int x, y;
{
    void far *win;          /* bp-2/bp-4 */
    int v6;                 /* bp-6  */
    int v8;                 /* bp-8  */
    int ev;                 /* bp-0xa */
    int count;              /* bp-0xc */
    int y1;                 /* bp-0xe */
    int y0;                 /* bp-0x10 */
    register int nsel;      /* si : chosen battery count */
    register int k;         /* di : loop counter */

    if (g_current_player->inventory[g_item_battery] == 0) {
        plasma_explode(x, y, g_weapons[1].radius);
        return;
    }
    win = save_screen_area(0x64, 0x64, 0xf0, 0xa5);
    draw_raised_box(0x64, 0x64, 0x8c, 0x41, g_color_panel);
    set_draw_color(g_color_text);
    draw_text(0x6a, 0x69, g_msg_batteries_to_discharge);
    count = g_current_player->inventory[g_item_battery];
    if (count > 0xa)
        count = 0xa;
    for (nsel = 0; nsel < count; nsel++) {
        y1 = nsel * 0xa + 0x73;
        y0 = nsel * 0xa + 0x69;
        (*g_hline)(y0, y1, 0x76, g_draw_color);
        (*g_vline)(y0, 0x76, 0x80, g_draw_color);
        (*g_hline)(y0, y1, 0x80, g_draw_color);
        (*g_vline)(y1, 0x76, 0x80, g_draw_color);
    }
    draw_raised_box(0x7d, 0x87, 0x32, 0x14, g_color_panel);
    set_draw_color(g_color_text);
    draw_text(0x83, 0x8c, g_msg_engage);
    while (kb_poll_scan() != 0x80)
        ;
    while (pointer_get((int far *) 0, (int far *) 0) != 0)
        ;
    pointer_show();
    nsel = 0;
    for (;;) {
        pointer_update();
        ev = kb_poll_scan();
        if (ev == 0x80) {
            if (pointer_get(&v6, &v8) != 0) {
                if (v6 > 0x69 && count * 0xa + 0x69 > v6 && v8 > 0x76 && v8 < 0x80)
                    ev = (v6 - 0x69) / 0xa + 2;
                if (v6 > 0x7d && v6 < 0xaf && v8 > 0x87 && v8 < 0x9b)
                    ev = 0x1c;
            }
        }
        switch (ev) {
        case 0x1c:
        case 0x39:
            g_current_player->inventory[g_item_battery] -= nsel;
            pointer_hide();
            restore_screen_area(win);
            plasma_explode(g_current_player->x, g_current_player->y,
                (g_weapons[3].radius - g_weapons[1].radius) * nsel / 0xa
                    + g_weapons[1].radius);
            return;
        case 2: case 3: case 4: case 5: case 6:
        case 7: case 8: case 9: case 10: case 11:
            k = ev - 1;
            if (k > count)
                k = count;
            if (k != nsel) {
                nsel = k;
                pointer_hide();
                for (k = 0; k < count; k++) {
                    int color;
                    color = (k < nsel) ? g_color_disabled : g_color_panel;
                    (*g_fill_rect)(k * 0xa + 0x6a, 0x77, k * 0xa + 0x72, 0x7f, color);
                }
                pointer_show();
            }
            break;
        }
    }
}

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
        *(g_blast_texture + (x - g_plasma_box_x0) +
          (y - g_plasma_box_y0) * g_blast_texture_width) + 0xc8);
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
        draw_sky_pixel(x, y);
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
    if (radius > g_weapons[3].radius)
        radius = g_weapons[3].radius;
    set_explosion_palette();
    offset_to_screen(x, y, -radius, -radius, &g_plasma_box_x0, &g_plasma_box_y0);

    /* phase 1: grow the disc ring by ring */
    for (si = 1; si <= radius; si++) {
        if (cfg_sound) {
            if (si % 2)
                sound(0x64);
            else
                sound(0xc8);
        }
        if (g_blast_texture)
            walk_disc_ring(x, y, si, 0xc8, 0xef, plasma_draw_pixel);
        else
            walk_disc_ring(x, y, si, 0xc8, 0xef, plasma_flat_pixel);
        (*g_palette_rotate)(0xc8, 0x28);
        kb_poll_scan();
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
        kb_poll_scan();
    }

    /* phase 3: fade the palette to blue */
    if (cfg_sound)
        speaker_off();
    for (si = 0xc8; si < 0xf2; si++) {
        set_vga_color(si, 9, 9, 0x1f);
        delay(0xa);
    }

    /* phase 4: erase the ball */
    walk_disc(x, y, radius, plasma_erase_pixel);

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
            hit_tank(p, damage, 1);
        }
    }
    return;
}
