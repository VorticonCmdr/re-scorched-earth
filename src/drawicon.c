/* drawicon.c -- blit a run-coded icon pixel by pixel (Ghidra segment 2f71).
 *
 *     BCC -c -ml -N -v drawicon.c      (-N ON)
 *
 * draw_icon_pixels (2f71:0000): walk the icon's byte stream (row-major, `width`
 * columns per row, terminated by the byte -99) and plot each pixel.  Three
 * modes: `shaded` plots positive cells in one colour; otherwise a non-negative
 * `color` plots |cell|+color, and a negative `color` erases non-zero cells.
 *
 * BYTE-EXACT 0/199 (-N).  Two idioms were decisive:
 *  - px and py are BOTH `register` (px declared first -> si, py -> di).
 *  - the signed relational `(int)*p > 0` and the `(int)*p != -99` loop test need
 *    an EXPLICIT (int) cast: without it BC4 byte-compares a signed char (cmp
 *    byte,0 / cmp byte,0x9d); the cast forces the al;cwde int promotion the
 *    build uses.  The `*p == 0` / `!= 0` tests stay byte-compares (no cast).
 *  - a trailing `return;` after the while loop yields the single tail eb00 the
 *    build emits (for a LOOP-ending function; cf. an assignment-ending tail
 *    where return; gives the eb02;eb00 pair -- see return-convergence-dead-jump).
 */

#include <stdlib.h>

extern int (*g_put_pixel)();        /* 0xeef4 */
extern int g_color_panel;           /* 0xef28 */

draw_icon_pixels(x, y, xoff, yoff, width, data, color, shaded)
int x, y, xoff, yoff, width;
char far *data;
int color, shaded;
{
    int col;
    register int px;
    register int py;
    char far *p;
    int c;

    x += xoff;
    col = 0;
    px = x;
    py = y + yoff;
    p = data;
    while ((int)*p != -99) {
        if (shaded != 0) {
            if ((int)*p > 0)
                (*g_put_pixel)(px, py, color);
        } else if (color >= 0) {
            if (*p != 0) {
                c = *p;
                (*g_put_pixel)(px, py, abs(c) + color);
            }
        } else {
            if (*p != 0)
                (*g_put_pixel)(px, py, g_color_panel);
        }
        px++;
        p++;
        col++;
        if (col == width) {
            col = 0;
            px = x;
            py++;
        }
    }
    return;
}

/* Icon records of 125 bytes: x offset, y offset, width, pixels.  They are plain
 * char arrays: with -a a struct would be padded to 126 bytes. */
extern char g_item_icons[][125];    /* 0x3826: items 0-47 */
extern char g_small_icons[][125];   /* 0x324a: 0-11 */
extern void assert_failed();        /* 0x1d0b:00da */

/* draw_item_icon (2f71:00c7): icon of an item in one colour. */
void draw_item_icon(x, y, item, color)
int x, y;
register int item;
int color;
{
    if (item >= 0 && item < 48)
        ;
    else
        assert_failed("icons.cpp", 610L);
    draw_icon_pixels(x, y, g_item_icons[item][0], g_item_icons[item][1],
                     g_item_icons[item][2], g_item_icons[item] + 3, color, 1);
}

/* draw_item_icon_shaded (2f71:0135): colours 169 and up. */
void draw_item_icon_shaded(x, y, item)
int x, y;
register int item;
{
    if (item >= 0 && item < 48)
        ;
    else
        assert_failed("icons.cpp", 615L);
    draw_icon_pixels(x, y, g_item_icons[item][0], g_item_icons[item][1],
                     g_item_icons[item][2], g_item_icons[item] + 3, 169, 0);
}

/* erase_item_icon (2f71:01a3): paint it in the background colour. */
void erase_item_icon(x, y, item)
int x, y;
register int item;
{
    if (item >= 0 && item < 48)
        ;
    else
        assert_failed("icons.cpp", 620L);
    draw_icon_pixels(x, y, g_item_icons[item][0], g_item_icons[item][1],
                     g_item_icons[item][2], g_item_icons[item] + 3, -1, 0);
}

/* draw_small_icon (2f71:0210): from the table of small icons. */
void draw_small_icon(x, y, item, color)
int x, y;
register int item;
int color;
{
    if (item >= 0 && item < 12)
        ;
    else
        assert_failed("icons.cpp", 625L);
    draw_icon_pixels(x, y, g_small_icons[item][0], g_small_icons[item][1],
                     g_small_icons[item][2], g_small_icons[item] + 3, color, 1);
    return;
}

/* draw_small_icon_shaded (2f71:0280): shaded or erased; no caller found. */
void draw_small_icon_shaded(x, y, item, shaded)
register int x;
int y;
register int item;
int shaded;
{
    if (item >= 0 && item < 12)
        ;
    else
        assert_failed("icons.cpp", 631L);
    if (shaded != 0)
        draw_icon_pixels(x, y, g_small_icons[item][0], g_small_icons[item][1],
                         g_small_icons[item][2], g_small_icons[item] + 3, 169, 0);
    else
        draw_icon_pixels(x, y, g_small_icons[item][0], g_small_icons[item][1],
                         g_small_icons[item][2], g_small_icons[item] + 3, -1, 0);
    return;
}
