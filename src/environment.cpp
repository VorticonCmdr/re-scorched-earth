/* environment.cpp -- wind, playing field and landscapes (Ghidra segment 323a).
 *
 *     BCC -c -ml -N -v -vi environment.cpp
 */
#include <stdio.h>
#include "land.h"

extern int  (*g_get_pixel)(int x, int y);                       /* 0xeef8 */
extern void (*g_put_pixel)(int x, int y, int color);            /* 0xeef4 */
extern void (*g_hline)(int x1, int x2, int y, int color);       /* 0xef0c */
extern void (*g_vline)(int x, int y1, int y2, int color);       /* 0xef10 */
extern char *g_msg_wind;                /* 0x2214 */
extern char *g_msg_no_wind;             /* 0x2218 */
extern int  g_is_cavern;                /* 0x50d8 */
extern int  cfg_changing_wind;          /* 0x50fa */
extern int  g_walls_wrap;               /* 0x510e */
extern int  cfg_sky;                    /* 0x5110 */
extern double cfg_mtn_percent;          /* 0x5132 */
extern int  cfg_status_bar;             /* 0x5142 */
extern int  g_second_text_row;          /* 0x5144 */
extern int  cfg_random_land;            /* 0x5150 */
extern int  g_wall_type;                /* 0x5154 */
extern int  cfg_elastic;                /* 0x5156 */
extern int  g_wind;                     /* 0x515a */
extern int  cfg_max_wind;               /* 0x515c */
extern int  cfg_land1, cfg_land2, cfg_flatland;         /* 0x516e, 0x5170, 0x5172 */
extern int  g_status_y;                 /* 0x518e */
extern int  g_setting_up_file_land;     /* 0x621a */
extern int  g_draw_color;               /* 0x6e2a */
extern int  g_dirt_red, g_dirt_green, g_dirt_blue;      /* 0xdd4c.. */
extern char g_text_buffer[];            /* 0xe05e */
extern int  g_mountains_available;           /* 0xe1ea */
extern int  g_color_panel;              /* 0xef28 */
extern int  g_color_black;              /* 0xef2c */
extern int  g_field_bottom;             /* 0xef38 */
extern int  g_field_right;              /* 0xef3c */
extern int  g_screen_right;             /* 0xef3e */
extern int  g_field_top;                /* 0xef40 */
extern int  g_field_left;               /* 0xef42 */

extern void set_vga_color(int index, int red, int green, int blue);     /* 0x456b:0005 */
extern int  random_below(int n);                                /* 0x2bf9:048b */
extern double random_unit();                                    /* 0x2bf9:00f7 */
extern void draw_sky_pixel(int x, int y);                       /* 0x32c2:1519 */
extern void setup_sky();                                        /* 0x32c2:00ff */
extern void set_draw_color(int color);                          /* 0x3ea1:028f */
extern int  text_width(char *s);                                /* 0x4589:0b87 */
extern void walk_text_pixels(char *s, void (*pixel)(int x, int y));     /* 0x4589:0bd4 */
extern void draw_raised_box(int x1, int y1, int x2, int y2, int color); /* 0x3dab:000b */



int g_random_dirt[6][3] = {             /* 0x5036 */
    { 38, 25, 17 },
    { 54, 36, 28 },
    { 53, 53, 47 },
    { 20, 62, 20 },
    { 9, 35, 9 },
    { 36, 54, 28 }
};
DefaultLand g_random_land;              /* 0xd4be */
ScannedMountain g_scanned_land;         /* 0xd4ce */
LandGenerator *g_terrain;               /* 0xd4dc */
int g_wind_text_x;                      /* 0xd4e0 */
int g_wind_text_y;                      /* 0xd4e2 */
int g_dirt_color_count;                 /* 0xd4e4 */
int g_dirt_colors[16];                  /* 0xd4e6 */

void draw_dirt_pixel(int x, int y);
void draw_field_frame();
void randomize_land();
void set_wall_color();
void set_dirt_color_mask(int mask);

inline int is_dirt(int color)
{
    return color >= 0x50 && color <= 0x68;
}

inline void draw_frame(int x1, int y1, int x2, int y2)
{
    (*g_hline)(x1, x2, y1, g_draw_color);
    (*g_vline)(x1, y1, y2, g_draw_color);
    (*g_hline)(x1, x2, y2, g_draw_color);
    (*g_vline)(x2, y1, y2, g_draw_color);
}

/* three lines around the field, the middle one in the colour of the walls */
inline void draw_field_border()
{
    set_draw_color(0x96);
    draw_frame(g_field_left - 3, g_field_top - 3, g_field_right + 3, g_field_bottom + 3);
    set_draw_color(0x9d);
    draw_frame(g_field_left - 1, g_field_top - 1, g_field_right + 1, g_field_bottom + 1);
    set_draw_color(g_color_black);
    draw_frame(g_field_left - 2, g_field_top - 2, g_field_right + 2, g_field_bottom + 2);
}

/* draw_wind_pixel (323a:0004): the colour tells erase_wind_pixel what was
 * behind the text */
void draw_wind_pixel(int x, int y)
{
    if (is_dirt((*g_get_pixel)(x, y)))
        (*g_put_pixel)(x, y, 0x57);
    else
        (*g_put_pixel)(x, y, 0x9a);
}

/* erase_wind_pixel (323a:0052) */
void erase_wind_pixel(int x, int y)
{
    if (is_dirt((*g_get_pixel)(x, y)))
        draw_dirt_pixel(x, y);
    else
        draw_sky_pixel(x, y);
}

/* draw_wind_text_pixel (323a:00a3) */
void draw_wind_text_pixel(int x, int y)
{
    x += g_wind_text_x;
    y += g_wind_text_y;
    if (is_dirt((*g_get_pixel)(x, y)))
        (*g_put_pixel)(x, y, 0x57);
    else
        (*g_put_pixel)(x, y, 0x9a);
}

/* change_wind (323a:00f9) */
void change_wind()
{
    int x, y;

    x = g_wind;
    g_wind += random_below(11) - 5;
    if (g_wind == x)
        return;
    if (-cfg_max_wind > g_wind)
        g_wind = -cfg_max_wind;
    else if (g_wind > cfg_max_wind)
        g_wind = cfg_max_wind;
    for (x = g_screen_right - 80; x < g_field_right; x++)
        for (y = g_field_top + 5; g_field_top + 16 > y; y++)
            erase_wind_pixel(x, y);
    return;
}

/* draw_wind (323a:017d) */
void draw_wind()
{
    int x, j;
    int h, step;

    set_vga_color(0x57, 40, 40, 63);
    if (cfg_changing_wind != 0)
        change_wind();
    if (g_wind < 0) {
        step = -1;
        sprintf(g_text_buffer, "%s: %d", g_msg_wind, -g_wind);
    } else if (g_wind > 0) {
        step = 1;
        sprintf(g_text_buffer, "%s: %d", g_msg_wind, g_wind);
    } else {
        step = 0;
        sprintf(g_text_buffer, "%s", g_msg_no_wind);
    }
    set_draw_color(0x9a);
    x = g_screen_right - text_width(g_text_buffer) - 20;
    g_wind_text_x = x;
    g_wind_text_y = g_field_top + 5;
    walk_text_pixels(g_text_buffer, draw_wind_text_pixel);
    if (step == 0)
        return;
    else if (step == -1)
        x -= 5;
    else
        x = g_screen_right - 15;
    for (h = 4; h >= 0; h--) {
        for (j = 0; j <= h; j++) {
            draw_wind_pixel(x, g_field_top + j + 10);
            draw_wind_pixel(x, g_field_top + 10 - j);
        }
        x += step;
    }
    return;
}

/* setup_play_field (323a:02bd) */
void setup_play_field()
{
    int rows;

    rows = 1;
    if (g_second_text_row != 0)
        rows++;
    if (cfg_status_bar != 0)
        rows++;
    g_field_left += 3;
    g_field_right -= 3;
    g_field_bottom -= 3;
    g_field_top = rows * 14 + g_status_y * 2;
    draw_field_frame();
    return;
}

/* draw_field_frame (323a:0308) */
void draw_field_frame()
{
    draw_raised_box(0, 0, g_screen_right, g_field_top - 4, g_color_panel);
    draw_field_border();
    return;
}

/* pick_dirt_color (323a:049c) */
void pick_dirt_color()
{
    int i;

    i = random_below(6);
    g_dirt_red = g_random_dirt[i][0];
    g_dirt_green = g_random_dirt[i][1];
    g_dirt_blue = g_random_dirt[i][2];
    return;
}

/* setup_round_environment (323a:04de) */
void setup_round_environment()
{
    pick_dirt_color();
    if (cfg_random_land != 0)
        randomize_land();
    g_wall_type = cfg_elastic;
    if (g_wall_type == 6 || g_wall_type == 7)
        g_wall_type = random_below(6);
    set_wall_color();
    if (g_wall_type == 1)
        g_walls_wrap = 1;
    else
        g_walls_wrap = 0;
    draw_field_border();
    g_wind = random_below(cfg_max_wind / 2) - cfg_max_wind / 4;
    if (random_below(100) < 20) {
        g_wind *= 2;
        if (random_below(100) < 40)
            g_wind *= 2;
    }
    if (cfg_sky == 5 || random_unit() * 100.0 > cfg_mtn_percent || g_mountains_available == 0) {
        set_dirt_color_mask(0);
        g_terrain = &g_random_land;
    } else {
        g_scanned_land.choose_random();
        g_terrain = &g_scanned_land;
    }
    g_terrain->paint(g_field_left, g_field_bottom, g_field_right, g_field_top);
    draw_wind();
    return;
}

/* set_wall_color (323a:0765) */
void set_wall_color()
{
    switch (g_wall_type) {
    case 0:
        set_vga_color(0x9d, 0x32, 0x32, 0x32);
        break;
    case 1:
        set_vga_color(0x9d, 0x3f, 0x3f, 0x17);
        break;
    case 2:
        set_vga_color(0x9d, 0x17, 0x3f, 0x17);
        break;
    case 3:
        set_vga_color(0x9d, 0x3f, 0x17, 0x3f);
        break;
    case 4:
        set_vga_color(0x9d, 0x17, 0x3f, 0x3f);
        break;
    case 5:
        set_vga_color(0x9d, 0x3f, 0x3f, 0x3f);
        break;
    }
    return;
}

/* randomize_land (323a:07c4) */
void randomize_land()
{
    cfg_flatland = random_below(2);
    cfg_land1 = random_below(100);
    cfg_land2 = random_below(100);
}

/* landscape_construct (323a:07f5) */
LandGenerator::LandGenerator()
{
    direction = -1;
    ceiling = 0;
}

/* landscape_draw (323a:083f) */
void LandGenerator::paint(int left, int new_bottom, int right, int new_top)
{
    if (direction == 1)
        direction = -1;
    else
        direction = 1;
    bottom = new_bottom;
    top = new_top;
    if (is_file())
        g_setting_up_file_land = 1;
    setup_sky();
    g_setting_up_file_land = 0;
    if (cfg_sky != 6)
        set_vga_color(0x50, g_dirt_red, g_dirt_green, g_dirt_blue);
    set_draw_color(0x50);
    if (g_is_cavern != 0) {
        top = (new_bottom + new_top) / 2;
        draw(left, bottom, right, top);
        ceiling = 1;
        bottom = top;
        top = new_top;
        draw(left, bottom, right, top);
        bottom = new_bottom;
        ceiling = 0;
        return;
    }
    draw(left, new_bottom, right, new_top);
    return;
}

/* draw_land_column (323a:0980) */
void LandGenerator::draw_column(int x, int y)
{
    int i;

    if (bottom < y)
        y = bottom;
    else if (top + 20 > y)
        y = top + 20;
    if (cfg_sky == 0) {
        if (ceiling != 0)
            (*g_vline)(x, y, bottom, 0x78);
        else
            (*g_vline)(x, top, y - 1, 0x78);
    } else {
        if (ceiling != 0)
            for (i = y; bottom >= i; i++)
                draw_sky_pixel(x, i);
        else
            for (i = top; i < y; i++)
                draw_sky_pixel(x, i);
    }
    if (ceiling != 0)
        (*g_vline)(x, top, y - 1, 0x50);
    else
        (*g_vline)(x, y, bottom, 0x50);
    return;
}

/* random_land_draw (323a:0a68) */
void DefaultLand::draw(int left, int bottom, int right, int top)
{
    int x;
    int y, slope;
    int change;

    slope = 0;
    y = random_below(bottom - top - 60) + top + 40;
    x = direction == 1 ? left : right;
    for (;;) {
        draw_column(x, y);
        if (random_below(100) < bumpiness) {
            change = random_below(3) - 1;
            if (random_below(100) < steepness)
                change *= 2;
            slope += change;
            if (flat != 0 && (slope < -3 || slope > 3))
                slope = 0;
        }
        y += slope;
        if (top + 40 > y) {
            y = top + 40;
            if (slope < 0)
                slope = 1;
        }
        if (bottom - 1 < y) {
            y = bottom - 1;
            if (slope > 0)
                slope = 0;
        }
        x += direction;
        if (direction == 1) {
            if (x > right)
                break;
        } else {
            if (x < left)
                break;
        }
    }
    return;
}

/* random_land_construct (323a:0b6b) */
DefaultLand::DefaultLand()
{
    bumpiness = 20;
    steepness = 20;
    flat = 0;
}

/* set_dirt_color_mask (323a:0bcb) */
void set_dirt_color_mask(int mask)
{
    int i, bit;

    g_dirt_color_count = 0;
    if (mask != 0) {
        for (i = 0, bit = 1; i < 16; i++, bit <<= 1)
            if (mask & bit) {
                g_dirt_colors[g_dirt_color_count] = i + 0x58;
                g_dirt_color_count++;
            }
    } else {
        g_dirt_color_count = 1;
        g_dirt_colors[0] = 0x50;
    }
    return;
}

/* draw_dirt_pixel (323a:0c20) */
void draw_dirt_pixel(int x, int y)
{
    (*g_put_pixel)(x, y, g_dirt_colors[random_below(g_dirt_color_count)]);
    return;
}
