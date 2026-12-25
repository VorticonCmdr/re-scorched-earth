/* meteor.c -- the Stars weapon's between-turns meteor (Ghidra segment 3581).
 *
 *     BCC -c -ml -N meteor.c        (-N on)
 *
 * meteor_strike (3581:000f, len 0xc5, myoff 0):
 *   Picks random entry/exit points across the play field, flashes a bright
 *   white palette entry, clears the trail buffer, then runs the animation.
 *   All integer (no FP).  No compound booleans.
 *
 * UNCERTAINTIES for the parent:
 *  - register allocation: x1 -> di, midy -> si (long-lived); may need `register`.
 *  - meteor_animate is a forward intra-module call (far-call-opt => 1 masked byte).
 */

extern int g_field_xmin;        /* 0xef42 */
extern int g_field_xmax;        /* 0xef3c */
extern int g_field_ymin;        /* 0xef40 */
extern int g_field_ymax;        /* 0xef38 */
extern int g_meteor_color;      /* 0xe560 */
extern int g_meteor_phase;      /* 0xe55e */
extern char g_meteor_buf[];     /* 0xe522 */

extern int  random_below();     /* 0x2bf9:048b */
extern void (*g_set_dac)();     /* 0xef08 */
extern void (*g_fade_color)();  /* 0xeefc */
extern void memset();           /* 0:4d51 */
extern void meteor_animate();   /* 3581:00d4 (intra-module) */

meteor_strike()
{
    int x1, y1, x2, y2, midx, midy;

    x1 = g_field_xmin + random_below(g_field_xmax - g_field_xmin);
    y1 = g_field_ymin + 1;
    x2 = g_field_xmin + random_below(g_field_xmax - g_field_xmin);
    y2 = g_field_ymin + 20 + random_below(g_field_ymax - g_field_ymin - 20);
    midx = (x1 + x2) / 2;
    midy = (y1 + y2) / 2 - 10;
    g_meteor_color = 0xdc;
    (*g_set_dac)(0, 0x3f, 0x3f, 0x3f);
    (*g_fade_color)(g_meteor_color, 1);
    memset(g_meteor_buf, 0, 0x3c);
    g_meteor_phase = 0;
    meteor_animate(x1, y1, x2, y2, midx, midy);
}
