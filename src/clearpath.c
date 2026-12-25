/* clearpath.c -- the "line of fire" walk_line callback (Ghidra segment 2276).
 *
 *     BCC -c -ml -N -v clearpath.c     (-N on)
 *
 * clear_path_pixel (2276:000d): walk_line callback used to test whether the
 * path to a target is clear.  For each pixel inside the play field it reads
 * the colour: a non-sky colour (>= 0x69) is counted and reported as a hit
 * (return 1); a sky pixel marks the path as blocked and continues (return 0).
 */

extern unsigned (*g_get_pixel)();       /* 0xeef8 (unsigned: jae) */
extern int g_field_xmin;                /* 0xef42 */
extern int g_field_xmax;                /* 0xef3c */
extern int g_field_ymin;                /* 0xef40 */
extern int g_path_blocked;              /* 0xcc9a */
extern int g_path_count;                /* 0xcc9c */

clear_path_pixel(x, y)
int x, y;
{
    if (x < g_field_xmin || x > g_field_xmax)
        return 0;
    if (y < g_field_ymin)
        return 0;
    if ((*g_get_pixel)(x, y) < 0x69) {
        g_path_blocked = 1;
        return 0;
    }
    g_path_count++;
    return 1;
}
