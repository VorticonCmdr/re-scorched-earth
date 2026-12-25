/* dirtball.c -- the Dirt Ball weapon impact (Ghidra segment 25a0).
 *
 *     BCC -c -ml -N -v dirtball.c      (-N on)
 *
 * dirt_ball_hit (25a0:0009): drops a ball of dirt, animated as a sequence of
 * growing discs with a rising tone, then settles the columns and repaints.
 * The ball size comes from the current weapon's table entry.
 *
 * All five call targets are inter-segment far calls (masked relocations); only
 * the argument shapes and the integer literals must match.  Placeholder names.
 */

struct weapon { int ball_size; char pad[0x32]; };       /* stride 0x34 */
extern struct weapon g_weapons[];       /* 0x120e */
extern int g_current_weapon;            /* 0xe344 */

extern void play_tone();                /* 0x4571:0007 */
extern void draw_dirt_disc();           /* 0x3c70:0590 */
extern void present_frame();            /* 0x21e6:0220 */
extern void settle_dirt_columns();      /* 0x162c:0078 */
extern void recolor_landscape();        /* 0x3912:0465 */
extern int redraw_landscape();         /* 0x162c:0238 */

dirt_ball_hit(x, y)
int x, y;
{
    int n;
    int i;

    n = g_weapons[g_current_weapon].ball_size;
    for (i = 1; i < n; i++) {
        play_tone((i % 5 + 1) * 0x64, 0xa);
        draw_dirt_disc(x, y, i, 0x50, 0x68, 0x50);
        present_frame();
    }
    settle_dirt_columns(x, n);
    recolor_landscape();
    return redraw_landscape();
}
