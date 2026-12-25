/* meteor.c -- the Stars weapon's between-turns meteor (Ghidra segment 3581).
 *
 *     BCC -c -ml -N -v meteor.c        (-N on)
 *
 * meteor_strike (3581:000f, len 0xc5, myoff 0):
 *   Picks random entry/exit points across the play field, flashes a bright
 *   white palette entry, clears the trail buffer, then runs the animation.
 *   All integer (no FP).
 *
 * BYTE-EXACT 1/197 (-N) -- the 1 diff is the expected TLINK far-call-opt byte
 * (forward intra-module call to meteor_animate).  Decisive shapes:
 *  - registers: mark ONLY midy `register` (-> si); x1 then auto-allocates to di.
 *    Marking both put x1 in si (first-used wins si), swapping them vs the build.
 *  - midpoints use `>> 1`, NOT `/ 2`: `/2` on a signed int emits the cwd/sub
 *    round-to-zero divide; the build uses a plain `sar ax,1` (shift).
 *  - `midy -= 10;` is a SEPARATE statement after `midy = (y1+y2)>>1;`: that gives
 *    `mov si,ax; sub si,0xa` (register-op), where `((..)>>1) - 10` does the sub
 *    in ax first then moves.  See [[global-compound-assign]].
 *  - each random coord is `random_below(span) + lo` (+ offsets added to the call
 *    result, in source order), e.g. y2 = random_below(..)+ymin+20 (two adds).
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
    register int midy;          /* -> si */
    int x1;                     /* -> di */
    int y1, x2, y2, midx;

    x1 = random_below(g_field_xmax - g_field_xmin) + g_field_xmin;
    y1 = g_field_ymin + 1;
    x2 = random_below(g_field_xmax - g_field_xmin) + g_field_xmin;
    y2 = random_below(g_field_ymax - g_field_ymin - 20) + g_field_ymin + 20;
    midx = (x1 + x2) >> 1;
    midy = (y1 + y2) >> 1;
    midy -= 10;
    g_meteor_color = 0xdc;
    (*g_set_dac)(0, 0x3f, 0x3f, 0x3f);
    (*g_fade_color)(g_meteor_color, 1);
    memset(g_meteor_buf, 0, 0x3c);
    g_meteor_phase = 0;
    meteor_animate(x1, y1, x2, y2, midx, midy);
}
