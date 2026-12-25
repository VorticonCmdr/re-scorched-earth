/* syncround.c -- the Synchronous play mode (Ghidra segment 4855).
 *
 *     BCC -c -ml -N -v syncround.c
 *
 * Synchronous mode: all players aim in turn, then all shots fly together.
 * Also the "tank outline" overlay (a white border round a tank), drawn and
 * erased per pixel through a neighbour-walking driver.
 *
 * NOTE: play_round_synchronous (000e) is first in segment order and is still
 * to be reconstructed; it will be prepended above these three functions.
 */

extern int g_field_left;                /* 0xef42 */
extern int g_field_right;               /* 0xef3c */
extern int g_field_top;                 /* 0xef40 */
extern int g_field_bottom;              /* 0xef38 */
extern unsigned (far *g_get_pixel)();   /* 0xeef8 (x, y) -> colour */
extern void (far *g_put_pixel)();       /* 0xeef4 (x, y, colour) */
extern int cfg_sky;                     /* 0x5110 */

extern void draw_sky_pixel();           /* 42c2:1519 (x, y) */
extern void set_palette();              /* 456b:0005 (index, r, g, b) */
extern void walk_tank_outline();        /* 49d4:0636 (tank, fn) */

/* tank_outline_draw_pixel (4855:02dd): outline callback -- paint colour 0xff on
 * a field pixel that is currently sky. */
void tank_outline_draw_pixel(x, y)
int x;
int y;
{
    if (g_field_left <= x && x <= g_field_right &&
        g_field_top <= y && y <= g_field_bottom &&
        (*g_get_pixel)(x, y) > 0x69)
        (*g_put_pixel)(x, y, 0xff);
}

/* tank_outline_erase_pixel (4855:0329): outline callback -- restore the sky
 * where the outline colour 0xff was painted. */
void tank_outline_erase_pixel(x, y)
int x;
int y;
{
    if (g_field_left <= x && x <= g_field_right &&
        g_field_top <= y && y <= g_field_bottom &&
        (*g_get_pixel)(x, y) == 0xff)
        draw_sky_pixel(x, y);
}

/* tank_outline (4855:0373): white outline of a tank; mode 0 draws it, otherwise
 * removes it; never with the black sky. */
void tank_outline(tank, mode)
char far *tank;
int mode;
{
    if (cfg_sky == 6)
        return;
    if (mode == 0) {
        set_palette(0xff, 0x3f, 0x3f, 0x3f);
        walk_tank_outline(tank, tank_outline_draw_pixel);
    } else {
        walk_tank_outline(tank, tank_outline_erase_pixel);
    }
}
