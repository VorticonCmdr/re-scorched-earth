/* tracer.c -- the Tracer weapon (Ghidra segment 4d1e).
 *
 *     BCC -c -ml -N -v tracer.c        (-N on)
 */

extern int play_tone(int freq, int ms);   /* 0x4571:0007 */

struct weapon {
    char fill_0[0x18];
    int spread;                 /* +0x18 */
    char fill_1a[0x34 - 0x1a];
};
struct player {
    char _pad0[0x0e];
    int x;                      /* +0x0e */
    int y;                      /* +0x10 */
    char _pad12[0x18 - 0x12];
    int alive;                  /* +0x18 */
    char _pad1a[0xa2 - 0x1a];
    int field_a2;               /* +0xa2 */
    char _pada4[0xca - 0xa4];
};
extern struct weapon g_weapons[];           /* 0x11f6 */
extern struct player g_players[];           /* 0xd568, stride 0xca */
extern int g_current_weapon;                /* 0xe344 */
extern int cfg_maxplayers;                  /* 0x50d4 */
extern int cfg_sound;                       /* 0xef46 */
extern int g_nuke_min;                      /* 0x1276 */
extern float g_blast_damage;                /* 0x683c (dword) */
extern struct player far *g_hit_player;     /* 0xe1e4 */
extern int g_hit_was_shield;                /* 0xe1e8 */
extern int apply_shield_hit();              /* 3912:04b2 */
extern int apply_tank_hit();                /* 2a16:0fe8 */
extern double blast_dist_sq();              /* 3c70:002b */
extern double sqrt();                       /* 0:0fc8 */
extern void begin_draw();                   /* 21e6:0220 */
extern void snd_tone();                     /* 0:0a281 */
extern void snd_stop();                     /* 4571:0168 */
extern void frame_delay();                  /* 0:09af6 */
extern void draw_ring();                    /* 3c70:0590 */
extern void fill_blast();                   /* 3c70:09ca */
extern void blast_post();                   /* 162c:0078 */
extern void blast_shockwave();              /* 162c:0238 */
extern void (*g_palette_rotate)();          /* 0xef04 */
extern void draw_nuke_blast();              /* 4d1e:03e3, defined below */
extern void nuke_texture_setup();           /* 3dcc:00a1 */
extern void draw_ring_tex();                /* 3c70:07f6 */

extern void (*g_palette_set_entry)();       /* 0xef08 */
extern void (*g_palette_upload)();          /* 0xeefc */
extern int (*g_get_pixel)();                /* 0xeef8 */
extern void (*g_put_pixel)();               /* 0xeef4 */
extern void draw_sky_pixel();               /* 0x32c2:1519 */
extern int g_blast_lo;                      /* 0xee8c */
extern int g_blast_hi;                      /* 0xee8e */
extern unsigned char far *g_blast_texture;  /* 0x5104 */
extern int g_tex_ox;                        /* 0xee90 */
extern int g_tex_oy;                        /* 0xee92 */
extern int g_tex_stride;                    /* 0xe51e */
extern void explode();                      /* 4d1e:015a, defined below */

/* tracer_hit (4d1e:0002): the Tracer's hit effect is only a sound. */
tracer_hit(x, y)
int x, y;
{
    return play_tone(0xc8, 0x1e);
}

/* missile_hit (4d1e:0021): a direct missile hit -- damage the struck tank
 * (shield-absorb or tank hit), then the explosion.  Mirrors funky_bomb_hit,
 * but ends with a bare explode() call (dead leave;retf tail under -v). */
void missile_hit(x, y)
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
    return explode(x, y, spread, 0);
}

/* set_explosion_palette (4d1e:00ae): a red->black ramp in palette slots
 * 0xc8..0xef. */
void set_explosion_palette()
{
    int i;

    for (i = 0; i < 0x14; i++)
        (*g_palette_set_entry)(i, i * 0x3f / 0x13, 0, 0);
    for (i = 0; i < 0x14; i++)
        (*g_palette_set_entry)(i + 0x14, (0x13 - i) * 0x3f / 0x13, 0, 0);
    return (*g_palette_upload)(0xc8, 0x28);
}

/* blast_erase_pixel (4d1e:0118): if the pixel is in the explosion palette
 * range, paint it sky. */
void blast_erase_pixel(x, y)
int x, y;
{
    int c;

    c = (*g_get_pixel)(x, y);
    if (g_blast_lo <= c && c <= g_blast_hi)
        draw_sky_pixel(x, y);
}

/* explode (4d1e:015a): the generic explosion -- expanding colour rings, a
 * flash/shrink phase for big blasts, the sky-fill erase, then linear-falloff
 * damage to every tank in range.  size >= g_nuke_min with a texture loaded
 * takes the nuke path instead. */
void explode(x, y, size, flag)
int x, y, size, flag;
{
    int color;
    int step;
    int i;

    begin_draw();
    if (cfg_sound != 0)
        snd_tone(0x64);
    set_explosion_palette();
    if (size >= g_nuke_min && g_blast_texture != 0) {
        draw_nuke_blast(x, y, size);
    } else {
        if (size < 0x28)
            step = 1;
        else
            step = 2;
        for (i = 1; i <= size; i += step) {
            if (cfg_sound != 0) {
                if (step & i)
                    snd_tone(0x64);
                else
                    snd_tone(0xc8);
            }
            color = 0xdc - i * 0x14 / size;
            draw_ring(x, y, i, color + 1, 0xf0, color);
        }
        if (size > 0x1e) {
            for (i = 1; i < 0x32; i++) {
                if (cfg_sound != 0) {
                    if (i % 0xa == 5)
                        snd_tone(0x64);
                    if (i % 0xa == 0)
                        snd_tone(0xc8);
                }
                (*g_palette_rotate)(0xc8, 0x28);
                frame_delay(5);
                begin_draw();
            }
            if (cfg_sound != 0)
                snd_stop();
            for (i = 0; i < 0x19; i++)
                (*g_palette_set_entry)(i, 0, 0, 0);
            (*g_palette_upload)(0xc8, 0x28);
            frame_delay(0x14);
        } else {
            if (cfg_sound != 0)
                snd_stop();
        }
        fill_blast(x, y, size, draw_sky_pixel);
    }
    blast_post(x, size);
    for (i = 0; i < cfg_maxplayers; i++) {
        if (g_players[i].alive != 0) {
            double dist;
            int dmg;
            dist = sqrt(blast_dist_sq(x, y, g_players[i].x, g_players[i].y));
            if ((double)size > dist) {
                dmg = (int)((size - dist) * g_blast_damage / size);
                dmg = (g_current_weapon + 1) * dmg;
                if (dmg > 0x64)
                    dmg = 0x6e;
                apply_shield_hit(&g_players[i], dmg, 1);
            }
        }
    }
    begin_draw();
    if (flag != 0)
        blast_shockwave();
    return;
}

/* blast_texture_pixel (4d1e:039f): paint one pixel of the nuke texture,
 * offset into the explosion palette band (+0xc8). */
void blast_texture_pixel(x, y)
int x, y;
{
    (*g_put_pixel)(x, y,
        (unsigned char)*(g_blast_texture + (x - g_tex_ox) + (y - g_tex_oy) * g_tex_stride) + 0xc8);
}

/* draw_nuke_blast (4d1e:03e3): the nuclear explosion -- a textured fireball
 * that grows, pulses, then erases back to sky one palette band at a time. */
void draw_nuke_blast(x, y, size)
int x, y, size;
{
    int i;

    nuke_texture_setup(x, y, -size, -size, &g_tex_ox, &g_tex_oy);
    for (i = 1; i <= size; i++) {
        if (cfg_sound != 0) {
            if (i % 2)
                snd_tone(0x64);
            else
                snd_tone(0xc8);
        }
        draw_ring_tex(x, y, i, 0xc8, 0xef, blast_texture_pixel);
        (*g_palette_rotate)(0xc8, 0x28);
    }
    for (i = 1; i < 0x64; i++) {
        if (cfg_sound != 0) {
            if (i % 0xa == 5)
                snd_tone(0x64);
            if (i % 0xa == 0)
                snd_tone(0xc8);
        }
        (*g_palette_rotate)(0xc8, 0x28);
        frame_delay(5);
        begin_draw();
    }
    if (cfg_sound != 0)
        snd_stop();
    for (i = 0xc8; i < 0xf0; i += 4) {
        g_blast_lo = i;
        g_blast_hi = i + 4;
        fill_blast(x, y, size, blast_erase_pixel);
        (*g_palette_rotate)(0xc8, 0x28);
        begin_draw();
    }
    return;
}
