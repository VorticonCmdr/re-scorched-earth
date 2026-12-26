/* laser.c -- the Laser weapon (Ghidra segment 3319).
 *
 * Reconstruction of Scorched Earth 1.5.  Compiled with Borland C++ 4.0:
 *
 *     BCC -c -ml -N -v laser.c         (this module HAS the stack check -> -N on)
 *
 * Functions reconstructed so far: laser_stub, laser_make_side_wave.
 */

extern double sin();                /* 0:1204 */
extern double cos();                /* 0:13d1 */
extern double g_laser_wave_phase;   /* 0x50ae (qword) */
extern float g_laser_wave_amp;      /* 0x50b6 (dword) */
extern double g_laser_wave_freq;    /* 0x50ba (qword) */
extern float g_laser_wave_div;      /* 0x50c2 (dword) */
extern int g_laser_wave_a[];        /* 0xd508 */
extern int g_laser_wave_b[];        /* 0xd526 */
extern int g_laser_wave_pos;              /* 0xd544 */
extern int (*g_get_pixel)();        /* 0xeef8 */
extern void draw_sky_pixel();       /* 0x32c2:1519 */
extern int g_field_top;             /* 0xef40 */
extern int g_field_bottom;          /* 0xef38 */
extern int g_field_left;            /* 0xef42 */
extern int g_field_right;           /* 0xef3c */
extern int g_wall_type;             /* 0x5154 */
extern void (*g_put_pixel)();       /* 0xeef4 */
extern int g_laser_energy;          /* 0xd506 */
struct shield;
extern struct shield *g_shield_ptrs[];  /* 0x61cc: [5] = Super Mag */

struct player {
    char _pad0[0x1c];
    int f_1c;                       /* 0x1c */
    int f_1e;                       /* 0x1e */
    int f_20;                       /* 0x20 */
    char _pad22[0xc6 - 0x22];
    struct shield *shield;                /* 0xc6..0xc9 */
};
extern struct player g_players[];       /* 0xd568, stride 0xca */
extern struct player far *g_current_player;  /* 0x5182 */
extern struct player far *g_hit_player;      /* 0xe1e4 */

extern float g_laser_range;         /* 0x50c6 */
extern int g_current_weapon;        /* 0xe344 */
struct weapon {
    char _p00[0x18];
    int kind;                       /* +0x18 */
    char _p1a[0x1a];
};
extern struct weapon g_weapons[];   /* 0x11f6, stride 0x34 */
extern void walk_line();            /* 171b:0733 */
extern void set_explosion_palette();   /* 3d1e:00ae */
extern void draw_shield();  /* 3912:091b */
extern void delay();                /* 0000:9af6 */

extern unsigned char far *g_blast_texture;  /* 0x5104 */
extern int g_blast_texture_width;          /* 0xe51e */
extern int g_blast_texture_height;          /* 0xe520 */
extern int g_plasma_anim;           /* 0x50ac */
extern void (*g_palette_rotate)();  /* 0xef04 */

extern int player_shield_percent();   /* 2a16:121f */
extern void shield_recharge();        /* 3191:0262 */
extern void set_vga_color();          /* 456b:0005 */
extern void laser_burn();          /* 151b:02a7 */
extern int hit_tank();      /* 3912:04b2 */
extern void put_pixel_wrap();     /* 39d4:037b */

/* laser_stub (3319:0004): an empty fire routine -- fire_shot recognises the
 * laser by this function's address rather than by launching a projectile. */
laser_stub()
{
    return;
}

/* laser_make_side_wave (3319:0016): precompute the 15-point sideways ripple
 * offsets for the laser beam, rotated to the beam's angle. */
void laser_make_side_wave(angle)
double angle;
{
    int i;
    double cx;
    double sx;

    angle = g_laser_wave_phase + angle;
    sx = sin(angle) * g_laser_wave_amp;
    cx = cos(angle) * g_laser_wave_amp;
    for (i = 0; i < 0xf; i++) {
        double t;
        t = i * g_laser_wave_freq / g_laser_wave_div;
        t = sin(t);
        g_laser_wave_a[i] = (int)(t * cx);
        g_laser_wave_b[i] = (int)(t * sx);
    }
    return;
}

/* laser_erase_pixel (3319:00d8): erase one column of the laser beam (its three
 * colour strands at the centre and +/- the ripple offset), advancing the wave
 * index each call.  Honours field bounds and wrap-around walls. */
int laser_erase_pixel(x, y)
int x;
int y;
{
    if (y < g_field_top || y > g_field_bottom)
        return 0;
    if (x < g_field_left || x > g_field_right) {
        if (g_wall_type == 0)
            return 0;
        if (g_wall_type == 1) {
            if (x < g_field_left)
                x += g_field_right - g_field_left + 1;
            else
                x -= g_field_right - g_field_left + 1;
        } else
            return 0;
    }
    if ((*g_get_pixel)(x, y) == 0xe6)
        draw_sky_pixel(x, y);
    if ((*g_get_pixel)(g_laser_wave_a[g_laser_wave_pos] + x, g_laser_wave_b[g_laser_wave_pos] + y) == 0xe7)
        draw_sky_pixel(g_laser_wave_a[g_laser_wave_pos] + x, g_laser_wave_b[g_laser_wave_pos] + y);
    if ((*g_get_pixel)(x - g_laser_wave_a[g_laser_wave_pos], y - g_laser_wave_b[g_laser_wave_pos]) == 0xe8)
        draw_sky_pixel(x - g_laser_wave_a[g_laser_wave_pos], y - g_laser_wave_b[g_laser_wave_pos]);
    if (++g_laser_wave_pos >= 0xf)
        g_laser_wave_pos = 0;
    return 1;
}

/* laser_step (3319:01fe): advance the laser beam by one pixel column -- test
 * what it hits (tank body, a tank's reflector, dirt), apply the effect, draw
 * the three beam strands, and spend beam energy.  Returns 0 once spent. */
int laser_step(x, y)
int x;
int y;
{
    int c;
    int t;

    if (y < g_field_top || y > g_field_bottom)
        return 0;
    if (x < g_field_left || x > g_field_right) {
        if (g_wall_type == 0)
            return 0;
        if (g_wall_type == 1) {
            if (x < g_field_left)
                x += g_field_right - g_field_left + 1;
            else
                x -= g_field_right - g_field_left + 1;
        } else
            return 0;
    }
    c = (*g_get_pixel)(x, y);
    if (c < 0x69) {
        if (c < 0x50) {
            g_hit_player = &g_players[c / 8];
            t = g_laser_energy / 5;
            if (c % 8 == 5 && player_shield_percent(g_hit_player) &&
                g_hit_player->shield == g_shield_ptrs[5]) {
                t /= 0x14;
                shield_recharge(g_hit_player, t);
            } else {
                set_vga_color(0xc8, g_current_player->f_1c, g_current_player->f_1e,
                            g_current_player->f_20);
                while (t > 0) {
                    laser_burn(x, y, 4);
                    hit_tank(g_hit_player, (t > 0xa) ? 0xa : t, 1);
                    t -= 0x32;
                }
            }
            g_laser_energy = 0;
        } else if ((c >= 0x50 && c <= 0x68) != 0) {
            set_vga_color(0xc8, 0x3c, 0xa, 0xa);
            laser_burn(x, y, 3);
            g_laser_energy -= 0x28;
        }
    }
    (*g_put_pixel)(x, y, 0xe6);
    put_pixel_wrap(g_laser_wave_a[g_laser_wave_pos] + x, g_laser_wave_b[g_laser_wave_pos] + y, 0xe7);
    put_pixel_wrap(x - g_laser_wave_a[g_laser_wave_pos], y - g_laser_wave_b[g_laser_wave_pos], 0xe8);
    if (++g_laser_wave_pos >= 0xf)
        g_laser_wave_pos = 0;
    g_laser_energy -= 0x28;
    if (g_laser_energy <= 0)
        return 0;
    return 1;
}

/* plasma_laser_step (3319:041e): advance the plasma laser -- a short vertical
 * column of texture-mapped pixels around (x, y).  Cycles the plasma palette
 * every few steps and spends beam energy. */
int plasma_laser_step(x, y)
int x;
int y;
{
    int tx;
    int ty;
    int k;
    int hit;

    if (x < g_field_left || x > g_field_right) {
        if (g_wall_type == 0)
            return 0;
        if (g_wall_type == 1) {
            if (x < g_field_left)
                x += g_field_right - g_field_left + 1;
            else
                x -= g_field_right - g_field_left + 1;
        } else
            return 0;
    }
    tx = x % g_blast_texture_width;
    hit = 0;
    y--;
    for (k = -1; k <= 1; k++) {
        if (y >= g_field_top && y <= g_field_bottom) {
            hit = 1;
            ty = y % g_blast_texture_height;
            (*g_put_pixel)(x, y,
                (unsigned char)*(g_blast_texture + tx + ty * g_blast_texture_width) + 0xc8);
        }
        y++;
    }
    if (++g_plasma_anim > 3) {
        g_plasma_anim = 0;
        (*g_palette_rotate)(0xc8, 0x28);
    }
    g_laser_energy -= 0x19;
    if (g_laser_energy <= 0)
        return 0;
    if (hit == 0) {
        if (y > g_field_top)    /* no-op in the shipped build (empty body) */
            ;
        return 0;
    }
    return 1;
}

/* laser_fire (3319:0516): fire the laser/plasma beam from (x, y) at the given
 * angle.  Beam energy is power*10 (no batteries).  Depending on the weapon
 * kind, walks the beam with laser_step (+ an erase pass) or plasma_laser_step. */
void laser_fire(x, y, power, angle)
int x;
int y;
int power;
double angle;
{
    int dx;
    int dy;
    int kind;

    g_laser_energy = power * 10;
    kind = g_weapons[g_current_weapon].kind;
    dx = (int)(cos(angle) * g_laser_range + x);
    dy = (int)(y - sin(angle) * g_laser_range);
    if (player_shield_percent(g_current_player))
        draw_shield(g_current_player, 1);
    switch (kind) {
    case 0:
        laser_make_side_wave(angle);
        set_vga_color(0xe6, 0x14, 0x3c, 0x3c);
        set_vga_color(0xe7, 0x14, 0x3c, 0x14);
        set_vga_color(0xe8, 0x14, 0x14, 0x3c);
        g_laser_wave_pos = 0;
        walk_line(x, y, dx, dy, laser_step);
        delay(0x64);
        g_laser_wave_pos = 0;
        walk_line(x, y, dx, dy, laser_erase_pixel);
        break;
    case 1:
        set_explosion_palette();
        walk_line(x, y, dx, dy, plasma_laser_step);
        break;
    }
    if (player_shield_percent(g_current_player))
        draw_shield(g_current_player, 0);
    return;
}
