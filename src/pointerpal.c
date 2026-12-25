/* pointerpal.c -- recolour the mouse-pointer arrow (Ghidra segment 54e7).
 *
 *     BCC -c -ml -v pointerpal.c       (-N OFF)
 *
 * pointer_set_colors (54e7:0009): write the six grey shades into the arrow's
 * 28-entry pixel table (6-byte stride, colour at +0).  BC4 caches five of the
 * six params in bx/di/cx/si/dx and reloads the sixth (c4) from the stack.
 */

struct arrow_pixel {
    int color;                  /* +0 */
    int x;                      /* +2 */
    int y;                      /* +4 */
};

extern struct arrow_pixel g_pointer_arrow[];    /* 0x703e */

pointer_set_colors(c0, c1, c2, c3, c4, c5)
int c0, c1, c2, c3, c4, c5;
{
    g_pointer_arrow[0].color = c0;
    g_pointer_arrow[1].color = c0;
    g_pointer_arrow[2].color = c0;
    g_pointer_arrow[3].color = c0;
    g_pointer_arrow[4].color = c0;
    g_pointer_arrow[5].color = c1;
    g_pointer_arrow[6].color = c1;
    g_pointer_arrow[7].color = c1;
    g_pointer_arrow[8].color = c2;
    g_pointer_arrow[9].color = c2;
    g_pointer_arrow[10].color = c2;
    g_pointer_arrow[11].color = c2;
    g_pointer_arrow[12].color = c3;
    g_pointer_arrow[13].color = c3;
    g_pointer_arrow[14].color = c3;
    g_pointer_arrow[15].color = c3;
    g_pointer_arrow[16].color = c4;
    g_pointer_arrow[17].color = c4;
    g_pointer_arrow[18].color = c4;
    g_pointer_arrow[19].color = c5;
    g_pointer_arrow[20].color = c5;
    g_pointer_arrow[21].color = c5;
    g_pointer_arrow[22].color = c5;
    g_pointer_arrow[23].color = c5;
    g_pointer_arrow[24].color = c5;
    g_pointer_arrow[25].color = c5;
    g_pointer_arrow[26].color = c5;
    g_pointer_arrow[27].color = c5;
}
