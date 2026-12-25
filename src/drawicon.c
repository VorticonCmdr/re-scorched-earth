/* drawicon.c -- blit a run-coded icon pixel by pixel (Ghidra segment 2f71).
 *
 *     BCC -c -ml -N drawicon.c      (-N ON)
 *
 * draw_icon_pixels (2f71:0000): walk the icon's byte stream (row-major, `width`
 * columns per row, terminated by the byte -99) and plot each pixel.  Three
 * modes: `shaded` plots positive cells in one colour; otherwise a non-negative
 * `color` plots |cell|+color, and a negative `color` erases non-zero cells.
 */

#include <stdlib.h>

extern int (*g_put_pixel)();        /* 0xeef4 */
extern int g_erase_color;           /* 0xef28 */

draw_icon_pixels(x, y, xoff, yoff, width, data, color, shaded)
int x, y, xoff, yoff, width;
char far *data;
int color, shaded;
{
    int col;
    int px;
    register int py;
    char far *p;
    int c;

    x += xoff;
    col = 0;
    px = x;
    py = y + yoff;
    p = data;
    while (*p != -99) {
        if (shaded != 0) {
            if (*p > 0)
                (*g_put_pixel)(px, py, color);
        } else if (color >= 0) {
            if (*p != 0) {
                c = *p;
                (*g_put_pixel)(px, py, abs(c) + color);
            }
        } else {
            if (*p != 0)
                (*g_put_pixel)(px, py, g_erase_color);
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
}
