/* flame.c -- the flame/fire walk_disc callback (Ghidra segment 2d4f).
 *
 *     BCC -c -ml -N -v flame.c         (-N on)
 *
 * flame_pixel (2d4f:0005): a walk_disc callback painting one pixel of a
 * flame effect: over fire-coloured pixels it lays the flame colour; over
 * dirt it lays a random dirt shade.
 */

extern int (*g_get_pixel)();            /* 0xeef8 (signed int here: jl/jge) */
extern int (*g_put_pixel)();            /* 0xeef4 */
extern int g_flame_color;               /* 0xcf5e */
extern int random_below();              /* 0x2bf9:048b */

flame_pixel(x, y)
int x, y;
{
    int c;

    c = (*g_get_pixel)(x, y);
    if (c >= 0x69 && c < 0xc8)
        (*g_put_pixel)(x, y, g_flame_color);
    else if ((c >= 0x50 && c <= 0x68) != 0)
        (*g_put_pixel)(x, y, random_below(5) + 0x51);
    return;
}
