/* ranges.cpp -- mountains from the .MTN files (Ghidra segment 3c44).
 * "ranges.cpp" is the original name.
 *
 *     BCC -c -ml -N -v -vi ranges.cpp
 */
#include <alloc.h>
#include <dir.h>
#include <stdio.h>
#include <string.h>
#include "land.h"

struct MountainHeader {                 /* 24 bytes */
    unsigned char magic[4];             /* 'M', 'T', 0xbe, 0xef */
    int  _p04;
    int  width;                         /* +0x06: columns */
    int  base;                          /* +0x08: lines at the bottom that may be cut off */
    int  height;                        /* +0x0a */
    int  colors;                        /* +0x0c */
    int  _p0e;
    int  dirt_color;                    /* +0x10: the color to use for dirt */
    int  dirt_mask;                     /* +0x12 */
    int  _p14[2];
};

struct MountainFile {
    char *name;
    long size;
};

extern int  g_is_cavern;                /* 0x50d8 */
extern int  cfg_sky;                    /* 0x5110 */
extern int  g_dirt_red;                 /* 0xdd4c */
extern int  g_dirt_green;               /* 0xdd4e */
extern int  g_dirt_blue;                /* 0xdd50 */
extern void (*g_put_pixel)(int x, int y, int color);            /* 0xeef4 */

extern void assert_failed_msg(char *file, long line, char *text);       /* 0x1d0b:0108 */
extern void set_dirt_color_mask(int mask);                      /* 0x223a:0bcb */
extern void draw_dirt_pixel(int x, int y);                      /* 0x223a:0c20 */
extern double random_unit();                                    /* 0x2bf9:00f7 */
extern int  random_below(int n);                                /* 0x2bf9:048b */
extern void set_shadow_color(int index, int red, int green, int blue, int f);   /* 0x32c2:0a26 */
extern void draw_sky_pixel(int x, int y);                       /* 0x32c2:1519 */
extern void debug_printf(char *fmt, ...);                       /* 0x3e60:000d */
extern void set_vga_color(int index, int red, int green, int blue);     /* 0x456b:0005 */

char *mountain_find_file(int n);

MountainFile g_mountain_files[10] = {   /* 0x5f04: the ones that come with the game */
    { "ice001.mtn", 45972L },
    { "ice002.mtn", 54281L },
    { "ice003.mtn", 139961L },
    { "rock001.mtn", 63114L },
    { "rock002.mtn", 73730L },
    { "rock003.mtn", 136992L },
    { "rock004.mtn", 69068L },
    { "rock005.mtn", 41767L },
    { "rock006.mtn", 33738L },
    { "snow001.mtn", 67134L }
};
int  g_mountain_count = -1;             /* 0x5f54: -1 = not counted yet */
char *g_mountain_name = 0;              /* 0x5f56 */

/* mountain_draw (3c44:0004) */
void ScannedMountain::draw(int left, int bottom, int right, int top)
{
    FILE *f;
    int i, count, height;
    int cut = 0;
    int skip = 0;
    long *offsets = 0;
    unsigned char byte;
    int color;
    int y;
    MountainHeader header;

    if (!g_is_cavern && file_name != 0)
        f = fopen(file_name, "rb");
    else
        f = 0;
    if (f == 0) {
        DefaultLand land;

        land.paint(left, bottom, right, top);
        return;
    }
    fread(&header, 24, 1, f);
    height = bottom - top + 1;
    if (right - left + 1 > header.width)
        offsets = new long[header.width];
    else
        skip = random_unit() * (header.width - (right - left + 1) - 1);
    if (height * 4 / 5 < header.height) {
        cut = header.height - height * 4 / 5;
        if (cut > header.base) {
            cut = header.base;
            if (height * 95 / 100 < header.height - cut)
                cut = header.height - height * 95 / 100;
        }
        if (cut & 1)
            cut++;
    }
    set_dirt_color_mask(header.dirt_mask);
    for (i = 0; i < header.colors; i++) {
        unsigned char rgb[3];

        fread(rgb, 3, 1, f);
        if (i == header.dirt_color) {
            g_dirt_red = rgb[0] >> 2;
            g_dirt_green = rgb[1] >> 2;
            g_dirt_blue = rgb[2] >> 2;
        }
        if (cfg_sky == 6)
            set_shadow_color(i + 88, rgb[0] >> 3, rgb[1] >> 3, rgb[2] >> 3, 0);
        else
            set_vga_color(i + 88, rgb[0] >> 2, rgb[1] >> 2, rgb[2] >> 2);
    }
    if (cfg_sky == 6)
        set_shadow_color(80, g_dirt_red >> 1, g_dirt_green >> 1, g_dirt_blue >> 1, 0);
    else
        set_vga_color(80, g_dirt_red, g_dirt_green, g_dirt_blue);
    if (skip != 0) {
        for (i = 0; i < skip; i++) {
            fread(&count, 2, 1, f);
            fseek(f, (count + 1) / 2, SEEK_CUR);
        }
        header.width -= skip;
    }
    for (i = 0; i < header.width && left + i <= right; i++) {
        if (offsets != 0)
            offsets[i] = ftell(f);
        fread(&count, 2, 1, f);
        for (y = 0; y < count; y += 2) {
            fread(&byte, 1, 1, f);
            if (y >= cut) {
                color = byte & 15;
                (*g_put_pixel)(left + i, bottom - y + cut, color + 88);
                if (y + 1 < count) {
                    color = (byte >> 4) & 15;
                    (*g_put_pixel)(left + i, bottom - y + cut - 1, color + 88);
                }
            }
        }
        y = bottom - count + cut + 1;
        if (bottom - 2 < y)
            for (y = bottom; bottom - 2 <= y; y--)
                draw_dirt_pixel(left + i, y);
        for (; y >= top; y--)
            draw_sky_pixel(left + i, y);
    }
    if (offsets != 0) {                 /* too narrow: go back and forth */
        int j = header.width - 1;
        int step = -1;

        for (; left + i <= right; i++) {
            j += step;
            if (step > 0) {
                if (j >= header.width) {
                    j = header.width - 2;
                    step = -1;
                }
            } else if (j < 0) {
                j = 1;
                step = 1;
            }
            fseek(f, offsets[j], SEEK_SET);
            fread(&count, 2, 1, f);
            for (y = 0; y < count; y += 2) {
                fread(&byte, 1, 1, f);
                if (y >= cut) {
                    color = byte & 15;
                    (*g_put_pixel)(left + i, bottom - y + cut, color + 88);
                    if (y + 1 < count) {
                        color = (byte >> 4) & 15;
                        (*g_put_pixel)(left + i, bottom - y + cut - 1, color + 88);
                    }
                }
            }
            y = bottom - count + cut + 1;
            if (bottom - 2 < y)
                for (y = bottom; bottom - 2 <= y; y--)
                    draw_dirt_pixel(left + i, y);
            for (; y >= top; y--)
                draw_sky_pixel(left + i, y);
        }
        delete[] offsets;
    }
    fclose(f);
    return;
}

/* mountain_set_file (3c44:056a) */
void ScannedMountain::set_file(char *name)
{
    delete[] file_name;
    file_name = new char[strlen(name) + 1];
    if (file_name != 0)
        strcpy(file_name, name);
    return;
}

/* mountain_choose_random (3c44:05d6) */
void ScannedMountain::choose_random()
{
    if (g_mountain_count < 0)
        mountain_find_file(-1);
    if (g_mountain_count <= 0)
        ;
    set_file(mountain_find_file(random_below(g_mountain_count)));
    return;
}

/* mountain_destruct (3c44:061e) */
ScannedMountain::~ScannedMountain()
{
    delete[] file_name;
}

/* mountain_find_file (3c44:0676): the name of valid file n; with n = -1 it only
 * counts them */
char *mountain_find_file(int n)
{
    int count;
    FILE *f;
    ffblk file;
    MountainHeader header;
    int i, result;

    count = 0;
    result = findfirst("*.mtn", &file, 0);
    while (result == 0) {
        f = fopen(file.ff_name, "rb");
        if (f == 0)
            continue;
        result = fread(&header, 24, 1, f);
        fclose(f);
        for (i = 0; i < 10; i++)
            if (stricmp(g_mountain_files[i].name, file.ff_name) == 0
                && g_mountain_files[i].size == file.ff_fsize)
                break;
        if (i >= 10)
            result = 0;
        if (result == 1 && header.magic[0] == 'M' && header.magic[1] == 'T'
            && header.magic[2] == 0xbe && header.magic[3] == 0xef) {
            if (n == count) {
                if (g_mountain_name != 0)
                    free(g_mountain_name);
                g_mountain_name = strdup(file.ff_name);
                return g_mountain_name;
            }
            count++;
        }
        result = findnext(&file);
    }
    if (n >= 0) {
        assert_failed_msg("ranges.cpp", 250L, "bad case in find_mtn_file");
        debug_printf("N mtn files: %d\n", g_mountain_count);
    } else {
        g_mountain_count = count;
        debug_printf("N mtn files: %d\n", g_mountain_count);
    }
    return 0;
}

/* mountain_count (3c44:07ec) */
int mountain_count()
{
    if (g_mountain_count < 0)
        mountain_find_file(-1);
    return g_mountain_count;
}
