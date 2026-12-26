/* sky.cpp -- the sky (Ghidra segment 42c2).
 *
 *     BCC -c -ml -N -v -vi sky.cpp
 */
#include <new.h>
#include <mem.h>

extern int  g_is_cavern;                /* 0x50d8 */
extern int  cfg_sky;                    /* 0x5110 */
extern double g_pixel_aspect;           /* 0x6e5a */
extern int  g_dirt_red, g_dirt_green, g_dirt_blue;      /* 0xdd4c */
extern unsigned char g_shadow_palette[][3];       /* 0xdd5e: the real colours while the sky is black */
extern int  g_color_text;               /* 0xef22 */
extern int  g_color_panel;              /* 0xef28 */
extern int  g_field_bottom;             /* 0xef38 */
extern int  g_screen_bottom;            /* 0xef3a */
extern int  g_field_right;              /* 0xef3c */
extern int  g_screen_right;             /* 0xef3e */
extern int  g_field_top;                /* 0xef40 */
extern int  g_field_left;               /* 0xef42 */
extern void (*g_put_pixel)(int x, int y, int color);            /* 0xeef4 */
extern void (*g_palette_upload)(int first, int count);          /* 0xeefc */
extern void (*g_palette_set_entry)(int i, int red, int green, int blue);        /* 0xef08 */

extern char *g_msg_random;                /* 0x20dc */
extern char *g_msg_sky_plain;           /* 0x22fc */
extern char *g_msg_sky_shaded;          /* 0x2300 */
extern char *g_msg_sky_stars;           /* 0x2304 */
extern char *g_msg_sky_storm;           /* 0x2308 */
extern char *g_msg_sky_sunset;          /* 0x230c */
extern char *g_msg_sky_black;           /* 0x2310 */
extern char *g_msg_sky_wait;            /* 0x2314 */
extern char *g_msg_sky_cavern;          /* 0x2404 */

extern void dissolve_some(int width, int height, int count, void (*fn)(int x, int y)); /* 0x165a:00fb */
extern void meteor_strike();                                    /* 0x2581:000f */
extern void thunder();                                          /* 0x380f:0148 */
extern void lightning_strike();                                 /* 0x380f:0219 */
extern void walk_disc(int x, int y, int radius, void (*fn)(int x, int y));      /* 0x3c70:09ca */
extern void draw_raised_box(int x, int y, int width, int height, int color);    /* 0x3dab:000b */
extern void set_pixel_aspect(double aspect);                    /* 0x3dcc:0019 */
extern void set_draw_color(int color);                          /* 0x3ea1:028f */
extern char *save_screen_area(int x1, int y1, int x2, int y2);  /* 0x3ed0:000d */
extern void restore_screen_area(char *area);                    /* 0x3ed0:01f4 */
extern void out_of_memory();                                    /* 0x3f15:0004 */
extern void set_vga_color(int i, int red, int green, int blue); /* 0x456b:0005 */
extern void draw_text(int x, int y, char *s);                   /* 0x4589:0684 */
extern int  text_width(char *s);                                /* 0x4589:0b87 */
extern int  random_below(int n);                                /* 0x2bf9:048b */

/* The sky as classes. They are not used any more: no object is ever made. */
class Sky {
public:                                 /* +0x00: vtable */
    int  *row_colors;                   /* +0x02 */
    int  *star_factors;                 /* +0x06 */
    unsigned char **bitmap;             /* +0x0a */

    virtual int  setup() = 0;
    virtual void draw_pixel(int x, int y) = 0;
    virtual int  event(int e) = 0;
};

class PlainSky : public Sky {
public:
    virtual int  setup();
    virtual void draw_pixel(int x, int y);
};

class ShadedSky : public Sky {
public:
    virtual int  setup();
    virtual void draw_pixel(int x, int y);
};

class StarSky : public Sky {
public:
    virtual int  setup();
    virtual void draw_pixel(int x, int y);
    virtual int  event(int e);
};

class StormSky : public Sky {
public:
    virtual int  setup();
    virtual void draw_pixel(int x, int y);
    virtual int  event(int e);
};

class SunsetSky : public Sky {
public:
    virtual int  setup();
    virtual void draw_pixel(int x, int y);
};

class CavernSky : public Sky {
public:
    virtual int  setup();
    virtual void draw_pixel(int x, int y);
};

class BlackSky : public Sky {
public:
    virtual int  setup();
    virtual void draw_pixel(int x, int y);
};

void setup_sky();
void set_shadow_color(int i, int red, int green, int blue, int now);

int  g_setting_up_file_land = 0;                   /* 0x621a: 1 = Random never gives a cavern */
char *g_sky_names[8] = {                /* 0x621c */
    g_msg_sky_plain, g_msg_sky_shaded, g_msg_sky_stars, g_msg_sky_storm,
    g_msg_sky_sunset, g_msg_sky_cavern, g_msg_sky_black, g_msg_random
};
int  g_sky_was_random = 0;              /* 0x623c */
int  *g_star_factors = 0;               /* 0x623e */
int  *g_sky_row_colors = 0;             /* 0x6242 */
unsigned char **g_sky_bitmap = 0;       /* 0x6246: a bit for each pixel, by column */
int  g_sky_bitmap_state = 0;            /* 0x624a: 1 = there, -1 = no memory */
int  g_stars_made = 0;                  /* 0x624c */
int  g_sky_random = 7;                  /* 0x624e */

int  g_sky_height;                      /* 0xecb8 */
int  g_sky_column_bytes;                /* 0xecba */
int  g_sky_lowest_row;                  /* 0xecbc */
int  g_cloud_step;                      /* 0xecbe: rows for each cloud colour */

extern int g_quiet_sky;                 /* 0x6310 */

inline void set_bit(unsigned char **bitmap, int x, int y)
{
    int bit = y & 7;
    unsigned char *p = bitmap[x] + (y >> 3);

    *p |= 1 << bit;
}

inline int bit(int n)
{
    return 1 << n;
}

inline int get_bit(unsigned char **bitmap, int x, int y)
{
    return bitmap[x][y >> 3] & bit(y & 7);
}

/* sky_mark_star (42c2:0008) */
void sky_mark_star(int x, int y)
{
    set_bit(g_sky_bitmap, g_field_left + x, g_field_top + y);
}

/* sky_mark_pixel (42c2:006d) */
void sky_mark_pixel(int x, int y)
{
    if (y > g_sky_lowest_row)
        g_sky_lowest_row = y;
    set_bit(g_sky_bitmap, x, y);
    return;
}

/* sky_restore_random (42c2:00da) */
void sky_restore_random()
{
    if (g_sky_was_random != 0) {
        cfg_sky = g_sky_random;
        g_sky_was_random = 0;
    }
    return;
}

/* setup_sky (42c2:00ff) */
void setup_sky()
{
    int old_sky;
    double aspect;
    char *area;
    int i;
    int width, height, text, x, y;

    old_sky = cfg_sky;
    g_sky_height = g_field_bottom - g_field_top;
    set_new_handler(0);
    if (g_sky_row_colors == 0) {
        g_sky_row_colors = new int[g_screen_bottom + 1];
        if (g_sky_row_colors == 0)
            cfg_sky = 0;
    }
    if (cfg_sky == g_sky_random || g_sky_was_random != 0) {
        g_sky_was_random = 1;
    again:
        cfg_sky = random_below(6);
        if (g_setting_up_file_land != 0 && cfg_sky == 5)
            goto again;
    }
    if (cfg_sky == 5)
        g_is_cavern = 1;
    else
        g_is_cavern = 0;
    if (g_sky_bitmap_state == 0) {
        g_sky_bitmap = new unsigned char *[g_screen_right + 1];
        if (g_sky_bitmap == 0)
            g_sky_bitmap_state = -1;
        else {
            g_sky_column_bytes = (g_screen_bottom + 9) / 8 + 1;
            for (i = 0; i <= g_screen_right; i++) {
                g_sky_bitmap[i] = new unsigned char[g_sky_column_bytes];
                if (g_sky_bitmap[i] == 0) {
                    g_sky_bitmap_state = -1;
                    i = g_screen_right;
                    g_sky_bitmap = 0;
                }
            }
            if (g_sky_bitmap_state == 0)
                g_sky_bitmap_state = 1;
        }
    }
    if (g_star_factors == 0)
        g_star_factors = new int[g_screen_bottom + 1];
    set_new_handler(out_of_memory);
    area = 0;
    if (cfg_sky > 1 && g_quiet_sky == 0) {
        height = 42;
        text = text_width(g_msg_sky_wait);
        width = text + 40;
        x = (g_screen_right - width) >> 1;
        y = (g_screen_bottom - height) >> 1;
        area = save_screen_area(x, y, x + width, y + height);
        draw_raised_box(x, y, width, height, g_color_panel);
        set_draw_color(g_color_text);
        draw_text(x + ((width - text) >> 1), y + 12, g_msg_sky_wait);
    }
    switch (cfg_sky) {
    case 0:
        set_vga_color(0x78, 9, 9, 31);
        break;
    case 1:
        for (i = 0; i < 30; i++)
            (*g_palette_set_entry)(i, 29 - i, 29 - i, 63);
        (*g_palette_upload)(0x78, 30);
        for (i = g_field_top; i <= g_field_bottom; i++)
            g_sky_row_colors[i] = (g_field_bottom - i) * 29 / g_sky_height + 0x78;
        break;
    case 2:
        if (g_star_factors == 0) {
            cfg_sky = 0;
            setup_sky();
            return;
        }
        set_vga_color(0x78, 5, 5, 10);
        for (i = 0; i < 29; i++)
            (*g_palette_set_entry)(i, i * 2 + 7, i * 2 + 7, i * 2 + 7);
        (*g_palette_upload)(0x79, 29);
        if (old_sky != cfg_sky || g_stars_made == 0) {
            int width, height, count;

            g_stars_made = 1;
            for (i = g_field_top; i <= g_field_bottom; i++) {
                g_star_factors[i] = random_below(32000);
                g_sky_row_colors[i] = 30 - (g_field_bottom - i) * 29 / g_sky_height;
            }
            for (i = g_field_left; i <= g_field_right; i++)
                memset(g_sky_bitmap[i], 0, g_sky_column_bytes);
            width = g_field_right - g_field_left + 1;
            height = g_field_bottom - g_field_top + 1;
            count = (long)width * height / 30;
            dissolve_some(width, height, count, sky_mark_star);
        }
        break;
    case 3:
        if (g_sky_bitmap_state != 1) {
            cfg_sky = 0;
            setup_sky();
            return;
        }
        for (i = 0; i < 10; i++)
            (*g_palette_set_entry)(i, i, i, i + 30);
        for (i = 10; i < 30; i++)
            (*g_palette_set_entry)(i, (i - 10) * 2, (i - 10) * 2, (i - 10) * 2);
        (*g_palette_upload)(0x78, 30);
        if (g_screen_right == 359)
            g_cloud_step = 3;
        else
            g_cloud_step = 2;
        for (i = g_field_top; i <= g_field_bottom; i++)
            g_sky_row_colors[i] = (g_field_bottom - i) * 9 / g_sky_height + 0x78;
        for (i = g_field_left; i <= g_field_right; i++)
            memset(g_sky_bitmap[i], 0, g_sky_column_bytes);
        g_sky_lowest_row = g_field_top;
        aspect = g_pixel_aspect;
        set_pixel_aspect(aspect * 1.8);
        for (i = 0; i < g_screen_right; i += random_below(20) + 15) {
            int radius;

            radius = random_below(20) + 30;
            walk_disc(i, g_field_top, radius, sky_mark_pixel);
        }
        set_pixel_aspect(aspect);
        break;
    case 4:
        if (g_sky_bitmap_state != 1) {
            cfg_sky = 0;
            setup_sky();
            return;
        }
        set_shadow_color(0x78, 63, 63, 0, 1);
        for (i = 0; i < 10; i++) {
            double a, b;

            a = (9.0 - i) / 10.0;
            b = 1.0 - a;
            (*g_palette_set_entry)(i, a * 63.0 + b * 63.0, a * 63.0 + b * 20.0, b * 20.0);
        }
        for (i = 0; i < 10; i++) {
            double a, b;

            a = (9.0 - i) / 10.0;
            b = 1.0 - a;
            (*g_palette_set_entry)(i + 10, a * 63.0 + b * 29.0, a * 20.0 + b * 29.0,
                                   a * 20.0 + b * 63.0);
        }
        for (i = 0; i < 9; i++) {
            double a, b;

            a = (9.0 - i) / 10.0;
            b = 1.0 - a;
            (*g_palette_set_entry)(i + 20, a * 29.0 + b * 9.0, a * 29.0 + b * 9.0,
                                   a * 63.0 + b * 31.0);
        }
        (*g_palette_upload)(0x79, 29);
        for (i = g_field_top; i <= g_field_bottom; i++)
            g_sky_row_colors[i] = (g_field_bottom - i) * 28 / g_sky_height + 0x79;
        for (i = g_field_left; i <= g_field_right; i++)
            memset(g_sky_bitmap[i], 0, g_sky_column_bytes);
        walk_disc(g_screen_right >> 1, g_field_bottom - 5, g_screen_right / 3, sky_mark_pixel);
        break;
    case 5: {
        int middle, half;

        middle = (g_field_top + g_field_bottom) / 2;
        half = (g_field_bottom - g_field_top) / 2;
        for (i = 0; i < 30; i++) {
            double f;

            f = (i + 8) / 45.0;
            (*g_palette_set_entry)(i, g_dirt_red * f, g_dirt_green * f, g_dirt_blue * f);
        }
        (*g_palette_upload)(0x78, 30);
        for (i = g_field_top; i <= g_field_bottom; i++) {
            int d;

            d = i - middle;
            if (d < 0)
                d = -d;
            g_sky_row_colors[i] = d * 29 / half + 0x78;
        }
        break;
    }
    case 6: {
        int middle, half;

        middle = (g_field_top + g_field_bottom) / 2;
        half = (g_field_bottom - g_field_top) / 2;
        for (i = 0; i < 30; i++) {
            set_shadow_color(i + 0x78, 63, 29 - i, 29 - i, 0);
            (*g_palette_set_entry)(i, 0, 0, 0);
        }
        (*g_palette_upload)(0x78, 30);
        for (i = 0; i < 0x68; i++)
            (*g_palette_set_entry)(i, 0, 0, 0);
        (*g_palette_upload)(0, 0x68);
        if (g_is_cavern != 0) {
            for (i = g_field_top; i <= g_field_bottom; i++) {
                int d;

                d = i - middle;
                if (d < 0)
                    d = -d;
                g_sky_row_colors[i] = d * 29 / half + 0x78;
            }
        } else {
            for (i = g_field_top; i <= g_field_bottom; i++)
                g_sky_row_colors[i] = (g_field_bottom - i) * 29 / g_sky_height + 0x78;
        }
        break;
    }
    }
    if (area != 0)
        restore_screen_area(area);
    return;
}

/* set_shadow_color (42c2:0a26) */
void set_shadow_color(int i, int red, int green, int blue, int now)
{
    g_shadow_palette[i][0] = red;
    g_shadow_palette[i][1] = green;
    g_shadow_palette[i][2] = blue;
    if (now != 0)
        set_vga_color(i, red, green, blue);
    return;
}

/* black_sky_show (42c2:0a79) */
void black_sky_show(int show)
{
    int i;
    int count;

    switch (cfg_sky) {
    case 6:
        count = 0x69;
        if (show != 0) {
            for (i = 0; i < 40; i++)
                (*g_palette_set_entry)(i, g_shadow_palette[i + 110][0],
                                       g_shadow_palette[i + 110][1],
                                       g_shadow_palette[i + 110][2]);
            (*g_palette_upload)(110, 40);
            for (i = 0; i < count; i++)
                (*g_palette_set_entry)(i, g_shadow_palette[i][0], g_shadow_palette[i][1],
                                       g_shadow_palette[i][2]);
        } else {
            for (i = 0; i < 40; i++)
                (*g_palette_set_entry)(i, 0, 0, 0);
            (*g_palette_upload)(110, 40);
            for (i = 40; i < count; i++)
                (*g_palette_set_entry)(i, 0, 0, 0);
        }
        (*g_palette_upload)(0, count);
        break;
    }
    return;
}

/* plain_sky_setup (42c2:0b62) */
int PlainSky::setup()
{
    set_vga_color(0x78, 9, 9, 31);
    return 0;
}

/* plain_sky_draw_pixel (42c2:0b86) */
void PlainSky::draw_pixel(int x, int y)
{
    (*g_put_pixel)(x, y, 0x78);
}

/* shaded_sky_setup (42c2:0ba5) */
int ShadedSky::setup()
{
    int i;

    for (i = 0; i < 30; i++)
        (*g_palette_set_entry)(i, 29 - i, 29 - i, 63);
    (*g_palette_upload)(0x78, 30);
    for (i = g_field_top; i <= g_field_bottom; i++)
        row_colors[i] = (g_field_bottom - i) * 29 / g_sky_height + 0x78;
    return 0;
}

/* shaded_sky_draw_pixel (42c2:0c13) */
void ShadedSky::draw_pixel(int x, int y)
{
    (*g_put_pixel)(x, y, row_colors[y]);
}

/* star_sky_setup (42c2:0c43) */
int StarSky::setup()
{
    int old_sky;                        /* never set */
    int i;

    set_vga_color(0x78, 5, 5, 10);
    for (i = 0; i < 29; i++)
        (*g_palette_set_entry)(i, i * 2 + 7, i * 2 + 7, i * 2 + 7);
    (*g_palette_upload)(0x79, 29);
    if (old_sky != cfg_sky || g_stars_made == 0) {
        int width, height, count;

        g_stars_made = 1;
        for (i = g_field_top; i <= g_field_bottom; i++) {
            star_factors[i] = random_below(32000);
            row_colors[i] = 30 - (g_field_bottom - i) * 29 / g_sky_height;
        }
        for (i = g_field_left; i <= g_field_right; i++)
            memset(bitmap[i], 0, g_sky_column_bytes);
        width = g_field_right - g_field_left + 1;
        height = g_field_bottom - g_field_top + 1;
        count = (long)width * height / 30;
        dissolve_some(width, height, count, sky_mark_star);
    }
    return 0;
}

/* star_sky_draw_pixel (42c2:0d7a) */
void StarSky::draw_pixel(int x, int y)
{
    int n;

    if (get_bit(bitmap, x, y) == 0)
        (*g_put_pixel)(x, y, 0x78);
    else {
        n = star_factors[y] * x % 30;
        if (n < 0)
            n = -n;
        n -= row_colors[y];
        if (n < 1)
            (*g_put_pixel)(x, y, 0x78);
        else
            (*g_put_pixel)(x, y, n + 0x78);
    }
}

/* storm_sky_setup (42c2:0e36) */
int StormSky::setup()
{
    double aspect;
    int i;

    for (i = 0; i < 10; i++)
        (*g_palette_set_entry)(i, i, i, i + 30);
    for (i = 10; i < 30; i++)
        (*g_palette_set_entry)(i, (i - 10) * 2, (i - 10) * 2, (i - 10) * 2);
    (*g_palette_upload)(0x78, 30);
    if (g_screen_right == 359)
        g_cloud_step = 3;
    else
        g_cloud_step = 2;
    for (i = g_field_top; i <= g_field_bottom; i++)
        row_colors[i] = (g_field_bottom - i) * 9 / g_sky_height + 0x78;
    for (i = g_field_left; i <= g_field_right; i++)
        memset(bitmap[i], 0, g_sky_column_bytes);
    g_sky_lowest_row = g_field_top;
    aspect = g_pixel_aspect;
    set_pixel_aspect(aspect * 1.8);
    for (i = 0; i < g_screen_right; i += random_below(20) + 15) {
        int radius;

        radius = random_below(20) + 30;
        walk_disc(i, g_field_top, radius, sky_mark_pixel);
    }
    set_pixel_aspect(aspect);
    return 0;
}

/* storm_sky_draw_pixel (42c2:0f81) */
void StormSky::draw_pixel(int x, int y)
{
    int n;

    if (get_bit(bitmap, x, y) == 0)
        (*g_put_pixel)(x, y, row_colors[y]);
    else {
        n = (y - g_field_top) / g_cloud_step;
        if (n > 20)
            n = 20;
        (*g_put_pixel)(x, y, n + 0x82);
    }
}

/* sunset_sky_setup (42c2:101c) */
int SunsetSky::setup()
{
    int i;

    set_vga_color(0x78, 63, 63, 0);
    for (i = 0; i < 10; i++) {
        double a, b;

        a = (9.0 - i) / 10.0;
        b = 1.0 - a;
        (*g_palette_set_entry)(i, a * 63.0 + b * 63.0, a * 63.0 + b * 20.0, b * 20.0);
    }
    for (i = 0; i < 10; i++) {
        double a, b;

        a = (9.0 - i) / 10.0;
        b = 1.0 - a;
        (*g_palette_set_entry)(i + 10, a * 63.0 + b * 29.0, a * 20.0 + b * 29.0,
                               a * 20.0 + b * 63.0);
    }
    for (i = 0; i < 9; i++) {
        double a, b;

        a = (9.0 - i) / 10.0;
        b = 1.0 - a;
        (*g_palette_set_entry)(i + 20, a * 29.0 + b * 9.0, a * 29.0 + b * 9.0,
                               a * 63.0 + b * 31.0);
    }
    (*g_palette_upload)(0x79, 29);
    for (i = g_field_top; i <= g_field_bottom; i++)
        row_colors[i] = (g_field_bottom - i) * 28 / g_sky_height + 0x79;
    for (i = g_field_left; i <= g_field_right; i++)
        memset(bitmap[i], 0, g_sky_column_bytes);
    walk_disc(g_screen_right >> 1, g_field_bottom - 5, g_screen_right / 3, sky_mark_pixel);
    return 0;
}

/* sunset_sky_draw_pixel (42c2:1259) */
void SunsetSky::draw_pixel(int x, int y)
{
    if (get_bit(bitmap, x, y) != 0)
        (*g_put_pixel)(x, y, 0x78);
    else
        (*g_put_pixel)(x, y, row_colors[y]);
}

/* cavern_sky_setup (42c2:12d6) */
int CavernSky::setup()
{
    int i;
    int middle, half;

    middle = (g_field_top + g_field_bottom) / 2;
    half = (g_field_bottom - g_field_top) / 2;
    for (i = 0; i < 30; i++) {
        double f;

        f = (i + 8) / 45.0;
        (*g_palette_set_entry)(i, g_dirt_red * f, g_dirt_green * f, g_dirt_blue * f);
    }
    (*g_palette_upload)(0x78, 30);
    for (i = g_field_top; i <= g_field_bottom; i++) {
        int d;

        d = i - middle;
        if (d < 0)
            d = -d;
        row_colors[i] = d * 29 / half + 0x78;
    }
    return 0;
}

/* cavern_sky_draw_pixel (42c2:13b3) */
void CavernSky::draw_pixel(int x, int y)
{
    (*g_put_pixel)(x, y, row_colors[y]);
}

/* black_sky_setup (42c2:13e3) */
int BlackSky::setup()
{
    int i;
    int middle, half;

    middle = (g_field_top + g_field_bottom) / 2;
    half = (g_field_bottom - g_field_top) / 2;
    for (i = 0; i < 30; i++) {
        set_shadow_color(i + 0x78, 63, 29 - i, 29 - i, 0);
        (*g_palette_set_entry)(i, 0, 0, 0);
    }
    (*g_palette_upload)(0x78, 30);
    for (i = 0; i < 0x68; i++)
        (*g_palette_set_entry)(i, 0, 0, 0);
    (*g_palette_upload)(0, 0x68);
    if (g_is_cavern != 0) {
        for (i = g_field_top; i <= g_field_bottom; i++) {
            int d;

            d = i - middle;
            if (d < 0)
                d = -d;
            row_colors[i] = d * 29 / half + 0x78;
        }
    } else {
        for (i = g_field_top; i <= g_field_bottom; i++)
            row_colors[i] = (g_field_bottom - i) * 29 / g_sky_height + 0x78;
    }
    return 0;
}

/* black_sky_draw_pixel (42c2:14e9) */
void BlackSky::draw_pixel(int x, int y)
{
    (*g_put_pixel)(x, y, row_colors[y]);
}

/* draw_sky_pixel (42c2:1519) */
void draw_sky_pixel(int x, int y)
{
    int n;

    switch (cfg_sky) {
    case 0:
        (*g_put_pixel)(x, y, 0x78);
        break;
    case 1:
        goto by_row;
    case 2:
        if (get_bit(g_sky_bitmap, x, y) == 0)
            (*g_put_pixel)(x, y, 0x78);
        else {
            n = g_star_factors[y] * x % 30;
            if (n < 0)
                n = -n;
            n -= g_sky_row_colors[y];
            if (n < 1)
                (*g_put_pixel)(x, y, 0x78);
            else
                (*g_put_pixel)(x, y, n + 0x78);
        }
        break;
    case 3:
        if (get_bit(g_sky_bitmap, x, y) == 0) {
            (*g_put_pixel)(x, y, g_sky_row_colors[y]);
            return;
        }
        n = (y - g_field_top) / g_cloud_step;
        if (n > 20)
            n = 20;
        (*g_put_pixel)(x, y, n + 0x82);
        break;
    case 4:
        if (get_bit(g_sky_bitmap, x, y) != 0)
            (*g_put_pixel)(x, y, 0x78);
        else
            (*g_put_pixel)(x, y, g_sky_row_colors[y]);
        break;
    case 5:
        goto by_row;
    case 6:
    by_row:
        (*g_put_pixel)(x, y, g_sky_row_colors[y]);
        break;
    }
    return;
}

/* star_sky_event (42c2:16f3) */
int StarSky::event(int e)
{
    int hit;

    hit = 0;
    switch (e) {
    case 1:
        if (random_below(4) == 1) {
            hit = 1;
            meteor_strike();
        }
        break;
    case 2:
        break;
    }
    return hit;
}

/* storm_sky_event (42c2:1733) */
int StormSky::event(int e)
{
    int hit;

    hit = 0;
    switch (e) {
    case 1:
        if (random_below(4) == 1) {
            lightning_strike();
            hit = 1;
        } else if (random_below(2) == 0) {
            thunder();
            hit = 1;
        }
        break;
    case 2:
        break;
    }
    return hit;
}

/* hostile_sky_event (42c2:1789) */
void hostile_sky_event(int e)
{
    if (e == 2)
        ;
    else
        switch (cfg_sky) {
        case 2:
            if (random_below(4) == 1)
                meteor_strike();
            break;
        case 3:
            if (random_below(4) == 1)
                lightning_strike();
            else if (random_below(2) == 0)
                thunder();
            break;
        }
}

/* free_sky (42c2:17eb) */
void free_sky()
{
    int i;

    if (g_sky_bitmap != 0) {
        for (i = 0; i <= g_screen_right; i++)
            delete[] g_sky_bitmap[i];
        delete[] g_sky_bitmap;
        g_sky_bitmap = 0;
    }
    delete[] g_star_factors;
    g_star_factors = 0;
    delete[] g_sky_row_colors;
    g_sky_row_colors = 0;
}

/* init_sky_names (42c2:187f) is made by the compiler for g_sky_names. */
