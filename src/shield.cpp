/* shield.cpp -- shields (Ghidra segment 4191; shields.cpp in the original).
 *
 *     BCC -c -ml -N -v -vi shield.cpp
 *
 * C++ because is_dirt() is an inline function (see dirt.cpp).
 */

struct shield {
    int  _p00;
    int  energy;                        /* +0x02: when new */
    int  radius;                        /* +0x04 */
    int  red, green, blue;              /* +0x06 */
    int  flags;                         /* +0x0c: 2 and 4 = magnetic */
    int  item;                          /* +0x0e: < 0 = no inventory item */
};
struct player {                         /* stride 0xca */
    char _p00[0x0e];
    int  x, y;                          /* +0x0e */
    char _p12[8];
    int  color;                         /* +0x1a */
    char _p1c[0x7a];
    int  shield_energy;                 /* +0x96 */
    char _p98[8];
    int  index;                         /* +0xa0 */
    char _pa2[0x10];
    int  *items;                        /* +0xb2: number owned of each item */
    char *name;                         /* +0xb6 */
    char _pba[0x0c];
    struct shield *shield;              /* +0xc6 */
};
struct item { char *name; char _p04[0x30]; };       /* stride 0x34 */
struct rect { int x1, y1, x2, y2; };

extern struct item g_weapons[];         /* 0x11f6 */
extern struct player *g_current_player; /* 0x5182 */

struct shield g_shield_types[6] = {     /* 0x616c */
    { 0, 0, 0, 0, 0, 0, 0, -1 },
    { 1, 55, 16, 63, 63, 23, 2, 0 },
    { 2, 100, 15, 63, 63, 63, 0, 0 },
    { 3, 100, 15, 63, 23, 63, 1, 0 },
    { 4, 150, 16, 63, 63, 63, 0, 0 },
    { 5, 200, 16, 63, 53, 33, 4, 0 }
};
struct shield *g_shield_ptrs[6] = {
    &g_shield_types[0], &g_shield_types[1], &g_shield_types[2], &g_shield_types[3],
    &g_shield_types[4], &g_shield_types[5]
}; /* 0x61cc */
int g_shield_kind_count = 5;            /* 0x61e4 */
struct rect *g_shield_skip;             /* 0xec7c: leave this area alone, or 0 */
int g_shield_color;                     /* 0xec80 */
int g_recolor_top;                      /* 0xec82 */
int g_recolor_from;                     /* 0xec84 */
int g_recolor_to;                       /* 0xec86 */
extern int  g_item_mag_deflector;       /* 0xd558 */
extern int  g_item_super_mag;           /* 0xd560 */
extern int  g_auto_defense_panel;       /* 0x5108 */
extern int  cfg_status_bar;             /* 0x5142 */
extern int  cfg_play_mode;              /* 0x5188 */
extern int  g_field_left, g_field_right, g_field_top, g_field_bottom;
extern unsigned (*g_get_pixel)(int x, int y);                   /* 0xeef8 */
extern void (*g_put_pixel)(int x, int y, int color);            /* 0xeef4 */

extern void assert_failed(char *file, long line);               /* 0x1d0b:00da */
extern void debug_printf(char *fmt, ...);                       /* 0x3e60:000d */
extern void set_vga_color(int index, int r, int g, int b);      /* 0x456b:0005 */
extern void set_shadow_color(int index, int r, int g, int b, int now);      /* 0x32c2:0a26 */
extern void award_damage(struct player *shooter, struct player *target, long amount, int hit_shield);
extern void beep(int freq, int ms);                             /* 0x4571:0007 */
extern void draw_shield(struct player *p, int erase);           /* 0x3912:091b */
extern void walk_shield_rings(struct player *p, void (*fn)(int x, int y));  /* 0x3912:09a9 */
extern void mark_dirt_radius(int x, int r);                     /* 0x162c:0078 */
extern void status_draw_shield_bar(struct player *p);           /* 0x3249:06b4 */
extern void status_draw_shield(struct player *p);               /* 0x3713:0000 */
extern void control_panel_draw_shield_bar(int percent);         /* 0x17a8:1131 */
extern void draw_sky_pixel(int x, int y);                       /* 0x32c2:1519 */

inline int is_dirt(int c)
{
    return c >= 0x50 && c <= 0x68;
}

/* has_magnetic_shield (4191:0004) */
int has_magnetic_shield(struct player *p)
{
    if (p->shield_energy > 0)
        return p->shield->flags & 6;
    return 0;
}

/* shield_absorb (4191:0034): returns the damage that gets through */
int shield_absorb(struct player *p, int damage)
{
    int rest, freq;
    int i;

    rest = 0;
    if (p->shield_energy == 0 || damage == 0)
        return damage;
    if (p->shield_energy > damage) {
        p->shield_energy -= damage;
        set_shadow_color(p->color + 5,
                         p->shield_energy * p->shield->red / p->shield->energy,
                         p->shield_energy * p->shield->green / p->shield->energy,
                         p->shield_energy * p->shield->blue / p->shield->energy, 1);
        award_damage(g_current_player, p, damage, 1);
    } else {
        rest = damage - p->shield_energy;
        award_damage(g_current_player, p, p->shield_energy, 1);
        set_shadow_color(p->color + 5, p->shield->red, p->shield->green, p->shield->blue, 1);
        freq = 6000;
        for (i = 0; i <= 50; i++) {
            beep(freq, 20);
            freq -= 100;
            set_vga_color(p->color + 5, p->shield->red * (60 - i) / 60,
                          p->shield->green * (60 - i) / 60, p->shield->blue * (60 - i) / 60);
        }
        beep(1000, 10);
        draw_shield(p, 1);
        p->shield_energy = 0;
        mark_dirt_radius(p->x, p->shield->radius);
    }
    if (cfg_play_mode == 1 && cfg_status_bar != 0)
        status_draw_shield_bar(p);
    return rest;
}

/* shield_recharge (4191:0262) */
void shield_recharge(struct player *p, int amount)
{
    if (p->shield_energy == 0 || amount <= 0)
        return;
    p->shield_energy += amount;
    if (p->shield_energy > p->shield->energy)
        p->shield_energy = p->shield->energy;
    set_shadow_color(p->color + 5, p->shield_energy * 46 / p->shield->energy,
                     p->shield_energy * 46 / p->shield->energy,
                     p->shield_energy * 63 / p->shield->energy, 1);
    if (cfg_play_mode == 1 && cfg_status_bar != 0)
        status_draw_shield_bar(p);
    return;
}

/* shield_draw_pixel (4191:0339): walk_shield_rings callback; not over dirt */
void shield_draw_pixel(int x, int y)
{
    if (x < g_field_left || x > g_field_right || y < g_field_top || y > g_field_bottom)
        return;
    if (g_shield_skip != 0 && g_shield_skip->x1 <= x && g_shield_skip->x2 >= x
        && g_shield_skip->y1 <= y && g_shield_skip->y2 >= y)
        return;
    if (is_dirt((*g_get_pixel)(x, y)))
        return;
    (*g_put_pixel)(x, y, g_shield_color);
    return;
}

/* shield_erase_pixel (4191:03d4): walk_shield_rings callback */
void shield_erase_pixel(int x, int y)
{
    if (x < g_field_left || x > g_field_right || y < g_field_top || y > g_field_bottom)
        return;
    if (g_shield_skip != 0 && g_shield_skip->x1 <= x && g_shield_skip->x2 >= x
        && g_shield_skip->y1 <= y && g_shield_skip->y2 >= y)
        return;
    if ((*g_get_pixel)(x, y) == g_shield_color)
        draw_sky_pixel(x, y);
    return;
}

/* shield_activate (4191:0455): use one from the inventory and fade it in */
void shield_activate(struct player *p, struct shield *s, struct rect *skip)
{
    int i, freq;
    int level;

    if (s != 0)
        ;
    else
        assert_failed("shields.cpp", 137L);
    if (skip != 0 && p != g_current_player)
        assert_failed("shields.cpp", 140L);
    g_shield_skip = skip;
    g_shield_color = p->color + 5;
    if (s->item >= 0) {
        if (p->items[s->item] < 1)
            return;
        p->items[s->item]--;
        debug_printf("%s activating %s\n", p->name, g_weapons[s->item].name);
    }
    if (p->shield_energy > 0 && p->shield != s) {
        walk_shield_rings(p, shield_erase_pixel);
        control_panel_draw_shield_bar(0);
        p->shield_energy = 0;
    }
    p->shield = s;
    if (s->item >= 0) {
        p->shield_energy = s->energy;
        freq = 1000;
        set_vga_color(p->color + 5, 0, 0, 0);
        walk_shield_rings(p, shield_draw_pixel);
        for (i = 0; i <= 50; i++) {
            control_panel_draw_shield_bar(i * 2);
            beep(freq, 20);
            freq += 100;
            level = i * 63 / 50;
            if (level < 0)
                level = 0;
            if (level > 63)
                level = 63;
            set_vga_color(p->color + 5, s->red * level / 63, s->green * level / 63,
                          s->blue * level / 63);
        }
    }
    if (g_auto_defense_panel == 0 && cfg_status_bar != 0)
        status_draw_shield(p);
    return;
}

/* shield_recolor_pixel (4191:068c): walk_shield_rings callback */
void shield_recolor_pixel(int x, int y)
{
    if (y > g_recolor_top && (*g_get_pixel)(x, y) == g_recolor_from)
        (*g_put_pixel)(x, y, g_recolor_to);
    return;
}

/* shield_prepare_dirt_fall (4191:06ca): give the lower half of the shield its
 * own colour, so that falling dirt can tell it from the upper half */
void shield_prepare_dirt_fall(struct player *p)
{
    if (p->shield_energy == 0)
        return;
    g_recolor_top = p->y;
    g_recolor_from = p->color + 5;
    g_recolor_to = p->index + 200;
    set_vga_color(p->index + 200, p->shield_energy * p->shield->red / p->shield->energy,
                  p->shield_energy * p->shield->green / p->shield->energy,
                  p->shield_energy * p->shield->blue / p->shield->energy);
    walk_shield_rings(p, shield_recolor_pixel);
    return;
}

/* is_shield_item (4191:079c) */
int is_shield_item(int item)
{
    return g_item_mag_deflector <= item && item <= g_item_super_mag;
}
