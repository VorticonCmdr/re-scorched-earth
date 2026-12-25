/* lineoff.c -- line_of_fire_clear step callback (Ghidra segment 420d).
 *
 *     BCC -c -ml -N -v lineoff.c       (-N on)
 *
 * Externs: g_get_pixel 0xeef8; g_line_is_clear 0xec8a.
 *
 * The compound condition is written `(... ) != 0` so BC4 materialises the &&
 * to a 0/1 value in ax and tests it live (mov ax,1 / xor ax,ax / or ax,ax; je),
 * matching the shipped binary.  Plain `if (a && b)` short-circuits and diverges.
 * See the boolean-materialize note in project memory.
 */

extern int (*g_get_pixel)();        /* 0xeef8 */
extern int g_line_is_clear;         /* 0xec8a */

/* line_of_fire_step (420d:0004): one pixel on the shot line; a colour in the
 * dirt range [0x50,0x68] clears the line-is-clear flag and stops. */
line_of_fire_step(x, y)
int x, y;
{
    int c;

    c = (*g_get_pixel)(x, y);
    if ((c >= 0x50 && c <= 0x68) != 0) {
        g_line_is_clear = 0;
        return 0;
    }
    return 1;
}
