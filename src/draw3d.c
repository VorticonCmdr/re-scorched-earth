/* draw3d.c -- 3D box/frame chrome for the UI (Ghidra segment 4dab).
 *
 * Reconstruction of Scorched Earth 1.5.  Compiled with Borland C++ 4.0:
 *
 *     BCC -c -ml -v draw3d.c        (no -N: this module has no stack check)
 *
 * All drawing goes through the graphics driver's line/rectangle function
 * pointers.  g_box_edge_rows is 2 normally, 3 when the pixels are tall, giving
 * an extra highlight/shadow row so the bevel looks the same on either aspect.
 */

extern int (*g_hline)(int x1, int x2, int y, int color);
extern int (*g_vline)(int x, int y1, int y2, int color);
extern int (*g_fill_rect)(int x1, int y1, int x2, int y2, int color);

extern int g_color_white;        /* ef26: left edge                     */
extern int g_color_light_edge;   /* ef2e: top edge                      */
extern int g_color_dark_edge;    /* ef30: right edge                    */
extern int g_color_shadow_edge;  /* ef32: bottom edge                   */
extern int g_box_edge_rows;      /* 6e28: 2, or 3 when the aspect is low */

/* draw_raised_box (4dab:000b): a filled box at (x,y) of size w x h, bevelled
 * so it looks raised (light top-left, dark bottom-right). */
void draw_raised_box(int x, int y, int w, int h, int fill)
{
    (*g_vline)(x, y + 1, y + h - 1, g_color_white);
    (*g_vline)(x + 1, y + 2, y + h - 2, g_color_white);
    (*g_hline)(x, x + w, y, g_color_light_edge);
    (*g_hline)(x + 1, x + w - 1, y + 1, g_color_light_edge);
    if (g_box_edge_rows == 3)
        (*g_hline)(x + 2, x + w - 2, y + 2, g_color_light_edge);
    (*g_vline)(x + w, y + 1, y + h - 1, g_color_dark_edge);
    (*g_vline)(x + w - 1, y + 2, y + h - 2, g_color_dark_edge);
    (*g_hline)(x, x + w, y + h, g_color_shadow_edge);
    (*g_hline)(x + 1, x + w - 1, y + h - 1, g_color_shadow_edge);
    if (g_box_edge_rows == 3)
        (*g_hline)(x + 2, x + w - 2, y + h - 2, g_color_shadow_edge);
    if (g_box_edge_rows == 3)
        (*g_fill_rect)(x + 2, y + 3, x + w - 2, y + h - 3, fill);
    else
        (*g_fill_rect)(x + 2, y + 2, x + w - 2, y + h - 2, fill);
    return;
}

/* draw_sunken_frame (4dab:0180): a one-pixel frame with corners (x1,y1)-(x2,y2),
 * bevelled so it looks recessed (dark top-left, light bottom-right). */
draw_sunken_frame(int x1, int y1, int x2, int y2)   /* K&R implicit int */
{
    (*g_vline)(x1, y1, y2 - 1, g_color_dark_edge);
    (*g_hline)(x1 + 1, x2, y1, g_color_shadow_edge);
    (*g_vline)(x2, y1 + 1, y2, g_color_white);
    return (*g_hline)(x1, x2 - 1, y2, g_color_light_edge);
}

/* draw_groove (4dab:01df): a vertical double line (light then dark) at x,
 * from y1 to y2. */
draw_groove(int x, int y1, int y2)   /* K&R implicit int */
{
    (*g_vline)(x, y1, y2, g_color_white);
    return (*g_vline)(x + 1, y1, y2, g_color_dark_edge);
}
